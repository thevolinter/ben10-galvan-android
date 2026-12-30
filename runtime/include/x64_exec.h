#ifndef GALVAN_X64_EXEC_H
#define GALVAN_X64_EXEC_H

#include <stdint.h>
#include <stddef.h>
#include <stdio.h>
#include "cpu.h"
#include "pe.h"

#define GALVAN_X64_SENTINEL_RET  0x7FFF0000ULL
#define GALVAN_X64_STACK_SIZE    (2u * 1024u * 1024u)

enum GalvanX64HaltReason {
    X64_HALT_NONE = 0,
    X64_HALT_STEP_LIMIT = 1,
    X64_HALT_RETURNED = 2,
    X64_HALT_UNIMPL_OP = 3,
    X64_HALT_UNRESOLVED_IAT = 4,
    X64_HALT_FAULT = 5,
    X64_HALT_EXIT = 6
};

typedef struct GalvanX64ExecState {
    GalvanCpuContext ctx;
    uint8_t         *stack_mem;
    size_t           stack_size;
    uint8_t         *static_tls_mem;
    size_t           static_tls_size;
    uint8_t          win_teb[0x1000];
    uint8_t          win_peb[0x1000];
    uint64_t         image_mapped_start;
    uint64_t         image_mapped_end;
    uint64_t         thunk_base;
    uint64_t         thunk_end;
    uint64_t         insn_count;
    uint64_t         iat_call_count;
    uint64_t         last_rip;
    uint64_t         unimpl_rip;
    uint8_t          unimpl_bytes[8];
    int              halt_reason;
    char             last_iat_name[128];
    char             halt_detail[256];
    FILE            *trace_fp;
} GalvanX64ExecState;

int  galvan_x64_init(GalvanX64ExecState *st, const GalvanPeImage *pe,
                     uint64_t thunk_base, uint64_t thunk_count,
                     const char *trace_log_path);
int  galvan_x64_init_raw(GalvanX64ExecState *st, uint64_t entry_rip,
                         uint64_t thunk_base, uint64_t thunk_count,
                         const char *trace_log_path);
int  galvan_x64_run(GalvanX64ExecState *st, uint64_t max_insns);
void galvan_x64_format_status(const GalvanX64ExecState *st, char *buf, size_t buf_sz);
void galvan_x64_shutdown(GalvanX64ExecState *st);

#endif
