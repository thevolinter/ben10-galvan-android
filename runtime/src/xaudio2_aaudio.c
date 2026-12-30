#include "xaudio2_aaudio.h"
#include "cpu.h"
#include "dispatch.h"
#include "x64_jit.h"

#include <stdint.h>
#include <stddef.h>
#include <string.h>
#include <stdatomic.h>
#include <sys/mman.h>
#include <unistd.h>
#include <pthread.h>

#ifdef __ANDROID__
#include <aaudio/AAudio.h>
#if defined(__aarch64__)
#include <arm_neon.h>
#endif
#endif

/* ---------------------------------------------------------------------------
 * Lock-free Stereo Float32 Ring Buffer -> Android AAudio (48000 Hz, 2ch)
 * ------------------------------------------------------------------------- */
#define XA_OUT_RATE     48000u
#define XA_RING_FRAMES  65536u           /* power of 2 (~1.36s @ 48 kHz) */
#define XA_RING_MASK    (XA_RING_FRAMES - 1u)
#define XA_MAX_VOICES   16

static float         g_ring_pcm[XA_RING_FRAMES * 2u];
static atomic_uint   g_ring_rd = 0;
static atomic_uint   g_ring_wr = 0;
static atomic_uint_fast64_t g_samples_played = 0;
static float         g_master_vol = 1.0f;
static float         g_voice_vol  = 1.0f;
static uint64_t      g_submit_count = 0;
static uint64_t      g_last_ctx = 0;
static float         g_peak_in = 0.0f;
static atomic_uint   g_aaudio_cb_count = 0;
static atomic_int    g_audio_muted = 0;
void galvan_xaudio2_set_mute(int muted) { atomic_store_explicit(&g_audio_muted, muted ? 1 : 0, memory_order_release); }

/* v11.2.4: Real async XAudio2 callback thread (executes OnBufferEnd in Box64 ARM64 DynaRec!) */
#define XA_CB_QSIZE 64
typedef struct {
    uint64_t p_callback;
    uint64_t p_ctx;
    uint64_t on_buf_end;
    uint32_t gen;
} XaCbItem;
static XaCbItem        g_cb_q[XA_CB_QSIZE];
static uint32_t        g_cb_rd = 0, g_cb_wr = 0;
static atomic_uint     g_cb_gen = 1;
static pthread_mutex_t g_cb_mtx = PTHREAD_MUTEX_INITIALIZER;
static pthread_cond_t  g_cb_cv  = PTHREAD_COND_INITIALIZER;
static int             g_cb_started = 0;
static uint64_t        g_cb_fired = 0;

static void *xa_cb_thread_fn(void *arg) {
    (void)arg;
    void *cb_ctx = galvan_jit_cb_thread_init(2999u);
    galvan_jit_trace_printf("[XAUDIO2] Async OnBufferEnd callback thread LIVE (ctx=%p)\n", cb_ctx);
    while (1) {
        pthread_mutex_lock(&g_cb_mtx);
        while (g_cb_rd == g_cb_wr) pthread_cond_wait(&g_cb_cv, &g_cb_mtx);
        XaCbItem item = g_cb_q[g_cb_rd & (XA_CB_QSIZE - 1u)];
        g_cb_rd++;
        pthread_mutex_unlock(&g_cb_mtx);
        /* Real-time pace to AAudio playback: wait while > 2048 frames (~42ms) queued */
        for (int w = 0; w < 12; w++) {
            uint32_t rd = atomic_load_explicit(&g_ring_rd, memory_order_acquire);
            uint32_t wr = atomic_load_explicit(&g_ring_wr, memory_order_acquire);
            if ((wr - rd) < 2048u) break;
            usleep(8000);
        }
        if (cb_ctx && item.on_buf_end >= 0x10000ULL &&
            item.gen == atomic_load_explicit(&g_cb_gen, memory_order_acquire)) {
            galvan_jit_cb_invoke2(cb_ctx, item.on_buf_end, item.p_callback, item.p_ctx);
            g_cb_fired++;
            if (g_cb_fired <= 3 || (g_cb_fired % 500ULL) == 0ULL) {
                galvan_jit_trace_printf("[XAUDIO2] Async OnBufferEnd #%llu fired OK!\n", (unsigned long long)g_cb_fired);
            }
        }
    }
    return NULL;
}

static void xa_cb_enqueue(uint64_t p_callback, uint64_t p_ctx, uint64_t on_buf_end) {
    pthread_mutex_lock(&g_cb_mtx);
    if (!g_cb_started) {
        g_cb_started = 1;
        pthread_t th;
        if (pthread_create(&th, NULL, xa_cb_thread_fn, NULL) == 0) pthread_detach(th);
    }
    if ((g_cb_wr - g_cb_rd) < XA_CB_QSIZE) {
        uint32_t cur_gen = atomic_load_explicit(&g_cb_gen, memory_order_acquire);
        g_cb_q[g_cb_wr & (XA_CB_QSIZE - 1u)] = (XaCbItem){ p_callback, p_ctx, on_buf_end, cur_gen };
        g_cb_wr++;
        pthread_cond_signal(&g_cb_cv);
    }
    pthread_mutex_unlock(&g_cb_mtx);
}

typedef struct {
    int      in_use;
    int      started;
    uint32_t sample_rate;
    uint16_t channels;
    uint16_t bits_per_sample;
    int      is_float;
    float    volume;
    uint64_t p_callback;
} GalvanVoiceState;

static GalvanVoiceState g_voices[XA_MAX_VOICES];
static uint8_t         *g_xa_mem = NULL;
static uint64_t         g_xa_thunk_base = 0x7FFE0000ULL;

#ifdef __ANDROID__
static AAudioStream *g_aaudio_stream = NULL;
static int           g_aaudio_started = 0;

static aaudio_data_callback_result_t aaudio_data_cb(
    AAudioStream *stream, void *userData, void *audioData, int32_t numFrames)
{
    (void)stream; (void)userData;
    float *out = (float *)audioData;
    uint32_t rd = atomic_load_explicit(&g_ring_rd, memory_order_relaxed);
    uint32_t wr = atomic_load_explicit(&g_ring_wr, memory_order_acquire);
    uint32_t avail = wr - rd;
    uint32_t n = (numFrames > 0) ? (uint32_t)numFrames : 0u;
    uint32_t take = (n < avail) ? n : avail;
    float gain = atomic_load_explicit(&g_audio_muted, memory_order_acquire) ? 0.0f : (g_master_vol * g_voice_vol);

    uint32_t i = 0;
#if defined(__aarch64__)
    float32x4_t vgain = vdupq_n_f32(gain);
    float32x4_t vmin  = vdupq_n_f32(-1.0f);
    float32x4_t vmax  = vdupq_n_f32(1.0f);
    for (; i + 1u < take; i += 2u) {
        uint32_t p0 = (rd + i) & XA_RING_MASK;
        if (p0 + 1u < XA_RING_FRAMES) {
            float32x4_t s = vld1q_f32(&g_ring_pcm[p0 * 2u]);
            s = vmulq_f32(s, vgain);
            s = vminq_f32(vmaxq_f32(s, vmin), vmax);
            vst1q_f32(&out[i * 2u], s);
            continue;
        }
        break;
    }
#endif
    for (; i < take; i++) {
        uint32_t idx = ((rd + i) & XA_RING_MASK) * 2u;
        float l = g_ring_pcm[idx]     * gain;
        float r = g_ring_pcm[idx + 1] * gain;
        if (l > 1.0f) l = 1.0f; else if (l < -1.0f) l = -1.0f;
        if (r > 1.0f) r = 1.0f; else if (r < -1.0f) r = -1.0f;
        out[i * 2u]     = l;
        out[i * 2u + 1] = r;
    }
    if (take < n) {
        memset(out + take * 2u, 0, (size_t)(n - take) * 2u * sizeof(float));
    }
    atomic_store_explicit(&g_ring_rd, rd + take, memory_order_release);
    atomic_fetch_add_explicit(&g_samples_played, (uint64_t)n, memory_order_relaxed);
    atomic_fetch_add_explicit(&g_aaudio_cb_count, 1u, memory_order_relaxed);
    return AAUDIO_CALLBACK_RESULT_CONTINUE;
}

