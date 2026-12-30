#ifndef GALVAN_XAUDIO2_AAUDIO_H
#define GALVAN_XAUDIO2_AAUDIO_H

#include <stdint.h>

#define GALVAN_XAUDIO2_HMODULE      0x50AA0000ULL
#define GALVAN_XAUDIO2_CREATE_THUNK 0x7FFE3A00ULL

void     galvan_register_xaudio2_shims(uint64_t thunk_base);
void     galvan_xaudio2_shutdown(void);
void     galvan_xaudio2_set_mute(int muted);
uint64_t galvan_mmdev_get_enumerator_obj(void);

#endif
