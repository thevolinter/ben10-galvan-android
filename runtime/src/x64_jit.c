#define _GNU_SOURCE
#include "x64_jit.h"
#include "box64_bridge.h"
#include "dispatch.h"
#include "teb.h"
#include "vulkan_bridge.h"
#include "win64_os_shims.h"

#include <errno.h>
#include <math.h>
#include <pthread.h>
#include <sched.h>
#include <stdarg.h>
#include <stdatomic.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/resource.h>
#include <sys/stat.h>
#include <time.h>
#include <unistd.h>
#include <signal.h>
#include <setjmp.h>
extern __thread volatile int g_vk_pso_in_call;
extern __thread sigjmp_buf g_vk_pso_jmp;
#include <ucontext.h>

#ifdef __ANDROID__
#include <android/log.h>
#define GLOG(...) __android_log_print(ANDROID_LOG_INFO, "GalvanBox64", __VA_ARGS__)
#else
#define GLOG(...) fprintf(stderr, __VA_ARGS__)
#endif

#ifndef MAP_FIXED_NOREPLACE
#define MAP_FIXED_NOREPLACE 0x100000
#endif

#define GALVAN_MAX_WORKERS 128

static GalvanX64JitState *g_active_jit = NULL;
static __thread GalvanX64JitState *tls_jit = NULL;
static GalvanPeImage g_pe_snapshot;
static int g_pe_snapshot_valid = 0;

static atomic_int g_active_workers = 0;
static atomic_uint g_total_workers_spawned = 0;
static pthread_mutex_t g_trace_mtx = PTHREAD_MUTEX_INITIALIZER;
static uint64_t g_start_ns = 0;

static inline void wr8(uint8_t *p, uint8_t v)   { *p = v; }
static inline void wr32(uint8_t *p, uint32_t v) { memcpy(p, &v, 4); }
static inline void wr64(uint8_t *p, uint64_t v) { memcpy(p, &v, 8); }

static uint64_t galvan_now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static double galvan_elapsed_sec(void) {
    if (g_start_ns == 0) g_start_ns = galvan_now_ns();
    return (double)(galvan_now_ns() - g_start_ns) / 1e9;
}

void galvan_jit_trace_printf(const char *fmt, ...) {
    GalvanX64JitState *st = g_active_jit;
    if (!st || !st->trace_fp) return;
    pthread_mutex_lock(&g_trace_mtx);
    va_list ap;
    va_start(ap, fmt);
    vfprintf(st->trace_fp, fmt, ap);
    va_end(ap);
    fflush(st->trace_fp);
    pthread_mutex_unlock(&g_trace_mtx);
}

int galvan_jit_map_region(uint64_t addr, size_t size) {
    if (!addr || !size) return 0;
    galvan_box64_register_mem((uintptr_t)addr, size, PROT_READ | PROT_WRITE | PROT_EXEC);
    return 0;
}

int galvan_jit_unmap_region(uint64_t addr, size_t size) {
    if (!addr || !size) return 0;
    galvan_box64_unregister_mem((uintptr_t)addr, size);
    return 0;
}

static void *mmap_fixed_region(uint64_t va, size_t sz) {
    void *p = mmap((void *)(uintptr_t)va, sz, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED_NOREPLACE, -1, 0);
    if (p == MAP_FAILED) {
        p = mmap((void *)(uintptr_t)va, sz, PROT_READ | PROT_WRITE,
                 MAP_PRIVATE | MAP_ANONYMOUS | MAP_FIXED, -1, 0);
    }
    return p;
}

/* ============================================================================
 * Direct Box64 -> Galvan C Thunk Wrapper (Zero Unicorn2, Zero Cranelift)
 * ============================================================================ */

