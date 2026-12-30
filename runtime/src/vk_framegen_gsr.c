#include "vk_framegen_gsr.h"
#include "vk_framegen_gsr_spv.h"
#include "x64_jit.h"

#include <stdlib.h>
#include <string.h>
#include <stdatomic.h>
#include <pthread.h>
#include <android/log.h>

#define FGLOG(...) __android_log_print(ANDROID_LOG_INFO, "GalvanVkFG", __VA_ARGS__)

#define FG_SLOTS 3
#define FG_MAX_SC_IMAGES 16

typedef struct {
    int32_t width;
    int32_t height;
    float   param0;
    float   param1;
} FgPushConst;

typedef struct {
    /* Resolved host Vulkan functions (works with both system libvulkan and Turnip/sphal!) */
    PFN_vkGetPhysicalDeviceMemoryProperties getPhysMemProps;
    PFN_vkGetSwapchainImagesKHR             getSwapchainImages;
    PFN_vkAcquireNextImageKHR               acquireNextImage;
    PFN_vkCreateImage                       createImage;
    PFN_vkDestroyImage                      destroyImage;
    PFN_vkGetImageMemoryRequirements        getImageMemReqs;
    PFN_vkAllocateMemory                    allocMem;
    PFN_vkFreeMemory                        freeMem;
    PFN_vkBindImageMemory                   bindImageMem;
    PFN_vkCreateImageView                   createImageView;
    PFN_vkDestroyImageView                  destroyImageView;
    PFN_vkCreateShaderModule                createShaderModule;
    PFN_vkDestroyShaderModule               destroyShaderModule;
    PFN_vkCreateDescriptorSetLayout         createDescSetLayout;
    PFN_vkDestroyDescriptorSetLayout        destroyDescSetLayout;
    PFN_vkCreatePipelineLayout              createPipeLayout;
    PFN_vkDestroyPipelineLayout             destroyPipeLayout;
    PFN_vkCreateComputePipelines            createComputePipelines;
    PFN_vkDestroyPipeline                   destroyPipeline;
    PFN_vkCreateDescriptorPool              createDescPool;
    PFN_vkDestroyDescriptorPool             destroyDescPool;
    PFN_vkAllocateDescriptorSets            allocDescSets;
    PFN_vkUpdateDescriptorSets              updateDescSets;
    PFN_vkCreateCommandPool                 createCmdPool;
    PFN_vkDestroyCommandPool                destroyCmdPool;
    PFN_vkAllocateCommandBuffers            allocCmdBufs;
    PFN_vkResetCommandBuffer                resetCmdBuf;
    PFN_vkBeginCommandBuffer                beginCmdBuf;
    PFN_vkEndCommandBuffer                  endCmdBuf;
    PFN_vkCmdPipelineBarrier                cmdBarrier;
    PFN_vkCmdBlitImage                      cmdBlitImage;
    PFN_vkCmdBindPipeline                   cmdBindPipeline;
    PFN_vkCmdBindDescriptorSets             cmdBindDescSets;
    PFN_vkCmdPushConstants                  cmdPushConstants;
    PFN_vkCmdDispatch                       cmdDispatch;
    PFN_vkCreateSemaphore                   createSemaphore;
    PFN_vkDestroySemaphore                  destroySemaphore;
    PFN_vkCreateFence                       createFence;
    PFN_vkDestroyFence                      destroyFence;
    PFN_vkWaitForFences                     waitForFences;
    PFN_vkResetFences                       resetFences;
    PFN_vkQueueSubmit                       queueSubmit;
    PFN_vkDeviceWaitIdle                    deviceWaitIdle;
} FgVkFuncs;

typedef struct {
    VkInstance       inst;
    VkPhysicalDevice phys;
    VkDevice         dev;
    uint32_t         qfam;
    int              funcs_ok;
    FgVkFuncs        fn;

    /* Swapchain state */
    VkSwapchainKHR   swapchain;
    uint32_t         width;
    uint32_t         height;
    VkFormat         sc_format;
    int              usage_has_transfer;
    uint32_t         sc_img_count;
    VkImage          sc_images[FG_MAX_SC_IMAGES];

    /* GPU pipeline & offscreen resources */
    int              ready;
    int              init_failed;
    VkImage          hist_img[2];
    VkDeviceMemory   hist_mem[2];
    VkImageView      hist_view[2];
    VkImage          out_img;
    VkDeviceMemory   out_mem;
    VkImageView      out_view;

    VkDescriptorSetLayout gsr_dsl;
    VkPipelineLayout      gsr_pl;
    VkPipeline            gsr_pipe;

    VkDescriptorSetLayout fg_dsl;
    VkPipelineLayout      fg_pl;
    VkPipeline            fg_pipe;

    VkDescriptorPool desc_pool;
    VkDescriptorSet  gsr_ds[2]; /* index = curr_slot (0 or 1) */
    VkDescriptorSet  fg_ds[2];  /* index = curr_slot (prev = curr^1, curr = curr) */

    VkCommandPool    cmd_pool;
    VkCommandBuffer  cmd_gsr[FG_SLOTS];
    VkCommandBuffer  cmd_fg[FG_SLOTS];
    VkFence          fences[FG_SLOTS];
    VkFence          fg_acq_fences[FG_SLOTS];
    VkSemaphore      gsr_sems[FG_SLOTS];
    VkSemaphore      fg_acq_sems[FG_SLOTS];
    VkSemaphore      fg_done_sems[FG_SLOTS];
    VkSemaphore      fg_chain_sems[FG_SLOTS];

    int              slot;
    int              curr_hist;
    int              has_prev;
    uint64_t         gsr_count;
    uint64_t         fg_count;
} FgState;

static pthread_mutex_t g_fg_lock = PTHREAD_MUTEX_INITIALIZER;
static FgState g_fg;
/* v12.1.0: Ultra-light 2-tap temporal 2x FrameGen ON by default (GSR double-sharpen OFF) */
static _Atomic int g_gsr_enabled = 0;
static _Atomic int g_fg_enabled  = 1;
static _Atomic uint64_t g_fg_synth_total = 0;

