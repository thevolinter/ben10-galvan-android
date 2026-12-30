#include "dispatch.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef struct {
    uint64_t       rip;
    GalvanRecompFn fn;
    const char    *name;
} DispatchSlot;

static DispatchSlot *g_table = NULL;
static size_t        g_cap   = 0;
static size_t        g_count = 0;
#define FAST_BASE 0x7FFE0000ULL
#define FAST_SLOTS 2560u
static GalvanRecompFn g_fast_fn[FAST_SLOTS];

static size_t hash_rip(uint64_t rip) {
    rip ^= rip >> 33;
    rip *= 0xff51afd7ed558ccdULL;
    rip ^= rip >> 33;
    return (size_t)rip;
}

int galvan_dispatch_init(size_t capacity_pow2) {
    if (capacity_pow2 < 64) capacity_pow2 = 64;
    g_table = (DispatchSlot *)calloc(capacity_pow2, sizeof(DispatchSlot));
    if (!g_table) return -1;
    g_cap = capacity_pow2;
    g_count = 0;
    memset(g_fast_fn, 0, sizeof(g_fast_fn));
    return 0;
}

void galvan_dispatch_shutdown(void) {
    free(g_table);
    g_table = NULL;
    g_cap = 0;
    g_count = 0;
}

int galvan_dispatch_register(uint64_t guest_rip, GalvanRecompFn fn, const char *name) {
    if (!g_table || !guest_rip || !fn) return -1;
    size_t mask = g_cap - 1;
    size_t idx = hash_rip(guest_rip) & mask;
    for (size_t step = 0; step < g_cap; step++) {
        size_t pos = (idx + step) & mask;
        if (g_table[pos].rip == 0 || g_table[pos].rip == guest_rip) {
            if (g_table[pos].rip == 0) g_count++;
            g_table[pos].rip = guest_rip;
            g_table[pos].fn = fn;
            g_table[pos].name = name;
            if (guest_rip >= FAST_BASE && ((guest_rip - FAST_BASE) & 7ULL) == 0ULL) {
                uint64_t slot = (guest_rip - FAST_BASE) >> 3;
                if (slot < FAST_SLOTS) g_fast_fn[slot] = fn;
            }
            return 0;
        }
    }
    return -2;
}

int galvan_dispatch_call(GalvanCpuContext *ctx, uint64_t target_rip) {
    if (!ctx || !target_rip) return -1;
    if (target_rip >= FAST_BASE && ((target_rip - FAST_BASE) & 7ULL) == 0ULL) {
        uint64_t slot = (target_rip - FAST_BASE) >> 3;
        if (slot < FAST_SLOTS && g_fast_fn[slot]) {
            ctx->rip = target_rip;
            g_fast_fn[slot](ctx);
            return 0;
        }
    }
    if (!g_table) return -1;
    size_t mask = g_cap - 1;
    size_t idx = hash_rip(target_rip) & mask;
    for (size_t step = 0; step < g_cap; step++) {
        size_t pos = (idx + step) & mask;
        if (g_table[pos].rip == target_rip) {
            ctx->rip = target_rip;
            g_table[pos].fn(ctx);
            return 0;
        }
        if (g_table[pos].rip == 0) break;
    }
    fprintf(stderr, "[galvan-dispatch] Unresolved RIP: 0x%llx\n", (unsigned long long)target_rip);
    return -1;
}

const char *galvan_dispatch_name(uint64_t target_rip) {
    if (!g_table || !target_rip) return NULL;
    size_t mask = g_cap - 1;
    size_t idx = hash_rip(target_rip) & mask;
    for (size_t step = 0; step < g_cap; step++) {
        size_t pos = (idx + step) & mask;
        if (g_table[pos].rip == target_rip) {
            return g_table[pos].name ? g_table[pos].name : "<unnamed>";
        }
        if (g_table[pos].rip == 0) break;
    }
    return NULL;
}

size_t galvan_dispatch_count(void) { return g_count; }
