#ifdef __ANDROID__
#include <mimalloc.h>
#endif
#include <stdatomic.h>
#include "win64_shims.h"
#include "pe.h"
#include "cpu.h"
#include "dispatch.h"
#include "teb.h"
#include "win64_os_shims.h"
#include "x64_jit.h"
#include "vulkan_bridge.h"
#include "xaudio2_aaudio.h"
#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <sched.h>
#include <sys/mman.h>
#include <sys/socket.h>
#include <sys/ioctl.h>
#include <netinet/in.h>
#include <netinet/tcp.h>
#include <arpa/inet.h>
#include <errno.h>
#include <unistd.h>
#include <time.h>
#include <math.h>
void galvan_window_set(int x, int y, int w, int h, int has_pos, int has_size);
void galvan_window_origin(int *x, int *y);
void galvan_client_dims(int *w, int *h);

#define GALVAN_BASE_CMDLINE "Galvan-Win64-Shipping.exe -vulkan -windowed"
static char     g_cmdline_a[512] = GALVAN_BASE_CMDLINE;
static uint16_t g_cmdline_w[512];

static void cmdline_widen(void) {
    size_t i = 0;
    for (; g_cmdline_a[i] && i < 511; i++) g_cmdline_w[i] = (uint16_t)(unsigned char)g_cmdline_a[i];
    g_cmdline_w[i] = 0;
}

void galvan_set_extra_cmdline(const char *extra) {
    snprintf(g_cmdline_a, sizeof(g_cmdline_a), GALVAN_BASE_CMDLINE " %s", extra ? extra : "");
    cmdline_widen();
}

static const char g_exe_path_a[] =
    "Z:\\storage\\emulated\\0\\galvan\\Galvan\\Binaries\\Win64\\Galvan-Win64-Shipping.exe";

static uint16_t g_exe_path_w[128];
static int g_exe_path_w_init = 0;

static void ensure_exe_path_w(void) {
    if (g_exe_path_w_init) return;
    size_t n = strlen(g_exe_path_a);
    for (size_t i = 0; i <= n && i < 127; i++) g_exe_path_w[i] = (uint16_t)(unsigned char)g_exe_path_a[i];
    g_exe_path_w_init = 1;
}

static __thread int g_crt_errno = 0;
static uint64_t g_onexit_dummy[8];

static int ascii_ci_contains_early(const char *hay, const char *needle) {
    if (!hay || !needle) return 0;
    size_t nlen = strlen(needle);
    for (const char *p = hay; *p; p++) {
        size_t i = 0;
        while (i < nlen && p[i]) {
            char a = p[i]; if (a >= 'A' && a <= 'Z') a += 32;
            char b = needle[i]; if (b >= 'A' && b <= 'Z') b += 32;
            if (a != b) break;
            i++;
        }
        if (i == nlen) return 1;
    }
    return 0;
}

static uint64_t resolve_existing_module(GalvanCpuContext *ctx, const char *name) {
    if (!name || !name[0]) return ctx->image_base;
    if (ascii_ci_contains_early(name, "vulkan-1")) return GALVAN_VK_HMODULE;
    if (ascii_ci_contains_early(name, "galvan") ||
        ascii_ci_contains_early(name, "kernel32") ||
        ascii_ci_contains_early(name, "kernelbase") ||
        ascii_ci_contains_early(name, "ntdll") ||
        ascii_ci_contains_early(name, "user32") ||
        ascii_ci_contains_early(name, "gdi32") ||
        ascii_ci_contains_early(name, "advapi32") ||
        ascii_ci_contains_early(name, "shell32") ||
        ascii_ci_contains_early(name, "ole32") ||
        ascii_ci_contains_early(name, "ws2_32") ||
        ascii_ci_contains_early(name, "ucrtbase") ||
        ascii_ci_contains_early(name, "vcruntime")) {
        return ctx->image_base;
    }
    if (ascii_ci_contains_early(name, "xaudio2")) {
        return GALVAN_XAUDIO2_HMODULE;
    }
    return 0;
}

static void shim_GetModuleHandleW(GalvanCpuContext *ctx) {
    if (ctx->rcx < 0x10000ULL) {
        ctx->rax = ctx->image_base;
        return;
    }
    char buf[256];
    size_t i = 0;
    const uint16_t *ws = (const uint16_t *)(uintptr_t)ctx->rcx;
    while (i + 1 < sizeof(buf) && ws[i] != 0) {
        buf[i] = (ws[i] < 0x80) ? (char)ws[i] : '?';
        i++;
    }
    buf[i] = '\0';
    ctx->rax = resolve_existing_module(ctx, buf);
}

static void shim_GetModuleHandleA(GalvanCpuContext *ctx) {
    if (ctx->rcx < 0x10000ULL) {
        ctx->rax = ctx->image_base;
        return;
    }
    ctx->rax = resolve_existing_module(ctx, (const char *)(uintptr_t)ctx->rcx);
}

static void shim_GetModuleHandleExW(GalvanCpuContext *ctx) {
    // BOOL GetModuleHandleExW(DWORD dwFlags, LPCWSTR lpModuleName, HMODULE *phModule)
    if (ctx->r8) {
        uint64_t h = ctx->image_base;
        memcpy((void *)(uintptr_t)ctx->r8, &h, 8);
    }
    ctx->rax = 1;
}

static void shim_GetCommandLineA(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)g_cmdline_a;
}

static const uint16_t g_arg0_w[] = {
    'G','a','l','v','a','n','-','W','i','n','6','4','-','S','h','i','p','p','i','n','g','.','e','x','e',0
};
static const uint16_t g_arg1_w[] = { '-','v','u','l','k','a','n',0 };
static const uint16_t g_arg2_w[] = { '-','w','i','n','d','o','w','e','d',0 };
static const uint16_t *g_argv_w[4] = { g_arg0_w, g_arg1_w, g_arg2_w, NULL };

static void shim_CommandLineToArgvW(GalvanCpuContext *ctx) {
    // LPWSTR *CommandLineToArgvW(LPCWSTR lpCmdLine, int *pNumArgs)
    if (ctx->rdx) {
        int32_t argc = 3;
        memcpy((void *)(uintptr_t)ctx->rdx, &argc, 4);
    }
    ctx->rax = (uint64_t)(uintptr_t)g_argv_w;
}

static void shim_GetCommandLineW(GalvanCpuContext *ctx) {
    if (!g_cmdline_w[0]) cmdline_widen();
    static int s_cmd_logged = 0;
    if (!s_cmd_logged) {
        s_cmd_logged = 1;
        galvan_jit_trace_printf("[CMDLINE] %s\n", g_cmdline_a);
    }
    ctx->rax = (uint64_t)(uintptr_t)g_cmdline_w;
}

static void shim_GetStartupInfoW(GalvanCpuContext *ctx) {
    // STARTUPINFOW is 104 bytes on x64
    if (ctx->rcx) {
        uint8_t *p = (uint8_t *)(uintptr_t)ctx->rcx;
        memset(p, 0, 104);
        uint32_t cb = 104u;
        uint32_t flags = 1u; // STARTF_USESHOWWINDOW
        uint16_t show = 1u;  // SW_SHOWNORMAL
        memcpy(p + 0, &cb, 4);
        memcpy(p + 60, &flags, 4);
        memcpy(p + 64, &show, 2);
    }
    ctx->rax = 0;
}

static void shim_GetStdHandle(GalvanCpuContext *ctx) {
    int32_t n = (int32_t)ctx->rcx;
    if (n == -10) ctx->rax = 0x10ULL;
    else if (n == -11) ctx->rax = 0x11ULL;
    else if (n == -12) ctx->rax = 0x12ULL;
    else ctx->rax = 0x13ULL;
}

static void shim_GetFileType(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = 2ULL; // FILE_TYPE_CHAR
}

static void shim_FlsAlloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)galvan_tls_alloc();
}

static void shim_FlsSetValue(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)galvan_tls_set((uint32_t)ctx->rcx, (void *)(uintptr_t)ctx->rdx);
}

static void shim_FlsFree(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)galvan_tls_free((uint32_t)ctx->rcx);
}

static void shim_GetModuleFileNameW(GalvanCpuContext *ctx) {
    // DWORD GetModuleFileNameW(HMODULE hModule, LPWSTR lpFilename, DWORD nSize)
    ensure_exe_path_w();
    uint16_t *dst = (uint16_t *)(uintptr_t)ctx->rdx;
    uint32_t cap = (uint32_t)ctx->r8;
    size_t len = strlen(g_exe_path_a);
    if (!dst || cap == 0) { ctx->rax = 0; return; }
    size_t n = (len < (size_t)(cap - 1)) ? len : (size_t)(cap - 1);
    memcpy(dst, g_exe_path_w, n * 2);
    dst[n] = 0;
    ctx->rax = (uint64_t)n;
}

static void shim_GetModuleFileNameA(GalvanCpuContext *ctx) {
    char *dst = (char *)(uintptr_t)ctx->rdx;
    uint32_t cap = (uint32_t)ctx->r8;
    size_t len = strlen(g_exe_path_a);
    if (!dst || cap == 0) { ctx->rax = 0; return; }
    size_t n = (len < (size_t)(cap - 1)) ? len : (size_t)(cap - 1);
    memcpy(dst, g_exe_path_a, n);
    dst[n] = 0;
    ctx->rax = (uint64_t)n;
}

static void shim_GetSystemInfo(GalvanCpuContext *ctx) {
    // SYSTEM_INFO is 48 bytes on x64
    if (ctx->rcx) {
        uint8_t *p = (uint8_t *)(uintptr_t)ctx->rcx;
        memset(p, 0, 48);
        uint16_t arch = 9u;            // PROCESSOR_ARCHITECTURE_AMD64
        uint32_t page_sz = 4096u;
        uint64_t min_addr = 0x10000ULL;
        uint64_t max_addr = 0x7FFFFFFEFFFFULL;
        uint64_t mask = 0xFFULL;       // 8 cores
        uint32_t num_cpus = 8u;
        uint32_t gran = 65536u;
        memcpy(p + 0, &arch, 2);
        memcpy(p + 4, &page_sz, 4);
        memcpy(p + 8, &min_addr, 8);
        memcpy(p + 16, &max_addr, 8);
        memcpy(p + 24, &mask, 8);
        memcpy(p + 32, &num_cpus, 4);
        memcpy(p + 40, &gran, 4);
    }
    ctx->rax = 0;
}

static void shim_IsProcessorFeaturePresent(GalvanCpuContext *ctx) {
    uint32_t f = (uint32_t)ctx->rcx;
    // PF_XMMI_INSTRUCTIONS_AVAILABLE (6), PF_XMMI64 (10), PF_SSE3 (13), PF_COMPARE_EXCHANGE128 (14), PF_FASTFAIL_AVAILABLE (23)
    ctx->rax = (f == 6 || f == 10 || f == 12 || f == 13 || f == 14 || f == 23) ? 1ULL : 0ULL;
}

static void shim_GetACP(GalvanCpuContext *ctx) {
    ctx->rax = 65001ULL; // UTF-8
}

static void shim_crt_errno(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)&g_crt_errno;
}

static void shim_initialize_onexit_table(GalvanCpuContext *ctx) {
    if (ctx->rcx) {
        uint64_t base = (uint64_t)(uintptr_t)g_onexit_dummy;
        uint64_t *t = (uint64_t *)(uintptr_t)ctx->rcx;
        t[0] = base;
        t[1] = base;
        t[2] = base + sizeof(g_onexit_dummy);
    }
    ctx->rax = 0;
}

static void shim_ret_zero(GalvanCpuContext *ctx) {
    ctx->rax = 0;
}

static void shim_crt_exit(GalvanCpuContext *ctx) {
    ctx->halted = 1;
    ctx->exit_code = (int)ctx->rcx;
    ctx->rax = 0;
}


/* Untagged canonical 1 GB demand-paged mmap guest heap (eliminates ARM64 Scudo 0xb4 TBI tags!) */
#define GALVAN_GUEST_HEAP_SIZE (1024ULL * 1024ULL * 1024ULL)
#define GALVAN_HEAP_MAGIC      0x47414C5648454150ULL

static uint8_t        *g_heap_base = NULL;
static size_t          g_heap_off  = 4096;
static pthread_mutex_t g_heap_lock = PTHREAD_MUTEX_INITIALIZER;

static void ensure_guest_heap(void) {
    if (g_heap_base) return;
    void *m = mmap(NULL, GALVAN_GUEST_HEAP_SIZE, PROT_READ | PROT_WRITE,
                   MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (m != MAP_FAILED) g_heap_base = (uint8_t *)m;
}

void galvan_guest_heap_get(void **out_base, size_t *out_size) {
    pthread_mutex_lock(&g_heap_lock);
    ensure_guest_heap();
    if (out_base) *out_base = g_heap_base;
    if (out_size) *out_size = g_heap_base ? GALVAN_GUEST_HEAP_SIZE : 0;
    pthread_mutex_unlock(&g_heap_lock);
}

size_t galvan_guest_heap_used(void) {
    pthread_mutex_lock(&g_heap_lock);
    size_t u = g_heap_off;
    pthread_mutex_unlock(&g_heap_lock);
    return u;
}

/* v11.7.0: Lock-free Microsoft mimalloc backing for all Win64/UE5 guest allocations */
static void *guest_alloc_aligned(size_t size, size_t align, int zero) {
    if (align < 16) align = 16;
    /* Ensure power-of-two alignment for mimalloc */
    if ((align & (align - 1)) != 0) {
        size_t p2 = 16;
        while (p2 < align && p2 < 4096) p2 <<= 1;
        align = p2;
    }
    if (size == 0) size = 16;
#ifdef __ANDROID__
    return zero ? mi_zalloc_aligned(size, align) : mi_malloc_aligned(size, align);
#else
    pthread_mutex_lock(&g_heap_lock);
    ensure_guest_heap();
    if (!g_heap_base) { pthread_mutex_unlock(&g_heap_lock); return NULL; }
    size_t hdr_end = g_heap_off + 16;
    size_t aligned = (hdr_end + align - 1) & ~(align - 1);
    if (aligned + size > GALVAN_GUEST_HEAP_SIZE) { pthread_mutex_unlock(&g_heap_lock); return NULL; }
    uint8_t *ptr = g_heap_base + aligned;
    uint64_t *hdr = (uint64_t *)(ptr - 16);
    hdr[0] = GALVAN_HEAP_MAGIC; hdr[1] = (uint64_t)size;
    g_heap_off = aligned + size;
    pthread_mutex_unlock(&g_heap_lock);
    if (zero) memset(ptr, 0, size);
    return ptr;
#endif
}

static void guest_free_safe(void *ptr) {
#ifdef __ANDROID__
    if (ptr && mi_is_in_heap_region(ptr)) mi_free(ptr);
#else
    (void)ptr;
#endif
}

static void *guest_realloc_aligned(void *old_ptr, size_t new_size, size_t align) {
    if (!old_ptr) return guest_alloc_aligned(new_size, align, 0);
    if (new_size == 0) { guest_free_safe(old_ptr); return NULL; }
    if (align < 16) align = 16;
    if ((align & (align - 1)) != 0) {
        size_t p2 = 16;
        while (p2 < align && p2 < 4096) p2 <<= 1;
        align = p2;
    }
#ifdef __ANDROID__
    if (mi_is_in_heap_region(old_ptr)) {
        return mi_realloc_aligned(old_ptr, new_size, align);
    }
    void *np = mi_malloc_aligned(new_size, align);
    return np;
#else
    void *np = guest_alloc_aligned(new_size, align, 0);
    if (!np) return NULL;
    uintptr_t addr = (uintptr_t)old_ptr;
    uintptr_t base = (uintptr_t)g_heap_base;
    if (g_heap_base && addr >= base + 16 && addr < base + GALVAN_GUEST_HEAP_SIZE) {
        uint64_t *hdr = (uint64_t *)((uint8_t *)old_ptr - 16);
        if (hdr[0] == GALVAN_HEAP_MAGIC) {
            size_t old_sz = (size_t)hdr[1];
            memcpy(np, old_ptr, old_sz < new_size ? old_sz : new_size);
        }
    }
    return np;
#endif
}

static void shim_guest_malloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)guest_alloc_aligned((size_t)ctx->rcx, 16, 0);
}
static void shim_guest_calloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)guest_alloc_aligned((size_t)ctx->rcx * (size_t)ctx->rdx, 16, 1);
}
static void shim_guest_realloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)guest_realloc_aligned((void *)(uintptr_t)ctx->rcx, (size_t)ctx->rdx, 16);
}
static void shim_guest_aligned_malloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)guest_alloc_aligned((size_t)ctx->rcx, (size_t)ctx->rdx, 0);
}
static void shim_guest_aligned_realloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)guest_realloc_aligned((void *)(uintptr_t)ctx->rcx, (size_t)ctx->rdx, (size_t)ctx->r8);
}
static void shim_guest_free(GalvanCpuContext *ctx) {
    guest_free_safe((void *)(uintptr_t)ctx->rcx);
    ctx->rax = 0;
}
static void shim_guest_HeapAlloc(GalvanCpuContext *ctx) {
    int zero = ((ctx->rdx & 0x8ULL) != 0);
    ctx->rax = (uint64_t)(uintptr_t)guest_alloc_aligned((size_t)ctx->r8, 16, zero);
}
static void shim_guest_HeapFree(GalvanCpuContext *ctx) {
    guest_free_safe((void *)(uintptr_t)ctx->r8);
    ctx->rax = 1;
}
static void shim_guest_LocalAlloc(GalvanCpuContext *ctx) {
    int zero = ((ctx->rcx & 0x40ULL) != 0);
    ctx->rax = (uint64_t)(uintptr_t)guest_alloc_aligned((size_t)ctx->rdx, 16, zero);
}
static void shim_guest_LocalFree(GalvanCpuContext *ctx) {
    guest_free_safe((void *)(uintptr_t)ctx->rcx);
    ctx->rax = 0;
}
static void shim_CreateMemoryResourceNotification(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = 0x2000ULL;
}
static void shim_K32GetProcessMemoryInfo(GalvanCpuContext *ctx) {
    // BOOL K32GetProcessMemoryInfo(HANDLE hProcess, PPROCESS_MEMORY_COUNTERS ppsmemCounters, DWORD cb)
    uint8_t *p = (uint8_t *)(uintptr_t)ctx->rdx;
    uint32_t cb = (uint32_t)ctx->r8;
    if (p && cb >= 72) {
        memset(p, 0, cb);
        uint32_t sz = cb;
        uint64_t ws = 256ULL * 1024ULL * 1024ULL;
        uint64_t peak = 512ULL * 1024ULL * 1024ULL;
        memcpy(p + 0, &sz, 4);     // cb
        memcpy(p + 8, &peak, 8);   // PeakWorkingSetSize
        memcpy(p + 16, &ws, 8);    // WorkingSetSize
        memcpy(p + 56, &ws, 8);    // PagefileUsage
        memcpy(p + 64, &peak, 8);  // PeakPagefileUsage
    }
    ctx->rax = 1;
}
/* v8.0.0: real pthread-backed shim_TryEnterCriticalSection defined below */


static void shim_QueryMemoryResourceNotification(GalvanCpuContext *ctx) {
    // BOOL QueryMemoryResourceNotification(HANDLE ResourceNotificationHandle, PBOOL ResourceState)
    if (ctx->rdx) {
        int32_t state = 0; // FALSE = not low memory
        memcpy((void *)(uintptr_t)ctx->rdx, &state, 4);
    }
    ctx->rax = 1;
}

static void shim_wcsncpy(GalvanCpuContext *ctx) {
    uint16_t *dst = (uint16_t *)(uintptr_t)ctx->rcx;
    const uint16_t *src = (const uint16_t *)(uintptr_t)ctx->rdx;
    size_t n = (size_t)ctx->r8;
    if (dst && src) {
        size_t i = 0;
        for (; i < n && src[i]; i++) dst[i] = src[i];
        for (; i < n; i++) dst[i] = 0;
    }
    ctx->rax = ctx->rcx;
}

static void shim_wcsncmp(GalvanCpuContext *ctx) {
    const uint16_t *a = (const uint16_t *)(uintptr_t)ctx->rcx;
    const uint16_t *b = (const uint16_t *)(uintptr_t)ctx->rdx;
    size_t n = (size_t)ctx->r8;
    int32_t res = 0;
    if (a && b) {
        for (size_t i = 0; i < n; i++) {
            if (a[i] != b[i] || a[i] == 0) { res = (int32_t)a[i] - (int32_t)b[i]; break; }
        }
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

static inline uint16_t w_tolower(uint16_t c) { return (c >= 'A' && c <= 'Z') ? (uint16_t)(c + 32) : c; }

static void shim_wcsicmp(GalvanCpuContext *ctx) {
    const uint16_t *a = (const uint16_t *)(uintptr_t)ctx->rcx;
    const uint16_t *b = (const uint16_t *)(uintptr_t)ctx->rdx;
    int32_t res = 0;
    if (a && b) {
        while (*a || *b) {
            uint16_t ca = w_tolower(*a++), cb = w_tolower(*b++);
            if (ca != cb) { res = (int32_t)ca - (int32_t)cb; break; }
        }
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

static void shim_wcschr(GalvanCpuContext *ctx) {
    const uint16_t *s = (const uint16_t *)(uintptr_t)ctx->rcx;
    uint16_t c = (uint16_t)ctx->rdx;
    if (!s) { ctx->rax = 0; return; }
    for (;; s++) {
        if (*s == c) { ctx->rax = (uint64_t)(uintptr_t)s; return; }
        if (*s == 0) { ctx->rax = 0; return; }
    }
}

static void shim_wcsrchr(GalvanCpuContext *ctx) {
    const uint16_t *s = (const uint16_t *)(uintptr_t)ctx->rcx;
    uint16_t c = (uint16_t)ctx->rdx;
    const uint16_t *last = NULL;
    if (!s) { ctx->rax = 0; return; }
    for (;; s++) {
        if (*s == c) last = s;
        if (*s == 0) break;
    }
    ctx->rax = (uint64_t)(uintptr_t)last;
}

static void shim_wcsstr(GalvanCpuContext *ctx) {
    const uint16_t *hay = (const uint16_t *)(uintptr_t)ctx->rcx;
    const uint16_t *ned = (const uint16_t *)(uintptr_t)ctx->rdx;
    if (!hay || !ned) { ctx->rax = 0; return; }
    if (!*ned) { ctx->rax = ctx->rcx; return; }
    for (; *hay; hay++) {
        size_t i = 0;
        while (ned[i] && hay[i] == ned[i]) i++;
        if (!ned[i]) { ctx->rax = (uint64_t)(uintptr_t)hay; return; }
    }
    ctx->rax = 0;
}

static size_t format_win64_wide(uint16_t *buf, size_t cnt, const uint16_t *fmt, const uint64_t *va) {
    if (!fmt) return 0;
    size_t out_n = 0;
    size_t arg_i = 0;
    #define WPUT(ch) do { if (buf && cnt > 0 && out_n + 1 < cnt) buf[out_n] = (uint16_t)(ch); out_n++; } while (0)
    const uint16_t *p = fmt;
    size_t fmt_guard = 0;
    while (*p && ++fmt_guard < 8192) {
        if (*p != '%') { WPUT(*p++); continue; }
        p++;
        if (*p == '%') { WPUT('%'); p++; continue; }
        /* Flags */
        int flag_zero = 0, flag_minus = 0, flag_plus = 0; (void)flag_plus;
        while (*p == '-' || *p == '+' || *p == '0' || *p == ' ' || *p == '#') {
            if (*p == '0') flag_zero = 1;
            else if (*p == '-') flag_minus = 1;
            else if (*p == '+') flag_plus = 1;
            p++;
        }
        /* Width */
        int width = 0;
        if (*p == '*') { width = va ? (int)va[arg_i++] : 0; p++; }
        else { while (*p >= '0' && *p <= '9') { if (width < 256) width = width * 10 + (*p - '0'); p++; } }
        if (width < -256) width = -256;
        if (width > 256) width = 256;
        /* Precision */
        int prec = -1;
        if (*p == '.') {
            p++;
            prec = 0;
            if (*p == '*') { prec = va ? (int)va[arg_i++] : 0; p++; }
            else { while (*p >= '0' && *p <= '9') { if (prec < 4096) prec = prec * 10 + (*p - '0'); p++; } }
            if (prec < 0) prec = -1;
            if (prec > 4096) prec = 4096;
        }
        /* Length modifier */
        int is_long = 0, is_short = 0;
        if (*p == 'l') { is_long = 1; p++; if (*p == 'l') { is_long = 2; p++; } }
        else if (*p == 'h') { is_short = 1; p++; if (*p == 'h') p++; }
        else if (*p == 'z' || *p == 't' || *p == 'j') { is_long = 2; p++; }
        else if (*p == 'I') {
            p++;
            if (p[0] == '6' && p[1] == '4') { is_long = 2; p += 2; }
            else if (p[0] == '3' && p[1] == '2') { p += 2; }
            else { is_long = 2; }
        }
        uint16_t spec = *p ? *p++ : 0;
        uint64_t val = va ? va[arg_i++] : 0;
        char tmp[128];
        if (spec == 's' || spec == 'S') {
            int narrow = (spec == 'S' || is_short);
            if (!narrow) {
                const uint16_t *ws = (const uint16_t *)(uintptr_t)val;
                if (!ws) {
                    const char *nl = "(null)";
                    for (size_t k = 0; nl[k]; k++) WPUT((uint8_t)nl[k]);
                } else {
                    int sl = 0;
                    while (sl < 4096 && ws[sl] && (prec < 0 || sl < prec)) sl++;
                    if (!flag_minus && width > sl) for (int k = 0; k < width - sl; k++) WPUT(' ');
                    for (int k = 0; k < sl; k++) WPUT(ws[k]);
                    if (flag_minus && width > sl) for (int k = 0; k < width - sl; k++) WPUT(' ');
                }
            } else {
                const char *as = (const char *)(uintptr_t)val;
                if (!as) as = "(null)";
                int sl = 0;
                while (sl < 4096 && as[sl] && (prec < 0 || sl < prec)) sl++;
                if (!flag_minus && width > sl) for (int k = 0; k < width - sl; k++) WPUT(' ');
                for (int k = 0; k < sl; k++) WPUT((uint8_t)as[k]);
                if (flag_minus && width > sl) for (int k = 0; k < width - sl; k++) WPUT(' ');
            }
        } else if (spec == 'c' || spec == 'C') {
            WPUT((uint16_t)(val & 0xFFFFu));
        } else if (spec == 'd' || spec == 'i') {
            long long sv = (is_long >= 2) ? (long long)val : (long long)(int32_t)val;
            char fbuf[32];
            int n;
            if (prec >= 0) {
                snprintf(fbuf, sizeof(fbuf), "%%%s%s*.*lld", flag_minus ? "-" : "", flag_plus ? "+" : "");
                n = snprintf(tmp, sizeof(tmp), fbuf, width, prec, sv);
            } else {
                snprintf(fbuf, sizeof(fbuf), "%%%s%s%s*lld", flag_minus ? "-" : "", flag_plus ? "+" : "", flag_zero ? "0" : "");
                n = snprintf(tmp, sizeof(tmp), fbuf, width, sv);
            }
            for (int k = 0; k < n && k < (int)sizeof(tmp); k++) WPUT((uint8_t)tmp[k]);
        } else if (spec == 'u' || spec == 'x' || spec == 'X' || spec == 'p') {
            unsigned long long uv = (is_long >= 2 || spec == 'p') ? (unsigned long long)val : (unsigned long long)(uint32_t)val;
            char fbuf[32];
            char sc = (spec == 'p') ? 'X' : (char)spec;
            int n;
            if (prec >= 0) {
                snprintf(fbuf, sizeof(fbuf), "%%%s*.*ll%c", flag_minus ? "-" : "", sc);
                n = snprintf(tmp, sizeof(tmp), fbuf, width, prec, uv);
            } else {
                snprintf(fbuf, sizeof(fbuf), "%%%s%s*ll%c", flag_minus ? "-" : "", flag_zero ? "0" : "", sc);
                n = snprintf(tmp, sizeof(tmp), fbuf, width, uv);
            }
            for (int k = 0; k < n && k < (int)sizeof(tmp); k++) WPUT((uint8_t)tmp[k]);
        } else if (spec == 'f' || spec == 'F' || spec == 'g' || spec == 'G' || spec == 'e' || spec == 'E') {
            double dv = 0.0;
            memcpy(&dv, &val, sizeof(dv));
            int n = (prec >= 0) ? snprintf(tmp, sizeof(tmp), "%.*f", prec, dv) : snprintf(tmp, sizeof(tmp), "%g", dv);
            for (int k = 0; k < n && k < (int)sizeof(tmp); k++) WPUT((uint8_t)tmp[k]);
        } else if (spec) {
            WPUT('%'); WPUT(spec);
        }
    }
    if (buf && cnt > 0) {
        buf[(out_n < cnt) ? out_n : (cnt - 1)] = 0;
    }
    #undef WPUT
    return out_n;
}

static size_t format_win64_narrow(char *buf, size_t cnt, const char *fmt, const uint64_t *va) {
    if (!fmt) return 0;
    size_t out_n = 0;
    size_t arg_i = 0;
    #define CPUT(ch) do { if (buf && cnt > 0 && out_n + 1 < cnt) buf[out_n] = (char)(ch); out_n++; } while (0)
    const char *p = fmt;
    size_t fmt_guard = 0;
    while (*p && ++fmt_guard < 8192) {
        if (*p != '%') { CPUT(*p++); continue; }
        p++;
        if (*p == '%') { CPUT('%'); p++; continue; }
        int flag_zero = 0, flag_minus = 0, flag_plus = 0; (void)flag_plus;
        while (*p == '-' || *p == '+' || *p == '0' || *p == ' ' || *p == '#') {
            if (*p == '0') flag_zero = 1;
            else if (*p == '-') flag_minus = 1;
            else if (*p == '+') flag_plus = 1;
            p++;
        }
        int width = 0;
        if (*p == '*') { width = va ? (int)va[arg_i++] : 0; p++; }
        else { while (*p >= '0' && *p <= '9') { if (width < 256) width = width * 10 + (*p - '0'); p++; } }
        if (width < -256) width = -256;
        if (width > 256) width = 256;
        int prec = -1;
        if (*p == '.') {
            p++;
            prec = 0;
            if (*p == '*') { prec = va ? (int)va[arg_i++] : 0; p++; }
            else { while (*p >= '0' && *p <= '9') { if (prec < 4096) prec = prec * 10 + (*p - '0'); p++; } }
            if (prec < 0) prec = -1;
            if (prec > 4096) prec = 4096;
        }
        int is_long = 0;
        if (*p == 'l') { is_long = 1; p++; if (*p == 'l') { is_long = 2; p++; } }
        else if (*p == 'h') { p++; if (*p == 'h') p++; }
        else if (*p == 'z' || *p == 't' || *p == 'j') { is_long = 2; p++; }
        else if (*p == 'I') {
            p++;
            if (p[0] == '6' && p[1] == '4') { is_long = 2; p += 2; }
            else if (p[0] == '3' && p[1] == '2') { p += 2; }
            else { is_long = 2; }
        }
        char spec = *p ? *p++ : 0;
        uint64_t val = va ? va[arg_i++] : 0;
        char tmp[128];
        if (spec == 's' || spec == 'S') {
            int wide = (spec == 'S' || is_long == 1);
            if (!wide) {
                const char *as = (const char *)(uintptr_t)val;
                if (!as) as = "(null)";
                int sl = 0;
                while (sl < 4096 && as[sl] && (prec < 0 || sl < prec)) sl++;
                for (int k = 0; k < sl; k++) CPUT(as[k]);
            } else {
                const uint16_t *ws = (const uint16_t *)(uintptr_t)val;
                if (!ws) {
                    const char *nl = "(null)";
                    for (size_t k = 0; nl[k]; k++) CPUT(nl[k]);
                } else {
                    int sl = 0;
                    while (sl < 4096 && ws[sl] && (prec < 0 || sl < prec)) sl++;
                    for (int k = 0; k < sl; k++) CPUT((ws[k] < 0x80) ? (char)ws[k] : '?');
                }
            }
        } else if (spec == 'c' || spec == 'C') {
            CPUT((char)(val & 0xFFu));
        } else if (spec == 'd' || spec == 'i') {
            long long sv = (is_long >= 2) ? (long long)val : (long long)(int32_t)val;
            char fbuf[32];
            int n;
            if (prec >= 0) {
                snprintf(fbuf, sizeof(fbuf), "%%%s%s*.*lld", flag_minus ? "-" : "", flag_plus ? "+" : "");
                n = snprintf(tmp, sizeof(tmp), fbuf, width, prec, sv);
            } else {
                snprintf(fbuf, sizeof(fbuf), "%%%s%s%s*lld", flag_minus ? "-" : "", flag_plus ? "+" : "", flag_zero ? "0" : "");
                n = snprintf(tmp, sizeof(tmp), fbuf, width, sv);
            }
            for (int k = 0; k < n && k < (int)sizeof(tmp); k++) CPUT(tmp[k]);
        } else if (spec == 'u' || spec == 'x' || spec == 'X' || spec == 'p') {
            unsigned long long uv = (is_long >= 2 || spec == 'p') ? (unsigned long long)val : (unsigned long long)(uint32_t)val;
            char fbuf[32];
            char sc = (spec == 'p') ? 'X' : spec;
            int n;
            if (prec >= 0) {
                snprintf(fbuf, sizeof(fbuf), "%%%s*.*ll%c", flag_minus ? "-" : "", sc);
                n = snprintf(tmp, sizeof(tmp), fbuf, width, prec, uv);
            } else {
                snprintf(fbuf, sizeof(fbuf), "%%%s%s*ll%c", flag_minus ? "-" : "", flag_zero ? "0" : "", sc);
                n = snprintf(tmp, sizeof(tmp), fbuf, width, uv);
            }
            for (int k = 0; k < n && k < (int)sizeof(tmp); k++) CPUT(tmp[k]);
        } else if (spec == 'f' || spec == 'F' || spec == 'g' || spec == 'G' || spec == 'e' || spec == 'E') {
            double dv = 0.0;
            memcpy(&dv, &val, sizeof(dv));
            int n = (prec >= 0) ? snprintf(tmp, sizeof(tmp), "%.*f", prec, dv) : snprintf(tmp, sizeof(tmp), "%g", dv);
            for (int k = 0; k < n && k < (int)sizeof(tmp); k++) CPUT(tmp[k]);
        } else if (spec) {
            CPUT('%'); CPUT(spec);
        }
    }
    if (buf && cnt > 0) {
        buf[(out_n < cnt) ? out_n : (cnt - 1)] = '\0';
    }
    #undef CPUT
    return out_n;
}

static void shim_stdio_common_vswprintf(GalvanCpuContext *ctx) {
    // int __stdio_common_vswprintf(uint64_t opts, wchar_t *buf, size_t cnt, const wchar_t *fmt, locale, va_list)
    uint16_t *buf = (uint16_t *)(uintptr_t)ctx->rdx;
    size_t cnt = (size_t)ctx->r8;
    const uint16_t *fmt = (const uint16_t *)(uintptr_t)ctx->r9;
    const uint64_t *va = NULL;
    if (ctx->rsp >= 0x10000ULL) {
        uint64_t va_addr = *(const uint64_t *)(uintptr_t)(ctx->rsp + 48);
        if (va_addr >= 0x10000ULL) va = (const uint64_t *)(uintptr_t)va_addr;
    }
    size_t n = format_win64_wide(buf, cnt, fmt, va);
    ctx->rax = (uint64_t)n;
}

static void shim_stdio_common_vsprintf(GalvanCpuContext *ctx) {
    // int __stdio_common_vsprintf(uint64_t opts, char *buf, size_t cnt, const char *fmt, locale, va_list)
    char *buf = (char *)(uintptr_t)ctx->rdx;
    size_t cnt = (size_t)ctx->r8;
    const char *fmt = (const char *)(uintptr_t)ctx->r9;
    const uint64_t *va = NULL;
    if (ctx->rsp >= 0x10000ULL) {
        uint64_t va_addr = *(const uint64_t *)(uintptr_t)(ctx->rsp + 48);
        if (va_addr >= 0x10000ULL) va = (const uint64_t *)(uintptr_t)va_addr;
    }
    size_t n = format_win64_narrow(buf, cnt, fmt, va);
    ctx->rax = (uint64_t)n;
}

static void shim_stdio_common_vsnprintf_s(GalvanCpuContext *ctx) {
    // int __stdio_common_vsnprintf_s(opts, char *buf, size_t bufsz, size_t maxcount, const char *fmt, locale, va_list)
    char *buf = (char *)(uintptr_t)ctx->rdx;
    size_t cnt = (size_t)ctx->r8;
    const char *fmt = NULL;
    const uint64_t *va = NULL;
    if (ctx->rsp >= 0x10000ULL) {
        uint64_t fmt_addr = *(const uint64_t *)(uintptr_t)(ctx->rsp + 40);
        uint64_t va_addr  = *(const uint64_t *)(uintptr_t)(ctx->rsp + 56);
        if (fmt_addr >= 0x10000ULL) fmt = (const char *)(uintptr_t)fmt_addr;
        if (va_addr >= 0x10000ULL)  va  = (const uint64_t *)(uintptr_t)va_addr;
    }
    size_t n = format_win64_narrow(buf, cnt, fmt, va);
    ctx->rax = (uint64_t)n;
}


static int g_crt_commode = 0;
static uint64_t g_crt_iob[3][8];
static uint16_t *g_wenviron_empty[2] = { NULL, NULL };
static uint16_t **g_wenviron_ptr = g_wenviron_empty;
static void *g_cur_exc = NULL;
static void *g_cur_exc_ctx = NULL;
static int g_sys_nerr_val = 1;
static const char *g_sys_errlist_arr[2] = { "No error", NULL };
static const char g_locale_c[] = "C";
static uint64_t g_dummy_locale[8];

static void shim_p_commode(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)(uintptr_t)&g_crt_commode; }
static void shim_acrt_iob_func(GalvanCpuContext *ctx) {
    uint32_t idx = (uint32_t)ctx->rcx;
    if (idx > 2) idx = 1;
    ctx->rax = (uint64_t)(uintptr_t)&g_crt_iob[idx][0];
}
static void shim_p_wenviron(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)(uintptr_t)&g_wenviron_ptr; }
static void shim_current_exception(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)(uintptr_t)&g_cur_exc; }
static void shim_current_exception_context(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)(uintptr_t)&g_cur_exc_ctx; }
static void shim_sys_nerr(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)(uintptr_t)&g_sys_nerr_val; }
static void shim_sys_errlist(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)(uintptr_t)g_sys_errlist_arr; }
static void shim_getpid(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)getpid(); }
static void shim_setlocale(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)(uintptr_t)g_locale_c; }
static void shim_create_locale(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)(uintptr_t)g_dummy_locale; }