int galvan_vk_fg_is_enabled(void) {
    return atomic_load(&g_fg_enabled);
}

uint64_t galvan_vk_fg_get_synth_count(void) {
    return atomic_load(&g_fg_synth_total);
}

static void *fg_load_fn(VkInstance inst, VkDevice dev, PFN_vkGetInstanceProcAddr gipa,
                        PFN_vkGetDeviceProcAddr gdpa, const char *name) {
    void *p = NULL;
    if (gdpa && dev) p = (void *)gdpa(dev, name);
    if (!p && gipa && inst) p = (void *)gipa(inst, name);
    return p;
}

#define LOAD_FN(field, name) do { \
    g_fg.fn.field = (typeof(g_fg.fn.field))fg_load_fn(inst, dev, gipa, gdpa, name); \
    if (!g_fg.fn.field) { missing = name; break; } \
} while (0)

static void fg_destroy_swapchain_resources_locked(void) {
    if (!g_fg.dev || !g_fg.funcs_ok) return;
    if (g_fg.ready) {
        if (g_fg.fn.deviceWaitIdle) g_fg.fn.deviceWaitIdle(g_fg.dev);
    }
    for (int i = 0; i < FG_SLOTS; i++) {
        if (g_fg.fences[i])        { g_fg.fn.destroyFence(g_fg.dev, g_fg.fences[i], NULL); g_fg.fences[i] = VK_NULL_HANDLE; }
        if (g_fg.fg_acq_fences[i]) { g_fg.fn.destroyFence(g_fg.dev, g_fg.fg_acq_fences[i], NULL); g_fg.fg_acq_fences[i] = VK_NULL_HANDLE; }
        if (g_fg.gsr_sems[i])      { g_fg.fn.destroySemaphore(g_fg.dev, g_fg.gsr_sems[i], NULL); g_fg.gsr_sems[i] = VK_NULL_HANDLE; }
        if (g_fg.fg_acq_sems[i])   { g_fg.fn.destroySemaphore(g_fg.dev, g_fg.fg_acq_sems[i], NULL); g_fg.fg_acq_sems[i] = VK_NULL_HANDLE; }
        if (g_fg.fg_done_sems[i])  { g_fg.fn.destroySemaphore(g_fg.dev, g_fg.fg_done_sems[i], NULL); g_fg.fg_done_sems[i] = VK_NULL_HANDLE; }
        if (g_fg.fg_chain_sems[i]) { g_fg.fn.destroySemaphore(g_fg.dev, g_fg.fg_chain_sems[i], NULL); g_fg.fg_chain_sems[i] = VK_NULL_HANDLE; }
    }
    if (g_fg.cmd_pool)  { g_fg.fn.destroyCmdPool(g_fg.dev, g_fg.cmd_pool, NULL); g_fg.cmd_pool = VK_NULL_HANDLE; }
    if (g_fg.desc_pool) { g_fg.fn.destroyDescPool(g_fg.dev, g_fg.desc_pool, NULL); g_fg.desc_pool = VK_NULL_HANDLE; }
    if (g_fg.gsr_pipe)  { g_fg.fn.destroyPipeline(g_fg.dev, g_fg.gsr_pipe, NULL); g_fg.gsr_pipe = VK_NULL_HANDLE; }
    if (g_fg.gsr_pl)    { g_fg.fn.destroyPipeLayout(g_fg.dev, g_fg.gsr_pl, NULL); g_fg.gsr_pl = VK_NULL_HANDLE; }
    if (g_fg.gsr_dsl)   { g_fg.fn.destroyDescSetLayout(g_fg.dev, g_fg.gsr_dsl, NULL); g_fg.gsr_dsl = VK_NULL_HANDLE; }
    if (g_fg.fg_pipe)   { g_fg.fn.destroyPipeline(g_fg.dev, g_fg.fg_pipe, NULL); g_fg.fg_pipe = VK_NULL_HANDLE; }
    if (g_fg.fg_pl)     { g_fg.fn.destroyPipeLayout(g_fg.dev, g_fg.fg_pl, NULL); g_fg.fg_pl = VK_NULL_HANDLE; }
    if (g_fg.fg_dsl)    { g_fg.fn.destroyDescSetLayout(g_fg.dev, g_fg.fg_dsl, NULL); g_fg.fg_dsl = VK_NULL_HANDLE; }

    for (int i = 0; i < 2; i++) {
        if (g_fg.hist_view[i]) { g_fg.fn.destroyImageView(g_fg.dev, g_fg.hist_view[i], NULL); g_fg.hist_view[i] = VK_NULL_HANDLE; }
        if (g_fg.hist_img[i])  { g_fg.fn.destroyImage(g_fg.dev, g_fg.hist_img[i], NULL); g_fg.hist_img[i] = VK_NULL_HANDLE; }
        if (g_fg.hist_mem[i])  { g_fg.fn.freeMem(g_fg.dev, g_fg.hist_mem[i], NULL); g_fg.hist_mem[i] = VK_NULL_HANDLE; }
    }
    if (g_fg.out_view) { g_fg.fn.destroyImageView(g_fg.dev, g_fg.out_view, NULL); g_fg.out_view = VK_NULL_HANDLE; }
    if (g_fg.out_img)  { g_fg.fn.destroyImage(g_fg.dev, g_fg.out_img, NULL); g_fg.out_img = VK_NULL_HANDLE; }
    if (g_fg.out_mem)  { g_fg.fn.freeMem(g_fg.dev, g_fg.out_mem, NULL); g_fg.out_mem = VK_NULL_HANDLE; }

    g_fg.ready = 0;
    g_fg.init_failed = 0;
    g_fg.has_prev = 0;
    g_fg.curr_hist = 0;
    g_fg.slot = 0;
}

