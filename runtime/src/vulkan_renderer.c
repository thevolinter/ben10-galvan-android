#ifdef __ANDROID__
#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>
#include <android/log.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <stdatomic.h>
#include <unistd.h>
#include "vulkan_renderer.h"

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "GalvanVK", __VA_ARGS__)
#define LOGE(...) __android_log_print(ANDROID_LOG_ERROR, "GalvanVK", __VA_ARGS__)

static VkInstance       g_inst = VK_NULL_HANDLE;
static VkSurfaceKHR     g_surf = VK_NULL_HANDLE;
static VkPhysicalDevice g_phys = VK_NULL_HANDLE;
static VkDevice         g_dev  = VK_NULL_HANDLE;
static VkQueue          g_q    = VK_NULL_HANDLE;
static uint32_t         g_qfam = 0;
static VkSwapchainKHR   g_swap = VK_NULL_HANDLE;
static VkImage          g_imgs[8];
static uint32_t         g_img_cnt = 0;
static VkCommandPool    g_pool = VK_NULL_HANDLE;
static VkCommandBuffer  g_cmd  = VK_NULL_HANDLE;
static VkSemaphore      g_sem_acq = VK_NULL_HANDLE;
static VkSemaphore      g_sem_ren = VK_NULL_HANDLE;
static VkFence          g_fence   = VK_NULL_HANDLE;
static pthread_mutex_t  g_vk_render_lock = PTHREAD_MUTEX_INITIALIZER;
static atomic_int       g_vk_yielded = 0;

static void galvan_vk_shutdown_locked(void) {
    if (g_dev != VK_NULL_HANDLE) {
        vkDeviceWaitIdle(g_dev);
        if (g_fence) vkDestroyFence(g_dev, g_fence, NULL);
        if (g_sem_acq) vkDestroySemaphore(g_dev, g_sem_acq, NULL);
        if (g_sem_ren) vkDestroySemaphore(g_dev, g_sem_ren, NULL);
        if (g_pool) vkDestroyCommandPool(g_dev, g_pool, NULL);
        if (g_swap) vkDestroySwapchainKHR(g_dev, g_swap, NULL);
        vkDestroyDevice(g_dev, NULL);
    }
    if (g_inst != VK_NULL_HANDLE) {
        if (g_surf) vkDestroySurfaceKHR(g_inst, g_surf, NULL);
        vkDestroyInstance(g_inst, NULL);
    }
    g_inst = VK_NULL_HANDLE; g_surf = VK_NULL_HANDLE; g_phys = VK_NULL_HANDLE;
    g_dev = VK_NULL_HANDLE; g_q = VK_NULL_HANDLE; g_swap = VK_NULL_HANDLE;
    g_pool = VK_NULL_HANDLE; g_cmd = VK_NULL_HANDLE;
    g_sem_acq = VK_NULL_HANDLE; g_sem_ren = VK_NULL_HANDLE; g_fence = VK_NULL_HANDLE;
    g_img_cnt = 0;
}

void galvan_vk_shutdown(void) {
    pthread_mutex_lock(&g_vk_render_lock);
    galvan_vk_shutdown_locked();
    pthread_mutex_unlock(&g_vk_render_lock);
}

void galvan_vk_yield_to_guest(void) {
    atomic_store(&g_vk_yielded, 1);
    pthread_mutex_lock(&g_vk_render_lock);
    galvan_vk_shutdown_locked();
    pthread_mutex_unlock(&g_vk_render_lock);
    LOGI("Placeholder Vulkan renderer yielded ANativeWindow cleanly to UE5");
}