/* v5.8: Chunked 256 MB VirtualAlloc Arenas (up to 16 chunks = 4 GB, max 16 Unicorn2 regions instead of 3,828!) */
#define MAX_VALLOC_REGIONS 8192
#define MAX_VALLOC_FREE    2048
#define MAX_ARENA_CHUNKS   16
#define ARENA_CHUNK_SIZE   (256ULL * 1024ULL * 1024ULL)
typedef struct { uintptr_t base; size_t size; int in_arena; } VAllocRegion;
typedef struct { uintptr_t base; size_t size; size_t off; } ArenaChunk;
static VAllocRegion    g_valloc_regions[MAX_VALLOC_REGIONS];
static VAllocRegion    g_valloc_free[MAX_VALLOC_FREE];
static int             g_valloc_free_count = 0;
static ArenaChunk      g_arena_chunks[MAX_ARENA_CHUNKS];
static int             g_arena_chunk_count = 0;
static pthread_mutex_t g_valloc_lock = PTHREAD_MUTEX_INITIALIZER;

static int alloc_arena_chunk_locked(size_t min_sz) {
    if (g_arena_chunk_count >= MAX_ARENA_CHUNKS) return -1;
    const size_t gran = 0x10000u;
    size_t want = (size_t)ARENA_CHUNK_SIZE;
    if (min_sz > want) want = (min_sz + gran - 1u) & ~(gran - 1u);
    void *raw = mmap(NULL, want + gran, PROT_READ | PROT_WRITE,
                     MAP_PRIVATE | MAP_ANONYMOUS | MAP_NORESERVE, -1, 0);
    if (raw == MAP_FAILED) return -1;
    uintptr_t raw_u = (uintptr_t)raw;
    uintptr_t aligned = (raw_u + (gran - 1u)) & ~(uintptr_t)(gran - 1u);
    size_t head = (size_t)(aligned - raw_u);
    size_t tail = (size_t)((raw_u + want + gran) - (aligned + want));
    if (head > 0) munmap((void *)raw_u, head);
    if (tail > 0) munmap((void *)(aligned + want), tail);
    int rc = galvan_jit_map_region((uint64_t)aligned, want);
    if (rc != 0) {
        munmap((void *)aligned, want);
        galvan_jit_trace_printf("[ARENA] Chunk #%d (%zu MB) map failed rc=%d\n",
            g_arena_chunk_count, want / (1024u * 1024u), rc);
        return -1;
    }
    int idx = g_arena_chunk_count++;
    g_arena_chunks[idx].base = aligned;
    g_arena_chunks[idx].size = want;
    g_arena_chunks[idx].off  = 0;
    galvan_jit_trace_printf("[ARENA] Mapped %zu MB chunk #%d @ 0x%llx\n",
        want / (1024u * 1024u), idx + 1, (unsigned long long)aligned);
    return idx;
}