void galvan_vk_fg_on_device_created(
    VkInstance inst,
    VkPhysicalDevice phys,
    VkDevice dev,
    uint32_t queue_family_index,
    PFN_vkGetInstanceProcAddr gipa,
    PFN_vkGetDeviceProcAddr gdpa)
{
    pthread_mutex_lock(&g_fg_lock);
    fg_destroy_swapchain_resources_locked();
    memset(&g_fg, 0, sizeof(g_fg));
    g_fg.inst = inst;
    g_fg.phys = phys;
    g_fg.dev  = dev;
    g_fg.qfam = queue_family_index;

    const char *missing = NULL;
    do {
        LOAD_FN(getPhysMemProps,        "vkGetPhysicalDeviceMemoryProperties");
        LOAD_FN(getSwapchainImages,     "vkGetSwapchainImagesKHR");
        LOAD_FN(acquireNextImage,       "vkAcquireNextImageKHR");
        LOAD_FN(createImage,            "vkCreateImage");
        LOAD_FN(destroyImage,           "vkDestroyImage");
        LOAD_FN(getImageMemReqs,        "vkGetImageMemoryRequirements");
        LOAD_FN(allocMem,               "vkAllocateMemory");
        LOAD_FN(freeMem,                "vkFreeMemory");
        LOAD_FN(bindImageMem,           "vkBindImageMemory");
        LOAD_FN(createImageView,        "vkCreateImageView");
        LOAD_FN(destroyImageView,       "vkDestroyImageView");
        LOAD_FN(createShaderModule,     "vkCreateShaderModule");
        LOAD_FN(destroyShaderModule,    "vkDestroyShaderModule");
        LOAD_FN(createDescSetLayout,    "vkCreateDescriptorSetLayout");
        LOAD_FN(destroyDescSetLayout,   "vkDestroyDescriptorSetLayout");
        LOAD_FN(createPipeLayout,       "vkCreatePipelineLayout");
        LOAD_FN(destroyPipeLayout,      "vkDestroyPipelineLayout");
        LOAD_FN(createComputePipelines, "vkCreateComputePipelines");
        LOAD_FN(destroyPipeline,        "vkDestroyPipeline");
        LOAD_FN(createDescPool,         "vkCreateDescriptorPool");
        LOAD_FN(destroyDescPool,        "vkDestroyDescriptorPool");
        LOAD_FN(allocDescSets,          "vkAllocateDescriptorSets");
        LOAD_FN(updateDescSets,         "vkUpdateDescriptorSets");
        LOAD_FN(createCmdPool,          "vkCreateCommandPool");
        LOAD_FN(destroyCmdPool,         "vkDestroyCommandPool");
        LOAD_FN(allocCmdBufs,           "vkAllocateCommandBuffers");
        LOAD_FN(resetCmdBuf,            "vkResetCommandBuffer");
        LOAD_FN(beginCmdBuf,            "vkBeginCommandBuffer");
        LOAD_FN(endCmdBuf,              "vkEndCommandBuffer");
        LOAD_FN(cmdBarrier,             "vkCmdPipelineBarrier");
        LOAD_FN(cmdBlitImage,           "vkCmdBlitImage");
        LOAD_FN(cmdBindPipeline,        "vkCmdBindPipeline");
        LOAD_FN(cmdBindDescSets,        "vkCmdBindDescriptorSets");
        LOAD_FN(cmdPushConstants,       "vkCmdPushConstants");
        LOAD_FN(cmdDispatch,            "vkCmdDispatch");
        LOAD_FN(createSemaphore,        "vkCreateSemaphore");
        LOAD_FN(destroySemaphore,       "vkDestroySemaphore");
        LOAD_FN(createFence,            "vkCreateFence");
        LOAD_FN(destroyFence,           "vkDestroyFence");
        LOAD_FN(waitForFences,          "vkWaitForFences");
        LOAD_FN(resetFences,            "vkResetFences");
        LOAD_FN(queueSubmit,            "vkQueueSubmit");
        LOAD_FN(deviceWaitIdle,         "vkDeviceWaitIdle");
    } while (0);

    if (missing) {
        g_fg.funcs_ok = 0;
        galvan_jit_trace_printf("[VK-GSR-FG] Disabled: missing Vulkan symbol %s\n", missing);
    } else {
        g_fg.funcs_ok = 1;
    }
    pthread_mutex_unlock(&g_fg_lock);
}

void galvan_vk_fg_on_swapchain_created(
    VkDevice dev,
    VkSwapchainKHR swapchain,
    uint32_t width,
    uint32_t height,
    VkFormat format,
    int usage_has_transfer)
{
    pthread_mutex_lock(&g_fg_lock);
    if (!g_fg.funcs_ok || dev != g_fg.dev || !swapchain) {
        pthread_mutex_unlock(&g_fg_lock);
        return;
    }
    fg_destroy_swapchain_resources_locked();
    g_fg.swapchain = swapchain;
    g_fg.width = width;
    g_fg.height = height;
    g_fg.sc_format = format;
    g_fg.usage_has_transfer = usage_has_transfer;
    g_fg.sc_img_count = 0;

    uint32_t cnt = 0;
    if (g_fg.fn.getSwapchainImages(dev, swapchain, &cnt, NULL) == VK_SUCCESS && cnt > 0) {
        if (cnt > FG_MAX_SC_IMAGES) cnt = FG_MAX_SC_IMAGES;
        if (g_fg.fn.getSwapchainImages(dev, swapchain, &cnt, g_fg.sc_images) == VK_SUCCESS) {
            g_fg.sc_img_count = cnt;
        }
    }
    pthread_mutex_unlock(&g_fg_lock);
}

void galvan_vk_fg_on_swapchain_destroyed(VkSwapchainKHR swapchain) {
    pthread_mutex_lock(&g_fg_lock);
    if (swapchain && swapchain == g_fg.swapchain) {
        fg_destroy_swapchain_resources_locked();
        g_fg.swapchain = VK_NULL_HANDLE;
        g_fg.sc_img_count = 0;
    }
    pthread_mutex_unlock(&g_fg_lock);
}

void galvan_vk_fg_set_enabled(int gsr_enabled, int fg_enabled) {
    atomic_store(&g_gsr_enabled, gsr_enabled ? 1 : 0);
    atomic_store(&g_fg_enabled, fg_enabled ? 1 : 0);
}