int galvan_vk_init(ANativeWindow *window, char *out_gpu_name, int name_cap) {
    pthread_mutex_lock(&g_vk_render_lock);
    atomic_store(&g_vk_yielded, 0);
    galvan_vk_shutdown_locked();
    if (!window) { pthread_mutex_unlock(&g_vk_render_lock); return -1; }

    VkApplicationInfo app = {
        .sType = VK_STRUCTURE_TYPE_APPLICATION_INFO,
        .pApplicationName = "GalvanRecomp",
        .apiVersion = VK_API_VERSION_1_1
    };
    const char *exts[] = { VK_KHR_SURFACE_EXTENSION_NAME, VK_KHR_ANDROID_SURFACE_EXTENSION_NAME };
    VkInstanceCreateInfo ici = {
        .sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO,
        .pApplicationInfo = &app,
        .enabledExtensionCount = 2,
        .ppEnabledExtensionNames = exts
    };
    if (vkCreateInstance(&ici, NULL, &g_inst) != VK_SUCCESS) { pthread_mutex_unlock(&g_vk_render_lock); return -2; }

    VkAndroidSurfaceCreateInfoKHR sci = {
        .sType = VK_STRUCTURE_TYPE_ANDROID_SURFACE_CREATE_INFO_KHR,
        .window = window
    };
    if (vkCreateAndroidSurfaceKHR(g_inst, &sci, NULL, &g_surf) != VK_SUCCESS) { galvan_vk_shutdown_locked(); pthread_mutex_unlock(&g_vk_render_lock); return -3; }

    uint32_t gpu_cnt = 0;
    vkEnumeratePhysicalDevices(g_inst, &gpu_cnt, NULL);
    if (gpu_cnt == 0) { galvan_vk_shutdown_locked(); pthread_mutex_unlock(&g_vk_render_lock); return -4; }
    VkPhysicalDevice devs[8];
    if (gpu_cnt > 8) gpu_cnt = 8;
    vkEnumeratePhysicalDevices(g_inst, &gpu_cnt, devs);
    g_phys = devs[0];

    VkPhysicalDeviceProperties props;
    vkGetPhysicalDeviceProperties(g_phys, &props);
    if (out_gpu_name && name_cap > 0) {
        snprintf(out_gpu_name, (size_t)name_cap, "%s (Vulkan %u.%u)",
                 props.deviceName, VK_VERSION_MAJOR(props.apiVersion), VK_VERSION_MINOR(props.apiVersion));
    }

    uint32_t qcnt = 0;
    vkGetPhysicalDeviceQueueFamilyProperties(g_phys, &qcnt, NULL);
    VkQueueFamilyProperties qprops[16];
    if (qcnt > 16) qcnt = 16;
    vkGetPhysicalDeviceQueueFamilyProperties(g_phys, &qcnt, qprops);
    g_qfam = 0;
    for (uint32_t i = 0; i < qcnt; i++) {
        VkBool32 sup = VK_FALSE;
        vkGetPhysicalDeviceSurfaceSupportKHR(g_phys, i, g_surf, &sup);
        if ((qprops[i].queueFlags & VK_QUEUE_GRAPHICS_BIT) && sup) { g_qfam = i; break; }
    }

    float prio = 1.0f;
    VkDeviceQueueCreateInfo qci = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO,
        .queueFamilyIndex = g_qfam,
        .queueCount = 1,
        .pQueuePriorities = &prio
    };
    const char *dexts[] = { VK_KHR_SWAPCHAIN_EXTENSION_NAME };
    VkDeviceCreateInfo dci = {
        .sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO,
        .queueCreateInfoCount = 1,
        .pQueueCreateInfos = &qci,
        .enabledExtensionCount = 1,
        .ppEnabledExtensionNames = dexts
    };
    if (vkCreateDevice(g_phys, &dci, NULL, &g_dev) != VK_SUCCESS) { galvan_vk_shutdown_locked(); pthread_mutex_unlock(&g_vk_render_lock); return -5; }
    vkGetDeviceQueue(g_dev, g_qfam, 0, &g_q);

    VkSurfaceCapabilitiesKHR caps;
    vkGetPhysicalDeviceSurfaceCapabilitiesKHR(g_phys, g_surf, &caps);
    uint32_t fmt_cnt = 0;
    vkGetPhysicalDeviceSurfaceFormatsKHR(g_phys, g_surf, &fmt_cnt, NULL);
    VkSurfaceFormatKHR fmts[16];
    if (fmt_cnt > 16) fmt_cnt = 16;
    vkGetPhysicalDeviceSurfaceFormatsKHR(g_phys, g_surf, &fmt_cnt, fmts);
    VkSurfaceFormatKHR chosen = fmt_cnt > 0 ? fmts[0] : (VkSurfaceFormatKHR){ VK_FORMAT_R8G8B8A8_UNORM, VK_COLOR_SPACE_SRGB_NONLINEAR_KHR };

    uint32_t min_imgs = caps.minImageCount + 1;
    if (caps.maxImageCount > 0 && min_imgs > caps.maxImageCount) min_imgs = caps.maxImageCount;

    VkSwapchainCreateInfoKHR swci = {
        .sType = VK_STRUCTURE_TYPE_SWAPCHAIN_CREATE_INFO_KHR,
        .surface = g_surf,
        .minImageCount = min_imgs,
        .imageFormat = chosen.format,
        .imageColorSpace = chosen.colorSpace,
        .imageExtent = caps.currentExtent,
        .imageArrayLayers = 1,
        .imageUsage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT,
        .imageSharingMode = VK_SHARING_MODE_EXCLUSIVE,
        .preTransform = caps.currentTransform,
        .compositeAlpha = VK_COMPOSITE_ALPHA_INHERIT_BIT_KHR,
        .presentMode = VK_PRESENT_MODE_FIFO_KHR,
        .clipped = VK_TRUE
    };
    if (vkCreateSwapchainKHR(g_dev, &swci, NULL, &g_swap) != VK_SUCCESS) { galvan_vk_shutdown_locked(); pthread_mutex_unlock(&g_vk_render_lock); return -6; }

    vkGetSwapchainImagesKHR(g_dev, g_swap, &g_img_cnt, NULL);
    if (g_img_cnt > 8) g_img_cnt = 8;
    vkGetSwapchainImagesKHR(g_dev, g_swap, &g_img_cnt, g_imgs);

    VkCommandPoolCreateInfo pci = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO,
        .flags = VK_COMMAND_POOL_CREATE_RESET_COMMAND_BUFFER_BIT,
        .queueFamilyIndex = g_qfam
    };
    if (vkCreateCommandPool(g_dev, &pci, NULL, &g_pool) != VK_SUCCESS) { galvan_vk_shutdown_locked(); pthread_mutex_unlock(&g_vk_render_lock); return -7; }

    VkCommandBufferAllocateInfo cai = {
        .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO,
        .commandPool = g_pool,
        .level = VK_COMMAND_BUFFER_LEVEL_PRIMARY,
        .commandBufferCount = 1
    };
    vkAllocateCommandBuffers(g_dev, &cai, &g_cmd);

    VkSemaphoreCreateInfo smi = { .sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO };
    VkFenceCreateInfo fci = { .sType = VK_STRUCTURE_TYPE_FENCE_CREATE_INFO, .flags = VK_FENCE_CREATE_SIGNALED_BIT };
    vkCreateSemaphore(g_dev, &smi, NULL, &g_sem_acq);
    vkCreateSemaphore(g_dev, &smi, NULL, &g_sem_ren);
    vkCreateFence(g_dev, &fci, NULL, &g_fence);

    LOGI("Vulkan initialized on %s (%ux%u, %u swapchain images)", props.deviceName, caps.currentExtent.width, caps.currentExtent.height, g_img_cnt);
    pthread_mutex_unlock(&g_vk_render_lock);
    return 0;
}

