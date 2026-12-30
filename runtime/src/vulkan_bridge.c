#include "vulkan_bridge.h"
#include "vk_framegen_gsr.h"
#include "dispatch.h"
#include "x64_jit.h"
#include "win64_shims.h"
#include "vulkan_renderer.h"

#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>
#include <dlfcn.h>
#include <link.h>
#include <elf.h>
#include <sched.h>

#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>
#include <vulkan/vulkan_android.h>
#include <android/log.h>
#include <android/native_window.h>
#ifdef __ANDROID__
#include <adrenotools/driver.h>
#include <adrenotools/priv.h>
#endif
#include <time.h>
#include <setjmp.h>
__thread volatile int g_vk_pso_in_call = 0;
__thread sigjmp_buf g_vk_pso_jmp;
static VkPipeline g_vk_fallback_gfx_pipe = VK_NULL_HANDLE;
static VkPipeline g_vk_fallback_comp_pipe = VK_NULL_HANDLE;
void galvan_window_set(int x, int y, int w, int h, int has_pos, int has_size);
void galvan_window_origin(int *x, int *y);
void galvan_client_dims(int *w, int *h);

#define VKLOG(...) __android_log_print(ANDROID_LOG_INFO, "GalvanVkBridge", __VA_ARGS__)

typedef void (*GalvanVkHandlerFn)(GalvanCpuContext *);
typedef uint64_t (*VkGeneric12Fn)(
    uint64_t, uint64_t, uint64_t, uint64_t,
    uint64_t, uint64_t, uint64_t, uint64_t,
    uint64_t, uint64_t, uint64_t, uint64_t);

typedef struct {
    char       name[96];
    void      *host_fn;
    uint64_t   thunk_addr;
} VkThunkSlot;

static pthread_mutex_t g_vk_lock = PTHREAD_MUTEX_INITIALIZER;
static void           *g_libvulkan = NULL;
static PFN_vkGetInstanceProcAddr g_host_gipa = NULL;
static PFN_vkGetDeviceProcAddr   g_host_gdpa = NULL;
static int                       g_vk_using_custom_driver = 0;

/* v12.1.0: Full host Vulkan dispatch table so libadrenotools Turnip libvulkan handles NEVER mix with system libvulkan.so! */
typedef struct {
    PFN_vkEnumerateInstanceExtensionProperties EnumerateInstanceExtensionProperties;
    PFN_vkEnumerateDeviceExtensionProperties   EnumerateDeviceExtensionProperties;
    PFN_vkCreateInstance                       CreateInstance;
    PFN_vkDestroyInstance                      DestroyInstance;
    PFN_vkCreateDevice                         CreateDevice;
    PFN_vkGetPhysicalDeviceProperties          GetPhysicalDeviceProperties;
    PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR GetPhysicalDeviceSurfaceCapabilitiesKHR;
    PFN_vkGetPhysicalDeviceSurfacePresentModesKHR GetPhysicalDeviceSurfacePresentModesKHR;
    PFN_vkCreatePipelineCache                  CreatePipelineCache;
    PFN_vkGetPipelineCacheData                 GetPipelineCacheData;
    PFN_vkAllocateMemory                       AllocateMemory;
    PFN_vkFreeMemory                           FreeMemory;
    PFN_vkMapMemory                            MapMemory;
    PFN_vkUnmapMemory                          UnmapMemory;
    PFN_vkCreateSampler                        CreateSampler;
    PFN_vkCreateShaderModule                   CreateShaderModule;
    PFN_vkCreateGraphicsPipelines              CreateGraphicsPipelines;
    PFN_vkDestroyPipeline                      DestroyPipeline;
    PFN_vkCreateComputePipelines               CreateComputePipelines;
    PFN_vkCreateSwapchainKHR                   CreateSwapchainKHR;
    PFN_vkDestroySwapchainKHR                  DestroySwapchainKHR;
    PFN_vkGetQueryPoolResults                  GetQueryPoolResults;
    PFN_vkDeviceWaitIdle                       DeviceWaitIdle;
    PFN_vkQueueSubmit                          QueueSubmit;
    PFN_vkQueuePresentKHR                      QueuePresentKHR;
    PFN_vkCmdBindPipeline                      CmdBindPipeline;
    PFN_vkCmdSetLineWidth                      CmdSetLineWidth;
    PFN_vkCmdSetDepthBias                      CmdSetDepthBias;
    PFN_vkCmdSetDepthBounds                    CmdSetDepthBounds;
} HostVkFns;

static HostVkFns g_hvk;

static void *hvk_resolve(VkInstance inst, VkDevice dev, const char *name) {
    void *p = NULL;
    if (dev && g_host_gdpa) p = (void *)g_host_gdpa(dev, name);
    if (!p && inst && g_host_gipa) p = (void *)g_host_gipa(inst, name);
    if (!p && g_host_gipa) p = (void *)g_host_gipa(VK_NULL_HANDLE, name);
    if (!p && g_libvulkan) p = dlsym(g_libvulkan, name);
    return p;
}

static void hvk_load_global(void) {
    g_hvk.EnumerateInstanceExtensionProperties = (PFN_vkEnumerateInstanceExtensionProperties)hvk_resolve(VK_NULL_HANDLE, VK_NULL_HANDLE, "vkEnumerateInstanceExtensionProperties");
    g_hvk.CreateInstance = (PFN_vkCreateInstance)hvk_resolve(VK_NULL_HANDLE, VK_NULL_HANDLE, "vkCreateInstance");
    if (!g_vk_using_custom_driver) {
        if (!g_hvk.EnumerateInstanceExtensionProperties) g_hvk.EnumerateInstanceExtensionProperties = vkEnumerateInstanceExtensionProperties;
        if (!g_hvk.CreateInstance) g_hvk.CreateInstance = vkCreateInstance;
    }
}