static uint32_t fg_find_mem_type(uint32_t type_bits, VkMemoryPropertyFlags props) {
    VkPhysicalDeviceMemoryProperties mp;
    g_fg.fn.getPhysMemProps(g_fg.phys, &mp);
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) {
        if ((type_bits & (1u << i)) && ((mp.memoryTypes[i].propertyFlags & props) == props)) {
            return i;
        }
    }
    for (uint32_t i = 0; i < mp.memoryTypeCount; i++) {
        if (type_bits & (1u << i)) return i;
    }
    return UINT32_MAX;
}

static int fg_create_storage_image_locked(VkImage *out_img, VkDeviceMemory *out_mem, VkImageView *out_view) {
    VkImageCreateInfo ici;
    memset(&ici, 0, sizeof(ici));
    ici.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    ici.imageType = VK_IMAGE_TYPE_2D;
    ici.format = VK_FORMAT_R8G8B8A8_UNORM;
    ici.extent.width = g_fg.width;
    ici.extent.height = g_fg.height;
    ici.extent.depth = 1;
    ici.mipLevels = 1;
    ici.arrayLayers = 1;
    ici.samples = VK_SAMPLE_COUNT_1_BIT;
    ici.tiling = VK_IMAGE_TILING_OPTIMAL;
    ici.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT | VK_IMAGE_USAGE_STORAGE_BIT;
    ici.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    ici.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;

    if (g_fg.fn.createImage(g_fg.dev, &ici, NULL, out_img) != VK_SUCCESS) return 0;

    VkMemoryRequirements mr;
    g_fg.fn.getImageMemReqs(g_fg.dev, *out_img, &mr);
    uint32_t mt = fg_find_mem_type(mr.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);
    if (mt == UINT32_MAX) return 0;

    VkMemoryAllocateInfo mai;
    memset(&mai, 0, sizeof(mai));
    mai.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    mai.allocationSize = mr.size;
    mai.memoryTypeIndex = mt;
    if (g_fg.fn.allocMem(g_fg.dev, &mai, NULL, out_mem) != VK_SUCCESS) return 0;
    if (g_fg.fn.bindImageMem(g_fg.dev, *out_img, *out_mem, 0) != VK_SUCCESS) return 0;

    VkImageViewCreateInfo vci;
    memset(&vci, 0, sizeof(vci));
    vci.sType = VK_STRUCTURE_TYPE_IMAGE_VIEW_CREATE_INFO;
    vci.image = *out_img;
    vci.viewType = VK_IMAGE_VIEW_TYPE_2D;
    vci.format = VK_FORMAT_R8G8B8A8_UNORM;
    vci.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    vci.subresourceRange.levelCount = 1;
    vci.subresourceRange.layerCount = 1;
    if (g_fg.fn.createImageView(g_fg.dev, &vci, NULL, out_view) != VK_SUCCESS) return 0;
    return 1;
}

static int fg_create_compute_pipe_locked(
    const uint32_t *spv, size_t spv_bytes, uint32_t num_bindings,
    VkDescriptorSetLayout *out_dsl, VkPipelineLayout *out_pl, VkPipeline *out_pipe)
{
    VkDescriptorSetLayoutBinding bindings[3];
    memset(bindings, 0, sizeof(bindings));
    for (uint32_t i = 0; i < num_bindings; i++) {
        bindings[i].binding = i;
        bindings[i].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
        bindings[i].descriptorCount = 1;
        bindings[i].stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    }
    VkDescriptorSetLayoutCreateInfo dci;
    memset(&dci, 0, sizeof(dci));
    dci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_LAYOUT_CREATE_INFO;
    dci.bindingCount = num_bindings;
    dci.pBindings = bindings;
    if (g_fg.fn.createDescSetLayout(g_fg.dev, &dci, NULL, out_dsl) != VK_SUCCESS) return 0;

    VkPushConstantRange pcr;
    pcr.stageFlags = VK_SHADER_STAGE_COMPUTE_BIT;
    pcr.offset = 0;
    pcr.size = sizeof(FgPushConst);

    VkPipelineLayoutCreateInfo plci;
    memset(&plci, 0, sizeof(plci));
    plci.sType = VK_STRUCTURE_TYPE_PIPELINE_LAYOUT_CREATE_INFO;
    plci.setLayoutCount = 1;
    plci.pSetLayouts = out_dsl;
    plci.pushConstantRangeCount = 1;
    plci.pPushConstantRanges = &pcr;
    if (g_fg.fn.createPipeLayout(g_fg.dev, &plci, NULL, out_pl) != VK_SUCCESS) return 0;

    VkShaderModuleCreateInfo smci;
    memset(&smci, 0, sizeof(smci));
    smci.sType = VK_STRUCTURE_TYPE_SHADER_MODULE_CREATE_INFO;
    smci.codeSize = spv_bytes;
    smci.pCode = spv;
    VkShaderModule sm = VK_NULL_HANDLE;
    if (g_fg.fn.createShaderModule(g_fg.dev, &smci, NULL, &sm) != VK_SUCCESS) return 0;

    VkComputePipelineCreateInfo cpci;
    memset(&cpci, 0, sizeof(cpci));
    cpci.sType = VK_STRUCTURE_TYPE_COMPUTE_PIPELINE_CREATE_INFO;
    cpci.stage.sType = VK_STRUCTURE_TYPE_PIPELINE_SHADER_STAGE_CREATE_INFO;
    cpci.stage.stage = VK_SHADER_STAGE_COMPUTE_BIT;
    cpci.stage.module = sm;
    cpci.stage.pName = "main";
    cpci.layout = *out_pl;

    VkResult r = g_fg.fn.createComputePipelines(g_fg.dev, VK_NULL_HANDLE, 1, &cpci, NULL, out_pipe);
    g_fg.fn.destroyShaderModule(g_fg.dev, sm, NULL);
    return (r == VK_SUCCESS) ? 1 : 0;
}

