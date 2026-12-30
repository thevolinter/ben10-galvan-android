#include "x64_exec.h"
#include "dispatch.h"
#include "teb.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <time.h>
#include <signal.h>
#include <setjmp.h>

static __thread sigjmp_buf t_fault_jmp;
static __thread volatile sig_atomic_t t_fault_armed = 0;
static __thread uint64_t t_fault_addr = 0;
static __thread int t_fault_sig = 0;

static void galvan_x64_fault_handler(int sig, siginfo_t *si, void *ucontext) {
    (void)ucontext;
    if (t_fault_armed) {
        t_fault_armed = 0;
        t_fault_sig = sig;
        t_fault_addr = si ? (uint64_t)(uintptr_t)si->si_addr : 0ULL;
        siglongjmp(t_fault_jmp, 1);
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

#define FLAG_DF (1ULL << 10)
#define FLAG_PF (1ULL << 2)

static inline uint8_t  mem_rd8(uint64_t a)  { uint8_t  v; memcpy(&v, (const void *)(uintptr_t)a, 1); return v; }
static inline uint16_t mem_rd16(uint64_t a) { uint16_t v; memcpy(&v, (const void *)(uintptr_t)a, 2); return v; }
static inline uint32_t mem_rd32(uint64_t a) { uint32_t v; memcpy(&v, (const void *)(uintptr_t)a, 4); return v; }
static inline uint64_t mem_rd64(uint64_t a) { uint64_t v; memcpy(&v, (const void *)(uintptr_t)a, 8); return v; }

static inline void mem_wr8(uint64_t a, uint8_t v)   { memcpy((void *)(uintptr_t)a, &v, 1); }
static inline void mem_wr16(uint64_t a, uint16_t v) { memcpy((void *)(uintptr_t)a, &v, 2); }
static inline void mem_wr32(uint64_t a, uint32_t v) { memcpy((void *)(uintptr_t)a, &v, 4); }
static inline void mem_wr64(uint64_t a, uint64_t v) { memcpy((void *)(uintptr_t)a, &v, 8); }

static inline uint64_t mem_rd(uint64_t a, int sz) {
    switch (sz) {
        case 1: return mem_rd8(a);
        case 2: return mem_rd16(a);
        case 4: return mem_rd32(a);
        default: return mem_rd64(a);
    }
}

static inline void mem_wr(uint64_t a, uint64_t v, int sz) {
    switch (sz) {
        case 1: mem_wr8(a, (uint8_t)v); break;
        case 2: mem_wr16(a, (uint16_t)v); break;
        case 4: mem_wr32(a, (uint32_t)v); break;
        default: mem_wr64(a, v); break;
    }
}

static inline uint64_t *gpr_ptr(GalvanCpuContext *c, int idx) {
    switch (idx & 15) {
        case 0:  return &c->rax;
        case 1:  return &c->rcx;
        case 2:  return &c->rdx;
        case 3:  return &c->rbx;
        case 4:  return &c->rsp;
        case 5:  return &c->rbp;
        case 6:  return &c->rsi;
        case 7:  return &c->rdi;
        case 8:  return &c->r8;
        case 9:  return &c->r9;
        case 10: return &c->r10;
        case 11: return &c->r11;
        case 12: return &c->r12;
        case 13: return &c->r13;
        case 14: return &c->r14;
        default: return &c->r15;
    }
}

static inline uint64_t get_reg(GalvanCpuContext *c, int idx, int sz, int has_rex) {
    if (sz == 1 && !has_rex && idx >= 4 && idx <= 7) {
        return (*gpr_ptr(c, idx - 4) >> 8) & 0xFFULL;
    }
    uint64_t v = *gpr_ptr(c, idx);
    if (sz == 1) return v & 0xFFULL;
    if (sz == 2) return v & 0xFFFFULL;
    if (sz == 4) return v & 0xFFFFFFFFULL;
    return v;
}

static inline void set_reg(GalvanCpuContext *c, int idx, uint64_t v, int sz, int has_rex) {
    if (sz == 1 && !has_rex && idx >= 4 && idx <= 7) {
        uint64_t *p = gpr_ptr(c, idx - 4);
        *p = (*p & ~0xFF00ULL) | ((v & 0xFFULL) << 8);
        return;
    }
    uint64_t *p = gpr_ptr(c, idx);
    if (sz == 1)      *p = (*p & ~0xFFULL) | (v & 0xFFULL);
    else if (sz == 2) *p = (*p & ~0xFFFFULL) | (v & 0xFFFFULL);
    else if (sz == 4) *p = v & 0xFFFFFFFFULL;
    else              *p = v;
}

static inline uint64_t mask_sz(int sz) {
    if (sz == 1) return 0xFFULL;
    if (sz == 2) return 0xFFFFULL;
    if (sz == 4) return 0xFFFFFFFFULL;
    return ~0ULL;
}

static inline uint64_t sign_bit(int sz) {
    return 1ULL << (sz * 8 - 1);
}

static inline int64_t sext(uint64_t v, int sz) {
    if (sz == 1) return (int64_t)(int8_t)v;
    if (sz == 2) return (int64_t)(int16_t)v;
    if (sz == 4) return (int64_t)(int32_t)v;
    return (int64_t)v;
}

static inline int parity_even(uint8_t b) {
    return (__builtin_popcount((unsigned)b) & 1) == 0;
}

static inline void set_flags_logic(GalvanCpuContext *c, uint64_t res, int sz) {
    uint64_t m = mask_sz(sz);
    res &= m;
    c->rflags &= ~(FLAG_CF | FLAG_OF | FLAG_ZF | FLAG_SF | FLAG_PF);
    if (res == 0) c->rflags |= FLAG_ZF;
    if (res & sign_bit(sz)) c->rflags |= FLAG_SF;
    if (parity_even((uint8_t)res)) c->rflags |= FLAG_PF;
}

static inline void set_flags_add(GalvanCpuContext *c, uint64_t a, uint64_t b, uint64_t carry_in, uint64_t res, int sz) {
    uint64_t m = mask_sz(sz);
    uint64_t sb = sign_bit(sz);
    a &= m; b &= m; res &= m;
    c->rflags &= ~(FLAG_CF | FLAG_OF | FLAG_ZF | FLAG_SF | FLAG_PF);
    if (res == 0) c->rflags |= FLAG_ZF;
    if (res & sb) c->rflags |= FLAG_SF;
    if (parity_even((uint8_t)res)) c->rflags |= FLAG_PF;
    if (sz == 8) {
        if (res < a || (carry_in && res == a)) c->rflags |= FLAG_CF;
    } else {
        if ((a + b + carry_in) > m) c->rflags |= FLAG_CF;
    }
    if (~(a ^ b) & (a ^ res) & sb) c->rflags |= FLAG_OF;
}

static inline void set_flags_sub(GalvanCpuContext *c, uint64_t a, uint64_t b, uint64_t borrow_in, uint64_t res, int sz) {
    uint64_t m = mask_sz(sz);
    uint64_t sb = sign_bit(sz);
    a &= m; b &= m; res &= m;
    c->rflags &= ~(FLAG_CF | FLAG_OF | FLAG_ZF | FLAG_SF | FLAG_PF);
    if (res == 0) c->rflags |= FLAG_ZF;
    if (res & sb) c->rflags |= FLAG_SF;
    if (parity_even((uint8_t)res)) c->rflags |= FLAG_PF;
    if (a < b || (borrow_in && a == b)) c->rflags |= FLAG_CF;
    if ((a ^ b) & (a ^ res) & sb) c->rflags |= FLAG_OF;
}

static inline int eval_cc(const GalvanCpuContext *c, int cc) {
    int cf = (c->rflags & FLAG_CF) != 0;
    int pf = (c->rflags & FLAG_PF) != 0;
    int zf = (c->rflags & FLAG_ZF) != 0;
    int sf = (c->rflags & FLAG_SF) != 0;
    int of = (c->rflags & FLAG_OF) != 0;
    switch (cc & 0xF) {
        case 0x0: return of;
        case 0x1: return !of;
        case 0x2: return cf;
        case 0x3: return !cf;
        case 0x4: return zf;
        case 0x5: return !zf;
        case 0x6: return cf || zf;
        case 0x7: return !cf && !zf;
        case 0x8: return sf;
        case 0x9: return !sf;
        case 0xA: return pf;
        case 0xB: return !pf;
        case 0xC: return sf != of;
        case 0xD: return sf == of;
        case 0xE: return zf || (sf != of);
        default:  return !zf && (sf == of);
    }
}

static uint64_t do_alu(GalvanCpuContext *c, int op, uint64_t dst, uint64_t src, int sz, int *write_back) {
    uint64_t m = mask_sz(sz);
    dst &= m; src &= m;
    uint64_t res = dst;
    *write_back = 1;
    switch (op & 7) {
        case 0: res = (dst + src) & m; set_flags_add(c, dst, src, 0, res, sz); break;
        case 1: res = (dst | src) & m; set_flags_logic(c, res, sz); break;
        case 2: {
            uint64_t cf = (c->rflags & FLAG_CF) ? 1ULL : 0ULL;
            res = (dst + src + cf) & m;
            set_flags_add(c, dst, src, cf, res, sz);
            break;
        }
        case 3: {
            uint64_t cf = (c->rflags & FLAG_CF) ? 1ULL : 0ULL;
            res = (dst - src - cf) & m;
            set_flags_sub(c, dst, src, cf, res, sz);
            break;
        }
        case 4: res = (dst & src) & m; set_flags_logic(c, res, sz); break;
        case 5: res = (dst - src) & m; set_flags_sub(c, dst, src, 0, res, sz); break;
        case 6: res = (dst ^ src) & m; set_flags_logic(c, res, sz); break;
        case 7: res = (dst - src) & m; set_flags_sub(c, dst, src, 0, res, sz); *write_back = 0; break;
    }
    return res;
}

typedef struct {
    int      is_reg;
    int      reg_idx;
    uint64_t addr;
} ModRmTarget;

static void decode_modrm(GalvanX64ExecState *st, uint64_t *rip, uint8_t rex, int seg_gs,
                         int *out_reg, ModRmTarget *out_rm) {
    uint8_t modrm = mem_rd8((*rip)++);
    int mod = (modrm >> 6) & 3;
    int reg = ((modrm >> 3) & 7) | ((rex & 4) ? 8 : 0);
    int rm  = (modrm & 7) | ((rex & 1) ? 8 : 0);
    *out_reg = reg;

    if (mod == 3) {
        out_rm->is_reg = 1;
        out_rm->reg_idx = rm;
        out_rm->addr = 0;
        return;
    }
    out_rm->is_reg = 0;
    out_rm->reg_idx = 0;

    uint64_t ea = 0;
    int rm_low = modrm & 7;
    if (rm_low == 4) {
        uint8_t sib = mem_rd8((*rip)++);
        int scale = 1 << ((sib >> 6) & 3);
        int index = ((sib >> 3) & 7) | ((rex & 2) ? 8 : 0);
        int base  = (sib & 7) | ((rex & 1) ? 8 : 0);
        uint64_t base_val = 0;
        if ((sib & 7) == 5 && mod == 0) {
            base_val = (uint64_t)(int64_t)(int32_t)mem_rd32(*rip);
            *rip += 4;
        } else {
            base_val = *gpr_ptr(&st->ctx, base);
        }
        uint64_t idx_val = (index == 4) ? 0 : (*gpr_ptr(&st->ctx, index) * (uint64_t)scale);
        ea = base_val + idx_val;
    } else if (rm_low == 5 && mod == 0) {
        int32_t disp = (int32_t)mem_rd32(*rip);
        *rip += 4;
        ea = *rip + (uint64_t)(int64_t)disp;
    } else {
        ea = *gpr_ptr(&st->ctx, rm);
    }

    if (mod == 1) {
        int8_t d8 = (int8_t)mem_rd8((*rip)++);
        ea += (uint64_t)(int64_t)d8;
    } else if (mod == 2) {
        int32_t d32 = (int32_t)mem_rd32(*rip);
        *rip += 4;
        ea += (uint64_t)(int64_t)d32;
    }

    if (seg_gs) {
        ea = (uint64_t)(uintptr_t)st->win_teb + (ea & 0xFFFu);
    }
    out_rm->addr = ea;
}

static inline int is_rip_rel(uint8_t modrm) {
    return ((modrm >> 6) == 0) && ((modrm & 7) == 5);
}

static void push64(GalvanCpuContext *c, uint64_t v) {
    c->rsp -= 8;
    mem_wr64(c->rsp, v);
}

static uint64_t pop64(GalvanCpuContext *c) {
    uint64_t v = mem_rd64(c->rsp);
    c->rsp += 8;
    return v;
}

static int handle_iat_transfer(GalvanX64ExecState *st, uint64_t target, int is_call, uint64_t ret_rip) {
    const char *name = galvan_dispatch_name(target);
    st->iat_call_count++;
    if (name) {
        snprintf(st->last_iat_name, sizeof(st->last_iat_name), "%s", name);
    } else {
        snprintf(st->last_iat_name, sizeof(st->last_iat_name), "IAT@0x%llx", (unsigned long long)target);
    }

    uint64_t a0 = st->ctx.rcx, a1 = st->ctx.rdx, a2 = st->ctx.r8, a3 = st->ctx.r9;
    int rc = galvan_dispatch_call(&st->ctx, target);
    if (st->trace_fp) {
        fprintf(st->trace_fp, "[insn=%llu] %s %s (rcx=0x%llx rdx=0x%llx r8=0x%llx r9=0x%llx) -> rax=0x%llx (rc=%d)\n",
                (unsigned long long)st->insn_count,
                is_call ? "CALL" : "JMP ",
                st->last_iat_name,
                (unsigned long long)a0, (unsigned long long)a1,
                (unsigned long long)a2, (unsigned long long)a3,
                (unsigned long long)st->ctx.rax, rc);
        fflush(st->trace_fp);
    }
    if (rc != 0) {
        st->halt_reason = X64_HALT_UNRESOLVED_IAT;
        snprintf(st->halt_detail, sizeof(st->halt_detail), "Unresolved IAT 0x%llx", (unsigned long long)target);
        return -1;
    }
    if (st->ctx.halted) {
        st->halt_reason = X64_HALT_EXIT;
        snprintf(st->halt_detail, sizeof(st->halt_detail), "Process exited (code=%d)", st->ctx.exit_code);
        return -1;
    }
    if (is_call) {
        st->ctx.rip = ret_rip;
    } else {
        st->ctx.rip = pop64(&st->ctx);
    }
    return 0;
}

static void init_win_teb_peb(GalvanX64ExecState *st, uint64_t image_base) {
    memset(st->win_teb, 0, sizeof(st->win_teb));
    memset(st->win_peb, 0, sizeof(st->win_peb));

    uint64_t teb_va = (uint64_t)(uintptr_t)st->win_teb;
    uint64_t peb_va = (uint64_t)(uintptr_t)st->win_peb;
    uint64_t stack_top = (uint64_t)(uintptr_t)(st->stack_mem + st->stack_size);
    uint64_t stack_bot = (uint64_t)(uintptr_t)st->stack_mem;

    mem_wr64(teb_va + 0x08, stack_top);
    mem_wr64(teb_va + 0x10, stack_bot);
    mem_wr64(teb_va + 0x30, teb_va);
    mem_wr32(teb_va + 0x40, 1000u);
    mem_wr32(teb_va + 0x48, 1001u);
    mem_wr64(teb_va + 0x58, teb_va + 0x800);
    if (st->static_tls_mem) {
        uint64_t tls_va = (uint64_t)(uintptr_t)st->static_tls_mem;
        mem_wr64(teb_va + 0x800, tls_va); // Static TLS slot 0 (_tls_index = 0)
    }
    mem_wr64(teb_va + 0x60, peb_va);
    mem_wr32(teb_va + 0x68, 0u);

    mem_wr8(peb_va + 0x02, 0u);
    mem_wr64(peb_va + 0x10, image_base);
    mem_wr32(peb_va + 0xB8, 8u);
}

int galvan_x64_init_raw(GalvanX64ExecState *st, uint64_t entry_rip,
                        uint64_t thunk_base, uint64_t thunk_count,
                        const char *trace_log_path) {
    memset(st, 0, sizeof(*st));
    st->stack_size = GALVAN_X64_STACK_SIZE;
    void *stk = mmap(NULL, st->stack_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (stk == MAP_FAILED) return -1;
    st->stack_mem = (uint8_t *)stk;
    st->static_tls_size = 0x10000u;
    void *tls_buf = mmap(NULL, st->static_tls_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (tls_buf != MAP_FAILED) st->static_tls_mem = (uint8_t *)tls_buf;

    init_win_teb_peb(st, entry_rip);

    uint64_t rsp = ((uint64_t)(uintptr_t)(st->stack_mem + st->stack_size) - 0x1000ULL) & ~0xFULL;
    rsp -= 8;
    mem_wr64(rsp, GALVAN_X64_SENTINEL_RET);

    st->ctx.rsp = rsp;
    st->ctx.rbp = rsp;
    st->ctx.rip = entry_rip;
    st->ctx.rflags = 0x202ULL;
    st->ctx.teb = st->win_teb;
    st->ctx.image_base = entry_rip;

    st->thunk_base = thunk_base;
    st->thunk_end  = thunk_base + thunk_count * 8ULL;
    snprintf(st->last_iat_name, sizeof(st->last_iat_name), "none");
    snprintf(st->halt_detail, sizeof(st->halt_detail), "ready");

    if (trace_log_path && trace_log_path[0]) {
        st->trace_fp = fopen(trace_log_path, "w");
        if (st->trace_fp) {
            fprintf(st->trace_fp, "=== Galvan Native ARM64 x86-64 Execution Trace (v1.0) ===\n");
            fprintf(st->trace_fp, "EntryRIP=0x%llx RSP=0x%llx ThunkBase=0x%llx..0x%llx\n",
                    (unsigned long long)entry_rip, (unsigned long long)rsp,
                    (unsigned long long)st->thunk_base, (unsigned long long)st->thunk_end);
            fflush(st->trace_fp);
        }
    }
    return 0;
}

int galvan_x64_init(GalvanX64ExecState *st, const GalvanPeImage *pe,
                    uint64_t thunk_base, uint64_t thunk_count,
                    const char *trace_log_path) {
    if (!pe || !pe->mapped_base) return -1;
    uint64_t entry_rip = (uint64_t)(uintptr_t)(pe->mapped_base + pe->entry_rva);
    int rc = galvan_x64_init_raw(st, entry_rip, thunk_base, thunk_count, trace_log_path);
    if (rc != 0) return rc;
    st->image_mapped_start = (uint64_t)(uintptr_t)pe->mapped_base;
    st->image_mapped_end   = st->image_mapped_start + pe->size_of_image;
    st->ctx.image_base     = st->image_mapped_start;
    // Grow static TLS block if PE32+ .tls directory requires more than 64 KB
    if (pe->tls_block_size > st->static_tls_size) {
        size_t new_sz = ((size_t)pe->tls_block_size + 0xFFFu) & ~0xFFFu;
        void *new_tls = mmap(NULL, new_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (new_tls != MAP_FAILED) {
            if (st->static_tls_mem) munmap(st->static_tls_mem, st->static_tls_size);
            st->static_tls_mem = (uint8_t *)new_tls;
            st->static_tls_size = new_sz;
        }
    }
    // Copy initial .tls raw template from mapped PE image into static TLS block
    if (st->static_tls_mem && pe->tls_start_va && pe->tls_end_va > pe->tls_start_va) {
        uint64_t raw_sz = pe->tls_end_va - pe->tls_start_va;
        uint64_t src_rva = pe->tls_start_va - pe->image_base;
        if (src_rva + raw_sz <= pe->size_of_image && raw_sz <= st->static_tls_size) {
            memcpy(st->static_tls_mem, pe->mapped_base + src_rva, (size_t)raw_sz);
        }
    }
    // Write _tls_index = 0 into the PE's AddressOfIndex variable
    if (pe->tls_index_va && pe->tls_index_va >= pe->image_base) {
        uint64_t idx_rva = pe->tls_index_va - pe->image_base;
        if (idx_rva + 4 <= pe->size_of_image) {
            uint32_t zero_idx = 0u;
            memcpy(pe->mapped_base + idx_rva, &zero_idx, 4);
        }
    }
    init_win_teb_peb(st, st->image_mapped_start);
    if (st->trace_fp) {
        fprintf(st->trace_fp, "StaticTLS=0x%llx (%zu bytes, pe_tls_dir=0x%x, zero_fill=%u)\n",
                (unsigned long long)(uintptr_t)st->static_tls_mem,
                st->static_tls_size, pe->tls_dir_rva, pe->tls_zero_fill);
        fflush(st->trace_fp);
    }
    return 0;
}

static void record_unimpl(GalvanX64ExecState *st, uint64_t start_rip, const char *tag) {
    st->halt_reason = X64_HALT_UNIMPL_OP;
    st->unimpl_rip = start_rip;
    memcpy(st->unimpl_bytes, (const void *)(uintptr_t)start_rip, 8);
    uint64_t rva = (st->image_mapped_start && start_rip >= st->image_mapped_start && start_rip < st->image_mapped_end)
                 ? (start_rip - st->image_mapped_start) : 0;
    snprintf(st->halt_detail, sizeof(st->halt_detail),
             "Unimpl %s @ RVA 0x%llx [%02X %02X %02X %02X %02X %02X]",
             tag, (unsigned long long)rva,
             st->unimpl_bytes[0], st->unimpl_bytes[1], st->unimpl_bytes[2],
             st->unimpl_bytes[3], st->unimpl_bytes[4], st->unimpl_bytes[5]);
    if (st->trace_fp) {
        fprintf(st->trace_fp, "[HALT insn=%llu] %s (RIP=0x%llx)\n",
                (unsigned long long)st->insn_count, st->halt_detail, (unsigned long long)start_rip);
        fflush(st->trace_fp);
    }
}

static void load_xmm_rm(const GalvanX64ExecState *st, const ModRmTarget *rm, XmmReg *out) {
    if (rm->is_reg) *out = st->ctx.xmm[rm->reg_idx];
    else memcpy(out, (const void *)(uintptr_t)rm->addr, 16);
}

static int galvan_x64_run_inner(GalvanX64ExecState *st, uint64_t max_insns) {
    if (!st || !st->stack_mem) return -1;
    if (st->halt_reason != X64_HALT_NONE && st->halt_reason != X64_HALT_STEP_LIMIT) {
        return st->halt_reason;
    }
    st->halt_reason = X64_HALT_NONE;

    for (uint64_t step = 0; step < max_insns; step++) {
        uint64_t start_rip = st->ctx.rip;
        st->last_rip = start_rip;

        if (start_rip == GALVAN_X64_SENTINEL_RET) {
            st->halt_reason = X64_HALT_RETURNED;
            snprintf(st->halt_detail, sizeof(st->halt_detail), "Entry returned (rax=0x%llx)",
                     (unsigned long long)st->ctx.rax);
            if (st->trace_fp) {
                fprintf(st->trace_fp, "[DONE insn=%llu] %s\n",
                        (unsigned long long)st->insn_count, st->halt_detail);
                fflush(st->trace_fp);
            }
            return st->halt_reason;
        }
        if (start_rip >= st->thunk_base && start_rip < st->thunk_end) {
            if (handle_iat_transfer(st, start_rip, 0, 0) != 0) return st->halt_reason;
            continue;
        }
        if (start_rip < 0x10000ULL) {
            st->halt_reason = X64_HALT_FAULT;
            snprintf(st->halt_detail, sizeof(st->halt_detail), "Null/low RIP 0x%llx",
                     (unsigned long long)start_rip);
            if (st->trace_fp) {
                fprintf(st->trace_fp, "[FAULT insn=%llu] %s\n",
                        (unsigned long long)st->insn_count, st->halt_detail);
                fflush(st->trace_fp);
            }
            return st->halt_reason;
        }

        uint64_t rip = start_rip;
        int pfx66 = 0, pfxF2 = 0, pfxF3 = 0, seg_gs = 0;
        uint8_t rex = 0;
        int has_rex = 0;

        for (int p = 0; p < 12; p++) {
            uint8_t b = mem_rd8(rip);
            if (b == 0x66)      { pfx66 = 1; rip++; }
            else if (b == 0x67) { rip++; }
            else if (b == 0xF0) { rip++; }
            else if (b == 0xF2) { pfxF2 = 1; rip++; }
            else if (b == 0xF3) { pfxF3 = 1; rip++; }
            else if (b == 0x65) { seg_gs = 1; rip++; }
            else if (b == 0x64 || b == 0x2E || b == 0x3E || b == 0x26 || b == 0x36) { rip++; }
            else if ((b & 0xF0) == 0x40) { rex = b; has_rex = 1; rip++; break; }
            else break;
        }

        int op_sz = (rex & 8) ? 8 : (pfx66 ? 2 : 4);
        uint8_t op = mem_rd8(rip++);
        st->insn_count++;

        // ALU r/m, r & r, r/m & AL/rAX, imm (0x00..0x3D)
        if (op < 0x40 && (op & 7) <= 5) {
            int alu_op = (op >> 3) & 7;
            int sub = op & 7;
            if (sub <= 3) {
                int sz = (sub == 0 || sub == 2) ? 1 : op_sz;
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                int wb = 0;
                if (sub == 0 || sub == 1) {
                    uint64_t dst = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                    uint64_t src = get_reg(&st->ctx, reg, sz, has_rex);
                    uint64_t res = do_alu(&st->ctx, alu_op, dst, src, sz, &wb);
                    if (wb) {
                        if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, res, sz, has_rex);
                        else mem_wr(rm.addr, res, sz);
                    }
                } else {
                    uint64_t dst = get_reg(&st->ctx, reg, sz, has_rex);
                    uint64_t src = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                    uint64_t res = do_alu(&st->ctx, alu_op, dst, src, sz, &wb);
                    if (wb) set_reg(&st->ctx, reg, res, sz, has_rex);
                }
            } else {
                int sz = (sub == 4) ? 1 : op_sz;
                uint64_t imm = 0;
                if (sz == 1)      { imm = mem_rd8(rip); rip += 1; }
                else if (sz == 2) { imm = mem_rd16(rip); rip += 2; }
                else              { imm = (uint64_t)(int64_t)(int32_t)mem_rd32(rip); rip += 4; }
                int wb = 0;
                uint64_t dst = get_reg(&st->ctx, 0, sz, has_rex);
                uint64_t res = do_alu(&st->ctx, alu_op, dst, imm, sz, &wb);
                if (wb) set_reg(&st->ctx, 0, res, sz, has_rex);
            }
            st->ctx.rip = rip;
            continue;
        }

        // PUSH r64 (0x50..0x57)
        if (op >= 0x50 && op <= 0x57) {
            int r = (op - 0x50) | ((rex & 1) ? 8 : 0);
            push64(&st->ctx, *gpr_ptr(&st->ctx, r));
            st->ctx.rip = rip;
            continue;
        }
        // POP r64 (0x58..0x5F)
        if (op >= 0x58 && op <= 0x5F) {
            int r = (op - 0x58) | ((rex & 1) ? 8 : 0);
            *gpr_ptr(&st->ctx, r) = pop64(&st->ctx);
            st->ctx.rip = rip;
            continue;
        }
        // MOVSXD r64, r/m32 (0x63)
        if (op == 0x63) {
            int reg; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
            uint32_t v = (uint32_t)(rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, 4, has_rex) : mem_rd32(rm.addr));
            set_reg(&st->ctx, reg, (uint64_t)(int64_t)(int32_t)v, op_sz, has_rex);
            st->ctx.rip = rip;
            continue;
        }
        // PUSH imm32 / imm8 (0x68, 0x6A)
        if (op == 0x68) {
            int32_t imm = (int32_t)mem_rd32(rip); rip += 4;
            push64(&st->ctx, (uint64_t)(int64_t)imm);
            st->ctx.rip = rip;
            continue;
        }
        if (op == 0x6A) {
            int8_t imm = (int8_t)mem_rd8(rip++);
            push64(&st->ctx, (uint64_t)(int64_t)imm);
            st->ctx.rip = rip;
            continue;
        }
        // IMUL r, r/m, imm32 / imm8 (0x69, 0x6B)
        if (op == 0x69 || op == 0x6B) {
            uint8_t mrm_peek = mem_rd8(rip);
            int reg; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
            int imm_sz = (op == 0x6B) ? 1 : (op_sz == 2 ? 2 : 4);
            if (!rm.is_reg && is_rip_rel(mrm_peek)) rm.addr += (uint64_t)imm_sz;
            int64_t imm = (op == 0x6B) ? (int64_t)(int8_t)mem_rd8(rip++)
                        : (op_sz == 2 ? (int64_t)(int16_t)mem_rd16(rip) : (int64_t)(int32_t)mem_rd32(rip));
            if (op == 0x69) rip += (uint64_t)(op_sz == 2 ? 2 : 4);
            uint64_t src = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, op_sz, has_rex) : mem_rd(rm.addr, op_sz);
            int64_t res = sext(src, op_sz) * imm;
            set_reg(&st->ctx, reg, (uint64_t)res, op_sz, has_rex);
            st->ctx.rip = rip;
            continue;
        }
        // Jcc rel8 (0x70..0x7F)
        if (op >= 0x70 && op <= 0x7F) {
            int8_t rel = (int8_t)mem_rd8(rip++);
            st->ctx.rip = eval_cc(&st->ctx, op & 0xF) ? (rip + (uint64_t)(int64_t)rel) : rip;
            continue;
        }
        // Group 1 ALU r/m, imm (0x80, 0x81, 0x83)
        if (op == 0x80 || op == 0x81 || op == 0x83) {
            int sz = (op == 0x80) ? 1 : op_sz;
            int imm_sz = (op == 0x81) ? (sz == 2 ? 2 : 4) : 1;
            uint8_t mrm_peek = mem_rd8(rip);
            int alu_op; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &alu_op, &rm);
            if (!rm.is_reg && is_rip_rel(mrm_peek)) rm.addr += (uint64_t)imm_sz;
            uint64_t imm = 0;
            if (imm_sz == 1)      { imm = (uint64_t)(int64_t)(int8_t)mem_rd8(rip); rip += 1; }
            else if (imm_sz == 2) { imm = (uint64_t)(int64_t)(int16_t)mem_rd16(rip); rip += 2; }
            else                  { imm = (uint64_t)(int64_t)(int32_t)mem_rd32(rip); rip += 4; }
            uint64_t dst = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
            int wb = 0;
            uint64_t res = do_alu(&st->ctx, alu_op & 7, dst, imm, sz, &wb);
            if (wb) {
                if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, res, sz, has_rex);
                else mem_wr(rm.addr, res, sz);
            }
            st->ctx.rip = rip;
            continue;
        }
        // TEST r/m, r (0x84, 0x85)
        if (op == 0x84 || op == 0x85) {
            int sz = (op == 0x84) ? 1 : op_sz;
            int reg; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
            uint64_t a = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
            uint64_t b = get_reg(&st->ctx, reg, sz, has_rex);
            set_flags_logic(&st->ctx, a & b, sz);
            st->ctx.rip = rip;
            continue;
        }
        // XCHG r/m, r (0x86, 0x87)
        if (op == 0x86 || op == 0x87) {
            int sz = (op == 0x86) ? 1 : op_sz;
            int reg; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
            uint64_t a = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
            uint64_t b = get_reg(&st->ctx, reg, sz, has_rex);
            set_reg(&st->ctx, reg, a, sz, has_rex);
            if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, b, sz, has_rex);
            else mem_wr(rm.addr, b, sz);
            st->ctx.rip = rip;
            continue;
        }
        // MOV r/m, r & r, r/m (0x88..0x8B)
        if (op >= 0x88 && op <= 0x8B) {
            int sz = (op == 0x88 || op == 0x8A) ? 1 : op_sz;
            int reg; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
            if (op == 0x88 || op == 0x89) {
                uint64_t v = get_reg(&st->ctx, reg, sz, has_rex);
                if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, v, sz, has_rex);
                else mem_wr(rm.addr, v, sz);
            } else {
                uint64_t v = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                set_reg(&st->ctx, reg, v, sz, has_rex);
            }
            st->ctx.rip = rip;
            continue;
        }
        // LEA r, m (0x8D)
        if (op == 0x8D) {
            int reg; ModRmTarget rm;
            decode_modrm(st, &rip, rex, 0, &reg, &rm);
            set_reg(&st->ctx, reg, rm.addr, op_sz, has_rex);
            st->ctx.rip = rip;
            continue;
        }
        // POP r/m64 (0x8F /0)
        if (op == 0x8F) {
            int reg; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
            uint64_t v = pop64(&st->ctx);
            if (rm.is_reg) *gpr_ptr(&st->ctx, rm.reg_idx) = v;
            else mem_wr64(rm.addr, v);
            st->ctx.rip = rip;
            continue;
        }
        // NOP / XCHG rAX, r (0x90..0x97)
        if (op >= 0x90 && op <= 0x97) {
            int r = (op - 0x90) | ((rex & 1) ? 8 : 0);
            if (r != 0) {
                uint64_t a = get_reg(&st->ctx, 0, op_sz, has_rex);
                uint64_t b = get_reg(&st->ctx, r, op_sz, has_rex);
                set_reg(&st->ctx, 0, b, op_sz, has_rex);
                set_reg(&st->ctx, r, a, op_sz, has_rex);
            }
            st->ctx.rip = rip;
            continue;
        }
        // CBW/CWDE/CDQE (0x98)
        if (op == 0x98) {
            if (op_sz == 8) st->ctx.rax = (uint64_t)(int64_t)(int32_t)st->ctx.rax;
            else if (op_sz == 4) st->ctx.rax = (uint32_t)(int32_t)(int16_t)st->ctx.rax;
            else set_reg(&st->ctx, 0, (uint64_t)(int16_t)(int8_t)st->ctx.rax, 2, has_rex);
            st->ctx.rip = rip;
            continue;
        }
        // CWD/CDQ/CQO (0x99)
        if (op == 0x99) {
            if (op_sz == 8) st->ctx.rdx = ((int64_t)st->ctx.rax < 0) ? ~0ULL : 0ULL;
            else if (op_sz == 4) st->ctx.rdx = ((int32_t)st->ctx.rax < 0) ? 0xFFFFFFFFULL : 0ULL;
            else set_reg(&st->ctx, 2, ((int16_t)st->ctx.rax < 0) ? 0xFFFFULL : 0ULL, 2, has_rex);
            st->ctx.rip = rip;
            continue;
        }
        // PUSHFQ / POPFQ (0x9C, 0x9D)
        if (op == 0x9C) { push64(&st->ctx, st->ctx.rflags); st->ctx.rip = rip; continue; }
        if (op == 0x9D) { st->ctx.rflags = pop64(&st->ctx); st->ctx.rip = rip; continue; }
        // SAHF / LAHF (0x9E, 0x9F)
        if (op == 0x9E) {
            uint8_t ah = (uint8_t)((st->ctx.rax >> 8) & 0xFFu);
            st->ctx.rflags = (st->ctx.rflags & ~0xD5ULL) | (ah & 0xD5ULL);
            st->ctx.rip = rip;
            continue;
        }
        if (op == 0x9F) {
            uint8_t f = (uint8_t)((st->ctx.rflags & 0xD5ULL) | 0x02ULL);
            st->ctx.rax = (st->ctx.rax & ~0xFF00ULL) | ((uint64_t)f << 8);
            st->ctx.rip = rip;
            continue;
        }
        // MOV AL/rAX, moffs64 (0xA0..0xA3)
        if (op >= 0xA0 && op <= 0xA3) {
            int sz = (op == 0xA0 || op == 0xA2) ? 1 : op_sz;
            uint64_t addr = mem_rd64(rip); rip += 8;
            if (seg_gs) addr = (uint64_t)(uintptr_t)st->win_teb + (addr & 0xFFFu);
            if (op == 0xA0 || op == 0xA1) set_reg(&st->ctx, 0, mem_rd(addr, sz), sz, has_rex);
            else mem_wr(addr, get_reg(&st->ctx, 0, sz, has_rex), sz);
            st->ctx.rip = rip;
            continue;
        }
        // String ops: MOVS (A4/A5), CMPS (A6/A7), STOS (AA/AB), SCAS (AE/AF)
        if (op == 0xA4 || op == 0xA5 || op == 0xAA || op == 0xAB ||
            op == 0xA6 || op == 0xA7 || op == 0xAE || op == 0xAF) {
            int sz = (op == 0xA4 || op == 0xAA || op == 0xA6 || op == 0xAE) ? 1 : op_sz;
            int64_t step_dir = (st->ctx.rflags & FLAG_DF) ? -(int64_t)sz : (int64_t)sz;
            uint64_t cnt = (pfxF3 || pfxF2) ? st->ctx.rcx : 1ULL;
            while (cnt > 0) {
                cnt--;
                if (op == 0xA4 || op == 0xA5) {
                    mem_wr(st->ctx.rdi, mem_rd(st->ctx.rsi, sz), sz);
                    st->ctx.rsi = (uint64_t)((int64_t)st->ctx.rsi + step_dir);
                    st->ctx.rdi = (uint64_t)((int64_t)st->ctx.rdi + step_dir);
                } else if (op == 0xAA || op == 0xAB) {
                    mem_wr(st->ctx.rdi, st->ctx.rax, sz);
                    st->ctx.rdi = (uint64_t)((int64_t)st->ctx.rdi + step_dir);
                } else if (op == 0xA6 || op == 0xA7) {
                    uint64_t a = mem_rd(st->ctx.rsi, sz);
                    uint64_t b = mem_rd(st->ctx.rdi, sz);
                    set_flags_sub(&st->ctx, a, b, 0, (a - b) & mask_sz(sz), sz);
                    st->ctx.rsi = (uint64_t)((int64_t)st->ctx.rsi + step_dir);
                    st->ctx.rdi = (uint64_t)((int64_t)st->ctx.rdi + step_dir);
                    if (pfxF3 && !(st->ctx.rflags & FLAG_ZF)) break;
                    if (pfxF2 &&  (st->ctx.rflags & FLAG_ZF)) break;
                } else {
                    uint64_t a = get_reg(&st->ctx, 0, sz, has_rex);
                    uint64_t b = mem_rd(st->ctx.rdi, sz);
                    set_flags_sub(&st->ctx, a, b, 0, (a - b) & mask_sz(sz), sz);
                    st->ctx.rdi = (uint64_t)((int64_t)st->ctx.rdi + step_dir);
                    if (pfxF3 && !(st->ctx.rflags & FLAG_ZF)) break;
                    if (pfxF2 &&  (st->ctx.rflags & FLAG_ZF)) break;
                }
            }
            if (pfxF3 || pfxF2) st->ctx.rcx = cnt;
            st->ctx.rip = rip;
            continue;
        }
        // TEST AL/rAX, imm (0xA8, 0xA9)
        if (op == 0xA8 || op == 0xA9) {
            int sz = (op == 0xA8) ? 1 : op_sz;
            uint64_t imm = (sz == 1) ? mem_rd8(rip++)
                         : (sz == 2 ? mem_rd16(rip) : (uint64_t)(int64_t)(int32_t)mem_rd32(rip));
            if (sz == 2) rip += 2;
            else if (sz >= 4) rip += 4;
            set_flags_logic(&st->ctx, get_reg(&st->ctx, 0, sz, has_rex) & imm, sz);
            st->ctx.rip = rip;
            continue;
        }
        // MOV r8, imm8 (0xB0..0xB7)
        if (op >= 0xB0 && op <= 0xB7) {
            int r = (op - 0xB0) | ((rex & 1) ? 8 : 0);
            uint8_t imm = mem_rd8(rip++);
            set_reg(&st->ctx, r, imm, 1, has_rex);
            st->ctx.rip = rip;
            continue;
        }
        // MOV r, imm (0xB8..0xBF)
        if (op >= 0xB8 && op <= 0xBF) {
            int r = (op - 0xB8) | ((rex & 1) ? 8 : 0);
            uint64_t imm = 0;
            if (op_sz == 8)      { imm = mem_rd64(rip); rip += 8; }
            else if (op_sz == 2) { imm = mem_rd16(rip); rip += 2; }
            else                 { imm = mem_rd32(rip); rip += 4; }
            set_reg(&st->ctx, r, imm, op_sz, has_rex);
            st->ctx.rip = rip;
            continue;
        }
        // Shifts/rotates (0xC0, 0xC1, 0xD0..0xD3)
        if (op == 0xC0 || op == 0xC1 || (op >= 0xD0 && op <= 0xD3)) {
            int sz = (op == 0xC0 || op == 0xD0 || op == 0xD2) ? 1 : op_sz;
            uint8_t mrm_peek = mem_rd8(rip);
            int sub; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &sub, &rm);
            sub &= 7;
            uint32_t cnt = 1;
            if (op == 0xC0 || op == 0xC1) {
                if (!rm.is_reg && is_rip_rel(mrm_peek)) rm.addr += 1;
                cnt = mem_rd8(rip++);
            } else if (op == 0xD2 || op == 0xD3) {
                cnt = (uint32_t)(st->ctx.rcx & 0xFFu);
            }
            cnt &= (sz == 8) ? 63u : 31u;
            uint64_t val = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
            uint64_t m = mask_sz(sz);
            val &= m;
            uint64_t res = val;
            int bits = sz * 8;
            if (cnt > 0) {
                switch (sub) {
                    case 0: {
                        uint32_t c = cnt % (uint32_t)bits;
                        res = c ? (((val << c) | (val >> (bits - c))) & m) : val;
                        break;
                    }
                    case 1: {
                        uint32_t c = cnt % (uint32_t)bits;
                        res = c ? (((val >> c) | (val << (bits - c))) & m) : val;
                        break;
                    }
                    case 4: case 6: {
                        int cf = (cnt <= (uint32_t)bits) ? (int)((val >> (bits - cnt)) & 1ULL) : 0;
                        res = (cnt >= (uint32_t)bits) ? 0 : ((val << cnt) & m);
                        set_flags_logic(&st->ctx, res, sz);
                        if (cf) st->ctx.rflags |= FLAG_CF;
                        break;
                    }
                    case 5: {
                        int cf = (cnt <= (uint32_t)bits) ? (int)((val >> (cnt - 1)) & 1ULL) : 0;
                        res = (cnt >= (uint32_t)bits) ? 0 : (val >> cnt);
                        set_flags_logic(&st->ctx, res, sz);
                        if (cf) st->ctx.rflags |= FLAG_CF;
                        break;
                    }
                    case 7: {
                        int64_t sv = sext(val, sz);
                        int cf = (cnt <= (uint32_t)bits) ? (int)((sv >> (cnt - 1)) & 1LL) : (sv < 0);
                        res = (uint64_t)(cnt >= (uint32_t)bits ? (sv < 0 ? -1LL : 0LL) : (sv >> cnt)) & m;
                        set_flags_logic(&st->ctx, res, sz);
                        if (cf) st->ctx.rflags |= FLAG_CF;
                        break;
                    }
                    default: break;
                }
            }
            if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, res, sz, has_rex);
            else mem_wr(rm.addr, res, sz);
            st->ctx.rip = rip;
            continue;
        }
        // RET (0xC3, 0xC2 imm16)
        if (op == 0xC3 || op == 0xC2) {
            uint16_t pop_bytes = (op == 0xC2) ? mem_rd16(rip) : 0;
            uint64_t target = pop64(&st->ctx);
            st->ctx.rsp += pop_bytes;
            st->ctx.rip = target;
            continue;
        }
        // MOV r/m, imm (0xC6, 0xC7)
        if (op == 0xC6 || op == 0xC7) {
            int sz = (op == 0xC6) ? 1 : op_sz;
            int imm_sz = (sz == 1) ? 1 : (sz == 2 ? 2 : 4);
            uint8_t mrm_peek = mem_rd8(rip);
            int reg; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
            if (!rm.is_reg && is_rip_rel(mrm_peek)) rm.addr += (uint64_t)imm_sz;
            uint64_t imm = 0;
            if (imm_sz == 1)      { imm = mem_rd8(rip); rip += 1; }
            else if (imm_sz == 2) { imm = mem_rd16(rip); rip += 2; }
            else                  { imm = (uint64_t)(int64_t)(int32_t)mem_rd32(rip); rip += 4; }
            if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, imm, sz, has_rex);
            else mem_wr(rm.addr, imm, sz);
            st->ctx.rip = rip;
            continue;
        }
        // LEAVE (0xC9)
        if (op == 0xC9) {
            st->ctx.rsp = st->ctx.rbp;
            st->ctx.rbp = pop64(&st->ctx);
            st->ctx.rip = rip;
            continue;
        }
        // INT3 (0xCC)
        if (op == 0xCC) {
            record_unimpl(st, start_rip, "INT3");
            return st->halt_reason;
        }
        // CALL rel32 (0xE8)
        if (op == 0xE8) {
            int32_t rel = (int32_t)mem_rd32(rip); rip += 4;
            uint64_t target = rip + (uint64_t)(int64_t)rel;
            if (target >= st->thunk_base && target < st->thunk_end) {
                if (handle_iat_transfer(st, target, 1, rip) != 0) return st->halt_reason;
            } else {
                push64(&st->ctx, rip);
                st->ctx.rip = target;
            }
            continue;
        }
        // JMP rel32 / rel8 (0xE9, 0xEB)
        if (op == 0xE9 || op == 0xEB) {
            int64_t rel = (op == 0xE9) ? (int64_t)(int32_t)mem_rd32(rip) : (int64_t)(int8_t)mem_rd8(rip);
            rip += (op == 0xE9) ? 4 : 1;
            uint64_t target = rip + (uint64_t)rel;
            if (target >= st->thunk_base && target < st->thunk_end) {
                if (handle_iat_transfer(st, target, 0, 0) != 0) return st->halt_reason;
            } else {
                st->ctx.rip = target;
            }
            continue;
        }
        // Flag ops: CMC (F5), CLC (F8), STC (F9), CLD (FC), STD (FD)
        if (op == 0xF5) { st->ctx.rflags ^= FLAG_CF; st->ctx.rip = rip; continue; }
        if (op == 0xF8) { st->ctx.rflags &= ~FLAG_CF; st->ctx.rip = rip; continue; }
        if (op == 0xF9) { st->ctx.rflags |= FLAG_CF; st->ctx.rip = rip; continue; }
        if (op == 0xFC) { st->ctx.rflags &= ~FLAG_DF; st->ctx.rip = rip; continue; }
        if (op == 0xFD) { st->ctx.rflags |= FLAG_DF; st->ctx.rip = rip; continue; }

        // Group 3 (0xF6, 0xF7)
        if (op == 0xF6 || op == 0xF7) {
            int sz = (op == 0xF6) ? 1 : op_sz;
            uint8_t mrm_peek = mem_rd8(rip);
            int sub; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &sub, &rm);
            sub &= 7;
            if (sub == 0 || sub == 1) {
                int imm_sz = (sz == 1) ? 1 : (sz == 2 ? 2 : 4);
                if (!rm.is_reg && is_rip_rel(mrm_peek)) rm.addr += (uint64_t)imm_sz;
                uint64_t imm = (imm_sz == 1) ? mem_rd8(rip)
                             : (imm_sz == 2 ? mem_rd16(rip) : (uint64_t)(int64_t)(int32_t)mem_rd32(rip));
                rip += (uint64_t)imm_sz;
                uint64_t a = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                set_flags_logic(&st->ctx, a & imm, sz);
            } else if (sub == 2) {
                uint64_t a = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                uint64_t r = (~a) & mask_sz(sz);
                if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, r, sz, has_rex);
                else mem_wr(rm.addr, r, sz);
            } else if (sub == 3) {
                uint64_t a = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                uint64_t r = (0ULL - a) & mask_sz(sz);
                set_flags_sub(&st->ctx, 0, a, 0, r, sz);
                if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, r, sz, has_rex);
                else mem_wr(rm.addr, r, sz);
            } else if (sub == 4 || sub == 5) {
                uint64_t a = get_reg(&st->ctx, 0, sz, has_rex);
                uint64_t b = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                if (sz == 8) {
                    if (sub == 4) {
                        __uint128_t p = (__uint128_t)a * (__uint128_t)b;
                        st->ctx.rax = (uint64_t)p;
                        st->ctx.rdx = (uint64_t)(p >> 64);
                    } else {
                        __int128 p = (__int128)(int64_t)a * (__int128)(int64_t)b;
                        st->ctx.rax = (uint64_t)p;
                        st->ctx.rdx = (uint64_t)((__uint128_t)p >> 64);
                    }
                } else if (sz == 4) {
                    uint64_t p = (sub == 4) ? ((uint64_t)(uint32_t)a * (uint64_t)(uint32_t)b)
                                            : (uint64_t)((int64_t)(int32_t)a * (int64_t)(int32_t)b);
                    st->ctx.rax = (uint32_t)p;
                    st->ctx.rdx = (uint32_t)(p >> 32);
                } else {
                    uint32_t p = (sub == 4) ? ((uint32_t)a * (uint32_t)b)
                                            : (uint32_t)((int32_t)sext(a, sz) * (int32_t)sext(b, sz));
                    set_reg(&st->ctx, 0, p, sz == 1 ? 2 : sz, has_rex);
                    if (sz == 2) set_reg(&st->ctx, 2, p >> 16, 2, has_rex);
                }
            } else if (sub == 6 || sub == 7) {
                uint64_t d = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                if (d == 0) { record_unimpl(st, start_rip, "DIV0"); return st->halt_reason; }
                if (sz == 8) {
                    if (sub == 6) {
                        __uint128_t num = ((__uint128_t)st->ctx.rdx << 64) | st->ctx.rax;
                        st->ctx.rax = (uint64_t)(num / d);
                        st->ctx.rdx = (uint64_t)(num % d);
                    } else {
                        __int128 num = ((__int128)(int64_t)st->ctx.rdx << 64) | st->ctx.rax;
                        st->ctx.rax = (uint64_t)(num / (int64_t)d);
                        st->ctx.rdx = (uint64_t)(num % (int64_t)d);
                    }
                } else if (sz == 4) {
                    if (sub == 6) {
                        uint64_t num = ((uint64_t)(uint32_t)st->ctx.rdx << 32) | (uint32_t)st->ctx.rax;
                        st->ctx.rax = (uint32_t)(num / (uint32_t)d);
                        st->ctx.rdx = (uint32_t)(num % (uint32_t)d);
                    } else {
                        int64_t num = ((int64_t)(int32_t)st->ctx.rdx << 32) | (uint32_t)st->ctx.rax;
                        st->ctx.rax = (uint32_t)(num / (int32_t)d);
                        st->ctx.rdx = (uint32_t)(num % (int32_t)d);
                    }
                }
            }
            st->ctx.rip = rip;
            continue;
        }
        // Group 4/5 (0xFE, 0xFF)
        if (op == 0xFE || op == 0xFF) {
            int sz = (op == 0xFE) ? 1 : op_sz;
            int sub; ModRmTarget rm;
            decode_modrm(st, &rip, rex, seg_gs, &sub, &rm);
            sub &= 7;
            if (sub == 0 || sub == 1) {
                uint64_t old_cf = st->ctx.rflags & FLAG_CF;
                uint64_t a = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                uint64_t r = (sub == 0) ? ((a + 1) & mask_sz(sz)) : ((a - 1) & mask_sz(sz));
                if (sub == 0) set_flags_add(&st->ctx, a, 1, 0, r, sz);
                else          set_flags_sub(&st->ctx, a, 1, 0, r, sz);
                st->ctx.rflags = (st->ctx.rflags & ~FLAG_CF) | old_cf;
                if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, r, sz, has_rex);
                else mem_wr(rm.addr, r, sz);
                st->ctx.rip = rip;
                continue;
            }
            if (op == 0xFF && (sub == 2 || sub == 4)) {
                uint64_t target = rm.is_reg ? *gpr_ptr(&st->ctx, rm.reg_idx) : mem_rd64(rm.addr);
                if (target >= st->thunk_base && target < st->thunk_end) {
                    if (handle_iat_transfer(st, target, sub == 2, rip) != 0) return st->halt_reason;
                } else {
                    if (sub == 2) push64(&st->ctx, rip);
                    st->ctx.rip = target;
                }
                continue;
            }
            if (op == 0xFF && sub == 6) {
                uint64_t v = rm.is_reg ? *gpr_ptr(&st->ctx, rm.reg_idx) : mem_rd64(rm.addr);
                push64(&st->ctx, v);
                st->ctx.rip = rip;
                continue;
            }
            record_unimpl(st, start_rip, "FF_GRP");
            return st->halt_reason;
        }

        // --- 2-byte opcodes (0x0F xx) ---
        if (op == 0x0F) {
            uint8_t op2 = mem_rd8(rip++);
            // XGETBV (0x0F 0x01 0xD0)
            if (op2 == 0x01 && mem_rd8(rip) == 0xD0) {
                rip++;
                st->ctx.rax = 0x3u; // x87 + SSE enabled (no AVX)
                st->ctx.rdx = 0;
                st->ctx.rip = rip;
                continue;
            }
            // PREFETCH / Multi-byte NOP (0x0F 0x18, 0x0F 0x1F)
            if (op2 == 0x18 || op2 == 0x1F) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                st->ctx.rip = rip;
                continue;
            }
            // RDTSC (0x0F 0x31)
            if (op2 == 0x31) {
                struct timespec ts;
                clock_gettime(CLOCK_MONOTONIC, &ts);
                uint64_t tsc = (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
                st->ctx.rax = (uint32_t)(tsc & 0xFFFFFFFFULL);
                st->ctx.rdx = (uint32_t)(tsc >> 32);
                st->ctx.rip = rip;
                continue;
            }
            // CPUID (0x0F 0xA2) — advertise SSE..SSE4.2+POPCNT (no AVX so CRT/UE5 stay on SSE2/SSE4.2)
            if (op2 == 0xA2) {
                uint32_t leaf = (uint32_t)st->ctx.rax;
                if (leaf == 0) {
                    st->ctx.rax = 7;
                    st->ctx.rbx = 0x756E6547u; // "Genu"
                    st->ctx.rdx = 0x49656E69u; // "ineI"
                    st->ctx.rcx = 0x6C65746Eu; // "ntel"
                } else if (leaf == 1) {
                    st->ctx.rax = 0x000206A7u;
                    st->ctx.rbx = 0x00080800u;
                    st->ctx.rcx = (1u << 0) | (1u << 9) | (1u << 19) | (1u << 20) | (1u << 23); // SSE3/SSSE3/SSE4.1/SSE4.2/POPCNT
                    st->ctx.rdx = (1u << 15) | (1u << 23) | (1u << 25) | (1u << 26); // CMOV/MMX/SSE/SSE2
                } else if (leaf == 0x80000000u) {
                    st->ctx.rax = 0x80000001u;
                    st->ctx.rbx = st->ctx.rcx = st->ctx.rdx = 0;
                } else if (leaf == 0x80000001u) {
                    st->ctx.rax = st->ctx.rbx = 0;
                    st->ctx.rcx = (1u << 0);
                    st->ctx.rdx = (1u << 29) | (1u << 20);
                } else {
                    st->ctx.rax = st->ctx.rbx = st->ctx.rcx = st->ctx.rdx = 0;
                }
                st->ctx.rip = rip;
                continue;
            }
            // CMOVcc (0x0F 0x40..0x4F)
            if (op2 >= 0x40 && op2 <= 0x4F) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint64_t src = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, op_sz, has_rex) : mem_rd(rm.addr, op_sz);
                if (eval_cc(&st->ctx, op2 & 0xF)) {
                    set_reg(&st->ctx, reg, src, op_sz, has_rex);
                } else if (op_sz == 4) {
                    *gpr_ptr(&st->ctx, reg) &= 0xFFFFFFFFULL;
                }
                st->ctx.rip = rip;
                continue;
            }
            // Jcc rel32 (0x0F 0x80..0x8F)
            if (op2 >= 0x80 && op2 <= 0x8F) {
                int32_t rel = (int32_t)mem_rd32(rip); rip += 4;
                st->ctx.rip = eval_cc(&st->ctx, op2 & 0xF) ? (rip + (uint64_t)(int64_t)rel) : rip;
                continue;
            }
            // SETcc r/m8 (0x0F 0x90..0x9F)
            if (op2 >= 0x90 && op2 <= 0x9F) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint8_t v = eval_cc(&st->ctx, op2 & 0xF) ? 1u : 0u;
                if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, v, 1, has_rex);
                else mem_wr8(rm.addr, v);
                st->ctx.rip = rip;
                continue;
            }
            // SHLD / SHRD (0x0F 0xA4/A5/AC/AD)
            if (op2 == 0xA4 || op2 == 0xA5 || op2 == 0xAC || op2 == 0xAD) {
                uint8_t mrm_peek = mem_rd8(rip);
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint32_t cnt = 0;
                if (op2 == 0xA4 || op2 == 0xAC) {
                    if (!rm.is_reg && is_rip_rel(mrm_peek)) rm.addr += 1;
                    cnt = mem_rd8(rip++);
                } else {
                    cnt = (uint32_t)(st->ctx.rcx & 0xFFu);
                }
                int bits = op_sz * 8;
                cnt &= (op_sz == 8) ? 63u : 31u;
                uint64_t dst = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, op_sz, has_rex) : mem_rd(rm.addr, op_sz);
                uint64_t src = get_reg(&st->ctx, reg, op_sz, has_rex);
                uint64_t m = mask_sz(op_sz);
                dst &= m; src &= m;
                if (cnt > 0 && cnt < (uint32_t)bits) {
                    uint64_t res = (op2 == 0xA4 || op2 == 0xA5)
                        ? (((dst << cnt) | (src >> (bits - cnt))) & m)
                        : (((dst >> cnt) | (src << (bits - cnt))) & m);
                    set_flags_logic(&st->ctx, res, op_sz);
                    if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, res, op_sz, has_rex);
                    else mem_wr(rm.addr, res, op_sz);
                }
                st->ctx.rip = rip;
                continue;
            }
            // IMUL r, r/m (0x0F 0xAF)
            if (op2 == 0xAF) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint64_t a = get_reg(&st->ctx, reg, op_sz, has_rex);
                uint64_t b = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, op_sz, has_rex) : mem_rd(rm.addr, op_sz);
                set_reg(&st->ctx, reg, (uint64_t)(sext(a, op_sz) * sext(b, op_sz)), op_sz, has_rex);
                st->ctx.rip = rip;
                continue;
            }
            // CMPXCHG r/m, r (0x0F 0xB0, 0x0F 0xB1)
            if (op2 == 0xB0 || op2 == 0xB1) {
                int sz = (op2 == 0xB0) ? 1 : op_sz;
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint64_t acc = get_reg(&st->ctx, 0, sz, has_rex);
                uint64_t dst = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                uint64_t src = get_reg(&st->ctx, reg, sz, has_rex);
                set_flags_sub(&st->ctx, acc, dst, 0, (acc - dst) & mask_sz(sz), sz);
                if (acc == dst) {
                    if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, src, sz, has_rex);
                    else mem_wr(rm.addr, src, sz);
                } else {
                    set_reg(&st->ctx, 0, dst, sz, has_rex);
                }
                st->ctx.rip = rip;
                continue;
            }
            // MOVZX (0x0F 0xB6, 0x0F 0xB7) & MOVSX (0x0F 0xBE, 0x0F 0xBF)
            if (op2 == 0xB6 || op2 == 0xB7 || op2 == 0xBE || op2 == 0xBF) {
                int src_sz = (op2 == 0xB6 || op2 == 0xBE) ? 1 : 2;
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint64_t v = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, src_sz, has_rex) : mem_rd(rm.addr, src_sz);
                if (op2 == 0xBE || op2 == 0xBF) v = (uint64_t)sext(v, src_sz);
                set_reg(&st->ctx, reg, v, op_sz, has_rex);
                st->ctx.rip = rip;
                continue;
            }
            // POPCNT (0xF3 0x0F 0xB8)
            if (op2 == 0xB8 && pfxF3) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint64_t v = (rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, op_sz, has_rex) : mem_rd(rm.addr, op_sz)) & mask_sz(op_sz);
                uint64_t cnt = (uint64_t)__builtin_popcountll(v);
                set_reg(&st->ctx, reg, cnt, op_sz, has_rex);
                st->ctx.rflags &= ~(FLAG_CF | FLAG_OF | FLAG_SF | FLAG_ZF);
                if (v == 0) st->ctx.rflags |= FLAG_ZF;
                st->ctx.rip = rip;
                continue;
            }
            // BT / BTS / BTR / BTC (0x0F 0xA3, 0x0F 0xBA)
            if (op2 == 0xA3 || op2 == 0xBA) {
                uint8_t mrm_peek = mem_rd8(rip);
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint32_t bit = 0;
                int sub = 4;
                if (op2 == 0xBA) {
                    if (!rm.is_reg && is_rip_rel(mrm_peek)) rm.addr += 1;
                    bit = mem_rd8(rip++);
                    sub = reg & 7;
                } else {
                    bit = (uint32_t)get_reg(&st->ctx, reg, op_sz, has_rex);
                }
                bit &= (uint32_t)(op_sz * 8 - 1);
                uint64_t v = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, op_sz, has_rex) : mem_rd(rm.addr, op_sz);
                if ((v >> bit) & 1ULL) st->ctx.rflags |= FLAG_CF;
                else                   st->ctx.rflags &= ~FLAG_CF;
                if (sub == 5) v |= (1ULL << bit);
                else if (sub == 6) v &= ~(1ULL << bit);
                else if (sub == 7) v ^= (1ULL << bit);
                if (sub >= 5) {
                    if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, v, op_sz, has_rex);
                    else mem_wr(rm.addr, v, op_sz);
                }
                st->ctx.rip = rip;
                continue;
            }
            // BSF/TZCNT (0x0F 0xBC) & BSR/LZCNT (0x0F 0xBD)
            if (op2 == 0xBC || op2 == 0xBD) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint64_t v = (rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, op_sz, has_rex) : mem_rd(rm.addr, op_sz)) & mask_sz(op_sz);
                if (v == 0) {
                    st->ctx.rflags |= FLAG_ZF;
                    if (pfxF3) {
                        st->ctx.rflags |= FLAG_CF;
                        set_reg(&st->ctx, reg, (uint64_t)(op_sz * 8), op_sz, has_rex);
                    }
                } else {
                    st->ctx.rflags &= ~(FLAG_ZF | FLAG_CF);
                    uint64_t res = 0;
                    if (op2 == 0xBC) {
                        res = (uint64_t)__builtin_ctzll(v);
                    } else if (pfxF3) { // LZCNT
                        res = (uint64_t)(__builtin_clzll(v) - (64 - op_sz * 8));
                    } else { // BSR
                        res = (uint64_t)(63 - __builtin_clzll(v));
                    }
                    set_reg(&st->ctx, reg, res, op_sz, has_rex);
                }
                st->ctx.rip = rip;
                continue;
            }
            // XADD r/m, r (0x0F 0xC0, 0x0F 0xC1)
            if (op2 == 0xC0 || op2 == 0xC1) {
                int sz = (op2 == 0xC0) ? 1 : op_sz;
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint64_t dst = rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, sz, has_rex) : mem_rd(rm.addr, sz);
                uint64_t src = get_reg(&st->ctx, reg, sz, has_rex);
                uint64_t sum = (dst + src) & mask_sz(sz);
                set_flags_add(&st->ctx, dst, src, 0, sum, sz);
                set_reg(&st->ctx, reg, dst, sz, has_rex);
                if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, sum, sz, has_rex);
                else mem_wr(rm.addr, sum, sz);
                st->ctx.rip = rip;
                continue;
            }
            // BSWAP r32/r64 (0x0F 0xC8..0xCF)
            if (op2 >= 0xC8 && op2 <= 0xCF) {
                int r = (op2 - 0xC8) | ((rex & 1) ? 8 : 0);
                if (op_sz == 8) *gpr_ptr(&st->ctx, r) = __builtin_bswap64(*gpr_ptr(&st->ctx, r));
                else            *gpr_ptr(&st->ctx, r) = __builtin_bswap32((uint32_t)*gpr_ptr(&st->ctx, r));
                st->ctx.rip = rip;
                continue;
            }
            // SSE/SSE2 data moves (0F 10/11/28/29/2B/6F/7F/E7)
            if (op2 == 0x10 || op2 == 0x11 || op2 == 0x28 || op2 == 0x29 ||
                op2 == 0x2B || op2 == 0x6F || op2 == 0x7F || op2 == 0xE7) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                int is_store = (op2 == 0x11 || op2 == 0x29 || op2 == 0x2B || op2 == 0x7F || op2 == 0xE7);
                int is_ss = (pfxF3 && (op2 == 0x10 || op2 == 0x11));
                int is_sd = (pfxF2 && (op2 == 0x10 || op2 == 0x11));
                if (!is_store) {
                    if (is_ss) {
                        uint32_t v = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u32[0] : mem_rd32(rm.addr);
                        st->ctx.xmm[reg].u32[0] = v;
                        if (!rm.is_reg) { st->ctx.xmm[reg].u32[1] = 0; st->ctx.xmm[reg].u64[1] = 0; }
                    } else if (is_sd) {
                        uint64_t v = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u64[0] : mem_rd64(rm.addr);
                        st->ctx.xmm[reg].u64[0] = v;
                        if (!rm.is_reg) st->ctx.xmm[reg].u64[1] = 0;
                    } else {
                        load_xmm_rm(st, &rm, &st->ctx.xmm[reg]);
                    }
                } else {
                    if (is_ss) {
                        uint32_t v = st->ctx.xmm[reg].u32[0];
                        if (rm.is_reg) st->ctx.xmm[rm.reg_idx].u32[0] = v;
                        else mem_wr32(rm.addr, v);
                    } else if (is_sd) {
                        uint64_t v = st->ctx.xmm[reg].u64[0];
                        if (rm.is_reg) st->ctx.xmm[rm.reg_idx].u64[0] = v;
                        else mem_wr64(rm.addr, v);
                    } else {
                        if (rm.is_reg) st->ctx.xmm[rm.reg_idx] = st->ctx.xmm[reg];
                        else memcpy((void *)(uintptr_t)rm.addr, &st->ctx.xmm[reg], 16);
                    }
                }
                st->ctx.rip = rip;
                continue;
            }
            // MOVLPD/MOVLPS/MOVHLPS (0F 12/13) & MOVHPD/MOVHPS/MOVLHPS (0F 16/17)
            if (op2 == 0x12 || op2 == 0x13 || op2 == 0x16 || op2 == 0x17) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                if (op2 == 0x12) {
                    st->ctx.xmm[reg].u64[0] = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u64[1] : mem_rd64(rm.addr);
                } else if (op2 == 0x13 && !rm.is_reg) {
                    mem_wr64(rm.addr, st->ctx.xmm[reg].u64[0]);
                } else if (op2 == 0x16) {
                    st->ctx.xmm[reg].u64[1] = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u64[0] : mem_rd64(rm.addr);
                } else if (op2 == 0x17 && !rm.is_reg) {
                    mem_wr64(rm.addr, st->ctx.xmm[reg].u64[1]);
                }
                st->ctx.rip = rip;
                continue;
            }
            // CVTSI2SS / CVTSI2SD (F3/F2 0F 2A)
            if (op2 == 0x2A && (pfxF3 || pfxF2)) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                int64_t iv = (rex & 8)
                    ? (int64_t)(rm.is_reg ? *gpr_ptr(&st->ctx, rm.reg_idx) : mem_rd64(rm.addr))
                    : (int64_t)(int32_t)(rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, 4, has_rex) : mem_rd32(rm.addr));
                if (pfxF3) st->ctx.xmm[reg].f32[0] = (float)iv;
                else       st->ctx.xmm[reg].f64[0] = (double)iv;
                st->ctx.rip = rip;
                continue;
            }
            // CVTTSS2SI / CVTTSD2SI (F3/F2 0F 2C)
            if (op2 == 0x2C && (pfxF3 || pfxF2)) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                int64_t iv = 0;
                if (pfxF3) {
                    float f;
                    uint32_t u = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u32[0] : mem_rd32(rm.addr);
                    memcpy(&f, &u, 4);
                    iv = (int64_t)f;
                } else {
                    double d;
                    uint64_t u = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u64[0] : mem_rd64(rm.addr);
                    memcpy(&d, &u, 8);
                    iv = (int64_t)d;
                }
                set_reg(&st->ctx, reg, (uint64_t)iv, (rex & 8) ? 8 : 4, has_rex);
                st->ctx.rip = rip;
                continue;
            }
            // UCOMISS/UCOMISD/COMISS/COMISD (0F 2E, 0F 2F)
            if (op2 == 0x2E || op2 == 0x2F) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                st->ctx.rflags &= ~(FLAG_ZF | FLAG_PF | FLAG_CF | FLAG_OF | FLAG_SF);
                if (pfx66) {
                    double a = st->ctx.xmm[reg].f64[0], b;
                    uint64_t bu = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u64[0] : mem_rd64(rm.addr);
                    memcpy(&b, &bu, 8);
                    if (isnan(a) || isnan(b)) st->ctx.rflags |= (FLAG_ZF | FLAG_PF | FLAG_CF);
                    else if (a == b)          st->ctx.rflags |= FLAG_ZF;
                    else if (a < b)           st->ctx.rflags |= FLAG_CF;
                } else {
                    float a = st->ctx.xmm[reg].f32[0], b;
                    uint32_t bu = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u32[0] : mem_rd32(rm.addr);
                    memcpy(&b, &bu, 4);
                    if (isnan(a) || isnan(b)) st->ctx.rflags |= (FLAG_ZF | FLAG_PF | FLAG_CF);
                    else if (a == b)          st->ctx.rflags |= FLAG_ZF;
                    else if (a < b)           st->ctx.rflags |= FLAG_CF;
                }
                st->ctx.rip = rip;
                continue;
            }
            // SSE bitwise: AND (54/DB), ANDN (55/DF), OR (56/EB), XOR (57/EF)
            if (op2 == 0x54 || op2 == 0x55 || op2 == 0x56 || op2 == 0x57 ||
                op2 == 0xDB || op2 == 0xDF || op2 == 0xEB || op2 == 0xEF) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                XmmReg rhs;
                load_xmm_rm(st, &rm, &rhs);
                for (int k = 0; k < 2; k++) {
                    if (op2 == 0x54 || op2 == 0xDB)      st->ctx.xmm[reg].u64[k] &= rhs.u64[k];
                    else if (op2 == 0x55 || op2 == 0xDF) st->ctx.xmm[reg].u64[k] = (~st->ctx.xmm[reg].u64[k]) & rhs.u64[k];
                    else if (op2 == 0x56 || op2 == 0xEB) st->ctx.xmm[reg].u64[k] |= rhs.u64[k];
                    else                                 st->ctx.xmm[reg].u64[k] ^= rhs.u64[k];
                }
                st->ctx.rip = rip;
                continue;
            }
            // SSE float arithmetic: SQRT(51), ADD(58), MUL(59), CVT(5A), SUB(5C), DIV(5E)
            if (op2 == 0x51 || op2 == 0x58 || op2 == 0x59 || op2 == 0x5A || op2 == 0x5C || op2 == 0x5E) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                if (op2 == 0x5A) {
                    if (pfxF3) {
                        float f; uint32_t u = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u32[0] : mem_rd32(rm.addr);
                        memcpy(&f, &u, 4);
                        st->ctx.xmm[reg].f64[0] = (double)f;
                    } else if (pfxF2) {
                        double d; uint64_t u = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u64[0] : mem_rd64(rm.addr);
                        memcpy(&d, &u, 8);
                        st->ctx.xmm[reg].f32[0] = (float)d;
                    }
                } else if (pfxF3) {
                    float a = st->ctx.xmm[reg].f32[0], b;
                    uint32_t bu = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u32[0] : mem_rd32(rm.addr);
                    memcpy(&b, &bu, 4);
                    if (op2 == 0x51)      st->ctx.xmm[reg].f32[0] = sqrtf(b);
                    else if (op2 == 0x58) st->ctx.xmm[reg].f32[0] = a + b;
                    else if (op2 == 0x59) st->ctx.xmm[reg].f32[0] = a * b;
                    else if (op2 == 0x5C) st->ctx.xmm[reg].f32[0] = a - b;
                    else                  st->ctx.xmm[reg].f32[0] = a / b;
                } else if (pfxF2) {
                    double a = st->ctx.xmm[reg].f64[0], b;
                    uint64_t bu = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u64[0] : mem_rd64(rm.addr);
                    memcpy(&b, &bu, 8);
                    if (op2 == 0x51)      st->ctx.xmm[reg].f64[0] = sqrt(b);
                    else if (op2 == 0x58) st->ctx.xmm[reg].f64[0] = a + b;
                    else if (op2 == 0x59) st->ctx.xmm[reg].f64[0] = a * b;
                    else if (op2 == 0x5C) st->ctx.xmm[reg].f64[0] = a - b;
                    else                  st->ctx.xmm[reg].f64[0] = a / b;
                } else if (pfx66) {
                    XmmReg rhs; load_xmm_rm(st, &rm, &rhs);
                    for (int k = 0; k < 2; k++) {
                        double a = st->ctx.xmm[reg].f64[k], b = rhs.f64[k];
                        if (op2 == 0x51)      st->ctx.xmm[reg].f64[k] = sqrt(b);
                        else if (op2 == 0x58) st->ctx.xmm[reg].f64[k] = a + b;
                        else if (op2 == 0x59) st->ctx.xmm[reg].f64[k] = a * b;
                        else if (op2 == 0x5C) st->ctx.xmm[reg].f64[k] = a - b;
                        else                  st->ctx.xmm[reg].f64[k] = a / b;
                    }
                } else {
                    XmmReg rhs; load_xmm_rm(st, &rm, &rhs);
                    for (int k = 0; k < 4; k++) {
                        float a = st->ctx.xmm[reg].f32[k], b = rhs.f32[k];
                        if (op2 == 0x51)      st->ctx.xmm[reg].f32[k] = sqrtf(b);
                        else if (op2 == 0x58) st->ctx.xmm[reg].f32[k] = a + b;
                        else if (op2 == 0x59) st->ctx.xmm[reg].f32[k] = a * b;
                        else if (op2 == 0x5C) st->ctx.xmm[reg].f32[k] = a - b;
                        else                  st->ctx.xmm[reg].f32[k] = a / b;
                    }
                }
                st->ctx.rip = rip;
                continue;
            }
            // PUNPCKLBW/WD/DQ/QDQ (66 0F 60/61/62/6C)
            if (pfx66 && (op2 == 0x60 || op2 == 0x61 || op2 == 0x62 || op2 == 0x6C)) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                XmmReg a = st->ctx.xmm[reg], b, r;
                load_xmm_rm(st, &rm, &b);
                if (op2 == 0x60) {
                    for (int k = 0; k < 8; k++) { r.u8[2*k] = a.u8[k]; r.u8[2*k+1] = b.u8[k]; }
                } else if (op2 == 0x61) {
                    for (int k = 0; k < 4; k++) { r.u16[2*k] = a.u16[k]; r.u16[2*k+1] = b.u16[k]; }
                } else if (op2 == 0x62) {
                    for (int k = 0; k < 2; k++) { r.u32[2*k] = a.u32[k]; r.u32[2*k+1] = b.u32[k]; }
                } else {
                    r.u64[0] = a.u64[0]; r.u64[1] = b.u64[0];
                }
                st->ctx.xmm[reg] = r;
                st->ctx.rip = rip;
                continue;
            }
            // PSHUFD (66 0F 70 ib)
            if (pfx66 && op2 == 0x70) {
                uint8_t mrm_peek = mem_rd8(rip);
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                if (!rm.is_reg && is_rip_rel(mrm_peek)) rm.addr += 1;
                uint8_t imm = mem_rd8(rip++);
                XmmReg src, dst;
                load_xmm_rm(st, &rm, &src);
                for (int k = 0; k < 4; k++) dst.u32[k] = src.u32[(imm >> (2 * k)) & 3];
                st->ctx.xmm[reg] = dst;
                st->ctx.rip = rip;
                continue;
            }
            // PCMPEQB / PCMPEQW / PCMPEQD (66 0F 74/75/76)
            if (pfx66 && (op2 == 0x74 || op2 == 0x75 || op2 == 0x76)) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                XmmReg rhs; load_xmm_rm(st, &rm, &rhs);
                if (op2 == 0x74) {
                    for (int k = 0; k < 16; k++) st->ctx.xmm[reg].u8[k] = (st->ctx.xmm[reg].u8[k] == rhs.u8[k]) ? 0xFFu : 0u;
                } else if (op2 == 0x75) {
                    for (int k = 0; k < 8; k++) st->ctx.xmm[reg].u16[k] = (st->ctx.xmm[reg].u16[k] == rhs.u16[k]) ? 0xFFFFu : 0u;
                } else {
                    for (int k = 0; k < 4; k++) st->ctx.xmm[reg].u32[k] = (st->ctx.xmm[reg].u32[k] == rhs.u32[k]) ? 0xFFFFFFFFu : 0u;
                }
                st->ctx.rip = rip;
                continue;
            }
            // PMOVMSKB r32, xmm (66 0F D7)
            if (pfx66 && op2 == 0xD7) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                uint32_t mask = 0;
                const XmmReg *src = &st->ctx.xmm[rm.reg_idx];
                for (int k = 0; k < 16; k++) {
                    if (src->u8[k] & 0x80u) mask |= (1u << k);
                }
                set_reg(&st->ctx, reg, mask, 4, has_rex);
                st->ctx.rip = rip;
                continue;
            }
            // MOVD / MOVQ (0x0F 0x6E / 0x7E)
            if (op2 == 0x6E || op2 == 0x7E) {
                int reg; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &reg, &rm);
                if (op2 == 0x6E) {
                    uint64_t v = (rex & 8)
                        ? (rm.is_reg ? *gpr_ptr(&st->ctx, rm.reg_idx) : mem_rd64(rm.addr))
                        : (rm.is_reg ? get_reg(&st->ctx, rm.reg_idx, 4, has_rex) : mem_rd32(rm.addr));
                    st->ctx.xmm[reg].u64[0] = v;
                    st->ctx.xmm[reg].u64[1] = 0;
                } else if (pfxF3) {
                    uint64_t v = rm.is_reg ? st->ctx.xmm[rm.reg_idx].u64[0] : mem_rd64(rm.addr);
                    st->ctx.xmm[reg].u64[0] = v;
                    st->ctx.xmm[reg].u64[1] = 0;
                } else {
                    if (rex & 8) {
                        uint64_t v = st->ctx.xmm[reg].u64[0];
                        if (rm.is_reg) *gpr_ptr(&st->ctx, rm.reg_idx) = v;
                        else mem_wr64(rm.addr, v);
                    } else {
                        uint32_t v = st->ctx.xmm[reg].u32[0];
                        if (rm.is_reg) set_reg(&st->ctx, rm.reg_idx, v, 4, has_rex);
                        else mem_wr32(rm.addr, v);
                    }
                }
                st->ctx.rip = rip;
                continue;
            }
            // STMXCSR / LDMXCSR / FENCE (0x0F 0xAE)
            if (op2 == 0xAE) {
                int sub; ModRmTarget rm;
                decode_modrm(st, &rip, rex, seg_gs, &sub, &rm);
                if ((sub & 7) == 3 && !rm.is_reg) mem_wr32(rm.addr, 0x1F80u);
                st->ctx.rip = rip;
                continue;
            }
            record_unimpl(st, start_rip, "0F_OP");
            return st->halt_reason;
        }

        record_unimpl(st, start_rip, "OP");
        return st->halt_reason;
    }

    st->halt_reason = X64_HALT_STEP_LIMIT;
    snprintf(st->halt_detail, sizeof(st->halt_detail), "Running (%llu insns, %llu IAT)",
             (unsigned long long)st->insn_count, (unsigned long long)st->iat_call_count);
    if (st->trace_fp && (st->insn_count % 200000ULL) < max_insns) {
        uint64_t rva = (st->image_mapped_start && st->ctx.rip >= st->image_mapped_start && st->ctx.rip < st->image_mapped_end)
                     ? (st->ctx.rip - st->image_mapped_start) : 0;
        fprintf(st->trace_fp, "[STEP insn=%llu] RVA=0x%llx IAT=%llu last=%s\n",
                (unsigned long long)st->insn_count, (unsigned long long)rva,
                (unsigned long long)st->iat_call_count, st->last_iat_name);
        fflush(st->trace_fp);
    }
    return st->halt_reason;
}