static void shim_VirtualAlloc_64k(GalvanCpuContext *ctx) {
    // LPVOID VirtualAlloc(LPVOID lpAddress, SIZE_T dwSize, DWORD flAllocationType, DWORD flProtect)
    uintptr_t req_addr = (uintptr_t)ctx->rcx;
    size_t req_sz = (size_t)ctx->rdx;
    if (req_sz == 0) req_sz = 0x10000u;
    size_t sz = (req_sz + 0xFFFu) & ~0xFFFu;

    if (req_addr != 0) {
        uintptr_t page = req_addr & ~(uintptr_t)0xFFFu;
        size_t span = ((req_addr + sz - page) + 0xFFFu) & ~0xFFFu;
        mprotect((void *)page, span, PROT_READ | PROT_WRITE);
        ctx->rax = (uint64_t)req_addr;
        return;
    }

    const size_t gran = 0x10000u; // 64 KB Windows dwAllocationGranularity
    size_t alloc_sz = (sz + (gran - 1u)) & ~(gran - 1u);

    pthread_mutex_lock(&g_valloc_lock);
    uintptr_t aligned = 0;
    int in_arena = 0;

    /* Fast path 1: reuse a freed arena block */
    for (int i = 0; i < g_valloc_free_count; i++) {
        if (g_valloc_free[i].size >= alloc_sz && g_valloc_free[i].size <= alloc_sz + (256u * 1024u)) {
            aligned = g_valloc_free[i].base;
            alloc_sz = g_valloc_free[i].size;
            g_valloc_free[i] = g_valloc_free[--g_valloc_free_count];
            in_arena = 1;
            break;
        }
    }
    /* Fast path 2: bump-allocate inside an existing 256 MB chunk */
    if (!aligned) {
        for (int c = 0; c < g_arena_chunk_count; c++) {
            if (g_arena_chunks[c].off + alloc_sz <= g_arena_chunks[c].size) {
                aligned = g_arena_chunks[c].base + g_arena_chunks[c].off;
                g_arena_chunks[c].off += alloc_sz;
                in_arena = 1;
                break;
            }
        }
    }
    /* Fast path 3: allocate a new 256 MB chunk */
    if (!aligned && alloc_sz <= (size_t)ARENA_CHUNK_SIZE) {
        int c = alloc_arena_chunk_locked(alloc_sz);
        if (c >= 0) {
            aligned = g_arena_chunks[c].base + g_arena_chunks[c].off;
            g_arena_chunks[c].off += alloc_sz;
            in_arena = 1;
        }
    }
    pthread_mutex_unlock(&g_valloc_lock);

    if (!aligned) {
        size_t total = alloc_sz + gran;
        void *raw = mmap(NULL, total, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (raw == MAP_FAILED) {
            ctx->rax = 0;
            return;
        }
        uintptr_t raw_u = (uintptr_t)raw;
        aligned = (raw_u + (gran - 1u)) & ~(uintptr_t)(gran - 1u);
        size_t head = (size_t)(aligned - raw_u);
        size_t tail = (size_t)((raw_u + total) - (aligned + alloc_sz));
        if (head > 0) munmap((void *)raw_u, head);
        if (tail > 0) munmap((void *)(aligned + alloc_sz), tail);
        galvan_jit_map_region((uint64_t)aligned, alloc_sz);
    }

    pthread_mutex_lock(&g_valloc_lock);
    for (int i = 0; i < MAX_VALLOC_REGIONS; i++) {
        if (g_valloc_regions[i].base == 0) {
            g_valloc_regions[i].base = aligned;
            g_valloc_regions[i].size = alloc_sz;
            g_valloc_regions[i].in_arena = in_arena;
            break;
        }
    }
    pthread_mutex_unlock(&g_valloc_lock);

    ctx->rax = (uint64_t)aligned;
}

static void shim_VirtualFree_64k(GalvanCpuContext *ctx) {
    // BOOL VirtualFree(LPVOID lpAddress, SIZE_T dwSize, DWORD dwFreeType)
    uintptr_t addr = (uintptr_t)ctx->rcx;
    size_t    sz   = (size_t)ctx->rdx;
    uint32_t  ft   = (uint32_t)ctx->r8;
    if (!addr) { ctx->rax = 0; return; }

    if (ft & 0x8000u) { // MEM_RELEASE
        size_t found_sz = 0;
        int found_in_arena = 0;
        pthread_mutex_lock(&g_valloc_lock);
        for (int i = 0; i < MAX_VALLOC_REGIONS; i++) {
            if (g_valloc_regions[i].base == addr) {
                found_sz = g_valloc_regions[i].size;
                found_in_arena = g_valloc_regions[i].in_arena;
                g_valloc_regions[i].base = 0;
                g_valloc_regions[i].size = 0;
                g_valloc_regions[i].in_arena = 0;
                if (found_in_arena && g_valloc_free_count < MAX_VALLOC_FREE) {
                    g_valloc_free[g_valloc_free_count].base = addr;
                    g_valloc_free[g_valloc_free_count].size = found_sz;
                    g_valloc_free[g_valloc_free_count].in_arena = 1;
                    g_valloc_free_count++;
                }
                break;
            }
        }
        pthread_mutex_unlock(&g_valloc_lock);
        if (found_sz > 0) {
            if (found_in_arena) {
                /* Reclaim physical RAM without touching Unicorn2 memory topology! */
                madvise((void *)addr, found_sz, MADV_DONTNEED);
            } else {
                galvan_jit_unmap_region((uint64_t)addr, found_sz);
                munmap((void *)addr, found_sz);
            }
        }
        ctx->rax = 1;
        return;
    }
    if ((ft & 0x4000u) && sz > 0) { // MEM_DECOMMIT: reclaim physical pages, keep reservation mapped!
        uintptr_t page = addr & ~(uintptr_t)0xFFFu;
        size_t span = ((addr + sz - page) + 0xFFFu) & ~0xFFFu;
        madvise((void *)page, span, MADV_DONTNEED);
    }
    ctx->rax = 1;
}

static void shim_strncpy(GalvanCpuContext *ctx) {
    char *dst = (char *)(uintptr_t)ctx->rcx;
    const char *src = (const char *)(uintptr_t)ctx->rdx;
    if (dst && src) strncpy(dst, src, (size_t)ctx->r8);
    ctx->rax = ctx->rcx;
}
static void shim_strncat(GalvanCpuContext *ctx) {
    char *dst = (char *)(uintptr_t)ctx->rcx;
    const char *src = (const char *)(uintptr_t)ctx->rdx;
    if (dst && src) strncat(dst, src, (size_t)ctx->r8);
    ctx->rax = ctx->rcx;
}
static void shim_strncmp(GalvanCpuContext *ctx) {
    const char *a = (const char *)(uintptr_t)ctx->rcx;
    const char *b = (const char *)(uintptr_t)ctx->rdx;
    ctx->rax = (uint64_t)(int64_t)((a && b) ? strncmp(a, b, (size_t)ctx->r8) : 0);
}
static void shim_strcmp(GalvanCpuContext *ctx) {
    const char *a = (const char *)(uintptr_t)ctx->rcx;
    const char *b = (const char *)(uintptr_t)ctx->rdx;
    ctx->rax = (uint64_t)(int64_t)((a && b) ? strcmp(a, b) : 0);
}
static void shim_strlen(GalvanCpuContext *ctx) {
    const char *a = (const char *)(uintptr_t)ctx->rcx;
    ctx->rax = a ? (uint64_t)strlen(a) : 0ULL;
}
static void shim_strchr(GalvanCpuContext *ctx) {
    const char *a = (const char *)(uintptr_t)ctx->rcx;
    ctx->rax = a ? (uint64_t)(uintptr_t)strchr(a, (int)ctx->rdx) : 0ULL;
}
static void shim_strrchr(GalvanCpuContext *ctx) {
    const char *a = (const char *)(uintptr_t)ctx->rcx;
    ctx->rax = a ? (uint64_t)(uintptr_t)strrchr(a, (int)ctx->rdx) : 0ULL;
}
static void shim_strstr(GalvanCpuContext *ctx) {
    const char *a = (const char *)(uintptr_t)ctx->rcx;
    const char *b = (const char *)(uintptr_t)ctx->rdx;
    ctx->rax = (a && b) ? (uint64_t)(uintptr_t)strstr(a, b) : 0ULL;
}


/* Real Win64 Date/Time shims (fixes UE5 FDateTime::UtcNow / Now validation!) */
static void tm_to_systemtime(const struct tm *tmv, uint16_t ms, uint8_t *st) {
    uint16_t vals[8] = {
        (uint16_t)(tmv->tm_year + 1900),
        (uint16_t)(tmv->tm_mon + 1),
        (uint16_t)(tmv->tm_wday),
        (uint16_t)(tmv->tm_mday),
        (uint16_t)(tmv->tm_hour),
        (uint16_t)(tmv->tm_min),
        (uint16_t)(tmv->tm_sec),
        ms
    };
    memcpy(st, vals, 16);
}

static void shim_GetSystemTime(GalvanCpuContext *ctx) {
    if (ctx->rcx) {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        struct tm tmv;
        gmtime_r(&ts.tv_sec, &tmv);
        tm_to_systemtime(&tmv, (uint16_t)(ts.tv_nsec / 1000000L), (uint8_t *)(uintptr_t)ctx->rcx);
    }
    ctx->rax = 0;
}

static void shim_GetLocalTime(GalvanCpuContext *ctx) {
    if (ctx->rcx) {
        struct timespec ts;
        clock_gettime(CLOCK_REALTIME, &ts);
        struct tm tmv;
        localtime_r(&ts.tv_sec, &tmv);
        tm_to_systemtime(&tmv, (uint16_t)(ts.tv_nsec / 1000000L), (uint8_t *)(uintptr_t)ctx->rcx);
    }
    ctx->rax = 0;
}

static void shim_FileTimeToSystemTime(GalvanCpuContext *ctx) {
    if (!ctx->rcx || !ctx->rdx) { ctx->rax = 0; return; }
    uint64_t ft = 0;
    memcpy(&ft, (const void *)(uintptr_t)ctx->rcx, 8);
    // 11644473600 seconds between 1601-01-01 and 1970-01-01
    uint64_t epoch_100ns = 116444736000000000ULL;
    time_t sec = (ft >= epoch_100ns) ? (time_t)((ft - epoch_100ns) / 10000000ULL) : 0;
    uint16_t ms = (uint16_t)((ft / 10000ULL) % 1000ULL);
    struct tm tmv;
    gmtime_r(&sec, &tmv);
    tm_to_systemtime(&tmv, ms, (uint8_t *)(uintptr_t)ctx->rdx);
    ctx->rax = 1;
}

static void shim_SystemTimeToFileTime(GalvanCpuContext *ctx) {
    if (!ctx->rcx || !ctx->rdx) { ctx->rax = 0; return; }
    uint16_t vals[8];
    memcpy(vals, (const void *)(uintptr_t)ctx->rcx, 16);
    struct tm tmv;
    memset(&tmv, 0, sizeof(tmv));
    tmv.tm_year = (int)vals[0] - 1900;
    tmv.tm_mon  = (int)vals[1] - 1;
    tmv.tm_mday = (int)vals[3];
    tmv.tm_hour = (int)vals[4];
    tmv.tm_min  = (int)vals[5];
    tmv.tm_sec  = (int)vals[6];
    time_t sec = timegm(&tmv);
    if (sec < 0) sec = 0;
    uint64_t ft = ((uint64_t)sec * 10000000ULL) + 116444736000000000ULL + ((uint64_t)vals[7] * 10000ULL);
    memcpy((void *)(uintptr_t)ctx->rdx, &ft, 8);
    ctx->rax = 1;
}

static void shim_SystemTimeToTzSpecificLocalTime(GalvanCpuContext *ctx) {
    if (ctx->rdx && ctx->r8) {
        memcpy((void *)(uintptr_t)ctx->r8, (const void *)(uintptr_t)ctx->rdx, 16);
        ctx->rax = 1;
    } else {
        ctx->rax = 0;
    }
}

static void shim_GetTimeZoneInformation(GalvanCpuContext *ctx) {
    if (ctx->rcx) memset((void *)(uintptr_t)ctx->rcx, 0, 172);
    ctx->rax = 0; // TIME_ZONE_ID_UNKNOWN (UTC)
}

static void shim_GetDynamicTimeZoneInformation(GalvanCpuContext *ctx) {
    if (ctx->rcx) memset((void *)(uintptr_t)ctx->rcx, 0, 432);
    ctx->rax = 0;
}

static void shim_QueryPerformanceFrequency(GalvanCpuContext *ctx) {
    if (ctx->rcx) {
        uint64_t freq = 10000000ULL;
        memcpy((void *)(uintptr_t)ctx->rcx, &freq, 8);
    }
    ctx->rax = 1;
}

static void shim_time64(GalvanCpuContext *ctx) {
    int64_t now = (int64_t)time(NULL);
    if (ctx->rcx) memcpy((void *)(uintptr_t)ctx->rcx, &now, 8);
    ctx->rax = (uint64_t)now;
}

static void fill_win_tm(int32_t *dst, const struct tm *tmv) {
    dst[0] = tmv->tm_sec;
    dst[1] = tmv->tm_min;
    dst[2] = tmv->tm_hour;
    dst[3] = tmv->tm_mday;
    dst[4] = tmv->tm_mon;
    dst[5] = tmv->tm_year;
    dst[6] = tmv->tm_wday;
    dst[7] = tmv->tm_yday;
    dst[8] = tmv->tm_isdst;
}

static void shim_gmtime64_s(GalvanCpuContext *ctx) {
    if (!ctx->rcx || !ctx->rdx) { ctx->rax = 22; return; }
    int64_t t64 = 0;
    memcpy(&t64, (const void *)(uintptr_t)ctx->rdx, 8);
    time_t tt = (time_t)t64;
    struct tm tmv;
    gmtime_r(&tt, &tmv);
    fill_win_tm((int32_t *)(uintptr_t)ctx->rcx, &tmv);
    ctx->rax = 0;
}

static void shim_localtime64_s(GalvanCpuContext *ctx) {
    if (!ctx->rcx || !ctx->rdx) { ctx->rax = 22; return; }
    int64_t t64 = 0;
    memcpy(&t64, (const void *)(uintptr_t)ctx->rdx, 8);
    time_t tt = (time_t)t64;
    struct tm tmv;
    localtime_r(&tt, &tmv);
    fill_win_tm((int32_t *)(uintptr_t)ctx->rcx, &tmv);
    ctx->rax = 0;
}

static int32_t g_static_win_tm[9];
static void shim_gmtime64(GalvanCpuContext *ctx) {
    int64_t t64 = 0;
    if (ctx->rcx) memcpy(&t64, (const void *)(uintptr_t)ctx->rcx, 8);
    time_t tt = (time_t)t64;
    struct tm tmv;
    gmtime_r(&tt, &tmv);
    fill_win_tm(g_static_win_tm, &tmv);
    ctx->rax = (uint64_t)(uintptr_t)g_static_win_tm;
}


/* Character classification, sync handles, and SHGetKnownFolderPath */
static void shim_iswxdigit(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) ? 1ULL : 0ULL;
}
static void shim_iswalpha(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = ((c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) ? 1ULL : 0ULL;
}
static void shim_iswalnum(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = ((c >= '0' && c <= '9') || (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z')) ? 1ULL : 0ULL;
}
static void shim_isalpha(GalvanCpuContext *ctx) { shim_iswalpha(ctx); }
static void shim_isdigit(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = (c >= '0' && c <= '9') ? 1ULL : 0ULL;
}
static void shim_isprint(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = (c >= 0x20 && c < 0x7F) ? 1ULL : 0ULL;
}
static void shim_isspace(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = (c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f') ? 1ULL : 0ULL;
}
static void shim_isupper(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = (c >= 'A' && c <= 'Z') ? 1ULL : 0ULL;
}
static void shim_islower(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = (c >= 'a' && c <= 'z') ? 1ULL : 0ULL;
}
static void shim_iscntrl(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = (c < 0x20 || c == 0x7F) ? 1ULL : 0ULL;
}
static void shim_toupper(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = (c >= 'a' && c <= 'z') ? (uint64_t)(c - 32) : (uint64_t)c;
}
static void shim_tolower(GalvanCpuContext *ctx) {
    uint32_t c = (uint32_t)ctx->rcx;
    ctx->rax = (c >= 'A' && c <= 'Z') ? (uint64_t)(c + 32) : (uint64_t)c;
}

/* ============================================================================
 * v8.0.0 (vc101): Real pthread-backed Win32 Sync Primitives & Thread Handles
 * ============================================================================ */
static void shim_ret_one(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = 1ULL;
}

static void abs_timeout_ms(struct timespec *ts, uint32_t ms) {
    clock_gettime(CLOCK_REALTIME, ts);
    ts->tv_sec  += (time_t)(ms / 1000u);
    ts->tv_nsec += (long)((ms % 1000u) * 1000000u);
    if (ts->tv_nsec >= 1000000000L) {
        ts->tv_sec++;
        ts->tv_nsec -= 1000000000L;
    }
}

/* --- 1. Per-pointer CRITICAL_SECTION & SRWLOCK & CONDITION_VARIABLE tables --- */
#define GALVAN_LOCK_SLOTS 32768
typedef struct {
    uint64_t        guest_addr;
    _Atomic int     used; /* 0=empty, 2=ready (never deleted -> lock-free read!) */
    pthread_mutex_t mtx;
} GalvanLockEntry;

static pthread_mutex_t g_cs_tbl_mtx  = PTHREAD_MUTEX_INITIALIZER;
static GalvanLockEntry g_cs_tbl[GALVAN_LOCK_SLOTS];

static pthread_mutex_t g_srw_tbl_mtx = PTHREAD_MUTEX_INITIALIZER;
static GalvanLockEntry g_srw_tbl[GALVAN_LOCK_SLOTS];

#define GALVAN_CV_SLOTS 8192
typedef struct {
    uint64_t       guest_addr;
    int            used;
    pthread_cond_t cv;
} GalvanCvEntry;

static pthread_mutex_t g_cv_tbl_mtx = PTHREAD_MUTEX_INITIALIZER;
static GalvanCvEntry   g_cv_tbl[GALVAN_CV_SLOTS];

static inline pthread_mutex_t *lock_tbl_get(GalvanLockEntry *tbl, pthread_mutex_t *tbl_mtx, uint64_t addr) {
    if (addr < 0x10000ULL) return NULL;
    uint32_t h = (uint32_t)((addr >> 3) ^ (addr >> 15)) & (GALVAN_LOCK_SLOTS - 1u);
    /* v11.2.0: 100% lock-free fast-path probe across 41+ worker threads (zero global mutex contention!) */
    for (uint32_t i = 0; i < 16u; i++) {
        uint32_t idx = (h + i) & (GALVAN_LOCK_SLOTS - 1u);
        int u = atomic_load_explicit(&tbl[idx].used, memory_order_acquire);
        if (u == 2 && tbl[idx].guest_addr == addr) return &tbl[idx].mtx;
        if (u == 0) break;
    }
    pthread_mutex_lock(tbl_mtx);
    for (uint32_t i = 0; i < GALVAN_LOCK_SLOTS; i++) {
        uint32_t idx = (h + i) & (GALVAN_LOCK_SLOTS - 1u);
        int u = atomic_load_explicit(&tbl[idx].used, memory_order_relaxed);
        if (u == 2 && tbl[idx].guest_addr == addr) {
            pthread_mutex_unlock(tbl_mtx);
            return &tbl[idx].mtx;
        }
        if (u == 0) {
            tbl[idx].guest_addr = addr;
            pthread_mutexattr_t a;
            pthread_mutexattr_init(&a);
            pthread_mutexattr_settype(&a, PTHREAD_MUTEX_RECURSIVE);
            pthread_mutex_init(&tbl[idx].mtx, &a);
            pthread_mutexattr_destroy(&a);
            atomic_store_explicit(&tbl[idx].used, 2, memory_order_release);
            pthread_mutex_unlock(tbl_mtx);
            return &tbl[idx].mtx;
        }
    }
    pthread_mutex_unlock(tbl_mtx);
    return &tbl[h].mtx;
}
void galvan_fast_enter_cs(uint64_t addr) {
    pthread_mutex_t *m = lock_tbl_get(g_cs_tbl, &g_cs_tbl_mtx, addr);
    if (m) pthread_mutex_lock(m);
}
void galvan_fast_leave_cs(uint64_t addr) {
    pthread_mutex_t *m = lock_tbl_get(g_cs_tbl, &g_cs_tbl_mtx, addr);
    if (m) pthread_mutex_unlock(m);
}
uint64_t galvan_fast_try_enter_cs(uint64_t addr) {
    pthread_mutex_t *m = lock_tbl_get(g_cs_tbl, &g_cs_tbl_mtx, addr);
    return (m && pthread_mutex_trylock(m) == 0) ? 1ULL : 0ULL;
}
void galvan_fast_acq_srw(uint64_t addr) {
    pthread_mutex_t *m = lock_tbl_get(g_srw_tbl, &g_srw_tbl_mtx, addr);
    if (m) pthread_mutex_lock(m);
}
void galvan_fast_rel_srw(uint64_t addr) {
    pthread_mutex_t *m = lock_tbl_get(g_srw_tbl, &g_srw_tbl_mtx, addr);
    if (m) pthread_mutex_unlock(m);
}
uint64_t galvan_fast_try_acq_srw(uint64_t addr) {
    pthread_mutex_t *m = lock_tbl_get(g_srw_tbl, &g_srw_tbl_mtx, addr);
    return (m && pthread_mutex_trylock(m) == 0) ? 1ULL : 0ULL;
}

static pthread_cond_t *cv_tbl_get(uint64_t addr) {
    if (addr < 0x10000ULL) return NULL;
    uint32_t h = (uint32_t)((addr >> 3) ^ (addr >> 13)) & (GALVAN_CV_SLOTS - 1u);
    pthread_mutex_lock(&g_cv_tbl_mtx);
    for (uint32_t i = 0; i < GALVAN_CV_SLOTS; i++) {
        uint32_t idx = (h + i) & (GALVAN_CV_SLOTS - 1u);
        if (g_cv_tbl[idx].used && g_cv_tbl[idx].guest_addr == addr) {
            pthread_mutex_unlock(&g_cv_tbl_mtx);
            return &g_cv_tbl[idx].cv;
        }
        if (!g_cv_tbl[idx].used) {
            g_cv_tbl[idx].used = 1;
            g_cv_tbl[idx].guest_addr = addr;
            pthread_cond_init(&g_cv_tbl[idx].cv, NULL);
            pthread_mutex_unlock(&g_cv_tbl_mtx);
            return &g_cv_tbl[idx].cv;
        }
    }
    pthread_mutex_unlock(&g_cv_tbl_mtx);
    return &g_cv_tbl[h].cv;
}

static void shim_InitCriticalSection(GalvanCpuContext *ctx) {
    if (ctx->rcx >= 0x10000ULL) {
        memset((void *)(uintptr_t)ctx->rcx, 0, 40);
        (void)lock_tbl_get(g_cs_tbl, &g_cs_tbl_mtx, ctx->rcx);
    }
    ctx->rax = 1ULL;
}
static void shim_DeleteCriticalSection(GalvanCpuContext *ctx) { (void)ctx; }
static void shim_EnterCriticalSection(GalvanCpuContext *ctx) {
    pthread_mutex_t *m = lock_tbl_get(g_cs_tbl, &g_cs_tbl_mtx, ctx->rcx);
    if (m) pthread_mutex_lock(m);
}
static void shim_LeaveCriticalSection(GalvanCpuContext *ctx) {
    pthread_mutex_t *m = lock_tbl_get(g_cs_tbl, &g_cs_tbl_mtx, ctx->rcx);
    if (m) pthread_mutex_unlock(m);
}
static void shim_TryEnterCriticalSection(GalvanCpuContext *ctx) {
    pthread_mutex_t *m = lock_tbl_get(g_cs_tbl, &g_cs_tbl_mtx, ctx->rcx);
    ctx->rax = (m && pthread_mutex_trylock(m) == 0) ? 1ULL : 0ULL;
}

static void shim_InitSRWLock(GalvanCpuContext *ctx) {
    if (ctx->rcx >= 0x10000ULL) {
        *(uint64_t *)(uintptr_t)ctx->rcx = 0ULL;
        (void)lock_tbl_get(g_srw_tbl, &g_srw_tbl_mtx, ctx->rcx);
    }
}
static void shim_AcquireSRWLock(GalvanCpuContext *ctx) {
    pthread_mutex_t *m = lock_tbl_get(g_srw_tbl, &g_srw_tbl_mtx, ctx->rcx);
    if (m) pthread_mutex_lock(m);
}
static void shim_ReleaseSRWLock(GalvanCpuContext *ctx) {
    pthread_mutex_t *m = lock_tbl_get(g_srw_tbl, &g_srw_tbl_mtx, ctx->rcx);
    if (m) pthread_mutex_unlock(m);
}
static void shim_TryAcquireSRWLock(GalvanCpuContext *ctx) {
    pthread_mutex_t *m = lock_tbl_get(g_srw_tbl, &g_srw_tbl_mtx, ctx->rcx);
    ctx->rax = (m && pthread_mutex_trylock(m) == 0) ? 1ULL : 0ULL;
}

static void shim_InitConditionVariable(GalvanCpuContext *ctx) {
    if (ctx->rcx >= 0x10000ULL) {
        *(uint64_t *)(uintptr_t)ctx->rcx = 0ULL;
        (void)cv_tbl_get(ctx->rcx);
    }
}
static void shim_WakeConditionVariable(GalvanCpuContext *ctx) {
    pthread_cond_t *cv = cv_tbl_get(ctx->rcx);
    if (cv) pthread_cond_signal(cv);
}
static void shim_WakeAllConditionVariable(GalvanCpuContext *ctx) {
    pthread_cond_t *cv = cv_tbl_get(ctx->rcx);
    if (cv) pthread_cond_broadcast(cv);
}
static void shim_SleepConditionVariable_common(GalvanCpuContext *ctx, GalvanLockEntry *tbl, pthread_mutex_t *tbl_mtx) {
    pthread_cond_t  *cv = cv_tbl_get(ctx->rcx);
    pthread_mutex_t *m  = lock_tbl_get(tbl, tbl_mtx, ctx->rdx);
    uint32_t ms = (uint32_t)ctx->r8;
    if (!cv || !m) { ctx->rax = 1ULL; return; }
    int rc;
    if (ms == 0xFFFFFFFFu) {
        rc = pthread_cond_wait(cv, m);
    } else {
        struct timespec ts;
        abs_timeout_ms(&ts, ms);
        rc = pthread_cond_timedwait(cv, m, &ts);
    }
    if (rc == ETIMEDOUT) {
        GalvanTeb *teb = galvan_teb_current();
        if (teb) teb->last_error = 1460u; /* ERROR_TIMEOUT */
        ctx->rax = 0ULL;
    } else {
        ctx->rax = 1ULL;
    }
}
static void shim_SleepConditionVariableCS(GalvanCpuContext *ctx) {
    shim_SleepConditionVariable_common(ctx, g_cs_tbl, &g_cs_tbl_mtx);
}
static void shim_SleepConditionVariableSRW(GalvanCpuContext *ctx) {
    shim_SleepConditionVariable_common(ctx, g_srw_tbl, &g_srw_tbl_mtx);
}


/* --- 1b. Real WaitOnAddress / WakeByAddressSingle / WakeByAddressAll (256-bucket futex) --- */
#define GALVAN_WOA_BUCKETS 256
static pthread_mutex_t g_woa_mtx[GALVAN_WOA_BUCKETS];
static pthread_cond_t  g_woa_cv[GALVAN_WOA_BUCKETS];
static pthread_once_t  g_woa_once = PTHREAD_ONCE_INIT;
static void galvan_woa_init(void) {
    for (int i = 0; i < GALVAN_WOA_BUCKETS; i++) {
        pthread_mutex_init(&g_woa_mtx[i], NULL);
        pthread_cond_init(&g_woa_cv[i], NULL);
    }
}
static inline uint32_t woa_bucket(uint64_t addr) {
    return (uint32_t)((addr >> 3) ^ (addr >> 11)) & (GALVAN_WOA_BUCKETS - 1u);
}
static void shim_WaitOnAddress(GalvanCpuContext *ctx) {
    pthread_once(&g_woa_once, galvan_woa_init);
    uint64_t addr = ctx->rcx;
    uint64_t cmp_addr = ctx->rdx;
    size_t   sz = (size_t)ctx->r8;
    uint32_t ms = (uint32_t)ctx->r9;
    if (addr < 0x10000ULL || cmp_addr < 0x10000ULL || (sz != 1 && sz != 2 && sz != 4 && sz != 8)) {
        ctx->rax = 0ULL;
        return;
    }
    uint32_t b = woa_bucket(addr);
    pthread_mutex_lock(&g_woa_mtx[b]);
    int equal = (memcmp((const void *)(uintptr_t)addr, (const void *)(uintptr_t)cmp_addr, sz) == 0);
    if (!equal) {
        pthread_mutex_unlock(&g_woa_mtx[b]);
        ctx->rax = 1ULL;
        return;
    }
    int rc = 0;
    if (ms == 0xFFFFFFFFu) {
        rc = pthread_cond_wait(&g_woa_cv[b], &g_woa_mtx[b]);
    } else {
        struct timespec ts;
        abs_timeout_ms(&ts, ms);
        rc = pthread_cond_timedwait(&g_woa_cv[b], &g_woa_mtx[b], &ts);
    }
    pthread_mutex_unlock(&g_woa_mtx[b]);
    if (rc == ETIMEDOUT) {
        GalvanTeb *teb = galvan_teb_current();
        if (teb) teb->last_error = 1460u;
        ctx->rax = 0ULL;
    } else {
        ctx->rax = 1ULL;
    }
}
static void shim_WakeByAddressSingle(GalvanCpuContext *ctx) {
    pthread_once(&g_woa_once, galvan_woa_init);
    if (ctx->rcx < 0x10000ULL) return;
    uint32_t b = woa_bucket(ctx->rcx);
    pthread_mutex_lock(&g_woa_mtx[b]);
    pthread_cond_broadcast(&g_woa_cv[b]);
    pthread_mutex_unlock(&g_woa_mtx[b]);
}
static void shim_WakeByAddressAll(GalvanCpuContext *ctx) {
    shim_WakeByAddressSingle(ctx);
}

/* --- 2. Unified Sync Handle Table (Event, Semaphore, Mutex, Thread) --- */
#define GALVAN_SYNC_HANDLE_BASE 0x3000ULL
#define GALVAN_MAX_SYNC_OBJS    2048

enum { SYNC_NONE = 0, SYNC_EVENT = 1, SYNC_SEMAPHORE = 2, SYNC_MUTEX = 3, SYNC_THREAD = 4 };

typedef struct {
    int             in_use;
    int             type;
    int             manual_reset;
    int             signaled;
    int32_t         sem_count;
    int32_t         sem_max;
    uint32_t        owner_tid;
    int32_t         rec_count;
    int             suspended;
    int             exited;
    uint32_t        exit_code;
    uint32_t        tid;
    pthread_mutex_t mtx;
    pthread_cond_t  cv;
} GalvanSyncObj;

static pthread_mutex_t g_sync_alloc_mtx = PTHREAD_MUTEX_INITIALIZER;
static GalvanSyncObj   g_sync_objs[GALVAN_MAX_SYNC_OBJS];
static int             g_sync_objs_inited = 0;

static void sync_objs_ensure_init(void) {
    if (!g_sync_objs_inited) {
        for (int i = 0; i < GALVAN_MAX_SYNC_OBJS; i++) {
            pthread_mutex_init(&g_sync_objs[i].mtx, NULL);
            pthread_cond_init(&g_sync_objs[i].cv, NULL);
        }
        g_sync_objs_inited = 1;
    }
}

static GalvanSyncObj *sync_obj_alloc(int type, uint64_t *out_handle) {
    pthread_mutex_lock(&g_sync_alloc_mtx);
    sync_objs_ensure_init();
    for (int i = 1; i < GALVAN_MAX_SYNC_OBJS; i++) {
        if (!g_sync_objs[i].in_use) {
            GalvanSyncObj *o = &g_sync_objs[i];
            pthread_mutex_lock(&o->mtx);
            o->in_use       = 1;
            o->type         = type;
            o->manual_reset = 0;
            o->signaled     = 0;
            o->sem_count    = 0;
            o->sem_max      = 1;
            o->owner_tid    = 0;
            o->rec_count    = 0;
            o->suspended    = 0;
            o->exited       = 0;
            o->exit_code    = 0;
            o->tid          = 0;
            pthread_mutex_unlock(&o->mtx);
            pthread_mutex_unlock(&g_sync_alloc_mtx);
            if (out_handle) *out_handle = GALVAN_SYNC_HANDLE_BASE + (uint64_t)i;
            return o;
        }
    }
    pthread_mutex_unlock(&g_sync_alloc_mtx);
    if (out_handle) *out_handle = GALVAN_SYNC_HANDLE_BASE + GALVAN_MAX_SYNC_OBJS + 1ULL;
    return NULL;
}

static GalvanSyncObj *sync_obj_lookup(uint64_t h) {
    if (h < GALVAN_SYNC_HANDLE_BASE + 1ULL || h >= GALVAN_SYNC_HANDLE_BASE + GALVAN_MAX_SYNC_OBJS)
        return NULL;
    GalvanSyncObj *o = &g_sync_objs[h - GALVAN_SYNC_HANDLE_BASE];
    return o->in_use ? o : NULL;
}

void galvan_sync_wait_if_suspended(void *sync_obj) {
    GalvanSyncObj *o = (GalvanSyncObj *)sync_obj;
    if (!o) return;
    pthread_mutex_lock(&o->mtx);
    while (o->suspended && !o->exited) {
        pthread_cond_wait(&o->cv, &o->mtx);
    }
    pthread_mutex_unlock(&o->mtx);
}

void galvan_sync_notify_thread_exit(void *sync_obj, uint32_t exit_code) {
    GalvanSyncObj *o = (GalvanSyncObj *)sync_obj;
    if (!o) return;
    pthread_mutex_lock(&o->mtx);
    o->exited    = 1;
    o->exit_code = exit_code;
    o->signaled  = 1;
    pthread_cond_broadcast(&o->cv);
    pthread_mutex_unlock(&o->mtx);
}

static void shim_CloseHandle_sync(GalvanCpuContext *ctx) {
    GalvanSyncObj *o = sync_obj_lookup(ctx->rcx);
    if (o) {
        pthread_mutex_lock(&o->mtx);
        /* Don't free a running thread handle while worker may still signal exit */
        if (o->type != SYNC_THREAD || o->exited) {
            o->in_use = 0;
            o->type   = SYNC_NONE;
        }
        pthread_mutex_unlock(&o->mtx);
        ctx->rax = 1ULL;
        return;
    }
    galvan_shim_CloseHandle(ctx);
}

static void shim_CreateEventW(GalvanCpuContext *ctx) {
    /* HANDLE CreateEventW(lpAttr [rcx], bManualReset [rdx], bInitialState [r8], lpName [r9]) */
    uint64_t h = 0;
    GalvanSyncObj *o = sync_obj_alloc(SYNC_EVENT, &h);
    if (o) {
        pthread_mutex_lock(&o->mtx);
        o->manual_reset = (ctx->rdx != 0) ? 1 : 0;
        o->signaled     = (ctx->r8  != 0) ? 1 : 0;
        pthread_mutex_unlock(&o->mtx);
    }
    ctx->rax = h;
}

static void shim_SetEvent(GalvanCpuContext *ctx) {
    GalvanSyncObj *o = sync_obj_lookup(ctx->rcx);
    if (o && o->type == SYNC_EVENT) {
        pthread_mutex_lock(&o->mtx);
        o->signaled = 1;
        if (o->manual_reset) pthread_cond_broadcast(&o->cv);
        else                 pthread_cond_signal(&o->cv);
        pthread_mutex_unlock(&o->mtx);
    }
    ctx->rax = 1ULL;
}

static void shim_ResetEvent(GalvanCpuContext *ctx) {
    GalvanSyncObj *o = sync_obj_lookup(ctx->rcx);
    if (o && o->type == SYNC_EVENT) {
        pthread_mutex_lock(&o->mtx);
        o->signaled = 0;
        pthread_mutex_unlock(&o->mtx);
    }
    ctx->rax = 1ULL;
}

static void shim_CreateSemaphore(GalvanCpuContext *ctx) {
    /* HANDLE CreateSemaphoreW/A(lpAttr [rcx], lInit [rdx], lMax [r8], lpName [r9]) */
    uint64_t h = 0;
    GalvanSyncObj *o = sync_obj_alloc(SYNC_SEMAPHORE, &h);
    if (o) {
        pthread_mutex_lock(&o->mtx);
        o->sem_count = (int32_t)ctx->rdx;
        o->sem_max   = ((int32_t)ctx->r8 > 0) ? (int32_t)ctx->r8 : 0x7FFFFFFF;
        pthread_mutex_unlock(&o->mtx);
    }
    ctx->rax = h;
}

static void shim_ReleaseSemaphore(GalvanCpuContext *ctx) {
    /* BOOL ReleaseSemaphore(h [rcx], lReleaseCount [rdx], lpPrevCount [r8]) */
    GalvanSyncObj *o = sync_obj_lookup(ctx->rcx);
    if (o && o->type == SYNC_SEMAPHORE) {
        pthread_mutex_lock(&o->mtx);
        int32_t prev = o->sem_count;
        int32_t rel  = (int32_t)ctx->rdx;
        if (rel > 0) {
            o->sem_count += rel;
            if (o->sem_count > o->sem_max) o->sem_count = o->sem_max;
            pthread_cond_broadcast(&o->cv);
        }
        pthread_mutex_unlock(&o->mtx);
        if (ctx->r8 >= 0x10000ULL) memcpy((void *)(uintptr_t)ctx->r8, &prev, 4);
    }
    ctx->rax = 1ULL;
}

static void shim_CreateMutexW(GalvanCpuContext *ctx) {
    uint64_t h = 0;
    GalvanSyncObj *o = sync_obj_alloc(SYNC_MUTEX, &h);
    if (o && ctx->rdx != 0) {
        GalvanTeb *teb = galvan_teb_current();
        pthread_mutex_lock(&o->mtx);
        o->owner_tid = teb ? teb->thread_id : 1000u;
        o->rec_count = 1;
        pthread_mutex_unlock(&o->mtx);
    }
    ctx->rax = h;
}

static void shim_ReleaseMutex(GalvanCpuContext *ctx) {
    GalvanSyncObj *o = sync_obj_lookup(ctx->rcx);
    if (o && o->type == SYNC_MUTEX) {
        pthread_mutex_lock(&o->mtx);
        if (o->rec_count > 0) {
            o->rec_count--;
            if (o->rec_count == 0) {
                o->owner_tid = 0;
                pthread_cond_signal(&o->cv);
            }
        }
        pthread_mutex_unlock(&o->mtx);
    }
    ctx->rax = 1ULL;
}

static uint32_t sync_wait_one(GalvanSyncObj *o, uint32_t ms) {
    if (!o) return 0u; /* WAIT_OBJECT_0 for unknown handles so unshimmed handles never hang */
    GalvanTeb *teb = galvan_teb_current();
    uint32_t my_tid = teb ? teb->thread_id : 1000u;
    struct timespec ts;
    int has_deadline = (ms != 0xFFFFFFFFu);
    if (has_deadline && ms > 0) abs_timeout_ms(&ts, ms);

    pthread_mutex_lock(&o->mtx);
    for (;;) {
        if (!o->in_use) { pthread_mutex_unlock(&o->mtx); return 0u; }
        if (o->type == SYNC_EVENT) {
            if (o->signaled) {
                if (!o->manual_reset) o->signaled = 0;
                pthread_mutex_unlock(&o->mtx);
                return 0u;
            }
        } else if (o->type == SYNC_SEMAPHORE) {
            if (o->sem_count > 0) {
                o->sem_count--;
                pthread_mutex_unlock(&o->mtx);
                return 0u;
            }
        } else if (o->type == SYNC_MUTEX) {
            if (o->rec_count == 0 || o->owner_tid == my_tid) {
                o->owner_tid = my_tid;
                o->rec_count++;
                pthread_mutex_unlock(&o->mtx);
                return 0u;
            }
        } else if (o->type == SYNC_THREAD) {
            if (o->exited) {
                pthread_mutex_unlock(&o->mtx);
                return 0u;
            }
        } else {
            pthread_mutex_unlock(&o->mtx);
            return 0u;
        }

        if (ms == 0u) {
            pthread_mutex_unlock(&o->mtx);
            return 0x102u; /* WAIT_TIMEOUT */
        }
        int rc = has_deadline ? pthread_cond_timedwait(&o->cv, &o->mtx, &ts)
                              : pthread_cond_wait(&o->cv, &o->mtx);
        if (rc == ETIMEDOUT) {
            pthread_mutex_unlock(&o->mtx);
            return 0x102u; /* WAIT_TIMEOUT */
        }
    }
}

static void shim_WaitForSingleObject(GalvanCpuContext *ctx) {
    GalvanSyncObj *o = sync_obj_lookup(ctx->rcx);
    ctx->rax = (uint64_t)sync_wait_one(o, (uint32_t)ctx->rdx);
}

static void shim_WaitForMultipleObjects(GalvanCpuContext *ctx) {
    /* DWORD WaitForMultipleObjects(nCount [rcx], lpHandles [rdx], bWaitAll [r8], dwMilliseconds [r9]) */
    uint32_t count = (uint32_t)ctx->rcx;
    uint64_t lp_h  = ctx->rdx;
    int wait_all   = (ctx->r8 != 0);
    uint32_t ms    = (uint32_t)ctx->r9;
    if (count == 0 || count > 64 || lp_h < 0x10000ULL) { ctx->rax = 0ULL; return; }
    uint64_t handles[64];
    memcpy(handles, (const void *)(uintptr_t)lp_h, count * 8u);
    if (count == 1u) {
        ctx->rax = (uint64_t)sync_wait_one(sync_obj_lookup(handles[0]), ms);
        return;
    }
    struct timespec start_ts, now_ts;
    clock_gettime(CLOCK_MONOTONIC, &start_ts);
    for (;;) {
        if (!wait_all) {
            for (uint32_t i = 0; i < count; i++) {
                GalvanSyncObj *o = sync_obj_lookup(handles[i]);
                if (!o || sync_wait_one(o, 0u) == 0u) {
                    ctx->rax = (uint64_t)i;
                    return;
                }
            }
        } else {
            int all_ready = 1;
            for (uint32_t i = 0; i < count; i++) {
                GalvanSyncObj *o = sync_obj_lookup(handles[i]);
                if (o && sync_wait_one(o, 0u) != 0u) { all_ready = 0; break; }
            }
            if (all_ready) { ctx->rax = 0ULL; return; }
        }
        if (ms == 0u) { ctx->rax = 0x102ULL; return; }
        if (ms != 0xFFFFFFFFu) {
            clock_gettime(CLOCK_MONOTONIC, &now_ts);
            uint64_t elapsed_ms = (uint64_t)(now_ts.tv_sec - start_ts.tv_sec) * 1000ULL +
                                  (uint64_t)(now_ts.tv_nsec - start_ts.tv_nsec) / 1000000ULL;
            if (elapsed_ms >= (uint64_t)ms) { ctx->rax = 0x102ULL; return; }
        }
        usleep(500);
    }
}

static void shim_Sleep(GalvanCpuContext *ctx) {
    uint32_t ms = (uint32_t)ctx->rcx;
    if (ms == 0u) {
        sched_yield();
    } else {
        uint32_t cap = (ms > 50u) ? 50u : ms;
        usleep(cap * 1000u);
    }
    ctx->rax = 0ULL;
}

static void shim_SwitchToThread(GalvanCpuContext *ctx) {
    sched_yield();
    ctx->rax = 1ULL;
}

static void shim_ResumeThread(GalvanCpuContext *ctx) {
    GalvanSyncObj *o = sync_obj_lookup(ctx->rcx);
    uint32_t prev = 0u;
    if (o && o->type == SYNC_THREAD) {
        pthread_mutex_lock(&o->mtx);
        prev = o->suspended ? 1u : 0u;
        o->suspended = 0;
        pthread_cond_broadcast(&o->cv);
        pthread_mutex_unlock(&o->mtx);
    }
    ctx->rax = (uint64_t)prev;
}

static void shim_SuspendThread(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = 0ULL;
}

static void shim_GetExitCodeThread(GalvanCpuContext *ctx) {
    GalvanSyncObj *o = sync_obj_lookup(ctx->rcx);
    uint32_t code = 0u;
    if (o && o->type == SYNC_THREAD) {
        pthread_mutex_lock(&o->mtx);
        code = o->exited ? o->exit_code : 259u; /* STILL_ACTIVE */
        pthread_mutex_unlock(&o->mtx);
    }
    if (ctx->rdx >= 0x10000ULL) memcpy((void *)(uintptr_t)ctx->rdx, &code, 4);
    ctx->rax = 1ULL;
}

static void shim_SHGetKnownFolderPath(GalvanCpuContext *ctx) {
    // HRESULT SHGetKnownFolderPath(REFKNOWNFOLDERID rfid, DWORD dwFlags, HANDLE hToken, PWSTR *ppszPath)
    if (ctx->r9) {
        static const char k_saved[] = "Z:\\storage\\emulated\\0\\galvan\\Saved";
        size_t len = strlen(k_saved);
        uint16_t *wbuf = (uint16_t *)guest_alloc_aligned((len + 1) * 2, 16, 1);
        if (wbuf) {
            for (size_t i = 0; i <= len; i++) wbuf[i] = (uint16_t)(unsigned char)k_saved[i];
            uint64_t p = (uint64_t)(uintptr_t)wbuf;
            memcpy((void *)(uintptr_t)ctx->r9, &p, 8);
            ctx->rax = 0ULL; // S_OK
            return;
        }
    }
    ctx->rax = 0x80004005ULL; // E_FAIL
}


static uint32_t g_next_tid = 2000u;
static void fill_lpi_group(uint8_t *dst) {
    uint32_t rtype = 4u, rsz = 80u;
    uint16_t one = 1u;
    uint8_t eight = 8u;
    uint64_t mask = 0xFFULL;
    memcpy(dst + 0, &rtype, 4);
    memcpy(dst + 4, &rsz, 4);
    memcpy(dst + 8, &one, 2);      /* MaximumGroupCount = 1 */
    memcpy(dst + 10, &one, 2);     /* ActiveGroupCount = 1 */
    memcpy(dst + 32, &eight, 1);   /* MaximumProcessorCount = 8 */
    memcpy(dst + 33, &eight, 1);   /* ActiveProcessorCount = 8 */
    memcpy(dst + 40, &mask, 8);    /* ActiveProcessorMask = 0xFF */
}

static void shim_GetLogicalProcessorInformationEx(GalvanCpuContext *ctx) {
    /* BOOL GetLogicalProcessorInformationEx(rel [rcx], buf [rdx], retLen [r8])
     * v8.0.2: RelationAll returns 8x Core + 1x NumaNode + 1x Package + 1x Group (560 B) */
    uint32_t rel = (uint32_t)ctx->rcx;
    uint32_t need = 48u;
    if (rel == 0xFFFFu) need = 8u * 48u + 48u + 48u + 80u; /* 560 B */
    else if (rel == 0u) need = 8u * 48u;                   /* 384 B */
    else if (rel == 4u) need = 80u;
    uint32_t avail = 0u;
    if (ctx->r8 >= 0x10000ULL) {
        memcpy(&avail, (const void *)(uintptr_t)ctx->r8, 4);
        memcpy((void *)(uintptr_t)ctx->r8, &need, 4);
    }
    if (ctx->rdx < 0x10000ULL || avail < need) {
        GalvanTeb *teb = galvan_teb_current();
        if (teb) teb->last_error = 122u; /* ERROR_INSUFFICIENT_BUFFER */
        ctx->rax = 0ULL;
        return;
    }
    uint8_t *out = (uint8_t *)(uintptr_t)ctx->rdx;
    memset(out, 0, need);
    if (rel == 0u || rel == 0xFFFFu) {
        for (uint32_t i = 0; i < 8u; i++) {
            uint8_t *rec = out + i * 48u;
            uint32_t rtype = 0u, rsz = 48u;
            uint16_t grp_cnt = 1u;
            uint64_t mask = (1ULL << i);
            memcpy(rec + 0, &rtype, 4);
            memcpy(rec + 4, &rsz, 4);
            rec[8] = 0u;                   /* Flags = 0 (no SMT) */
            rec[9] = (i >= 3u) ? 1u : 0u;  /* EfficiencyClass */
            memcpy(rec + 30, &grp_cnt, 2);
            memcpy(rec + 32, &mask, 8);
        }
        if (rel == 0xFFFFu) {
            /* RelationNumaNode (1) @ +384 */
            uint8_t *numa = out + 384u;
            uint32_t ntype = 1u, nsz = 48u;
            uint64_t nmask = 0xFFULL;
            memcpy(numa + 0, &ntype, 4);
            memcpy(numa + 4, &nsz, 4);
            memcpy(numa + 32, &nmask, 8); /* GroupMask.Mask = 0xFF, Group = 0 */
            /* RelationProcessorPackage (3) @ +432 */
            uint8_t *pkg = out + 432u;
            uint32_t ptype = 3u, psz = 48u;
            uint16_t pgrp = 1u;
            memcpy(pkg + 0, &ptype, 4);
            memcpy(pkg + 4, &psz, 4);
            memcpy(pkg + 30, &pgrp, 2);
            memcpy(pkg + 32, &nmask, 8);
            /* RelationGroup (4) @ +480 */
            fill_lpi_group(out + 480u);
        }
    } else if (rel == 4u) {
        fill_lpi_group(out);
    } else {
        uint32_t rsz = 48u;
        uint16_t grp_cnt = 1u;
        uint64_t mask = 0xFFULL;
        memcpy(out + 0, &rel, 4);
        memcpy(out + 4, &rsz, 4);
        if (rel != 1u) memcpy(out + 30, &grp_cnt, 2);
        memcpy(out + 32, &mask, 8);
    }
    GalvanTeb *teb = galvan_teb_current();
    if (teb) teb->last_error = 0u;
    static int s_lpi_logged = 0;
    if (s_lpi_logged < 4) {
        s_lpi_logged++;
        galvan_jit_trace_printf("[CPU-TOPO] GetLogicalProcessorInformationEx(rel=%u) -> 8 cores (%u B, OK)\n", rel, need);
    }
    ctx->rax = 1ULL;
}

static void shim_GetNumaHighestNodeNumber(GalvanCpuContext *ctx) {
    if (ctx->rcx >= 0x10000ULL) { uint32_t z = 0u; memcpy((void *)(uintptr_t)ctx->rcx, &z, 4); }
    ctx->rax = 1ULL;
}
static void shim_GetNumaProcessorNode(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) { uint8_t z = 0u; memcpy((void *)(uintptr_t)ctx->rdx, &z, 1); }
    ctx->rax = 1ULL;
}
static void shim_GetNumaProcessorNodeEx(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) { uint16_t z = 0u; memcpy((void *)(uintptr_t)ctx->rdx, &z, 2); }
    ctx->rax = 1ULL;
}
static void shim_GetNumaNodeProcessorMask(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) { uint64_t m = 0xFFULL; memcpy((void *)(uintptr_t)ctx->rdx, &m, 8); }
    ctx->rax = 1ULL;
}
static void shim_GetNumaNodeProcessorMaskEx(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) {
        uint8_t ga[16]; memset(ga, 0, sizeof(ga));
        uint64_t m = 0xFFULL; memcpy(ga, &m, 8);
        memcpy((void *)(uintptr_t)ctx->rdx, ga, 16);
    }
    ctx->rax = 1ULL;
}
static void shim_SetThreadAffinityMask(GalvanCpuContext *ctx) {
    ctx->rax = 0xFFULL;
}
static void shim_SetProcessAffinityMask(GalvanCpuContext *ctx) {
    ctx->rax = 1ULL;
}
static void shim_SetThreadGroupAffinity(GalvanCpuContext *ctx) {
    if (ctx->r8 >= 0x10000ULL) {
        uint8_t ga[16]; memset(ga, 0, sizeof(ga));
        uint64_t m = 0xFFULL; memcpy(ga, &m, 8);
        memcpy((void *)(uintptr_t)ctx->r8, ga, 16);
    }
    ctx->rax = 1ULL;
}