static int fg_lazy_init_locked(void) {
    if (g_fg.ready) return 1;
    if (g_fg.init_failed || !g_fg.funcs_ok || !g_fg.swapchain || !g_fg.usage_has_transfer) return 0;
    if (g_fg.width < 64 || g_fg.height < 64 || g_fg.sc_img_count == 0) return 0;

    if (!fg_create_storage_image_locked(&g_fg.hist_img[0], &g_fg.hist_mem[0], &g_fg.hist_view[0]) ||
        !fg_create_storage_image_locked(&g_fg.hist_img[1], &g_fg.hist_mem[1], &g_fg.hist_view[1]) ||
        !fg_create_storage_image_locked(&g_fg.out_img,     &g_fg.out_mem,     &g_fg.out_view)) {
        goto fail;
    }

    if (!fg_create_compute_pipe_locked(g_spv_gsr_fsr_sharpen, sizeof(g_spv_gsr_fsr_sharpen), 2,
                                       &g_fg.gsr_dsl, &g_fg.gsr_pl, &g_fg.gsr_pipe) ||
        !fg_create_compute_pipe_locked(g_spv_framegen_interp, sizeof(g_spv_framegen_interp), 3,
                                       &g_fg.fg_dsl, &g_fg.fg_pl, &g_fg.fg_pipe)) {
        goto fail;
    }

    VkDescriptorPoolSize ps;
    ps.type = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE;
    ps.descriptorCount = 16;
    VkDescriptorPoolCreateInfo dpci;
    memset(&dpci, 0, sizeof(dpci));
    dpci.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_POOL_CREATE_INFO;
    dpci.maxSets = 4;
    dpci.poolSizeCount = 1;
    dpci.pPoolSizes = &ps;
    if (g_fg.fn.createDescPool(g_fg.dev, &dpci, NULL, &g_fg.desc_pool) != VK_SUCCESS) goto fail;

    VkDescriptorSetLayout layouts[4] = { g_fg.gsr_dsl, g_fg.gsr_dsl, g_fg.fg_dsl, g_fg.fg_dsl };
    VkDescriptorSet sets[4];
    VkDescriptorSetAllocateInfo dsai;
    memset(&dsai, 0, sizeof(dsai));
    dsai.sType = VK_STRUCTURE_TYPE_DESCRIPTOR_SET_ALLOCATE_INFO;
    dsai.descriptorPool = g_fg.desc_pool;
    dsai.descriptorSetCount = 4;
    dsai.pSetLayouts = layouts;
    if (g_fg.fn.allocDescSets(g_fg.dev, &dsai, sets) != VK_SUCCESS) goto fail;
    g_fg.gsr_ds[0] = sets[0];
    g_fg.gsr_ds[1] = sets[1];
    g_fg.fg_ds[0]  = sets[2];
    g_fg.fg_ds[1]  = sets[3];

    /* Bind descriptor sets for ping-pong history slots 0 and 1 */
    for (int curr = 0; curr < 2; curr++) {
        int prev = curr ^ 1;
        VkDescriptorImageInfo ii_curr = { VK_NULL_HANDLE, g_fg.hist_view[curr], VK_IMAGE_LAYOUT_GENERAL };
        VkDescriptorImageInfo ii_prev = { VK_NULL_HANDLE, g_fg.hist_view[prev], VK_IMAGE_LAYOUT_GENERAL };
        VkDescriptorImageInfo ii_out  = { VK_NULL_HANDLE, g_fg.out_view,        VK_IMAGE_LAYOUT_GENERAL };

        VkWriteDescriptorSet ws[5];
        memset(ws, 0, sizeof(ws));
        /* GSR: binding 0 = curr, binding 1 = out */
        ws[0].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        ws[0].dstSet = g_fg.gsr_ds[curr]; ws[0].dstBinding = 0; ws[0].descriptorCount = 1;
        ws[0].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; ws[0].pImageInfo = &ii_curr;

        ws[1].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        ws[1].dstSet = g_fg.gsr_ds[curr]; ws[1].dstBinding = 1; ws[1].descriptorCount = 1;
        ws[1].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; ws[1].pImageInfo = &ii_out;

        /* FrameGen: binding 0 = prev, binding 1 = curr, binding 2 = out */
        ws[2].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        ws[2].dstSet = g_fg.fg_ds[curr]; ws[2].dstBinding = 0; ws[2].descriptorCount = 1;
        ws[2].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; ws[2].pImageInfo = &ii_prev;

        ws[3].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        ws[3].dstSet = g_fg.fg_ds[curr]; ws[3].dstBinding = 1; ws[3].descriptorCount = 1;
        ws[3].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; ws[3].pImageInfo = &ii_curr;

        ws[4].sType = VK_STRUCTURE_TYPE_WRITE_DESCRIPTOR_SET;
        ws[4].dstSet = g_fg.fg_ds[curr]; ws[4].dstBinding = 2; ws[4].descriptorCount = 1;
        ws[4].descriptorType = VK_DESCRIPTOR_TYPE_STORAGE_IMAGE; ws[4].pImageInfo = &ii_out;

        g_fg.fn.updateDescSets(g_fg.dev, 5, ws, 0, NULL);
    }

    VkCommandPoolCreateInfo cpci;
    memset(&cpci, 0, sizeof(cpci));
    cpci.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
    cpci.flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT;
    cpci.queueFamilyIndex = g_fg.qfam;
    if (g_fg.fn.createCmdPool(g_fg.dev, &cpci, NULL, &g_fg.cmd_pool) != VK_SUCCESS) goto fail;

    VkCommandBufferAllocateInfo cbai;
    memset(&cbai, 0, sizeof(cbai));
    cbai.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
    cbai.commandPool = g_fg.cmd_pool;
    cbai.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
    cbai.commandBufferCount = FG_SLOTS;
    if (g_fg.fn.allocCmdBufs(g_fg.dev, &cbai, g_fg.cmd_gsr) != VK_SUCCESS) goto fail;
    if (g_fg.fn.allocCmdBufs(g_fg.dev, &cbai, g_fg.cmd_fg)  != VK_SUCCESS) goto fail;

    VkFenceCreateInfo fci;
    memset(&fci, 0, sizeof(fci));
    fci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    fci.flags = VK_FENCE_CREATE_SIGNALED_BIT;

    VkSemaphoreCreateInfo sci;
    memset(&sci, 0, sizeof(sci));
    sci.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;

    VkFenceCreateInfo afci;
    memset(&afci, 0, sizeof(afci));
    afci.sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO;
    afci.flags = 0; /* Unsignaled for vkAcquireNextImageKHR */

    for (int i = 0; i < FG_SLOTS; i++) {
        if (g_fg.fn.createFence(g_fg.dev, &fci, NULL, &g_fg.fences[i]) != VK_SUCCESS) goto fail;
        if (g_fg.fn.createFence(g_fg.dev, &afci, NULL, &g_fg.fg_acq_fences[i]) != VK_SUCCESS) goto fail;
        if (g_fg.fn.createSemaphore(g_fg.dev, &sci, NULL, &g_fg.gsr_sems[i]) != VK_SUCCESS) goto fail;
        if (g_fg.fn.createSemaphore(g_fg.dev, &sci, NULL, &g_fg.fg_acq_sems[i]) != VK_SUCCESS) goto fail;
        if (g_fg.fn.createSemaphore(g_fg.dev, &sci, NULL, &g_fg.fg_done_sems[i]) != VK_SUCCESS) goto fail;
        if (g_fg.fn.createSemaphore(g_fg.dev, &sci, NULL, &g_fg.fg_chain_sems[i]) != VK_SUCCESS) goto fail;
    }

    g_fg.ready = 1;
    FGLOG("Initialized Vulkan GSR/FSR1 + 2x FrameGen (%ux%u, sc_imgs=%u)", g_fg.width, g_fg.height, g_fg.sc_img_count);
    galvan_jit_trace_printf("[VK-GSR-FG] Initialized %ux%u (sc_imgs=%u): Snapdragon GSR/FSR1 Compute + 2x Vulkan FrameGen READY\n",
                            g_fg.width, g_fg.height, g_fg.sc_img_count);
    return 1;

fail:
    fg_destroy_swapchain_resources_locked();
    g_fg.init_failed = 1;
    galvan_jit_trace_printf("[VK-GSR-FG] Init failed for %ux%u -> passthrough present\n", g_fg.width, g_fg.height);
    return 0;
}