static void galvan_box64_thunk_wrapper(x64emu_t *emu, uintptr_t thunk_va) {
    GalvanX64JitState *st = tls_jit ? tls_jit : g_active_jit;
    if (!st) return;

    uint64_t off = (thunk_va >= st->thunk_base) ? (thunk_va - st->thunk_base) : 0xFFFFFFFFULL;

    /* v11.2.0: Ultra-fast zero-copy hot locks & QPC (140k+/sec in UE5, zero GalvanCpuContext copy!) */
    if (off >= 0x918ULL && off <= 0x9C0ULL) {
        uint64_t *r = galvan_box64_regs_ptr(emu);
        switch (off) {
            case 0x918ULL: st->iat_call_count++; galvan_fast_enter_cs(r[1]); return;
            case 0x920ULL: st->iat_call_count++; galvan_fast_leave_cs(r[1]); return;
            case 0x930ULL: st->iat_call_count++; if (r[1] >= 0x10000ULL) *(uint64_t *)(uintptr_t)r[1] = galvan_win_qpc(); r[0] = 1ULL; return;
            case 0x960ULL: st->iat_call_count++; r[0] = galvan_fast_try_enter_cs(r[1]); return;
            case 0x970ULL:
            case 0x980ULL: st->iat_call_count++; galvan_fast_acq_srw(r[1]); return;
            case 0x978ULL:
            case 0x988ULL: st->iat_call_count++; galvan_fast_rel_srw(r[1]); return;
            case 0x9C0ULL: st->iat_call_count++; r[0] = galvan_fast_try_acq_srw(r[1]); return;
            default: break;
        }
    }

    /* v11.5.0: Zero-copy ARM64 hardware CRT math fast-paths (eliminates 300B ctx copy on 10k+/s math calls!) */
    if (off >= 0x1a40ULL && off <= 0x1c10ULL) {
        double *d0 = (double *)galvan_box64_xmm_ptr(emu, 0);
        double *d1 = (double *)galvan_box64_xmm_ptr(emu, 1);
        float  *f0 = (float  *)d0;
        float  *f1 = (float  *)d1;
        switch (off) {
            case 0x1a40ULL: st->iat_call_count++; *d0 = sin(*d0); return;
            case 0x1a48ULL: st->iat_call_count++; *f0 = sinf(*f0); return;
            case 0x1a58ULL: st->iat_call_count++; *f0 = logf(*f0); return;
            case 0x1a68ULL: st->iat_call_count++; *f0 = exp2f(*f0); return;
            case 0x1a70ULL: st->iat_call_count++; *f0 = powf(*f0, *f1); return;
            case 0x1a80ULL: st->iat_call_count++; *d0 = cos(*d0); return;
            case 0x1a88ULL: st->iat_call_count++; *f0 = asinf(*f0); return;
            case 0x1a90ULL: st->iat_call_count++; *d0 = asin(*d0); return;
            case 0x1aa0ULL: st->iat_call_count++; *f0 = cosf(*f0); return;
            case 0x1ab8ULL: st->iat_call_count++; *d0 = atan2(*d0, *d1); return;
            case 0x1ac0ULL: st->iat_call_count++; *d0 = fmod(*d0, *d1); return;
            case 0x1ac8ULL: st->iat_call_count++; *f0 = acosf(*f0); return;
            case 0x1ad0ULL: st->iat_call_count++; *d0 = acos(*d0); return;
            case 0x1af8ULL: st->iat_call_count++; *f0 = expf(*f0); return;
            case 0x1b00ULL: st->iat_call_count++; *f0 = fmodf(*f0, *f1); return;
            case 0x1b18ULL: st->iat_call_count++; *d0 = floor(*d0); return;
            case 0x1b20ULL: st->iat_call_count++; *d0 = ceil(*d0); return;
            case 0x1b48ULL: st->iat_call_count++; *d0 = pow(*d0, *d1); return;
            case 0x1b50ULL: st->iat_call_count++; *f0 = tanf(*f0); return;
            case 0x1b58ULL: st->iat_call_count++; *d0 = log(*d0); return;
            case 0x1b68ULL: st->iat_call_count++; *f0 = tanhf(*f0); return;
            case 0x1b70ULL: st->iat_call_count++; *d0 = tan(*d0); return;
            case 0x1b88ULL: st->iat_call_count++; *d0 = exp(*d0); return;
            case 0x1b98ULL: st->iat_call_count++; *f0 = sqrtf(*f0); return;
            case 0x1ba0ULL: st->iat_call_count++; *d0 = sqrt(*d0); return;
            case 0x1ba8ULL: st->iat_call_count++; *f0 = floorf(*f0); return;
            case 0x1bb0ULL: st->iat_call_count++; *f0 = ceilf(*f0); return;
            case 0x1bc0ULL: st->iat_call_count++; *d0 = log2(*d0); return;
            case 0x1bc8ULL: st->iat_call_count++; *d0 = exp2(*d0); return;
            case 0x1bd0ULL: st->iat_call_count++; *f0 = log10f(*f0); return;
            case 0x1be0ULL: st->iat_call_count++; *d0 = log10(*d0); return;
            case 0x1bf0ULL: st->iat_call_count++; *d0 = atan(*d0); return;
            case 0x1bf8ULL: st->iat_call_count++; *f0 = sinhf(*f0); return;
            case 0x1c00ULL: st->iat_call_count++; *f0 = atanf(*f0); return;
            case 0x1c08ULL: st->iat_call_count++; *f0 = log2f(*f0); return;
            case 0x1c10ULL: st->iat_call_count++; *f0 = atan2f(*f0, *f1); return;
            default: break;
        }
    }

    /* Ultra-fast native ARM64 C/NEON stubs (no GalvanCpuContext copy needed!) */
    if (off >= 0x3240ULL && off <= 0x33C0ULL) {
        uint64_t *r = galvan_box64_regs_ptr(emu);
        /* Box64 reg indices: 0=RAX, 1=RCX, 2=RDX, 3=RBX, 4=RSP, 5=RBP, 6=RSI, 7=RDI, 8=R8 */
        switch (off) {
            case 0x3240ULL: { /* TlsGetValue(dwTlsIndex=RCX) */
                uint32_t idx = (uint32_t)r[1];
                uint64_t *slots = galvan_teb_tls_slots_ptr();
                r[0] = (slots && idx < GALVAN_MAX_TLS_SLOTS) ? slots[idx] : 0ULL;
                return;
            }
            case 0x3260ULL: { /* TlsSetValue(dwTlsIndex=RCX, lpTlsValue=RDX) */
                uint32_t idx = (uint32_t)r[1];
                uint64_t *slots = galvan_teb_tls_slots_ptr();
                if (slots && idx < GALVAN_MAX_TLS_SLOTS) {
                    slots[idx] = r[2];
                    r[0] = 1ULL;
                } else {
                    r[0] = 0ULL;
                }
                return;
            }
            case 0x32C0ULL: { /* memcpy(dst=RCX, src=RDX, n=R8) */
                if (r[8] && r[1] >= 0x10000ULL && r[2] >= 0x10000ULL)
                    memcpy((void *)(uintptr_t)r[1], (const void *)(uintptr_t)r[2], (size_t)r[8]);
                r[0] = r[1];
                return;
            }
            case 0x3300ULL: { /* memset(dst=RCX, c=RDX, n=R8) */
                if (r[8] && r[1] >= 0x10000ULL)
                    memset((void *)(uintptr_t)r[1], (int)(r[2] & 0xFFu), (size_t)r[8]);
                r[0] = r[1];
                return;
            }
            case 0x3360ULL: { /* memmove(dst=RCX, src=RDX, n=R8) */
                if (r[8] && r[1] >= 0x10000ULL && r[2] >= 0x10000ULL)
                    memmove((void *)(uintptr_t)r[1], (const void *)(uintptr_t)r[2], (size_t)r[8]);
                r[0] = r[1];
                return;
            }
            case 0x33C0ULL: { /* memcmp(a=RCX, b=RDX, n=R8) */
                int cmp = 0;
                if (r[8] && r[1] >= 0x10000ULL && r[2] >= 0x10000ULL)
                    cmp = memcmp((const void *)(uintptr_t)r[1], (const void *)(uintptr_t)r[2], (size_t)r[8]);
                r[0] = (uint64_t)(int64_t)cmp;
                return;
            }
            default: break;
        }
    }

    /* v12.2.0: Zero-copy direct ARM64 Vulkan fast path (bypasses 384B ctx copy, hash lookup & snprintf!) */
    if (thunk_va >= GALVAN_VK_THUNK_BASE && thunk_va < GALVAN_VK_THUNK_BASE + GALVAN_VK_THUNK_SIZE) {
        if (galvan_vk_bridge_fast_call((uint64_t)thunk_va, galvan_box64_regs_ptr(emu))) {
            st->iat_call_count++;
            return;
        }
    }

    galvan_box64_emu_to_ctx(emu, &st->ctx);
    st->ctx.rip = (uint64_t)thunk_va;
    st->ctx.tail_call_rip = 0;
    st->live_rip = (uint64_t)thunk_va;
    st->iat_call_count++;

    const char *nm = galvan_dispatch_name((uint64_t)thunk_va);
    st->active_iat_name = nm;
    int is_vk = (thunk_va >= GALVAN_VK_THUNK_BASE && thunk_va < GALVAN_VK_THUNK_BASE + GALVAN_VK_THUNK_SIZE);
    if (((st->iat_call_count & 0xFFULL) == 0ULL || is_vk) && nm) {
        snprintf(st->last_iat_name, sizeof(st->last_iat_name), "%s", nm);
    }

    /* Periodic 5s heartbeat on main thread */
    if (st->worker_id == 0 && (st->iat_call_count & 0x1FFFULL) == 0ULL && st->trace_fp) {
        static uint64_t s_last_hb_ns = 0;
        uint64_t now_ns = galvan_now_ns();
        if (s_last_hb_ns == 0) s_last_hb_ns = now_ns;
        if (now_ns - s_last_hb_ns >= 5000000000ULL) {
            s_last_hb_ns = now_ns;
            double el = galvan_elapsed_sec();
            double rate = (el > 0.1) ? ((double)st->iat_call_count / el) : 0.0;
            galvan_jit_trace_printf("[+%05.1fs BOX64_HB] iat=#%llu (%.0f/s) last=%s mt=%d frames=%llu\n",
                                    el, (unsigned long long)st->iat_call_count, rate,
                                    st->last_iat_name, atomic_load(&g_active_workers),
                                    (unsigned long long)galvan_vk_bridge_get_present_count());
            snprintf(st->status_detail, sizeof(st->status_detail),
                     "Running (Box64 ARM64 LSE | %.0fs, %.0f IAT/s, mt=%d)",
                     el, rate, atomic_load(&g_active_workers));
        }
    }

    int rc = galvan_dispatch_call(&st->ctx, (uint64_t)thunk_va);
    st->active_iat_name = NULL;

    if (is_vk && st->trace_fp && nm &&
        (strstr(nm, "CreateInstance") || strstr(nm, "CreateDevice") ||
         strstr(nm, "CreateSwapchain"))) {
        galvan_jit_trace_printf("[+%05.1fs VK iat=#%llu] %s -> rax=0x%llx\n",
                                galvan_elapsed_sec(), (unsigned long long)st->iat_call_count,
                                nm, (unsigned long long)st->ctx.rax);
    }

    if (rc != 0) {
        st->state = JIT_STATE_FAULT;
        snprintf(st->status_detail, sizeof(st->status_detail), "Unresolved IAT 0x%llx", (unsigned long long)thunk_va);
        galvan_jit_trace_printf("[+%05.1fs BOX64_FAULT] Unresolved IAT 0x%llx (%s)\n",
                                galvan_elapsed_sec(), (unsigned long long)thunk_va, nm ? nm : "?");
        galvan_box64_set_quit(emu, 1);
        return;
    }

    if (st->ctx.halted) {
        st->state = JIT_STATE_EXIT;
        snprintf(st->status_detail, sizeof(st->status_detail), "Process exited (code=%d)", st->ctx.exit_code);
        galvan_box64_set_quit(emu, 1);
        return;
    }

    galvan_box64_ctx_to_emu(emu, &st->ctx);
    if (st->ctx.tail_call_rip != 0) {
        /* Redirect Box64 RIP directly to tail call target (skips trailing 0xC3 RET) */
        galvan_box64_set_regs(emu, st->ctx.tail_call_rip, st->ctx.rsp, st->ctx.rbp, st->ctx.rcx);
        st->ctx.tail_call_rip = 0;
    }
}

/* ============================================================================
 * Mobile UE5 Config Auto-Provisioning
 * ============================================================================ */

