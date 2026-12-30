#define _GNU_SOURCE
#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <pthread.h>
#include <sys/mman.h>
#include <sys/auxv.h>
#include <signal.h>
#include <errno.h>
#include <ucontext.h>
#include <stdatomic.h>

#include "box64_bridge.h"

/* Box64 internal headers */
#include "os.h"
#include "debug.h"
#include "box64context.h"
#include "box64cpu.h"
#include "box64cpu_util.h"
#include "custommem.h"
#include "dynablock.h"
#include "sigtools.h"
#include "dynarec_native.h"
#include "env.h"
#include "rbtree.h"
#include "x64trace.h"
#include "hostext.h"
#include "sysinfo.h"
#include "x64emu.h"
#include "emu/x64emu_private.h"
#include "emu/x64run_private.h"
#include "tools/bridge_private.h"

/* ============================================================================
 * Box64 Global Variables & Required Host Hooks
 * ============================================================================ */

uintptr_t      box64_pagesize = 4096;
uint32_t       default_gs = 0x2b;
uint32_t       default_fs = 0;
int            box64_rdtsc = 0;
uint8_t        box64_rdtsc_shift = 0;
int            box64_is32bits = 0;
int            box64_isAddressSpace32 = 0;
int            box64_unittest_mode = 0;
int            box64_wine = 0;
int            box64_nolibs = 1;
int            box64_mapclean = 0;
int            box64_in_fatal_handler = 0;
int            box64_cycle_log_initialized = 0;
FILE          *ftrace = NULL;
char          *ftrace_name = NULL;
__attribute__((visibility("hidden"))) cpu_ext_t cpuext = {0};
sysinfo_t      box64_sysinfo = {0};

static box64context_t g_box64_ctx;
box64context_t *my_context = &g_box64_ctx;

static int g_box64_initialized = 0;

/* Minimal host hooks expected by Box64 DynaRec + Interpreter */
int isSimpleWrapper(wrapper_t fun) { (void)fun; return 0; }
int isRetX87Wrapper(wrapper_t fun) { (void)fun; return 0; }
void *GetNativeFnc(uintptr_t fnc) { (void)fnc; return NULL; }
const char *getBridgeName(void *addr) { (void)addr; return NULL; }
const char *getAddrFunctionName(uintptr_t addr) { (void)addr; return "(galvan)"; }
int isNativeCallInternal(uintptr_t addr, int is32bits, uintptr_t *calladdress, uint16_t *retn) {
    (void)addr; (void)is32bits; (void)calladdress; (void)retn; return 0;
}
uintptr_t AddAltJump(bridge_t *bridge, uintptr_t addr, uintptr_t jump_to_addr) {
    (void)bridge; (void)addr; return jump_to_addr;
}
void AddNewLibs(box64context_t *context, const char *list) { (void)context; (void)list; }
void AppendList(path_collection_t *collection, const char *list, int folder) { (void)collection; (void)list; (void)folder; }
void DetectUnityPlayer(char *filename) { (void)filename; }
void ParseVolatileMetadata(char *filename, void *addr) { (void)filename; (void)addr; }
elfheader_t *FindElfAddress(box64context_t *context, uintptr_t addr) { (void)context; (void)addr; return NULL; }
const char *GetNameOffset(lib_t *maplib, void *offs) { (void)maplib; (void)offs; return NULL; }
int PrintFunctionAddr(uintptr_t nextaddr, const char *text) { (void)nextaddr; (void)text; return 0; }
int RunTest(void *test) { (void)test; return 0; }
void initCycleLog(box64context_t *context) { (void)context; }
uintptr_t isRangeHB_EXE(uintptr_t start, uintptr_t end) { (void)start; (void)end; return 0; }
int isAddressHB_EXE(x64emu_t *emu, uintptr_t addr) { (void)emu; (void)addr; return 0; }
void markSingleStep(x64emu_t *emu) { (void)emu; }
int checkUnlockMutex(void *m) {
    return pthread_mutex_unlock((pthread_mutex_t *)m) == 0 ? 1 : 0;
}
int checkNolockMutex(void *m) {
    pthread_mutex_t *mutex = (pthread_mutex_t *)m;
    int ret = pthread_mutex_trylock(mutex);
    if (ret == 0) { pthread_mutex_unlock(mutex); return 0; }
    return (ret == EDEADLK) ? 1 : 0;
}
/* Box64 critical_section is only a per-thread async signal deferral counter, NEVER a mutex! */
void enter_critical_section(void) {}
void leave_critical_section(void) {}
unsigned long real_getauxval(unsigned long type) { return getauxval(type); }
void x64emu_slot_register(x64emu_t *emu) { (void)emu; }
void x64emu_slot_unregister(x64emu_t *emu) { (void)emu; }
x64emu_t *x64emu_fork(x64emu_t *emu, int forktype) { (void)forktype; return emu; }
void x64Syscall(x64emu_t *emu) { (void)emu; }
void x64Syscall_linux(x64emu_t *emu) { (void)emu; }
void x86Syscall(x64emu_t *emu) { (void)emu; }