static void fg_barrier(VkCommandBuffer cb, VkImage img,
                       VkImageLayout oldL, VkImageLayout newL,
                       VkAccessFlags srcA, VkAccessFlags dstA,
                       VkPipelineStageFlags srcS, VkPipelineStageFlags dstS)
{
    VkImageMemoryBarrier b;
    memset(&b, 0, sizeof(b));
    b.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
    b.srcAccessMask = srcA;
    b.dstAccessMask = dstA;
    b.oldLayout = oldL;
    b.newLayout = newL;
    b.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
    b.image = img;
    b.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    b.subresourceRange.levelCount = 1;
    b.subresourceRange.layerCount = 1;
    g_fg.fn.cmdBarrier(cb, srcS, dstS, 0, 0, NULL, 0, NULL, 1, &b);
}

static void fg_blit_full(VkCommandBuffer cb, VkImage src, VkImage dst, uint32_t w, uint32_t h) {
    VkImageBlit r;
    memset(&r, 0, sizeof(r));
    r.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    r.srcSubresource.layerCount = 1;
    r.srcOffsets[1].x = (int32_t)w;
    r.srcOffsets[1].y = (int32_t)h;
    r.srcOffsets[1].z = 1;
    r.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
    r.dstSubresource.layerCount = 1;
    r.dstOffsets[1].x = (int32_t)w;
    r.dstOffsets[1].y = (int32_t)h;
    r.dstOffsets[1].z = 1;
    g_fg.fn.cmdBlitImage(cb, src, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                         dst, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &r, VK_FILTER_NEAREST);
}