static void aaudio_ensure_started(void) {
    if (g_aaudio_stream) {
        if (!g_aaudio_started) {
            AAudioStream_requestStart(g_aaudio_stream);
            g_aaudio_started = 1;
        }
        return;
    }
    AAudioStreamBuilder *builder = NULL;
    if (AAudio_createStreamBuilder(&builder) != AAUDIO_OK || !builder) {
        galvan_jit_trace_printf("[XAUDIO2] AAudio_createStreamBuilder failed\n");
        return;
    }
    AAudioStreamBuilder_setDirection(builder, AAUDIO_DIRECTION_OUTPUT);
    AAudioStreamBuilder_setSharingMode(builder, AAUDIO_SHARING_MODE_SHARED);
    AAudioStreamBuilder_setSampleRate(builder, (int32_t)XA_OUT_RATE);
    AAudioStreamBuilder_setChannelCount(builder, 2);
    AAudioStreamBuilder_setFormat(builder, AAUDIO_FORMAT_PCM_FLOAT);
    AAudioStreamBuilder_setPerformanceMode(builder, AAUDIO_PERFORMANCE_MODE_LOW_LATENCY);
    AAudioStreamBuilder_setUsage(builder, AAUDIO_USAGE_GAME);
    AAudioStreamBuilder_setContentType(builder, AAUDIO_CONTENT_TYPE_SONIFICATION);
    AAudioStreamBuilder_setDataCallback(builder, aaudio_data_cb, NULL);

    aaudio_result_t r = AAudioStreamBuilder_openStream(builder, &g_aaudio_stream);
    AAudioStreamBuilder_delete(builder);
    if (r != AAUDIO_OK || !g_aaudio_stream) {
        galvan_jit_trace_printf("[XAUDIO2] AAudio openStream failed: %d\n", (int)r);
        g_aaudio_stream = NULL;
        return;
    }
    r = AAudioStream_requestStart(g_aaudio_stream);
    g_aaudio_started = (r == AAUDIO_OK) ? 1 : 0;
    galvan_jit_trace_printf("[XAUDIO2] AAudio stream LIVE: %d Hz, %d ch, buf=%d frames\n",
                            AAudioStream_getSampleRate(g_aaudio_stream),
                            AAudioStream_getChannelCount(g_aaudio_stream),
                            AAudioStream_getBufferCapacityInFrames(g_aaudio_stream));
}

void galvan_xaudio2_shutdown(void) {
    if (g_aaudio_stream) {
        AAudioStream_requestStop(g_aaudio_stream);
        AAudioStream_close(g_aaudio_stream);
        g_aaudio_stream = NULL;
        g_aaudio_started = 0;
    }
}
#else
static void aaudio_ensure_started(void) {}
void galvan_xaudio2_shutdown(void) {}
#endif

static void ring_push_stereo(float l, float r) {
    uint32_t wr = atomic_load_explicit(&g_ring_wr, memory_order_relaxed);
    uint32_t rd = atomic_load_explicit(&g_ring_rd, memory_order_acquire);
    if ((wr - rd) >= (XA_RING_FRAMES - 1u)) {
        /* Drop oldest frame if completely full to keep latency bounded */
        atomic_store_explicit(&g_ring_rd, rd + 1u, memory_order_release);
    }
    uint32_t idx = (wr & XA_RING_MASK) * 2u;
    g_ring_pcm[idx]     = l;
    g_ring_pcm[idx + 1] = r;
    atomic_store_explicit(&g_ring_wr, wr + 1u, memory_order_release);
}

/* ---------------------------------------------------------------------------
 * Guest COM Vtables & Object Layout (64 KB zero-copy mapped region)
 * ------------------------------------------------------------------------- */
