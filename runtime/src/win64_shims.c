#include "win64_shims.h"
#include "galvan_profile.h"
#include "dispatch.h"
#include "teb.h"
#include <dlfcn.h>
#include <pthread.h>
#include <stdio.h>
#include <string.h>
#include <strings.h>
#include <sys/mman.h>
#include <time.h>

static pthread_mutex_t    g_input_lock = PTHREAD_MUTEX_INITIALIZER;
static GalvanGamepadState g_gamepad    = {0};
static void              *g_anw        = NULL;
static int                g_surf_w     = 0;
static int                g_surf_h     = 0;
static void              *g_android_vk = NULL;

/* All 38 statically imported DLLs verified from Galvan-Win64-Shipping.exe */
static const char *g_known_dlls[GALVAN_IMPORT_DLL_COUNT] = {
    "dxgi.dll", "DSOUND.dll", "WS2_32.dll", "WINMM.dll", "KERNEL32.dll",
    "USER32.dll", "GDI32.dll", "ADVAPI32.dll", "SHELL32.dll", "ole32.dll",
    "OLEAUT32.dll", "IPHLPAPI.DLL", "SETUPAPI.dll", "api-ms-win-core-synch-l1-2-0.dll",
    "dwmapi.dll", "IMM32.dll", "UIAutomationCore.DLL", "CRYPT32.dll", "WINHTTP.dll",
    "OPENGL32.dll", "MSVCP140.dll", "bcrypt.dll", "UxTheme.dll", "VCRUNTIME140.dll",
    "VCRUNTIME140_1.dll", "api-ms-win-crt-heap-l1-1-0.dll", "api-ms-win-crt-convert-l1-1-0.dll",
    "api-ms-win-crt-math-l1-1-0.dll", "api-ms-win-crt-string-l1-1-0.dll", "api-ms-win-crt-stdio-l1-1-0.dll",
    "api-ms-win-crt-utility-l1-1-0.dll", "api-ms-win-crt-runtime-l1-1-0.dll", "api-ms-win-crt-locale-l1-1-0.dll",
    "api-ms-win-crt-environment-l1-1-0.dll", "api-ms-win-crt-conio-l1-1-0.dll", "api-ms-win-crt-filesystem-l1-1-0.dll",
    "api-ms-win-crt-time-l1-1-0.dll", "api-ms-win-crt-multibyte-l1-1-0.dll"
};