extern void galvan_jit_trace_printf(const char *fmt, ...);

void CheckExec(x64emu_t *emu, uintptr_t addr) {
    (void)emu; (void)addr;
}
void EmitSignal(x64emu_t *emu, int sig, void *addr, int code) {
    galvan_jit_trace_printf("[BOX64-SIG] sig=%d addr=%p code=%d RIP=0x%llx\n",
                            sig, addr, code, (unsigned long long)(emu ? emu->ip.q[0] : 0ULL));
    if (emu) emu->quit = 1;
}
void EmitInterruption(x64emu_t *emu, int num, void *addr) {
    galvan_jit_trace_printf("[BOX64-INT] num=0x%x addr=%p RIP=0x%llx\n",
                            num, addr, (unsigned long long)(emu ? emu->ip.q[0] : 0ULL));
    if (emu) emu->quit = 1;
}
void EmitWineInt(x64emu_t *emu, int num, void *addr) {
    EmitInterruption(emu, num, addr);
}
void EmitDiv0(x64emu_t *emu, void *addr, int code) {
    galvan_jit_trace_printf("[BOX64-DIV0] addr=%p code=%d RIP=0x%llx\n",
                            addr, code, (unsigned long long)(emu ? emu->ip.q[0] : 0ULL));
    if (emu) emu->quit = 1;
}

/* Ultra-fast x64Int3 bridge dispatcher: called directly from Box64 ARM64 DynaRec */
void x64Int3(x64emu_t *emu, uintptr_t *addr) {
    onebridge_t *bridge = (onebridge_t *)(*addr - 1);
    if (bridge->S == 'S' && bridge->C == 'C') {
        *addr += 2;
        uintptr_t w_raw = *(uintptr_t *)(*addr);
        *addr += sizeof(uintptr_t);
        if (w_raw == 0) {
            emu->ip.q[0] = *addr;
            emu->quit = 1;
            return;
        }
        wrapper_t w = (wrapper_t)w_raw;
        uintptr_t f = *(uintptr_t *)(*addr);
        *addr += sizeof(uintptr_t);
        emu->ip.q[0] = *addr; /* points at 0xC3 (RET) right after bridge */
        RESET_FLAGS(emu);
        w(emu, f);
        /* Note: if wrapper changed emu->ip.q[0] (e.g. tail_call_rip), leave it;
           otherwise *addr and emu->ip.q[0] both point to 0xC3 so DynaRec executes RET natively! */
        *addr = emu->ip.q[0];
        return;
    }
    /* Bare INT 3 (not a Box64 bridge) — ignore/advance */
    emu->ip.q[0] = *addr;
}

/* ============================================================================
 * Public Galvan <-> Box64 Bridge API
 * ============================================================================ */

