#ifndef GALVAN_VULKAN_BRIDGE_H
#define GALVAN_VULKAN_BRIDGE_H

#include <stdint.h>

#define GALVAN_VK_HMODULE      0x50564B00ULL
#define GALVAN_VK_THUNK_BASE   0x7FFE4000ULL
#define GALVAN_VK_THUNK_SIZE   0x1000u
#define GALVAN_VK_THUNK_SLOTS  512u

/* Resolves a Vulkan entry point from Android libvulkan.so (or libadrenotools Turnip) and returns a
   guest x86-64 thunk address in [GALVAN_VK_THUNK_BASE, GALVAN_VK_THUNK_BASE + 0x1000),
   or 0 if the symbol does not exist on the host driver. */
uint64_t galvan_vk_bridge_get_proc(void *vk_instance, void *vk_device, const char *name);
int      galvan_vk_bridge_fast_call(uint64_t thunk_va, uint64_t *regs);

uint64_t galvan_vk_bridge_get_present_count(void);
uint64_t galvan_vk_bridge_get_output_present_count(void);
void     galvan_vk_bridge_set_fps_cap(int cap);
void     galvan_vk_bridge_set_driver_path(const char *path);
void     galvan_vk_bridge_set_adrenotools_dirs(const char *hook_dir, const char *tmp_dir);
void     galvan_vk_bridge_set_auto_skip(int enabled);
float    galvan_vk_bridge_get_frametime_ms(void);

void galvan_vk_bridge_set_quality(int aniso, float lod_bias, int vsync);

#endif