static void shim_CreateThread(GalvanCpuContext *ctx) {
    /* HANDLE CreateThread / _beginthreadex:
     * rcx=lpAttr, rdx=dwStackSize, r8=lpStartAddress, r9=lpParameter,
     * [rsp+0x28]=dwCreationFlags, [rsp+0x30]=lpThreadId */
    uint32_t tid = __sync_fetch_and_add(&g_next_tid, 1u);
    uint64_t start_rip = ctx->r8;
    uint64_t param     = ctx->r9;
    uint32_t flags     = 0u;
    uint64_t lp_tid    = 0ULL;
    if (ctx->rsp >= 0x10000ULL) {
        memcpy(&flags,  (const void *)(uintptr_t)(ctx->rsp + 0x28), 4);
        memcpy(&lp_tid, (const void *)(uintptr_t)(ctx->rsp + 0x30), 8);
        if (lp_tid >= 0x10000ULL) {
            memcpy((void *)(uintptr_t)lp_tid, &tid, 4);
        }
    }
    uint64_t h = 0;
    GalvanSyncObj *o = sync_obj_alloc(SYNC_THREAD, &h);
    int suspended = (flags & 0x4u) ? 1 : 0; /* CREATE_SUSPENDED */
    if (o) {
        pthread_mutex_lock(&o->mtx);
        o->tid       = tid;
        o->suspended = suspended;
        pthread_mutex_unlock(&o->mtx);
    }
    int rc = galvan_jit_spawn_thread(start_rip, param, tid, o, suspended);
    if (rc != 0 && o) {
        /* Fallback if worker cap reached: mark exited so WaitForSingleObject never hangs */
        galvan_sync_notify_thread_exit(o, 0u);
    }
    ctx->rax = h;
}

static int ascii_ci_contains(const char *hay, const char *needle) {
    if (!hay || !needle) return 0;
    size_t nlen = strlen(needle);
    for (const char *p = hay; *p; p++) {
        size_t i = 0;
        while (i < nlen && p[i]) {
            char a = p[i]; if (a >= 'A' && a <= 'Z') a += 32;
            char b = needle[i]; if (b >= 'A' && b <= 'Z') b += 32;
            if (a != b) break;
            i++;
        }
        if (i == nlen) return 1;
    }
    return 0;
}

static uint64_t resolve_dll_handle(const char *dll_name) {
    if (!dll_name || !dll_name[0]) return 0;
    if (ascii_ci_contains(dll_name, "vulkan-1")) {
        return GALVAN_VK_HMODULE;
    }
    /* Return NULL for Windows-only media/D3D/vendor DLLs so UE5 skips them cleanly instead of delay-load crashing */
    if (ascii_ci_contains(dll_name, "mf.dll") ||
        ascii_ci_contains(dll_name, "mfplat") ||
        ascii_ci_contains(dll_name, "mfplay") ||
        ascii_ci_contains(dll_name, "mfreadwrite") ||
        ascii_ci_contains(dll_name, "mfuuid") ||
        ascii_ci_contains(dll_name, "d3d12") ||
        ascii_ci_contains(dll_name, "d3d11") ||
        ascii_ci_contains(dll_name, "dxgi") ||
        ascii_ci_contains(dll_name, "nvapi") ||
        ascii_ci_contains(dll_name, "atiadl") ||
        ascii_ci_contains(dll_name, "amd_ags") ||
        ascii_ci_contains(dll_name, "sl.interposer")) {
        return 0;
    }
    if (ascii_ci_contains(dll_name, "xaudio2")) {
        galvan_jit_trace_printf("[XAUDIO2] LoadLibrary(%s) -> 0x%llx (AAudio bridge enabled)\n",
                                dll_name, (unsigned long long)GALVAN_XAUDIO2_HMODULE);
        return GALVAN_XAUDIO2_HMODULE;
    }
    static uint64_t next_mod = 0x50000000ULL;
    return __sync_fetch_and_add(&next_mod, 0x10000ULL);
}

static void shim_LoadLibraryW_log(GalvanCpuContext *ctx) {
    char name[256];
    size_t i = 0;
    if (ctx->rcx >= 0x10000ULL) {
        const uint16_t *ws = (const uint16_t *)(uintptr_t)ctx->rcx;
        while (i + 1 < sizeof(name) && ws[i] != 0) {
            name[i] = (ws[i] < 0x80) ? (char)ws[i] : '?';
            i++;
        }
    }
    name[i] = '\0';
    ctx->rax = resolve_dll_handle(name);
}

static void shim_LoadLibraryA_log(GalvanCpuContext *ctx) {
    const char *name = (ctx->rcx >= 0x10000ULL) ? (const char *)(uintptr_t)ctx->rcx : "";
    ctx->rax = resolve_dll_handle(name);
}

static void shim_ImageNtHeader(GalvanCpuContext *ctx) {
    uint64_t base = ctx->rcx;
    if (base < 0x10000ULL) { ctx->rax = 0; return; }
    const uint8_t *p = (const uint8_t *)(uintptr_t)base;
    if (p[0] != 'M' || p[1] != 'Z') { ctx->rax = 0; return; }
    uint32_t lfanew = 0;
    memcpy(&lfanew, p + 0x3C, 4);
    if (lfanew > 0x10000u) { ctx->rax = 0; return; }
    if (p[lfanew] != 'P' || p[lfanew + 1] != 'E' || p[lfanew + 2] != 0 || p[lfanew + 3] != 0) {
        ctx->rax = 0;
        return;
    }
    ctx->rax = base + (uint64_t)lfanew;
}

static void shim_PropVariantClear_safe(GalvanCpuContext *ctx) {
    if (ctx->rcx >= 0x10000ULL) memset((void *)(uintptr_t)ctx->rcx, 0, 24);
    ctx->rax = 0ULL; /* S_OK */
}

static void shim_CoCreateInstance_safe(GalvanCpuContext *ctx) {
    /* HRESULT CoCreateInstance(rclsid, pUnkOuter, dwClsContext, riid, LPVOID *ppv) */
    uint64_t ppv = 0;
    if (ctx->rsp >= 0x10000ULL) {
        memcpy(&ppv, (const void *)(uintptr_t)(ctx->rsp + 0x28), 8);
    }
    /* CLSID_MMDeviceEnumerator = {BCDE0395-E52F-467C-8E3D-C4579291692E} */
    static const uint8_t k_clsid_mmdev[16] = {
        0x95, 0x03, 0xDE, 0xBC, 0x2F, 0xE5, 0x7C, 0x46,
        0x8E, 0x3D, 0xC4, 0x57, 0x92, 0x91, 0x69, 0x2E
    };
    if (ctx->rcx >= 0x10000ULL && memcmp((const void *)(uintptr_t)ctx->rcx, k_clsid_mmdev, 16) == 0 && ppv >= 0x10000ULL) {
        uint64_t enum_obj = galvan_mmdev_get_enumerator_obj();
        memcpy((void *)(uintptr_t)ppv, &enum_obj, 8);
        galvan_jit_trace_printf("[XAUDIO2] CoCreateInstance(CLSID_MMDeviceEnumerator) -> 0x%llx (S_OK)\n", (unsigned long long)enum_obj);
        ctx->rax = 0ULL; /* S_OK */
        return;
    }
    if (ppv >= 0x10000ULL) {
        uint64_t zero = 0;
        memcpy((void *)(uintptr_t)ppv, &zero, 8);
    }
    if (ctx->rcx >= 0x10000ULL) {
        uint32_t d1 = 0; memcpy(&d1, (const void *)(uintptr_t)ctx->rcx, 4);
        galvan_jit_trace_printf("[XAUDIO2] CoCreateInstance(clsid=0x%08x...) -> E_NOINTERFACE\n", d1);
    }
    ctx->rax = 0x80004002ULL; /* E_NOINTERFACE */
}

static void shim_WinVerifyTrust(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = 0; /* ERROR_SUCCESS */
}

/* v3.10 ONNX Runtime C API stub (prevents UE5 NNERuntimeORTModule LowLevelFatalError) */
static uint8_t *g_ort_mem = NULL;
static uint64_t g_ort_api_base_va = 0;
static uint64_t g_ort_api_table_va = 0;
static uint64_t g_ort_ver_str_va = 0;
static uint64_t g_ort_empty_str_va = 0;

static void ensure_ort_stub_mem(void) {
    if (g_ort_mem) return;
    g_ort_mem = (uint8_t *)mmap(NULL, 8192u, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (g_ort_mem == MAP_FAILED) { g_ort_mem = NULL; return; }
    memset(g_ort_mem, 0, 8192u);
    galvan_jit_map_region((uint64_t)(uintptr_t)g_ort_mem, 8192u);

    uint64_t base_va = (uint64_t)(uintptr_t)g_ort_mem;
    g_ort_api_base_va  = base_va + 0x0000ULL; /* OrtApiBase: 2 function pointers */
    g_ort_ver_str_va   = base_va + 0x0040ULL; /* "1.17.1" */
    g_ort_empty_str_va = base_va + 0x0060ULL; /* "" */
    g_ort_api_table_va = base_va + 0x0100ULL; /* OrtApi: 512 function pointers */

    memcpy(g_ort_mem + 0x0040, "1.17.1", 7);
    g_ort_mem[0x0060] = 0;

    uint64_t *api_base = (uint64_t *)(g_ort_mem + 0x0000);
    api_base[0] = 0x7FFE3920ULL; /* GetApi(uint32_t version) */
    api_base[1] = 0x7FFE3928ULL; /* GetVersionString() */

    uint64_t *api_tbl = (uint64_t *)(g_ort_mem + 0x0100);
    for (int i = 0; i < 512; i++) {
        api_tbl[i] = 0x7FFE3930ULL; /* Generic OrtStatus* OK (NULL) */
    }
    api_tbl[2] = 0x7FFE3940ULL; /* GetErrorMessage -> "" */
    api_tbl[3] = 0x7FFE3938ULL; /* CreateEnv(level, logid, OrtEnv** out) */
    api_tbl[4] = 0x7FFE3948ULL; /* CreateEnvWithCustomLogger(fn, param, level, logid, OrtEnv** out) */
}

static void shim_OrtGetApiBase(GalvanCpuContext *ctx) {
    (void)ctx;
    ensure_ort_stub_mem();
    galvan_jit_trace_printf("[ORT] OrtGetApiBase() -> 0x%llx\n", (unsigned long long)g_ort_api_base_va);
    ctx->rax = g_ort_api_base_va;
}

static void shim_OrtAppendEP(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = 0; /* OrtStatus* NULL = OK */
}

static void shim_OrtApiBase_GetApi(GalvanCpuContext *ctx) {
    ensure_ort_stub_mem();
    galvan_jit_trace_printf("[ORT] OrtApiBase::GetApi(ver=%u) -> 0x%llx\n",
        (unsigned)ctx->rcx, (unsigned long long)g_ort_api_table_va);
    ctx->rax = g_ort_api_table_va;
}

static void shim_OrtApiBase_GetVersionString(GalvanCpuContext *ctx) {
    (void)ctx;
    ensure_ort_stub_mem();
    ctx->rax = g_ort_ver_str_va;
}

static void shim_OrtApi_GenericStub(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = 0; /* OrtStatus* NULL = OK */
}

static void shim_OrtApi_CreateEnv(GalvanCpuContext *ctx) {
    if (ctx->r8 >= 0x10000ULL) {
        uint64_t dummy = 0x000000004F525401ULL;
        memcpy((void *)(uintptr_t)ctx->r8, &dummy, 8);
    }
    galvan_jit_trace_printf("[ORT] OrtApi::CreateEnv() -> OK\n");
    ctx->rax = 0;
}

static void shim_OrtApi_CreateEnvCustom(GalvanCpuContext *ctx) {
    if (ctx->rsp >= 0x10000ULL) {
        uint64_t out_ptr = 0;
        memcpy(&out_ptr, (const void *)(uintptr_t)(ctx->rsp + 40ULL), 8);
        if (out_ptr >= 0x10000ULL) {
            uint64_t dummy = 0x000000004F525402ULL;
            memcpy((void *)(uintptr_t)out_ptr, &dummy, 8);
        }
    }
    galvan_jit_trace_printf("[ORT] OrtApi::CreateEnvWithCustomLogger() -> OK\n");
    ctx->rax = 0;
}

static void shim_ret_e_fail(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = 0x80004005ULL; /* E_FAIL */
}

static void shim_OrtApi_GetErrorMessage(GalvanCpuContext *ctx) {
    (void)ctx;
    ensure_ort_stub_mem();
    ctx->rax = g_ort_empty_str_va;
}



/* v6.3: Real USER32.dll!MapVirtualKeyW so UE5 FWindowsApplication maps every PC key to FKey! */
static void shim_user32_MapVirtualKeyW(GalvanCpuContext *ctx) {
    uint32_t uCode = (uint32_t)ctx->rcx;
    uint32_t uMapType = (uint32_t)ctx->rdx;
    static const struct { uint32_t vk; uint32_t sc; uint32_t ch; } tbl[] = {
        {0x1B, 0x01, 0x1B}, {0x31, 0x02, '1'}, {0x32, 0x03, '2'}, {0x33, 0x04, '3'},
        {0x34, 0x05, '4'},  {0x35, 0x06, '5'}, {0x09, 0x0F, 0x09},
        {0x51, 0x10, 'Q'},  {0x57, 0x11, 'W'}, {0x45, 0x12, 'E'}, {0x52, 0x13, 'R'},
        {0x55, 0x16, 'U'},  {0x0D, 0x1C, 0x0D},{0x11, 0x1D, 0},   {0xA2, 0x1D, 0},
        {0x41, 0x1E, 'A'},  {0x53, 0x1F, 'S'}, {0x44, 0x20, 'D'}, {0x46, 0x21, 'F'},
        {0x10, 0x2A, 0},    {0xA0, 0x2A, 0},   {0x20, 0x39, ' '},
        {0x26, 0x48, 0},    {0x25, 0x4B, 0},   {0x27, 0x4D, 0},   {0x28, 0x50, 0},
    };
    uint32_t res = 0;
    if (uMapType == 0 || uMapType == 4) { /* MAPVK_VK_TO_VSC */
        for (size_t i = 0; i < sizeof(tbl)/sizeof(tbl[0]); i++)
            if (tbl[i].vk == uCode) { res = tbl[i].sc; break; }
    } else if (uMapType == 3 && (uCode == 0x2A || uCode == 0x36)) {
        /* v6.5: UE asks which Shift this is; VK_SHIFT has no FKey, so RUN never fired */
        res = (uCode == 0x2A) ? 0xA0 : 0xA1;
    } else if (uMapType == 3 && uCode == 0x1D) {
        res = 0xA2;
    } else if (uMapType == 1 || uMapType == 3) { /* MAPVK_VSC_TO_VK */
        for (size_t i = 0; i < sizeof(tbl)/sizeof(tbl[0]); i++)
            if (tbl[i].sc == uCode) { res = tbl[i].vk; break; }
    } else if (uMapType == 2) { /* MAPVK_VK_TO_CHAR */
        for (size_t i = 0; i < sizeof(tbl)/sizeof(tbl[0]); i++)
            if (tbl[i].vk == uCode) { res = tbl[i].ch; break; }
        if (!res && ((uCode >= 'A' && uCode <= 'Z') || (uCode >= '0' && uCode <= '9') || uCode == ' '))
            res = uCode;
    }
    ctx->rax = (uint64_t)res;
}

/* v6.5: raw mouse input, used by UE for camera look while the mouse is captured */
static void shim_user32_RegisterRawInputDevices(GalvanCpuContext *ctx) {
    const uint8_t *d = (const uint8_t *)(uintptr_t)ctx->rcx;
    uint32_t n = (uint32_t)ctx->rdx;
    for (uint32_t i = 0; d && i < n && i < 8; i++, d += 16) {
        uint16_t page, usage; uint32_t flags;
        memcpy(&page, d, 2); memcpy(&usage, d + 2, 2); memcpy(&flags, d + 4, 4);
        if (page == 1 && usage == 2) {
            int on = (flags & 1u) ? 0 : 1; /* RIDEV_REMOVE */
            galvan_input_set_raw_registered(on);
            galvan_jit_trace_printf("[INPUT] raw mouse %s\n", on ? "registered" : "removed");
        }
    }
    ctx->rax = 1;
}

static void shim_user32_GetRawInputData(GalvanCpuContext *ctx) {
    uint64_t h = ctx->rcx;
    uint32_t cmd = (uint32_t)ctx->rdx;
    uint8_t *out = (uint8_t *)(uintptr_t)ctx->r8;
    uint32_t *psize = (uint32_t *)(uintptr_t)ctx->r9;
    if (!psize || !(h >> 63)) { ctx->rax = 0xFFFFFFFFULL; return; }
    uint8_t raw[48];
    memset(raw, 0, sizeof(raw));
    uint32_t type = 0, size = 48;          /* RIM_TYPEMOUSE, RAWINPUTHEADER(24) + RAWMOUSE(24) */
    memcpy(raw, &type, 4); memcpy(raw + 4, &size, 4);
    int32_t dx = (int16_t)(h & 0xFFFF), dy = (int16_t)((h >> 16) & 0xFFFF);
    memcpy(raw + 24 + 12, &dx, 4);         /* lLastX */
    memcpy(raw + 24 + 16, &dy, 4);         /* lLastY */
    uint32_t want = (cmd == 0x10000005u) ? 24u : 48u; /* RID_HEADER : RID_INPUT */
    if (!out) { *psize = want; ctx->rax = 0; return; }
    if (*psize < want) { ctx->rax = 0xFFFFFFFFULL; return; }
    memcpy(out, raw, want);
    ctx->rax = want;
}

/* v3.17: Live XInput 1.3/1.4/9.1.0 shims wired directly to Android on-screen gamepad */
static uint32_t g_xinput_packet = 1;
static GalvanGamepadState g_xinput_prev;

static volatile uint32_t g_xinput_polls = 0;
uint32_t galvan_xinput_polls(void) { return g_xinput_polls; }
/* ---- v6.7: GDI regions. UE5 asks "is the cursor inside this window?" with
 * CreateRectRgn + PtInRegion (FWindowsWindow::IsPointInWindow). The stubs answered 0 = "no",
 * so Slate dropped every click, also on CONTINUE. ---- */
#define GALVAN_RGN_TAG 0x52470000ULL
static int32_t  g_rgn[256][4];
static uint32_t g_rgn_next = 0;
static uint32_t g_hit_logs = 0;
static void shim_gdi_CreateRectRgn(GalvanCpuContext *ctx) {   /* also CreateRoundRectRgn */
    uint32_t i = g_rgn_next++ & 255u;
    g_rgn[i][0] = (int32_t)ctx->rcx; g_rgn[i][1] = (int32_t)ctx->rdx;
    g_rgn[i][2] = (int32_t)ctx->r8;  g_rgn[i][3] = (int32_t)ctx->r9;
    ctx->rax = GALVAN_RGN_TAG | i;
}
static void shim_gdi_PtInRegion(GalvanCpuContext *ctx) {
    int x = (int32_t)ctx->rdx, y = (int32_t)ctx->r8, in = 0;
    if ((ctx->rcx & ~0xFFULL) == GALVAN_RGN_TAG) {
        const int32_t *r = g_rgn[ctx->rcx & 0xFFu];
        in = x >= r[0] && x < r[2] && y >= r[1] && y < r[3];
        if (g_hit_logs < 40) {
            g_hit_logs++;
            galvan_jit_trace_printf("[HIT] PtInRegion(%d,%d) in %d,%d..%d,%d -> %d\n", x, y, r[0], r[1], r[2], r[3], in);
        }
    }
    ctx->rax = (uint64_t)in;
}
static void shim_gdi_DeleteObject(GalvanCpuContext *ctx) { ctx->rax = 1; }
static void shim_user32_PtInRect(GalvanCpuContext *ctx) {     /* POINT passed by value in rdx */
    const int32_t *r = (const int32_t *)(uintptr_t)ctx->rcx;
    int x = (int32_t)(ctx->rdx & 0xFFFFFFFFu), y = (int32_t)(ctx->rdx >> 32);
    ctx->rax = (ctx->rcx >= 0x10000ULL && x >= r[0] && x < r[2] && y >= r[1] && y < r[3]) ? 1u : 0u;
}
/* ShowCursor keeps a counter; a constant 0 makes UE's "while (ShowCursor(FALSE) >= 0)" spin forever */
static int g_cursor_count = 0;
static void shim_user32_ShowCursor(GalvanCpuContext *ctx) {
    g_cursor_count += ctx->rcx ? 1 : -1;
    ctx->rax = (uint64_t)(int64_t)g_cursor_count;
}

static void shim_XInputGetState(GalvanCpuContext *ctx) {
    uint32_t user_idx = (uint32_t)ctx->rcx;
    uint8_t *pState = (uint8_t *)(uintptr_t)ctx->rdx;
    if (user_idx != 0 || !pState) {
        ctx->rax = 1167ULL; /* ERROR_DEVICE_NOT_CONNECTED */
        return;
    }
    g_xinput_polls++;
    GalvanGamepadState st;
    galvan_input_get_state(&st);
    if (memcmp(&st, &g_xinput_prev, sizeof(st)) != 0) {
        g_xinput_prev = st;
        g_xinput_packet++;
    }
    /* XINPUT_STATE: 4-byte dwPacketNumber + 12-byte XINPUT_GAMEPAD */
    uint8_t buf[16];
    memset(buf, 0, sizeof(buf));
    memcpy(buf + 0,  &g_xinput_packet, 4);
    memcpy(buf + 4,  &st.buttons, 2);
    buf[6] = st.left_trigger;
    buf[7] = st.right_trigger;
    memcpy(buf + 8,  &st.thumb_lx, 2);
    memcpy(buf + 10, &st.thumb_ly, 2);
    memcpy(buf + 12, &st.thumb_rx, 2);
    memcpy(buf + 14, &st.thumb_ry, 2);
    memcpy(pState, buf, 16);
    ctx->rax = 0ULL; /* ERROR_SUCCESS */
}

static void shim_XInputSetState(GalvanCpuContext *ctx) {
    uint32_t user_idx = (uint32_t)ctx->rcx;
    ctx->rax = (user_idx == 0) ? 0ULL : 1167ULL;
}

static void shim_XInputGetCapabilities(GalvanCpuContext *ctx) {
    uint32_t user_idx = (uint32_t)ctx->rcx;
    uint8_t *pCap = (uint8_t *)(uintptr_t)ctx->r8;
    if (user_idx != 0 || !pCap) {
        ctx->rax = 1167ULL;
        return;
    }
    memset(pCap, 0, 20);
    pCap[0] = 1; /* XINPUT_DEVTYPE_GAMEPAD */
    pCap[1] = 1; /* XINPUT_DEVSUBTYPE_GAMEPAD */
    uint16_t btns = 0xF3FFu;
    memcpy(pCap + 4, &btns, 2);
    pCap[6] = 0xFF;
    pCap[7] = 0xFF;
    ctx->rax = 0ULL;
}

static void shim_XInputEnable(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = 0ULL;
}

static void shim_XInputGetBatteryInformation(GalvanCpuContext *ctx) {
    uint32_t user_idx = (uint32_t)ctx->rcx;
    uint8_t *pBat = (uint8_t *)(uintptr_t)ctx->r8;
    if (user_idx != 0 || !pBat) {
        ctx->rax = 1167ULL;
        return;
    }
    pBat[0] = 1; /* BATTERY_TYPE_WIRED */
    pBat[1] = 3; /* BATTERY_LEVEL_FULL */
    ctx->rax = 0ULL;
}

static void shim_XInputNotConnected(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = 1167ULL; /* ERROR_DEVICE_NOT_CONNECTED / ERROR_EMPTY */
}

static void shim_GetProcAddress_bridge(GalvanCpuContext *ctx) {
    uint64_t hmod = ctx->rcx;
    uint64_t proc = ctx->rdx;
    if (hmod == GALVAN_VK_HMODULE && proc >= 0x10000ULL) {
        ctx->rax = galvan_vk_bridge_get_proc(NULL, NULL, (const char *)(uintptr_t)proc);
        return;
    }
    if (hmod == GALVAN_XAUDIO2_HMODULE) {
        if (proc == 1ULL) {
            galvan_jit_trace_printf("[XAUDIO2] GetProcAddress(ord=1) -> XAudio2Create\n");
            ctx->rax = GALVAN_XAUDIO2_CREATE_THUNK;
            return;
        }
        if (proc >= 0x10000ULL) {
            const char *pn = (const char *)(uintptr_t)proc;
            galvan_jit_trace_printf("[XAUDIO2] GetProcAddress(\"%s\")\n", pn);
            if (strcmp(pn, "XAudio2Create") == 0 || strcmp(pn, "XAudio2CreateWithVersionInfo") == 0) {
                ctx->rax = GALVAN_XAUDIO2_CREATE_THUNK;
                return;
            }
        }
        ctx->rax = 0;
        return;
    }
    if (hmod >= 0x50000000ULL && hmod != GALVAN_VK_HMODULE && proc >= 0x10000ULL) {
        const char *pn = (const char *)(uintptr_t)proc;
        if (strcmp(pn, "GetNumaProcessorNodeEx") == 0) {
            ctx->rax = 0x7FFE04D8ULL;
            return;
        }
        if (strcmp(pn, "GetNumaNodeProcessorMaskEx") == 0) {
            ctx->rax = 0x7FFE0438ULL;
            return;
        }
        if (strcmp(pn, "ImageNtHeader") == 0) {
            ctx->rax = 0x7FFE3900ULL;
            return;
        }
        if (strcmp(pn, "WinVerifyTrust") == 0) {
            ctx->rax = 0x7FFE3908ULL;
            return;
        }
        if (strcmp(pn, "OrtGetApiBase") == 0) {
            ctx->rax = 0x7FFE3910ULL;
            return;
        }
        if (strncmp(pn, "OrtSessionOptionsAppendExecutionProvider", 40) == 0) {
            ctx->rax = 0x7FFE3918ULL;
            return;
        }
        if (strcmp(pn, "XInputGetState") == 0 || strcmp(pn, "XInputGetStateEx") == 0) {
            ctx->rax = 0x7FFE3958ULL;
            return;
        }
        if (strcmp(pn, "XInputSetState") == 0) {
            ctx->rax = 0x7FFE3960ULL;
            return;
        }
        if (strcmp(pn, "XInputGetCapabilities") == 0) {
            ctx->rax = 0x7FFE3968ULL;
            return;
        }
        if (strcmp(pn, "XInputEnable") == 0) {
            ctx->rax = 0x7FFE3970ULL;
            return;
        }
        if (strcmp(pn, "XInputGetBatteryInformation") == 0) {
            ctx->rax = 0x7FFE3978ULL;
            return;
        }
        if (strcmp(pn, "XInputGetKeystroke") == 0 || strcmp(pn, "XInputGetDSoundAudioDeviceGuids") == 0 || strcmp(pn, "XInputGetAudioDeviceIds") == 0) {
            ctx->rax = 0x7FFE3980ULL;
            return;
        }
        /* Safe no-op RET trampoline (0x7FFE3800) for C++ mangled delay-loaded plugin exports (e.g. OpenCV) */
        if (pn[0] == '?') {
            ctx->rax = 0x7FFE3800ULL;
            return;
        }
    }
    /* v3.15: Ordinal imports on delay-loaded DLLs return E_FAIL stub instead of crashing at RIP=0 */
    if (hmod >= 0x50000000ULL && hmod != GALVAN_VK_HMODULE && proc > 0 && proc < 0x10000ULL) {
        ctx->rax = 0x7FFE3950ULL;
        return;
    }
    ctx->rax = 0;
}

/* v3.9 USER32 window, monitor, and window-property shims */
static uint64_t g_win_long_style    = 0x14CF0000ULL; /* WS_VISIBLE|WS_CLIPSIBLINGS|WS_OVERLAPPEDWINDOW */
static uint64_t g_win_long_exstyle  = 0x00040100ULL;
static uint64_t g_win_long_userdata = 0;
static uint64_t g_win_long_wndproc  = 0;
static uint64_t g_win_long_id       = 0;

static void shim_user32_ret_hwnd(GalvanCpuContext *ctx) { (void)ctx; ctx->rax = 0x00010001ULL; }
static void shim_user32_ret_desktop(GalvanCpuContext *ctx) { (void)ctx; ctx->rax = 0x00010000ULL; }
static void shim_user32_ret_hmonitor(GalvanCpuContext *ctx) { (void)ctx; ctx->rax = 0x00020001ULL; }
static void shim_user32_ret_hdc(GalvanCpuContext *ctx) { (void)ctx; ctx->rax = 0x00030001ULL; }
static void shim_user32_ret_true_if_hwnd(GalvanCpuContext *ctx) { ctx->rax = (ctx->rcx != 0) ? 1ULL : 0ULL; }
static void shim_user32_ret_true(GalvanCpuContext *ctx) { (void)ctx; ctx->rax = 1ULL; }

static void shim_user32_GetMonitorInfoW(GalvanCpuContext *ctx) {
    uint8_t *mi = (uint8_t *)(uintptr_t)ctx->rdx;
    if (!mi) { ctx->rax = 0; return; }
    uint32_t cb = 0;
    memcpy(&cb, mi, 4);
    int w = 1280, h = 720;
    galvan_vulkan_get_surface_dims(&w, &h);
    if (w <= 0) w = 1280;
    if (h <= 0) h = 720;
    int32_t rc[4] = { 0, 0, w, h };
    if (cb >= 40) {
        memcpy(mi + 4,  rc, 16); /* rcMonitor */
        memcpy(mi + 20, rc, 16); /* rcWork */
        uint32_t flags = 1;      /* MONITORINFOF_PRIMARY */
        memcpy(mi + 36, &flags, 4);
    }
    if (cb >= 104) {
        static const uint16_t disp[] = { '\\','\\','.','\\','D','I','S','P','L','A','Y','1',0 };
        memset(mi + 40, 0, 64);
        memcpy(mi + 40, disp, sizeof(disp));
    }
    ctx->rax = 1;
}

static void shim_user32_GetWindowInfo(GalvanCpuContext *ctx) {
    uint8_t *wi = (uint8_t *)(uintptr_t)ctx->rdx;
    if (!wi) { ctx->rax = 0; return; }
    int w = 1280, h = 720;
    galvan_vulkan_get_surface_dims(&w, &h);
    if (w <= 0) w = 1280;
    if (h <= 0) h = 720;
    uint32_t cb = 60;
    int32_t rc[4] = { 0, 0, w, h };
    uint32_t style = (uint32_t)g_win_long_style;
    uint32_t exstyle = (uint32_t)g_win_long_exstyle;
    uint32_t status = 1; /* WS_ACTIVECAPTION */
    memset(wi, 0, 60);
    memcpy(wi + 0,  &cb, 4);
    memcpy(wi + 4,  rc, 16);
    memcpy(wi + 20, rc, 16);
    memcpy(wi + 36, &style, 4);
    memcpy(wi + 40, &exstyle, 4);
    memcpy(wi + 44, &status, 4);
    ctx->rax = 1;
}

static void shim_user32_GetWindowLongPtrW(GalvanCpuContext *ctx) {
    int idx = (int)(int32_t)ctx->rdx;
    switch (idx) {
        case -16: ctx->rax = g_win_long_style; break;
        case -20: ctx->rax = g_win_long_exstyle; break;
        case -21: ctx->rax = g_win_long_userdata; break;
        case -4:  ctx->rax = g_win_long_wndproc; break;
        case -12: ctx->rax = g_win_long_id; break;
        default:  ctx->rax = 0; break;
    }
}

static void shim_user32_SetWindowLongPtrW(GalvanCpuContext *ctx) {
    int idx = (int)(int32_t)ctx->rdx;
    uint64_t val = ctx->r8;
    uint64_t prev = 0;
    switch (idx) {
        case -16: prev = g_win_long_style;    g_win_long_style = val; break;
        case -20: prev = g_win_long_exstyle;  g_win_long_exstyle = val; break;
        case -21: prev = g_win_long_userdata; g_win_long_userdata = val; break;
        case -4:  prev = g_win_long_wndproc;  g_win_long_wndproc = val; galvan_input_set_wndproc(val); break;
        case -12: prev = g_win_long_id;       g_win_long_id = val; break;
        default:  prev = 0; break;
    }
    ctx->rax = prev;
}

static void shim_user32_GetWindowThreadProcessId(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) {
        uint32_t pid = 1000u;
        memcpy((void *)(uintptr_t)ctx->rdx, &pid, 4);
    }
    ctx->rax = 1ULL;
}