static void write_ini(const char *dst, const char *launcher_file, const char *fallback) {
    static char buf[8192];
    size_t n = 0;
    FILE *in = fopen(launcher_file, "rb");
    if (in) { n = fread(buf, 1, sizeof(buf), in); fclose(in); }
    FILE *out = fopen(dst, "wb");
    if (!out) return;
    if (n > 0) fwrite(buf, 1, n, out);
    else fwrite(fallback, 1, strlen(fallback), out);
    fclose(out);
}

static void provision_mobile_ue5_config(void) {
    const char *dirs[] = {
        "/storage/emulated/0/galvan/Saved",
        "/storage/emulated/0/galvan/Saved/Galvan",
        "/storage/emulated/0/galvan/Saved/Galvan/Saved",
        "/storage/emulated/0/galvan/Saved/Galvan/Saved/Config",
        "/storage/emulated/0/galvan/Saved/Galvan/Saved/Config/Windows"
    };
    for (size_t i = 0; i < sizeof(dirs) / sizeof(dirs[0]); i++) {
        mkdir(dirs[i], 0775);
    }
    const char *engine_ini =
        "[SystemSettings]\n"
        "r.DynamicGlobalIlluminationMethod=0\n"
        "r.ReflectionMethod=0\n"
        "r.Shadow.Virtual.Enable=0\n"
        "r.Lumen.DiffuseIndirect.Allow=0\n"
        "r.Lumen.Reflections.Allow=0\n"
        "r.Lumen.HardwareRayTracing=0\n"
        "r.VolumetricFog=0\n"
        "r.VolumetricCloud=0\n"
        "r.MotionBlurQuality=0\n"
        "r.DepthOfFieldQuality=0\n"
        "r.AmbientOcclusionLevels=0\n"
        "r.BloomQuality=1\n"
        "r.PostProcessAAQuality=0\n"
        "r.AntiAliasingMethod=0\n"
        "r.ScreenPercentage=70\n"
        "r.OneFrameThreadLag=1\n"
        "r.VSync=0\n"
        "t.MaxFPS=32\n"
        "r.Vulkan.EnableDefrag=0\n"
        "r.Nanite.MaxPixelsPerEdge=4\n"
        "\n[/Script/Engine.Engine]\n"
        "bSmoothFrameRate=False\n"
        "bUseFixedFrameRate=False\n"
        "MinDesiredFrameRate=10.000000\n"
        "MaxDeltaTime=0.250000\n"
        "\n[Audio]\n"
        "UseAudioThread=true\n";
    write_ini("/storage/emulated/0/galvan/Saved/Galvan/Saved/Config/Windows/Engine.ini",
              "/storage/emulated/0/galvan/launcher_engine.ini", engine_ini);
    const char *gus_ini =
        "[/Script/Engine.GameUserSettings]\n"
        "bUseVSync=False\n"
        "bUseDynamicResolution=False\n"
        "ResolutionSizeX=1356\n"
        "ResolutionSizeY=610\n"
        "LastUserConfirmedResolutionSizeX=1356\n"
        "LastUserConfirmedResolutionSizeY=610\n"
        "FullscreenMode=2\n"
        "LastConfirmedFullscreenMode=2\n"
        "PreferredFullscreenMode=2\n"
        "FrameRateLimit=32.000000\n"
        "\n"
        "[ScalabilityGroups]\n"
        "sg.ResolutionQuality=65.000000\n"
        "sg.ViewDistanceQuality=1\n"
        "sg.AntiAliasingQuality=0\n"
        "sg.ShadowQuality=0\n"
        "sg.GlobalIlluminationQuality=0\n"
        "sg.ReflectionQuality=0\n"
        "sg.PostProcessQuality=0\n"
        "sg.TextureQuality=1\n"
        "sg.EffectsQuality=0\n"
        "sg.FoliageQuality=0\n"
        "sg.ShadingQuality=0\n"
        "sg.LandscapeQuality=1\n";
    write_ini("/storage/emulated/0/galvan/Saved/Galvan/Saved/Config/Windows/GameUserSettings.ini",
              "/storage/emulated/0/galvan/launcher_gus.ini", gus_ini);
}

static void wire_thunk_slot(uint8_t *tramp, uint8_t *bridge_base, uint64_t thunk_base, uint32_t offset) {
    uint32_t idx = offset / 8u;
    uint64_t slot_va = thunk_base + (uint64_t)offset;
    uint64_t br_va = GALVAN_BRIDGE_TABLE_VA + (uint64_t)idx * 32ULL;
    galvan_box64_write_bridge(bridge_base + (size_t)idx * 32u, galvan_box64_thunk_wrapper, slot_va);
    int32_t rel = (int32_t)((int64_t)br_va - (int64_t)(slot_va + 5ULL));
    tramp[offset] = 0xE9;
    memcpy(tramp + offset + 1, &rel, 4);
    tramp[offset + 5] = 0x90;
    tramp[offset + 6] = 0x90;
    tramp[offset + 7] = 0x90;
}

/* ============================================================================
 * Main Thread Initialization
 * ============================================================================ */


static void galvan_crash_sighandler(int sig, siginfo_t *si, void *uctx) {
    if ((sig == SIGSEGV || sig == SIGBUS || sig == SIGABRT) && g_vk_pso_in_call) {
        g_vk_pso_in_call = 0;
        sigset_t unb;
        sigemptyset(&unb);
        sigaddset(&unb, sig);
        pthread_sigmask(SIG_UNBLOCK, &unb, NULL);
        siglongjmp(g_vk_pso_jmp, 1);
    }
    /* Let Box64 ARM64 DynaRec handle unaligned atomics (SIGBUS) and PROT_DYNAREC SMC (SIGSEGV) */
    if (galvan_box64_handle_signal(sig, si, uctx)) {
        return;
    }
    GalvanX64JitState *st = tls_jit ? tls_jit : g_active_jit;
    ucontext_t *uc = (ucontext_t *)uctx;
    uint64_t pc = 0, lr = 0;
    uint32_t opcode = 0;
#ifdef __aarch64__
    if (uc) {
        pc = uc->uc_mcontext.pc;
        lr = uc->uc_mcontext.regs[30];
        if (pc >= 0x10000 && !(pc & 3)) opcode = *(const uint32_t *)(uintptr_t)pc;
    }
#endif
    uint64_t grip = galvan_box64_pc_to_x64((uintptr_t)pc);
    if (!grip && st && st->emu) grip = galvan_box64_get_rip((const x64emu_t *)st->emu);
    uint64_t rva = (st && grip >= st->image_mapped_start && grip < st->image_mapped_end)
                   ? (grip - st->image_mapped_start) : 0ULL;
    if (st && st->trace_fp) {
        char msg[512];
        int n = snprintf(msg, sizeof(msg),
            "[CRASH_SIG] sig=%d code=%d fault_addr=%p arm64_pc=0x%llx op=0x%08x lr=0x%llx x64_rip=0x%llx (RVA 0x%llx) iat=#%llu last=%s worker=%u\n",
            sig, si ? si->si_code : 0, si ? si->si_addr : NULL,
            (unsigned long long)pc, opcode, (unsigned long long)lr,
            (unsigned long long)grip, (unsigned long long)rva,
            (unsigned long long)st->iat_call_count, st->last_iat_name, st->worker_id);
        if (n > 0) {
            int fd = fileno(st->trace_fp);
            if (fd >= 0) { (void)write(fd, msg, (size_t)n); fsync(fd); }
        }
    }
    signal(sig, SIG_DFL);
    raise(sig);
}

static pthread_t g_main_jit_tid;
static _Atomic int g_main_jit_tid_valid = 0;
static pthread_t g_worker_tids[128];
static _Atomic int g_worker_tid_valid[128];

