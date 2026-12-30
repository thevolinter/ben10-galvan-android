#ifndef GALVAN_X64_JIT_H
#define GALVAN_X64_JIT_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "cpu.h"
#include "pe.h"

#define GALVAN_BUILD_VERSION "v12.4.6 (vc152) Box64 StrongMem Turbo + Zero-Copy VK + 2x FG"
#define GALVAN_JIT_SENTINEL_RET 0x7FFF0000ULL
#define GALVAN_JIT_STACK_SIZE   (8u * 1024u * 1024u)
#define GALVAN_BRIDGE_TABLE_VA  0x7FF00000ULL
#define GALVAN_BRIDGE_TABLE_SZ  0x20000u

typedef enum GalvanJitState {
    JIT_STATE_UNINIT   = 0,
    JIT_STATE_READY    = 1,
    JIT_STATE_RUNNING  = 2,
    JIT_STATE_RETURNED = 3,
    JIT_STATE_EXIT     = 4,
    JIT_STATE_FAULT    = 5,
    JIT_STATE_INIT_ERR = 6
} GalvanJitState;

typedef struct GalvanX64JitState {
    void           *emu; /* Box64 x64emu_t* */
    GalvanCpuContext ctx;
    GalvanJitState  state;
    uint32_t        worker_id;

    uint64_t        image_mapped_start;
    uint64_t        image_mapped_end;
    uint64_t        thunk_base;
    uint64_t        thunk_end;

    uint8_t        *stack_mem;
    size_t          stack_size;
    uint8_t        *static_tls_mem;
    size_t          static_tls_size;
    uint8_t        *teb_peb_mem;
    uint64_t       *tls_slots_mem;
    uint8_t        *bridge_mem;
    uint8_t        *trampoline_mem;

    FILE           *trace_fp;
    uint64_t        iat_call_count;
    uint64_t        live_rip;
    const char     *active_iat_name;
    char            last_iat_name[128];
    char            status_detail[256];
} GalvanX64JitState;

int  galvan_jit_init(GalvanX64JitState *st, const GalvanPeImage *pe,
                     uint64_t thunk_base, uint64_t thunk_count,
                     const char *trace_log_path);
int  galvan_jit_run_slice(GalvanX64JitState *st, uint64_t timeout_us);
void galvan_jit_format_status(const GalvanX64JitState *st, char *buf, size_t buf_sz);
void galvan_jit_shutdown(GalvanX64JitState *st);

int  galvan_jit_map_region(uint64_t addr, size_t size);
int  galvan_jit_unmap_region(uint64_t addr, size_t size);
int  galvan_jit_spawn_thread(uint64_t start_rip, uint64_t param, uint32_t tid,
                             void *sync_obj, int start_suspended);
void galvan_jit_trace_printf(const char *fmt, ...);
void galvan_jit_sample_threads(void);
void *galvan_jit_cb_thread_init(uint32_t tid);
void  galvan_jit_cb_invoke2(void *cb_ctx, uint64_t fn_rip, uint64_t arg1_rcx, uint64_t arg2_rdx);
void galvan_sync_wait_if_suspended(void *sync_obj);
void galvan_sync_notify_thread_exit(void *sync_obj, uint32_t exit_code);

#endif