static void ensure_xa_mem(void) {
    if (g_xa_mem) return;
    g_xa_mem = (uint8_t *)mmap(NULL, 65536u, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    if (g_xa_mem == MAP_FAILED) { g_xa_mem = NULL; return; }
    memset(g_xa_mem, 0, 65536u);
    galvan_jit_map_region((uint64_t)(uintptr_t)g_xa_mem, 65536u);

    uint64_t tb = g_xa_thunk_base;
    /* IXAudio2 vtable @ +0x0000 (18 methods) */
    uint64_t *vt_xa = (uint64_t *)(g_xa_mem + 0x0000);
    vt_xa[0]  = tb + 0x3A08ULL; /* QueryInterface */
    vt_xa[1]  = tb + 0x3A10ULL; /* AddRef */
    vt_xa[2]  = tb + 0x3A18ULL; /* Release */
    vt_xa[3]  = tb + 0x3A20ULL; /* RegisterForCallbacks */
    vt_xa[4]  = tb + 0x3A28ULL; /* UnregisterForCallbacks */
    vt_xa[5]  = tb + 0x3A30ULL; /* CreateSourceVoice */
    vt_xa[6]  = tb + 0x3A38ULL; /* CreateSubmixVoice */
    vt_xa[7]  = tb + 0x3A40ULL; /* CreateMasteringVoice */
    vt_xa[8]  = tb + 0x3A48ULL; /* StartEngine */
    vt_xa[9]  = tb + 0x3A50ULL; /* StopEngine */
    vt_xa[10] = tb + 0x3A58ULL; /* CommitChanges */
    vt_xa[11] = tb + 0x3A60ULL; /* GetPerformanceData */
    vt_xa[12] = tb + 0x3A68ULL; /* SetDebugConfiguration */
    for (int i = 13; i < 18; i++) vt_xa[i] = tb + 0x3A78ULL;

    /* Helper to populate IXAudio2Voice base methods [0..18] */
    uint64_t *vt_master = (uint64_t *)(g_xa_mem + 0x0100);
    uint64_t *vt_source = (uint64_t *)(g_xa_mem + 0x0200);
    uint64_t *vt_submix = (uint64_t *)(g_xa_mem + 0x0400);
    uint64_t *bases[3] = { vt_master, vt_source, vt_submix };
    for (int b = 0; b < 3; b++) {
        uint64_t *v = bases[b];
        for (int i = 0; i < 19; i++) v[i] = tb + 0x3A78ULL; /* S_OK default */
        v[0]  = tb + 0x3A70ULL; /* GetVoiceDetails */
        v[12] = tb + 0x3A80ULL; /* SetVolume */
        v[13] = tb + 0x3A88ULL; /* GetVolume */
        v[18] = tb + 0x3A90ULL; /* DestroyVoice */
    }
    /* IXAudio2MasteringVoice [19] = GetChannelMask */
    vt_master[19] = tb + 0x3A98ULL;

    /* IXAudio2SourceVoice [19..28] */
    vt_source[19] = tb + 0x3AA0ULL; /* Start */
    vt_source[20] = tb + 0x3AA8ULL; /* Stop */
    vt_source[21] = tb + 0x3AB0ULL; /* SubmitSourceBuffer */
    vt_source[22] = tb + 0x3AB8ULL; /* FlushSourceBuffers */
    vt_source[23] = tb + 0x3A78ULL; /* Discontinuity */
    vt_source[24] = tb + 0x3A78ULL; /* ExitLoop */
    vt_source[25] = tb + 0x3AC0ULL; /* GetState */
    vt_source[26] = tb + 0x3A78ULL; /* SetFrequencyRatio */
    vt_source[27] = tb + 0x3AC8ULL; /* GetFrequencyRatio */
    vt_source[28] = tb + 0x3AD0ULL; /* SetSourceSampleRate */

    /* Instantiate singleton IXAudio2, MasteringVoice, SubmixVoice */
    uint64_t base_va = (uint64_t)(uintptr_t)g_xa_mem;
    *(uint64_t *)(g_xa_mem + 0x0600) = base_va + 0x0000ULL; /* IXAudio2 obj */
    *(uint64_t *)(g_xa_mem + 0x0640) = base_va + 0x0100ULL; /* MasteringVoice obj */
    *(uint64_t *)(g_xa_mem + 0x0680) = base_va + 0x0400ULL; /* SubmixVoice obj */
}

/* ---------------------------------------------------------------------------
 * XAudio2 Export & COM Method Shims
 * ------------------------------------------------------------------------- */
static void shim_XAudio2Create(GalvanCpuContext *ctx) {
    /* HRESULT XAudio2Create(IXAudio2 **ppXAudio2, UINT32 Flags, XAUDIO2_PROCESSOR Proc) */
    ensure_xa_mem();
    if (!g_xa_mem || ctx->rcx < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    uint64_t xa_obj = (uint64_t)(uintptr_t)(g_xa_mem + 0x0600);
    memcpy((void *)(uintptr_t)ctx->rcx, &xa_obj, 8);
    aaudio_ensure_started();
    galvan_jit_trace_printf("[XAUDIO2] XAudio2Create -> IXAudio2=0x%llx (S_OK)\n", (unsigned long long)xa_obj);
    ctx->rax = 0ULL; /* S_OK */
}

static const uint8_t k_iid_IUnknown[16] = {
    0x00,0x00,0x00,0x00, 0x00,0x00, 0x00,0x00, 0xC0,0x00, 0x00,0x00,0x00,0x00,0x00,0x46
};
static const uint8_t k_iid_IXAudio2[16] = {
    0xCF,0xE3,0x02,0x2B, 0x0B,0x2E, 0xC3,0x4E, 0xBE,0x45, 0x1B,0x2A,0x3F,0xE7,0x21,0x0D
};
static void shim_xa_QueryInterface(GalvanCpuContext *ctx) {
    int ok = 0;
    if (ctx->rdx >= 0x10000ULL) {
        const uint8_t *riid = (const uint8_t *)(uintptr_t)ctx->rdx;
        if (memcmp(riid, k_iid_IUnknown, 16) == 0 || memcmp(riid, k_iid_IXAudio2, 16) == 0) ok = 1;
    }
    if (ctx->r8 >= 0x10000ULL) {
        uint64_t val = ok ? ctx->rcx : 0ULL;
        memcpy((void *)(uintptr_t)ctx->r8, &val, 8);
    }
    if (!ok && g_xa_mem && ctx->rdx >= 0x10000ULL) {
        static int s_qi_fail_logs = 0;
        if (s_qi_fail_logs < 16) {
            uint32_t d1 = 0; memcpy(&d1, (const void *)(uintptr_t)ctx->rdx, 4);
            uint64_t off = ctx->rcx - (uint64_t)(uintptr_t)g_xa_mem;
            galvan_jit_trace_printf("[XAUDIO2] IMMDev::QueryInterface E_NOINTERFACE (this=+0x%llx, iid.d1=0x%08x)\n",
                                    (unsigned long long)off, d1);
            s_qi_fail_logs++;
        }
    }
    ctx->rax = ok ? 0ULL : 0x80004002ULL; /* S_OK or E_NOINTERFACE */
}
static void shim_xa_AddRef(GalvanCpuContext *ctx)  { ctx->rax = 2ULL; }
static void shim_xa_Release(GalvanCpuContext *ctx) { ctx->rax = 1ULL; }
static void shim_xa_GenericOk(GalvanCpuContext *ctx) { ctx->rax = 0ULL; }

static void shim_xa_CreateMasteringVoice(GalvanCpuContext *ctx) {
    /* HRESULT CreateMasteringVoice(this, ppMasteringVoice, InputChannels, InputSampleRate, ...) */
    ensure_xa_mem();
    if (!g_xa_mem || ctx->rdx < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    uint64_t mv = (uint64_t)(uintptr_t)(g_xa_mem + 0x0640);
    memcpy((void *)(uintptr_t)ctx->rdx, &mv, 8);
    aaudio_ensure_started();
    galvan_jit_trace_printf("[XAUDIO2] CreateMasteringVoice(ch=%u rate=%u) -> 0x%llx\n",
                            (unsigned)ctx->r8, (unsigned)ctx->r9, (unsigned long long)mv);
    ctx->rax = 0ULL;
}

static void shim_xa_CreateSubmixVoice(GalvanCpuContext *ctx) {
    ensure_xa_mem();
    if (!g_xa_mem || ctx->rdx < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    uint64_t sv = (uint64_t)(uintptr_t)(g_xa_mem + 0x0680);
    memcpy((void *)(uintptr_t)ctx->rdx, &sv, 8);
    ctx->rax = 0ULL;
}

static void shim_xa_CreateSourceVoice(GalvanCpuContext *ctx) {
    /* HRESULT CreateSourceVoice(this, ppSourceVoice, pSourceFormat, Flags, ...) */
    ensure_xa_mem();
    if (!g_xa_mem || ctx->rdx < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    int slot = 0;
    for (int i = 0; i < XA_MAX_VOICES; i++) {
        if (!g_voices[i].in_use) { slot = i; break; }
    }
    GalvanVoiceState *vs = &g_voices[slot];
    memset(vs, 0, sizeof(*vs));
    vs->in_use = 1;
    vs->sample_rate = XA_OUT_RATE;
    vs->channels = 2;
    vs->bits_per_sample = 32;
    vs->is_float = 1;
    vs->volume = 1.0f;
    if (ctx->rsp >= 0x10000ULL) {
        uint64_t cb = 0;
        memcpy(&cb, (const void *)(uintptr_t)(ctx->rsp + 0x30), 8);
        if (cb >= 0x10000ULL) vs->p_callback = cb;
    }

    if (ctx->r8 >= 0x10000ULL) {
        const uint8_t *wf = (const uint8_t *)(uintptr_t)ctx->r8;
        uint16_t tag = 0, ch = 2, bps = 16;
        uint32_t rate = XA_OUT_RATE;
        memcpy(&tag,  wf + 0, 2);
        memcpy(&ch,   wf + 2, 2);
        memcpy(&rate, wf + 4, 4);
        memcpy(&bps,  wf + 14, 2);
        if (ch >= 1 && ch <= 8) vs->channels = ch;
        if (rate >= 8000 && rate <= 192000) vs->sample_rate = rate;
        if (bps == 16 || bps == 24 || bps == 32) vs->bits_per_sample = bps;
        if (tag == 3) {
            vs->is_float = 1;
        } else if (tag == 1) {
            vs->is_float = 0;
        } else if (tag == 0xFFFE) {
            uint32_t sub = 0;
            memcpy(&sub, wf + 24, 4); /* SubFormat Data1: 1=PCM, 3=IEEE_FLOAT */
            vs->is_float = (sub == 3) ? 1 : 0;
        }
    }

    uint8_t *obj = g_xa_mem + 0x0700 + (size_t)slot * 64u;
    uint64_t base_va = (uint64_t)(uintptr_t)g_xa_mem;
    *(uint64_t *)(obj + 0) = base_va + 0x0200ULL; /* IXAudio2SourceVoice vtable */
    *(uint64_t *)(obj + 8) = (uint64_t)slot;
    uint64_t obj_va = (uint64_t)(uintptr_t)obj;
    memcpy((void *)(uintptr_t)ctx->rdx, &obj_va, 8);
    galvan_jit_trace_printf("[XAUDIO2] CreateSourceVoice slot=%d rate=%u ch=%u bits=%u float=%d -> 0x%llx\n",
                            slot, vs->sample_rate, vs->channels, vs->bits_per_sample, vs->is_float,
                            (unsigned long long)obj_va);
    ctx->rax = 0ULL;
}

static GalvanVoiceState *voice_from_this(uint64_t this_ptr) {
    if (!g_xa_mem || this_ptr < 0x10000ULL) return &g_voices[0];
    uint64_t base = (uint64_t)(uintptr_t)(g_xa_mem + 0x0700);
    if (this_ptr >= base && this_ptr < base + (uint64_t)XA_MAX_VOICES * 64ULL) {
        uint64_t slot = *(uint64_t *)(uintptr_t)(this_ptr + 8);
        if (slot < (uint64_t)XA_MAX_VOICES) return &g_voices[slot];
    }
    return &g_voices[0];
}

static void shim_xa_StartEngine(GalvanCpuContext *ctx) {
    aaudio_ensure_started();
    ctx->rax = 0ULL;
}

static void shim_xa_StopEngine(GalvanCpuContext *ctx) {
    (void)ctx;
}

static void shim_xa_GetPerformanceData(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) memset((void *)(uintptr_t)ctx->rdx, 0, 64);
}

static void shim_xa_GetVoiceDetails(GalvanCpuContext *ctx) {
    /* struct XAUDIO2_VOICE_DETAILS { UINT32 CreationFlags, ActiveFlags, InputChannels, InputSampleRate; } */
    if (ctx->rdx >= 0x10000ULL) {
        uint32_t d[4] = { 0u, 0u, 2u, XA_OUT_RATE };
        memcpy((void *)(uintptr_t)ctx->rdx, d, sizeof(d));
    }
}

static void shim_xa_SetVolume(GalvanCpuContext *ctx) {
    float vol = 1.0f;
    memcpy(&vol, &ctx->xmm[1], 4);
    if (vol < 0.0f) vol = 0.0f;
    if (vol > 2.0f) vol = 2.0f;
    int is_master = (g_xa_mem && ctx->rcx == (uint64_t)(uintptr_t)(g_xa_mem + 0x0640)) ? 1 : 0;
    if (is_master) g_master_vol = vol; else g_voice_vol = vol;
    static int s_vol_logs = 0;
    if (s_vol_logs < 16) {
        galvan_jit_trace_printf("[XAUDIO2] SetVolume(%s) -> %.3f (master=%.2f voice=%.2f)\n",
                                is_master ? "master" : "voice", vol, g_master_vol, g_voice_vol);
        s_vol_logs++;
    }
    ctx->rax = 0ULL;
}

static void shim_xa_GetVolume(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) {
        float vol = (g_xa_mem && ctx->rcx == (uint64_t)(uintptr_t)(g_xa_mem + 0x0640)) ? g_master_vol : g_voice_vol;
        memcpy((void *)(uintptr_t)ctx->rdx, &vol, 4);
    }
}

static void shim_xa_DestroyVoice(GalvanCpuContext *ctx) {
    GalvanVoiceState *vs = voice_from_this(ctx->rcx);
    atomic_fetch_add_explicit(&g_cb_gen, 1u, memory_order_acq_rel);
    if (vs) { vs->started = 0; vs->in_use = 0; }
}

static void shim_xa_GetChannelMask(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) {
        uint32_t mask = 0x3u; /* SPEAKER_FRONT_LEFT | SPEAKER_FRONT_RIGHT */
        memcpy((void *)(uintptr_t)ctx->rdx, &mask, 4);
    }
    ctx->rax = 0ULL;
}

static void shim_xa_SourceStart(GalvanCpuContext *ctx) {
    GalvanVoiceState *vs = voice_from_this(ctx->rcx);
    if (vs) vs->started = 1;
    aaudio_ensure_started();
    galvan_jit_trace_printf("[XAUDIO2] SourceVoice::Start\n");
    ctx->rax = 0ULL;
}

static void shim_xa_SourceStop(GalvanCpuContext *ctx) {
    GalvanVoiceState *vs = voice_from_this(ctx->rcx);
    if (vs) vs->started = 0;
    ctx->rax = 0ULL;
}

static void shim_xa_SubmitSourceBuffer(GalvanCpuContext *ctx) {
    if (ctx->rdx < 0x10000ULL) { ctx->rax = 0ULL; return; }
    GalvanVoiceState *vs = voice_from_this(ctx->rcx);
    const uint8_t *xb = (const uint8_t *)(uintptr_t)ctx->rdx;
    uint32_t audio_bytes = 0;
    uint64_t p_data = 0;
    uint64_t p_ctx  = 0;
    memcpy(&audio_bytes, xb + 0x04, 4);
    memcpy(&p_data,      xb + 0x08, 8);
    memcpy(&p_ctx,       xb + 0x24, 8); /* #pragma pack(1): pContext is at +0x24! */
    g_last_ctx = p_ctx;

    if (p_data >= 0x10000ULL && audio_bytes > 0 && audio_bytes <= 16u * 1024u * 1024u) {
        uint32_t ch   = vs->channels ? vs->channels : 2u;
        uint32_t bps  = vs->bits_per_sample ? vs->bits_per_sample : 32u;
        uint32_t fsz  = ch * (bps / 8u);
        if (fsz > 0) {
            uint32_t in_frames = audio_bytes / fsz;
            const uint8_t *src = (const uint8_t *)(uintptr_t)p_data;
            uint32_t in_rate = vs->sample_rate ? vs->sample_rate : XA_OUT_RATE;
            double ratio = (double)in_rate / (double)XA_OUT_RATE;
            uint32_t out_frames = (in_rate == XA_OUT_RATE)
                                ? in_frames
                                : (uint32_t)((double)in_frames / ratio);

            for (uint32_t of = 0; of < out_frames; of++) {
                uint32_t inf = (in_rate == XA_OUT_RATE) ? of : (uint32_t)((double)of * ratio);
                if (inf >= in_frames) inf = in_frames - 1u;
                const uint8_t *fp = src + (size_t)inf * fsz;
                float l = 0.0f, r = 0.0f;
                if (vs->is_float && bps == 32) {
                    const float *fl = (const float *)fp;
                    l = fl[0];
                    r = (ch >= 2) ? fl[1] : fl[0];
                } else if (bps == 16) {
                    const int16_t *s16 = (const int16_t *)fp;
                    l = (float)s16[0] * (1.0f / 32768.0f);
                    r = (ch >= 2) ? ((float)s16[1] * (1.0f / 32768.0f)) : l;
                } else if (bps == 32) {
                    const int32_t *s32 = (const int32_t *)fp;
                    l = (float)s32[0] * (1.0f / 2147483648.0f);
                    r = (ch >= 2) ? ((float)s32[1] * (1.0f / 2147483648.0f)) : l;
                }
                float al = (l < 0.0f) ? -l : l;
                float ar = (r < 0.0f) ? -r : r;
                if (al > g_peak_in) g_peak_in = al;
                if (ar > g_peak_in) g_peak_in = ar;
                ring_push_stereo(l, r);
            }
            g_submit_count++;
            if (g_submit_count <= 5 || (g_submit_count % 500ULL) == 0ULL) {
                galvan_jit_trace_printf("[XAUDIO2] SubmitSourceBuffer #%llu bytes=%u frames=%u peak=%.4f vol=%.2f*%.2f aacb=%u\n",
                                        (unsigned long long)g_submit_count, audio_bytes, in_frames,
                                        g_peak_in, g_master_vol, g_voice_vol,
                                        atomic_load_explicit(&g_aaudio_cb_count, memory_order_relaxed));
                g_peak_in = 0.0f;
            }
        }
    }
    /* v11.2.4: Queue real async IXAudio2VoiceCallback::OnBufferEnd on dedicated Box64 callback thread */
    if (vs && vs->p_callback >= 0x10000ULL) {
        uint64_t vtbl = 0, on_buf_end = 0;
        memcpy(&vtbl, (const void *)(uintptr_t)vs->p_callback, 8);
        if (vtbl >= 0x10000ULL) {
            memcpy(&on_buf_end, (const void *)(uintptr_t)(vtbl + 32ULL), 8); /* slot 4: OnBufferEnd */
            if (on_buf_end >= 0x10000ULL) {
                xa_cb_enqueue(vs->p_callback, p_ctx, on_buf_end);
            }
        }
    }
    ctx->rax = 0ULL;
}

static void shim_xa_FlushSourceBuffers(GalvanCpuContext *ctx) {
    uint32_t wr = atomic_load_explicit(&g_ring_wr, memory_order_acquire);
    atomic_store_explicit(&g_ring_rd, wr, memory_order_release);
    ctx->rax = 0ULL;
}

static void shim_xa_GetState(GalvanCpuContext *ctx) {
    /* struct XAUDIO2_VOICE_STATE { void* pCurrentBufferContext; UINT32 BuffersQueued; UINT64 SamplesPlayed; } */
    if (ctx->rdx >= 0x10000ULL) {
        uint8_t *dst = (uint8_t *)(uintptr_t)ctx->rdx;
        uint32_t rd = atomic_load_explicit(&g_ring_rd, memory_order_acquire);
        uint32_t wr = atomic_load_explicit(&g_ring_wr, memory_order_acquire);
        uint32_t queued_frames = wr - rd;
        uint32_t bufs = (queued_frames + 1023u) / 1024u;
        if (bufs > 3u) bufs = 3u;
        uint64_t played = atomic_load_explicit(&g_samples_played, memory_order_relaxed);
        /* #pragma pack(1): XAUDIO2_VOICE_STATE is 20 bytes! Writing 24 bytes corrupted caller stack! */
        memset(dst, 0, 20);
        memcpy(dst + 0x00, &g_last_ctx, 8);
        memcpy(dst + 0x08, &bufs, 4);
        memcpy(dst + 0x0C, &played, 8);
    }
}

static void shim_xa_GetFrequencyRatio(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) {
        float one = 1.0f;
        memcpy((void *)(uintptr_t)ctx->rdx, &one, 4);
    }
}

static void shim_xa_SetSourceSampleRate(GalvanCpuContext *ctx) {
    GalvanVoiceState *vs = voice_from_this(ctx->rcx);
    if (vs && ctx->rdx >= 8000ULL && ctx->rdx <= 192000ULL) {
        vs->sample_rate = (uint32_t)ctx->rdx;
    }
    ctx->rax = 0ULL;
}


/* ---------------------------------------------------------------------------
 * v6.9: Minimal IMMDeviceEnumerator / IMMDeviceCollection / IMMDevice / IPropertyStore
 * UE5 FMixerPlatformXAudio2 calls CoCreateInstance(CLSID_MMDeviceEnumerator) BEFORE
 * calling XAudio2Create. Returning E_NOINTERFACE in v6.8 aborted audio init early!
 * ------------------------------------------------------------------------- */
static void shim_mm_QueryInterface(GalvanCpuContext *ctx) {
    /* Only succeed for IUnknown or the object's own exact COM interface;
     * returning S_OK for unsupported IIDs (like IMMEndpoint) causes wrong vtable dispatch! */
    static const uint8_t k_iid_MMDevEnum[16] = {
        0xD2,0x64,0x56,0xA9, 0x14,0x96, 0x35,0x4F, 0xA7,0x46, 0xDE,0x8D,0xB6,0x36,0x17,0xE6
    };
    static const uint8_t k_iid_MMDevCol[16] = {
        0xBE,0xA1,0xD7,0x0B, 0x1A,0x7A, 0xDB,0x44, 0x83,0x97, 0xCC,0x53,0x92,0x38,0x7B,0x5E
    };
    static const uint8_t k_iid_MMDev[16] = {
        0x3F,0x06,0x66,0xD6, 0x87,0x15, 0x43,0x4E, 0x81,0xF1, 0xB9,0x48,0xE8,0x07,0x36,0x3F
    };
    static const uint8_t k_iid_PropStore[16] = {
        0xEB,0x8E,0x6D,0x88, 0xF2,0x8C, 0x46,0x44, 0x8D,0x02, 0xCD,0xBA,0x1D,0xBD,0xCF,0x99
    };
    /* IID_IMMEndpoint = {1BE09788-6894-4089-8586-9A2A6C265AC5} */
    static const uint8_t k_iid_MMEndpoint[16] = {
        0x88,0x97,0xE0,0x1B, 0x94,0x68, 0x89,0x40, 0x85,0x86, 0x9A,0x2A, 0x6C,0x26,0x5A,0xC5
    };
    int ok = 0;
    uint64_t out_obj = ctx->rcx;
    if (g_xa_mem && ctx->rdx >= 0x10000ULL) {
        const uint8_t *riid = (const uint8_t *)(uintptr_t)ctx->rdx;
        uint64_t base_va = (uint64_t)(uintptr_t)g_xa_mem;
        if (memcmp(riid, k_iid_IUnknown, 16) == 0) ok = 1;
        else if (ctx->rcx == base_va + 0x1100ULL && memcmp(riid, k_iid_MMDevEnum, 16) == 0) ok = 1;
        else if (ctx->rcx == base_va + 0x1140ULL && memcmp(riid, k_iid_MMDevCol, 16) == 0) ok = 1;
        else if (ctx->rcx == base_va + 0x1180ULL && memcmp(riid, k_iid_MMDev, 16) == 0) ok = 1;
        else if ((ctx->rcx == base_va + 0x1180ULL || ctx->rcx == base_va + 0x1600ULL) && memcmp(riid, k_iid_MMEndpoint, 16) == 0) {
            ok = 1;
            out_obj = base_va + 0x1600ULL;
            static int s_ep_logs = 0;
            if (s_ep_logs < 8) {
                galvan_jit_trace_printf("[XAUDIO2] IMMDevice::QueryInterface(IID_IMMEndpoint) -> 0x%llx (S_OK)\n", (unsigned long long)out_obj);
                s_ep_logs++;
            }
        }
        else if (ctx->rcx == base_va + 0x11C0ULL && memcmp(riid, k_iid_PropStore, 16) == 0) ok = 1;
        else if (ctx->rcx == base_va + 0x1600ULL && memcmp(riid, k_iid_MMDev, 16) == 0) { ok = 1; out_obj = base_va + 0x1180ULL; }
        if (!ok) {
            static int s_mm_qi_fail = 0;
            if (s_mm_qi_fail < 16) {
                uint32_t d1 = 0; memcpy(&d1, riid, 4);
                galvan_jit_trace_printf("[XAUDIO2] mm_QueryInterface E_NOINTERFACE (this=+0x%llx, iid.d1=0x%08x)\n",
                                        (unsigned long long)(ctx->rcx - base_va), d1);
                s_mm_qi_fail++;
            }
        }
    }
    if (ctx->r8 >= 0x10000ULL) {
        uint64_t val = ok ? out_obj : 0ULL;
        memcpy((void *)(uintptr_t)ctx->r8, &val, 8);
    }
    ctx->rax = ok ? 0ULL : 0x80004002ULL; /* S_OK or E_NOINTERFACE */
}
static void shim_mm_AddRef(GalvanCpuContext *ctx)  { ctx->rax = 2ULL; }
static void shim_mm_Release(GalvanCpuContext *ctx) { ctx->rax = 1ULL; }
static void shim_mm_GenericOk(GalvanCpuContext *ctx) { ctx->rax = 0ULL; }
static void shim_mm_EndpointGetDataFlow(GalvanCpuContext *ctx) {
    /* HRESULT GetDataFlow(this, EDataFlow *pDataFlow [rdx]) -> 0 = eRender */
    if (ctx->rdx >= 0x10000ULL) {
        uint32_t flow = 0u; /* eRender */
        memcpy((void *)(uintptr_t)ctx->rdx, &flow, 4);
    }
    static int s_df_logs = 0;
    if (s_df_logs < 8) {
        galvan_jit_trace_printf("[XAUDIO2] IMMEndpoint::GetDataFlow -> eRender (S_OK)\n");
        s_df_logs++;
    }
    ctx->rax = 0ULL;
}

static uint32_t g_mm_enum_count = 1u;

static void shim_mm_EnumAudioEndpoints(GalvanCpuContext *ctx) {
    /* HRESULT EnumAudioEndpoints(this, dataFlow, dwStateMask, IMMDeviceCollection **ppDevices) */
    /* dataFlow: 0=eRender, 1=eCapture, 2=eAll */
    static int s_eae_logs = 0;
    if (s_eae_logs < 8) {
        galvan_jit_trace_printf("[XAUDIO2] EnumAudioEndpoints(flow=%llu, mask=0x%llx)\n",
                                (unsigned long long)ctx->rdx, (unsigned long long)ctx->r8);
        s_eae_logs++;
    }
    g_mm_enum_count = (ctx->rdx == 1ULL) ? 0u : 1u;
    ensure_xa_mem();
    if (!g_xa_mem || ctx->r9 < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    uint64_t col = (uint64_t)(uintptr_t)(g_xa_mem + 0x1140);
    memcpy((void *)(uintptr_t)ctx->r9, &col, 8);
    ctx->rax = 0ULL;
}

static void shim_mm_GetDefaultAudioEndpoint(GalvanCpuContext *ctx) {
    /* HRESULT GetDefaultAudioEndpoint(this, dataFlow, role, IMMDevice **ppEndpoint) */
    static int s_gdae_logs = 0;
    if (s_gdae_logs < 8) {
        galvan_jit_trace_printf("[XAUDIO2] GetDefaultAudioEndpoint(flow=%llu, role=%llu)\n",
                                (unsigned long long)ctx->rdx, (unsigned long long)ctx->r8);
        s_gdae_logs++;
    }
    if (ctx->rdx == 1ULL) {
        /* eCapture (microphone): no capture device -> E_NOTFOUND (0x80070490) */
        if (ctx->r9 >= 0x10000ULL) {
            uint64_t zero = 0ULL;
            memcpy((void *)(uintptr_t)ctx->r9, &zero, 8);
        }
        ctx->rax = 0x80070490ULL;
        return;
    }
    ensure_xa_mem();
    if (!g_xa_mem || ctx->r9 < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    uint64_t dev = (uint64_t)(uintptr_t)(g_xa_mem + 0x1180);
    memcpy((void *)(uintptr_t)ctx->r9, &dev, 8);
    ctx->rax = 0ULL;
}

static void shim_mm_GetDevice(GalvanCpuContext *ctx) {
    ensure_xa_mem();
    if (!g_xa_mem || ctx->r8 < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    uint64_t dev = (uint64_t)(uintptr_t)(g_xa_mem + 0x1180);
    memcpy((void *)(uintptr_t)ctx->r8, &dev, 8);
    ctx->rax = 0ULL;
}

static void shim_mm_ColGetCount(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) {
        uint32_t cnt = g_mm_enum_count;
        memcpy((void *)(uintptr_t)ctx->rdx, &cnt, 4);
    }
    ctx->rax = 0ULL;
}

static void shim_mm_ColItem(GalvanCpuContext *ctx) {
    ensure_xa_mem();
    if (!g_xa_mem || ctx->r8 < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    uint64_t dev = (uint64_t)(uintptr_t)(g_xa_mem + 0x1180);
    memcpy((void *)(uintptr_t)ctx->r8, &dev, 8);
    ctx->rax = 0ULL;
}

static void shim_mm_DevOpenPropertyStore(GalvanCpuContext *ctx) {
    ensure_xa_mem();
    if (!g_xa_mem || ctx->r8 < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    uint64_t ps = (uint64_t)(uintptr_t)(g_xa_mem + 0x11C0);
    memcpy((void *)(uintptr_t)ctx->r8, &ps, 8);
    ctx->rax = 0ULL;
}

static void shim_mm_DevGetId(GalvanCpuContext *ctx) {
    static int s_gid_logs = 0;
    if (s_gid_logs < 8) {
        galvan_jit_trace_printf("[XAUDIO2] IMMDevice::GetId -> {galvan-aaudio-default}\n");
        s_gid_logs++;
    }
    ensure_xa_mem();
    if (!g_xa_mem || ctx->rdx < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    uint64_t id_va = (uint64_t)(uintptr_t)(g_xa_mem + 0x1200);
    memcpy((void *)(uintptr_t)ctx->rdx, &id_va, 8);
    ctx->rax = 0ULL;
}

static void shim_mm_DevGetState(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) {
        uint32_t active = 1u; /* DEVICE_STATE_ACTIVE */
        memcpy((void *)(uintptr_t)ctx->rdx, &active, 4);
    }
    ctx->rax = 0ULL;
}

static void shim_ac_GetMixFormat(GalvanCpuContext *ctx) {
    ensure_xa_mem();
    if (!g_xa_mem || ctx->rdx < 0x10000ULL) { ctx->rax = 0x80004005ULL; return; }
    uint64_t wf_va = (uint64_t)(uintptr_t)(g_xa_mem + 0x1300);
    memcpy((void *)(uintptr_t)ctx->rdx, &wf_va, 8);
    ctx->rax = 0ULL;
}
static void shim_ac_GetBufferSize(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) { uint32_t frames = 1536u; memcpy((void *)(uintptr_t)ctx->rdx, &frames, 4); }
    ctx->rax = 0ULL;
}
static void shim_ac_GetDevicePeriod(GalvanCpuContext *ctx) {
    uint64_t per = 100000ULL;
    if (ctx->rdx >= 0x10000ULL) memcpy((void *)(uintptr_t)ctx->rdx, &per, 8);
    if (ctx->r8  >= 0x10000ULL) memcpy((void *)(uintptr_t)ctx->r8,  &per, 8);
    ctx->rax = 0ULL;
}
static void shim_ac_IsFormatSupported(GalvanCpuContext *ctx) {
    if (ctx->r9 >= 0x10000ULL) { uint64_t zero = 0ULL; memcpy((void *)(uintptr_t)ctx->r9, &zero, 8); }
    ctx->rax = 0ULL;
}
static void shim_asm_GetAudioSessionControl(GalvanCpuContext *ctx) {
    /* HRESULT GetAudioSessionControl(this, pGuid, dwFlags, IAudioSessionControl **ppCtrl [r9]) */
    static int s_gasc_logs = 0;
    if (s_gasc_logs < 8) {
        galvan_jit_trace_printf("[XAUDIO2] IAudioSessionManager::GetAudioSessionControl -> S_OK\n");
        s_gasc_logs++;
    }
    ensure_xa_mem();
    if (g_xa_mem && ctx->r9 >= 0x10000ULL) {
        uint64_t ctrl = (uint64_t)(uintptr_t)(g_xa_mem + 0x1580);
        memcpy((void *)(uintptr_t)ctx->r9, &ctrl, 8);
    }
    ctx->rax = 0ULL;
}

static void shim_mm_DevActivate(GalvanCpuContext *ctx) {
    ensure_xa_mem();
    static const uint8_t k_iid_audioclient_real[16] = {
        0x4C, 0xAD, 0xB9, 0x1C, 0xFA, 0xDB, 0x32, 0x4C,
        0xB1, 0x78, 0xC2, 0xF5, 0x68, 0xA7, 0x03, 0xB2
    };
    if (g_xa_mem && ctx->rdx >= 0x10000ULL && ctx->rsp >= 0x10000ULL) {
        const uint8_t *iid = (const uint8_t *)(uintptr_t)ctx->rdx;
        uint32_t d1 = 0; memcpy(&d1, iid, 4);
        galvan_jit_trace_printf("[XAUDIO2] IMMDevice::Activate(iid.d1=0x%08x)\n", d1);
        uint64_t pp = 0;
        memcpy(&pp, (const void *)(uintptr_t)(ctx->rsp + 0x28), 8);
        if (pp >= 0x10000ULL && memcmp(iid, k_iid_audioclient_real, 16) == 0) {
            uint64_t ac_obj = (uint64_t)(uintptr_t)(g_xa_mem + 0x1480);
            memcpy((void *)(uintptr_t)pp, &ac_obj, 8);
            galvan_jit_trace_printf("[XAUDIO2] IMMDevice::Activate(IAudioClient) -> 0x%llx (S_OK)\n", (unsigned long long)ac_obj);
            ctx->rax = 0ULL;
            return;
        }
        if (pp >= 0x10000ULL && (d1 == 0xBFA971F1u || d1 == 0x77AA99A0u)) {
            /* IID_IAudioSessionManager / IID_IAudioSessionManager2 */
            uint64_t sm_obj = (uint64_t)(uintptr_t)(g_xa_mem + 0x1500);
            memcpy((void *)(uintptr_t)pp, &sm_obj, 8);
            galvan_jit_trace_printf("[XAUDIO2] IMMDevice::Activate(IAudioSessionManager) -> 0x%llx (S_OK)\n", (unsigned long long)sm_obj);
            ctx->rax = 0ULL;
            return;
        }
    }
    ctx->rax = 0x80004002ULL;
}

static void shim_mm_PropGetCount(GalvanCpuContext *ctx) {
    if (ctx->rdx >= 0x10000ULL) { uint32_t one = 1u; memcpy((void *)(uintptr_t)ctx->rdx, &one, 4); }
    ctx->rax = 0ULL;
}

static void shim_mm_PropGetValue(GalvanCpuContext *ctx) {
    /* HRESULT GetValue(this, REFPROPERTYKEY key [rdx], PROPVARIANT *pv [r8]) */
    ensure_xa_mem();
    if (!g_xa_mem || ctx->r8 < 0x10000ULL) { ctx->rax = 0ULL; return; }
    uint8_t *pv = (uint8_t *)(uintptr_t)ctx->r8;
    memset(pv, 0, 24);

    static int s_prop_logs = 0;
    /* PKEY_AudioEngine_DeviceFormat fmtid = {F19F064D-082C-4E27-BC73-6882A1BB8E4C} */
    static const uint8_t k_fmt_devformat[16] = {
        0x4D, 0x06, 0x9F, 0xF1, 0x2C, 0x08, 0x27, 0x4E,
        0xBC, 0x73, 0x68, 0x82, 0xA1, 0xBB, 0x8E, 0x4C
    };
    /* PKEY_AudioEngine_OEMFormat fmtid = {E4870E26-3CC5-4CD2-BA46-CA0A9A70ED04} */
    static const uint8_t k_fmt_oemformat[16] = {
        0x26, 0x0E, 0x87, 0xE4, 0xC5, 0x3C, 0xD2, 0x4C,
        0xBA, 0x46, 0xCA, 0x0A, 0x9A, 0x70, 0xED, 0x04
    };
    /* PKEY_Device_FriendlyName / DeviceDesc fmtid = {A45C254E-DF1C-4EFD-8020-67D146A850E0} */
    static const uint8_t k_fmt_friendly[16] = {
        0x4E, 0x25, 0x5C, 0xA4, 0x1C, 0xDF, 0xFD, 0x4E,
        0x80, 0x20, 0x67, 0xD1, 0x46, 0xA8, 0x50, 0xE0
    };
    /* PKEY_AudioEndpoint_FormFactor fmtid = {1DA5D803-D492-4EDD-8C23-E0C0FFEE7F0E} */
    static const uint8_t k_fmt_endpoint[16] = {
        0x03, 0xD8, 0xA5, 0x1D, 0x92, 0xD4, 0xDD, 0x4E,
        0x8C, 0x23, 0xE0, 0xC0, 0xFF, 0xEE, 0x7F, 0x0E
    };

    if (ctx->rdx >= 0x10000ULL) {
        const uint8_t *key = (const uint8_t *)(uintptr_t)ctx->rdx;
        if (s_prop_logs < 24) {
            uint32_t d1 = 0, pid = 0;
            memcpy(&d1, key, 4); memcpy(&pid, key + 16, 4);
            galvan_jit_trace_printf("[XAUDIO2] IPropertyStore::GetValue(d1=0x%08x pid=%u)\n", d1, pid);
            s_prop_logs++;
        }
        if (memcmp(key, k_fmt_devformat, 16) == 0 || memcmp(key, k_fmt_oemformat, 16) == 0) {
            /* Return VT_BLOB (65) pointing to 40-byte WAVEFORMATEXTENSIBLE @ +0x1300 */
            uint16_t vt_blob = 65u;
            uint32_t cb_size = 40u;
            uint64_t blob_va = (uint64_t)(uintptr_t)(g_xa_mem + 0x1300);
            memcpy(pv + 0,  &vt_blob, 2);
            memcpy(pv + 8,  &cb_size, 4);
            memcpy(pv + 16, &blob_va, 8);
            ctx->rax = 0ULL;
            return;
        }
        if (memcmp(key, k_fmt_friendly, 16) == 0) {
            uint16_t vt_lpwstr = 31u;
            uint64_t str_va = (uint64_t)(uintptr_t)(g_xa_mem + 0x1240);
            memcpy(pv + 0, &vt_lpwstr, 2);
            memcpy(pv + 8, &str_va, 8);
            ctx->rax = 0ULL;
            return;
        }
        if (memcmp(key, k_fmt_endpoint, 16) == 0) {
            uint16_t vt_ui4 = 19u;
            uint32_t speakers = 1u; /* EndpointFormFactor::Speakers */
            memcpy(pv + 0, &vt_ui4, 2);
            memcpy(pv + 8, &speakers, 4);
            ctx->rax = 0ULL;
            return;
        }
    }
    /* Unknown property: leave VT_EMPTY (0) safely */
    ctx->rax = 0ULL;
}

static void init_mmdev_tables(void) {
    if (!g_xa_mem) return;
    uint64_t tb = g_xa_thunk_base;
    uint64_t base_va = (uint64_t)(uintptr_t)g_xa_mem;

    /* IMMDeviceEnumerator vtable @ +0x1000 */
    uint64_t *vt_enum = (uint64_t *)(g_xa_mem + 0x1000);
    vt_enum[0] = tb + 0x3B00ULL; /* QI */
    vt_enum[1] = tb + 0x3B08ULL; /* AddRef */
    vt_enum[2] = tb + 0x3B10ULL; /* Release */
    vt_enum[3] = tb + 0x3B18ULL; /* EnumAudioEndpoints */
    vt_enum[4] = tb + 0x3B20ULL; /* GetDefaultAudioEndpoint */
    vt_enum[5] = tb + 0x3B28ULL; /* GetDevice */
    vt_enum[6] = tb + 0x3B30ULL; /* RegisterEndpointNotificationCallback */
    vt_enum[7] = tb + 0x3B30ULL; /* UnregisterEndpointNotificationCallback */

    /* IMMDeviceCollection vtable @ +0x1040 */
    uint64_t *vt_col = (uint64_t *)(g_xa_mem + 0x1040);
    vt_col[0] = tb + 0x3B00ULL;
    vt_col[1] = tb + 0x3B08ULL;
    vt_col[2] = tb + 0x3B10ULL;
    vt_col[3] = tb + 0x3B38ULL; /* GetCount */
    vt_col[4] = tb + 0x3B40ULL; /* Item */

    /* IMMDevice vtable @ +0x1080 */
    uint64_t *vt_dev = (uint64_t *)(g_xa_mem + 0x1080);
    vt_dev[0] = tb + 0x3B00ULL;
    vt_dev[1] = tb + 0x3B08ULL;
    vt_dev[2] = tb + 0x3B10ULL;
    vt_dev[3] = tb + 0x3B48ULL; /* Activate */
    vt_dev[4] = tb + 0x3B50ULL; /* OpenPropertyStore */
    vt_dev[5] = tb + 0x3B58ULL; /* GetId */
    vt_dev[6] = tb + 0x3B60ULL; /* GetState */

    /* IPropertyStore vtable @ +0x10C0 */
    uint64_t *vt_ps = (uint64_t *)(g_xa_mem + 0x10C0);
    vt_ps[0] = tb + 0x3B00ULL;
    vt_ps[1] = tb + 0x3B08ULL;
    vt_ps[2] = tb + 0x3B10ULL;
    vt_ps[3] = tb + 0x3B68ULL; /* GetCount */
    vt_ps[4] = tb + 0x3B30ULL; /* GetAt */
    vt_ps[5] = tb + 0x3B70ULL; /* GetValue */
    vt_ps[6] = tb + 0x3B30ULL; /* SetValue */
    vt_ps[7] = tb + 0x3B30ULL; /* Commit */

    /* Objects @ +0x1100, +0x1140, +0x1180, +0x11C0 */
    *(uint64_t *)(g_xa_mem + 0x1100) = base_va + 0x1000ULL; /* IMMDeviceEnumerator */
    *(uint64_t *)(g_xa_mem + 0x1140) = base_va + 0x1040ULL; /* IMMDeviceCollection */
    *(uint64_t *)(g_xa_mem + 0x1180) = base_va + 0x1080ULL; /* IMMDevice */
    *(uint64_t *)(g_xa_mem + 0x11C0) = base_va + 0x10C0ULL; /* IPropertyStore */
    uint64_t *vt_ac = (uint64_t *)(g_xa_mem + 0x1400);
    vt_ac[0]  = tb + 0x3B00ULL;
    vt_ac[1]  = tb + 0x3B08ULL;
    vt_ac[2]  = tb + 0x3B10ULL;
    vt_ac[3]  = tb + 0x3B30ULL;
    vt_ac[4]  = tb + 0x3B78ULL;
    vt_ac[5]  = tb + 0x3B30ULL;
    vt_ac[6]  = tb + 0x3B30ULL;
    vt_ac[7]  = tb + 0x3B80ULL;
    vt_ac[8]  = tb + 0x3B88ULL;
    vt_ac[9]  = tb + 0x3B90ULL;
    vt_ac[10] = tb + 0x3B30ULL;
    vt_ac[11] = tb + 0x3B30ULL;
    vt_ac[12] = tb + 0x3B30ULL;
    vt_ac[13] = tb + 0x3B30ULL;
    vt_ac[14] = tb + 0x3B30ULL;
    *(uint64_t *)(g_xa_mem + 0x1480) = base_va + 0x1400ULL; /* IAudioClient */

    /* IAudioSessionManager vtable @ +0x1540, object @ +0x1500 */
    uint64_t *vt_sm = (uint64_t *)(g_xa_mem + 0x1540);
    vt_sm[0] = tb + 0x3B00ULL;
    vt_sm[1] = tb + 0x3B08ULL;
    vt_sm[2] = tb + 0x3B10ULL;
    vt_sm[3] = tb + 0x3B98ULL; /* GetAudioSessionControl */
    for (int i = 4; i < 8; i++) vt_sm[i] = tb + 0x3B30ULL;
    *(uint64_t *)(g_xa_mem + 0x1500) = base_va + 0x1540ULL;

    /* IAudioSessionControl vtable @ +0x15C0, object @ +0x1580 */
    uint64_t *vt_sc = (uint64_t *)(g_xa_mem + 0x15C0);
    vt_sc[0] = tb + 0x3B00ULL;
    vt_sc[1] = tb + 0x3B08ULL;
    vt_sc[2] = tb + 0x3B10ULL;
    for (int i = 3; i < 16; i++) vt_sc[i] = tb + 0x3B30ULL;
    *(uint64_t *)(g_xa_mem + 0x1580) = base_va + 0x15C0ULL;

    /* v11.2.0: IMMEndpoint vtable @ +0x1640, object @ +0x1600 */
    uint64_t *vt_ep = (uint64_t *)(g_xa_mem + 0x1640);
    vt_ep[0] = tb + 0x3B00ULL; /* QI */
    vt_ep[1] = tb + 0x3B08ULL; /* AddRef */
    vt_ep[2] = tb + 0x3B10ULL; /* Release */
    vt_ep[3] = tb + 0x3BA0ULL; /* GetDataFlow */
    *(uint64_t *)(g_xa_mem + 0x1600) = base_va + 0x1640ULL;

    /* UTF-16 Device ID @ +0x1200 and Friendly Name @ +0x1240 */
    const char *id_s = "{galvan-aaudio-default}";
    uint16_t *id_w = (uint16_t *)(g_xa_mem + 0x1200);
    for (int i = 0; id_s[i]; i++) id_w[i] = (uint16_t)id_s[i];
    /* 40-byte WAVEFORMATEXTENSIBLE (48 kHz, 2ch, 32-bit IEEE float) @ +0x1300 */
    uint8_t *wf = g_xa_mem + 0x1300;
    memset(wf, 0, 40);
    uint16_t wFormatTag = 0xFFFEu, nChannels = 2u, nBlockAlign = 8u, wBitsPerSample = 32u, cbSize = 22u, wValidBits = 32u;
    uint32_t nSamplesPerSec = 48000u, nAvgBytesPerSec = 384000u, dwChannelMask = 3u;
    static const uint8_t k_subfmt_float[16] = {
        0x03, 0x00, 0x00, 0x00, 0x00, 0x00, 0x10, 0x00,
        0x80, 0x00, 0x00, 0xAA, 0x00, 0x38, 0x9B, 0x71
    };
    memcpy(wf + 0,  &wFormatTag, 2);
    memcpy(wf + 2,  &nChannels, 2);
    memcpy(wf + 4,  &nSamplesPerSec, 4);
    memcpy(wf + 8,  &nAvgBytesPerSec, 4);
    memcpy(wf + 12, &nBlockAlign, 2);
    memcpy(wf + 14, &wBitsPerSample, 2);
    memcpy(wf + 16, &cbSize, 2);
    memcpy(wf + 18, &wValidBits, 2);
    memcpy(wf + 20, &dwChannelMask, 4);
    memcpy(wf + 24, k_subfmt_float, 16);
    const char *nm_s = "Galvan AAudio Output";
    uint16_t *nm_w = (uint16_t *)(g_xa_mem + 0x1240);
    for (int i = 0; nm_s[i]; i++) nm_w[i] = (uint16_t)nm_s[i];
}

uint64_t galvan_mmdev_get_enumerator_obj(void) {
    ensure_xa_mem();
    if (!g_xa_mem) return 0;
    init_mmdev_tables();
    return (uint64_t)(uintptr_t)(g_xa_mem + 0x1100);
}

void galvan_register_xaudio2_shims(uint64_t thunk_base) {
    g_xa_thunk_base = thunk_base;
    galvan_dispatch_register(thunk_base + 0x3A00ULL, shim_XAudio2Create,          "xaudio2_9.dll!XAudio2Create");
    galvan_dispatch_register(thunk_base + 0x3A08ULL, shim_xa_QueryInterface,      "IXAudio2::QueryInterface");
    galvan_dispatch_register(thunk_base + 0x3A10ULL, shim_xa_AddRef,              "IXAudio2::AddRef");
    galvan_dispatch_register(thunk_base + 0x3A18ULL, shim_xa_Release,             "IXAudio2::Release");
    galvan_dispatch_register(thunk_base + 0x3A20ULL, shim_xa_GenericOk,           "IXAudio2::RegisterForCallbacks");
    galvan_dispatch_register(thunk_base + 0x3A28ULL, shim_xa_GenericOk,           "IXAudio2::UnregisterForCallbacks");
    galvan_dispatch_register(thunk_base + 0x3A30ULL, shim_xa_CreateSourceVoice,   "IXAudio2::CreateSourceVoice");
    galvan_dispatch_register(thunk_base + 0x3A38ULL, shim_xa_CreateSubmixVoice,   "IXAudio2::CreateSubmixVoice");
    galvan_dispatch_register(thunk_base + 0x3A40ULL, shim_xa_CreateMasteringVoice,"IXAudio2::CreateMasteringVoice");
    galvan_dispatch_register(thunk_base + 0x3A48ULL, shim_xa_StartEngine,         "IXAudio2::StartEngine");
    galvan_dispatch_register(thunk_base + 0x3A50ULL, shim_xa_StopEngine,          "IXAudio2::StopEngine");
    galvan_dispatch_register(thunk_base + 0x3A58ULL, shim_xa_GenericOk,           "IXAudio2::CommitChanges");
    galvan_dispatch_register(thunk_base + 0x3A60ULL, shim_xa_GetPerformanceData,  "IXAudio2::GetPerformanceData");
    galvan_dispatch_register(thunk_base + 0x3A68ULL, shim_xa_GenericOk,           "IXAudio2::SetDebugConfiguration");
    galvan_dispatch_register(thunk_base + 0x3A70ULL, shim_xa_GetVoiceDetails,     "IXAudio2Voice::GetVoiceDetails");
    galvan_dispatch_register(thunk_base + 0x3A78ULL, shim_xa_GenericOk,           "IXAudio2Voice::GenericOk");
    galvan_dispatch_register(thunk_base + 0x3A80ULL, shim_xa_SetVolume,           "IXAudio2Voice::SetVolume");
    galvan_dispatch_register(thunk_base + 0x3A88ULL, shim_xa_GetVolume,           "IXAudio2Voice::GetVolume");
    galvan_dispatch_register(thunk_base + 0x3A90ULL, shim_xa_DestroyVoice,        "IXAudio2Voice::DestroyVoice");
    galvan_dispatch_register(thunk_base + 0x3A98ULL, shim_xa_GetChannelMask,      "IXAudio2MasteringVoice::GetChannelMask");
    galvan_dispatch_register(thunk_base + 0x3AA0ULL, shim_xa_SourceStart,         "IXAudio2SourceVoice::Start");
    galvan_dispatch_register(thunk_base + 0x3AA8ULL, shim_xa_SourceStop,          "IXAudio2SourceVoice::Stop");
    galvan_dispatch_register(thunk_base + 0x3AB0ULL, shim_xa_SubmitSourceBuffer,  "IXAudio2SourceVoice::SubmitSourceBuffer");
    galvan_dispatch_register(thunk_base + 0x3AB8ULL, shim_xa_FlushSourceBuffers,  "IXAudio2SourceVoice::FlushSourceBuffers");
    galvan_dispatch_register(thunk_base + 0x3AC0ULL, shim_xa_GetState,            "IXAudio2SourceVoice::GetState");
    galvan_dispatch_register(thunk_base + 0x3AC8ULL, shim_xa_GetFrequencyRatio,   "IXAudio2SourceVoice::GetFrequencyRatio");
    galvan_dispatch_register(thunk_base + 0x3AD0ULL, shim_xa_SetSourceSampleRate, "IXAudio2SourceVoice::SetSourceSampleRate");
    galvan_dispatch_register(thunk_base + 0x3B00ULL, shim_mm_QueryInterface,          "IMMDev::QueryInterface");
    galvan_dispatch_register(thunk_base + 0x3B08ULL, shim_mm_AddRef,                  "IMMDev::AddRef");
    galvan_dispatch_register(thunk_base + 0x3B10ULL, shim_mm_Release,                 "IMMDev::Release");
    galvan_dispatch_register(thunk_base + 0x3B18ULL, shim_mm_EnumAudioEndpoints,      "IMMDeviceEnumerator::EnumAudioEndpoints");
    galvan_dispatch_register(thunk_base + 0x3B20ULL, shim_mm_GetDefaultAudioEndpoint, "IMMDeviceEnumerator::GetDefaultAudioEndpoint");
    galvan_dispatch_register(thunk_base + 0x3B28ULL, shim_mm_GetDevice,               "IMMDeviceEnumerator::GetDevice");
    galvan_dispatch_register(thunk_base + 0x3B30ULL, shim_mm_GenericOk,               "IMMDev::GenericOk");
    galvan_dispatch_register(thunk_base + 0x3B38ULL, shim_mm_ColGetCount,             "IMMDeviceCollection::GetCount");
    galvan_dispatch_register(thunk_base + 0x3B40ULL, shim_mm_ColItem,                 "IMMDeviceCollection::Item");
    galvan_dispatch_register(thunk_base + 0x3B48ULL, shim_mm_DevActivate,             "IMMDevice::Activate");
    galvan_dispatch_register(thunk_base + 0x3B50ULL, shim_mm_DevOpenPropertyStore,    "IMMDevice::OpenPropertyStore");
    galvan_dispatch_register(thunk_base + 0x3B58ULL, shim_mm_DevGetId,                "IMMDevice::GetId");
    galvan_dispatch_register(thunk_base + 0x3B60ULL, shim_mm_DevGetState,             "IMMDevice::GetState");
    galvan_dispatch_register(thunk_base + 0x3B68ULL, shim_mm_PropGetCount,            "IPropertyStore::GetCount");
    galvan_dispatch_register(thunk_base + 0x3B70ULL, shim_mm_PropGetValue,            "IPropertyStore::GetValue");
    galvan_dispatch_register(thunk_base + 0x3B78ULL, shim_ac_GetBufferSize,           "IAudioClient::GetBufferSize");
    galvan_dispatch_register(thunk_base + 0x3B80ULL, shim_ac_IsFormatSupported,       "IAudioClient::IsFormatSupported");
    galvan_dispatch_register(thunk_base + 0x3B88ULL, shim_ac_GetMixFormat,            "IAudioClient::GetMixFormat");
    galvan_dispatch_register(thunk_base + 0x3B90ULL, shim_ac_GetDevicePeriod,         "IAudioClient::GetDevicePeriod");
    galvan_dispatch_register(thunk_base + 0x3B98ULL, shim_asm_GetAudioSessionControl, "IAudioSessionManager::GetAudioSessionControl");
    galvan_dispatch_register(thunk_base + 0x3BA0ULL, shim_mm_EndpointGetDataFlow,     "IMMEndpoint::GetDataFlow");
}