int galvan_box64_global_init(void) {
    if (g_box64_initialized) return 0;

    box64_pagesize = (uintptr_t)sysconf(_SC_PAGESIZE);
    if (box64_pagesize == 0) box64_pagesize = 4096;

    /* v12.4.0: StrongMem=1 + SafeFlags=1 fixes RVA 0x20ae7d1 (fault_addr=0x8) across 40+ UE5 threads on ARM64 while keeping Turbo speed */
    setenv("BOX64_DYNAREC", "1", 0);
    setenv("BOX64_DYNAREC_BIGBLOCK", "3", 0);
    setenv("BOX64_DYNAREC_FASTNAN", "1", 0);
    setenv("BOX64_DYNAREC_FASTROUND", "1", 0);
    setenv("BOX64_DYNAREC_SAFEFLAGS", "1", 0);
    setenv("BOX64_DYNAREC_NATIVEFLAGS", "1", 0);
    setenv("BOX64_DYNAREC_STRONGMEM", "1", 0);
    setenv("BOX64_DYNAREC_CALLRET", "1", 0);
    setenv("BOX64_DYNAREC_FORWARD", "512", 0);
    setenv("BOX64_AVX", "1", 0);
    setenv("BOX64_LOG", "0", 0);
    setenv("BOX64_NOBANNER", "1", 0);

    LoadEnvVariables();
    DetectHostCpuFeatures();

    memset(&g_box64_ctx, 0, sizeof(g_box64_ctx));
    my_context = &g_box64_ctx;
    pthread_mutexattr_t mattr;
    pthread_mutexattr_init(&mattr);
    pthread_mutexattr_settype(&mattr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&g_box64_ctx.mutex_lock, &mattr);
    pthread_mutex_init(&g_box64_ctx.mutex_trace, &mattr);
    pthread_mutex_init(&g_box64_ctx.mutex_tls, &mattr);
    pthread_mutex_init(&g_box64_ctx.mutex_thread, &mattr);
    pthread_mutex_init(&g_box64_ctx.mutex_bridge, &mattr);
    pthread_mutex_init(&g_box64_ctx.mutex_dyndump, &mattr);
    pthread_mutexattr_destroy(&mattr);

    g_box64_ctx.db_sizes = rbtree_init("db_sizes");
    init_custommem_helper(my_context);
    InitX64Trace(my_context);

    g_box64_initialized = 1;
    galvan_jit_trace_printf("[BOX64] ARM64 DynaRec Turbo initialized! pagesize=%zu lse=%d aes=%d pmull=%d avx=%d bigblock=%d callret=%d strongmem=%d safeflags=%d nativeflags=%d forward=%d\n",
                            (size_t)box64_pagesize, (int)cpuext.atomics, (int)cpuext.aes,
                            (int)cpuext.pmull, (int)BOX64ENV(avx), (int)BOX64ENV(dynarec_bigblock),
                            (int)BOX64ENV(dynarec_callret), (int)BOX64ENV(dynarec_strongmem),
                            (int)BOX64ENV(dynarec_safeflags), (int)BOX64ENV(dynarec_nativeflags),
                            (int)BOX64ENV(dynarec_forward));
    return 0;
}

void galvan_box64_register_mem(uintptr_t addr, size_t size, uint32_t prot) {
    if (!addr || !size) return;
    setProtection(addr, size, prot);
}

void galvan_box64_unregister_mem(uintptr_t addr, size_t size) {
    if (!addr || !size) return;
    cleanDBFromAddressRange(addr, size, 1);
    freeProtection(addr, size);
}

void galvan_box64_write_bridge(void *bridge_dst, GalvanBox64ThunkFn wrapper, uintptr_t thunk_va) {
    onebridge_t *b = (onebridge_t *)bridge_dst;
    memset(b, 0, sizeof(*b));
    b->CC = 0xCC;
    b->S  = 'S';
    b->C  = 'C';
    b->w  = (wrapper_t)wrapper;
    b->f  = thunk_va;
    b->C3 = 0xC3;
}

