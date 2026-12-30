#ifndef GALVAN_CPU_H
#define GALVAN_CPU_H

#include <stdint.h>
#include <stddef.h>

typedef union {
    uint8_t  u8[16];
    uint16_t u16[8];
    uint32_t u32[4];
    uint64_t u64[2];
    float    f32[4];
    double   f64[2];
} XmmReg;

typedef struct GalvanCpuContext {
    uint64_t rax, rcx, rdx, rbx;
    uint64_t rsp, rbp, rsi, rdi;
    uint64_t r8,  r9,  r10, r11;
    uint64_t r12, r13, r14, r15;
    uint64_t rip;
    uint64_t rflags;
    XmmReg   xmm[16];
    void    *teb;
    uint64_t image_base;
    int      halted;
    int      exit_code;
    uint64_t tail_call_rip;
} GalvanCpuContext;

#define FLAG_CF (1ULL << 0)
#define FLAG_ZF (1ULL << 6)
#define FLAG_SF (1ULL << 7)
#define FLAG_OF (1ULL << 11)

typedef void (*GalvanRecompFn)(GalvanCpuContext *ctx);

#endif