/* v3.11 POSIX-backed WS2_32.dll shims (fixes libcurl CurlHttpManager LowLevelFatalError) */
static __thread int g_wsa_last_err = 0;

static int errno_to_wsa(int e) {
    switch (e) {
        case 0: return 0;
        case EAGAIN:
#if defined(EWOULDBLOCK) && EWOULDBLOCK != EAGAIN
        case EWOULDBLOCK:
#endif
            return 10035; /* WSAEWOULDBLOCK */
        case EINPROGRESS: return 10036; /* WSAEINPROGRESS */
        case EALREADY:    return 10037; /* WSAEALREADY */
        case ECONNREFUSED:return 10061; /* WSAECONNREFUSED */
        case EADDRINUSE:  return 10048; /* WSAEADDRINUSE */
        case EBADF:       return 10038; /* WSAENOTSOCK */
        case EINVAL:      return 10022; /* WSAEINVAL */
        case EPIPE:
        case ECONNRESET:  return 10054; /* WSAECONNRESET */
        default:          return 10022;
    }
}

static void shim_ws2_WSAGetLastError(GalvanCpuContext *ctx) { (void)ctx; ctx->rax = (uint64_t)(uint32_t)g_wsa_last_err; }
static void shim_ws2_WSASetLastError(GalvanCpuContext *ctx) { g_wsa_last_err = (int)(uint32_t)ctx->rcx; ctx->rax = 0; }
static void shim_ws2_WSACleanup(GalvanCpuContext *ctx) { (void)ctx; ctx->rax = 0; }
static void shim_ws2_htonl(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)htonl((uint32_t)ctx->rcx); }
static void shim_ws2_htons(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)htons((uint16_t)ctx->rcx); }
static void shim_ws2_ntohl(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)ntohl((uint32_t)ctx->rcx); }
static void shim_ws2_ntohs(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)ntohs((uint16_t)ctx->rcx); }

static void shim_ws2_inet_addr(GalvanCpuContext *ctx) {
    if (ctx->rcx < 0x10000ULL) { ctx->rax = 0xFFFFFFFFULL; return; }
    ctx->rax = (uint64_t)(uint32_t)inet_addr((const char *)(uintptr_t)ctx->rcx);
}

