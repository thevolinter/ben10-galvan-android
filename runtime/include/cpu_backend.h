#ifndef GALVAN_CPU_BACKEND_H
#define GALVAN_CPU_BACKEND_H

#include <stdint.h>
#include <stddef.h>
#include "pe.h"

/*
 * Galvan CPU Execution Backend Abstraction
 * Decouples the proven Win64 OS/CRT + Adreno Vulkan 1.3 bridge from the x86-64 CPU engine:
 *   - GALVAN_CPU_BACKEND_UNICORN2:       Embedded Unicorn2 ARM64 TCG (current, single-core)
 *   - GALVAN_CPU_BACKEND_BOX64:          Multithreaded Box64 ARM64 Dynarec
 *   - GALVAN_CPU_BACKEND_CRANELIFT_LAZY: Rust iced-x86 + Cranelift ARM64 Lazy JIT with
 *                                        persistent ASLR-safe disk cache (galvanjit-v1)
 */
typedef enum {
    GALVAN_CPU_BACKEND_UNICORN2       = 0,
    GALVAN_CPU_BACKEND_BOX64          = 1,
    GALVAN_CPU_BACKEND_CRANELIFT_LAZY = 2
} GalvanCpuBackendKind;

typedef struct {
    GalvanCpuBackendKind kind;
    const char *name;
    int  (*init)(void *state, const GalvanPeImage *pe, uint64_t thunk_base, uint64_t thunk_count, const char *trace_path);
    int  (*run_slice)(void *state, uint64_t max_insns);
    int  (*map_region)(uint64_t addr, size_t size);
    int  (*unmap_region)(uint64_t addr, size_t size);
    void (*shutdown)(void *state);
} GalvanCpuBackendOps;

#endif