void galvan_box64_write_exit_sentinel(void *sentinel_dst) {
    uint8_t *p = (uint8_t *)sentinel_dst;
    memset(p, 0, 16);
    p[0] = 0xCC;
    p[1] = 'S';
    p[2] = 'C';
    /* 8 zero bytes -> Box64 Exit x64 Emu */
}

x64emu_t *galvan_box64_new_emu(uintptr_t start_rip, uintptr_t stack_base, size_t stack_size,
                               uintptr_t teb_gs_base) {
    x64emu_t *emu = NewX64Emu(my_context, start_rip, stack_base, (int)stack_size, 0);
    if (!emu) return NULL;
    SetupX64Emu(emu, NULL);
    emu->segs[_CS] = 0x33;
    emu->segs[_DS] = 0x2b;
    emu->segs[_ES] = 0x2b;
    emu->segs[_SS] = 0x2b;
    emu->segs[_FS] = 0;
    emu->segs[_GS] = 0x2b;
    emu->segs_offs[_GS] = teb_gs_base;
    emu->segs_offs[_FS] = 0;
    emu->mxcsr.x32 = 0x1F80;
    emu->cw.x16 = 0x037F;
    return emu;
}

void galvan_box64_free_emu(x64emu_t *emu) {
    if (!emu) return;
    x64emu_t *p = emu;
    FreeX64Emu(&p);
}

void galvan_box64_emu_to_ctx(const x64emu_t *emu, GalvanCpuContext *ctx) {
    ctx->rax = emu->regs[_AX].q[0];
    ctx->rcx = emu->regs[_CX].q[0];
    ctx->rdx = emu->regs[_DX].q[0];
    ctx->rbx = emu->regs[_BX].q[0];
    ctx->rsp = emu->regs[_SP].q[0];
    ctx->rbp = emu->regs[_BP].q[0];
    ctx->rsi = emu->regs[_SI].q[0];
    ctx->rdi = emu->regs[_DI].q[0];
    ctx->r8  = emu->regs[_R8].q[0];
    ctx->r9  = emu->regs[_R9].q[0];
    ctx->r10 = emu->regs[_R10].q[0];
    ctx->r11 = emu->regs[_R11].q[0];
    ctx->r12 = emu->regs[_R12].q[0];
    ctx->r13 = emu->regs[_R13].q[0];
    ctx->r14 = emu->regs[_R14].q[0];
    ctx->r15 = emu->regs[_R15].q[0];
    ctx->rip = emu->ip.q[0];
    ctx->rflags = emu->eflags.x64;
    memcpy(&ctx->xmm[0], &emu->xmm[0], 16);
    memcpy(&ctx->xmm[1], &emu->xmm[1], 16);
    memcpy(&ctx->xmm[2], &emu->xmm[2], 16);
    memcpy(&ctx->xmm[3], &emu->xmm[3], 16);
}

void galvan_box64_ctx_to_emu(x64emu_t *emu, const GalvanCpuContext *ctx) {
    emu->regs[_AX].q[0]  = ctx->rax;
    emu->regs[_CX].q[0]  = ctx->rcx;
    emu->regs[_DX].q[0]  = ctx->rdx;
    emu->regs[_BX].q[0]  = ctx->rbx;
    emu->regs[_SP].q[0]  = ctx->rsp;
    emu->regs[_BP].q[0]  = ctx->rbp;
    emu->regs[_SI].q[0]  = ctx->rsi;
    emu->regs[_DI].q[0]  = ctx->rdi;
    emu->regs[_R8].q[0]  = ctx->r8;
    emu->regs[_R9].q[0]  = ctx->r9;
    emu->regs[_R10].q[0] = ctx->r10;
    emu->regs[_R11].q[0] = ctx->r11;
    emu->regs[_R12].q[0] = ctx->r12;
    emu->regs[_R13].q[0] = ctx->r13;
    emu->regs[_R14].q[0] = ctx->r14;
    emu->regs[_R15].q[0] = ctx->r15;
    emu->eflags.x64      = ctx->rflags;
    memcpy(&emu->xmm[0], &ctx->xmm[0], 16);
}

