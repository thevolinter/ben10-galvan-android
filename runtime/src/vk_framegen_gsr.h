#pragma once

#include <stdint.h>
#define VK_USE_PLATFORM_ANDROID_KHR
#include <vulkan/vulkan.h>

#ifdef __cplusplus
extern "C" {
#endif

void galvan_vk_fg_on_device_created(
    VkInstance inst,
    VkPhysicalDevice phys,
    VkDevice dev,
    uint32_t queue_family_index,
    PFN_vkGetInstanceProcAddr gipa,
    PFN_vkGetDeviceProcAddr gdpa);

void galvan_vk_fg_on_swapchain_created(
    VkDevice dev,
    VkSwapchainKHR swapchain,
    uint32_t width,
    uint32_t height,
    VkFormat format,
    int usage_has_transfer);

void galvan_vk_fg_on_swapchain_destroyed(VkSwapchainKHR swapchain);

void galvan_vk_fg_set_enabled(int gsr_enabled, int fg_enabled);
int  galvan_vk_fg_is_enabled(void);
uint64_t galvan_vk_fg_get_synth_count(void);

VkResult galvan_vk_fg_present(
    VkQueue queue,
    const VkPresentInfoKHR *pPresentInfo,
    PFN_vkQueuePresentKHR real_present,
    float last_frametime_ms,
    uint64_t native_frame_num);

#ifdef __cplusplus
}
#endif