static void galvan_diag_sigusr2_handler(int sig, siginfo_t *si, void *uctx) {
    (void)sig; (void)si;
    GalvanX64JitState *st = tls_jit ? tls_jit : g_active_jit;
    ucontext_t *uc = (ucontext_t *)uctx;
    uint64_t pc = 0, lr = 0;
    uint32_t op = 0;
#ifdef __aarch64__
    if (uc) {
        pc = uc->uc_mcontext.pc;
        lr = uc->uc_mcontext.regs[30];
        if (pc >= 0x10000 && !(pc & 3)) op = *(const uint32_t *)(uintptr_t)pc;
    }
#endif
    uint64_t x64pc = galvan_box64_pc_to_x64((uintptr_t)pc);
    uint64_t emu_rip = (st && st->emu) ? galvan_box64_get_rip((const x64emu_t *)st->emu) : 0ULL;
    uint64_t rva = (st && x64pc >= st->image_mapped_start && x64pc < st->image_mapped_end)
                   ? (x64pc - st->image_mapped_start) : 0ULL;
    if (st && st->trace_fp) {
        char msg[512];
        int n = snprintf(msg, sizeof(msg),
            "[LIVE_SAMPLE] worker=%u arm64_pc=0x%llx op=0x%08x lr=0x%llx x64_rip=0x%llx (RVA 0x%llx) emu_rip=0x%llx iat=#%llu act=%s sigbus=%llu sigsegv=%llu\n",
            st->worker_id, (unsigned long long)pc, op, (unsigned long long)lr,
            (unsigned long long)x64pc, (unsigned long long)rva, (unsigned long long)emu_rip,
            (unsigned long long)st->iat_call_count,
            st->active_iat_name ? st->active_iat_name : "(in-JIT)",
            (unsigned long long)galvan_box64_sigbus_count(),
            (unsigned long long)galvan_box64_sigsegv_count());
        if (n > 0) {
            int fd = fileno(st->trace_fp);
            if (fd >= 0) { (void)write(fd, msg, (size_t)n); fsync(fd); }
        }
    }
}

void galvan_jit_sample_threads(void) {
    if (atomic_load(&g_main_jit_tid_valid)) {
        pthread_kill(g_main_jit_tid, SIGUSR2);
    }
    for (int i = 0; i < 128; i++) {
        if (atomic_load(&g_worker_tid_valid[i])) {
            pthread_kill(g_worker_tids[i], SIGUSR2);
        }
    }
    usleep(80000);
}

static void galvan_install_crash_handler(void) {
    static int s_installed = 0;
    if (s_installed) return;
    s_installed = 1;
    struct sigaction sa;
    memset(&sa, 0, sizeof(sa));
    sa.sa_sigaction = galvan_crash_sighandler;
    sa.sa_flags = SA_SIGINFO | SA_RESTART | SA_NODEFER;
    sigaction(SIGSEGV, &sa, NULL);
    sigaction(SIGBUS,  &sa, NULL);
    sigaction(SIGILL,  &sa, NULL);
    sigaction(SIGABRT, &sa, NULL);
    struct sigaction sa2;
    memset(&sa2, 0, sizeof(sa2));
    sa2.sa_sigaction = galvan_diag_sigusr2_handler;
    sa2.sa_flags = SA_SIGINFO | SA_RESTART;
    sigaction(SIGUSR2, &sa2, NULL);
}

