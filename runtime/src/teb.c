#include "teb.h"
#include <pthread.h>
#include <stdlib.h>
#include <string.h>

static pthread_key_t   g_teb_key;
static pthread_once_t  g_teb_once = PTHREAD_ONCE_INIT;
static pthread_mutex_t g_tls_lock = PTHREAD_MUTEX_INITIALIZER;
static uint8_t         g_tls_used[GALVAN_MAX_TLS_SLOTS];
static uint32_t        g_next_tid = 1000;

/* Page-aligned 8 KB TLS slot array for main thread; each worker thread binds
 * its own 8 KB page-aligned array at 0x7FFC8000 in its own Unicorn2 instance. */
static uint64_t g_main_tls_slots[GALVAN_MAX_TLS_SLOTS] __attribute__((aligned(4096)));
static _Thread_local uint64_t *t_tls_slots = NULL;

static void teb_destructor(void *ptr) { free(ptr); }

static void teb_create_key(void) {
    pthread_key_create(&g_teb_key, teb_destructor);
}

void galvan_teb_init(void) {
    pthread_once(&g_teb_once, teb_create_key);
}

GalvanTeb *galvan_teb_current(void) {
    galvan_teb_init();
    GalvanTeb *teb = (GalvanTeb *)pthread_getspecific(g_teb_key);
    if (!teb) {
        teb = (GalvanTeb *)calloc(1, sizeof(GalvanTeb));
        if (!teb) return NULL;
        teb->self = teb;
        pthread_mutex_lock(&g_tls_lock);
        teb->thread_id = g_next_tid++;
        pthread_mutex_unlock(&g_tls_lock);
        pthread_setspecific(g_teb_key, teb);
    }
    return teb;
}

void galvan_teb_set_thread_id(uint32_t tid) {
    GalvanTeb *teb = galvan_teb_current();
    if (teb) teb->thread_id = tid;
}

void galvan_teb_set_tls_slots_ptr(uint64_t *slots) {
    t_tls_slots = slots;
}

uint64_t *galvan_teb_tls_slots_ptr(void) {
    return t_tls_slots ? t_tls_slots : g_main_tls_slots;
}

uint32_t galvan_tls_alloc(void) {
    pthread_mutex_lock(&g_tls_lock);
    for (uint32_t i = 0; i < GALVAN_MAX_TLS_SLOTS; i++) {
        if (!g_tls_used[i]) {
            g_tls_used[i] = 1;
            g_main_tls_slots[i] = 0ULL;
            pthread_mutex_unlock(&g_tls_lock);
            return i;
        }
    }
    pthread_mutex_unlock(&g_tls_lock);
    return 0xFFFFFFFFu;
}

int galvan_tls_free(uint32_t idx) {
    if (idx >= GALVAN_MAX_TLS_SLOTS) return 0;
    pthread_mutex_lock(&g_tls_lock);
    g_tls_used[idx] = 0;
    g_main_tls_slots[idx] = 0ULL;
    pthread_mutex_unlock(&g_tls_lock);
    return 1;
}

void *galvan_tls_get(uint32_t idx) {
    if (idx >= GALVAN_MAX_TLS_SLOTS) return NULL;
    return (void *)(uintptr_t)galvan_teb_tls_slots_ptr()[idx];
}

int galvan_tls_set(uint32_t idx, void *val) {
    if (idx >= GALVAN_MAX_TLS_SLOTS) return 0;
    galvan_teb_tls_slots_ptr()[idx] = (uint64_t)(uintptr_t)val;
    return 1;
}