VkResult galvan_vk_fg_present(
    VkQueue queue,
    const VkPresentInfoKHR *pPresentInfo,
    PFN_vkQueuePresentKHR real_present,
    float last_frametime_ms,
    uint64_t native_frame_num)
{
    int do_gsr = atomic_load(&g_gsr_enabled);
    int do_fg  = atomic_load(&g_fg_enabled);
    if ((!do_gsr && !do_fg) || !pPresentInfo || pPresentInfo->swapchainCount != 1) {
        return real_present(queue, pPresentInfo);
    }

    /* v12.1.0: Zero GPU overhead on boot/loading screens (<120 frames or >90ms loading stall) */
    if (!do_gsr && (native_frame_num < 118ULL || last_frametime_ms > 90.0f)) {
        return real_present(queue, pPresentInfo);
    }

    pthread_mutex_lock(&g_fg_lock);
    if (pPresentInfo->pSwapchains[0] != g_fg.swapchain || !fg_lazy_init_locked()) {
        pthread_mutex_unlock(&g_fg_lock);
        return real_present(queue, pPresentInfo);
    }

    uint32_t curr_idx = pPresentInfo->pImageIndices[0];
    if (curr_idx >= g_fg.sc_img_count) {
        pthread_mutex_unlock(&g_fg_lock);
        return real_present(queue, pPresentInfo);
    }

    int slot = g_fg.slot;
    g_fg.slot = (slot + 1) % FG_SLOTS;

    if (g_fg.fn.waitForFences(g_fg.dev, 1, &g_fg.fences[slot], VK_TRUE, 30000000ULL) != VK_SUCCESS) {
        pthread_mutex_unlock(&g_fg_lock);
        return real_present(queue, pPresentInfo);
    }
    g_fg.fn.resetFences(g_fg.dev, 1, &g_fg.fences[slot]);

    VkImage sc_curr = g_fg.sc_images[curr_idx];
    int curr_h = g_fg.curr_hist;
    VkImage hist_curr = g_fg.hist_img[curr_h];
    uint32_t w = g_fg.width;
    uint32_t h = g_fg.height;
    uint32_t gx = (w + 7u) / 8u;
    uint32_t gy = (h + 7u) / 8u;

    /* Decide whether to synthesize an intermediate 2x FrameGen frame */
    static int s_fg_step_traced = 0;
    int trace_now = 0;
    uint32_t fg_idx = UINT32_MAX;
    int run_fg = 0;
    if (do_fg && g_fg.has_prev && g_fg.sc_img_count >= 3 &&
        native_frame_num >= 120ULL && last_frametime_ms >= 8.0f && last_frametime_ms <= 90.0f) {
        if (!s_fg_step_traced) {
            s_fg_step_traced = 1;
            trace_now = 1;
            galvan_jit_trace_printf("[VK-FG-STEP] 0_pre_acq dev=%p sc=%p sem=%p curr=%u imgs=%u pipe=%p pl=%p ds=%p\n",
                (void *)g_fg.dev, (void *)g_fg.swapchain, (void *)g_fg.fg_acq_sems[slot],
                curr_idx, g_fg.sc_img_count, (void *)g_fg.fg_pipe, (void *)g_fg.fg_pl, (void *)g_fg.fg_ds[curr_h]);
        }
        /* v12.2.2: Acquire with VkFence (NO semaphore) to avoid Turnip KGSL NULL-syncobj crash in vkQueueSubmit! */
        VkResult acq = g_fg.fn.acquireNextImage(g_fg.dev, g_fg.swapchain, 1000000ULL,
                                                VK_NULL_HANDLE, g_fg.fg_acq_fences[slot], &fg_idx);
        if (trace_now) {
            galvan_jit_trace_printf("[VK-FG-STEP] 1_post_acq res=%d fg_idx=%u curr=%u\n", (int)acq, fg_idx, curr_idx);
        }
        if ((acq == VK_SUCCESS || acq == VK_SUBOPTIMAL_KHR) &&
            fg_idx < g_fg.sc_img_count && fg_idx != curr_idx) {
            g_fg.fn.waitForFences(g_fg.dev, 1, &g_fg.fg_acq_fences[slot], VK_TRUE, 10000000ULL);
            g_fg.fn.resetFences(g_fg.dev, 1, &g_fg.fg_acq_fences[slot]);
            run_fg = 1;
        }
    }

    VkCommandBufferBeginInfo cbbi;
    memset(&cbbi, 0, sizeof(cbbi));
    cbbi.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
    cbbi.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

    uint32_t in_wcnt = pPresentInfo->waitSemaphoreCount;
    if (in_wcnt > 7) in_wcnt = 7;
    VkSemaphore wait_sems[8];
    VkPipelineStageFlags wait_stages[8];
    for (uint32_t i = 0; i < in_wcnt; i++) {
        wait_sems[i] = pPresentInfo->pWaitSemaphores[i];
        wait_stages[i] = VK_PIPELINE_STAGE_ALL_COMMANDS_BIT;
    }

    if (run_fg) {
        VkImage sc_fg = g_fg.sc_images[fg_idx];
        VkCommandBuffer cb1 = g_fg.cmd_fg[slot];
        g_fg.fn.resetCmdBuf(cb1, 0);
        g_fg.fn.beginCmdBuf(cb1, &cbbi);

        /* 1. Capture current UE5 frame into hist_curr & restore sc_curr to PRESENT_SRC */
        fg_barrier(cb1, sc_curr, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_ACCESS_MEMORY_READ_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                   VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        fg_barrier(cb1, hist_curr, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   0, VK_ACCESS_TRANSFER_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        fg_blit_full(cb1, sc_curr, hist_curr, w, h);
        fg_barrier(cb1, sc_curr, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                   VK_ACCESS_TRANSFER_READ_BIT, 0,
                   VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);
        if (trace_now) galvan_jit_trace_printf("[VK-FG-STEP] 2_post_blit1\n");

        /* 2. Ultra-light 2-tap temporal blend compute shader (<0.25ms, no Pass 2 GSR bloat!) */
        fg_barrier(cb1, hist_curr, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL,
                   VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
                   VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
        fg_barrier(cb1, g_fg.out_img, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_GENERAL,
                   0, VK_ACCESS_SHADER_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);

        FgPushConst pc_fg = { (int32_t)w, (int32_t)h, 0.50f, 0.0f };
        g_fg.fn.cmdBindPipeline(cb1, VK_PIPELINE_BIND_POINT_COMPUTE, g_fg.fg_pipe);
        if (trace_now) galvan_jit_trace_printf("[VK-FG-STEP] 3_post_bind_pipe\n");
        g_fg.fn.cmdBindDescSets(cb1, VK_PIPELINE_BIND_POINT_COMPUTE, g_fg.fg_pl, 0, 1, &g_fg.fg_ds[curr_h], 0, NULL);
        if (trace_now) galvan_jit_trace_printf("[VK-FG-STEP] 4_post_bind_ds\n");
        g_fg.fn.cmdPushConstants(cb1, g_fg.fg_pl, VK_SHADER_STAGE_COMPUTE_BIT, 0, sizeof(pc_fg), &pc_fg);
        if (trace_now) galvan_jit_trace_printf("[VK-FG-STEP] 5_post_push_const\n");
        g_fg.fn.cmdDispatch(cb1, gx, gy, 1);
        if (trace_now) galvan_jit_trace_printf("[VK-FG-STEP] 6_post_dispatch\n");

        /* 3. Blit synthesized midpoint frame out_img -> sc_fg and transition to PRESENT_SRC */
        fg_barrier(cb1, g_fg.out_img, VK_IMAGE_LAYOUT_GENERAL, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
                   VK_ACCESS_SHADER_WRITE_BIT, VK_ACCESS_TRANSFER_READ_BIT,
                   VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        fg_barrier(cb1, sc_fg, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
                   0, VK_ACCESS_TRANSFER_WRITE_BIT,
                   VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
        fg_blit_full(cb1, g_fg.out_img, sc_fg, w, h);
        fg_barrier(cb1, sc_fg, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
                   VK_ACCESS_TRANSFER_WRITE_BIT, 0,
                   VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);

        g_fg.fn.endCmdBuf(cb1);
        if (trace_now) galvan_jit_trace_printf("[VK-FG-STEP] 7_post_end_cmd\n");

        /* v12.2.2: Exact Warmup-shape submit (only UE5 wait sems, 1 signal sem) — 100% Turnip KGSL safe! */
        VkSubmitInfo si1;
        memset(&si1, 0, sizeof(si1));
        si1.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
        si1.waitSemaphoreCount = in_wcnt;
        si1.pWaitSemaphores = in_wcnt ? wait_sems : NULL;
        si1.pWaitDstStageMask = in_wcnt ? wait_stages : NULL;
        si1.commandBufferCount = 1;
        si1.pCommandBuffers = &cb1;
        si1.signalSemaphoreCount = 1;
        si1.pSignalSemaphores = &g_fg.fg_done_sems[slot];

        VkResult sub_res = g_fg.fn.queueSubmit(queue, 1, &si1, VK_NULL_HANDLE);
        if (trace_now) galvan_jit_trace_printf("[VK-FG-STEP] 8_post_submit1 res=%d\n", (int)sub_res);
        if (sub_res == VK_SUCCESS) {
            /* Present intermediate synthesized frame N-0.5 first (FIFO queues both cleanly!) */
            VkPresentInfoKHR pi_fg;
            memset(&pi_fg, 0, sizeof(pi_fg));
            pi_fg.sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR;
            pi_fg.waitSemaphoreCount = 1;
            pi_fg.pWaitSemaphores = &g_fg.fg_done_sems[slot];
            pi_fg.swapchainCount = 1;
            pi_fg.pSwapchains = &g_fg.swapchain;
            pi_fg.pImageIndices = &fg_idx;
            VkResult fg_res = real_present(queue, &pi_fg);
            if (trace_now) galvan_jit_trace_printf("[VK-FG-STEP] 9_post_pres_fg res=%d\n", (int)fg_res);

            /* Signal gsr_sems[slot] + fences[slot] in FIFO order for real frame present */
            VkSubmitInfo si2;
            memset(&si2, 0, sizeof(si2));
            si2.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
            si2.signalSemaphoreCount = 1;
            si2.pSignalSemaphores = &g_fg.gsr_sems[slot];
            VkResult sub2_res = g_fg.fn.queueSubmit(queue, 1, &si2, g_fg.fences[slot]);
            if (trace_now) galvan_jit_trace_printf("[VK-FG-STEP] 10_post_submit2 res=%d\n", (int)sub2_res);
            if (fg_res == VK_SUCCESS || fg_res == VK_SUBOPTIMAL_KHR) {
                g_fg.fg_count++;
                atomic_fetch_add(&g_fg_synth_total, 1);
            }

            g_fg.curr_hist = curr_h ^ 1;
            g_fg.has_prev = 1;

            if (g_fg.fg_count == 1ULL) {
                galvan_jit_trace_printf("[VK-FG-2X] First synth frame OK! (%ux%u, sc_imgs=%u, fg_idx=%u, curr_idx=%u)\n",
                    w, h, g_fg.sc_img_count, fg_idx, curr_idx);
            } else if ((g_fg.fg_count % 120ULL) == 0 && g_fg.fg_count > 0) {
                galvan_jit_trace_printf("[VK-FG-2X] Ultra-light 2-tap FrameGen active: synth_frames=%llu (total_out=%llu)\n",
                    (unsigned long long)g_fg.fg_count,
                    (unsigned long long)(native_frame_num + g_fg.fg_count));
            }

            VkPresentInfoKHR pi_real = *pPresentInfo;
            pi_real.waitSemaphoreCount = 1;
            pi_real.pWaitSemaphores = &g_fg.gsr_sems[slot];
            pthread_mutex_unlock(&g_fg_lock);
            return real_present(queue, &pi_real);
        }
    }

    /* Warmup / history-capture-only path (zero compute shader cost!) */
    VkCommandBuffer cb = g_fg.cmd_gsr[slot];
    g_fg.fn.resetCmdBuf(cb, 0);
    g_fg.fn.beginCmdBuf(cb, &cbbi);

    fg_barrier(cb, sc_curr, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL,
               VK_ACCESS_MEMORY_READ_BIT, VK_ACCESS_TRANSFER_READ_BIT,
               VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    fg_barrier(cb, hist_curr, VK_IMAGE_LAYOUT_UNDEFINED, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
               0, VK_ACCESS_TRANSFER_WRITE_BIT,
               VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT);
    fg_blit_full(cb, sc_curr, hist_curr, w, h);
    fg_barrier(cb, hist_curr, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, VK_IMAGE_LAYOUT_GENERAL,
               VK_ACCESS_TRANSFER_WRITE_BIT, VK_ACCESS_SHADER_READ_BIT,
               VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_COMPUTE_SHADER_BIT);
    fg_barrier(cb, sc_curr, VK_IMAGE_LAYOUT_TRANSFER_SRC_OPTIMAL, VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
               VK_ACCESS_TRANSFER_READ_BIT, 0,
               VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT);

    g_fg.fn.endCmdBuf(cb);

    VkSubmitInfo si;
    memset(&si, 0, sizeof(si));
    si.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
    si.waitSemaphoreCount = in_wcnt;
    si.pWaitSemaphores = in_wcnt ? wait_sems : NULL;
    si.pWaitDstStageMask = in_wcnt ? wait_stages : NULL;
    si.commandBufferCount = 1;
    si.pCommandBuffers = &cb;
    si.signalSemaphoreCount = 1;
    si.pSignalSemaphores = &g_fg.gsr_sems[slot];

    if (g_fg.fn.queueSubmit(queue, 1, &si, g_fg.fences[slot]) != VK_SUCCESS) {
        pthread_mutex_unlock(&g_fg_lock);
        return real_present(queue, pPresentInfo);
    }

    g_fg.curr_hist = curr_h ^ 1;
    g_fg.has_prev = 1;

    VkPresentInfoKHR pi_out = *pPresentInfo;
    pi_out.waitSemaphoreCount = 1;
    pi_out.pWaitSemaphores = &g_fg.gsr_sems[slot];
    pthread_mutex_unlock(&g_fg_lock);
    return real_present(queue, &pi_out);
}
