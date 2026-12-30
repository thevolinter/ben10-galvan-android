#ifndef GALVAN_WIN64_SHIMS_H
#define GALVAN_WIN64_SHIMS_H

#include <stdint.h>
#include <stddef.h>
#include "cpu.h"

typedef struct {
    uint16_t buttons;
    uint8_t  left_trigger;
    uint8_t  right_trigger;
    int16_t  thumb_lx;
    int16_t  thumb_ly;
    int16_t  thumb_rx;
    int16_t  thumb_ry;
} GalvanGamepadState;

void    *galvan_win_virtual_alloc(void *addr, size_t size, uint32_t alloc_type, uint32_t protect);
int      galvan_win_virtual_free(void *addr, size_t size, uint32_t free_type);
uint64_t galvan_win_qpc(void);
uint64_t galvan_win_qpf(void);

void     galvan_input_set_state(const GalvanGamepadState *state);
void     galvan_input_get_state(GalvanGamepadState *out_state);
void     galvan_input_push_win32_msg(uint32_t msg, uint64_t wparam, uint64_t lparam);
int      galvan_input_pop_win32_msg(uint32_t *out_msg, uint64_t *out_wp, uint64_t *out_lp);
void     galvan_input_set_key(int vk, int down);
int      galvan_input_get_key(int vk);
void     galvan_input_set_cursor(int x, int y);
void     galvan_input_get_cursor(int *out_x, int *out_y);
void     galvan_input_set_wndproc(uint64_t proc);
uint64_t galvan_input_get_wndproc(void);
void     galvan_shim_GetKeyState(GalvanCpuContext *ctx);
void     galvan_shim_GetCursorPos(GalvanCpuContext *ctx);
void     galvan_shim_SetCursorPos(GalvanCpuContext *ctx);
void     galvan_shim_ScreenToClient(GalvanCpuContext *ctx);
void     galvan_shim_ClientToScreen(GalvanCpuContext *ctx);
void     galvan_shim_WindowFromPoint(GalvanCpuContext *ctx);
void     galvan_shim_SetCapture(GalvanCpuContext *ctx);
void     galvan_shim_GetCapture(GalvanCpuContext *ctx);
void     galvan_shim_ReleaseCapture(GalvanCpuContext *ctx);

void     galvan_vulkan_set_native_window(void *anw, int width, int height);
int      galvan_vulkan_get_surface_dims(int *out_w, int *out_h);
void    *galvan_vulkan_get_native_window(void);

/* v6.5 input modes + raw mouse + launcher options */
#define GALVAN_INPUT_KBM    0
#define GALVAN_INPUT_PAD    1
#define GALVAN_INPUT_HYBRID 2
void     galvan_input_set_mode(int mode);
int      galvan_input_get_mode(void);
void     galvan_input_set_raw_registered(int on);
int      galvan_input_raw_registered(void);
void     galvan_input_look(int dx, int dy, int max_w, int max_h);

void     galvan_register_core_shims(uint64_t thunk_base);

#endif
