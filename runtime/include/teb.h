#ifndef GALVAN_TEB_H
#define GALVAN_TEB_H

#include <stdint.h>

#define GALVAN_MAX_TLS_SLOTS 1024

typedef struct GalvanTeb {
    struct GalvanTeb *self;
    void             *stack_base;
    void             *stack_limit;
    uint32_t          thread_id;
    uint32_t          last_error;
    void             *tls_slots[GALVAN_MAX_TLS_SLOTS];
} GalvanTeb;

void       galvan_teb_init(void);
GalvanTeb *galvan_teb_current(void);
void       galvan_teb_set_thread_id(uint32_t tid);
uint32_t   galvan_tls_alloc(void);
int        galvan_tls_free(uint32_t idx);
void      *galvan_tls_get(uint32_t idx);
int        galvan_tls_set(uint32_t idx, void *val);
uint64_t  *galvan_teb_tls_slots_ptr(void);
void       galvan_teb_set_tls_slots_ptr(uint64_t *slots);

#endif