static void hvk_load_instance(VkInstance inst) {
    g_hvk.DestroyInstance = (PFN_vkDestroyInstance)hvk_resolve(inst, VK_NULL_HANDLE, "vkDestroyInstance");
    g_hvk.EnumerateDeviceExtensionProperties = (PFN_vkEnumerateDeviceExtensionProperties)hvk_resolve(inst, VK_NULL_HANDLE, "vkEnumerateDeviceExtensionProperties");
    g_hvk.CreateDevice = (PFN_vkCreateDevice)hvk_resolve(inst, VK_NULL_HANDLE, "vkCreateDevice");
    g_hvk.GetPhysicalDeviceProperties = (PFN_vkGetPhysicalDeviceProperties)hvk_resolve(inst, VK_NULL_HANDLE, "vkGetPhysicalDeviceProperties");
    g_hvk.GetPhysicalDeviceSurfaceCapabilitiesKHR = (PFN_vkGetPhysicalDeviceSurfaceCapabilitiesKHR)hvk_resolve(inst, VK_NULL_HANDLE, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR");
    g_hvk.GetPhysicalDeviceSurfacePresentModesKHR = (PFN_vkGetPhysicalDeviceSurfacePresentModesKHR)hvk_resolve(inst, VK_NULL_HANDLE, "vkGetPhysicalDeviceSurfacePresentModesKHR");
    if (!g_vk_using_custom_driver) {
        if (!g_hvk.DestroyInstance) g_hvk.DestroyInstance = vkDestroyInstance;
        if (!g_hvk.EnumerateDeviceExtensionProperties) g_hvk.EnumerateDeviceExtensionProperties = vkEnumerateDeviceExtensionProperties;
        if (!g_hvk.CreateDevice) g_hvk.CreateDevice = vkCreateDevice;
        if (!g_hvk.GetPhysicalDeviceProperties) g_hvk.GetPhysicalDeviceProperties = vkGetPhysicalDeviceProperties;
        if (!g_hvk.GetPhysicalDeviceSurfaceCapabilitiesKHR) g_hvk.GetPhysicalDeviceSurfaceCapabilitiesKHR = vkGetPhysicalDeviceSurfaceCapabilitiesKHR;
        if (!g_hvk.GetPhysicalDeviceSurfacePresentModesKHR) g_hvk.GetPhysicalDeviceSurfacePresentModesKHR = vkGetPhysicalDeviceSurfacePresentModesKHR;
    }
}

static void hvk_load_device(VkInstance inst, VkDevice dev) {
    g_hvk.CreatePipelineCache = (PFN_vkCreatePipelineCache)hvk_resolve(inst, dev, "vkCreatePipelineCache");
    g_hvk.GetPipelineCacheData = (PFN_vkGetPipelineCacheData)hvk_resolve(inst, dev, "vkGetPipelineCacheData");
    g_hvk.AllocateMemory = (PFN_vkAllocateMemory)hvk_resolve(inst, dev, "vkAllocateMemory");
    g_hvk.FreeMemory = (PFN_vkFreeMemory)hvk_resolve(inst, dev, "vkFreeMemory");
    g_hvk.MapMemory = (PFN_vkMapMemory)hvk_resolve(inst, dev, "vkMapMemory");
    g_hvk.UnmapMemory = (PFN_vkUnmapMemory)hvk_resolve(inst, dev, "vkUnmapMemory");
    g_hvk.CreateSampler = (PFN_vkCreateSampler)hvk_resolve(inst, dev, "vkCreateSampler");
    g_hvk.CreateShaderModule = (PFN_vkCreateShaderModule)hvk_resolve(inst, dev, "vkCreateShaderModule");
    g_hvk.CreateGraphicsPipelines = (PFN_vkCreateGraphicsPipelines)hvk_resolve(inst, dev, "vkCreateGraphicsPipelines");
    g_hvk.DestroyPipeline = (PFN_vkDestroyPipeline)hvk_resolve(inst, dev, "vkDestroyPipeline");
    g_hvk.CreateComputePipelines = (PFN_vkCreateComputePipelines)hvk_resolve(inst, dev, "vkCreateComputePipelines");
    g_hvk.CreateSwapchainKHR = (PFN_vkCreateSwapchainKHR)hvk_resolve(inst, dev, "vkCreateSwapchainKHR");
    g_hvk.DestroySwapchainKHR = (PFN_vkDestroySwapchainKHR)hvk_resolve(inst, dev, "vkDestroySwapchainKHR");
    g_hvk.GetQueryPoolResults = (PFN_vkGetQueryPoolResults)hvk_resolve(inst, dev, "vkGetQueryPoolResults");
    g_hvk.DeviceWaitIdle = (PFN_vkDeviceWaitIdle)hvk_resolve(inst, dev, "vkDeviceWaitIdle");
    g_hvk.QueueSubmit = (PFN_vkQueueSubmit)hvk_resolve(inst, dev, "vkQueueSubmit");
    g_hvk.QueuePresentKHR = (PFN_vkQueuePresentKHR)hvk_resolve(inst, dev, "vkQueuePresentKHR");
    g_hvk.CmdBindPipeline = (PFN_vkCmdBindPipeline)hvk_resolve(inst, dev, "vkCmdBindPipeline");
    g_hvk.CmdSetLineWidth = (PFN_vkCmdSetLineWidth)hvk_resolve(inst, dev, "vkCmdSetLineWidth");
    g_hvk.CmdSetDepthBias = (PFN_vkCmdSetDepthBias)hvk_resolve(inst, dev, "vkCmdSetDepthBias");
    g_hvk.CmdSetDepthBounds = (PFN_vkCmdSetDepthBounds)hvk_resolve(inst, dev, "vkCmdSetDepthBounds");
    if (!g_vk_using_custom_driver) {
        if (!g_hvk.CreatePipelineCache) g_hvk.CreatePipelineCache = vkCreatePipelineCache;
        if (!g_hvk.GetPipelineCacheData) g_hvk.GetPipelineCacheData = vkGetPipelineCacheData;
        if (!g_hvk.AllocateMemory) g_hvk.AllocateMemory = vkAllocateMemory;
        if (!g_hvk.FreeMemory) g_hvk.FreeMemory = vkFreeMemory;
        if (!g_hvk.MapMemory) g_hvk.MapMemory = vkMapMemory;
        if (!g_hvk.UnmapMemory) g_hvk.UnmapMemory = vkUnmapMemory;
        if (!g_hvk.CreateSampler) g_hvk.CreateSampler = vkCreateSampler;
        if (!g_hvk.CreateShaderModule) g_hvk.CreateShaderModule = vkCreateShaderModule;
        if (!g_hvk.CreateGraphicsPipelines) g_hvk.CreateGraphicsPipelines = vkCreateGraphicsPipelines;
        if (!g_hvk.DestroyPipeline) g_hvk.DestroyPipeline = vkDestroyPipeline;
        if (!g_hvk.CreateComputePipelines) g_hvk.CreateComputePipelines = vkCreateComputePipelines;
        if (!g_hvk.CreateSwapchainKHR) g_hvk.CreateSwapchainKHR = vkCreateSwapchainKHR;
        if (!g_hvk.DestroySwapchainKHR) g_hvk.DestroySwapchainKHR = vkDestroySwapchainKHR;
        if (!g_hvk.GetQueryPoolResults) g_hvk.GetQueryPoolResults = vkGetQueryPoolResults;
        if (!g_hvk.DeviceWaitIdle) g_hvk.DeviceWaitIdle = vkDeviceWaitIdle;
        if (!g_hvk.QueueSubmit) g_hvk.QueueSubmit = vkQueueSubmit;
        if (!g_hvk.QueuePresentKHR) g_hvk.QueuePresentKHR = vkQueuePresentKHR;
        if (!g_hvk.CmdBindPipeline) g_hvk.CmdBindPipeline = vkCmdBindPipeline;
        if (!g_hvk.CmdSetLineWidth) g_hvk.CmdSetLineWidth = vkCmdSetLineWidth;
        if (!g_hvk.CmdSetDepthBias) g_hvk.CmdSetDepthBias = vkCmdSetDepthBias;
        if (!g_hvk.CmdSetDepthBounds) g_hvk.CmdSetDepthBounds = vkCmdSetDepthBounds;
    }
}
static VkInstance      g_vk_instance = VK_NULL_HANDLE;
static VkPhysicalDevice g_vk_phys    = VK_NULL_HANDLE;
static VkDevice        g_vk_device   = VK_NULL_HANDLE;
static VkPipelineCache g_vk_pipe_cache = VK_NULL_HANDLE;
static size_t g_vk_pipe_cache_saved_sz = 0;
static pthread_mutex_t g_vk_cache_lock = PTHREAD_MUTEX_INITIALIZER;
static _Atomic int g_vk_cache_saving = 0;
static uint32_t g_vk_last_saved_pipe_cnt = 0;
static atomic_uint_fast64_t g_vk_present_count = 0;
static int g_vk_has_aniso = 0;
static float g_vk_max_aniso = 1.0f;
static double g_vk_t0 = 0.0;
static double vk_now_sec(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    double t = (double)ts.tv_sec + (double)ts.tv_nsec * 1e-9;
    if (g_vk_t0 == 0.0) g_vk_t0 = t;
    return t - g_vk_t0;
}

/* v5.6: Track exact VkDeviceMemory allocation sizes & active Unicorn2 mappings */
#define MAX_VK_MEM_RECS 2048
typedef struct {
    VkDeviceMemory mem;
    VkDeviceSize   alloc_size;
    void          *mapped_ptr;
    size_t         mapped_size;
} VkMemRec;
static VkMemRec g_vk_mem_recs[MAX_VK_MEM_RECS];
static pthread_mutex_t g_vk_mem_lock = PTHREAD_MUTEX_INITIALIZER;

#define GALVAN_PIPE_CACHE_PATH (g_vk_using_custom_driver ? "/storage/emulated/0/galvan/turnip_pipeline_cache.bin" : "/storage/emulated/0/galvan/adreno_pipeline_cache.bin")

static void galvan_vk_load_pipeline_cache(VkDevice dev) {
    if (!dev || g_vk_pipe_cache != VK_NULL_HANDLE) return;
    /* v12.4.2: Mesa Turnip has its own native shader cache; forcing an external disk cache triggers Adventure PSO crashes & mutex stalls */
    if (g_vk_using_custom_driver) {
        galvan_jit_trace_printf("[VK-CACHE] Using Turnip native shader cache (bypassing external disk cache)\n");
        return;
    }
    void *init_data = NULL;
    size_t init_sz = 0;
    FILE *fp = fopen(GALVAN_PIPE_CACHE_PATH, "rb");
    if (fp) {
        if (fseek(fp, 0, SEEK_END) == 0) {
            long sz = ftell(fp);
            if (sz > 0 && sz < 256L * 1024L * 1024L) {
                rewind(fp);
                init_data = malloc((size_t)sz);
                if (init_data && fread(init_data, 1, (size_t)sz, fp) == (size_t)sz) {
                    init_sz = (size_t)sz;
                } else {
                    free(init_data);
                    init_data = NULL;
                }
            }
        }
        fclose(fp);
    }
    VkPipelineCacheCreateInfo pci;
    memset(&pci, 0, sizeof(pci));
    pci.sType = VK_STRUCTURE_TYPE_PIPELINE_CACHE_CREATE_INFO;
    pci.initialDataSize = init_sz;
    pci.pInitialData = init_data;
    VkResult r = g_hvk.CreatePipelineCache ? g_hvk.CreatePipelineCache(dev, &pci, NULL, &g_vk_pipe_cache) : VK_ERROR_INITIALIZATION_FAILED;
    g_vk_pipe_cache_saved_sz = init_sz;
    free(init_data);
    galvan_jit_trace_printf("[VK-CACHE] Loaded %s pipeline cache (%zu bytes) -> res=%d handle=%p\n", g_vk_using_custom_driver ? "Turnip" : "Adreno",
        init_sz, (int)r, (void *)g_vk_pipe_cache);
}

static void galvan_vk_save_pipeline_cache(void) {
    if (!g_vk_device || !g_vk_pipe_cache) return;
    size_t sz = 0;
    void *buf = NULL;
    /* v11.7.0: Snapshot VkPipelineCache under g_vk_cache_lock (prevents Adreno race with vkCreateGraphicsPipelines), then write disk off-lock! */
    pthread_mutex_lock(&g_vk_cache_lock);
    if (g_hvk.GetPipelineCacheData && g_hvk.GetPipelineCacheData(g_vk_device, g_vk_pipe_cache, &sz, NULL) == VK_SUCCESS && sz > g_vk_pipe_cache_saved_sz) {
        buf = malloc(sz);
        if (buf && g_hvk.GetPipelineCacheData(g_vk_device, g_vk_pipe_cache, &sz, buf) != VK_SUCCESS) {
            free(buf);
            buf = NULL;
        }
    }
    pthread_mutex_unlock(&g_vk_cache_lock);
    if (!buf) return;
    char tmp_path[512];
    snprintf(tmp_path, sizeof(tmp_path), "%s.tmp", GALVAN_PIPE_CACHE_PATH);
    FILE *fp = fopen(tmp_path, "wb");
    if (fp) {
        size_t wr = fwrite(buf, 1, sz, fp);
        fclose(fp);
        if (wr == sz) {
            rename(tmp_path, GALVAN_PIPE_CACHE_PATH);
            g_vk_pipe_cache_saved_sz = sz;
            galvan_jit_trace_printf("[VK-CACHE] Saved pipeline cache safely async (%zu bytes) to %s\n", sz, GALVAN_PIPE_CACHE_PATH);
        }
    }
    free(buf);
}

static void *galvan_vk_save_cache_worker(void *arg) {
    (void)arg;
    galvan_vk_save_pipeline_cache();
    atomic_store(&g_vk_cache_saving, 0);
    return NULL;
}

void galvan_vk_bridge_flush_cache_async(void) {
    if (!g_vk_device || !g_vk_pipe_cache) return;
    int expected = 0;
    if (!atomic_compare_exchange_strong(&g_vk_cache_saving, &expected, 1)) return;
    pthread_t th;
    if (pthread_create(&th, NULL, galvan_vk_save_cache_worker, NULL) == 0) {
        pthread_detach(th);
    } else {
        atomic_store(&g_vk_cache_saving, 0);
    }
}

uint64_t galvan_vk_bridge_get_present_count(void) {
    return (uint64_t)atomic_load(&g_vk_present_count);
}

uint64_t galvan_vk_bridge_get_output_present_count(void) {
    return (uint64_t)atomic_load(&g_vk_present_count) + galvan_vk_fg_get_synth_count();
}

static char g_vk_adreno_hook_dir[512] = "";
static char g_vk_adreno_tmp_dir[512]  = "";
void galvan_vk_bridge_set_adrenotools_dirs(const char *hook_dir, const char *tmp_dir) {
    if (hook_dir && hook_dir[0]) snprintf(g_vk_adreno_hook_dir, sizeof(g_vk_adreno_hook_dir), "%s", hook_dir);
    if (tmp_dir  && tmp_dir[0])  snprintf(g_vk_adreno_tmp_dir,  sizeof(g_vk_adreno_tmp_dir),  "%s", tmp_dir);
}
static VkThunkSlot     g_vk_slots[GALVAN_VK_THUNK_SLOTS];
static uint32_t        g_vk_slot_count = 0;

static char g_vk_custom_driver_path[512] = "";
void galvan_vk_bridge_set_driver_path(const char *path) {
    if (path && path[0]) {
        snprintf(g_vk_custom_driver_path, sizeof(g_vk_custom_driver_path), "%s", path);
    } else {
        g_vk_custom_driver_path[0] = '\0';
    }
}


#ifdef __ANDROID__
typedef struct { void **c; void **g; void **l; } DlAndroidSymCtx;
static int galvan_dl_android_phdr_cb(struct dl_phdr_info *info, size_t size, void *data) {
    (void)size;
    if (!info->dlpi_name || !strstr(info->dlpi_name, "libdl_android.so")) return 0;
    DlAndroidSymCtx *out = (DlAndroidSymCtx *)data;
    const Elf64_Dyn *dyn = NULL;
    for (Elf64_Half i = 0; i < info->dlpi_phnum; i++) {
        if (info->dlpi_phdr[i].p_type == PT_DYNAMIC) {
            dyn = (const Elf64_Dyn *)(info->dlpi_addr + info->dlpi_phdr[i].p_vaddr);
            break;
        }
    }
    if (!dyn) return 0;
    const Elf64_Sym *symtab = NULL;
    const char *strtab = NULL;
    size_t nsyms = 0;
    uintptr_t base = (uintptr_t)info->dlpi_addr;
    for (const Elf64_Dyn *d = dyn; d->d_tag != DT_NULL; d++) {
        uintptr_t p = (uintptr_t)d->d_un.d_ptr;
        if (p && p < base) p += base;
        if (d->d_tag == DT_SYMTAB && p > 0x10000ULL) symtab = (const Elf64_Sym *)p;
        else if (d->d_tag == DT_STRTAB && p > 0x10000ULL) strtab = (const char *)p;
        else if (d->d_tag == DT_HASH && p > 0x10000ULL) {
            const uint32_t *h = (const uint32_t *)p;
            nsyms = h[1];
        }
    }
    if (!symtab || !strtab) return 0;
    if (nsyms == 0) {
        if ((uintptr_t)strtab > (uintptr_t)symtab) {
            nsyms = ((uintptr_t)strtab - (uintptr_t)symtab) / sizeof(Elf64_Sym);
        } else {
            nsyms = 64;
        }
    }
    if (nsyms > 512) nsyms = 512;
    for (size_t i = 0; i < nsyms; i++) {
        if (symtab[i].st_name == 0 || symtab[i].st_value == 0) continue;
        const char *nm = strtab + symtab[i].st_name;
        void *addr = (void *)(info->dlpi_addr + symtab[i].st_value);
        if (!*out->c && strcmp(nm, "android_create_namespace") == 0) *out->c = addr;
        else if (!*out->g && strcmp(nm, "android_get_exported_namespace") == 0) *out->g = addr;
        else if (!*out->l && strcmp(nm, "android_link_namespaces") == 0) *out->l = addr;
    }
    return 1;
}
void galvan_resolve_dl_android_syms(void **out_create, void **out_get, void **out_link) {
    DlAndroidSymCtx ctx = { out_create, out_get, out_link };
    dl_iterate_phdr(galvan_dl_android_phdr_cb, &ctx);
}
#endif

static void ensure_libvulkan(void) {
    if (g_host_gipa) return;
#ifdef __ANDROID__
    /* v12.1.0: Official bylaws/libadrenotools loader — wraps Mesa Turnip / custom Adreno HAL ICD inside Android WSI libvulkan.so! */
    if (g_vk_custom_driver_path[0] && g_vk_adreno_hook_dir[0]) {
        const char *slash = strrchr(g_vk_custom_driver_path, '/');
        if (slash && slash[1]) {
            char drv_dir[512];
            size_t dir_len = (size_t)(slash - g_vk_custom_driver_path + 1); /* MUST include trailing '/' for driver.cpp stat()! */
            if (dir_len < sizeof(drv_dir)) {
                memcpy(drv_dir, g_vk_custom_driver_path, dir_len);
                drv_dir[dir_len] = '\0';
                const char *drv_name = slash + 1;
                const char *tmp_dir = g_vk_adreno_tmp_dir[0] ? g_vk_adreno_tmp_dir : NULL;
                void *custom = adrenotools_open_libvulkan(
                    RTLD_NOW,
                    ADRENOTOOLS_DRIVER_CUSTOM,
                    tmp_dir,
                    g_vk_adreno_hook_dir,
                    drv_dir,
                    drv_name,
                    NULL,
                    NULL);
                if (custom) {
                    PFN_vkGetInstanceProcAddr cgipa = (PFN_vkGetInstanceProcAddr)dlsym(custom, "vkGetInstanceProcAddr");
                    PFN_vkGetDeviceProcAddr   cgdpa = (PFN_vkGetDeviceProcAddr)dlsym(custom, "vkGetDeviceProcAddr");
                    if (cgipa) {
                        g_libvulkan = custom;
                        g_host_gipa = cgipa;
                        g_host_gdpa = cgdpa ? cgdpa : (PFN_vkGetDeviceProcAddr)cgipa(VK_NULL_HANDLE, "vkGetDeviceProcAddr");
                        g_vk_using_custom_driver = 1;
                        hvk_load_global();
                        galvan_jit_trace_printf("[VK-DRIVER] libadrenotools loaded custom Vulkan driver WITH WSI OK! drv=%s handle=%p gipa=%p turbo=AUTO\n",
                            drv_name, custom, (void *)cgipa);
                        return;
                    }
                    galvan_jit_trace_printf("[VK-DRIVER] libadrenotools handle missing vkGetInstanceProcAddr -> falling back to system libvulkan.so\n");
                    dlclose(custom);
                } else {
                    galvan_jit_trace_printf("[VK-DRIVER] adrenotools_open_libvulkan failed (hookDir=%s drvDir=%s drvName=%s) -> falling back to system libvulkan.so\n",
                        g_vk_adreno_hook_dir, drv_dir, drv_name);
                }
            }
        }
    }
#endif
    g_vk_using_custom_driver = 0;
    g_libvulkan = dlopen("libvulkan.so", RTLD_NOW | RTLD_LOCAL);
    if (!g_libvulkan) g_libvulkan = dlopen("libvulkan.so.1", RTLD_NOW | RTLD_LOCAL);
    if (g_libvulkan) {
        g_host_gipa = (PFN_vkGetInstanceProcAddr)dlsym(g_libvulkan, "vkGetInstanceProcAddr");
        g_host_gdpa = (PFN_vkGetDeviceProcAddr)dlsym(g_libvulkan, "vkGetDeviceProcAddr");
    }
    if (!g_host_gipa) g_host_gipa = vkGetInstanceProcAddr;
    if (!g_host_gdpa) g_host_gdpa = vkGetDeviceProcAddr;
    hvk_load_global();
}

static inline uint64_t vk_arg(const GalvanCpuContext *ctx, int idx) {
    switch (idx) {
        case 0: return ctx->rcx;
        case 1: return ctx->rdx;
        case 2: return ctx->r8;
        case 3: return ctx->r9;
        default: {
            if (ctx->rsp < 0x10000ULL) return 0;
            uint64_t v = 0;
            memcpy(&v, (const void *)(uintptr_t)(ctx->rsp + 40ULL + (uint64_t)(idx - 4) * 8ULL), 8);
            return v;
        }
    }
}

static inline float vk_farg(const GalvanCpuContext *ctx, int idx) {
    float f = 0.0f;
    if (idx >= 0 && idx < 4) {
        memcpy(&f, &ctx->xmm[idx], 4);
    } else {
        uint64_t raw = vk_arg(ctx, idx);
        uint32_t lo = (uint32_t)raw;
        memcpy(&f, &lo, 4);
    }
    return f;
}

/* ====== Special Translated Vulkan Functions ====== */

static void vk_shim_GetInstanceProcAddr(GalvanCpuContext *ctx) {
    void *inst = (void *)(uintptr_t)ctx->rcx;
    const char *name = (const char *)(uintptr_t)ctx->rdx;
    if (!name || ctx->rdx < 0x10000ULL) { ctx->rax = 0; return; }
    ctx->rax = galvan_vk_bridge_get_proc(inst, NULL, name);
}

static void vk_shim_GetDeviceProcAddr(GalvanCpuContext *ctx) {
    void *dev = (void *)(uintptr_t)ctx->rcx;
    const char *name = (const char *)(uintptr_t)ctx->rdx;
    if (!name || ctx->rdx < 0x10000ULL) { ctx->rax = 0; return; }
    ctx->rax = galvan_vk_bridge_get_proc(NULL, dev, name);
}

static void vk_shim_EnumerateInstanceExtensionProperties(GalvanCpuContext *ctx) {
    const char *layer = (const char *)(uintptr_t)ctx->rcx;
    uint32_t *pCount = (uint32_t *)(uintptr_t)ctx->rdx;
    VkExtensionProperties *pProps = (VkExtensionProperties *)(uintptr_t)ctx->r8;
    ensure_libvulkan();
    VkResult res = g_hvk.EnumerateInstanceExtensionProperties ? g_hvk.EnumerateInstanceExtensionProperties(layer, pCount, pProps) : VK_ERROR_INITIALIZATION_FAILED;
    if ((res == VK_SUCCESS || res == VK_INCOMPLETE) && pCount && pProps) {
        for (uint32_t i = 0; i < *pCount; i++) {
            if (strcmp(pProps[i].extensionName, "VK_KHR_android_surface") == 0) {
                strncpy(pProps[i].extensionName, "VK_KHR_win32_surface", VK_MAX_EXTENSION_NAME_SIZE - 1);
                pProps[i].extensionName[VK_MAX_EXTENSION_NAME_SIZE - 1] = '\0';
            }
        }
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

static int is_win32_only_ext(const char *ext) {
    if (!ext) return 1;
    if (strcmp(ext, "VK_EXT_full_screen_exclusive") == 0) return 1;
    if (strcmp(ext, "VK_KHR_win32_keyed_mutex") == 0) return 1;
    if (strcmp(ext, "VK_KHR_external_memory_win32") == 0) return 1;
    if (strcmp(ext, "VK_KHR_external_semaphore_win32") == 0) return 1;
    if (strcmp(ext, "VK_KHR_external_fence_win32") == 0) return 1;
    if (strcmp(ext, "VK_NV_external_memory_win32") == 0) return 1;
    if (strcmp(ext, "VK_NV_win32_keyed_mutex") == 0) return 1;
    /* v12.1.2: Filter extensions that trigger UE5 RHI NULL+0x70 crashes on Mesa Turnip */
    if (strcmp(ext, "VK_EXT_descriptor_buffer") == 0) return 1;
    if (strcmp(ext, "VK_EXT_graphics_pipeline_library") == 0) return 1;
    if (strcmp(ext, "VK_KHR_pipeline_library") == 0) return 1;
    if (strcmp(ext, "VK_EXT_fragment_density_map") == 0) return 1;
    if (strcmp(ext, "VK_EXT_fragment_density_map2") == 0) return 1;
    /* v12.4.2: Filter Turnip-unstable UE5 extensions so Adventure uses the proven Vulkan 1.3 pipeline path */
    if (g_vk_using_custom_driver) {
        if (strcmp(ext, "VK_EXT_pipeline_creation_cache_control") == 0) return 1;
        if (strcmp(ext, "VK_KHR_maintenance5") == 0) return 1;
        if (strcmp(ext, "VK_EXT_mutable_descriptor_type") == 0) return 1;
        if (strcmp(ext, "VK_KHR_push_descriptor") == 0) return 1;
        if (strcmp(ext, "VK_KHR_shader_float16_int8") == 0) return 1;
        if (strcmp(ext, "VK_KHR_16bit_storage") == 0) return 1;
        if (strcmp(ext, "VK_QCOM_render_pass_shader_resolve") == 0) return 1;
        if (strcmp(ext, "VK_KHR_fragment_shading_rate") == 0) return 1;
    }
    return 0;
}

/* v12.4.4: Filter stripped extensions from vkEnumerateDeviceExtensionProperties too!
 * Previously they were only stripped in vkCreateDevice, so UE5 thought VK_KHR_push_descriptor /
 * VK_EXT_descriptor_buffer / VK_EXT_graphics_pipeline_library / VK_KHR_fragment_shading_rate etc.
 * were enabled and hit NULL+0x70 RHI crashes (e.g. Heatblast fire) when using those paths. */
static void vk_shim_EnumerateDeviceExtensionProperties(GalvanCpuContext *ctx) {
    VkPhysicalDevice phys = (VkPhysicalDevice)(uintptr_t)ctx->rcx;
    const char *layer = (const char *)(uintptr_t)ctx->rdx;
    uint32_t *pCount = (uint32_t *)(uintptr_t)ctx->r8;
    VkExtensionProperties *pProps = (VkExtensionProperties *)(uintptr_t)ctx->r9;
    ensure_libvulkan();
    PFN_vkEnumerateDeviceExtensionProperties fn = g_hvk.EnumerateDeviceExtensionProperties;
    if (!fn) fn = (PFN_vkEnumerateDeviceExtensionProperties)hvk_resolve(g_vk_instance, VK_NULL_HANDLE, "vkEnumerateDeviceExtensionProperties");
    if (!fn && !g_vk_using_custom_driver) fn = vkEnumerateDeviceExtensionProperties;
    if (!fn || !phys || !pCount) {
        ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED;
        return;
    }
    uint32_t raw_cnt = 0;
    VkResult res = fn(phys, layer, &raw_cnt, NULL);
    if (res != VK_SUCCESS || raw_cnt == 0) {
        if (res == VK_SUCCESS) *pCount = 0;
        ctx->rax = (uint64_t)(int64_t)res;
        return;
    }
    VkExtensionProperties *tmp = (VkExtensionProperties *)malloc((size_t)raw_cnt * sizeof(VkExtensionProperties));
    if (!tmp) {
        res = fn(phys, layer, pCount, pProps);
        ctx->rax = (uint64_t)(int64_t)res;
        return;
    }
    res = fn(phys, layer, &raw_cnt, tmp);
    if (res != VK_SUCCESS && res != VK_INCOMPLETE) {
        free(tmp);
        ctx->rax = (uint64_t)(int64_t)res;
        return;
    }
    if (!pProps) {
        uint32_t kept = 0;
        for (uint32_t i = 0; i < raw_cnt; i++) {
            if (!is_win32_only_ext(tmp[i].extensionName)) kept++;
        }
        *pCount = kept;
        free(tmp);
        static int g_enum_logged = 0;
        if (!g_enum_logged && !layer) {
            g_enum_logged = 1;
            galvan_jit_trace_printf("[VK-DIAG] vkEnumerateDeviceExtensionProperties filtered %u -> %u exts (hidden %u Turnip/Win32 exts)\n",
                raw_cnt, kept, raw_cnt - kept);
        }
        ctx->rax = (uint64_t)(int64_t)VK_SUCCESS;
        return;
    }
    uint32_t cap = *pCount;
    uint32_t written = 0;
    int truncated = 0;
    for (uint32_t i = 0; i < raw_cnt; i++) {
        if (is_win32_only_ext(tmp[i].extensionName)) continue;
        if (written < cap) {
            pProps[written++] = tmp[i];
        } else {
            truncated = 1;
            break;
        }
    }
    *pCount = written;
    free(tmp);
    ctx->rax = (uint64_t)(int64_t)(truncated ? VK_INCOMPLETE : VK_SUCCESS);
}

static void vk_shim_CreateInstance(GalvanCpuContext *ctx) {
    const VkInstanceCreateInfo *src = (const VkInstanceCreateInfo *)(uintptr_t)ctx->rcx;
    VkInstance *pInstance = (VkInstance *)(uintptr_t)ctx->r8;
    if (!src || !pInstance) { ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED; return; }

    VkInstanceCreateInfo ci = *src;
    const char *exts[128];
    uint32_t out_n = 0;
    for (uint32_t i = 0; i < src->enabledExtensionCount && out_n < 128; i++) {
        const char *e = src->ppEnabledExtensionNames[i];
        if (!e) continue;
        if (strcmp(e, "VK_KHR_win32_surface") == 0) {
            exts[out_n++] = "VK_KHR_android_surface";
        } else if (!is_win32_only_ext(e)) {
            exts[out_n++] = e;
        }
    }
    ci.enabledExtensionCount = out_n;
    ci.ppEnabledExtensionNames = exts;
    ci.enabledLayerCount = 0;
    ci.ppEnabledLayerNames = NULL;

    ensure_libvulkan();
    VkResult res = g_hvk.CreateInstance ? g_hvk.CreateInstance(&ci, NULL, pInstance) : VK_ERROR_INITIALIZATION_FAILED;
    if (res == VK_SUCCESS) {
        g_vk_instance = *pInstance;
        hvk_load_instance(*pInstance);
    }
    VKLOG("vkCreateInstance(exts=%u) -> %d (inst=%p)", out_n, (int)res, (void *)*pInstance);
    ctx->rax = (uint64_t)(int64_t)res;
}

static void vk_shim_DestroyInstance(GalvanCpuContext *ctx) {
    VkInstance inst = (VkInstance)(uintptr_t)ctx->rcx;
    if (inst) {
        if (g_hvk.DestroyInstance) g_hvk.DestroyInstance(inst, NULL);
        if (g_vk_instance == inst) g_vk_instance = VK_NULL_HANDLE;
    }
    ctx->rax = 0;
}

static void vk_shim_CreateWin32SurfaceKHR(GalvanCpuContext *ctx) {
    VkInstance inst = (VkInstance)(uintptr_t)ctx->rcx;
    VkSurfaceKHR *pSurface = (VkSurfaceKHR *)(uintptr_t)ctx->r9;
    if (!inst || !pSurface) { ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED; return; }

    /* Safely yield placeholder renderer's ANativeWindow to UE5 (thread-safe mutex + atomic flag) */
    galvan_vk_yield_to_guest();
    ANativeWindow *win = (ANativeWindow *)galvan_vulkan_get_native_window();
    if (!win) {
        VKLOG("vkCreateWin32SurfaceKHR: no ANativeWindow!");
        ctx->rax = (uint64_t)(int64_t)VK_ERROR_SURFACE_LOST_KHR;
        return;
    }

    /* v5.6: Half-scale ultra-high-res phone screens (e.g. 2712x1220 -> 1356x610) for 4x faster Adreno GPU fillrate;
       Android SurfaceFlinger hardware-upscales to full screen at zero GPU cost! */
    int32_t win_w = ANativeWindow_getWidth(win);
    int32_t win_h = ANativeWindow_getHeight(win);
    if (win_w > 2000 && win_h > 900) { /* v6.5: the launcher picks the render size; only halve a raw phone-size window */
        int32_t target_w = (win_w / 2) & ~1;
        int32_t target_h = (win_h / 2) & ~1;
        int32_t geo_rc = ANativeWindow_setBuffersGeometry(win, target_w, target_h, 0);
        if (geo_rc == 0) {
            galvan_vulkan_set_native_window(win, target_w, target_h);
        }
        galvan_jit_trace_printf("[VK-DIAG] ANativeWindow_setBuffersGeometry(%dx%d -> %dx%d) rc=%d\n",
            win_w, win_h, target_w, target_h, geo_rc);
    }


    ensure_libvulkan();
    PFN_vkCreateAndroidSurfaceKHR fn =
        (PFN_vkCreateAndroidSurfaceKHR)g_host_gipa(inst, "vkCreateAndroidSurfaceKHR");
    if (!fn) {
        ctx->rax = (uint64_t)(int64_t)VK_ERROR_EXTENSION_NOT_PRESENT;
        return;
    }
    VkAndroidSurfaceCreateInfoKHR sci;
    memset(&sci, 0, sizeof(sci));
    sci.sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR;
    sci.window = win;
    VkResult res = fn(inst, &sci, NULL, pSurface);
    VKLOG("vkCreateWin32SurfaceKHR -> vkCreateAndroidSurfaceKHR(win=%p) = %d", (void *)win, (int)res);
    galvan_jit_trace_printf("[VK-DIAG] vkCreateWin32SurfaceKHR -> AndroidSurface win=%p surf=%p res=%d\n", (void *)win, (void *)*pSurface, (int)res);
    ctx->rax = (uint64_t)(int64_t)res;
}

static void vk_shim_GetPhysicalDeviceWin32PresentationSupportKHR(GalvanCpuContext *ctx) {
    (void)ctx;
    ctx->rax = VK_TRUE;
}

static void vk_shim_CreateDevice(GalvanCpuContext *ctx) {
    VkPhysicalDevice phys = (VkPhysicalDevice)(uintptr_t)ctx->rcx;
    const VkDeviceCreateInfo *src = (const VkDeviceCreateInfo *)(uintptr_t)ctx->rdx;
    VkDevice *pDevice = (VkDevice *)(uintptr_t)ctx->r9;
    if (!phys || !src || !pDevice) { ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED; return; }

    VkDeviceCreateInfo ci = *src;
    const char *exts[128];
    uint32_t out_n = 0;
    for (uint32_t i = 0; i < src->enabledExtensionCount && out_n < 128; i++) {
        const char *e = src->ppEnabledExtensionNames[i];
        if (e && !is_win32_only_ext(e)) {
            exts[out_n++] = e;
        }
    }
    ci.enabledExtensionCount = out_n;
    ci.ppEnabledExtensionNames = exts;
    ci.enabledLayerCount = 0;
    ci.ppEnabledLayerNames = NULL;

    VkResult res = g_hvk.CreateDevice ? g_hvk.CreateDevice(phys, &ci, NULL, pDevice) : VK_ERROR_INITIALIZATION_FAILED;
    if (res == VK_SUCCESS) {
        g_vk_phys = phys;
        g_vk_device = *pDevice;
        hvk_load_device(g_vk_instance, *pDevice);
        galvan_vk_load_pipeline_cache(*pDevice);
        uint32_t qfam = (src->queueCreateInfoCount > 0 && src->pQueueCreateInfos)
                            ? src->pQueueCreateInfos[0].queueFamilyIndex : 0u;
        galvan_vk_fg_on_device_created(g_vk_instance, phys, *pDevice, qfam, g_host_gipa, g_host_gdpa);
        const VkPhysicalDeviceFeatures *ef = src->pEnabledFeatures;
        for (const VkBaseInStructure *pn = (const VkBaseInStructure *)src->pNext; !ef && pn; pn = pn->pNext)
            if (pn->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2)
                ef = &((const VkPhysicalDeviceFeatures2 *)pn)->features;
        g_vk_has_aniso = ef && ef->samplerAnisotropy;
        VkPhysicalDeviceProperties pp;
        if (g_hvk.GetPhysicalDeviceProperties) g_hvk.GetPhysicalDeviceProperties(phys, &pp);
        g_vk_max_aniso = pp.limits.maxSamplerAnisotropy;
    }
    VKLOG("vkCreateDevice(exts=%u) -> %d (dev=%p)", out_n, (int)res, (void *)*pDevice);
    galvan_jit_trace_printf("[VK-DIAG] vkCreateDevice(in_exts=%u out_exts=%u) -> %d dev=%p\n",
        src->enabledExtensionCount, out_n, (int)res, (void *)*pDevice);
    {
        char extbuf[1024];
        size_t pos = 0;
        for (uint32_t i = 0; i < out_n && pos + 64 < sizeof(extbuf); i++) {
            pos += (size_t)snprintf(extbuf + pos, sizeof(extbuf) - pos, "%s%s", i ? "," : "", exts[i]);
        }
        galvan_jit_trace_printf("[VK-DIAG] DeviceExts: %s\n", extbuf);
        const VkPhysicalDeviceFeatures *f = ci.pEnabledFeatures;
        if (!f) {
            const VkBaseInStructure *pn = (const VkBaseInStructure *)ci.pNext;
            while (pn) {
                if (pn->sType == VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_FEATURES_2) {
                    f = &((const VkPhysicalDeviceFeatures2 *)pn)->features;
                    break;
                }
                pn = pn->pNext;
            }
        }
        if (f) {
            galvan_jit_trace_printf("[VK-DIAG] DeviceFeats: clipDist=%u depthBounds=%u indepBlend=%u geom=%u tess=%u\n",
                f->shaderClipDistance, f->depthBounds, f->independentBlend, f->geometryShader, f->tessellationShader);
        }
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

static void vk_shim_AllocateMemory(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    const VkMemoryAllocateInfo *pInfo = (const VkMemoryAllocateInfo *)(uintptr_t)ctx->rdx;
    VkDeviceMemory *pMem = (VkDeviceMemory *)(uintptr_t)ctx->r9;
    VkResult res = g_hvk.AllocateMemory ? g_hvk.AllocateMemory(dev, pInfo, NULL, pMem) : VK_ERROR_OUT_OF_DEVICE_MEMORY;
    if (res == VK_SUCCESS && pInfo && pMem && *pMem) {
        pthread_mutex_lock(&g_vk_mem_lock);
        for (int i = 0; i < MAX_VK_MEM_RECS; i++) {
            if (g_vk_mem_recs[i].mem == VK_NULL_HANDLE) {
                g_vk_mem_recs[i].mem = *pMem;
                g_vk_mem_recs[i].alloc_size = pInfo->allocationSize;
                g_vk_mem_recs[i].mapped_ptr = NULL;
                g_vk_mem_recs[i].mapped_size = 0;
                break;
            }
        }
        pthread_mutex_unlock(&g_vk_mem_lock);
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

static void vk_shim_FreeMemory(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    VkDeviceMemory mem = (VkDeviceMemory)(uintptr_t)ctx->rdx;
    void *unmap_p = NULL;
    size_t unmap_s = 0;
    if (mem) {
        pthread_mutex_lock(&g_vk_mem_lock);
        for (int i = 0; i < MAX_VK_MEM_RECS; i++) {
            if (g_vk_mem_recs[i].mem == mem) {
                unmap_p = g_vk_mem_recs[i].mapped_ptr;
                unmap_s = g_vk_mem_recs[i].mapped_size;
                g_vk_mem_recs[i].mem = VK_NULL_HANDLE;
                g_vk_mem_recs[i].alloc_size = 0;
                g_vk_mem_recs[i].mapped_ptr = NULL;
                g_vk_mem_recs[i].mapped_size = 0;
                break;
            }
        }
        pthread_mutex_unlock(&g_vk_mem_lock);
    }
    if (unmap_p && unmap_s > 0) {
        galvan_jit_unmap_region((uint64_t)(uintptr_t)unmap_p, unmap_s);
    }
    if (g_hvk.FreeMemory) g_hvk.FreeMemory(dev, mem, NULL);
    ctx->rax = 0;
}

static void vk_shim_MapMemory(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    VkDeviceMemory mem = (VkDeviceMemory)(uintptr_t)ctx->rdx;
    VkDeviceSize offset = (VkDeviceSize)ctx->r8;
    VkDeviceSize size = (VkDeviceSize)ctx->r9;
    VkMemoryMapFlags flags = (VkMemoryMapFlags)vk_arg(ctx, 4);
    void **ppData = (void **)(uintptr_t)vk_arg(ctx, 5);
    VkResult res = g_hvk.MapMemory ? g_hvk.MapMemory(dev, mem, offset, size, flags, ppData) : VK_ERROR_MEMORY_MAP_FAILED;
    if (res == VK_SUCCESS && ppData && *ppData) {
        size_t map_sz = (size == VK_WHOLE_SIZE || size == 0) ? (16u * 1024u * 1024u) : (size_t)size;
        pthread_mutex_lock(&g_vk_mem_lock);
        for (int i = 0; i < MAX_VK_MEM_RECS; i++) {
            if (g_vk_mem_recs[i].mem == mem) {
                if ((size == VK_WHOLE_SIZE || size == 0) && g_vk_mem_recs[i].alloc_size > offset) {
                    map_sz = (size_t)(g_vk_mem_recs[i].alloc_size - offset);
                }
                g_vk_mem_recs[i].mapped_ptr = *ppData;
                g_vk_mem_recs[i].mapped_size = map_sz;
                break;
            }
        }
        pthread_mutex_unlock(&g_vk_mem_lock);
        galvan_jit_map_region((uint64_t)(uintptr_t)*ppData, map_sz);
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

static void vk_shim_UnmapMemory(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    VkDeviceMemory mem = (VkDeviceMemory)(uintptr_t)ctx->rdx;
    void *unmap_p = NULL;
    size_t unmap_s = 0;
    if (mem) {
        pthread_mutex_lock(&g_vk_mem_lock);
        for (int i = 0; i < MAX_VK_MEM_RECS; i++) {
            if (g_vk_mem_recs[i].mem == mem) {
                unmap_p = g_vk_mem_recs[i].mapped_ptr;
                unmap_s = g_vk_mem_recs[i].mapped_size;
                g_vk_mem_recs[i].mapped_ptr = NULL;
                g_vk_mem_recs[i].mapped_size = 0;
                break;
            }
        }
        pthread_mutex_unlock(&g_vk_mem_lock);
    }
    if (unmap_p && unmap_s > 0) {
        galvan_jit_unmap_region((uint64_t)(uintptr_t)unmap_p, unmap_s);
    }
    if (g_hvk.UnmapMemory) g_hvk.UnmapMemory(dev, mem);
    ctx->rax = 0;
}



static _Atomic int g_q_aniso = -1;      /* -1 = leave the engine's choice */
static _Atomic int g_q_lod_x100 = 0;
static _Atomic int g_q_vsync = 0;
static _Atomic int g_vk_fps_cap = 0;

void galvan_vk_bridge_set_quality(int aniso, float lod_bias, int vsync) {
    if (lod_bias < -1.0f) lod_bias = -1.0f;
    if (lod_bias > 2.0f) lod_bias = 2.0f;
    atomic_store(&g_q_aniso, aniso);
    atomic_store(&g_q_lod_x100, (int)(lod_bias * 100.0f));
    atomic_store(&g_q_vsync, vsync);
}

static void vk_shim_CreateSampler(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    const VkSamplerCreateInfo *src = (const VkSamplerCreateInfo *)(uintptr_t)ctx->rdx;
    VkSampler *out = (VkSampler *)(uintptr_t)ctx->r9;
    if (!dev || !src || !out) { ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED; return; }
    VkSamplerCreateInfo ci = *src;
    /* leave compare, unnormalised and reduction samplers exactly as the engine made them */
    if (!ci.compareEnable && !ci.unnormalizedCoordinates && !ci.pNext && ci.maxLod > 0.25f) {
        ci.mipLodBias += (float)atomic_load(&g_q_lod_x100) / 100.0f;
        int a = atomic_load(&g_q_aniso);
        if (a == 1) ci.anisotropyEnable = VK_FALSE;
        else if (a > 1 && g_vk_has_aniso && ci.magFilter == VK_FILTER_LINEAR && ci.minFilter == VK_FILTER_LINEAR) {
            ci.anisotropyEnable = VK_TRUE;
            ci.maxAnisotropy = ((float)a < g_vk_max_aniso) ? (float)a : g_vk_max_aniso;
        }
    }
    ctx->rax = (uint64_t)(int64_t)(g_hvk.CreateSampler ? g_hvk.CreateSampler(dev, &ci, NULL, out) : VK_ERROR_INITIALIZATION_FAILED);
}

static uint32_t g_vk_shader_logs = 0;

static void vk_shim_CreateShaderModule(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    const VkShaderModuleCreateInfo *ci = (const VkShaderModuleCreateInfo *)(uintptr_t)ctx->rdx;
    VkShaderModule *pMod = (VkShaderModule *)(uintptr_t)ctx->r9;
    if (!dev || !ci || !pMod) { ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED; return; }
    VkResult res = g_hvk.CreateShaderModule ? g_hvk.CreateShaderModule(dev, ci, NULL, pMod) : VK_ERROR_INITIALIZATION_FAILED;
    if (g_vk_shader_logs < 3 && ci->pCode && ci->codeSize >= 20) {
        g_vk_shader_logs++;
        const uint32_t *w = ci->pCode;
        uint32_t wc = (uint32_t)(ci->codeSize / 4);
        char caps[256] = {0};
        size_t cpos = 0;
        char exts_s[256] = {0};
        size_t epos = 0;
        char entry_s[64] = {0};
        for (uint32_t idx = 5; idx < wc && idx < 300; ) {
            uint32_t op = w[idx] & 0xFFFFu;
            uint32_t cnt = w[idx] >> 16;
            if (cnt == 0) break;
            if (op == 17u && cnt >= 2 && idx + 1 < wc && cpos + 12 < sizeof(caps)) { /* OpCapability */
                cpos += (size_t)snprintf(caps + cpos, sizeof(caps) - cpos, "%s%u", cpos ? "," : "", w[idx + 1]);
            } else if (op == 10u && cnt >= 2 && idx + 1 < wc && epos + 48 < sizeof(exts_s)) { /* OpExtension */
                epos += (size_t)snprintf(exts_s + epos, sizeof(exts_s) - epos, "%s%s", epos ? "," : "", (const char *)&w[idx + 1]);
            } else if (op == 15u && cnt >= 4 && idx + 3 < wc) { /* OpEntryPoint */
                snprintf(entry_s, sizeof(entry_s), "%s", (const char *)&w[idx + 3]);
                break;
            }
            idx += cnt;
        }
        galvan_jit_trace_printf("[VK-DIAG] ShaderMod #%u: res=%d size=%zu ver=0x%x caps=[%s] exts=[%s] entry=%s\n",
            g_vk_shader_logs, (int)res, ci->codeSize, w[1], caps, exts_s, entry_s);
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

static uint32_t g_vk_pipe_fail_logs = 0;
static uint32_t g_vk_pipe_ok_count = 0;

static void vk_shim_CreateGraphicsPipelines(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    VkPipelineCache cache = (VkPipelineCache)(uintptr_t)ctx->rdx;
    uint32_t count = (uint32_t)ctx->r8;
    const VkGraphicsPipelineCreateInfo *pInfos = (const VkGraphicsPipelineCreateInfo *)(uintptr_t)ctx->r9;
    const VkAllocationCallbacks *pAlloc = (const VkAllocationCallbacks *)(uintptr_t)vk_arg(ctx, 4);
    VkPipeline *pPipelines = (VkPipeline *)(uintptr_t)vk_arg(ctx, 5);

    if (!dev || !pInfos || !pPipelines || count == 0) {
        ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED;
        return;
    }

    /* v12.4.0: Guard against NULL/uninitialized pipeline fields from async UE5 PSO workers (prevents Turnip fault_addr=0x14 crash) */
    for (uint32_t k = 0; k < count; k++) {
        const VkGraphicsPipelineCreateInfo *ci = &pInfos[k];
        int bad = (ci->layout == VK_NULL_HANDLE || ci->stageCount == 0 || ci->stageCount > 16 || !ci->pStages);
        if (!bad) {
            for (uint32_t j = 0; j < ci->stageCount; j++) {
                if (ci->pStages[j].module == VK_NULL_HANDLE || !ci->pStages[j].pName) {
                    bad = 1;
                    break;
                }
            }
        }
        if (bad) {
            for (uint32_t z = 0; z < count; z++) pPipelines[z] = VK_NULL_HANDLE;
            galvan_jit_trace_printf("[VK-GUARD] Blocked invalid vkCreateGraphicsPipelines[%u/%u] layout=%p stages=%u pStages=%p\n",
                k, count, (void *)ci->layout, ci->stageCount, (void *)ci->pStages);
            ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED;
            return;
        }
    }

    /* v3.12: Adreno 735 does not enable depthBounds feature; strip VK_DYNAMIC_STATE_DEPTH_BOUNDS (5) */
    VkGraphicsPipelineCreateInfo ci_sanitized[8];
    VkPipelineDynamicStateCreateInfo dyn_copies[8];
    VkDynamicState dyn_states[8][32];
    VkPipelineDepthStencilStateCreateInfo ds_copies[8];
    const VkGraphicsPipelineCreateInfo *call_infos = pInfos;

    if (count <= 8) {
        for (uint32_t k = 0; k < count; k++) {
            ci_sanitized[k] = pInfos[k];
            if (ci_sanitized[k].pDynamicState &&
                ci_sanitized[k].pDynamicState->dynamicStateCount > 0 &&
                ci_sanitized[k].pDynamicState->pDynamicStates) {
                dyn_copies[k] = *ci_sanitized[k].pDynamicState;
                uint32_t out_d = 0;
                for (uint32_t i = 0; i < dyn_copies[k].dynamicStateCount && out_d < 32; i++) {
                    VkDynamicState ds = dyn_copies[k].pDynamicStates[i];
                    if (ds == VK_DYNAMIC_STATE_DEPTH_BOUNDS) continue;
                    dyn_states[k][out_d++] = ds;
                }
                dyn_copies[k].dynamicStateCount = out_d;
                dyn_copies[k].pDynamicStates = dyn_states[k];
                ci_sanitized[k].pDynamicState = &dyn_copies[k];
            }
            if (ci_sanitized[k].pDepthStencilState && ci_sanitized[k].pDepthStencilState->depthBoundsTestEnable) {
                ds_copies[k] = *ci_sanitized[k].pDepthStencilState;
                ds_copies[k].depthBoundsTestEnable = VK_FALSE;
                ci_sanitized[k].pDepthStencilState = &ds_copies[k];
            }
        }
        call_infos = ci_sanitized;
    }

    /* v12.4.1: Validate required sub-structs + serialize + SIGSEGV recovery shield for Turnip Adventure shaders */
    for (uint32_t k = 0; k < count; k++) {
        const VkGraphicsPipelineCreateInfo *ci = &call_infos[k];
        if (!ci->pVertexInputState || !ci->pInputAssemblyState || !ci->pRasterizationState ||
            (ci->renderPass == VK_NULL_HANDLE && !ci->pNext)) {
            for (uint32_t z = 0; z < count; z++) pPipelines[z] = VK_NULL_HANDLE;
            galvan_jit_trace_printf("[VK-GUARD] Blocked incomplete graphics PSO[%u/%u] vi=%p ia=%p rs=%p rp=%p pNext=%p\n",
                k, count, (const void *)ci->pVertexInputState, (const void *)ci->pInputAssemblyState,
                (const void *)ci->pRasterizationState, (void *)ci->renderPass, ci->pNext);
            ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED;
            return;
        }
    }
    VkPipelineCache use_cache = (g_vk_pipe_cache != VK_NULL_HANDLE) ? g_vk_pipe_cache : cache;
    int lock_cache = (use_cache == g_vk_pipe_cache && g_vk_pipe_cache != VK_NULL_HANDLE);
    if (lock_cache) pthread_mutex_lock(&g_vk_cache_lock);
    VkResult res = VK_ERROR_INITIALIZATION_FAILED;
    if (g_hvk.CreateGraphicsPipelines) {
        if (sigsetjmp(g_vk_pso_jmp, 0) == 0) {
            g_vk_pso_in_call = 1;
            res = g_hvk.CreateGraphicsPipelines(dev, use_cache, count, call_infos, NULL, pPipelines);
            g_vk_pso_in_call = 0;
        } else {
            g_vk_pso_in_call = 0;
            if (g_vk_fallback_gfx_pipe != VK_NULL_HANDLE) {
                for (uint32_t z = 0; z < count; z++) pPipelines[z] = g_vk_fallback_gfx_pipe;
                res = VK_SUCCESS;
                static uint32_t g_rec_cnt = 0;
                g_rec_cnt++;
                if (g_rec_cnt <= 8) {
                    galvan_jit_trace_printf("[VK-RECOVER #%u] Caught Turnip SIGSEGV in vkCreateGraphicsPipelines -> substituted fallback PSO (VK_SUCCESS)\n", g_rec_cnt);
                }
            } else {
                for (uint32_t z = 0; z < count; z++) pPipelines[z] = VK_NULL_HANDLE;
                res = VK_ERROR_INITIALIZATION_FAILED;
            }
        }
    }
    if (lock_cache) pthread_mutex_unlock(&g_vk_cache_lock);
    if (res == VK_SUCCESS) {
        if (g_vk_fallback_gfx_pipe == VK_NULL_HANDLE && pPipelines[0] != VK_NULL_HANDLE) {
            g_vk_fallback_gfx_pipe = pPipelines[0];
        }
        g_vk_pipe_ok_count += count;
        if (g_vk_pipe_ok_count == count || (g_vk_pipe_ok_count % 200) == 0) {
            galvan_jit_trace_printf("[VK-DIAG] vkCreateGraphicsPipelines SUCCESS! total_ok=%u (handle=%p)\n",
                g_vk_pipe_ok_count, (void *)pPipelines[0]);
        }
        /* v5.5: defer pipeline cache save until Frame #3 to avoid 10x 73MB boot stalls */
        ctx->rax = (uint64_t)(int64_t)VK_SUCCESS;
        return;
    }

    if (res != VK_SUCCESS && g_vk_pipe_fail_logs < 3) {
        g_vk_pipe_fail_logs++;
        const VkGraphicsPipelineCreateInfo *ci = &pInfos[0];
        const VkBaseInStructure *pn = (const VkBaseInStructure *)ci->pNext;
        int pn_sType = pn ? (int)pn->sType : 0;
        galvan_jit_trace_printf(
            "[VK-DIAG] vkCreateGraphicsPipelines FAIL #%u: res=%d count=%u cache=%p pAlloc=%p pPipelines=%p flags=0x%x stages=%u rp=%p subpass=%u layout=%p pNext=%p(sType=%d)\n",
            g_vk_pipe_fail_logs, (int)res, count, (void *)cache, (const void *)pAlloc, (void *)pPipelines,
            (unsigned)ci->flags, ci->stageCount, (void *)ci->renderPass, ci->subpass, (void *)ci->layout,
            ci->pNext, pn_sType);
        for (uint32_t i = 0; i < ci->stageCount && i < 6 && ci->pStages; i++) {
            const VkPipelineShaderStageCreateInfo *st = &ci->pStages[i];
            galvan_jit_trace_printf("  stage[%u]: stage=0x%x flags=0x%x mod=%p name=%s spec=%p\n",
                i, (unsigned)st->stage, (unsigned)st->flags, (void *)st->module,
                st->pName ? st->pName : "(null)", (const void *)st->pSpecializationInfo);
        }
        if (ci->pRasterizationState) {
            const VkPipelineRasterizationStateCreateInfo *rs = ci->pRasterizationState;
            galvan_jit_trace_printf("  rast: poly=%d cull=0x%x depthClamp=%u discard=%u pNext=%p\n",
                (int)rs->polygonMode, (unsigned)rs->cullMode, rs->depthClampEnable, rs->rasterizerDiscardEnable, rs->pNext);
        }
        if (ci->pColorBlendState) {
            const VkPipelineColorBlendStateCreateInfo *cb = ci->pColorBlendState;
            galvan_jit_trace_printf("  blend: attach=%u logicOp=%u pNext=%p\n",
                cb->attachmentCount, cb->logicOpEnable, cb->pNext);
        }
        if (ci->pMultisampleState) {
            const VkPipelineMultisampleStateCreateInfo *ms = ci->pMultisampleState;
            galvan_jit_trace_printf("  msaa: samples=0x%x sampleShading=%u\n",
                (unsigned)ms->rasterizationSamples, ms->sampleShadingEnable);
        }
        if (ci->pVertexInputState) {
            const VkPipelineVertexInputStateCreateInfo *vi = ci->pVertexInputState;
            galvan_jit_trace_printf("  vtx: binds=%u attrs=%u pNext=%p\n",
                vi->vertexBindingDescriptionCount, vi->vertexAttributeDescriptionCount, vi->pNext);
        }
        if (ci->pInputAssemblyState) {
            galvan_jit_trace_printf("  ia: topo=%d restart=%u\n",
                (int)ci->pInputAssemblyState->topology, ci->pInputAssemblyState->primitiveRestartEnable);
        }
        if (ci->pViewportState) {
            galvan_jit_trace_printf("  vp: vps=%u scs=%u\n",
                ci->pViewportState->viewportCount, ci->pViewportState->scissorCount);
        }
        if (ci->pDepthStencilState) {
            const VkPipelineDepthStencilStateCreateInfo *ds = ci->pDepthStencilState;
            galvan_jit_trace_printf("  ds: test=%u write=%u op=%d bounds=%u stencil=%u\n",
                ds->depthTestEnable, ds->depthWriteEnable, (int)ds->depthCompareOp,
                ds->depthBoundsTestEnable, ds->stencilTestEnable);
        }
        if (ci->pDynamicState) {
            char dbuf[128] = {0};
            size_t dp = 0;
            for (uint32_t i = 0; i < ci->pDynamicState->dynamicStateCount && i < 16 && ci->pDynamicState->pDynamicStates; i++) {
                dp += (size_t)snprintf(dbuf + dp, sizeof(dbuf) - dp, "%s%d", i ? "," : "", (int)ci->pDynamicState->pDynamicStates[i]);
            }
            galvan_jit_trace_printf("  dyn: count=%u states=[%s]\n", ci->pDynamicState->dynamicStateCount, dbuf);
        }
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

static void vk_shim_CreateComputePipelines(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    VkPipelineCache cache = (VkPipelineCache)(uintptr_t)ctx->rdx;
    uint32_t count = (uint32_t)ctx->r8;
    const VkComputePipelineCreateInfo *pInfos = (const VkComputePipelineCreateInfo *)(uintptr_t)ctx->r9;
    VkPipeline *pPipelines = (VkPipeline *)(uintptr_t)vk_arg(ctx, 5);
    if (!dev || !pInfos || !pPipelines || count == 0) {
        ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED;
        return;
    }
    for (uint32_t k = 0; k < count; k++) {
        if (pInfos[k].layout == VK_NULL_HANDLE || pInfos[k].stage.module == VK_NULL_HANDLE || !pInfos[k].stage.pName) {
            for (uint32_t z = 0; z < count; z++) pPipelines[z] = VK_NULL_HANDLE;
            galvan_jit_trace_printf("[VK-GUARD] Blocked invalid vkCreateComputePipelines[%u/%u]\n", k, count);
            ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED;
            return;
        }
    }
    static uint32_t g_vk_comp_ok_count = 0;
    VkPipelineCache use_cache = (g_vk_pipe_cache != VK_NULL_HANDLE) ? g_vk_pipe_cache : cache;
    int lock_cache = (use_cache == g_vk_pipe_cache && g_vk_pipe_cache != VK_NULL_HANDLE);
    if (lock_cache) pthread_mutex_lock(&g_vk_cache_lock);
    VkResult res = VK_ERROR_INITIALIZATION_FAILED;
    if (g_hvk.CreateComputePipelines) {
        if (sigsetjmp(g_vk_pso_jmp, 0) == 0) {
            g_vk_pso_in_call = 1;
            res = g_hvk.CreateComputePipelines(dev, use_cache, count, pInfos, NULL, pPipelines);
            g_vk_pso_in_call = 0;
        } else {
            g_vk_pso_in_call = 0;
            if (g_vk_fallback_comp_pipe != VK_NULL_HANDLE) {
                for (uint32_t z = 0; z < count; z++) pPipelines[z] = g_vk_fallback_comp_pipe;
                res = VK_SUCCESS;
                galvan_jit_trace_printf("[VK-RECOVER] Caught Turnip SIGSEGV in vkCreateComputePipelines -> fallback PSO (VK_SUCCESS)\n");
            } else {
                for (uint32_t z = 0; z < count; z++) pPipelines[z] = VK_NULL_HANDLE;
                res = VK_ERROR_INITIALIZATION_FAILED;
            }
        }
    }
    if (lock_cache) pthread_mutex_unlock(&g_vk_cache_lock);
    if (res == VK_SUCCESS) {
        if (g_vk_fallback_comp_pipe == VK_NULL_HANDLE && pPipelines[0] != VK_NULL_HANDLE) {
            g_vk_fallback_comp_pipe = pPipelines[0];
        }
        g_vk_comp_ok_count += count;
        if (g_vk_comp_ok_count == count || (g_vk_comp_ok_count % 200) == 0) {
            galvan_jit_trace_printf("[VK-DIAG] vkCreateComputePipelines SUCCESS! total_comp=%u (ue5_cache=%p)\n",
                g_vk_comp_ok_count, (void *)cache);
        }
        /* v5.5: defer pipeline cache save until Frame #3 to avoid 10x 73MB boot stalls */
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

static void vk_shim_DestroyPipeline(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    VkPipeline pipe = (VkPipeline)(uintptr_t)ctx->rdx;
    if (pipe == VK_NULL_HANDLE || pipe == g_vk_fallback_gfx_pipe || pipe == g_vk_fallback_comp_pipe) {
        ctx->rax = 0;
        return;
    }
    if (g_hvk.DestroyPipeline && dev) g_hvk.DestroyPipeline(dev, pipe, NULL);
    ctx->rax = 0;
}

static void vk_shim_CreateSwapchainKHR(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    const VkSwapchainCreateInfoKHR *src = (const VkSwapchainCreateInfoKHR *)(uintptr_t)ctx->rdx;
    VkSwapchainKHR *pSwapchain = (VkSwapchainKHR *)(uintptr_t)ctx->r9;
    if (!dev || !src || !pSwapchain) {
        ctx->rax = (uint64_t)(int64_t)VK_ERROR_INITIALIZATION_FAILED;
        return;
    }
    VkSwapchainCreateInfoKHR ci = *src;
    VkSurfaceCapabilitiesKHR caps;
    memset(&caps, 0, sizeof(caps));
    if (g_vk_phys && ci.surface &&
        g_hvk.GetPhysicalDeviceSurfaceCapabilitiesKHR && g_hvk.GetPhysicalDeviceSurfaceCapabilitiesKHR(g_vk_phys, ci.surface, &caps) == VK_SUCCESS) {
        if (caps.minImageExtent.width > 0 && ci.imageExtent.width < caps.minImageExtent.width)
            ci.imageExtent.width = caps.minImageExtent.width;
        if (caps.maxImageExtent.width > 0 && ci.imageExtent.width > caps.maxImageExtent.width)
            ci.imageExtent.width = caps.maxImageExtent.width;
        if (caps.minImageExtent.height > 0 && ci.imageExtent.height < caps.minImageExtent.height)
            ci.imageExtent.height = caps.minImageExtent.height;
        if (caps.maxImageExtent.height > 0 && ci.imageExtent.height > caps.maxImageExtent.height)
            ci.imageExtent.height = caps.maxImageExtent.height;
        if (ci.minImageCount < caps.minImageCount)
            ci.minImageCount = caps.minImageCount;
        if (caps.maxImageCount > 0 && ci.minImageCount > caps.maxImageCount)
            ci.minImageCount = caps.maxImageCount;
        if (ci.preTransform == 0 || !(ci.preTransform & caps.supportedTransforms))
            ci.preTransform = caps.currentTransform;
        if (ci.compositeAlpha == 0 || !(ci.compositeAlpha & caps.supportedCompositeAlpha)) {
            if (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR)
                ci.compositeAlpha = VK_COMPOSITE_ALPHA_OPAQUE_BIT_KHR;
            else if (caps.supportedCompositeAlpha & VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR)
                ci.compositeAlpha = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR;
            else if (caps.supportedCompositeAlpha)
                ci.compositeAlpha = (VkCompositeAlphaFlagBitsKHR)(caps.supportedCompositeAlpha & (~caps.supportedCompositeAlpha + 1u));
        }
    }
    /* v12.1.0: Use FIFO when 2x FrameGen is active so SurfaceFlinger displays every generated frame instead of dropping in MAILBOX! */
    if (atomic_load(&g_q_vsync) || galvan_vk_fg_is_enabled()) {
        ci.presentMode = VK_PRESENT_MODE_FIFO_KHR;
    } else if (g_vk_phys && ci.surface) {
        uint32_t pm_cnt = 0;
        VkPresentModeKHR pms[8];
        if (g_hvk.GetPhysicalDeviceSurfacePresentModesKHR && g_hvk.GetPhysicalDeviceSurfacePresentModesKHR(g_vk_phys, ci.surface, &pm_cnt, NULL) == VK_SUCCESS && pm_cnt > 0) {
            if (pm_cnt > 8) pm_cnt = 8;
            if (g_hvk.GetPhysicalDeviceSurfacePresentModesKHR(g_vk_phys, ci.surface, &pm_cnt, pms) == VK_SUCCESS) {
                for (uint32_t i = 0; i < pm_cnt; i++) {
                    if (pms[i] == VK_PRESENT_MODE_MAILBOX_KHR) { ci.presentMode = VK_PRESENT_MODE_MAILBOX_KHR; break; }
                    if (pms[i] == VK_PRESENT_MODE_IMMEDIATE_KHR) { ci.presentMode = VK_PRESENT_MODE_IMMEDIATE_KHR; }
                }
            }
        }
    }
    /* v11.8.0: Enable transfer usage + >=3 swapchain images for Vulkan GSR/FSR1 + 2x FrameGen */
    int has_transfer = 0;
    if ((caps.supportedUsageFlags & (VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)) ==
        (VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT)) {
        ci.imageUsage |= (VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT);
        has_transfer = 1;
    }
    uint32_t want_imgs = galvan_vk_fg_is_enabled() ? 4u : 3u;
    if (ci.minImageCount < want_imgs && (caps.maxImageCount == 0 || caps.maxImageCount >= want_imgs)) {
        ci.minImageCount = want_imgs;
    }
    VkResult res = g_hvk.CreateSwapchainKHR ? g_hvk.CreateSwapchainKHR(dev, &ci, NULL, pSwapchain) : VK_ERROR_INITIALIZATION_FAILED;
    if (res == VK_SUCCESS && *pSwapchain) {
        galvan_vk_fg_on_swapchain_created(dev, *pSwapchain, ci.imageExtent.width, ci.imageExtent.height, ci.imageFormat, has_transfer);
    }
    galvan_jit_trace_printf("[VK-DIAG] vkCreateSwapchainKHR: req=%ux%u->%ux%u fmt=%d imgs=%u preT=0x%x alpha=0x%x mode=%d xfer=%d -> res=%d (caps=%ux%u curT=0x%x)\n",
        src->imageExtent.width, src->imageExtent.height,
        ci.imageExtent.width, ci.imageExtent.height,
        (int)ci.imageFormat, ci.minImageCount, (unsigned)ci.preTransform, (unsigned)ci.compositeAlpha,
        (int)ci.presentMode, has_transfer, (int)res, caps.currentExtent.width, caps.currentExtent.height, (unsigned)caps.currentTransform);
    ctx->rax = (uint64_t)(int64_t)res;
}

static void vk_shim_DestroySwapchainKHR(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    VkSwapchainKHR sc = (VkSwapchainKHR)(uintptr_t)ctx->rdx;
    galvan_vk_fg_on_swapchain_destroyed(sc);
    if (dev && sc && g_hvk.DestroySwapchainKHR) g_hvk.DestroySwapchainKHR(dev, sc, NULL);
    ctx->rax = 0;
}

static uint32_t g_vk_qpr_synth_logs = 0;

static void vk_shim_GetQueryPoolResults(GalvanCpuContext *ctx) {
    VkDevice dev = (VkDevice)(uintptr_t)ctx->rcx;
    VkQueryPool pool = (VkQueryPool)(uintptr_t)ctx->rdx;
    uint32_t firstQuery = (uint32_t)ctx->r8;
    uint32_t queryCount = (uint32_t)ctx->r9;
    size_t dataSize = (size_t)vk_arg(ctx, 4);
    void *pData = (void *)(uintptr_t)vk_arg(ctx, 5);
    VkDeviceSize stride = (VkDeviceSize)vk_arg(ctx, 6);
    VkQueryResultFlags flags = (VkQueryResultFlags)vk_arg(ctx, 7);

    if (!dev || !pool || !pData || dataSize == 0) {
        ctx->rax = (uint64_t)(int64_t)VK_SUCCESS;
        return;
    }

    VkResult res = g_hvk.GetQueryPoolResults ? g_hvk.GetQueryPoolResults(dev, pool, firstQuery, queryCount, dataSize, pData, stride, flags) : VK_SUCCESS;
    if (res == VK_SUCCESS) {
        ctx->rax = (uint64_t)(int64_t)VK_SUCCESS;
        return;
    }

    if (res == VK_NOT_READY && atomic_load(&g_vk_present_count) < 5ULL) {
        /* v6.0: Only sync GPU on first 5 boot frames; skip full pipeline flush in gameplay for much lower frame time & higher FPS! */
        if (g_hvk.DeviceWaitIdle) g_hvk.DeviceWaitIdle(dev);
        res = g_hvk.GetQueryPoolResults ? g_hvk.GetQueryPoolResults(dev, pool, firstQuery, queryCount, dataSize, pData, stride, flags) : VK_SUCCESS;
        if (res == VK_SUCCESS) {
            ctx->rax = (uint64_t)(int64_t)VK_SUCCESS;
            return;
        }
    }
    if (res == VK_NOT_READY) {
        if (g_vk_qpr_synth_logs < 5) {
            g_vk_qpr_synth_logs++;
            galvan_jit_trace_printf("[VK-DIAG] vkGetQueryPoolResults NOT_READY #%u -> synthesizing ready (first=%u cnt=%u sz=%zu stride=%llu flags=0x%x)\n",
                g_vk_qpr_synth_logs, firstQuery, queryCount, dataSize, (unsigned long long)stride, (unsigned)flags);
        }
        memset(pData, 0, dataSize);
        uint8_t *base = (uint8_t *)pData;
        size_t step = (stride > 0) ? (size_t)stride : ((flags & VK_QUERY_RESULT_64_BIT) ? 8u : 4u);
        for (uint32_t i = 0; i < queryCount; i++) {
            size_t off = (size_t)i * step;
            if (flags & VK_QUERY_RESULT_64_BIT) {
                uint64_t one = 1ULL;
                if (off + 8u <= dataSize) memcpy(base + off, &one, 8u);
                if ((flags & VK_QUERY_RESULT_WITH_AVAILABILITY_BIT) && off + 16u <= dataSize)
                    memcpy(base + off + 8u, &one, 8u);
            } else {
                uint32_t one = 1u;
                if (off + 4u <= dataSize) memcpy(base + off, &one, 4u);
                if ((flags & VK_QUERY_RESULT_WITH_AVAILABILITY_BIT) && off + 8u <= dataSize)
                    memcpy(base + off + 4u, &one, 4u);
            }
        }
        ctx->rax = (uint64_t)(int64_t)VK_SUCCESS;
        return;
    }

    ctx->rax = (uint64_t)(int64_t)res;
}


static void vk_shim_QueueSubmit(GalvanCpuContext *ctx) {
    VkQueue queue = (VkQueue)(uintptr_t)ctx->rcx;
    uint32_t submitCount = (uint32_t)ctx->rdx;
    const VkSubmitInfo *pSubmits = (const VkSubmitInfo *)(uintptr_t)ctx->r8;
    VkFence fence = (VkFence)(uintptr_t)ctx->r9;
    VkResult res = g_hvk.QueueSubmit ? g_hvk.QueueSubmit(queue, submitCount, pSubmits, fence) : VK_ERROR_DEVICE_LOST;
    if (res != VK_SUCCESS) {
        galvan_jit_trace_printf("[VK-ERROR +%05.1fs] vkQueueSubmit failed! res=%d submits=%u fence=%p\n",
            vk_now_sec(), (int)res, submitCount, (void *)fence);
        if (res == VK_ERROR_DEVICE_LOST && g_vk_device && g_host_gdpa) {
            PFN_vkGetDeviceFaultInfoEXT pfnFault =
                (PFN_vkGetDeviceFaultInfoEXT)g_host_gdpa(g_vk_device, "vkGetDeviceFaultInfoEXT");
            if (pfnFault) {
                VkDeviceFaultCountsEXT counts;
                memset(&counts, 0, sizeof(counts));
                counts.sType = VK_STRUCTURE_TYPE_DEVICE_FAULT_COUNTS_EXT;
                if (pfnFault(g_vk_device, &counts, NULL) == VK_SUCCESS) {
                    VkDeviceFaultInfoEXT info;
                    memset(&info, 0, sizeof(info));
                    info.sType = VK_STRUCTURE_TYPE_DEVICE_FAULT_INFO_EXT;
                    VkDeviceFaultAddressInfoEXT addrs[8];
                    VkDeviceFaultVendorInfoEXT vendors[8];
                    if (counts.addressInfoCount > 8) counts.addressInfoCount = 8;
                    if (counts.vendorInfoCount > 8) counts.vendorInfoCount = 8;
                    counts.vendorBinarySize = 0;
                    info.pAddressInfos = counts.addressInfoCount ? addrs : NULL;
                    info.pVendorInfos  = counts.vendorInfoCount ? vendors : NULL;
                    if (pfnFault(g_vk_device, &counts, &info) == VK_SUCCESS) {
                        galvan_jit_trace_printf("[VK-FAULT] desc='%s' addrs=%u vendors=%u\n",
                            info.description, counts.addressInfoCount, counts.vendorInfoCount);
                        for (uint32_t i = 0; i < counts.addressInfoCount; i++) {
                            galvan_jit_trace_printf("  fault_addr[%u]: type=%d gpuVA=0x%llx prec=0x%llx\n",
                                i, (int)addrs[i].addressType,
                                (unsigned long long)addrs[i].reportedAddress,
                                (unsigned long long)addrs[i].addressPrecision);
                        }
                        for (uint32_t i = 0; i < counts.vendorInfoCount; i++) {
                            galvan_jit_trace_printf("  vendor[%u]: '%s' code=0x%llx data=0x%llx\n",
                                i, vendors[i].description,
                                (unsigned long long)vendors[i].vendorFaultCode,
                                (unsigned long long)vendors[i].vendorFaultData);
                        }
                    }
                }
            }
        }
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

/* g_vk_fps_cap declared earlier */ /* v6.3: Unlocked MAX FPS by default */
static _Atomic int g_vk_auto_skip_intro = 1;
static _Atomic uint32_t g_vk_frametime_us = 0;
static uint64_t g_vk_last_present_ns = 0;

void galvan_vk_bridge_set_fps_cap(int cap) {
    /* v12.1.0: Unlocked FPS cap (0 = Max/unlocked, or 30/45/60/90/120) */
    if (cap < 0 || cap > 144) cap = 60;
    atomic_store(&g_vk_fps_cap, cap);
}
void galvan_vk_bridge_set_auto_skip(int enabled) {
    atomic_store(&g_vk_auto_skip_intro, enabled ? 1 : 0);
}
float galvan_vk_bridge_get_frametime_ms(void) {
    return (float)atomic_load(&g_vk_frametime_us) / 1000.0f;
}

static uint64_t vk_now_ns(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (uint64_t)ts.tv_sec * 1000000000ULL + (uint64_t)ts.tv_nsec;
}

static void vk_shim_QueuePresentKHR(GalvanCpuContext *ctx) {
    VkQueue queue = (VkQueue)(uintptr_t)ctx->rcx;
    const VkPresentInfoKHR *pPresentInfo = (const VkPresentInfoKHR *)(uintptr_t)ctx->rdx;
    if (!queue || !pPresentInfo) {
        ctx->rax = (uint64_t)(int64_t)VK_ERROR_DEVICE_LOST;
        return;
    }
    PFN_vkQueuePresentKHR real_pres = g_hvk.QueuePresentKHR ? g_hvk.QueuePresentKHR : vkQueuePresentKHR;
    VkResult res = galvan_vk_fg_present(queue, pPresentInfo, real_pres, galvan_vk_bridge_get_frametime_ms(), (uint64_t)atomic_load(&g_vk_present_count));
    if (res == VK_SUCCESS || res == VK_SUBOPTIMAL_KHR) {
        /* v5.7: Pipelined present (no per-frame vkQueueWaitIdle stall) -> higher FPS on Adreno 735 */
        uint64_t n = (uint64_t)atomic_fetch_add(&g_vk_present_count, 1) + 1ULL;
        if (n <= 15 || n == 20 || n == 30 || (n % 30ULL) == 0) {
            galvan_jit_trace_printf("[VK-PRESENT +%05.1fs] UE5 Live Frame #%llu presented! raw_res=%d\n",
                vk_now_sec(), (unsigned long long)n, (int)res);
        }
        /* v6.0: Exact frame time + optional 30/60 FPS limiter */
        uint64_t now_ns = vk_now_ns();
        if (g_vk_last_present_ns > 0ULL && now_ns > g_vk_last_present_ns) {
            int cap = atomic_load(&g_vk_fps_cap);
            if (cap > 0) {
                uint64_t target_ns = 1000000000ULL / (uint64_t)cap;
                uint64_t elapsed_ns = now_ns - g_vk_last_present_ns;
                if (elapsed_ns < target_ns) {
                    uint64_t deadline = g_vk_last_present_ns + target_ns;
                    uint64_t rem = deadline - now_ns;
                    /* v12.0.0: Pure low-power nanosleep (zero busy-spin CPU heat) */
                    if (rem > 500000ULL) {
                        uint64_t sleep_ns = rem - 300000ULL;
                        struct timespec sl;
                        sl.tv_sec = (time_t)(sleep_ns / 1000000000ULL);
                        sl.tv_nsec = (long)(sleep_ns % 1000000000ULL);
                        nanosleep(&sl, NULL);
                    }
                    now_ns = vk_now_ns();
                }
            }
            uint64_t dt_us = (now_ns - g_vk_last_present_ns) / 1000ULL;
            if (dt_us > 500000ULL) dt_us = 500000ULL;
            atomic_store(&g_vk_frametime_us, (uint32_t)dt_us);
        }
        g_vk_last_present_ns = now_ns;

        if (n == 2) {
            galvan_input_push_win32_msg(0x001Cu, 1ULL, 0ULL); /* WM_ACTIVATEAPP (TRUE) */
            galvan_input_push_win32_msg(0x0006u, 1ULL, 0ULL); /* WM_ACTIVATE (WA_ACTIVE) */
            galvan_input_push_win32_msg(0x0007u, 0ULL, 0ULL); /* WM_SETFOCUS */
            galvan_jit_trace_printf("[STAGE-HOOK] Frame #2: Sent WM_ACTIVATE + WM_SETFOCUS\n");
        }
        /* v6.3: 2-stage Hover -> Press -> Release Auto-skip CONTINUE (Frames 40/90/150/240) */
        if (atomic_load(&g_vk_auto_skip_intro)) {
            if (n == 40 || n == 90 || n == 150 || n == 240) {
                int sw = 1356, sh = 610;
                galvan_client_dims(&sw, &sh);
                int cx = (sw > 0 ? sw : 1356) / 2;
                int cy = (int)((sh > 0 ? sh : 610) * 83 / 100);
                uint64_t lp = ((uint64_t)(uint16_t)cx) | (((uint64_t)(uint16_t)cy) << 16);
                galvan_input_set_cursor(cx, cy);
                galvan_input_push_win32_msg(0x0200u, 0ULL, lp); /* Stage 1: Hover CONTINUE first! */
            } else if (n == 42 || n == 92 || n == 152 || n == 242) {
                int sw = 1356, sh = 610;
                galvan_client_dims(&sw, &sh);
                int cx = (sw > 0 ? sw : 1356) / 2;
                int cy = (int)((sh > 0 ? sh : 610) * 83 / 100);
                uint64_t lp = ((uint64_t)(uint16_t)cx) | (((uint64_t)(uint16_t)cy) << 16);
                galvan_input_set_cursor(cx, cy);
                galvan_input_set_key(0x01, 1);
                galvan_input_push_win32_msg(0x0201u, 1ULL, lp); /* Stage 2: LMB DOWN */
                galvan_input_set_key(0x20, 1); /* VK_SPACE */
                galvan_input_push_win32_msg(0x0100u, 0x20ULL, 0x00390001ULL);
                galvan_input_push_win32_msg(0x0102u, 0x20ULL, 0x00390001ULL);
                galvan_input_set_key(0x0D, 1); /* VK_RETURN */
                galvan_input_push_win32_msg(0x0100u, 0x0DULL, 0x001C0001ULL);
                galvan_input_push_win32_msg(0x0102u, 0x0DULL, 0x001C0001ULL);
                GalvanGamepadState gs;
                galvan_input_get_state(&gs);
                if (galvan_input_get_mode() != GALVAN_INPUT_KBM) gs.buttons |= 0x1000u; /* XINPUT A */
                galvan_input_set_state(&gs);
                galvan_jit_trace_printf("[STAGE-HOOK] Frame #%llu: Auto-skip CONTINUE DOWN @ (%d,%d)\n", (unsigned long long)n, cx, cy);
            } else if (n == 48 || n == 98 || n == 158 || n == 248) {
                int sw = 1356, sh = 610;
                galvan_client_dims(&sw, &sh);
                int cx = (sw > 0 ? sw : 1356) / 2;
                int cy = (int)((sh > 0 ? sh : 610) * 83 / 100);
                uint64_t lp = ((uint64_t)(uint16_t)cx) | (((uint64_t)(uint16_t)cy) << 16);
                galvan_input_set_key(0x01, 0);
                galvan_input_push_win32_msg(0x0202u, 0ULL, lp); /* Stage 3: LMB UP */
                galvan_input_set_key(0x20, 0);
                galvan_input_push_win32_msg(0x0101u, 0x20ULL, 0xC0390001ULL);
                galvan_input_set_key(0x0D, 0);
                galvan_input_push_win32_msg(0x0101u, 0x0DULL, 0xC01C0001ULL);
                GalvanGamepadState gs;
                galvan_input_get_state(&gs);
                gs.buttons &= (uint16_t)~0x1000u;
                galvan_input_set_state(&gs);
                galvan_jit_trace_printf("[STAGE-HOOK] Frame #%llu: Auto-skip CONTINUE UP\n", (unsigned long long)n);
            }
        }
        /* v12.0.0: Save pipeline cache once after boot (f#150), NEVER lock 77 MB cache mid-combat (Pause/Exit saves via JNI) */
        if (n == 150 && g_vk_pipe_ok_count > g_vk_last_saved_pipe_cnt) {
            g_vk_last_saved_pipe_cnt = g_vk_pipe_ok_count;
            galvan_vk_bridge_flush_cache_async();
        }
        /* Report VK_SUCCESS to UE5 even on Android ROTATE_90 VK_SUBOPTIMAL_KHR so UE5 never thrashes swapchain */
        ctx->rax = (uint64_t)(int64_t)VK_SUCCESS;
        return;
    } else {
        galvan_jit_trace_printf("[VK-PRESENT] vkQueuePresentKHR error res=%d\n", (int)res);
    }
    ctx->rax = (uint64_t)(int64_t)res;
}

static _Atomic uint32_t g_vk_null_pipe_skips = 0;
static _Atomic uint32_t g_vk_cmd_bind_pipeline_slot = UINT32_MAX;

static void vk_shim_CmdBindPipeline(GalvanCpuContext *ctx) {
    VkCommandBuffer cmd = (VkCommandBuffer)(uintptr_t)ctx->rcx;
    VkPipelineBindPoint bindPoint = (VkPipelineBindPoint)(uint32_t)ctx->rdx;
    VkPipeline pipeline = (VkPipeline)(uintptr_t)ctx->r8;
    if (!cmd || (uintptr_t)pipeline < 0x10000ULL) {
        uint32_t cnt = atomic_fetch_add(&g_vk_null_pipe_skips, 1) + 1;
        if (cnt <= 5 || (cnt % 100u) == 0) {
            galvan_jit_trace_printf("[VK-GUARD] Skipped NULL/invalid VkPipeline (%p) in vkCmdBindPipeline (bindPoint=%u, count=%u) — crash prevented!\n",
                (void *)pipeline, (unsigned)bindPoint, cnt);
        }
        ctx->rax = 0;
        return;
    }
    PFN_vkCmdBindPipeline pfn = g_hvk.CmdBindPipeline ? g_hvk.CmdBindPipeline : vkCmdBindPipeline;
    pfn(cmd, bindPoint, pipeline);
    ctx->rax = 0;
}

static void vk_shim_CmdSetLineWidth(GalvanCpuContext *ctx) {
    if (g_hvk.CmdSetLineWidth) g_hvk.CmdSetLineWidth((VkCommandBuffer)(uintptr_t)ctx->rcx, vk_farg(ctx, 1));
    ctx->rax = 0;
}

static void vk_shim_CmdSetDepthBias(GalvanCpuContext *ctx) {
    if (g_hvk.CmdSetDepthBias) g_hvk.CmdSetDepthBias((VkCommandBuffer)(uintptr_t)ctx->rcx,
                      vk_farg(ctx, 1), vk_farg(ctx, 2), vk_farg(ctx, 3));
    ctx->rax = 0;
}

static void vk_shim_CmdSetDepthBounds(GalvanCpuContext *ctx) {
    if (g_hvk.CmdSetDepthBounds) g_hvk.CmdSetDepthBounds((VkCommandBuffer)(uintptr_t)ctx->rcx,
                        vk_farg(ctx, 1), vk_farg(ctx, 2));
    ctx->rax = 0;
}

/* Generic 12-argument Win64 -> ARM64 AAPCS64 trampoline */
static void vk_shim_generic_slot(GalvanCpuContext *ctx) {
    /* Locate slot by RIP (hook_iat_trampoline does not pass slot directly, so read RIP) */
    /* Wait: ctx->rip may be stale; instead we use per-slot handlers via macro below! */
    (void)ctx;
    ctx->rax = 0;
}

static void dispatch_vk_slot(uint32_t slot, GalvanCpuContext *ctx) {
    if (slot >= g_vk_slot_count || !g_vk_slots[slot].host_fn) {
        ctx->rax = 0;
        return;
    }
    VkGeneric12Fn fn = (VkGeneric12Fn)g_vk_slots[slot].host_fn;
    uint64_t r = fn(
        vk_arg(ctx, 0), vk_arg(ctx, 1), vk_arg(ctx, 2), vk_arg(ctx, 3),
        vk_arg(ctx, 4), vk_arg(ctx, 5), vk_arg(ctx, 6), vk_arg(ctx, 7),
        vk_arg(ctx, 8), vk_arg(ctx, 9), vk_arg(ctx, 10), vk_arg(ctx, 11)
    );
    ctx->rax = r;
}

/* Generate 512 tiny static C dispatchers for dynamic Vulkan thunk slots 0..511 */
#define DEF_VK_SLOT(N) static void vk_slot_##N(GalvanCpuContext *ctx) { dispatch_vk_slot(0##N, ctx); }
#define DEF_VK_8(B) \
    DEF_VK_SLOT(B##0) DEF_VK_SLOT(B##1) DEF_VK_SLOT(B##2) DEF_VK_SLOT(B##3) \
    DEF_VK_SLOT(B##4) DEF_VK_SLOT(B##5) DEF_VK_SLOT(B##6) DEF_VK_SLOT(B##7)
#define DEF_VK_64(P) \
    DEF_VK_8(P##0) DEF_VK_8(P##1) DEF_VK_8(P##2) DEF_VK_8(P##3) \
    DEF_VK_8(P##4) DEF_VK_8(P##5) DEF_VK_8(P##6) DEF_VK_8(P##7)

/* Octal-named slots 000..777 = 512 unique handlers! */
DEF_VK_64(0) DEF_VK_64(1) DEF_VK_64(2) DEF_VK_64(3)
DEF_VK_64(4) DEF_VK_64(5) DEF_VK_64(6) DEF_VK_64(7)

#define REF_VK_SLOT(N) vk_slot_##N,
#define REF_VK_8(B) \
    REF_VK_SLOT(B##0) REF_VK_SLOT(B##1) REF_VK_SLOT(B##2) REF_VK_SLOT(B##3) \
    REF_VK_SLOT(B##4) REF_VK_SLOT(B##5) REF_VK_SLOT(B##6) REF_VK_SLOT(B##7)
#define REF_VK_64(P) \
    REF_VK_8(P##0) REF_VK_8(P##1) REF_VK_8(P##2) REF_VK_8(P##3) \
    REF_VK_8(P##4) REF_VK_8(P##5) REF_VK_8(P##6) REF_VK_8(P##7)

static const GalvanVkHandlerFn g_vk_slot_fns[GALVAN_VK_THUNK_SLOTS] = {
    REF_VK_64(0) REF_VK_64(1) REF_VK_64(2) REF_VK_64(3)
    REF_VK_64(4) REF_VK_64(5) REF_VK_64(6) REF_VK_64(7)
};

static void galvan_fit_extent(VkExtent2D *e) {
    int w, h, sw = 0, sh = 0;
    galvan_client_dims(&w, &h);
    galvan_vulkan_get_surface_dims(&sw, &sh);
    if (e && w > 0 && h > 0 && (w != sw || h != sh)) { e->width = (uint32_t)w; e->height = (uint32_t)h; }
}
static void vk_shim_GetSurfaceCaps(GalvanCpuContext *ctx) {
    VkSurfaceCapabilitiesKHR *out = (VkSurfaceCapabilitiesKHR *)(uintptr_t)ctx->r8;
    VkResult r = g_hvk.GetPhysicalDeviceSurfaceCapabilitiesKHR ? g_hvk.GetPhysicalDeviceSurfaceCapabilitiesKHR((VkPhysicalDevice)(uintptr_t)ctx->rcx, (VkSurfaceKHR)ctx->rdx, out) : VK_ERROR_INITIALIZATION_FAILED;
    if (r == VK_SUCCESS && out) galvan_fit_extent(&out->currentExtent);
    ctx->rax = (uint64_t)(int64_t)r;
}

static GalvanVkHandlerFn find_special_vk_handler(const char *name) {
    if (strcmp(name, "vkGetPhysicalDeviceSurfaceCapabilitiesKHR") == 0) return vk_shim_GetSurfaceCaps;
    if (strcmp(name, "vkGetInstanceProcAddr") == 0) return vk_shim_GetInstanceProcAddr;
    if (strcmp(name, "vkGetDeviceProcAddr") == 0) return vk_shim_GetDeviceProcAddr;
    if (strcmp(name, "vkEnumerateInstanceExtensionProperties") == 0) return vk_shim_EnumerateInstanceExtensionProperties;
    if (strcmp(name, "vkEnumerateDeviceExtensionProperties") == 0) return vk_shim_EnumerateDeviceExtensionProperties;
    if (strcmp(name, "vkCreateInstance") == 0) return vk_shim_CreateInstance;
    if (strcmp(name, "vkDestroyInstance") == 0) return vk_shim_DestroyInstance;
    if (strcmp(name, "vkCreateWin32SurfaceKHR") == 0) return vk_shim_CreateWin32SurfaceKHR;
    if (strcmp(name, "vkGetPhysicalDeviceWin32PresentationSupportKHR") == 0) return vk_shim_GetPhysicalDeviceWin32PresentationSupportKHR;
    if (strcmp(name, "vkCreateDevice") == 0) return vk_shim_CreateDevice;
    if (strcmp(name, "vkAllocateMemory") == 0) return vk_shim_AllocateMemory;
    if (strcmp(name, "vkFreeMemory") == 0) return vk_shim_FreeMemory;
    if (strcmp(name, "vkMapMemory") == 0) return vk_shim_MapMemory;
    if (strcmp(name, "vkUnmapMemory") == 0) return vk_shim_UnmapMemory;
    if (strcmp(name, "vkCreateSampler") == 0) return vk_shim_CreateSampler;
    if (strcmp(name, "vkCreateShaderModule") == 0) return vk_shim_CreateShaderModule;
    if (strcmp(name, "vkCreateGraphicsPipelines") == 0) return vk_shim_CreateGraphicsPipelines;
    if (strcmp(name, "vkDestroyPipeline") == 0) return vk_shim_DestroyPipeline;
    if (strcmp(name, "vkCreateComputePipelines") == 0) return vk_shim_CreateComputePipelines;
    if (strcmp(name, "vkCreateSwapchainKHR") == 0) return vk_shim_CreateSwapchainKHR;
    if (strcmp(name, "vkDestroySwapchainKHR") == 0) return vk_shim_DestroySwapchainKHR;
    if (strcmp(name, "vkQueuePresentKHR") == 0) return vk_shim_QueuePresentKHR;
    if (strcmp(name, "vkQueueSubmit") == 0) return vk_shim_QueueSubmit;
    if (strcmp(name, "vkGetQueryPoolResults") == 0) return vk_shim_GetQueryPoolResults;
    if (strcmp(name, "vkCmdBindPipeline") == 0) return vk_shim_CmdBindPipeline;
    if (strcmp(name, "vkCmdSetLineWidth") == 0) return vk_shim_CmdSetLineWidth;
    if (strcmp(name, "vkCmdSetDepthBias") == 0) return vk_shim_CmdSetDepthBias;
    if (strcmp(name, "vkCmdSetDepthBounds") == 0) return vk_shim_CmdSetDepthBounds;
    return NULL;
}

uint64_t galvan_vk_bridge_get_proc(void *vk_instance, void *vk_device, const char *name) {
    if (!name || !name[0]) return 0;
    (void)vk_shim_generic_slot;

    pthread_mutex_lock(&g_vk_lock);
    ensure_libvulkan();

    /* Check if already registered */
    for (uint32_t i = 0; i < g_vk_slot_count; i++) {
        if (strcmp(g_vk_slots[i].name, name) == 0) {
            uint64_t addr = g_vk_slots[i].thunk_addr;
            pthread_mutex_unlock(&g_vk_lock);
            return addr;
        }
    }

    GalvanVkHandlerFn special = find_special_vk_handler(name);
    void *host_fn = NULL;
    if (!special) {
        if (vk_device && g_host_gdpa) {
            host_fn = (void *)g_host_gdpa((VkDevice)vk_device, name);
        }
        if (!host_fn && vk_instance && g_host_gipa) {
            host_fn = (void *)g_host_gipa((VkInstance)vk_instance, name);
        }
        if (!host_fn && g_vk_device && g_host_gdpa) {
            host_fn = (void *)g_host_gdpa(g_vk_device, name);
        }
        if (!host_fn && g_vk_instance && g_host_gipa) {
            host_fn = (void *)g_host_gipa(g_vk_instance, name);
        }
        if (!host_fn && g_host_gipa) {
            host_fn = (void *)g_host_gipa(VK_NULL_HANDLE, name);
        }
        if (!host_fn && g_libvulkan) {
            host_fn = dlsym(g_libvulkan, name);
        }
        if (!host_fn) {
            pthread_mutex_unlock(&g_vk_lock);
            return 0;
        }
    }

    if (g_vk_slot_count >= GALVAN_VK_THUNK_SLOTS) {
        pthread_mutex_unlock(&g_vk_lock);
        return 0;
    }

    uint32_t slot = g_vk_slot_count++;
    uint64_t thunk_addr = GALVAN_VK_THUNK_BASE + (uint64_t)slot * 8ULL;
    snprintf(g_vk_slots[slot].name, sizeof(g_vk_slots[slot].name), "%s", name);
    g_vk_slots[slot].host_fn = host_fn;
    g_vk_slots[slot].thunk_addr = thunk_addr;

    if (special == vk_shim_CmdBindPipeline) {
        atomic_store_explicit(&g_vk_cmd_bind_pipeline_slot, slot, memory_order_release);
    }

    GalvanVkHandlerFn handler = special ? special : g_vk_slot_fns[slot];
    galvan_dispatch_register(thunk_addr, handler, g_vk_slots[slot].name);

    pthread_mutex_unlock(&g_vk_lock);
    return thunk_addr;
}

/* v12.2.0: Zero-copy direct ARM64 Vulkan fast path called directly from Box64 IAT wrapper.
 * Bypasses 384-byte emu_to_ctx/ctx_to_emu copies, hash-table name lookup, and snprintf!
 * Box64 register layout: 0=RAX, 1=RCX, 2=RDX, 4=RSP, 8=R8, 9=R9.
 * All generic slots (host_fn != NULL) use integer/pointer GPR+stack args; float-arg vkCmdSet*
 * functions use special handlers (host_fn == NULL) and fall through cleanly to slow path. */
int galvan_vk_bridge_fast_call(uint64_t thunk_va, uint64_t *regs) {
    if (!regs || thunk_va < GALVAN_VK_THUNK_BASE ||
        thunk_va >= GALVAN_VK_THUNK_BASE + GALVAN_VK_THUNK_SIZE ||
        ((thunk_va - GALVAN_VK_THUNK_BASE) & 7ULL) != 0ULL) {
        return 0;
    }
    uint32_t slot = (uint32_t)((thunk_va - GALVAN_VK_THUNK_BASE) >> 3);
    if (slot >= g_vk_slot_count) return 0;

    void *host_fn = g_vk_slots[slot].host_fn;
    if (host_fn) {
        uint64_t rsp = regs[4];
        uint64_t s0 = 0, s1 = 0, s2 = 0, s3 = 0, s4 = 0, s5 = 0, s6 = 0, s7 = 0;
        if (rsp >= 0x10000ULL) {
            const uint64_t *stk = (const uint64_t *)(uintptr_t)(rsp + 40ULL);
            s0 = stk[0]; s1 = stk[1]; s2 = stk[2]; s3 = stk[3];
            s4 = stk[4]; s5 = stk[5]; s6 = stk[6]; s7 = stk[7];
        }
        VkGeneric12Fn fn = (VkGeneric12Fn)host_fn;
        regs[0] = fn(regs[1], regs[2], regs[8], regs[9], s0, s1, s2, s3, s4, s5, s6, s7);
        return 1;
    }

    if (slot == atomic_load_explicit(&g_vk_cmd_bind_pipeline_slot, memory_order_acquire)) {
        VkCommandBuffer cmd = (VkCommandBuffer)(uintptr_t)regs[1];
        VkPipelineBindPoint bindPoint = (VkPipelineBindPoint)(uint32_t)regs[2];
        VkPipeline pipeline = (VkPipeline)(uintptr_t)regs[8];
        if (!cmd || (uintptr_t)pipeline < 0x10000ULL) {
            uint32_t cnt = atomic_fetch_add(&g_vk_null_pipe_skips, 1) + 1;
            if (cnt <= 5 || (cnt % 100u) == 0) {
                galvan_jit_trace_printf("[VK-GUARD] Skipped NULL/invalid VkPipeline (%p) in vkCmdBindPipeline (bindPoint=%u, count=%u) — crash prevented!\n",
                    (void *)pipeline, (unsigned)bindPoint, cnt);
            }
            regs[0] = 0;
            return 1;
        }
        PFN_vkCmdBindPipeline pfn = g_hvk.CmdBindPipeline ? g_hvk.CmdBindPipeline : vkCmdBindPipeline;
        pfn(cmd, bindPoint, pipeline);
        regs[0] = 0;
        return 1;
    }

    return 0;
}