static void shim_ws2_gethostname(GalvanCpuContext *ctx) {
    char *buf = (char *)(uintptr_t)ctx->rcx;
    int len = (int)(uint32_t)ctx->rdx;
    if (!buf || len <= 0) { ctx->rax = (uint64_t)(int64_t)-1; return; }
    int r = gethostname(buf, (size_t)len);
    if (r < 0) g_wsa_last_err = errno_to_wsa(errno);
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_ws2_socket(GalvanCpuContext *ctx) {
    int af = (int)(uint32_t)ctx->rcx;
    int type = (int)(uint32_t)ctx->rdx;
    int proto = (int)(uint32_t)ctx->r8;
    if (af == 23) af = AF_INET6; /* Win AF_INET6 == 23 */
    int fd = socket(af, type, proto);
    if (fd < 0) {
        g_wsa_last_err = errno_to_wsa(errno);
        ctx->rax = ~0ULL; /* INVALID_SOCKET */
    } else {
        g_wsa_last_err = 0;
        ctx->rax = (uint64_t)(uint32_t)fd;
    }
}

static void shim_ws2_closesocket(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    if (fd < 0) { ctx->rax = (uint64_t)(int64_t)-1; return; }
    int r = close(fd);
    if (r < 0) g_wsa_last_err = errno_to_wsa(errno);
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_ws2_bind(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    const struct sockaddr *sa = (const struct sockaddr *)(uintptr_t)ctx->rdx;
    socklen_t len = (socklen_t)(uint32_t)ctx->r8;
    int r = bind(fd, sa, len);
    if (r < 0) g_wsa_last_err = errno_to_wsa(errno); else g_wsa_last_err = 0;
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_ws2_listen(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    int backlog = (int)(uint32_t)ctx->rdx;
    int r = listen(fd, backlog);
    if (r < 0) g_wsa_last_err = errno_to_wsa(errno); else g_wsa_last_err = 0;
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_ws2_accept(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    struct sockaddr *sa = (struct sockaddr *)(uintptr_t)ctx->rdx;
    int *plen = (int *)(uintptr_t)ctx->r8;
    socklen_t slen = (plen && *plen > 0) ? (socklen_t)*plen : 0;
    int nfd = accept(fd, sa, plen ? &slen : NULL);
    if (nfd < 0) {
        g_wsa_last_err = errno_to_wsa(errno);
        ctx->rax = ~0ULL;
    } else {
        if (plen) *plen = (int)slen;
        g_wsa_last_err = 0;
        ctx->rax = (uint64_t)(uint32_t)nfd;
    }
}

static void shim_ws2_connect(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    const struct sockaddr *sa = (const struct sockaddr *)(uintptr_t)ctx->rdx;
    socklen_t len = (socklen_t)(uint32_t)ctx->r8;
    int r = connect(fd, sa, len);
    if (r < 0) {
        g_wsa_last_err = (errno == EINPROGRESS) ? 10035 : errno_to_wsa(errno); /* Win32 connect returns WSAEWOULDBLOCK on non-blocking */
    } else {
        g_wsa_last_err = 0;
    }
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_ws2_getsockname(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    struct sockaddr *sa = (struct sockaddr *)(uintptr_t)ctx->rdx;
    int *plen = (int *)(uintptr_t)ctx->r8;
    socklen_t slen = (plen && *plen > 0) ? (socklen_t)*plen : 0;
    int r = getsockname(fd, sa, plen ? &slen : NULL);
    if (r < 0) g_wsa_last_err = errno_to_wsa(errno); else { if (plen) *plen = (int)slen; g_wsa_last_err = 0; }
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_ws2_getpeername(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    struct sockaddr *sa = (struct sockaddr *)(uintptr_t)ctx->rdx;
    int *plen = (int *)(uintptr_t)ctx->r8;
    socklen_t slen = (plen && *plen > 0) ? (socklen_t)*plen : 0;
    int r = getpeername(fd, sa, plen ? &slen : NULL);
    if (r < 0) g_wsa_last_err = errno_to_wsa(errno); else { if (plen) *plen = (int)slen; g_wsa_last_err = 0; }
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_ws2_ioctlsocket(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    uint32_t cmd = (uint32_t)ctx->rdx;
    uint32_t *argp = (uint32_t *)(uintptr_t)ctx->r8;
    if (!argp) { ctx->rax = (uint64_t)(int64_t)-1; return; }
    if (cmd == 0x8004667Eu) { /* Win FIONBIO */
        int nb = (*argp != 0) ? 1 : 0;
        int r = ioctl(fd, FIONBIO, &nb);
        if (r < 0) g_wsa_last_err = errno_to_wsa(errno); else g_wsa_last_err = 0;
        ctx->rax = (uint64_t)(int64_t)r;
        return;
    }
    ctx->rax = 0;
}

static void shim_ws2_setsockopt(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    int level = (int)(uint32_t)ctx->rdx;
    int opt = (int)(uint32_t)ctx->r8;
    const void *val = (const void *)(uintptr_t)ctx->r9;
    uint64_t optlen_u = 0;
    if (ctx->rsp >= 0x10000ULL) memcpy(&optlen_u, (const void *)(uintptr_t)(ctx->rsp + 40ULL), 8);
    socklen_t optlen = (socklen_t)(uint32_t)optlen_u;
    if (level == 0xFFFF) {
        level = SOL_SOCKET;
        if (opt == 0x0004) opt = SO_REUSEADDR;
        else if (opt == 0x0008) opt = SO_KEEPALIVE;
        else if (opt == 0x1001) opt = SO_SNDBUF;
        else if (opt == 0x1002) opt = SO_RCVBUF;
        else { ctx->rax = 0; return; }
    } else if (level == IPPROTO_TCP && opt == 1) {
        opt = TCP_NODELAY;
    } else {
        ctx->rax = 0;
        return;
    }
    int r = setsockopt(fd, level, opt, val, optlen);
    if (r < 0) g_wsa_last_err = errno_to_wsa(errno); else g_wsa_last_err = 0;
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_ws2_getsockopt(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    int level = (int)(uint32_t)ctx->rdx;
    int opt = (int)(uint32_t)ctx->r8;
    void *val = (void *)(uintptr_t)ctx->r9;
    uint64_t plen_ptr = 0;
    if (ctx->rsp >= 0x10000ULL) memcpy(&plen_ptr, (const void *)(uintptr_t)(ctx->rsp + 40ULL), 8);
    int *plen = (int *)(uintptr_t)plen_ptr;
    if (level == 0xFFFF && opt == 0x1007 && val && plen) { /* SO_ERROR */
        int err = 0;
        socklen_t sl = sizeof(err);
        int r = getsockopt(fd, SOL_SOCKET, SO_ERROR, &err, &sl);
        int werr = errno_to_wsa(err);
        memcpy(val, &werr, 4);
        *plen = 4;
        ctx->rax = (uint64_t)(int64_t)r;
        return;
    }
    if (val && plen && *plen >= 4) memset(val, 0, 4);
    ctx->rax = 0;
}

static void shim_ws2_send(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    const void *buf = (const void *)(uintptr_t)ctx->rdx;
    size_t len = (size_t)(uint32_t)ctx->r8;
    ssize_t r = send(fd, buf, len, MSG_NOSIGNAL);
    if (r < 0) g_wsa_last_err = errno_to_wsa(errno); else g_wsa_last_err = 0;
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_ws2_recv(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    void *buf = (void *)(uintptr_t)ctx->rdx;
    size_t len = (size_t)(uint32_t)ctx->r8;
    ssize_t r = recv(fd, buf, len, 0);
    if (r < 0) g_wsa_last_err = errno_to_wsa(errno); else g_wsa_last_err = 0;
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_ws2_shutdown(GalvanCpuContext *ctx) {
    int fd = (int)(int64_t)ctx->rcx;
    int how = (int)(uint32_t)ctx->rdx;
    int r = shutdown(fd, how);
    if (r < 0) g_wsa_last_err = errno_to_wsa(errno); else g_wsa_last_err = 0;
    ctx->rax = (uint64_t)(int64_t)r;
}

static void shim_WSAStartup(GalvanCpuContext *ctx) {
    uint16_t req = (uint16_t)(ctx->rcx & 0xFFFFu);
    if (ctx->rdx >= 0x10000ULL) {
        uint8_t *p = (uint8_t *)(uintptr_t)ctx->rdx;
        memset(p, 0, 408);
        uint16_t ver = req ? req : 0x0202u;
        uint16_t hi  = 0x0202u;
        memcpy(p + 0, &ver, 2);
        memcpy(p + 2, &hi, 2);
        strcpy((char *)(p + 4), "WinSock 2.0");
        strcpy((char *)(p + 261), "Running");
    }
    ctx->rax = 0; // NO_ERROR
}


/* MSVCP140.dll iostream / vbtable / Smanip shims (v2.1) */
static const int32_t g_iostream_vbtable[4] = { -16, 0x88, 0, 0 };
static const int32_t g_istream_vbtable[4]  = {   0, 0x98, 0, 0 };
static const int32_t g_ostream_vbtable[4]  = {   0, 0x88, 0, 0 };

static void shim_ret_this(GalvanCpuContext *ctx) {
    ctx->rax = ctx->rcx;
}

static void shim_basic_iostream_ctor(GalvanCpuContext *ctx) {
    uint8_t *obj = (uint8_t *)(uintptr_t)ctx->rcx;
    if (obj) {
        *(uint64_t *)(obj + 0x00) = (uint64_t)(uintptr_t)g_istream_vbtable;
        *(uint64_t *)(obj + 0x10) = (uint64_t)(uintptr_t)g_iostream_vbtable;
        /* Store streambuf* at basic_ios->_Mystrbuf (+0x98 + 0x48 = +0xe0) if rdx is valid */
        if (ctx->rdx) {
            *(uint64_t *)(obj + 0xe0) = ctx->rdx;
        }
    }
    ctx->rax = ctx->rcx;
}

static void shim_basic_istream_ctor(GalvanCpuContext *ctx) {
    uint8_t *obj = (uint8_t *)(uintptr_t)ctx->rcx;
    if (obj) {
        *(uint64_t *)(obj + 0x00) = (uint64_t)(uintptr_t)g_istream_vbtable;
    }
    ctx->rax = ctx->rcx;
}

static void shim_basic_ostream_ctor(GalvanCpuContext *ctx) {
    uint8_t *obj = (uint8_t *)(uintptr_t)ctx->rcx;
    if (obj) {
        *(uint64_t *)(obj + 0x00) = (uint64_t)(uintptr_t)g_ostream_vbtable;
    }
    ctx->rax = ctx->rcx;
}

static void shim_std_setprecision(GalvanCpuContext *ctx) {
    uint64_t *smanip = (uint64_t *)(uintptr_t)ctx->rcx;
    if (smanip) {
        smanip[0] = 0x7FFE3800ULL; /* mapped 0xC3 RET trampoline */
        smanip[1] = ctx->rdx;
    }
    ctx->rax = ctx->rcx;
}

static void shim_ios_good(GalvanCpuContext *ctx) {
    ctx->rax = 1;
}

static void shim_ios_zero(GalvanCpuContext *ctx) {
    ctx->rax = 0;
}

static void shim_basic_ios_widen(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uint8_t)(ctx->rdx & 0xFF);
}

static void shim_basic_ios_fill(GalvanCpuContext *ctx) {
    ctx->rax = ' ';
}


static void shim_streambuf_sputn(GalvanCpuContext *ctx) {
    ctx->rax = ctx->r8;
}


static void shim_getcwd(GalvanCpuContext *ctx) {
    char cwd[1024];
    galvan_os_get_cwd(cwd, sizeof(cwd));
    char *buf = (char *)(uintptr_t)ctx->rcx;
    int maxlen = (int)ctx->rdx;
    size_t len = strlen(cwd);
    if (!buf) {
        size_t alloc_sz = (maxlen > 0 && (size_t)maxlen > len + 1) ? (size_t)maxlen : (len + 1);
        buf = (char *)guest_alloc_aligned(alloc_sz, 16, 1);
        if (!buf) { ctx->rax = 0; return; }
        memcpy(buf, cwd, len + 1);
        ctx->rax = (uint64_t)(uintptr_t)buf;
        return;
    }
    if (maxlen <= 0 || (size_t)maxlen <= len) {
        ctx->rax = 0;
        return;
    }
    memcpy(buf, cwd, len + 1);
    ctx->rax = (uint64_t)(uintptr_t)buf;
}

static void shim_GetCurrentDirectoryW(GalvanCpuContext *ctx) {
    char cwd[1024];
    galvan_os_get_cwd(cwd, sizeof(cwd));
    uint32_t buflen = (uint32_t)ctx->rcx;
    uint16_t *wbuf = (uint16_t *)(uintptr_t)ctx->rdx;
    size_t len = strlen(cwd);
    if (!wbuf || buflen == 0 || (size_t)buflen <= len) {
        ctx->rax = (uint64_t)(len + 1);
        return;
    }
    for (size_t i = 0; i <= len; i++) {
        wbuf[i] = (uint16_t)(unsigned char)cwd[i];
    }
    ctx->rax = (uint64_t)len;
}


/* USER32 windowing shims (v2.8) */
static void shim_LoadAcceleratorsW(GalvanCpuContext *ctx) {
    ctx->rax = 0x4001ULL;
}

static void shim_CreateDialogParamW(GalvanCpuContext *ctx) {
    ctx->rax = 0x10001ULL;
}

/* Win64 stack arguments 5.. sit above the return address and 32 bytes of shadow space */
static int32_t stack_arg(GalvanCpuContext *ctx, int n) {
    return *(int32_t *)(uintptr_t)(ctx->rsp + 0x28 + 8 * (n - 5));
}
static void shim_SetWindowPos_rec(GalvanCpuContext *ctx) {
    uint32_t fl = (uint32_t)stack_arg(ctx, 7);
    int x = (int32_t)ctx->r8, y = (int32_t)ctx->r9, w = stack_arg(ctx, 5), h = stack_arg(ctx, 6);
    galvan_jit_trace_printf("[WINDOW] SetWindowPos %d,%d %dx%d flags=0x%x\n", x, y, w, h, fl);
    galvan_window_set(x, y, w, h, !(fl & 2u), !(fl & 1u));
    ctx->rax = 1;
}
static void shim_MoveWindow_rec(GalvanCpuContext *ctx) {
    int x = (int32_t)ctx->rdx, y = (int32_t)ctx->r8, w = (int32_t)ctx->r9, h = stack_arg(ctx, 5);
    galvan_jit_trace_printf("[WINDOW] MoveWindow %d,%d %dx%d\n", x, y, w, h);
    galvan_window_set(x, y, w, h, 1, 1);
    ctx->rax = 1;
}

static void shim_CreateWindowExW(GalvanCpuContext *ctx) {
    int x = stack_arg(ctx, 5), y = stack_arg(ctx, 6), w = stack_arg(ctx, 7), h = stack_arg(ctx, 8);
    galvan_jit_trace_printf("[WINDOW] CreateWindowExW %d,%d %dx%d style=0x%x\n", x, y, w, h, (uint32_t)ctx->r9);
    if (w != (int32_t)0x80000000) {
        galvan_window_set(x, y, w, h, 0, 1);
        galvan_window_set(x, y, w, h, x != (int32_t)0x80000000, 0);
    }
    ctx->rax = 0x00010001ULL; /* v5.9: MUST match MAIN_HWND (0x10001) so UE5 FindWindowByHWND accepts all WndProc input! */
}

static void shim_GetRect_1280x720(GalvanCpuContext *ctx) {
    int32_t *rc = (int32_t *)(uintptr_t)ctx->rdx;
    if (rc) {
        rc[0] = 0;
        rc[1] = 0;
        rc[2] = 1280;
        rc[3] = 720;
    }
    ctx->rax = 1;
}


/* ============================================================================
 * CRT Convert & Math shims (v3.3) — real stdlib + libm using Win64 XMM0/XMM1
 * ============================================================================ */
static int w2a_num(const uint16_t *ws, char *buf, size_t cap) {
    if (!ws || !buf || cap == 0) return 0;
    size_t i = 0;
    while (ws[i] && i + 1 < cap) {
        buf[i] = (ws[i] < 0x80) ? (char)ws[i] : '\0';
        if (buf[i] == '\0') break;
        i++;
    }
    buf[i] = '\0';
    return (int)i;
}

static void set_xmm0_f64(GalvanCpuContext *ctx, double v) {
    ctx->xmm[0].u64[0] = 0; ctx->xmm[0].u64[1] = 0;
    ctx->xmm[0].f64[0] = v;
}
static void set_xmm0_f32(GalvanCpuContext *ctx, float v) {
    ctx->xmm[0].u64[0] = 0; ctx->xmm[0].u64[1] = 0;
    ctx->xmm[0].f32[0] = v;
}

static void shim_wcstod(GalvanCpuContext *ctx) {
    const uint16_t *ws = (const uint16_t *)(uintptr_t)ctx->rcx;
    uint64_t *endp = (uint64_t *)(uintptr_t)ctx->rdx;
    char buf[256]; w2a_num(ws, buf, sizeof(buf));
    char *ep = NULL;
    double v = strtod(buf, &ep);
    if (endp && ws) *endp = (uint64_t)(uintptr_t)(ws + (ep ? (ep - buf) : 0));
    set_xmm0_f64(ctx, v);
}
static void shim_strtod(GalvanCpuContext *ctx) {
    const char *s = (const char *)(uintptr_t)ctx->rcx;
    char **endp = (char **)(uintptr_t)ctx->rdx;
    double v = s ? strtod(s, endp) : 0.0;
    set_xmm0_f64(ctx, v);
}
static void shim_strtof_l(GalvanCpuContext *ctx) {
    const char *s = (const char *)(uintptr_t)ctx->rcx;
    char **endp = (char **)(uintptr_t)ctx->rdx;
    float v = s ? strtof(s, endp) : 0.0f;
    set_xmm0_f32(ctx, v);
}
static void shim_atof(GalvanCpuContext *ctx) {
    const char *s = (const char *)(uintptr_t)ctx->rcx;
    set_xmm0_f64(ctx, s ? strtod(s, NULL) : 0.0);
}
static void shim_wtof(GalvanCpuContext *ctx) {
    const uint16_t *ws = (const uint16_t *)(uintptr_t)ctx->rcx;
    char buf[256]; w2a_num(ws, buf, sizeof(buf));
    set_xmm0_f64(ctx, strtod(buf, NULL));
}
static void shim_atoi(GalvanCpuContext *ctx) {
    const char *s = (const char *)(uintptr_t)ctx->rcx;
    ctx->rax = (uint64_t)(int64_t)(s ? atoi(s) : 0);
}
static void shim_wtoi(GalvanCpuContext *ctx) {
    const uint16_t *ws = (const uint16_t *)(uintptr_t)ctx->rcx;
    char buf[128]; w2a_num(ws, buf, sizeof(buf));
    ctx->rax = (uint64_t)(int64_t)atoi(buf);
}
static void shim_wtoi64(GalvanCpuContext *ctx) {
    const uint16_t *ws = (const uint16_t *)(uintptr_t)ctx->rcx;
    char buf[128]; w2a_num(ws, buf, sizeof(buf));
    ctx->rax = (uint64_t)strtoll(buf, NULL, 10);
}
static void shim_strtol(GalvanCpuContext *ctx) {
    const char *s = (const char *)(uintptr_t)ctx->rcx;
    char **endp = (char **)(uintptr_t)ctx->rdx;
    int base = (int)ctx->r8;
    ctx->rax = (uint64_t)(int64_t)(int32_t)(s ? strtol(s, endp, base) : 0);
}
static void shim_strtoul(GalvanCpuContext *ctx) {
    const char *s = (const char *)(uintptr_t)ctx->rcx;
    char **endp = (char **)(uintptr_t)ctx->rdx;
    int base = (int)ctx->r8;
    ctx->rax = (uint64_t)(uint32_t)(s ? strtoul(s, endp, base) : 0);
}
static void shim_strtoll(GalvanCpuContext *ctx) {
    const char *s = (const char *)(uintptr_t)ctx->rcx;
    char **endp = (char **)(uintptr_t)ctx->rdx;
    int base = (int)ctx->r8;
    ctx->rax = (uint64_t)(s ? strtoll(s, endp, base) : 0);
}
static void shim_strtoull(GalvanCpuContext *ctx) {
    const char *s = (const char *)(uintptr_t)ctx->rcx;
    char **endp = (char **)(uintptr_t)ctx->rdx;
    int base = (int)ctx->r8;
    ctx->rax = (uint64_t)(s ? strtoull(s, endp, base) : 0);
}
static void shim_wcstol(GalvanCpuContext *ctx) {
    const uint16_t *ws = (const uint16_t *)(uintptr_t)ctx->rcx;
    uint64_t *endp = (uint64_t *)(uintptr_t)ctx->rdx;
    int base = (int)ctx->r8;
    char buf[128]; w2a_num(ws, buf, sizeof(buf));
    char *ep = NULL;
    long v = strtol(buf, &ep, base);
    if (endp && ws) *endp = (uint64_t)(uintptr_t)(ws + (ep ? (ep - buf) : 0));
    ctx->rax = (uint64_t)(int64_t)(int32_t)v;
}
static void shim_wcstoul(GalvanCpuContext *ctx) {
    const uint16_t *ws = (const uint16_t *)(uintptr_t)ctx->rcx;
    uint64_t *endp = (uint64_t *)(uintptr_t)ctx->rdx;
    int base = (int)ctx->r8;
    char buf[128]; w2a_num(ws, buf, sizeof(buf));
    char *ep = NULL;
    unsigned long v = strtoul(buf, &ep, base);
    if (endp && ws) *endp = (uint64_t)(uintptr_t)(ws + (ep ? (ep - buf) : 0));
    ctx->rax = (uint64_t)(uint32_t)v;
}
static void shim_wcstoi64(GalvanCpuContext *ctx) {
    const uint16_t *ws = (const uint16_t *)(uintptr_t)ctx->rcx;
    uint64_t *endp = (uint64_t *)(uintptr_t)ctx->rdx;
    int base = (int)ctx->r8;
    char buf[128]; w2a_num(ws, buf, sizeof(buf));
    char *ep = NULL;
    long long v = strtoll(buf, &ep, base);
    if (endp && ws) *endp = (uint64_t)(uintptr_t)(ws + (ep ? (ep - buf) : 0));
    ctx->rax = (uint64_t)v;
}
static void shim_wcstoui64(GalvanCpuContext *ctx) {
    const uint16_t *ws = (const uint16_t *)(uintptr_t)ctx->rcx;
    uint64_t *endp = (uint64_t *)(uintptr_t)ctx->rdx;
    int base = (int)ctx->r8;
    char buf[128]; w2a_num(ws, buf, sizeof(buf));
    char *ep = NULL;
    unsigned long long v = strtoull(buf, &ep, base);
    if (endp && ws) *endp = (uint64_t)(uintptr_t)(ws + (ep ? (ep - buf) : 0));
    ctx->rax = (uint64_t)v;
}
static void shim_mbstowcs(GalvanCpuContext *ctx) {
    uint16_t *dst = (uint16_t *)(uintptr_t)ctx->rcx;
    const char *src = (const char *)(uintptr_t)ctx->rdx;
    size_t maxc = (size_t)ctx->r8;
    if (!src) { ctx->rax = 0; return; }
    size_t slen = strlen(src);
    if (!dst) { ctx->rax = slen; return; }
    size_t n = (slen < maxc) ? slen : maxc;
    for (size_t i = 0; i < n; i++) dst[i] = (uint16_t)(unsigned char)src[i];
    if (n < maxc) dst[n] = 0;
    ctx->rax = n;
}
static void shim_wcstombs(GalvanCpuContext *ctx) {
    char *dst = (char *)(uintptr_t)ctx->rcx;
    const uint16_t *src = (const uint16_t *)(uintptr_t)ctx->rdx;
    size_t maxc = (size_t)ctx->r8;
    if (!src) { ctx->rax = 0; return; }
    size_t slen = 0; while (src[slen]) slen++;
    if (!dst) { ctx->rax = slen; return; }
    size_t n = (slen < maxc) ? slen : maxc;
    for (size_t i = 0; i < n; i++) dst[i] = (src[i] < 0x80) ? (char)src[i] : '?';
    if (n < maxc) dst[n] = '\0';
    ctx->rax = n;
}

/* Math shims */
#define DEF_MATH_D1(fn) static void shim_m_##fn(GalvanCpuContext *ctx) { set_xmm0_f64(ctx, fn(ctx->xmm[0].f64[0])); }
#define DEF_MATH_D2(fn) static void shim_m_##fn(GalvanCpuContext *ctx) { set_xmm0_f64(ctx, fn(ctx->xmm[0].f64[0], ctx->xmm[1].f64[0])); }
#define DEF_MATH_F1(fn) static void shim_m_##fn(GalvanCpuContext *ctx) { set_xmm0_f32(ctx, fn(ctx->xmm[0].f32[0])); }
#define DEF_MATH_F2(fn) static void shim_m_##fn(GalvanCpuContext *ctx) { set_xmm0_f32(ctx, fn(ctx->xmm[0].f32[0], ctx->xmm[1].f32[0])); }

DEF_MATH_D1(sin) DEF_MATH_D1(cos) DEF_MATH_D1(tan) DEF_MATH_D1(asin) DEF_MATH_D1(acos) DEF_MATH_D1(atan)
DEF_MATH_D1(fabs) DEF_MATH_D1(floor) DEF_MATH_D1(ceil) DEF_MATH_D1(trunc) DEF_MATH_D1(round)
DEF_MATH_D1(exp) DEF_MATH_D1(exp2) DEF_MATH_D1(log) DEF_MATH_D1(log2) DEF_MATH_D1(log10) DEF_MATH_D1(sqrt)
DEF_MATH_D2(atan2) DEF_MATH_D2(fmod) DEF_MATH_D2(pow) DEF_MATH_D2(copysign)

DEF_MATH_F1(sinf) DEF_MATH_F1(cosf) DEF_MATH_F1(tanf) DEF_MATH_F1(asinf) DEF_MATH_F1(acosf) DEF_MATH_F1(atanf)
DEF_MATH_F1(sinhf) DEF_MATH_F1(tanhf) DEF_MATH_F1(floorf) DEF_MATH_F1(ceilf) DEF_MATH_F1(truncf) DEF_MATH_F1(roundf)
DEF_MATH_F1(expf) DEF_MATH_F1(exp2f) DEF_MATH_F1(logf) DEF_MATH_F1(log2f) DEF_MATH_F1(log10f) DEF_MATH_F1(logbf) DEF_MATH_F1(sqrtf)
DEF_MATH_F2(atan2f) DEF_MATH_F2(fmodf) DEF_MATH_F2(powf) DEF_MATH_F2(copysignf) DEF_MATH_F2(nextafterf)

static void shim_m_modf(GalvanCpuContext *ctx) {
    double ip = 0.0;
    double fr = modf(ctx->xmm[0].f64[0], &ip);
    if (ctx->rdx) memcpy((void *)(uintptr_t)ctx->rdx, &ip, 8);
    set_xmm0_f64(ctx, fr);
}
static void shim_m_modff(GalvanCpuContext *ctx) {
    float ip = 0.0f;
    float fr = modff(ctx->xmm[0].f32[0], &ip);
    if (ctx->rdx) memcpy((void *)(uintptr_t)ctx->rdx, &ip, 4);
    set_xmm0_f32(ctx, fr);
}
static void shim_m_frexp(GalvanCpuContext *ctx) {
    int exp_v = 0;
    double m = frexp(ctx->xmm[0].f64[0], &exp_v);
    if (ctx->rdx) memcpy((void *)(uintptr_t)ctx->rdx, &exp_v, 4);
    set_xmm0_f64(ctx, m);
}
static void shim_m_ldexp(GalvanCpuContext *ctx) {
    set_xmm0_f64(ctx, ldexp(ctx->xmm[0].f64[0], (int)ctx->rdx));
}
static void shim_m_lroundf(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(int64_t)(int32_t)lroundf(ctx->xmm[0].f32[0]);
}
static void shim_m_finite(GalvanCpuContext *ctx) {
    ctx->rax = isfinite(ctx->xmm[0].f64[0]) ? 1ULL : 0ULL;
}
static void shim_m_isnan(GalvanCpuContext *ctx) {
    ctx->rax = isnan(ctx->xmm[0].f64[0]) ? 1ULL : 0ULL;
}
static void shim_m_dsign(GalvanCpuContext *ctx) {
    ctx->rax = signbit(ctx->xmm[0].f64[0]) ? 1ULL : 0ULL;
}
static void shim_m_fdsign(GalvanCpuContext *ctx) {
    ctx->rax = signbit(ctx->xmm[0].f32[0]) ? 1ULL : 0ULL;
}
static int win_fpclassify_d(double x) {
    /* MSVC _dclass/_dtest: 0=zero, 1=inf, 2=nan, -1=normal, -2=subnormal */
    switch (fpclassify(x)) {
        case FP_ZERO: return 0;
        case FP_INFINITE: return 1;
        case FP_NAN: return 2;
        case FP_SUBNORMAL: return -2;
        default: return -1;
    }
}
static void shim_m_dclass(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(int64_t)win_fpclassify_d(ctx->xmm[0].f64[0]);
}
static void shim_m_fdclass(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(int64_t)win_fpclassify_d((double)ctx->xmm[0].f32[0]);
}
static void shim_m_dtest(GalvanCpuContext *ctx) {
    double v = 0.0;
    if (ctx->rcx) memcpy(&v, (const void *)(uintptr_t)ctx->rcx, 8);
    ctx->rax = (uint64_t)(int64_t)win_fpclassify_d(v);
}


/* ====== MSVC x64 RTTI & C++ Exception Data Shims (v3.5) ====== */
typedef struct {
    const char *undecorated_name;
    char        decorated_name[1];
} MsvcTypeInfoData;

typedef struct {
    const char *what;
    uint8_t     do_free;
    uint8_t     pad[7];
} MsvcExceptionData;

typedef struct {
    uint32_t signature;        // 1 on x64 (RVA-based)
    uint32_t offset;           // offset of vtable in complete class
    uint32_t cd_offset;
    int32_t  p_type_desc;      // RVA of TypeDescriptor
    int32_t  p_class_desc;     // RVA of RTTIClassHierarchyDescriptor
    int32_t  p_self;           // RVA of this CompleteObjectLocator
} MsvcRTTICompleteObjectLocator;

typedef struct {
    uint32_t signature;
    uint32_t attributes;
    uint32_t num_base_classes;
    int32_t  p_base_class_array; // RVA of int32_t[] (each RVA of BaseClassDescriptor)
} MsvcRTTIClassHierarchyDescriptor;

typedef struct {
    int32_t  p_type_desc; // RVA of TypeDescriptor
    uint32_t num_contained_bases;
    int32_t  mdisp;       // member displacement
    int32_t  pdisp;       // vbtable displacement (-1 if not virtual)
    int32_t  vdisp;       // displacement inside vbtable
    uint32_t attributes;
} MsvcRTTIBaseClassDescriptor;

static const char g_unknown_type_name[] = "unknown";

static void shim_std_type_info_name(GalvanCpuContext *ctx) {
    const MsvcTypeInfoData *d = (const MsvcTypeInfoData *)(uintptr_t)ctx->rcx;
    if (!d) {
        ctx->rax = (uint64_t)(uintptr_t)g_unknown_type_name;
        return;
    }
    if (d->undecorated_name && d->undecorated_name[0] != '\0') {
        ctx->rax = (uint64_t)(uintptr_t)d->undecorated_name;
        return;
    }
    if (d->decorated_name[0] != '\0') {
        ctx->rax = (uint64_t)(uintptr_t)d->decorated_name;
        return;
    }
    ctx->rax = (uint64_t)(uintptr_t)g_unknown_type_name;
}

static void shim_std_type_info_compare(GalvanCpuContext *ctx) {
    const MsvcTypeInfoData *a = (const MsvcTypeInfoData *)(uintptr_t)ctx->rcx;
    const MsvcTypeInfoData *b = (const MsvcTypeInfoData *)(uintptr_t)ctx->rdx;
    if (a == b) { ctx->rax = 0; return; }
    if (!a) { ctx->rax = (uint64_t)(int64_t)-1; return; }
    if (!b) { ctx->rax = 1; return; }
    const char *na = a->decorated_name[0] ? (a->decorated_name + 1) : "";
    const char *nb = b->decorated_name[0] ? (b->decorated_name + 1) : "";
    ctx->rax = (uint64_t)(int64_t)strcmp(na, nb);
}

static void shim_std_exception_copy(GalvanCpuContext *ctx) {
    const MsvcExceptionData *src = (const MsvcExceptionData *)(uintptr_t)ctx->rcx;
    MsvcExceptionData       *dst = (MsvcExceptionData *)(uintptr_t)ctx->rdx;
    if (!dst) { ctx->rax = 0; return; }
    dst->what = NULL;
    dst->do_free = 0;
    if (src && src->what) {
        if (src->do_free) {
            size_t len = strlen(src->what) + 1;
            char *cp = (char *)guest_alloc_aligned(len, 16, 0);
            if (cp) {
                memcpy(cp, src->what, len);
                dst->what = cp;
                dst->do_free = 1;
            }
        } else {
            dst->what = src->what;
            dst->do_free = 0;
        }
    }
    ctx->rax = 0;
}

static void shim_std_exception_destroy(GalvanCpuContext *ctx) {
    MsvcExceptionData *d = (MsvcExceptionData *)(uintptr_t)ctx->rcx;
    if (d) {
        d->what = NULL;
        d->do_free = 0;
    }
    ctx->rax = 0;
}

static void shim_RTtypeid(GalvanCpuContext *ctx) {
    uintptr_t inptr = (uintptr_t)ctx->rcx;
    if (inptr < 0x10000ULL) { ctx->rax = 0; return; }
    uintptr_t vtable = *(const uintptr_t *)inptr;
    if (vtable < 0x10000ULL) { ctx->rax = 0; return; }
    const MsvcRTTICompleteObjectLocator *col = *(const MsvcRTTICompleteObjectLocator *const *)(vtable - 8);
    if (!col || (uintptr_t)col < 0x10000ULL || col->signature != 1u) { ctx->rax = 0; return; }
    uintptr_t base = (uintptr_t)col - (uintptr_t)(uint32_t)col->p_self;
    ctx->rax = (uint64_t)(base + (uint32_t)col->p_type_desc);
}

static int rtti_type_match(uintptr_t td_a, uintptr_t td_b) {
    if (td_a == td_b) return 1;
    if (td_a < 0x10000ULL || td_b < 0x10000ULL) return 0;
    const char *na = (const char *)(td_a + 16);
    const char *nb = (const char *)(td_b + 16);
    return strcmp(na, nb) == 0;
}

static void shim_RTDynamicCast(GalvanCpuContext *ctx) {
    uintptr_t inptr  = (uintptr_t)ctx->rcx;
    int64_t   vf_d   = (int64_t)(int32_t)ctx->rdx;
    uintptr_t src_td = (uintptr_t)ctx->r8;
    uintptr_t dst_td = (uintptr_t)ctx->r9;
    if (inptr < 0x10000ULL) { ctx->rax = 0; return; }
    if (rtti_type_match(src_td, dst_td)) { ctx->rax = (uint64_t)inptr; return; }

    uintptr_t vtable = *(const uintptr_t *)inptr;
    if (vtable < 0x10000ULL) { ctx->rax = 0; return; }
    const MsvcRTTICompleteObjectLocator *col = *(const MsvcRTTICompleteObjectLocator *const *)(vtable - 8);
    if (!col || (uintptr_t)col < 0x10000ULL || col->signature != 1u) { ctx->rax = 0; return; }

    uintptr_t base = (uintptr_t)col - (uintptr_t)(uint32_t)col->p_self;
    uintptr_t complete_obj = inptr - (uintptr_t)col->offset - (uintptr_t)vf_d;
    uintptr_t complete_td  = base + (uint32_t)col->p_type_desc;
    if (rtti_type_match(complete_td, dst_td)) {
        ctx->rax = (uint64_t)complete_obj;
        return;
    }

    const MsvcRTTIClassHierarchyDescriptor *chd =
        (const MsvcRTTIClassHierarchyDescriptor *)(base + (uint32_t)col->p_class_desc);
    if (!chd || chd->num_base_classes == 0 || chd->num_base_classes > 1024) {
        ctx->rax = 0;
        return;
    }
    const int32_t *bca = (const int32_t *)(base + (uint32_t)chd->p_base_class_array);
    for (uint32_t i = 0; i < chd->num_base_classes; i++) {
        const MsvcRTTIBaseClassDescriptor *bcd =
            (const MsvcRTTIBaseClassDescriptor *)(base + (uint32_t)bca[i]);
        uintptr_t b_td = base + (uint32_t)bcd->p_type_desc;
        if (rtti_type_match(b_td, dst_td)) {
            intptr_t adj = (intptr_t)bcd->mdisp;
            if (bcd->pdisp >= 0) {
                uintptr_t vbptr = *(const uintptr_t *)(complete_obj + (uintptr_t)bcd->pdisp);
                int32_t vboff = *(const int32_t *)(vbptr + (uintptr_t)bcd->vdisp);
                adj += (intptr_t)bcd->pdisp + (intptr_t)vboff;
            }
            ctx->rax = (uint64_t)((intptr_t)complete_obj + adj);
            return;
        }
    }
    ctx->rax = 0;
}


/* ====== UCRT Time, Locale, Environment & Win32 TimeZone Shims (v3.6) ====== */
typedef struct {
    int32_t tm_sec, tm_min, tm_hour, tm_mday, tm_mon, tm_year, tm_wday, tm_yday, tm_isdst;
} Win32Tm;

static char     g_tz_utc[] = "UTC";
static char    *g_tzname_arr[2] = { g_tz_utc, g_tz_utc };
static int32_t  g_timezone_sec  = 0;
static Win32Tm  g_static_gmtime;
static char     g_c_locale_str[] = "C";

static void posix_tm_to_win32(const struct tm *src, Win32Tm *dst) {
    dst->tm_sec   = src->tm_sec;
    dst->tm_min   = src->tm_min;
    dst->tm_hour  = src->tm_hour;
    dst->tm_mday  = src->tm_mday;
    dst->tm_mon   = src->tm_mon;
    dst->tm_year  = src->tm_year;
    dst->tm_wday  = src->tm_wday;
    dst->tm_yday  = src->tm_yday;
    dst->tm_isdst = src->tm_isdst;
}

static void win32_tm_to_posix(const Win32Tm *src, struct tm *dst) {
    memset(dst, 0, sizeof(*dst));
    dst->tm_sec   = src->tm_sec;
    dst->tm_min   = src->tm_min;
    dst->tm_hour  = src->tm_hour;
    dst->tm_mday  = src->tm_mday;
    dst->tm_mon   = src->tm_mon;
    dst->tm_year  = src->tm_year;
    dst->tm_wday  = src->tm_wday;
    dst->tm_yday  = src->tm_yday;
    dst->tm_isdst = src->tm_isdst;
}

static void shim_crt_tzset(GalvanCpuContext *ctx) {
    tzset();
    ctx->rax = 0;
}

static void shim_crt_tzname(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)g_tzname_arr;
}

static void shim_crt_timezone(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)&g_timezone_sec;
}

static void shim_crt_time64(GalvanCpuContext *ctx) {
    int64_t *dst = (int64_t *)(uintptr_t)ctx->rcx;
    int64_t t = (int64_t)time(NULL);
    if (dst) *dst = t;
    ctx->rax = (uint64_t)t;
}

static void shim_crt_gmtime64_s(GalvanCpuContext *ctx) {
    Win32Tm *dst = (Win32Tm *)(uintptr_t)ctx->rcx;
    const int64_t *tptr = (const int64_t *)(uintptr_t)ctx->rdx;
    if (!dst || !tptr) { ctx->rax = 22; return; } // EINVAL
    time_t t = (time_t)(*tptr);
    struct tm r;
    if (!gmtime_r(&t, &r)) { ctx->rax = 22; return; }
    posix_tm_to_win32(&r, dst);
    ctx->rax = 0;
}

static void shim_crt_gmtime64(GalvanCpuContext *ctx) {
    const int64_t *tptr = (const int64_t *)(uintptr_t)ctx->rcx;
    if (!tptr) { ctx->rax = 0; return; }
    time_t t = (time_t)(*tptr);
    struct tm r;
    if (!gmtime_r(&t, &r)) { ctx->rax = 0; return; }
    posix_tm_to_win32(&r, &g_static_gmtime);
    ctx->rax = (uint64_t)(uintptr_t)&g_static_gmtime;
}

static void shim_crt_localtime64_s(GalvanCpuContext *ctx) {
    Win32Tm *dst = (Win32Tm *)(uintptr_t)ctx->rcx;
    const int64_t *tptr = (const int64_t *)(uintptr_t)ctx->rdx;
    if (!dst || !tptr) { ctx->rax = 22; return; }
    time_t t = (time_t)(*tptr);
    struct tm r;
    if (!localtime_r(&t, &r)) { ctx->rax = 22; return; }
    posix_tm_to_win32(&r, dst);
    ctx->rax = 0;
}

static void shim_crt_mktime64(GalvanCpuContext *ctx) {
    Win32Tm *wt = (Win32Tm *)(uintptr_t)ctx->rcx;
    if (!wt) { ctx->rax = (uint64_t)(int64_t)-1; return; }
    struct tm pt;
    win32_tm_to_posix(wt, &pt);
    time_t t = mktime(&pt);
    if (t != (time_t)-1) posix_tm_to_win32(&pt, wt);
    ctx->rax = (uint64_t)(int64_t)t;
}

static void shim_crt_strftime(GalvanCpuContext *ctx) {
    char *dst = (char *)(uintptr_t)ctx->rcx;
    size_t cap = (size_t)ctx->rdx;
    const char *fmt = (const char *)(uintptr_t)ctx->r8;
    const Win32Tm *wt = (const Win32Tm *)(uintptr_t)ctx->r9;
    if (!dst || cap == 0 || !fmt || !wt) { ctx->rax = 0; return; }
    struct tm pt;
    win32_tm_to_posix(wt, &pt);
    ctx->rax = (uint64_t)strftime(dst, cap, fmt, &pt);
}

static void shim_crt_setlocale(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)g_c_locale_str;
}

static void shim_crt_create_locale(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)g_dummy_locale;
}

static void shim_crt_configthreadlocale(GalvanCpuContext *ctx) {
    ctx->rax = 2; // _DISABLE_PER_THREAD_LOCALE
}

static void shim_crt_p_wenviron(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)&g_wenviron_ptr;
}

static void shim_crt_wgetenv_s(GalvanCpuContext *ctx) {
    size_t *out_n = (size_t *)(uintptr_t)ctx->rcx;
    uint16_t *buf = (uint16_t *)(uintptr_t)ctx->rdx;
    size_t cap = (size_t)ctx->r8;
    if (out_n) *out_n = 0;
    if (buf && cap > 0) buf[0] = 0;
    ctx->rax = 0;
}

static void shim_crt_getenv_s(GalvanCpuContext *ctx) {
    size_t *out_n = (size_t *)(uintptr_t)ctx->rcx;
    char *buf = (char *)(uintptr_t)ctx->rdx;
    size_t cap = (size_t)ctx->r8;
    if (out_n) *out_n = 0;
    if (buf && cap > 0) buf[0] = '\0';
    ctx->rax = 0;
}

static void fill_win32_tzi_utc(uint8_t *p, int dynamic_tzi) {
    // TIME_ZONE_INFORMATION = 172 bytes; DYNAMIC_TIME_ZONE_INFORMATION = 432 bytes
    size_t total = dynamic_tzi ? 432u : 172u;
    memset(p, 0, total);
    static const uint16_t k_utc[4] = { 'U', 'T', 'C', 0 };
    memcpy(p + 4,  k_utc, sizeof(k_utc)); // StandardName (offset 4, 32 WCHARs)
    memcpy(p + 88, k_utc, sizeof(k_utc)); // DaylightName (offset 88, 32 WCHARs)
    if (dynamic_tzi) {
        memcpy(p + 172, k_utc, sizeof(k_utc)); // TimeZoneKeyName (offset 172, 128 WCHARs)
    }
}

static void shim_GetTimeZoneInformation_v36(GalvanCpuContext *ctx) {
    if (ctx->rcx >= 0x10000ULL) fill_win32_tzi_utc((uint8_t *)(uintptr_t)ctx->rcx, 0);
    ctx->rax = 1; // TIME_ZONE_ID_STANDARD
}

static void shim_GetDynamicTimeZoneInformation_v36(GalvanCpuContext *ctx) {
    if (ctx->rcx >= 0x10000ULL) fill_win32_tzi_utc((uint8_t *)(uintptr_t)ctx->rcx, 1);
    ctx->rax = 1; // TIME_ZONE_ID_STANDARD
}

void galvan_register_crt_overrides(uint64_t thunk_base) {
    galvan_dispatch_register(thunk_base + 0x368ULL, shim_GetSystemInfo, "KERNEL32.dll!GetSystemInfo");
    galvan_dispatch_register(thunk_base + 0x380ULL, shim_GetSystemInfo, "KERNEL32.dll!GetNativeSystemInfo");
    galvan_dispatch_register(thunk_base + 0x3f0ULL, shim_GetModuleFileNameW, "KERNEL32.dll!GetModuleFileNameW");
    galvan_dispatch_register(thunk_base + 0x3f8ULL, shim_GetModuleHandleW, "KERNEL32.dll!GetModuleHandleW");
    galvan_dispatch_register(thunk_base + 0x400ULL, shim_GetModuleHandleExW, "KERNEL32.dll!GetModuleHandleExW");
    galvan_dispatch_register(thunk_base + 0x570ULL, shim_FlsAlloc, "KERNEL32.dll!FlsAlloc");
    galvan_dispatch_register(thunk_base + 0x578ULL, shim_FlsSetValue, "KERNEL32.dll!FlsSetValue");
    galvan_dispatch_register(thunk_base + 0x580ULL, shim_FlsFree, "KERNEL32.dll!FlsFree");
    galvan_dispatch_register(thunk_base + 0x6c0ULL, shim_GetACP, "KERNEL32.dll!GetACP");
    galvan_dispatch_register(thunk_base + 0x7f0ULL, shim_GetModuleHandleA, "KERNEL32.dll!GetModuleHandleA");
    galvan_dispatch_register(thunk_base + 0x820ULL, shim_GetModuleFileNameA, "KERNEL32.dll!GetModuleFileNameA");
    galvan_dispatch_register(thunk_base + 0x850ULL, shim_GetCommandLineA, "KERNEL32.dll!GetCommandLineA");
    galvan_dispatch_register(thunk_base + 0x8c0ULL, shim_GetCommandLineW, "KERNEL32.dll!GetCommandLineW");
    galvan_dispatch_register(thunk_base + 0x8d8ULL, shim_IsProcessorFeaturePresent, "KERNEL32.dll!IsProcessorFeaturePresent");
    galvan_dispatch_register(thunk_base + 0x8e8ULL, shim_GetStartupInfoW, "KERNEL32.dll!GetStartupInfoW");
    galvan_dispatch_register(thunk_base + 0x9c8ULL, shim_GetStdHandle, "KERNEL32.dll!GetStdHandle");
    galvan_dispatch_register(thunk_base + 0x9d0ULL, shim_GetFileType, "KERNEL32.dll!GetFileType");

    galvan_dispatch_register(thunk_base + 0x10c8ULL, shim_CommandLineToArgvW, "SHELL32.dll!CommandLineToArgvW");

    // CRT runtime startup shims
    galvan_dispatch_register(thunk_base + 0x1f40ULL, shim_crt_errno, "api-ms-win-crt-runtime-l1-1-0.dll!_errno");
    galvan_dispatch_register(thunk_base + 0x1f78ULL, shim_crt_exit, "api-ms-win-crt-runtime-l1-1-0.dll!_exit");
    galvan_dispatch_register(thunk_base + 0x1f80ULL, shim_GetCommandLineA, "api-ms-win-crt-runtime-l1-1-0.dll!_get_narrow_winmain_command_line");
    galvan_dispatch_register(thunk_base + 0x1f98ULL, shim_crt_exit, "api-ms-win-crt-runtime-l1-1-0.dll!exit");
    galvan_dispatch_register(thunk_base + 0x1fa0ULL, shim_crt_exit, "api-ms-win-crt-runtime-l1-1-0.dll!abort");
    galvan_dispatch_register(thunk_base + 0x1fa8ULL, shim_ret_zero, "api-ms-win-crt-runtime-l1-1-0.dll!_configure_narrow_argv");
    galvan_dispatch_register(thunk_base + 0x1fb8ULL, shim_ret_zero, "api-ms-win-crt-runtime-l1-1-0.dll!_initialize_narrow_environment");
    galvan_dispatch_register(thunk_base + 0x1fc8ULL, shim_initialize_onexit_table, "api-ms-win-crt-runtime-l1-1-0.dll!_initialize_onexit_table");
    galvan_dispatch_register(thunk_base + 0x1fd0ULL, shim_ret_zero, "api-ms-win-crt-runtime-l1-1-0.dll!_register_onexit_function");
    galvan_dispatch_register(thunk_base + 0x1fe0ULL, shim_ret_zero, "api-ms-win-crt-runtime-l1-1-0.dll!_crt_atexit");
    galvan_dispatch_register(thunk_base + 0x2000ULL, shim_crt_exit, "api-ms-win-crt-runtime-l1-1-0.dll!terminate");
    // Untagged canonical guest heap & memory info shims
    galvan_dispatch_register(thunk_base + 0x3b8ULL, shim_CreateMemoryResourceNotification, "KERNEL32.dll!CreateMemoryResourceNotification");
    galvan_dispatch_register(thunk_base + 0x508ULL, shim_K32GetProcessMemoryInfo, "KERNEL32.dll!K32GetProcessMemoryInfo");
    galvan_dispatch_register(thunk_base + 0x640ULL, shim_guest_HeapAlloc, "KERNEL32.dll!HeapAlloc");
    galvan_dispatch_register(thunk_base + 0x648ULL, shim_guest_HeapFree, "KERNEL32.dll!HeapFree");
    galvan_dispatch_register(thunk_base + 0x680ULL, shim_guest_LocalFree, "KERNEL32.dll!LocalFree");
    galvan_dispatch_register(thunk_base + 0x690ULL, shim_guest_LocalAlloc, "KERNEL32.dll!LocalAlloc");
    galvan_dispatch_register(thunk_base + 0x1948ULL, shim_guest_free, "api-ms-win-crt-heap-l1-1-0.dll!free");
    galvan_dispatch_register(thunk_base + 0x1950ULL, shim_guest_realloc, "api-ms-win-crt-heap-l1-1-0.dll!realloc");
    galvan_dispatch_register(thunk_base + 0x1958ULL, shim_guest_malloc, "api-ms-win-crt-heap-l1-1-0.dll!malloc");
    galvan_dispatch_register(thunk_base + 0x1968ULL, shim_guest_aligned_realloc, "api-ms-win-crt-heap-l1-1-0.dll!_aligned_realloc");
    galvan_dispatch_register(thunk_base + 0x1970ULL, shim_guest_calloc, "api-ms-win-crt-heap-l1-1-0.dll!calloc");
    galvan_dispatch_register(thunk_base + 0x1980ULL, shim_guest_aligned_malloc, "api-ms-win-crt-heap-l1-1-0.dll!_aligned_malloc");
    galvan_dispatch_register(thunk_base + 0x1988ULL, shim_guest_free, "api-ms-win-crt-heap-l1-1-0.dll!_aligned_free");
    // UTF-16 string, stdio, and memory notification shims
    galvan_dispatch_register(thunk_base + 0x3c0ULL, shim_QueryMemoryResourceNotification, "KERNEL32.dll!QueryMemoryResourceNotification");
    galvan_dispatch_register(thunk_base + 0x1870ULL, shim_wcschr, "VCRUNTIME140.dll!wcschr");
    galvan_dispatch_register(thunk_base + 0x1880ULL, shim_wcsrchr, "VCRUNTIME140.dll!wcsrchr");
    galvan_dispatch_register(thunk_base + 0x18c8ULL, shim_wcsstr, "VCRUNTIME140.dll!wcsstr");
    galvan_dispatch_register(thunk_base + 0x1c18ULL, shim_wcsicmp, "api-ms-win-crt-string-l1-1-0.dll!_wcsicmp");
    galvan_dispatch_register(thunk_base + 0x1c80ULL, shim_wcsncmp, "api-ms-win-crt-string-l1-1-0.dll!wcsncmp");
    galvan_dispatch_register(thunk_base + 0x1cd8ULL, shim_wcsncpy, "api-ms-win-crt-string-l1-1-0.dll!wcsncpy");
    galvan_dispatch_register(thunk_base + 0x1ea8ULL, shim_stdio_common_vswprintf, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vswprintf");
    // CRT pointer-returning global shims (needed by _initterm_e / _initterm)
    galvan_dispatch_register(thunk_base + 0x18f8ULL, shim_current_exception, "VCRUNTIME140.dll!__current_exception");
    galvan_dispatch_register(thunk_base + 0x1928ULL, shim_current_exception_context, "VCRUNTIME140.dll!__current_exception_context");
    galvan_dispatch_register(thunk_base + 0x1dd0ULL, shim_acrt_iob_func, "api-ms-win-crt-stdio-l1-1-0.dll!__acrt_iob_func");
    galvan_dispatch_register(thunk_base + 0x1ed0ULL, shim_p_commode, "api-ms-win-crt-stdio-l1-1-0.dll!__p__commode");
    galvan_dispatch_register(thunk_base + 0x1f50ULL, shim_sys_nerr, "api-ms-win-crt-runtime-l1-1-0.dll!__sys_nerr");
    galvan_dispatch_register(thunk_base + 0x1f58ULL, shim_sys_errlist, "api-ms-win-crt-runtime-l1-1-0.dll!__sys_errlist");
    galvan_dispatch_register(thunk_base + 0x1ff8ULL, shim_getpid, "api-ms-win-crt-runtime-l1-1-0.dll!_getpid");
    galvan_dispatch_register(thunk_base + 0x2008ULL, shim_setlocale, "api-ms-win-crt-locale-l1-1-0.dll!setlocale");
    galvan_dispatch_register(thunk_base + 0x2020ULL, shim_create_locale, "api-ms-win-crt-locale-l1-1-0.dll!_create_locale");
    galvan_dispatch_register(thunk_base + 0x2030ULL, shim_p_wenviron, "api-ms-win-crt-environment-l1-1-0.dll!__p__wenviron");
    // 64 KB-aligned VirtualAlloc + VirtualFree + narrow CRT string shims
    galvan_dispatch_register(thunk_base + 0x388ULL, shim_VirtualAlloc_64k, "KERNEL32.dll!VirtualAlloc");
    galvan_dispatch_register(thunk_base + 0x398ULL, shim_VirtualFree_64k, "KERNEL32.dll!VirtualFree");
    galvan_dispatch_register(thunk_base + 0x1868ULL, shim_strrchr, "VCRUNTIME140.dll!strrchr");
    galvan_dispatch_register(thunk_base + 0x1900ULL, shim_strstr, "VCRUNTIME140.dll!strstr");
    galvan_dispatch_register(thunk_base + 0x1930ULL, shim_strchr, "VCRUNTIME140.dll!strchr");
    // MSVC x64 RTTI & exception-data shims (v3.5)
    galvan_dispatch_register(thunk_base + 0x18e8ULL, shim_std_type_info_name, "VCRUNTIME140.dll!__std_type_info_name");
    galvan_dispatch_register(thunk_base + 0x1938ULL, shim_std_type_info_compare, "VCRUNTIME140.dll!__std_type_info_compare");
    galvan_dispatch_register(thunk_base + 0x18a8ULL, shim_std_exception_copy, "VCRUNTIME140.dll!__std_exception_copy");
    galvan_dispatch_register(thunk_base + 0x18b0ULL, shim_std_exception_destroy, "VCRUNTIME140.dll!__std_exception_destroy");
    galvan_dispatch_register(thunk_base + 0x18e0ULL, shim_RTtypeid, "VCRUNTIME140.dll!__RTtypeid");
    galvan_dispatch_register(thunk_base + 0x18d0ULL, shim_RTDynamicCast, "VCRUNTIME140.dll!__RTDynamicCast");
    // UCRT Time, Locale, Environment & Win32 TimeZone shims (v3.6)
    galvan_dispatch_register(thunk_base + 0x20b0ULL, shim_crt_gmtime64_s, "api-ms-win-crt-time-l1-1-0.dll!_gmtime64_s");
    galvan_dispatch_register(thunk_base + 0x20b8ULL, shim_crt_time64, "api-ms-win-crt-time-l1-1-0.dll!_time64");
    galvan_dispatch_register(thunk_base + 0x20c0ULL, shim_crt_mktime64, "api-ms-win-crt-time-l1-1-0.dll!_mktime64");
    galvan_dispatch_register(thunk_base + 0x20c8ULL, shim_crt_gmtime64, "api-ms-win-crt-time-l1-1-0.dll!_gmtime64");
    galvan_dispatch_register(thunk_base + 0x20d0ULL, shim_crt_strftime, "api-ms-win-crt-time-l1-1-0.dll!strftime");
    galvan_dispatch_register(thunk_base + 0x20d8ULL, shim_crt_tzset, "api-ms-win-crt-time-l1-1-0.dll!_tzset");
    galvan_dispatch_register(thunk_base + 0x20e0ULL, shim_crt_tzname, "api-ms-win-crt-time-l1-1-0.dll!__tzname");
    galvan_dispatch_register(thunk_base + 0x20e8ULL, shim_crt_timezone, "api-ms-win-crt-time-l1-1-0.dll!__timezone");
    galvan_dispatch_register(thunk_base + 0x20f0ULL, shim_crt_localtime64_s, "api-ms-win-crt-time-l1-1-0.dll!_localtime64_s");
    galvan_dispatch_register(thunk_base + 0x2008ULL, shim_crt_setlocale, "api-ms-win-crt-locale-l1-1-0.dll!setlocale");
    galvan_dispatch_register(thunk_base + 0x2010ULL, shim_ret_zero, "api-ms-win-crt-locale-l1-1-0.dll!_free_locale");
    galvan_dispatch_register(thunk_base + 0x2018ULL, shim_crt_configthreadlocale, "api-ms-win-crt-locale-l1-1-0.dll!_configthreadlocale");
    galvan_dispatch_register(thunk_base + 0x2020ULL, shim_crt_create_locale, "api-ms-win-crt-locale-l1-1-0.dll!_create_locale");
    galvan_dispatch_register(thunk_base + 0x2028ULL, shim_ret_zero, "api-ms-win-crt-locale-l1-1-0.dll!__initialize_lconv_for_unsigned_char");
    galvan_dispatch_register(thunk_base + 0x2030ULL, shim_crt_p_wenviron, "api-ms-win-crt-environment-l1-1-0.dll!__p__wenviron");
    galvan_dispatch_register(thunk_base + 0x2040ULL, shim_crt_wgetenv_s, "api-ms-win-crt-environment-l1-1-0.dll!_wgetenv_s");
    galvan_dispatch_register(thunk_base + 0x2048ULL, shim_crt_getenv_s, "api-ms-win-crt-environment-l1-1-0.dll!getenv_s");
    galvan_dispatch_register(thunk_base + 0x2050ULL, shim_ret_zero, "api-ms-win-crt-environment-l1-1-0.dll!_putenv_s");
    galvan_dispatch_register(thunk_base + 0x6d0ULL,  shim_GetDynamicTimeZoneInformation_v36, "KERNEL32.dll!GetDynamicTimeZoneInformation");
    galvan_dispatch_register(thunk_base + 0x718ULL,  shim_GetTimeZoneInformation_v36, "KERNEL32.dll!GetTimeZoneInformation");
    galvan_dispatch_register(thunk_base + 0x1ca8ULL, shim_strncmp, "api-ms-win-crt-string-l1-1-0.dll!strncmp");
    galvan_dispatch_register(thunk_base + 0x1ce0ULL, shim_strncpy, "api-ms-win-crt-string-l1-1-0.dll!strncpy");
    galvan_dispatch_register(thunk_base + 0x1ce8ULL, shim_strncat, "api-ms-win-crt-string-l1-1-0.dll!strncat");
    galvan_dispatch_register(thunk_base + 0x1cf0ULL, shim_strlen, "api-ms-win-crt-string-l1-1-0.dll!strlen");
    galvan_dispatch_register(thunk_base + 0x1d18ULL, shim_strcmp, "api-ms-win-crt-string-l1-1-0.dll!strcmp");
    // Real Win64 Time/Date shims
    galvan_dispatch_register(thunk_base + 0x278ULL, shim_QueryPerformanceFrequency, "KERNEL32.dll!QueryPerformanceFrequency");
    galvan_dispatch_register(thunk_base + 0x4c0ULL, shim_FileTimeToSystemTime, "KERNEL32.dll!FileTimeToSystemTime");
    galvan_dispatch_register(thunk_base + 0x4c8ULL, shim_SystemTimeToFileTime, "KERNEL32.dll!SystemTimeToFileTime");
    galvan_dispatch_register(thunk_base + 0x548ULL, shim_GetSystemTime, "KERNEL32.dll!GetSystemTime");
    galvan_dispatch_register(thunk_base + 0x558ULL, shim_GetLocalTime, "KERNEL32.dll!GetLocalTime");
    galvan_dispatch_register(thunk_base + 0x6d0ULL, shim_GetDynamicTimeZoneInformation, "KERNEL32.dll!GetDynamicTimeZoneInformation");
    galvan_dispatch_register(thunk_base + 0x710ULL, shim_SystemTimeToTzSpecificLocalTime, "KERNEL32.dll!SystemTimeToTzSpecificLocalTime");
    galvan_dispatch_register(thunk_base + 0x718ULL, shim_GetTimeZoneInformation, "KERNEL32.dll!GetTimeZoneInformation");
    galvan_dispatch_register(thunk_base + 0x20b0ULL, shim_gmtime64_s, "api-ms-win-crt-time-l1-1-0.dll!_gmtime64_s");
    galvan_dispatch_register(thunk_base + 0x20b8ULL, shim_time64, "api-ms-win-crt-time-l1-1-0.dll!_time64");
    galvan_dispatch_register(thunk_base + 0x20c8ULL, shim_gmtime64, "api-ms-win-crt-time-l1-1-0.dll!_gmtime64");
    galvan_dispatch_register(thunk_base + 0x20f0ULL, shim_localtime64_s, "api-ms-win-crt-time-l1-1-0.dll!_localtime64_s");
    // Character classification, real pthread sync primitives, and SHGetKnownFolderPath
    galvan_dispatch_register(thunk_base + 0x240ULL, shim_CloseHandle_sync,       "KERNEL32.dll!CloseHandle");
    galvan_dispatch_register(thunk_base + 0x280ULL, shim_SetEvent,               "KERNEL32.dll!SetEvent");
    galvan_dispatch_register(thunk_base + 0x288ULL, shim_ResetEvent,             "KERNEL32.dll!ResetEvent");
    galvan_dispatch_register(thunk_base + 0x290ULL, shim_ReleaseSemaphore,       "KERNEL32.dll!ReleaseSemaphore");
    galvan_dispatch_register(thunk_base + 0x298ULL, shim_ReleaseMutex,           "KERNEL32.dll!ReleaseMutex");
    galvan_dispatch_register(thunk_base + 0x2a0ULL, shim_WaitForSingleObject,    "KERNEL32.dll!WaitForSingleObject");
    galvan_dispatch_register(thunk_base + 0x2a8ULL, shim_CreateMutexW,           "KERNEL32.dll!CreateMutexW");
    galvan_dispatch_register(thunk_base + 0x2b0ULL, shim_CreateEventW,           "KERNEL32.dll!CreateEventW");
    galvan_dispatch_register(thunk_base + 0x2b8ULL, shim_Sleep,                  "KERNEL32.dll!Sleep");
    galvan_dispatch_register(thunk_base + 0x2c0ULL, shim_WaitForMultipleObjects, "KERNEL32.dll!WaitForMultipleObjects");
    galvan_dispatch_register(thunk_base + 0x2c8ULL, shim_CreateSemaphore,        "KERNEL32.dll!CreateSemaphoreW");
    galvan_dispatch_register(thunk_base + 0x2f0ULL, shim_SwitchToThread,         "KERNEL32.dll!SwitchToThread");
    galvan_dispatch_register(thunk_base + 0x318ULL, shim_SuspendThread,          "KERNEL32.dll!SuspendThread");
    galvan_dispatch_register(thunk_base + 0x320ULL, shim_ResumeThread,           "KERNEL32.dll!ResumeThread");
    galvan_dispatch_register(thunk_base + 0x638ULL, shim_InitCriticalSection,    "KERNEL32.dll!InitializeCriticalSectionAndSpinCount");
    galvan_dispatch_register(thunk_base + 0x750ULL, shim_InitConditionVariable,  "KERNEL32.dll!InitializeConditionVariable");
    galvan_dispatch_register(thunk_base + 0x758ULL, shim_SleepConditionVariableCS, "KERNEL32.dll!SleepConditionVariableCS");
    galvan_dispatch_register(thunk_base + 0x760ULL, shim_WakeAllConditionVariable, "KERNEL32.dll!WakeAllConditionVariable");
    galvan_dispatch_register(thunk_base + 0x7e0ULL, shim_InitCriticalSection,    "KERNEL32.dll!InitializeCriticalSectionEx");
    galvan_dispatch_register(thunk_base + 0x7f8ULL, shim_Sleep,                  "KERNEL32.dll!SleepEx");
    galvan_dispatch_register(thunk_base + 0x810ULL, shim_WaitForSingleObject,    "KERNEL32.dll!WaitForSingleObjectEx");
    galvan_dispatch_register(thunk_base + 0x878ULL, shim_WakeConditionVariable,  "KERNEL32.dll!WakeConditionVariable");
    galvan_dispatch_register(thunk_base + 0x890ULL, shim_SleepConditionVariableSRW, "KERNEL32.dll!SleepConditionVariableSRW");
    galvan_dispatch_register(thunk_base + 0x8f0ULL, shim_CreateSemaphore,        "KERNEL32.dll!CreateSemaphoreA");
    galvan_dispatch_register(thunk_base + 0x908ULL, shim_InitCriticalSection,    "KERNEL32.dll!InitializeCriticalSection");
    galvan_dispatch_register(thunk_base + 0x918ULL, shim_EnterCriticalSection,   "KERNEL32.dll!EnterCriticalSection");
    galvan_dispatch_register(thunk_base + 0x920ULL, shim_LeaveCriticalSection,   "KERNEL32.dll!LeaveCriticalSection");
    galvan_dispatch_register(thunk_base + 0x928ULL, shim_DeleteCriticalSection,  "KERNEL32.dll!DeleteCriticalSection");
    galvan_dispatch_register(thunk_base + 0x960ULL, shim_TryEnterCriticalSection,"KERNEL32.dll!TryEnterCriticalSection");
    galvan_dispatch_register(thunk_base + 0x968ULL, shim_InitSRWLock,            "KERNEL32.dll!InitializeSRWLock");
    galvan_dispatch_register(thunk_base + 0x970ULL, shim_AcquireSRWLock,         "KERNEL32.dll!AcquireSRWLockShared");
    galvan_dispatch_register(thunk_base + 0x978ULL, shim_ReleaseSRWLock,         "KERNEL32.dll!ReleaseSRWLockShared");
    galvan_dispatch_register(thunk_base + 0x980ULL, shim_AcquireSRWLock,         "KERNEL32.dll!AcquireSRWLockExclusive");
    galvan_dispatch_register(thunk_base + 0x988ULL, shim_ReleaseSRWLock,         "KERNEL32.dll!ReleaseSRWLockExclusive");
    galvan_dispatch_register(thunk_base + 0x9c0ULL, shim_TryAcquireSRWLock,      "KERNEL32.dll!TryAcquireSRWLockExclusive");
    galvan_dispatch_register(thunk_base + 0x11e8ULL, shim_WaitOnAddress,         "api-ms-win-core-synch-l1-2-0.dll!WaitOnAddress");
    galvan_dispatch_register(thunk_base + 0x11f0ULL, shim_WakeByAddressSingle,   "api-ms-win-core-synch-l1-2-0.dll!WakeByAddressSingle");
    galvan_dispatch_register(thunk_base + 0xd40ULL, shim_WaitForMultipleObjects, "USER32.dll!MsgWaitForMultipleObjects");
    galvan_dispatch_register(thunk_base + 0x1f10ULL, shim_CreateThread,          "api-ms-win-crt-runtime-l1-1-0.dll!_beginthreadex");
    galvan_dispatch_register(thunk_base + 0x10d0ULL, shim_SHGetKnownFolderPath, "SHELL32.dll!SHGetKnownFolderPath");
    galvan_dispatch_register(thunk_base + 0x1cb0ULL, shim_toupper, "api-ms-win-crt-string-l1-1-0.dll!toupper");
    galvan_dispatch_register(thunk_base + 0x1cd0ULL, shim_tolower, "api-ms-win-crt-string-l1-1-0.dll!tolower");
    galvan_dispatch_register(thunk_base + 0x1cf8ULL, shim_isalpha, "api-ms-win-crt-string-l1-1-0.dll!isalpha");
    galvan_dispatch_register(thunk_base + 0x1d00ULL, shim_isdigit, "api-ms-win-crt-string-l1-1-0.dll!isdigit");
    galvan_dispatch_register(thunk_base + 0x1d08ULL, shim_iswalpha, "api-ms-win-crt-string-l1-1-0.dll!iswalpha");
    galvan_dispatch_register(thunk_base + 0x1d10ULL, shim_isprint, "api-ms-win-crt-string-l1-1-0.dll!isprint");
    galvan_dispatch_register(thunk_base + 0x1d28ULL, shim_iswxdigit, "api-ms-win-crt-string-l1-1-0.dll!iswxdigit");
    galvan_dispatch_register(thunk_base + 0x1d50ULL, shim_iswalnum, "api-ms-win-crt-string-l1-1-0.dll!iswalnum");
    // Thread & dynamic library handle shims
    galvan_dispatch_register(thunk_base + 0x2f8ULL, shim_CreateThread, "KERNEL32.dll!CreateThread");
    galvan_dispatch_register(thunk_base + 0x378ULL, shim_GetLogicalProcessorInformationEx, "KERNEL32.dll!GetLogicalProcessorInformationEx");
    galvan_dispatch_register(thunk_base + 0x438ULL, shim_GetNumaNodeProcessorMaskEx, "KERNEL32.dll!GetNumaNodeProcessorMaskEx");
    galvan_dispatch_register(thunk_base + 0x458ULL, shim_SetProcessAffinityMask,     "KERNEL32.dll!SetProcessAffinityMask");
    galvan_dispatch_register(thunk_base + 0x460ULL, shim_SetThreadAffinityMask,      "KERNEL32.dll!SetThreadAffinityMask");
    galvan_dispatch_register(thunk_base + 0x4d8ULL, shim_GetNumaProcessorNodeEx,     "KERNEL32.dll!GetNumaProcessorNodeEx");
    galvan_dispatch_register(thunk_base + 0x560ULL, shim_SetThreadGroupAffinity,     "KERNEL32.dll!SetThreadGroupAffinity");
    galvan_dispatch_register(thunk_base + 0x598ULL, shim_GetNumaHighestNodeNumber,   "KERNEL32.dll!GetNumaHighestNodeNumber");
    galvan_dispatch_register(thunk_base + 0x5a0ULL, shim_GetNumaProcessorNode,       "KERNEL32.dll!GetNumaProcessorNode");
    galvan_dispatch_register(thunk_base + 0x5a8ULL, shim_GetNumaNodeProcessorMask,   "KERNEL32.dll!GetNumaNodeProcessorMask");
    galvan_dispatch_register(thunk_base + 0x430ULL, shim_LoadLibraryW_log, "KERNEL32.dll!LoadLibraryW");
    galvan_dispatch_register(thunk_base + 0x688ULL, shim_LoadLibraryW_log, "KERNEL32.dll!LoadLibraryExW");
    galvan_dispatch_register(thunk_base + 0x6b8ULL, shim_LoadLibraryA_log, "KERNEL32.dll!LoadLibraryA");
    galvan_dispatch_register(thunk_base + 0x880ULL, shim_LoadLibraryA_log, "KERNEL32.dll!LoadLibraryExA");
    galvan_dispatch_register(thunk_base + 0x408ULL, shim_GetProcAddress_bridge, "KERNEL32.dll!GetProcAddress");
    // WS2_32.dll!WSAStartup (ordinal 115) for libcurl / UE5 HTTP
    galvan_dispatch_register(thunk_base + 0xc0ULL,  shim_WSAStartup, "WS2_32.dll!WSAStartup");
    galvan_dispatch_register(thunk_base + 0x118ULL, shim_ws2_accept,          "WS2_32.dll!accept");
    galvan_dispatch_register(thunk_base + 0x90ULL,  shim_ws2_bind,            "WS2_32.dll!bind");
    galvan_dispatch_register(thunk_base + 0x88ULL,  shim_ws2_closesocket,     "WS2_32.dll!closesocket");
    galvan_dispatch_register(thunk_base + 0x190ULL, shim_ws2_connect,         "WS2_32.dll!connect");
    galvan_dispatch_register(thunk_base + 0x70ULL,  shim_ws2_getpeername,     "WS2_32.dll!getpeername");
    galvan_dispatch_register(thunk_base + 0x68ULL,  shim_ws2_getsockname,     "WS2_32.dll!getsockname");
    galvan_dispatch_register(thunk_base + 0x60ULL,  shim_ws2_getsockopt,      "WS2_32.dll!getsockopt");
    galvan_dispatch_register(thunk_base + 0x58ULL,  shim_ws2_htonl,           "WS2_32.dll!htonl");
    galvan_dispatch_register(thunk_base + 0x50ULL,  shim_ws2_htons,           "WS2_32.dll!htons");
    galvan_dispatch_register(thunk_base + 0x78ULL,  shim_ws2_ioctlsocket,     "WS2_32.dll!ioctlsocket");
    galvan_dispatch_register(thunk_base + 0x150ULL, shim_ws2_inet_addr,       "WS2_32.dll!inet_addr");
    galvan_dispatch_register(thunk_base + 0x48ULL,  shim_ws2_listen,          "WS2_32.dll!listen");
    galvan_dispatch_register(thunk_base + 0x40ULL,  shim_ws2_ntohl,           "WS2_32.dll!ntohl");
    galvan_dispatch_register(thunk_base + 0x98ULL,  shim_ws2_ntohs,           "WS2_32.dll!ntohs");
    galvan_dispatch_register(thunk_base + 0x100ULL, shim_ws2_recv,            "WS2_32.dll!recv");
    galvan_dispatch_register(thunk_base + 0x120ULL, shim_ws2_send,            "WS2_32.dll!send");
    galvan_dispatch_register(thunk_base + 0xa0ULL,  shim_ws2_setsockopt,      "WS2_32.dll!setsockopt");
    galvan_dispatch_register(thunk_base + 0xa8ULL,  shim_ws2_shutdown,        "WS2_32.dll!shutdown");
    galvan_dispatch_register(thunk_base + 0xb0ULL,  shim_ws2_socket,          "WS2_32.dll!socket");
    galvan_dispatch_register(thunk_base + 0xb8ULL,  shim_ws2_gethostname,     "WS2_32.dll!gethostname");
    galvan_dispatch_register(thunk_base + 0xd0ULL,  shim_ws2_WSAGetLastError, "WS2_32.dll!WSAGetLastError");
    galvan_dispatch_register(thunk_base + 0x168ULL, shim_ws2_WSASetLastError, "WS2_32.dll!WSASetLastError");
    galvan_dispatch_register(thunk_base + 0xc8ULL,  shim_ws2_WSACleanup,      "WS2_32.dll!WSACleanup");
    // MSVCP140 iostream / streambuf / Smanip shims (v2.1)
    galvan_dispatch_register(thunk_base + 0x13c0ULL, shim_basic_iostream_ctor, "MSVCP140.dll!??0?$basic_iostream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@@Z");
    galvan_dispatch_register(thunk_base + 0x13d8ULL, shim_basic_istream_ctor, "MSVCP140.dll!??0?$basic_istream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@_N@Z");
    galvan_dispatch_register(thunk_base + 0x1540ULL, shim_basic_ostream_ctor, "MSVCP140.dll!??0?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@_N@Z");
    galvan_dispatch_register(thunk_base + 0x1548ULL, shim_ret_this, "MSVCP140.dll!??0?$basic_ios@DU?$char_traits@D@std@@@std@@IEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x15b8ULL, shim_ret_this, "MSVCP140.dll!??0?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x1820ULL, shim_std_setprecision, "MSVCP140.dll!?setprecision@std@@YA?AU?$_Smanip@_J@1@_J@Z");
    // Stream operator<< / operator>> / write / read / flush / put / seek / getline return `this`
    galvan_dispatch_register(thunk_base + 0x1340ULL, shim_ret_this, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAH@Z");
    galvan_dispatch_register(thunk_base + 0x1348ULL, shim_ret_this, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAG@Z");
    galvan_dispatch_register(thunk_base + 0x1350ULL, shim_ret_this, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAF@Z");
    galvan_dispatch_register(thunk_base + 0x1380ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@F@Z");
    galvan_dispatch_register(thunk_base + 0x1388ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@J@Z");
    galvan_dispatch_register(thunk_base + 0x1390ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@G@Z");
    galvan_dispatch_register(thunk_base + 0x1398ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@PEBX@Z");
    galvan_dispatch_register(thunk_base + 0x13a0ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@N@Z");
    galvan_dispatch_register(thunk_base + 0x13a8ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_K@Z");
    galvan_dispatch_register(thunk_base + 0x13b0ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@K@Z");
    galvan_dispatch_register(thunk_base + 0x13e0ULL, shim_ret_this, "MSVCP140.dll!?seekp@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@V?$fpos@U_Mbstatet@@@2@@Z");
    galvan_dispatch_register(thunk_base + 0x13f0ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_J@Z");
    galvan_dispatch_register(thunk_base + 0x13f8ULL, shim_ret_this, "MSVCP140.dll!?read@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEAD_J@Z");
    galvan_dispatch_register(thunk_base + 0x1400ULL, shim_ret_this, "MSVCP140.dll!?write@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEBD_J@Z");
    galvan_dispatch_register(thunk_base + 0x1458ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@I@Z");
    galvan_dispatch_register(thunk_base + 0x1460ULL, shim_basic_ios_fill, "MSVCP140.dll!?fill@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBADXZ");
    galvan_dispatch_register(thunk_base + 0x14e0ULL, shim_ios_good, "MSVCP140.dll!?good@ios_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x1508ULL, shim_ret_this, "MSVCP140.dll!?flush@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@XZ");
    galvan_dispatch_register(thunk_base + 0x1510ULL, shim_ret_this, "MSVCP140.dll!?put@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@D@Z");
    galvan_dispatch_register(thunk_base + 0x1518ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@M@Z");
    galvan_dispatch_register(thunk_base + 0x1520ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@H@Z");
    galvan_dispatch_register(thunk_base + 0x1528ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAV01@AEAV01@@Z@Z");
    galvan_dispatch_register(thunk_base + 0x1550ULL, shim_basic_ios_widen, "MSVCP140.dll!?widen@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBADD@Z");
    galvan_dispatch_register(thunk_base + 0x1660ULL, shim_ret_this, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAM@Z");
    galvan_dispatch_register(thunk_base + 0x16b0ULL, shim_ios_zero, "MSVCP140.dll!??7ios_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x16c0ULL, shim_ret_this, "MSVCP140.dll!?seekg@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@V?$fpos@U_Mbstatet@@@2@@Z");
    galvan_dispatch_register(thunk_base + 0x16d8ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_N@Z");
    galvan_dispatch_register(thunk_base + 0x16e8ULL, shim_ret_this, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAVios_base@1@AEAV21@@Z@Z");
    galvan_dispatch_register(thunk_base + 0x16f0ULL, shim_ios_zero, "MSVCP140.dll!?eof@ios_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x1700ULL, shim_ret_this, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAV01@AEAV01@@Z@Z");
    galvan_dispatch_register(thunk_base + 0x1708ULL, shim_ret_this, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAVios_base@1@AEAV21@@Z@Z");
    galvan_dispatch_register(thunk_base + 0x1710ULL, shim_ret_this, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEA_K@Z");
    galvan_dispatch_register(thunk_base + 0x1718ULL, shim_ret_this, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAN@Z");
    galvan_dispatch_register(thunk_base + 0x1798ULL, shim_ios_good, "MSVCP140.dll!??Bios_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x17a0ULL, shim_ios_zero, "MSVCP140.dll!?fail@ios_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x17c8ULL, shim_ret_this, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAI@Z");
    galvan_dispatch_register(thunk_base + 0x17d0ULL, shim_ret_this, "MSVCP140.dll!?putback@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@D@Z");
    galvan_dispatch_register(thunk_base + 0x1810ULL, shim_ret_this, "MSVCP140.dll!?get@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@AEAD@Z");
    galvan_dispatch_register(thunk_base + 0x1818ULL, shim_ret_this, "MSVCP140.dll!?getline@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEAD_J@Z");
    galvan_dispatch_register(thunk_base + 0xa20ULL, shim_LoadAcceleratorsW, "USER32.dll!LoadAcceleratorsW");
    galvan_dispatch_register(thunk_base + 0xa50ULL, shim_CreateDialogParamW, "USER32.dll!CreateDialogParamW");
    galvan_dispatch_register(thunk_base + 0xa68ULL, shim_ret_one, "USER32.dll!ShowWindow");
    galvan_dispatch_register(thunk_base + 0xa70ULL, shim_ret_one, "USER32.dll!DestroyWindow");
    galvan_dispatch_register(thunk_base + 0xd20ULL, shim_ret_one, "USER32.dll!UpdateWindow");
    galvan_dispatch_register(thunk_base + 0xda8ULL, shim_CreateWindowExW, "USER32.dll!CreateWindowExW");
    galvan_dispatch_register(thunk_base + 0xe70ULL, galvan_shim_GetWindowRect, "USER32.dll!GetWindowRect");
    galvan_dispatch_register(thunk_base + 0xe78ULL, galvan_shim_GetClientRect, "USER32.dll!GetClientRect");
    galvan_dispatch_register(thunk_base + 0x1e98ULL, shim_getcwd, "api-ms-win-crt-stdio-l1-1-0.dll!_getcwd");
    galvan_dispatch_register(thunk_base + 0x510ULL, shim_GetCurrentDirectoryW, "KERNEL32.dll!GetCurrentDirectoryW");
    galvan_dispatch_register(thunk_base + 0x1598ULL, shim_streambuf_sputn, "MSVCP140.dll!?sputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAA_JPEBD_J@Z");
    galvan_dispatch_register(thunk_base + 0x1828ULL, shim_ret_this, "MSVCP140.dll!?seekg@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@_JH@Z");
    // Real File, Directory, Enumeration & Path shims (v3.1)
    galvan_dispatch_register(thunk_base + 0x1b8ULL, galvan_shim_DeleteFileW, "KERNEL32.dll!DeleteFileW");
    galvan_dispatch_register(thunk_base + 0x1c0ULL, galvan_shim_FindNextFileW, "KERNEL32.dll!FindNextFileW");
    galvan_dispatch_register(thunk_base + 0x1c8ULL, galvan_shim_FlushFileBuffers, "KERNEL32.dll!FlushFileBuffers");
    galvan_dispatch_register(thunk_base + 0x1d0ULL, galvan_shim_GetDiskFreeSpaceExW, "KERNEL32.dll!GetDiskFreeSpaceExW");
    galvan_dispatch_register(thunk_base + 0x1e0ULL, galvan_shim_GetFileAttributesExW, "KERNEL32.dll!GetFileAttributesExW");
    galvan_dispatch_register(thunk_base + 0x1f8ULL, galvan_shim_GetFullPathNameW, "KERNEL32.dll!GetFullPathNameW");
    galvan_dispatch_register(thunk_base + 0x208ULL, galvan_shim_RemoveDirectoryW, "KERNEL32.dll!RemoveDirectoryW");
    galvan_dispatch_register(thunk_base + 0x210ULL, galvan_shim_SetEndOfFile, "KERNEL32.dll!SetEndOfFile");
    galvan_dispatch_register(thunk_base + 0x220ULL, galvan_shim_SetFilePointer, "KERNEL32.dll!SetFilePointer");
    galvan_dispatch_register(thunk_base + 0x230ULL, galvan_shim_GetTempPathW, "KERNEL32.dll!GetTempPathW");
    galvan_dispatch_register(thunk_base + 0x4a8ULL, galvan_shim_MoveFileW, "KERNEL32.dll!MoveFileW");
    galvan_dispatch_register(thunk_base + 0x658ULL, galvan_shim_GetFileSize, "KERNEL32.dll!GetFileSize");
    galvan_dispatch_register(thunk_base + 0x858ULL, galvan_shim_GetTempPathA, "KERNEL32.dll!GetTempPathA");
    galvan_dispatch_register(thunk_base + 0x888ULL, galvan_shim_SetCurrentDirectoryW, "KERNEL32.dll!SetCurrentDirectoryW");
    galvan_dispatch_register(thunk_base + 0x9f0ULL, galvan_shim_FindClose, "KERNEL32.dll!FindClose");
    galvan_dispatch_register(thunk_base + 0x9f8ULL, galvan_shim_FindFirstFileW, "KERNEL32.dll!FindFirstFileW");
    // Formatted stdio_common_* & MessageBoxW/A (v3.1)
    galvan_dispatch_register(thunk_base + 0x1db8ULL, shim_stdio_common_vsnprintf_s, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsnprintf_s");
    galvan_dispatch_register(thunk_base + 0x1ea0ULL, shim_stdio_common_vsprintf, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsprintf");
    galvan_dispatch_register(thunk_base + 0x1eb0ULL, shim_stdio_common_vsprintf, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsprintf_s");
    galvan_dispatch_register(thunk_base + 0x1ec0ULL, shim_stdio_common_vswprintf, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vswprintf_s");
    galvan_dispatch_register(thunk_base + 0xac8ULL, shim_ret_one, "USER32.dll!MessageBoxA");
    galvan_dispatch_register(thunk_base + 0xce0ULL, shim_ret_one, "USER32.dll!MessageBoxW");
    // File Mapping, Overlapped I/O, and remaining ctype shims (v3.2)
    galvan_dispatch_register(thunk_base + 0x3a0ULL, galvan_shim_CreateFileMappingW, "KERNEL32.dll!CreateFileMappingW");
    galvan_dispatch_register(thunk_base + 0x3a8ULL, galvan_shim_MapViewOfFile, "KERNEL32.dll!MapViewOfFile");
    galvan_dispatch_register(thunk_base + 0x3b0ULL, galvan_shim_UnmapViewOfFile, "KERNEL32.dll!UnmapViewOfFile");
    galvan_dispatch_register(thunk_base + 0xa00ULL, galvan_shim_GetOverlappedResult, "KERNEL32.dll!GetOverlappedResult");
    galvan_dispatch_register(thunk_base + 0x1c28ULL, shim_isupper, "api-ms-win-crt-string-l1-1-0.dll!isupper");
    galvan_dispatch_register(thunk_base + 0x1c30ULL, shim_isspace, "api-ms-win-crt-string-l1-1-0.dll!isspace");
    galvan_dispatch_register(thunk_base + 0x1c38ULL, shim_isupper, "api-ms-win-crt-string-l1-1-0.dll!iswupper");
    galvan_dispatch_register(thunk_base + 0x1c40ULL, shim_isspace, "api-ms-win-crt-string-l1-1-0.dll!iswspace");
    galvan_dispatch_register(thunk_base + 0x1c48ULL, shim_isdigit, "api-ms-win-crt-string-l1-1-0.dll!iswdigit");
    galvan_dispatch_register(thunk_base + 0x1c58ULL, shim_islower, "api-ms-win-crt-string-l1-1-0.dll!iswlower");
    galvan_dispatch_register(thunk_base + 0x1c68ULL, shim_iswalnum, "api-ms-win-crt-string-l1-1-0.dll!isalnum");
    galvan_dispatch_register(thunk_base + 0x1c90ULL, shim_iswxdigit, "api-ms-win-crt-string-l1-1-0.dll!isxdigit");
    galvan_dispatch_register(thunk_base + 0x1c98ULL, shim_iscntrl, "api-ms-win-crt-string-l1-1-0.dll!iscntrl");
    // Full CRT Convert & Math shims (v3.3)
    galvan_dispatch_register(thunk_base + 0x1998ULL, shim_strtoll, "api-ms-win-crt-convert-l1-1-0.dll!strtoll");
    galvan_dispatch_register(thunk_base + 0x19a0ULL, shim_strtoull, "api-ms-win-crt-convert-l1-1-0.dll!_strtoui64");
    galvan_dispatch_register(thunk_base + 0x19a8ULL, shim_strtoll, "api-ms-win-crt-convert-l1-1-0.dll!_strtoi64");
    galvan_dispatch_register(thunk_base + 0x19b0ULL, shim_wcstoui64, "api-ms-win-crt-convert-l1-1-0.dll!_wcstoui64");
    galvan_dispatch_register(thunk_base + 0x19b8ULL, shim_wtoi64, "api-ms-win-crt-convert-l1-1-0.dll!_wtoi64");
    galvan_dispatch_register(thunk_base + 0x19c0ULL, shim_wcstod, "api-ms-win-crt-convert-l1-1-0.dll!wcstod");
    galvan_dispatch_register(thunk_base + 0x19c8ULL, shim_strtoul, "api-ms-win-crt-convert-l1-1-0.dll!strtoul");
    galvan_dispatch_register(thunk_base + 0x19d0ULL, shim_wtoi, "api-ms-win-crt-convert-l1-1-0.dll!_wtoi");
    galvan_dispatch_register(thunk_base + 0x19d8ULL, shim_strtod, "api-ms-win-crt-convert-l1-1-0.dll!strtod");
    galvan_dispatch_register(thunk_base + 0x19e0ULL, shim_strtol, "api-ms-win-crt-convert-l1-1-0.dll!_strtol_l");
    galvan_dispatch_register(thunk_base + 0x19e8ULL, shim_strtod, "api-ms-win-crt-convert-l1-1-0.dll!_strtod_l");
    galvan_dispatch_register(thunk_base + 0x19f0ULL, shim_mbstowcs, "api-ms-win-crt-convert-l1-1-0.dll!mbstowcs");
    galvan_dispatch_register(thunk_base + 0x19f8ULL, shim_strtof_l, "api-ms-win-crt-convert-l1-1-0.dll!_strtof_l");
    galvan_dispatch_register(thunk_base + 0x1a00ULL, shim_atof, "api-ms-win-crt-convert-l1-1-0.dll!atof");
    galvan_dispatch_register(thunk_base + 0x1a08ULL, shim_wcstoi64, "api-ms-win-crt-convert-l1-1-0.dll!_wcstoi64");
    galvan_dispatch_register(thunk_base + 0x1a10ULL, shim_wcstol, "api-ms-win-crt-convert-l1-1-0.dll!wcstol");
    galvan_dispatch_register(thunk_base + 0x1a18ULL, shim_wcstoul, "api-ms-win-crt-convert-l1-1-0.dll!wcstoul");
    galvan_dispatch_register(thunk_base + 0x1a20ULL, shim_wtof, "api-ms-win-crt-convert-l1-1-0.dll!_wtof");
    galvan_dispatch_register(thunk_base + 0x1a28ULL, shim_atoi, "api-ms-win-crt-convert-l1-1-0.dll!atoi");
    galvan_dispatch_register(thunk_base + 0x1a30ULL, shim_strtol, "api-ms-win-crt-convert-l1-1-0.dll!strtol");
    galvan_dispatch_register(thunk_base + 0x1a38ULL, shim_wcstombs, "api-ms-win-crt-convert-l1-1-0.dll!wcstombs");
    galvan_dispatch_register(thunk_base + 0x1a40ULL, shim_m_sin, "api-ms-win-crt-math-l1-1-0.dll!sin");
    galvan_dispatch_register(thunk_base + 0x1a48ULL, shim_m_sinf, "api-ms-win-crt-math-l1-1-0.dll!sinf");
    galvan_dispatch_register(thunk_base + 0x1a58ULL, shim_m_logf, "api-ms-win-crt-math-l1-1-0.dll!logf");
    galvan_dispatch_register(thunk_base + 0x1a60ULL, shim_m_fabs, "api-ms-win-crt-math-l1-1-0.dll!fabs");
    galvan_dispatch_register(thunk_base + 0x1a68ULL, shim_m_exp2f, "api-ms-win-crt-math-l1-1-0.dll!exp2f");
    galvan_dispatch_register(thunk_base + 0x1a70ULL, shim_m_powf, "api-ms-win-crt-math-l1-1-0.dll!powf");
    galvan_dispatch_register(thunk_base + 0x1a78ULL, shim_m_copysign, "api-ms-win-crt-math-l1-1-0.dll!copysign");
    galvan_dispatch_register(thunk_base + 0x1a80ULL, shim_m_cos, "api-ms-win-crt-math-l1-1-0.dll!cos");
    galvan_dispatch_register(thunk_base + 0x1a88ULL, shim_m_asinf, "api-ms-win-crt-math-l1-1-0.dll!asinf");
    galvan_dispatch_register(thunk_base + 0x1a90ULL, shim_m_asin, "api-ms-win-crt-math-l1-1-0.dll!asin");
    galvan_dispatch_register(thunk_base + 0x1a98ULL, shim_m_fdsign, "api-ms-win-crt-math-l1-1-0.dll!_fdsign");
    galvan_dispatch_register(thunk_base + 0x1aa0ULL, shim_m_cosf, "api-ms-win-crt-math-l1-1-0.dll!cosf");
    galvan_dispatch_register(thunk_base + 0x1aa8ULL, shim_m_truncf, "api-ms-win-crt-math-l1-1-0.dll!truncf");
    galvan_dispatch_register(thunk_base + 0x1ab8ULL, shim_m_atan2, "api-ms-win-crt-math-l1-1-0.dll!atan2");
    galvan_dispatch_register(thunk_base + 0x1ac0ULL, shim_m_fmod, "api-ms-win-crt-math-l1-1-0.dll!fmod");
    galvan_dispatch_register(thunk_base + 0x1ac8ULL, shim_m_acosf, "api-ms-win-crt-math-l1-1-0.dll!acosf");
    galvan_dispatch_register(thunk_base + 0x1ad0ULL, shim_m_acos, "api-ms-win-crt-math-l1-1-0.dll!acos");
    galvan_dispatch_register(thunk_base + 0x1ad8ULL, shim_m_finite, "api-ms-win-crt-math-l1-1-0.dll!_finite");
    galvan_dispatch_register(thunk_base + 0x1ae0ULL, shim_m_dclass, "api-ms-win-crt-math-l1-1-0.dll!_dclass");
    galvan_dispatch_register(thunk_base + 0x1ae8ULL, shim_m_fdclass, "api-ms-win-crt-math-l1-1-0.dll!_fdclass");
    galvan_dispatch_register(thunk_base + 0x1af0ULL, shim_m_frexp, "api-ms-win-crt-math-l1-1-0.dll!frexp");
    galvan_dispatch_register(thunk_base + 0x1af8ULL, shim_m_expf, "api-ms-win-crt-math-l1-1-0.dll!expf");
    galvan_dispatch_register(thunk_base + 0x1b00ULL, shim_m_fmodf, "api-ms-win-crt-math-l1-1-0.dll!fmodf");
    galvan_dispatch_register(thunk_base + 0x1b08ULL, shim_m_dtest, "api-ms-win-crt-math-l1-1-0.dll!_dtest");
    galvan_dispatch_register(thunk_base + 0x1b10ULL, shim_m_dsign, "api-ms-win-crt-math-l1-1-0.dll!_dsign");
    galvan_dispatch_register(thunk_base + 0x1b18ULL, shim_m_floor, "api-ms-win-crt-math-l1-1-0.dll!floor");
    galvan_dispatch_register(thunk_base + 0x1b20ULL, shim_m_ceil, "api-ms-win-crt-math-l1-1-0.dll!ceil");
    galvan_dispatch_register(thunk_base + 0x1b28ULL, shim_m_modf, "api-ms-win-crt-math-l1-1-0.dll!modf");
    galvan_dispatch_register(thunk_base + 0x1b30ULL, shim_m_isnan, "api-ms-win-crt-math-l1-1-0.dll!_isnan");
    galvan_dispatch_register(thunk_base + 0x1b38ULL, shim_m_modff, "api-ms-win-crt-math-l1-1-0.dll!modff");
    galvan_dispatch_register(thunk_base + 0x1b40ULL, shim_m_logbf, "api-ms-win-crt-math-l1-1-0.dll!logbf");
    galvan_dispatch_register(thunk_base + 0x1b48ULL, shim_m_pow, "api-ms-win-crt-math-l1-1-0.dll!pow");
    galvan_dispatch_register(thunk_base + 0x1b50ULL, shim_m_tanf, "api-ms-win-crt-math-l1-1-0.dll!tanf");
    galvan_dispatch_register(thunk_base + 0x1b58ULL, shim_m_log, "api-ms-win-crt-math-l1-1-0.dll!log");
    galvan_dispatch_register(thunk_base + 0x1b60ULL, shim_m_trunc, "api-ms-win-crt-math-l1-1-0.dll!trunc");
    galvan_dispatch_register(thunk_base + 0x1b68ULL, shim_m_tanhf, "api-ms-win-crt-math-l1-1-0.dll!tanhf");
    galvan_dispatch_register(thunk_base + 0x1b70ULL, shim_m_tan, "api-ms-win-crt-math-l1-1-0.dll!tan");
    galvan_dispatch_register(thunk_base + 0x1b78ULL, shim_m_lroundf, "api-ms-win-crt-math-l1-1-0.dll!lroundf");
    galvan_dispatch_register(thunk_base + 0x1b80ULL, shim_m_round, "api-ms-win-crt-math-l1-1-0.dll!round");
    galvan_dispatch_register(thunk_base + 0x1b88ULL, shim_m_exp, "api-ms-win-crt-math-l1-1-0.dll!exp");
    galvan_dispatch_register(thunk_base + 0x1b90ULL, shim_m_copysignf, "api-ms-win-crt-math-l1-1-0.dll!copysignf");
    galvan_dispatch_register(thunk_base + 0x1b98ULL, shim_m_sqrtf, "api-ms-win-crt-math-l1-1-0.dll!sqrtf");
    galvan_dispatch_register(thunk_base + 0x1ba0ULL, shim_m_sqrt, "api-ms-win-crt-math-l1-1-0.dll!sqrt");
    galvan_dispatch_register(thunk_base + 0x1ba8ULL, shim_m_floorf, "api-ms-win-crt-math-l1-1-0.dll!floorf");
    galvan_dispatch_register(thunk_base + 0x1bb0ULL, shim_m_ceilf, "api-ms-win-crt-math-l1-1-0.dll!ceilf");
    galvan_dispatch_register(thunk_base + 0x1bb8ULL, shim_m_roundf, "api-ms-win-crt-math-l1-1-0.dll!roundf");
    galvan_dispatch_register(thunk_base + 0x1bc0ULL, shim_m_log2, "api-ms-win-crt-math-l1-1-0.dll!log2");
    galvan_dispatch_register(thunk_base + 0x1bc8ULL, shim_m_exp2, "api-ms-win-crt-math-l1-1-0.dll!exp2");
    galvan_dispatch_register(thunk_base + 0x1bd0ULL, shim_m_log10f, "api-ms-win-crt-math-l1-1-0.dll!log10f");
    galvan_dispatch_register(thunk_base + 0x1bd8ULL, shim_m_ldexp, "api-ms-win-crt-math-l1-1-0.dll!ldexp");
    galvan_dispatch_register(thunk_base + 0x1be0ULL, shim_m_log10, "api-ms-win-crt-math-l1-1-0.dll!log10");
    galvan_dispatch_register(thunk_base + 0x1be8ULL, shim_m_nextafterf, "api-ms-win-crt-math-l1-1-0.dll!nextafterf");
    galvan_dispatch_register(thunk_base + 0x1bf0ULL, shim_m_atan, "api-ms-win-crt-math-l1-1-0.dll!atan");
    galvan_dispatch_register(thunk_base + 0x1bf8ULL, shim_m_sinhf, "api-ms-win-crt-math-l1-1-0.dll!sinhf");
    galvan_dispatch_register(thunk_base + 0x1c00ULL, shim_m_atanf, "api-ms-win-crt-math-l1-1-0.dll!atanf");
    galvan_dispatch_register(thunk_base + 0x1c08ULL, shim_m_log2f, "api-ms-win-crt-math-l1-1-0.dll!log2f");
    galvan_dispatch_register(thunk_base + 0x1c10ULL, shim_m_atan2f, "api-ms-win-crt-math-l1-1-0.dll!atan2f");
    // v3.9 dynamic GetProcAddress thunks (dbghelp!ImageNtHeader, wintrust!WinVerifyTrust)
    galvan_dispatch_register(thunk_base + 0x3900ULL, shim_ImageNtHeader, "dbghelp.dll!ImageNtHeader");
    galvan_dispatch_register(thunk_base + 0x3908ULL, shim_WinVerifyTrust, "wintrust.dll!WinVerifyTrust");
    // v3.10 ONNX Runtime C API stubs (NNERuntimeORT)
    galvan_dispatch_register(thunk_base + 0x3910ULL, shim_OrtGetApiBase, "onnxruntime.dll!OrtGetApiBase");
    galvan_dispatch_register(thunk_base + 0x3918ULL, shim_OrtAppendEP, "onnxruntime.dll!OrtSessionOptionsAppendExecutionProvider");
    galvan_dispatch_register(thunk_base + 0x3920ULL, shim_OrtApiBase_GetApi, "onnxruntime.dll!OrtApiBase::GetApi");
    galvan_dispatch_register(thunk_base + 0x3928ULL, shim_OrtApiBase_GetVersionString, "onnxruntime.dll!OrtApiBase::GetVersionString");
    galvan_dispatch_register(thunk_base + 0x3930ULL, shim_OrtApi_GenericStub, "onnxruntime.dll!OrtApi::GenericStub");
    galvan_dispatch_register(thunk_base + 0x3938ULL, shim_OrtApi_CreateEnv, "onnxruntime.dll!OrtApi::CreateEnv");
    galvan_dispatch_register(thunk_base + 0x3940ULL, shim_OrtApi_GetErrorMessage, "onnxruntime.dll!OrtApi::GetErrorMessage");
    galvan_dispatch_register(thunk_base + 0x3948ULL, shim_OrtApi_CreateEnvCustom, "onnxruntime.dll!OrtApi::CreateEnvWithCustomLogger");
    galvan_dispatch_register(thunk_base + 0x3950ULL, shim_ret_e_fail, "delayload!OrdinalStub_E_FAIL");
    // v3.17 live XInput shims wired to Android touchscreen gamepad
    galvan_dispatch_register(thunk_base + 0x3958ULL, shim_XInputGetState, "xinput1_4.dll!XInputGetState");
    galvan_dispatch_register(thunk_base + 0x3960ULL, shim_XInputSetState, "xinput1_4.dll!XInputSetState");
    galvan_dispatch_register(thunk_base + 0x3968ULL, shim_XInputGetCapabilities, "xinput1_4.dll!XInputGetCapabilities");
    galvan_dispatch_register(thunk_base + 0x3970ULL, shim_XInputEnable, "xinput1_4.dll!XInputEnable");
    galvan_dispatch_register(thunk_base + 0x3978ULL, shim_XInputGetBatteryInformation, "xinput1_4.dll!XInputGetBatteryInformation");
    galvan_dispatch_register(thunk_base + 0x3980ULL, shim_XInputNotConnected, "xinput1_4.dll!XInputGetKeystroke");
    // v3.9 USER32 window registration, monitor & window-property shims (fixes Window Registration Failed!)
    galvan_dispatch_register(thunk_base + 0xdc0ULL, galvan_shim_RegisterClassExW, "USER32.dll!RegisterClassW");
    galvan_dispatch_register(thunk_base + 0xdb8ULL, shim_user32_ret_true, "USER32.dll!UnregisterClassW");
    galvan_dispatch_register(thunk_base + 0xc00ULL, shim_user32_ret_true_if_hwnd, "USER32.dll!IsWindow");
    galvan_dispatch_register(thunk_base + 0xa58ULL, shim_user32_ret_true_if_hwnd, "USER32.dll!IsWindowVisible");
    galvan_dispatch_register(thunk_base + 0xb98ULL, shim_user32_ret_true_if_hwnd, "USER32.dll!IsWindowEnabled");
    galvan_dispatch_register(thunk_base + 0xa60ULL, shim_SetWindowPos_rec, "USER32.dll!SetWindowPos");
    galvan_dispatch_register(thunk_base + 0xda0ULL, shim_MoveWindow_rec, "USER32.dll!MoveWindow");
    galvan_dispatch_register(thunk_base + 0xd20ULL, shim_user32_ret_true, "USER32.dll!UpdateWindow");
    galvan_dispatch_register(thunk_base + 0xce8ULL, shim_user32_ret_true, "USER32.dll!AdjustWindowRectEx");
    galvan_dispatch_register(thunk_base + 0xb00ULL, shim_user32_ret_desktop, "USER32.dll!GetDesktopWindow");
    galvan_dispatch_register(thunk_base + 0xbc0ULL, shim_user32_ret_hwnd, "USER32.dll!GetActiveWindow");
    galvan_dispatch_register(thunk_base + 0xbb8ULL, shim_user32_ret_hwnd, "USER32.dll!GetFocus");
    galvan_dispatch_register(thunk_base + 0xe08ULL, shim_user32_ret_hmonitor, "USER32.dll!MonitorFromWindow");
    galvan_dispatch_register(thunk_base + 0xb28ULL, shim_user32_ret_hmonitor, "USER32.dll!MonitorFromPoint");
    galvan_dispatch_register(thunk_base + 0xc48ULL, shim_user32_ret_hmonitor, "USER32.dll!MonitorFromRect");
    galvan_dispatch_register(thunk_base + 0xe00ULL, shim_user32_GetMonitorInfoW, "USER32.dll!GetMonitorInfoW");
    galvan_dispatch_register(thunk_base + 0xc40ULL, shim_user32_GetWindowInfo, "USER32.dll!GetWindowInfo");
    galvan_dispatch_register(thunk_base + 0xe40ULL, shim_user32_GetWindowLongPtrW, "USER32.dll!GetWindowLongPtrW");
    galvan_dispatch_register(thunk_base + 0xe38ULL, shim_user32_SetWindowLongPtrW, "USER32.dll!SetWindowLongPtrW");
    galvan_dispatch_register(thunk_base + 0xe50ULL, shim_user32_GetWindowLongPtrW, "USER32.dll!GetWindowLongW");
    galvan_dispatch_register(thunk_base + 0xe48ULL, shim_user32_SetWindowLongPtrW, "USER32.dll!SetWindowLongW");
    galvan_dispatch_register(thunk_base + 0xcd0ULL, galvan_shim_GetCursorPos, "USER32.dll!GetCursorPos");
    galvan_dispatch_register(thunk_base + 0xb58ULL, galvan_shim_SetCursorPos, "USER32.dll!SetCursorPos");
    galvan_dispatch_register(thunk_base + 0xe68ULL, galvan_shim_ScreenToClient, "USER32.dll!ScreenToClient");
    galvan_dispatch_register(thunk_base + 0xcc0ULL, galvan_shim_ClientToScreen, "USER32.dll!ClientToScreen");
    galvan_dispatch_register(thunk_base + 0xd78ULL, galvan_shim_GetKeyState, "USER32.dll!GetKeyState");
    galvan_dispatch_register(thunk_base + 0xcb0ULL, galvan_shim_WindowFromPoint, "USER32.dll!WindowFromPoint");
    galvan_dispatch_register(thunk_base + 0xef8ULL, shim_gdi_CreateRectRgn, "GDI32.dll!CreateRectRgn");
    galvan_dispatch_register(thunk_base + 0xf68ULL, shim_gdi_CreateRectRgn, "GDI32.dll!CreateRoundRectRgn");
    galvan_dispatch_register(thunk_base + 0xf50ULL, shim_gdi_PtInRegion, "GDI32.dll!PtInRegion");
    galvan_dispatch_register(thunk_base + 0xf08ULL, shim_gdi_DeleteObject, "GDI32.dll!DeleteObject");
    galvan_dispatch_register(thunk_base + 0xc98ULL, shim_user32_PtInRect, "USER32.dll!PtInRect");
    galvan_dispatch_register(thunk_base + 0xcd8ULL, shim_user32_ShowCursor, "USER32.dll!ShowCursor");
    galvan_dispatch_register(thunk_base + 0xc28ULL, shim_user32_RegisterRawInputDevices, "USER32.dll!RegisterRawInputDevices");
    galvan_dispatch_register(thunk_base + 0xc38ULL, shim_user32_GetRawInputData, "USER32.dll!GetRawInputData");
    galvan_dispatch_register(thunk_base + 0xdf0ULL, shim_user32_MapVirtualKeyW, "USER32.dll!MapVirtualKeyW");
    galvan_dispatch_register(thunk_base + 0xd50ULL, galvan_shim_SetCapture, "USER32.dll!SetCapture");
    galvan_dispatch_register(thunk_base + 0xd58ULL, galvan_shim_GetCapture, "USER32.dll!GetCapture");
    galvan_dispatch_register(thunk_base + 0xd48ULL, galvan_shim_ReleaseCapture, "USER32.dll!ReleaseCapture");
    galvan_dispatch_register(thunk_base + 0xe28ULL, shim_user32_GetWindowThreadProcessId, "USER32.dll!GetWindowThreadProcessId");
    galvan_dispatch_register(thunk_base + 0xd18ULL, shim_user32_ret_hdc, "USER32.dll!GetDC");
    galvan_dispatch_register(thunk_base + 0xd10ULL, shim_user32_ret_hdc, "USER32.dll!GetDCEx");
    galvan_dispatch_register(thunk_base + 0xd08ULL, shim_user32_ret_true, "USER32.dll!ReleaseDC");
    // v6.8: Safe CoCreateInstance + v11.2.0: Safe PropVariantClear
    galvan_dispatch_register(thunk_base + 0x1128ULL, shim_CoCreateInstance_safe, "ole32.dll!CoCreateInstance");
    galvan_dispatch_register(thunk_base + 0x1150ULL, shim_PropVariantClear_safe, "ole32.dll!PropVariantClear");
    // v6.8: Real XAudio2 COM vtable -> Android AAudio low-latency stereo PCM bridge
    galvan_register_xaudio2_shims(thunk_base);
}


/* MSVCP140.dll data export objects (v2.2) */
static uint8_t g_fake_cerr[512] __attribute__((aligned(4096)));
static uint64_t g_fake_raise_handler __attribute__((aligned(4096))) = 0;

void galvan_patch_data_imports(GalvanPeImage *img, uint64_t thunk_base) {
    if (!img || !img->mapped_base || img->import_rva == 0) return;
    *(uint64_t *)(g_fake_cerr + 0x00) = (uint64_t)(uintptr_t)g_ostream_vbtable;

    uint64_t cerr_thunk = thunk_base + 0x1420ULL;
    uint64_t raise_thunk = thunk_base + 0x1610ULL;
    uint32_t cur = img->import_rva;
    while (cur + 20 <= img->size_of_image) {
        uint32_t oft_rva = *(uint32_t *)(img->mapped_base + cur);
        uint32_t name_rva = *(uint32_t *)(img->mapped_base + cur + 12);
        uint32_t ft_rva = *(uint32_t *)(img->mapped_base + cur + 16);
        if (oft_rva == 0 && name_rva == 0 && ft_rva == 0) break;
        uint32_t slot_off = 0;
        while (ft_rva + slot_off + 8 <= img->size_of_image) {
            uint64_t *slot = (uint64_t *)(img->mapped_base + ft_rva + slot_off);
            if (*slot == 0) break;
            if (*slot == cerr_thunk) {
                *slot = (uint64_t)(uintptr_t)g_fake_cerr;
            } else if (*slot == raise_thunk) {
                *slot = (uint64_t)(uintptr_t)&g_fake_raise_handler;
            }
            slot_off += 8;
        }
        cur += 20;
    }
}