void galvan_box64_set_regs(x64emu_t *emu, uint64_t rip, uint64_t rsp, uint64_t rbp, uint64_t rcx) {
    emu->ip.q[0] = rip;
    emu->regs[_SP].q[0] = rsp;
    emu->regs[_BP].q[0] = rbp;
    emu->regs[_CX].q[0] = rcx;
}

uint64_t galvan_box64_get_rip(const x64emu_t *emu) { return emu->ip.q[0]; }
uint64_t galvan_box64_get_rax(const x64emu_t *emu) { return emu->regs[_AX].q[0]; }
void galvan_box64_set_quit(x64emu_t *emu, int quit) { emu->quit = quit; }
int  galvan_box64_get_quit(const x64emu_t *emu) { return emu->quit; }

uint64_t *galvan_box64_regs_ptr(x64emu_t *emu) { return &emu->regs[0].q[0]; }
void     *galvan_box64_xmm_ptr(x64emu_t *emu, int idx) { return &emu->xmm[idx & 15]; }

void galvan_box64_run(x64emu_t *emu) {
    DynaRun(emu);
}

static _Atomic uint64_t g_sigbus_handled = 0;
static _Atomic uint64_t g_sigsegv_handled = 0;
uint64_t galvan_box64_sigbus_count(void) { return atomic_load_explicit(&g_sigbus_handled, memory_order_relaxed); }
uint64_t galvan_box64_sigsegv_count(void) { return atomic_load_explicit(&g_sigsegv_handled, memory_order_relaxed); }

uint64_t galvan_box64_pc_to_x64(uintptr_t arm64_pc) {
    if (arm64_pc < 0x10000) return 0;
    dynablock_t *db = FindDynablockFromNativeAddress((void *)arm64_pc);
    if (!db) return 0;
    return (uint64_t)getX64Address(db, arm64_pc);
}

int galvan_box64_handle_signal(int sig, void *siginfo_ptr, void *ucntx) {
    siginfo_t *info = (siginfo_t *)siginfo_ptr;
    if (!info || !ucntx) return 0;
#ifdef __aarch64__
    ucontext_t *p = (ucontext_t *)ucntx;
    void *pc = (void *)p->uc_mcontext.pc;
    void *addr = info->si_addr;
    if (sig == SIGBUS && addr != pc) {
        struct fpsimd_context *fpsimd = NULL;
        struct _aarch64_ctx *ff = (struct _aarch64_ctx *)p->uc_mcontext.__reserved;
        while (ff->magic && !fpsimd) {
            if (ff->magic == FPSIMD_MAGIC)
                fpsimd = (struct fpsimd_context *)ff;
            else if (ff->size == 0)
                break;
            else
                ff = (struct _aarch64_ctx *)((uintptr_t)ff + ff->size);
        }
        dynablock_t *db = FindDynablockFromNativeAddress(pc);
        uintptr_t x64pc = db ? getX64Address(db, (uintptr_t)pc) : 0;
        static atomic_flag s_sigbus_lock = ATOMIC_FLAG_INIT;
        while (atomic_flag_test_and_set_explicit(&s_sigbus_lock, memory_order_acquire)) {}
        int fixed = sigbus_specialcases(info, ucntx, pc, fpsimd, db, x64pc, 0);
        atomic_flag_clear_explicit(&s_sigbus_lock, memory_order_release);
        if (fixed) {
            atomic_fetch_add_explicit(&g_sigbus_handled, 1, memory_order_relaxed);
            return 1;
        }
    }
    if (sig == SIGSEGV && addr && info->si_code == SEGV_ACCERR) {
        uint32_t prot = getProtection((uintptr_t)addr);
        if (prot & (PROT_DYNAREC | PROT_DYNAREC_R)) {
            unprotectDB((uintptr_t)addr, 1, 1);
            atomic_fetch_add_explicit(&g_sigsegv_handled, 1, memory_order_relaxed);
            return 1;
        }
    }
#endif
    return 0;
}