int galvan_x64_run(GalvanX64ExecState *st, uint64_t max_insns) {
    if (!st || !st->stack_mem) return -1;
    if (st->halt_reason != X64_HALT_NONE && st->halt_reason != X64_HALT_STEP_LIMIT) {
        return st->halt_reason;
    }

    struct sigaction sa, old_segv, old_bus;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = galvan_x64_fault_handler;
    sa.sa_flags = SA_SIGINFO | SA_NODEFER;
    sigemptyset(&sa.sa_mask);
    sigaction(SIGSEGV, &sa, &old_segv);
    sigaction(SIGBUS, &sa, &old_bus);

    int rc;
    if (sigsetjmp(t_fault_jmp, 1) != 0) {
        st->halt_reason = X64_HALT_FAULT;
        uint64_t rva = (st->image_mapped_start && st->last_rip >= st->image_mapped_start && st->last_rip < st->image_mapped_end)
                     ? (st->last_rip - st->image_mapped_start) : 0;
        snprintf(st->halt_detail, sizeof(st->halt_detail),
                 "SIG%d @ RVA 0x%llx (addr=0x%llx)",
                 t_fault_sig, (unsigned long long)rva, (unsigned long long)t_fault_addr);
        if (st->trace_fp) {
            uint8_t fb[16] = {0};
            if (st->last_rip >= st->image_mapped_start && st->last_rip + 16 <= st->image_mapped_end) {
                memcpy(fb, (const void *)(uintptr_t)st->last_rip, 16);
            }
            fprintf(st->trace_fp,
                    "[FAULT insn=%llu] %s MappedBase=0x%llx\n"
                    "  Bytes: %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X %02X\n"
                    "  RAX=0x%llx RCX=0x%llx RDX=0x%llx RBX=0x%llx\n"
                    "  RSP=0x%llx RBP=0x%llx RSI=0x%llx RDI=0x%llx\n"
                    "  R8 =0x%llx R9 =0x%llx R10=0x%llx R11=0x%llx\n"
                    "  R12=0x%llx R13=0x%llx R14=0x%llx R15=0x%llx RFLAGS=0x%llx\n",
                    (unsigned long long)st->insn_count, st->halt_detail,
                    (unsigned long long)st->image_mapped_start,
                    fb[0],fb[1],fb[2],fb[3],fb[4],fb[5],fb[6],fb[7],
                    fb[8],fb[9],fb[10],fb[11],fb[12],fb[13],fb[14],fb[15],
                    (unsigned long long)st->ctx.rax, (unsigned long long)st->ctx.rcx,
                    (unsigned long long)st->ctx.rdx, (unsigned long long)st->ctx.rbx,
                    (unsigned long long)st->ctx.rsp, (unsigned long long)st->ctx.rbp,
                    (unsigned long long)st->ctx.rsi, (unsigned long long)st->ctx.rdi,
                    (unsigned long long)st->ctx.r8,  (unsigned long long)st->ctx.r9,
                    (unsigned long long)st->ctx.r10, (unsigned long long)st->ctx.r11,
                    (unsigned long long)st->ctx.r12, (unsigned long long)st->ctx.r13,
                    (unsigned long long)st->ctx.r14, (unsigned long long)st->ctx.r15,
                    (unsigned long long)st->ctx.rflags);
            fflush(st->trace_fp);
        }
        rc = st->halt_reason;
    } else {
        t_fault_armed = 1;
        rc = galvan_x64_run_inner(st, max_insns);
        t_fault_armed = 0;
    }

    sigaction(SIGSEGV, &old_segv, NULL);
    sigaction(SIGBUS, &old_bus, NULL);
    return rc;
}

void galvan_x64_format_status(const GalvanX64ExecState *st, char *buf, size_t buf_sz) {
    if (!st || !buf || buf_sz == 0) return;
    snprintf(buf, buf_sz, "x64 Exec: %llu insns | IAT: %llu (%s)\nState: %s",
             (unsigned long long)st->insn_count,
             (unsigned long long)st->iat_call_count,
             st->last_iat_name,
             st->halt_detail);
}

void galvan_x64_shutdown(GalvanX64ExecState *st) {
    if (!st) return;
    if (st->trace_fp) {
        fclose(st->trace_fp);
        st->trace_fp = NULL;
    }
    if (st->stack_mem && st->stack_size) {
        munmap(st->stack_mem, st->stack_size);
        st->stack_mem = NULL;
        st->stack_size = 0;
    }
    if (st->static_tls_mem && st->static_tls_size) {
        munmap(st->static_tls_mem, st->static_tls_size);
        st->static_tls_mem = NULL;
        st->static_tls_size = 0;
    }
}