int galvan_jit_init(GalvanX64JitState *st, const GalvanPeImage *pe,
                    uint64_t thunk_base, uint64_t thunk_count,
                    const char *trace_log_path) {
    if (!st || !pe || !pe->mapped_base || pe->size_of_image == 0) return -1;
    memset(st, 0, sizeof(*st));
    g_start_ns = galvan_now_ns();
    g_active_jit = st;
    tls_jit = st;
    g_pe_snapshot = *pe;
    g_pe_snapshot_valid = 1;

    provision_mobile_ue5_config();

    if (trace_log_path && trace_log_path[0]) {
        st->trace_fp = fopen(trace_log_path, "w");
        if (st->trace_fp) {
            fprintf(st->trace_fp, "=== Galvan Box64 ARM64 DynaRec Trace | Build: %s ===\n", GALVAN_BUILD_VERSION);
            fflush(st->trace_fp);
        }
    }

    galvan_install_crash_handler();
    galvan_box64_global_init();

    /* v11.6.0: Universal big/prime-cluster affinity across all fast cores (prevents single-core thermal stalls) */
#ifdef __ANDROID__
    {
        long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
        if (ncpu < 1) ncpu = 4;
        if (ncpu > 16) ncpu = 16;
        cpu_set_t cs;
        CPU_ZERO(&cs);
        long start_big = (ncpu >= 6) ? (ncpu / 2) : 0;
        for (long c = start_big; c < ncpu; c++) CPU_SET((int)c, &cs);
        sched_setaffinity(0, sizeof(cs), &cs);
        setpriority(PRIO_PROCESS, 0, -19);
    }
#endif

    st->image_mapped_start = (uint64_t)(uintptr_t)pe->mapped_base;
    st->image_mapped_end   = st->image_mapped_start + (uint64_t)pe->size_of_image;
    st->thunk_base         = thunk_base;
    st->thunk_end          = thunk_base + thunk_count * 8ULL;

    /* 1. Private 4 MB guest stack */
    st->stack_size = GALVAN_JIT_STACK_SIZE;
    st->stack_mem  = (uint8_t *)mmap(NULL, st->stack_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (st->stack_mem == MAP_FAILED) return -2;

    /* 2. Static TLS block copied from PE TLS template */
    st->static_tls_size = 0x10000u;
    if (pe->tls_start_va && pe->tls_end_va > pe->tls_start_va) {
        uint64_t need = (pe->tls_end_va - pe->tls_start_va) + 0x4000ULL;
        if (need > st->static_tls_size) st->static_tls_size = (size_t)((need + 0xFFFULL) & ~0xFFFULL);
    }
    st->static_tls_mem = (uint8_t *)mmap(NULL, st->static_tls_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (st->static_tls_mem == MAP_FAILED) return -3;
    if (pe->tls_start_va && pe->tls_end_va > pe->tls_start_va) {
        uint64_t raw_sz  = pe->tls_end_va - pe->tls_start_va;
        uint64_t src_rva = pe->tls_start_va - pe->image_base;
        if (src_rva + raw_sz <= pe->size_of_image && raw_sz <= st->static_tls_size) {
            memcpy(st->static_tls_mem, pe->mapped_base + src_rva, (size_t)raw_sz);
        }
    }

    /* 3. Private 8 KB TEB + PEB */
    st->teb_peb_mem = (uint8_t *)mmap(NULL, 0x2000u, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (st->teb_peb_mem == MAP_FAILED) return -4;
    uint64_t stk_va = (uint64_t)(uintptr_t)st->stack_mem;
    uint64_t teb_va = (uint64_t)(uintptr_t)st->teb_peb_mem;
    uint64_t peb_va = teb_va + 0x1000ULL;
    uint64_t tls_va = (uint64_t)(uintptr_t)st->static_tls_mem;
    wr64(st->teb_peb_mem + 0x08, stk_va + st->stack_size);
    wr64(st->teb_peb_mem + 0x10, stk_va);
    wr64(st->teb_peb_mem + 0x30, teb_va);
    wr32(st->teb_peb_mem + 0x40, 1000u);
    wr32(st->teb_peb_mem + 0x48, 1u);
    wr64(st->teb_peb_mem + 0x58, teb_va + 0x800);
    wr64(st->teb_peb_mem + 0x800, tls_va);
    wr64(st->teb_peb_mem + 0x60, peb_va);
    wr8(st->teb_peb_mem + 0x1002, 0u);
    wr64(st->teb_peb_mem + 0x1010, st->image_mapped_start);
    wr32(st->teb_peb_mem + 0x10B8, 8u);
    galvan_teb_set_thread_id(1u);

    /* 4. Per-thread TLS slots */
    st->tls_slots_mem = (uint64_t *)mmap(NULL, GALVAN_MAX_TLS_SLOTS * sizeof(uint64_t),
                                         PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (st->tls_slots_mem == MAP_FAILED) return -5;
    galvan_teb_set_tls_slots_ptr(st->tls_slots_mem);

    /* 5. Map fixed host regions for Box64 bridges (0x7FF00000) and Thunks+Sentinel (0x7FFE0000..0x7FFF0FFF) */
    st->bridge_mem = (uint8_t *)mmap_fixed_region(GALVAN_BRIDGE_TABLE_VA, GALVAN_BRIDGE_TABLE_SZ);
    if (st->bridge_mem == MAP_FAILED) return -6;
    st->trampoline_mem = (uint8_t *)mmap_fixed_region(thunk_base, 0x11000u);
    if (st->trampoline_mem == MAP_FAILED) return -7;
    memset(st->trampoline_mem, 0xC3, 0x11000u);

    /* Wire all Win64 IAT slots [0x0000..0x2FFF), Dynamic [0x3900..0x3FFF), and Vulkan [0x4000..0x4FFF) */
    for (uint32_t off = 0; off < 0x3000u; off += 8u) {
        if (off == 0x1f68u || off == 0x1f70u) continue;
        wire_thunk_slot(st->trampoline_mem, st->bridge_mem, thunk_base, off);
    }
    for (uint32_t off = 0x3900u; off < 0x5000u; off += 8u) {
        wire_thunk_slot(st->trampoline_mem, st->bridge_mem, thunk_base, off);
    }

    /* Native x86-64 _initterm_e (+0x3000) and _initterm (+0x3080) compiled directly by Box64 DynaRec */
    static const uint8_t k_initterm_e[] = {
        0x53, 0x56, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCB, 0x48, 0x89, 0xD6,
        0x48, 0x39, 0xF3, 0x73, 0x14, 0x48, 0x8B, 0x03, 0x48, 0x83, 0xC3, 0x08,
        0x48, 0x85, 0xC0, 0x74, 0xEF, 0xFF, 0xD0, 0x85, 0xC0, 0x75, 0x04, 0xEB,
        0xE7, 0x31, 0xC0, 0x48, 0x83, 0xC4, 0x28, 0x5E, 0x5B, 0xC3
    };
    static const uint8_t k_initterm[] = {
        0x53, 0x56, 0x48, 0x83, 0xEC, 0x28, 0x48, 0x89, 0xCB, 0x48, 0x89, 0xD6,
        0x48, 0x39, 0xF3, 0x73, 0x10, 0x48, 0x8B, 0x03, 0x48, 0x83, 0xC3, 0x08,
        0x48, 0x85, 0xC0, 0x74, 0xEF, 0xFF, 0xD0, 0xEB, 0xEB,
        0x48, 0x83, 0xC4, 0x28, 0x5E, 0x5B, 0xC3
    };
    memcpy(st->trampoline_mem + 0x3000u, k_initterm_e, sizeof(k_initterm_e));
    memcpy(st->trampoline_mem + 0x3080u, k_initterm,   sizeof(k_initterm));
    {
        int32_t rel_e = (int32_t)(0x3000u - (0x1f68u + 5u));
        st->trampoline_mem[0x1f68u] = 0xE9; memcpy(st->trampoline_mem + 0x1f69u, &rel_e, 4);
        int32_t rel_i = (int32_t)(0x3080u - (0x1f70u + 5u));
        st->trampoline_mem[0x1f70u] = 0xE9; memcpy(st->trampoline_mem + 0x1f71u, &rel_i, 4);
    }

    /* Native x86-64 fast stubs compiled directly by Box64 DynaRec */
    static const uint8_t k_ret_one[] = { 0xB8, 0x01, 0x00, 0x00, 0x00, 0xC3 };
    static const uint8_t k_fast_GetCurrentThreadId[9] = { 0x65, 0x8B, 0x04, 0x25, 0x48, 0x00, 0x00, 0x00, 0xC3 };
    static const uint8_t k_fast_finite[28] = { 0x66, 0x48, 0x0F, 0x7E, 0xC0, 0x48, 0xD1, 0xE0, 0x48, 0xB9, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0xE0, 0xFF, 0x48, 0x39, 0xC8, 0x0F, 0x92, 0xC0, 0x0F, 0xB6, 0xC0, 0xC3 };
    static const uint8_t k_fast_wcsncmp[38] = { 0x31, 0xC0, 0x4D, 0x85, 0xC0, 0x74, 0x1E, 0x0F, 0xB7, 0x01, 0x44, 0x0F, 0xB7, 0x0A, 0x44, 0x29, 0xC8, 0x75, 0x12, 0x45, 0x85, 0xC9, 0x74, 0x0D, 0x48, 0x83, 0xC1, 0x02, 0x48, 0x83, 0xC2, 0x02, 0x49, 0xFF, 0xC8, 0x75, 0xE2, 0xC3 };
    static const uint8_t k_fast_wcsncpy[52] = { 0x48, 0x89, 0xC8, 0x4D, 0x85, 0xC0, 0x74, 0x2B, 0x66, 0x44, 0x8B, 0x0A, 0x66, 0x44, 0x89, 0x09, 0x48, 0x83, 0xC1, 0x02, 0x48, 0x83, 0xC2, 0x02, 0x49, 0xFF, 0xC8, 0x74, 0x16, 0x66, 0x45, 0x85, 0xC9, 0x75, 0xE5, 0x45, 0x31, 0xC9, 0x66, 0x44, 0x89, 0x09, 0x48, 0x83, 0xC1, 0x02, 0x49, 0xFF, 0xC8, 0x75, 0xF3, 0xC3 };
    static const uint8_t k_fast_sqrtf[5]  = { 0xF3, 0x0F, 0x51, 0xC0, 0xC3 };
    static const uint8_t k_fast_floorf[7] = { 0x66, 0x0F, 0x3A, 0x0A, 0xC0, 0x01, 0xC3 };
    static const uint8_t k_fast_ceilf[7]  = { 0x66, 0x0F, 0x3A, 0x0A, 0xC0, 0x02, 0xC3 };
    static const uint8_t k_fast_InitSRWLock[8] = { 0x48, 0xC7, 0x01, 0x00, 0x00, 0x00, 0x00, 0xC3 };
    static const uint8_t k_fast_isnan[10]      = { 0x31, 0xC0, 0x66, 0x0F, 0x2E, 0xC0, 0x0F, 0x9A, 0xC0, 0xC3 };
    static const uint8_t k_fast_iswspace[21]   = { 0x8D, 0x41, 0xF7, 0x83, 0xF8, 0x04, 0x0F, 0x96, 0xC0, 0x83, 0xF9, 0x20, 0x0F, 0x94, 0xC2, 0x09, 0xD0, 0x0F, 0xB6, 0xC0, 0xC3 };
    static const uint8_t k_fast_iswxdigit[28]  = { 0x8D, 0x51, 0xD0, 0xB8, 0x01, 0x00, 0x00, 0x00, 0x83, 0xFA, 0x09, 0x76, 0x0E, 0x83, 0xC9, 0x20, 0x31, 0xC0, 0x83, 0xE9, 0x61, 0x83, 0xF9, 0x05, 0x0F, 0x96, 0xC0, 0xC3 };
    static const uint8_t k_fast_truncf[7]      = { 0x66, 0x0F, 0x3A, 0x0A, 0xC0, 0x03, 0xC3 };
    static const uint8_t k_fast_iswdigit[13]   = { 0x8D, 0x41, 0xD0, 0x83, 0xF8, 0x09, 0x0F, 0x96, 0xC0, 0x0F, 0xB6, 0xC0, 0xC3 };
    static const uint8_t k_xa_callback_tramp[14] = { 0x48, 0x83, 0xEC, 0x28, 0x41, 0xFF, 0xD0, 0x31, 0xC0, 0x48, 0x83, 0xC4, 0x28, 0xC3 };
    static const uint8_t k_fast_AcqSRWExcl[18] = { 0x31,0xC0, 0xBA,0x00,0x00,0x00,0x80, 0xF0,0x0F,0xB1,0x11, 0x74,0x04, 0xF3,0x90, 0xEB,0xEF, 0xC3 };
    static const uint8_t k_fast_RelSRWExcl[5]  = { 0x31,0xC0, 0x87,0x01, 0xC3 };
    static const uint8_t k_fast_AcqSRWShr[22]  = { 0x8B,0x01, 0x85,0xC0, 0x78,0x0B, 0x8D,0x50,0x01, 0xF0,0x0F,0xB1,0x11, 0x74,0x06, 0xEB,0xEF, 0xF3,0x90, 0xEB,0xEB, 0xC3 };
    static const uint8_t k_fast_RelSRWShr[4]   = { 0xF0,0xFF,0x09, 0xC3 };
    static const uint8_t k_fast_TrySRWExcl[18] = { 0x31,0xC0, 0xBA,0x00,0x00,0x00,0x80, 0xF0,0x0F,0xB1,0x11, 0x0F,0x94,0xC0, 0x0F,0xB6,0xC0, 0xC3 };
    static const uint8_t k_fast_EnterCS[38]    = { 0x65,0x8B,0x14,0x25,0x48,0x00,0x00,0x00, 0x39,0x51,0x08, 0x74,0x15, 0x31,0xC0, 0xF0,0x0F,0xB1,0x51,0x08, 0x74,0x04, 0xF3,0x90, 0xEB,0xF3, 0xC7,0x41,0x0C,0x01,0x00,0x00,0x00, 0xC3, 0xFF,0x41,0x0C, 0xC3 };
    static const uint8_t k_fast_LeaveCS[11]    = { 0xFF,0x49,0x0C, 0x7F,0x05, 0x31,0xC0, 0x87,0x41,0x08, 0xC3 };
    static const uint8_t k_fast_TryEnterCS[47] = { 0x65,0x8B,0x14,0x25,0x48,0x00,0x00,0x00, 0x39,0x51,0x08, 0x74,0x19, 0x31,0xC0, 0xF0,0x0F,0xB1,0x51,0x08, 0x74,0x03, 0x31,0xC0, 0xC3, 0xC7,0x41,0x0C,0x01,0x00,0x00,0x00, 0xB8,0x01,0x00,0x00,0x00, 0xC3, 0xFF,0x41,0x0C, 0xB8,0x01,0x00,0x00,0x00, 0xC3 };

    memcpy(st->trampoline_mem + 0x3210u, k_ret_one, sizeof(k_ret_one));
    memcpy(st->trampoline_mem + 0x3220u, k_fast_GetCurrentThreadId, sizeof(k_fast_GetCurrentThreadId));
    memcpy(st->trampoline_mem + 0x3280u, k_fast_finite, sizeof(k_fast_finite));
    memcpy(st->trampoline_mem + 0x3420u, k_fast_wcsncmp, sizeof(k_fast_wcsncmp));
    memcpy(st->trampoline_mem + 0x3480u, k_fast_wcsncpy, sizeof(k_fast_wcsncpy));
    memcpy(st->trampoline_mem + 0x34D0u, k_fast_sqrtf,   sizeof(k_fast_sqrtf));
    memcpy(st->trampoline_mem + 0x34E0u, k_fast_floorf,  sizeof(k_fast_floorf));
    memcpy(st->trampoline_mem + 0x34F0u, k_fast_ceilf,   sizeof(k_fast_ceilf));
    memcpy(st->trampoline_mem + 0x3500u, k_fast_InitSRWLock, sizeof(k_fast_InitSRWLock));
    memcpy(st->trampoline_mem + 0x3510u, k_fast_isnan,       sizeof(k_fast_isnan));
    memcpy(st->trampoline_mem + 0x3520u, k_fast_iswspace,    sizeof(k_fast_iswspace));
    memcpy(st->trampoline_mem + 0x3540u, k_fast_iswxdigit,   sizeof(k_fast_iswxdigit));
    memcpy(st->trampoline_mem + 0x3560u, k_fast_truncf,      sizeof(k_fast_truncf));
    memcpy(st->trampoline_mem + 0x3570u, k_fast_iswdigit,    sizeof(k_fast_iswdigit));
    memcpy(st->trampoline_mem + 0x3590u, k_xa_callback_tramp, sizeof(k_xa_callback_tramp));
    memcpy(st->trampoline_mem + 0x35B0u, k_fast_AcqSRWExcl, sizeof(k_fast_AcqSRWExcl));
    memcpy(st->trampoline_mem + 0x35D0u, k_fast_RelSRWExcl, sizeof(k_fast_RelSRWExcl));
    memcpy(st->trampoline_mem + 0x35E0u, k_fast_AcqSRWShr,  sizeof(k_fast_AcqSRWShr));
    memcpy(st->trampoline_mem + 0x3600u, k_fast_RelSRWShr,  sizeof(k_fast_RelSRWShr));
    memcpy(st->trampoline_mem + 0x3610u, k_fast_TrySRWExcl, sizeof(k_fast_TrySRWExcl));
    memcpy(st->trampoline_mem + 0x3630u, k_fast_EnterCS,    sizeof(k_fast_EnterCS));
    memcpy(st->trampoline_mem + 0x3660u, k_fast_LeaveCS,    sizeof(k_fast_LeaveCS));
    memcpy(st->trampoline_mem + 0x3680u, k_fast_TryEnterCS, sizeof(k_fast_TryEnterCS));

    /* Per-thread TLS + native ARM64 NEON mem* stubs via fast Box64 bridges */
    wire_thunk_slot(st->trampoline_mem, st->bridge_mem, thunk_base, 0x3240u); /* TlsGetValue */
    wire_thunk_slot(st->trampoline_mem, st->bridge_mem, thunk_base, 0x3260u); /* TlsSetValue */
    wire_thunk_slot(st->trampoline_mem, st->bridge_mem, thunk_base, 0x32C0u); /* memcpy */
    wire_thunk_slot(st->trampoline_mem, st->bridge_mem, thunk_base, 0x3300u); /* memset */
    wire_thunk_slot(st->trampoline_mem, st->bridge_mem, thunk_base, 0x3360u); /* memmove */
    wire_thunk_slot(st->trampoline_mem, st->bridge_mem, thunk_base, 0x33C0u); /* memcmp */

    /* Exit sentinel at 0x7FFF0000 (offset 0x10000 from 0x7FFE0000) */
    galvan_box64_write_exit_sentinel(st->trampoline_mem + 0x10000u);

    /* Register executable regions with Box64 custommem */
    galvan_box64_register_mem((uintptr_t)pe->mapped_base, pe->size_of_image, PROT_READ | PROT_WRITE | PROT_EXEC);
    galvan_box64_register_mem((uintptr_t)thunk_base, 0x11000u, PROT_READ | PROT_WRITE | PROT_EXEC);
    galvan_box64_register_mem((uintptr_t)GALVAN_BRIDGE_TABLE_VA, GALVAN_BRIDGE_TABLE_SZ, PROT_READ | PROT_WRITE | PROT_EXEC);

    /* 6. Create Box64 x64emu_t at PE entry point */
    uint64_t entry_rip = st->image_mapped_start + (uint64_t)pe->entry_rva;
    uint64_t rsp = ((stk_va + st->stack_size) - 0x1000ULL) & ~0xFULL;
    rsp -= 8;
    wr64((uint8_t *)(uintptr_t)rsp, GALVAN_JIT_SENTINEL_RET);

    x64emu_t *emu = galvan_box64_new_emu((uintptr_t)entry_rip, (uintptr_t)st->stack_mem, st->stack_size, (uintptr_t)teb_va);
    if (!emu) return -8;
    galvan_box64_set_regs(emu, entry_rip, rsp, rsp, st->image_mapped_start);
    st->emu = emu;

    st->ctx.rip = entry_rip;
    st->ctx.rsp = rsp;
    st->ctx.teb = st->teb_peb_mem;
    st->ctx.image_base = st->image_mapped_start;
    st->state = JIT_STATE_READY;
    snprintf(st->status_detail, sizeof(st->status_detail), "Ready (Box64 ARM64 LSE DynaRec)");

    galvan_jit_trace_printf("EntryRIP=0x%llx MappedBase=0x%llx StaticTLS=0x%llx (%zu B) TEB=0x%llx\n",
                            (unsigned long long)entry_rip, (unsigned long long)st->image_mapped_start,
                            (unsigned long long)tls_va, st->static_tls_size, (unsigned long long)teb_va);
    return 0;
}

int galvan_jit_run_slice(GalvanX64JitState *st, uint64_t timeout_us) {
    (void)timeout_us;
    if (!st || !st->emu) return JIT_STATE_INIT_ERR;
    if (st->state != JIT_STATE_READY && st->state != JIT_STATE_RUNNING) return st->state;

    tls_jit = st;
    g_main_jit_tid = pthread_self();
    atomic_store(&g_main_jit_tid_valid, 1);
    st->state = JIT_STATE_RUNNING;
    x64emu_t *emu = (x64emu_t *)st->emu;
    galvan_box64_set_quit(emu, 0);
    galvan_box64_run(emu);

    uint64_t rip = galvan_box64_get_rip(emu);
    st->ctx.rip = rip;
    if (st->state == JIT_STATE_RUNNING) {
        if (rip == GALVAN_JIT_SENTINEL_RET || st->ctx.halted) {
            st->state = JIT_STATE_RETURNED;
        }
    }
    return st->state;
}

void galvan_jit_format_status(const GalvanX64JitState *st, char *buf, size_t buf_sz) {
    if (!st || !buf || buf_sz == 0) return;
    uint64_t frames = galvan_vk_bridge_get_present_count();
    int pct = 5;
    if (frames > 0) {
        pct = (frames >= 30ULL) ? 99 : (int)(75ULL + (frames * 24ULL) / 30ULL);
    } else if (st->iat_call_count > 0) {
        uint64_t p = (st->iat_call_count * 70ULL) / 1300000ULL;
        pct = (p > 74ULL) ? 74 : (int)(p < 5ULL ? 5ULL : p);
    }
    const char *lbl = (st->state == JIT_STATE_RUNNING || st->state == JIT_STATE_READY)
                      ? "Running (Box64 ARM64 LSE)" : st->status_detail;
    snprintf(buf, buf_sz, "%s | Boot: %d%% | UE5 Frames: %llu | MT: %d",
             lbl, pct, (unsigned long long)frames, atomic_load(&g_active_workers));
}

void galvan_jit_shutdown(GalvanX64JitState *st) {
    if (!st) return;
    if (st->emu) {
        galvan_box64_free_emu((x64emu_t *)st->emu);
        st->emu = NULL;
    }
    if (st->trace_fp) {
        fclose(st->trace_fp);
        st->trace_fp = NULL;
    }
    if (st->tls_slots_mem)  { munmap(st->tls_slots_mem, GALVAN_MAX_TLS_SLOTS * sizeof(uint64_t)); st->tls_slots_mem = NULL; }
    if (st->teb_peb_mem)    { munmap(st->teb_peb_mem, 0x2000u); st->teb_peb_mem = NULL; }
    if (st->static_tls_mem) { munmap(st->static_tls_mem, st->static_tls_size); st->static_tls_mem = NULL; }
    if (st->stack_mem)      { munmap(st->stack_mem, st->stack_size); st->stack_mem = NULL; }
}

/* ============================================================================
 * 8-Core Multithreaded Box64 ARM64 LSE Worker Threads
 * ============================================================================ */

typedef struct GalvanWorkerArgs {
    uint64_t start_rip;
    uint64_t param;
    uint32_t tid;
    uint32_t worker_id;
    void    *sync_obj;
    int      start_suspended;
} GalvanWorkerArgs;

static void *galvan_worker_thread_main(void *arg) {
    GalvanWorkerArgs wa = *(GalvanWorkerArgs *)arg;
    free(arg);

    /* v11.6.0: Let UE5 Render/RHI/TaskGraph workers scale freely across ALL online cores (zero single-core wait queues) */
    int target_cpu = -1;
#ifdef __ANDROID__
    {
        long ncpu = sysconf(_SC_NPROCESSORS_ONLN);
        if (ncpu < 1) ncpu = 4;
        if (ncpu > 16) ncpu = 16;
        cpu_set_t cs;
        CPU_ZERO(&cs);
        /* Early core workers (RenderThread / RHIThread / Audio) prefer big/mid cores; all others span all cores */
        long start_c = (wa.worker_id <= 6u && ncpu >= 6) ? (ncpu / 2) : 0;
        for (long c = start_c; c < ncpu; c++) CPU_SET((int)c, &cs);
        sched_setaffinity(0, sizeof(cs), &cs);
        setpriority(PRIO_PROCESS, 0, (wa.worker_id <= 6u) ? -12 : -4);
        target_cpu = (int)(ncpu - 1);
    }
#endif

    if (wa.start_suspended && wa.sync_obj) {
        galvan_sync_wait_if_suspended(wa.sync_obj);
    }

    GalvanX64JitState *main_st = g_active_jit;
    if (!main_st || !g_pe_snapshot_valid) {
        if (wa.sync_obj) galvan_sync_notify_thread_exit(wa.sync_obj, 0);
        atomic_fetch_sub(&g_active_workers, 1);
        return NULL;
    }

    GalvanX64JitState *st = (GalvanX64JitState *)calloc(1, sizeof(GalvanX64JitState));
    if (!st) {
        if (wa.sync_obj) galvan_sync_notify_thread_exit(wa.sync_obj, 0);
        atomic_fetch_sub(&g_active_workers, 1);
        return NULL;
    }

    st->worker_id          = wa.worker_id;
    st->image_mapped_start = main_st->image_mapped_start;
    st->image_mapped_end   = main_st->image_mapped_end;
    st->thunk_base         = main_st->thunk_base;
    st->thunk_end          = main_st->thunk_end;
    st->trace_fp           = main_st->trace_fp;
    tls_jit = st;
    if (wa.worker_id >= 1u && wa.worker_id <= 128u) {
        g_worker_tids[wa.worker_id - 1u] = pthread_self();
        atomic_store(&g_worker_tid_valid[wa.worker_id - 1u], 1);
    }
    galvan_teb_set_thread_id(wa.tid);

    /* Private 2 MB stack */
    st->stack_size = 2u * 1024u * 1024u;
    st->stack_mem  = (uint8_t *)mmap(NULL, st->stack_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    /* Private Static TLS */
    st->static_tls_size = main_st->static_tls_size ? main_st->static_tls_size : 0x10000u;
    st->static_tls_mem  = (uint8_t *)mmap(NULL, st->static_tls_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (g_pe_snapshot.tls_start_va && g_pe_snapshot.tls_end_va > g_pe_snapshot.tls_start_va) {
        uint64_t raw_sz  = g_pe_snapshot.tls_end_va - g_pe_snapshot.tls_start_va;
        uint64_t src_rva = g_pe_snapshot.tls_start_va - g_pe_snapshot.image_base;
        if (src_rva + raw_sz <= g_pe_snapshot.size_of_image && raw_sz <= st->static_tls_size) {
            memcpy(st->static_tls_mem, g_pe_snapshot.mapped_base + src_rva, (size_t)raw_sz);
        }
    }
    /* Private 8 KB TEB + PEB */
    st->teb_peb_mem = (uint8_t *)mmap(NULL, 0x2000u, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    uint64_t stk_va = (uint64_t)(uintptr_t)st->stack_mem;
    uint64_t teb_va = (uint64_t)(uintptr_t)st->teb_peb_mem;
    uint64_t peb_va = teb_va + 0x1000ULL;
    uint64_t tls_va = (uint64_t)(uintptr_t)st->static_tls_mem;
    wr64(st->teb_peb_mem + 0x08, stk_va + st->stack_size);
    wr64(st->teb_peb_mem + 0x10, stk_va);
    wr64(st->teb_peb_mem + 0x30, teb_va);
    wr32(st->teb_peb_mem + 0x40, 1000u);
    wr32(st->teb_peb_mem + 0x48, wa.tid);
    wr64(st->teb_peb_mem + 0x58, teb_va + 0x800);
    wr64(st->teb_peb_mem + 0x800, tls_va);
    wr64(st->teb_peb_mem + 0x60, peb_va);
    wr8(st->teb_peb_mem + 0x1002, 0u);
    wr64(st->teb_peb_mem + 0x1010, st->image_mapped_start);
    wr32(st->teb_peb_mem + 0x10B8, 8u);

    /* Private TLS slots */
    size_t tls_slots_bytes = GALVAN_MAX_TLS_SLOTS * sizeof(uint64_t);
    st->tls_slots_mem = (uint64_t *)mmap(NULL, tls_slots_bytes, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    galvan_teb_set_tls_slots_ptr(st->tls_slots_mem);

    uint64_t rsp = ((stk_va + st->stack_size) - 0x1000ULL) & ~0xFULL;
    rsp -= 8;
    wr64((uint8_t *)(uintptr_t)rsp, GALVAN_JIT_SENTINEL_RET);

    x64emu_t *emu = galvan_box64_new_emu((uintptr_t)wa.start_rip, (uintptr_t)st->stack_mem, st->stack_size, (uintptr_t)teb_va);
    st->emu = emu;
    if (emu) {
        galvan_box64_set_regs(emu, wa.start_rip, rsp, rsp, wa.param);
        st->ctx.rip = wa.start_rip;
        st->ctx.rsp = rsp;
        st->ctx.rcx = wa.param;
        st->ctx.teb = st->teb_peb_mem;
        st->ctx.image_base = st->image_mapped_start;
        st->state = JIT_STATE_RUNNING;

        galvan_jit_trace_printf("[MT +%05.1fs] Worker #%u tid=%u -> cpu%d (Box64-LSE) start=0x%llx param=0x%llx (active=%d)\n",
                                galvan_elapsed_sec(), wa.worker_id, wa.tid, target_cpu,
                                (unsigned long long)wa.start_rip, (unsigned long long)wa.param,
                                atomic_load(&g_active_workers));

        galvan_box64_run(emu);
    }

    uint64_t rax_exit = emu ? galvan_box64_get_rax(emu) : 0ULL;
    galvan_jit_trace_printf("[MT +%05.1fs] Worker #%u tid=%u exited (rax=0x%llx iat=%llu)\n",
                            galvan_elapsed_sec(), wa.worker_id, wa.tid,
                            (unsigned long long)rax_exit, (unsigned long long)st->iat_call_count);

    if (wa.sync_obj) galvan_sync_notify_thread_exit(wa.sync_obj, (uint32_t)rax_exit);
    if (emu) galvan_box64_free_emu(emu);
    galvan_teb_set_tls_slots_ptr(NULL);
    if (wa.worker_id >= 1u && wa.worker_id <= 128u) atomic_store(&g_worker_tid_valid[wa.worker_id - 1u], 0);
    tls_jit = NULL;
    if (st->tls_slots_mem)  munmap(st->tls_slots_mem, tls_slots_bytes);
    if (st->teb_peb_mem)    munmap(st->teb_peb_mem, 0x2000u);
    if (st->static_tls_mem) munmap(st->static_tls_mem, st->static_tls_size);
    if (st->stack_mem)      munmap(st->stack_mem, st->stack_size);
    free(st);
    atomic_fetch_sub(&g_active_workers, 1);
    return NULL;
}

int galvan_jit_spawn_thread(uint64_t start_rip, uint64_t param, uint32_t tid,
                            void *sync_obj, int start_suspended) {
    if (!g_active_jit || !g_pe_snapshot_valid || start_rip < 0x10000ULL) return -1;
    int cur = atomic_fetch_add(&g_active_workers, 1);
    if (cur >= GALVAN_MAX_WORKERS) {
        atomic_fetch_sub(&g_active_workers, 1);
        galvan_jit_trace_printf("[MT] Worker cap (%d) reached; tid=%u running stubbed\n", GALVAN_MAX_WORKERS, tid);
        return -2;
    }
    GalvanWorkerArgs *wa = (GalvanWorkerArgs *)calloc(1, sizeof(GalvanWorkerArgs));
    if (!wa) {
        atomic_fetch_sub(&g_active_workers, 1);
        return -3;
    }
    wa->start_rip       = start_rip;
    wa->param           = param;
    wa->tid             = tid;
    wa->worker_id       = atomic_fetch_add(&g_total_workers_spawned, 1u) + 1u;
    wa->sync_obj        = sync_obj;
    wa->start_suspended = start_suspended;

    pthread_attr_t attr;
    pthread_attr_init(&attr);
    pthread_attr_setdetachstate(&attr, PTHREAD_CREATE_DETACHED);
    pthread_attr_setstacksize(&attr, 2u * 1024u * 1024u);
    pthread_t pt;
    int rc = pthread_create(&pt, &attr, galvan_worker_thread_main, wa);
    pthread_attr_destroy(&attr);
    if (rc != 0) {
        free(wa);
        atomic_fetch_sub(&g_active_workers, 1);
        return -4;
    }
    return 0;
}


/* ============================================================================
 * v11.2.4: Persistent Box64 Guest Callback Context (for real async XAudio2 OnBufferEnd)
 * ============================================================================ */
void *galvan_jit_cb_thread_init(uint32_t tid) {
    GalvanX64JitState *main_st = g_active_jit;
    if (!main_st || !g_pe_snapshot_valid) return NULL;
    GalvanX64JitState *st = (GalvanX64JitState *)calloc(1, sizeof(GalvanX64JitState));
    if (!st) return NULL;
    st->worker_id          = 999u;
    st->image_mapped_start = main_st->image_mapped_start;
    st->image_mapped_end   = main_st->image_mapped_end;
    st->thunk_base         = main_st->thunk_base;
    st->thunk_end          = main_st->thunk_end;
    st->trace_fp           = main_st->trace_fp;
    tls_jit = st;
    galvan_teb_set_thread_id(tid);

    st->stack_size = 512u * 1024u;
    st->stack_mem  = (uint8_t *)mmap(NULL, st->stack_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    st->static_tls_size = main_st->static_tls_size ? main_st->static_tls_size : 0x10000u;
    st->static_tls_mem  = (uint8_t *)mmap(NULL, st->static_tls_size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (g_pe_snapshot.tls_start_va && g_pe_snapshot.tls_end_va > g_pe_snapshot.tls_start_va) {
        uint64_t raw_sz  = g_pe_snapshot.tls_end_va - g_pe_snapshot.tls_start_va;
        uint64_t src_rva = g_pe_snapshot.tls_start_va - g_pe_snapshot.image_base;
        if (src_rva + raw_sz <= g_pe_snapshot.size_of_image && raw_sz <= st->static_tls_size) {
            memcpy(st->static_tls_mem, g_pe_snapshot.mapped_base + src_rva, (size_t)raw_sz);
        }
    }
    st->teb_peb_mem = (uint8_t *)mmap(NULL, 0x2000u, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    uint64_t stk_va = (uint64_t)(uintptr_t)st->stack_mem;
    uint64_t teb_va = (uint64_t)(uintptr_t)st->teb_peb_mem;
    uint64_t peb_va = teb_va + 0x1000ULL;
    uint64_t tls_va = (uint64_t)(uintptr_t)st->static_tls_mem;
    wr64(st->teb_peb_mem + 0x08, stk_va + st->stack_size);
    wr64(st->teb_peb_mem + 0x10, stk_va);
    wr64(st->teb_peb_mem + 0x30, teb_va);
    wr32(st->teb_peb_mem + 0x40, 1000u);
    wr32(st->teb_peb_mem + 0x48, tid);
    wr64(st->teb_peb_mem + 0x58, teb_va + 0x800);
    wr64(st->teb_peb_mem + 0x800, tls_va);
    wr64(st->teb_peb_mem + 0x60, peb_va);
    wr8(st->teb_peb_mem + 0x1002, 0u);
    wr64(st->teb_peb_mem + 0x1010, st->image_mapped_start);
    wr32(st->teb_peb_mem + 0x10B8, 8u);

    st->tls_slots_mem = (uint64_t *)mmap(NULL, GALVAN_MAX_TLS_SLOTS * sizeof(uint64_t),
                                         PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    galvan_teb_set_tls_slots_ptr(st->tls_slots_mem);

    x64emu_t *emu = galvan_box64_new_emu((uintptr_t)GALVAN_JIT_SENTINEL_RET,
                                         (uintptr_t)st->stack_mem, st->stack_size, (uintptr_t)teb_va);
    if (!emu) return NULL;
    st->emu = emu;
    st->ctx.teb = st->teb_peb_mem;
    st->ctx.image_base = st->image_mapped_start;
    st->state = JIT_STATE_RUNNING;
    return st;
}

void galvan_jit_cb_invoke2(void *cb_ctx, uint64_t fn_rip, uint64_t arg1_rcx, uint64_t arg2_rdx) {
    GalvanX64JitState *st = (GalvanX64JitState *)cb_ctx;
    if (!st || !st->emu || fn_rip < 0x10000ULL) return;
    x64emu_t *emu = (x64emu_t *)st->emu;
    uint64_t stk_va = (uint64_t)(uintptr_t)st->stack_mem;
    uint64_t rsp = ((stk_va + st->stack_size) - 0x1000ULL) & ~0xFULL;
    rsp -= 8;
    wr64((uint8_t *)(uintptr_t)rsp, GALVAN_JIT_SENTINEL_RET);
    galvan_box64_set_quit(emu, 0);
    galvan_box64_set_regs(emu, fn_rip, rsp, rsp, arg1_rcx);
    uint64_t *r = galvan_box64_regs_ptr(emu);
    r[2] = arg2_rdx; /* RDX */
    galvan_box64_run(emu);
}
