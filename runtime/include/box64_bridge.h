#ifndef GALVAN_BOX64_BRIDGE_H
#define GALVAN_BOX64_BRIDGE_H

#include <stdint.h>
#include <stddef.h>
#include "cpu.h"

typedef struct x64emu_s x64emu_t;
typedef void (*GalvanBox64ThunkFn)(x64emu_t *emu, uintptr_t thunk_va);

/* One-time global initialization of Box64 ARM64 DynaRec + LSE + custommem */
int  galvan_box64_global_init(void);

/* Notify Box64 custommem about executable/readable guest memory regions */
void galvan_box64_register_mem(uintptr_t addr, size_t size, uint32_t prot);
void galvan_box64_unregister_mem(uintptr_t addr, size_t size);

/* Write a 24-byte onebridge_t (0xCC 'S' 'C' wrapper thunk_va 0xC3) at bridge_dst */
void galvan_box64_write_bridge(void *bridge_dst, GalvanBox64ThunkFn wrapper, uintptr_t thunk_va);

/* Write the 11-byte Box64 exit sentinel (0xCC 'S' 'C' 0ULL) at sentinel_dst */
void galvan_box64_write_exit_sentinel(void *sentinel_dst);

/* Per-thread x64emu_t lifecycle */
x64emu_t *galvan_box64_new_emu(uintptr_t start_rip, uintptr_t stack_base, size_t stack_size,
                               uintptr_t teb_gs_base);
void      galvan_box64_free_emu(x64emu_t *emu);

/* Register accessors between Box64 x64emu_t and GalvanCpuContext */
void galvan_box64_emu_to_ctx(const x64emu_t *emu, GalvanCpuContext *ctx);
void galvan_box64_ctx_to_emu(x64emu_t *emu, const GalvanCpuContext *ctx);
void galvan_box64_set_regs(x64emu_t *emu, uint64_t rip, uint64_t rsp, uint64_t rbp, uint64_t rcx);
uint64_t galvan_box64_get_rip(const x64emu_t *emu);
uint64_t galvan_box64_get_rax(const x64emu_t *emu);
void galvan_box64_set_quit(x64emu_t *emu, int quit);
int  galvan_box64_get_quit(const x64emu_t *emu);

/* Direct fast-path register accessors for hot stubs (memcpy, memset, TlsGetValue, etc.) */
uint64_t *galvan_box64_regs_ptr(x64emu_t *emu); /* RAX=0, RCX=1, RDX=2, RBX=3, RSP=4, RBP=5, RSI=6, RDI=7, R8..R15=8..15 */
void     *galvan_box64_xmm_ptr(x64emu_t *emu, int idx);

/* Handle Box64 ARM64 DynaRec SIGBUS (unaligned atomics) & SIGSEGV (PROT_DYNAREC SMC) */
int  galvan_box64_handle_signal(int sig, void *siginfo, void *ucontext);
uint64_t galvan_box64_pc_to_x64(uintptr_t arm64_pc);
uint64_t galvan_box64_sigbus_count(void);
uint64_t galvan_box64_sigsegv_count(void);

/* Run Box64 ARM64 DynaRec loop until emu->quit != 0 */
void galvan_box64_run(x64emu_t *emu);

#endif