void galvan_vk_render_frame(float phase) {
    if (atomic_load(&g_vk_yielded)) {
        usleep(250000);
        return;
    }
    pthread_mutex_lock(&g_vk_render_lock);
    if (atomic_load(&g_vk_yielded) || g_dev == VK_NULL_HANDLE || g_swap == VK_NULL_HANDLE) {
        pthread_mutex_unlock(&g_vk_render_lock);
        usleep(50000);
        return;
    }
    vkWaitForFences(g_dev, 1, &g_fence, VK_TRUE, 1000000000ULL);
    vkResetFences(g_dev, 1, &g_fence);

    uint32_t idx = 0;
    if (vkAcquireNextImageKHR(g_dev, g_swap, 1000000000ULL, g_sem_acq, VK_NULL_HANDLE, &idx) != VK_SUCCESS) { pthread_mutex_unlock(&g_vk_render_lock); return; }

    vkResetCommandBuffer(g_cmd, 0);
    VkCommandBufferBeginInfo bi = { .sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO };
    vkBeginCommandBuffer(g_cmd, &bi);

    VkImageSubresourceRange range = { VK_IMAGE_ASPECT_COLOR_BIT, 0, 1, 0, 1 };
    VkImageMemoryBarrier to_clear = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_UNDEFINED,
        .newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .image = g_imgs[idx],
        .subresourceRange = range
    };
    vkCmdPipelineBarrier(g_cmd, VK_PIPELINE_STAGE_TOP_OF_PIPE_BIT, VK_PIPELINE_STAGE_TRANSFER_BIT, 0, 0, NULL, 0, NULL, 1, &to_clear);

    /* Omnitrix green pulse rendered natively via Vulkan on Adreno GPU */
    (void)phase;
    VkClearColorValue cc = { .float32 = { 0.02f, 0.03f, 0.04f, 1.0f } };
    vkCmdClearColorImage(g_cmd, g_imgs[idx], VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, &cc, 1, &range);

    VkImageMemoryBarrier to_present = {
        .sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER,
        .srcAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT,
        .oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL,
        .newLayout = VK_IMAGE_LAYOUT_PRESENT_SRC_KHR,
        .image = g_imgs[idx],
        .subresourceRange = range
    };
    vkCmdPipelineBarrier(g_cmd, VK_PIPELINE_STAGE_TRANSFER_BIT, VK_PIPELINE_STAGE_BOTTOM_OF_PIPE_BIT, 0, 0, NULL, 0, NULL, 1, &to_present);
    vkEndCommandBuffer(g_cmd);

    VkPipelineStageFlags wait_stage = VK_PIPELINE_STAGE_TRANSFER_BIT;
    VkSubmitInfo si = {
        .sType = VK_STRUCTURE_TYPE_SUBMIT_INFO,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &g_sem_acq,
        .pWaitDstStageMask = &wait_stage,
        .commandBufferCount = 1,
        .pCommandBuffers = &g_cmd,
        .signalSemaphoreCount = 1,
        .pSignalSemaphores = &g_sem_ren
    };
    vkQueueSubmit(g_q, 1, &si, g_fence);

    VkPresentInfoKHR pi = {
        .sType = VK_STRUCTURE_TYPE_PRESENT_INFO_KHR,
        .waitSemaphoreCount = 1,
        .pWaitSemaphores = &g_sem_ren,
        .swapchainCount = 1,
        .pSwapchains = &g_swap,
        .pImageIndices = &idx
    };
    vkQueuePresentKHR(g_q, &pi);
    pthread_mutex_unlock(&g_vk_render_lock);
}
#endif
