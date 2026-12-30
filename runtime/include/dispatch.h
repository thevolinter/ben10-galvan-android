#ifndef GALVAN_DISPATCH_H
#define GALVAN_DISPATCH_H

#include "cpu.h"

int         galvan_dispatch_init(size_t capacity_pow2);
void        galvan_dispatch_shutdown(void);
int         galvan_dispatch_register(uint64_t guest_rip, GalvanRecompFn fn, const char *name);
int         galvan_dispatch_call(GalvanCpuContext *ctx, uint64_t target_rip);
const char *galvan_dispatch_name(uint64_t target_rip);
size_t      galvan_dispatch_count(void);

#endif
