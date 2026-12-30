#ifndef GALVAN_VULKAN_RENDERER_H
#define GALVAN_VULKAN_RENDERER_H

#ifdef __ANDROID__
#include <android/native_window.h>
int  galvan_vk_init(ANativeWindow *window, char *out_gpu_name, int name_cap);
void galvan_vk_render_frame(float phase);
void galvan_vk_yield_to_guest(void);
void galvan_vk_shutdown(void);
#endif

#endif