void *galvan_win_virtual_alloc(void *addr, size_t size, uint32_t alloc_type, uint32_t protect) {
    (void)alloc_type;
    if (size == 0) size = 4096;
    int prot = PROT_READ | PROT_WRITE;
    if (protect == 0x01) prot = PROT_NONE;
    void *p = mmap(addr, size, prot, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    return (p == MAP_FAILED) ? NULL : p;
}

int galvan_win_virtual_free(void *addr, size_t size, uint32_t free_type) {
    (void)free_type;
    if (!addr) return 0;
    if (size == 0) size = 4096;
    return munmap(addr, size) == 0 ? 1 : 0;
}

uint64_t galvan_win_qpc(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 10000000ULL + (uint64_t)ts.tv_nsec / 100ULL;
}

uint64_t galvan_win_qpf(void) { return 10000000ULL; }

void galvan_input_set_state(const GalvanGamepadState *state) {
    if (!state) return;
    pthread_mutex_lock(&g_input_lock);
    g_gamepad = *state;
    pthread_mutex_unlock(&g_input_lock);
}

void galvan_input_get_state(GalvanGamepadState *out_state) {
    if (!out_state) return;
    pthread_mutex_lock(&g_input_lock);
    *out_state = g_gamepad;
    pthread_mutex_unlock(&g_input_lock);
}

static volatile int g_input_mode = GALVAN_INPUT_KBM;
void galvan_input_set_mode(int mode) { g_input_mode = (mode < 0 || mode > 2) ? GALVAN_INPUT_KBM : mode; }
int  galvan_input_get_mode(void) { return g_input_mode; }

void galvan_vulkan_set_native_window(void *anw, int width, int height) {
    g_anw = anw;
    g_surf_w = width;
    g_surf_h = height;
}

/* v6.6: the size/position UE5 gave its window. UE draws only this many pixels, so
 * the swapchain, the cursor and every touch must use the same numbers. */
static volatile int g_wnd_x = 0, g_wnd_y = 0, g_wnd_w = 0, g_wnd_h = 0;
int galvan_vulkan_get_surface_dims(int *out_w, int *out_h);
void galvan_window_set(int x, int y, int w, int h, int has_pos, int has_size) {
    if (has_size) {
        if (w < 320 || h < 180 || w > 8192 || h > 8192) return; /* hidden helper windows */
        g_wnd_w = w; g_wnd_h = h;
    }
    if (has_pos && x > -4096 && x < 8192 && y > -4096 && y < 8192 && g_wnd_w > 0) { g_wnd_x = x; g_wnd_y = y; }
}
void galvan_window_origin(int *x, int *y) { *x = g_wnd_x; *y = g_wnd_y; }
void galvan_client_dims(int *w, int *h) {
    if (g_wnd_w > 0 && g_wnd_h > 0) { *w = g_wnd_w; *h = g_wnd_h; return; }
    int sw = 0, sh = 0;
    galvan_vulkan_get_surface_dims(&sw, &sh);
    *w = sw > 0 ? sw : 1280; *h = sh > 0 ? sh : 720;
}

int galvan_vulkan_get_surface_dims(int *out_w, int *out_h) {
    if (out_w) *out_w = g_surf_w;
    if (out_h) *out_h = g_surf_h;
    return g_anw != NULL ? 1 : 0;
}

void *galvan_vulkan_get_native_window(void) {
    return g_anw;
}

/* Dynamic DLL resolver: bridges UE5 -vulkan straight to Android native libvulkan.so */
void *galvan_win_load_library_a(const char *dll_name) {
    if (!dll_name) return NULL;
    if (strcasecmp(dll_name, "vulkan-1.dll") == 0) {
        if (!g_android_vk) g_android_vk = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
        return g_android_vk ? g_android_vk : (void *)0xDEAD0001ULL;
    }
    if (strcasecmp(dll_name, "d3d12.dll") == 0 || strcasecmp(dll_name, "d3d12core.dll") == 0) {
        return NULL; /* Force UE 5.6 RHI to select Vulkan (-vulkan) natively on Android */
    }
    for (unsigned i = 0; i < GALVAN_IMPORT_DLL_COUNT; i++) {
        if (strcasecmp(dll_name, g_known_dlls[i]) == 0) {
            return (void *)(uintptr_t)(0x7F000000ULL + (i + 1) * 0x1000ULL);
        }
    }
    return NULL;
}

static void shim_QueryPerformanceCounter(GalvanCpuContext *ctx) {
    uint64_t *out = (uint64_t *)(uintptr_t)ctx->rcx;
    if (out) *out = galvan_win_qpc();
    ctx->rax = 1;
}

static void shim_QueryPerformanceFrequency(GalvanCpuContext *ctx) {
    uint64_t *out = (uint64_t *)(uintptr_t)ctx->rcx;
    if (out) *out = galvan_win_qpf();
    ctx->rax = 1;
}

static void shim_TlsAlloc(GalvanCpuContext *ctx) { ctx->rax = galvan_tls_alloc(); }
static void shim_TlsFree(GalvanCpuContext *ctx)  { ctx->rax = galvan_tls_free((uint32_t)ctx->rcx); }
static void shim_TlsGetValue(GalvanCpuContext *ctx) { ctx->rax = (uint64_t)(uintptr_t)galvan_tls_get((uint32_t)ctx->rcx); }
static void shim_TlsSetValue(GalvanCpuContext *ctx) { ctx->rax = galvan_tls_set((uint32_t)ctx->rcx, (void *)(uintptr_t)ctx->rdx); }

static void shim_GetCurrentThreadId(GalvanCpuContext *ctx) {
    GalvanTeb *t = galvan_teb_current();
    ctx->rax = t ? t->thread_id : 1;
}

static void shim_LoadLibraryA(GalvanCpuContext *ctx) {
    const char *name = (const char *)(uintptr_t)ctx->rcx;
    ctx->rax = (uint64_t)(uintptr_t)galvan_win_load_library_a(name);
}

void galvan_register_core_shims(uint64_t thunk_base) {
    galvan_dispatch_register(thunk_base + 0x00, shim_QueryPerformanceCounter, "KERNEL32!QueryPerformanceCounter");
    galvan_dispatch_register(thunk_base + 0x08, shim_QueryPerformanceFrequency, "KERNEL32!QueryPerformanceFrequency");
    galvan_dispatch_register(thunk_base + 0x10, shim_TlsAlloc, "KERNEL32!TlsAlloc");
    galvan_dispatch_register(thunk_base + 0x18, shim_TlsFree, "KERNEL32!TlsFree");
    galvan_dispatch_register(thunk_base + 0x20, shim_TlsGetValue, "KERNEL32!TlsGetValue");
    galvan_dispatch_register(thunk_base + 0x28, shim_TlsSetValue, "KERNEL32!TlsSetValue");
    galvan_dispatch_register(thunk_base + 0x30, shim_GetCurrentThreadId, "KERNEL32!GetCurrentThreadId");
    galvan_dispatch_register(thunk_base + 0x38, shim_LoadLibraryA, "KERNEL32!LoadLibraryA");
}
