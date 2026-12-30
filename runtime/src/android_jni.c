#define _GNU_SOURCE
#include "vulkan_bridge.h"
#include "xaudio2_aaudio.h"
#include <stdlib.h>
#include <unistd.h>
#include <sched.h>
#include <sys/resource.h>
#include <jni.h>
#include <android/native_window_jni.h>
#include <android/log.h>
#include <stdio.h>
#include <string.h>
#include "pe.h"
#include "teb.h"
#include "dispatch.h"
#include "x64_jit.h"
#include "win64_shims.h"
#include "vulkan_renderer.h"
void galvan_window_set(int x, int y, int w, int h, int has_pos, int has_size);
void galvan_window_origin(int *x, int *y);
void galvan_client_dims(int *w, int *h);

#define LOGI(...) __android_log_print(ANDROID_LOG_INFO, "GalvanNative", __VA_ARGS__)

static void galvan_pin_prime_core(void) {
    int best_cpu = -1;
    long best_freq = 0;
    for (int cpu = 0; cpu < 16; cpu++) {
        char path[96];
        snprintf(path, sizeof(path), "/sys/devices/system/cpu/cpu%d/cpufreq/cpuinfo_max_freq", cpu);
        FILE *f = fopen(path, "r");
        if (!f) continue;
        long freq = 0;
        if (fscanf(f, "%ld", &freq) == 1 && freq > best_freq) {
            best_freq = freq;
            best_cpu = cpu;
        }
        fclose(f);
    }
    if (best_cpu >= 0) {
        cpu_set_t set;
        CPU_ZERO(&set);
        CPU_SET(best_cpu, &set);
        if (best_cpu >= 4) {
            for (int c = best_cpu; c >= 4; c--) CPU_SET(c, &set);
        }
        sched_setaffinity(0, sizeof(set), &set);
    }
    setpriority(PRIO_PROCESS, 0, -19);
    galvan_jit_trace_printf("[CPU-TURBO] Pinned JIT thread to prime core cpu%d (max_freq=%ld kHz) nice=-19\n", best_cpu, best_freq);
}

extern size_t galvan_register_all_1057_imports(uint64_t thunk_base);
extern void   galvan_register_crt_overrides(uint64_t thunk_base);
extern void   galvan_set_extra_cmdline(const char *extra);

static ANativeWindow     *g_window = NULL;
static GalvanPeImage      g_loaded_pe;
static GalvanX64JitState  g_jit;
static int                g_pe_loaded = 0;
static int                g_jit_ready = 0;

JNIEXPORT jstring JNICALL
Java_com_volvision_galvan_recomp_MainActivity_nativeInspectExe(JNIEnv *env, jobject thiz, jstring jpath) {
    const char *path = (*env)->GetStringUTFChars(env, jpath, NULL);
    GalvanPeImage img;
    char buf[512];
    int rc = galvan_pe_inspect(path, &img);
    (*env)->ReleaseStringUTFChars(env, jpath, path);

    if (rc != 0) {
        snprintf(buf, sizeof(buf), "PE32+ inspect failed (rc=%d) — Grant Storage Permission first", rc);
        return (*env)->NewStringUTF(env, buf);
    }
    snprintf(buf, sizeof(buf),
             "PE32+ x86-64 READY (v5.5 Turbo ARM64 JIT (GPU Sync) (O(1) IAT))\nImageBase: 0x%llx | EntryRVA: 0x%x\nImage Size: %u MB | Sections: %u\n.pdata Functions: %u | Imported DLLs: %u (1057 APIs)",
             (unsigned long long)img.image_base,
             img.entry_rva,
             img.size_of_image / (1024u * 1024u),
             img.num_sections,
             img.num_pdata_funcs,
             img.num_import_dlls);
    galvan_pe_free(&img);
    return (*env)->NewStringUTF(env, buf);
}

JNIEXPORT jstring JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeOnSurfaceReady(JNIEnv *env, jobject thiz, jobject surface, jint w, jint h, jstring jexePath) {
    if (g_window) {
        galvan_vk_shutdown();
        ANativeWindow_release(g_window);
        g_window = NULL;
    }
    if (!surface) return (*env)->NewStringUTF(env, "Surface destroyed");

    g_window = ANativeWindow_fromSurface(env, surface);
    ANativeWindow_setBuffersGeometry(g_window, w, h, 0); /* keep the render size, whatever view shows it */
    galvan_vulkan_set_native_window(g_window, w, h);

    char gpu_name[128] = "Unknown GPU";
    int vk_rc = galvan_vk_init(g_window, gpu_name, sizeof(gpu_name));

    if (!g_pe_loaded && jexePath) {
        const char *path = (*env)->GetStringUTFChars(env, jexePath, NULL);
        if (galvan_pe_load(path, &g_loaded_pe) == 0) {
            galvan_teb_init();
            galvan_dispatch_init(4096);
            size_t reg_n = galvan_register_all_1057_imports(0x7FFE0000ULL);
            galvan_register_crt_overrides(0x7FFE0000ULL);
            int64_t delta = (int64_t)((uintptr_t)g_loaded_pe.mapped_base - g_loaded_pe.image_base);
            galvan_pe_apply_relocs(&g_loaded_pe, delta);
            galvan_pe_patch_iat(&g_loaded_pe, 0x7FFE0000ULL);
            extern void galvan_patch_data_imports(GalvanPeImage *img, uint64_t thunk_base);
            galvan_patch_data_imports(&g_loaded_pe, 0x7FFE0000ULL);
            g_pe_loaded = 1;

            if (galvan_jit_init(&g_jit, &g_loaded_pe, 0x7FFE0000ULL, (uint64_t)reg_n,
                                "/storage/emulated/0/galvan/recomp_trace.log") == 0) {
                g_jit_ready = 1;
                LOGI("Unicorn2 ARM64 JIT ready at EntryRVA 0x%x (relocs=%u, iat=%u)",
                     g_loaded_pe.entry_rva, g_loaded_pe.relocs_applied, g_loaded_pe.iat_patched);
            }
        }
        (*env)->ReleaseStringUTFChars(env, jexePath, path);
    }

    char status[512];
    snprintf(status, sizeof(status),
             "GPU: %s (vk=%d) | %dx%d\nPE64 Mapped: %s (%u MB, %u relocs, %u/%zu IAT)",
             gpu_name, vk_rc, w, h,
             g_pe_loaded ? "YES" : "NO",
             g_pe_loaded ? (g_loaded_pe.size_of_image / (1024u * 1024u)) : 0u,
             g_pe_loaded ? g_loaded_pe.relocs_applied : 0u,
             g_pe_loaded ? g_loaded_pe.iat_patched : 0u,
             galvan_dispatch_count());
    return (*env)->NewStringUTF(env, status);
}

JNIEXPORT jstring JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeStepExecution(JNIEnv *env, jobject thiz, jint maxInsns) {
    (void)maxInsns;
    char buf[384];
    if (!g_jit_ready) {
        snprintf(buf, sizeof(buf), "ARM64 JIT: init failed (%s)", g_jit.status_detail);
        return (*env)->NewStringUTF(env, buf);
    }
    if (g_jit.state == JIT_STATE_READY || g_jit.state == JIT_STATE_RUNNING) {
        static int s_pinned = 0;
        if (!s_pinned) { s_pinned = 1; galvan_pin_prime_core(); }
        galvan_jit_run_slice(&g_jit, 0ULL); // Uninterrupted ARM64 JIT: never double-fire IAT hooks on slice boundary
    }
    if (g_jit.state == JIT_STATE_FAULT || g_jit.state == JIT_STATE_EXIT) {
        if (g_jit.trace_fp) {
            fprintf(g_jit.trace_fp, "=== AUTO-CRASH triggered (state=%d) ===\n", (int)g_jit.state);
            fflush(g_jit.trace_fp);
            fclose(g_jit.trace_fp);
            g_jit.trace_fp = NULL;
        }
        abort();
    }
    galvan_jit_format_status(&g_jit, buf, sizeof(buf));
    return (*env)->NewStringUTF(env, buf);
}


JNIEXPORT jstring JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativePollStatus(JNIEnv *env, jobject thiz) {
    char buf[384];
    if (!g_jit_ready) {
        snprintf(buf, sizeof(buf), "ARM64 JIT: init failed (%s)", g_jit.status_detail);
        return (*env)->NewStringUTF(env, buf);
    }
    galvan_jit_format_status(&g_jit, buf, sizeof(buf));
    return (*env)->NewStringUTF(env, buf);
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeRenderFrame(JNIEnv *env, jobject thiz, jfloat phase) {
    galvan_vk_render_frame(phase);
}

static jint g_prev_buttons = 0;

static uint32_t vk_to_scancode(int vk) {
    switch (vk) {
        case 0x1B: return 0x01; /* ESC */
        case 0x31: return 0x02; case 0x32: return 0x03; case 0x33: return 0x04;
        case 0x34: return 0x05; case 0x35: return 0x06;
        case 0x08: return 0x0E; /* BACKSPACE */
        case 0x09: return 0x0F; /* TAB */
        case 0x51: return 0x10; /* Q */
        case 0x57: return 0x11; /* W */
        case 0x45: return 0x12; /* E */
        case 0x52: return 0x13; /* R */
        case 0x55: return 0x16; /* U */
        case 0x0D: return 0x1C; /* ENTER */
        case 0x11: case 0xA2: return 0x1D; /* CTRL */
        case 0x41: return 0x1E; /* A */
        case 0x53: return 0x1F; /* S */
        case 0x44: return 0x20; /* D */
        case 0x46: return 0x21; /* F */
        case 0x10: case 0xA0: return 0x2A; /* SHIFT */
        case 0x20: return 0x39; /* SPACE */
        case 0x26: return 0x48; /* UP */
        case 0x25: return 0x4B; /* LEFT */
        case 0x27: return 0x4D; /* RIGHT */
        case 0x28: return 0x50; /* DOWN */
        default: return 0x00;
    }
}

static void push_pc_key(int vk, int down) {
    if (vk <= 0 || vk >= 256) return;
    int prev = galvan_input_get_key(vk);
    galvan_input_set_key(vk, down);
    uint64_t sc = (uint64_t)vk_to_scancode(vk) << 16;
    uint64_t ext = (vk >= 0x25 && vk <= 0x28) ? (1ULL << 24) : 0ULL;
    if (down && !prev) {
        uint64_t lp = 1ULL | sc | ext;
        galvan_input_push_win32_msg(0x0100u, (uint64_t)vk, lp); /* WM_KEYDOWN */
        if (vk == 0x20 || vk == 0x0D) {
            galvan_input_push_win32_msg(0x0102u, (uint64_t)vk, lp); /* WM_CHAR */
        }
    } else if (!down && prev) {
        uint64_t lp = 0xC0000001ULL | sc | ext;
        galvan_input_push_win32_msg(0x0101u, (uint64_t)vk, lp); /* WM_KEYUP */
    }
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetGamepad(JNIEnv *env, jobject thiz, jint buttons, jint lt, jint rt) {
    (void)env; (void)thiz;
    GalvanGamepadState st;
    galvan_input_get_state(&st); /* v6.2: preserve active thumbsticks while pressing buttons! */
    st.buttons = (uint16_t)buttons;
    st.left_trigger = (uint8_t)lt;
    st.right_trigger = (uint8_t)rt;
    galvan_input_set_state(&st);
    jint pressed = buttons & ~g_prev_buttons;
    jint released = g_prev_buttons & ~buttons;
    g_prev_buttons = buttons;
    if (galvan_vk_bridge_get_present_count() == 0) return;
    if (galvan_input_get_mode() != GALVAN_INPUT_HYBRID) return; /* v6.5: one press = one input */
    if (pressed & 0x1000) { push_pc_key(0x20, 1); }
    if (released & 0x1000) { push_pc_key(0x20, 0); }
    if (pressed & 0x0010) { push_pc_key(0x1B, 1); }
    if (released & 0x0010) { push_pc_key(0x1B, 0); }
    if (pressed & 0x0001) { push_pc_key(0x26, 1); }
    if (released & 0x0001) { push_pc_key(0x26, 0); }
    if (pressed & 0x0002) { push_pc_key(0x28, 1); }
    if (released & 0x0002) { push_pc_key(0x28, 0); }
    if (pressed & 0x0004) { push_pc_key(0x25, 1); }
    if (released & 0x0004) { push_pc_key(0x25, 0); }
    if (pressed & 0x0008) { push_pc_key(0x27, 1); }
    if (released & 0x0008) { push_pc_key(0x27, 0); }
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetKey(JNIEnv *env, jobject thiz, jint vk, jboolean down) {
    (void)env; (void)thiz;
    if (galvan_vk_bridge_get_present_count() == 0) return;
    push_pc_key((int)vk, down ? 1 : 0);
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetStick(JNIEnv *env, jobject thiz, jint lx, jint ly, jint rx, jint ry) {
    (void)env; (void)thiz;
    GalvanGamepadState st;
    galvan_input_get_state(&st);
    int mode = galvan_input_get_mode();
    int axes = (mode != GALVAN_INPUT_KBM);
    st.thumb_lx = (int16_t)(axes ? lx : 0);
    st.thumb_ly = (int16_t)(axes ? ly : 0);
    st.thumb_rx = (int16_t)(axes ? rx : 0);
    st.thumb_ry = (int16_t)(axes ? ry : 0);
    galvan_input_set_state(&st);
    if (galvan_vk_bridge_get_present_count() == 0 || mode == GALVAN_INPUT_PAD) return;
    /* Keyboard mode: WASD only (arrows stay on the D-pad) */
    push_pc_key(0x57, ly >  9000); /* W */
    push_pc_key(0x53, ly < -9000); /* S */
    push_pc_key(0x41, lx < -9000); /* A */
    push_pc_key(0x44, lx >  9000); /* D */
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeLook(JNIEnv *env, jobject thiz, jint dx, jint dy) {
    (void)env; (void)thiz;
    if (galvan_vk_bridge_get_present_count() == 0) return;
    int sw = 1356, sh = 610;
    galvan_client_dims(&sw, &sh);
    if (sw <= 0) sw = 1356;
    if (sh <= 0) sh = 610;
    galvan_input_look((int)dx, (int)dy, sw, sh);
}

/* Returns the engine feature level; an older library has no such symbol and the launcher hides these options */
JNIEXPORT jint JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeConfigure(JNIEnv *env, jobject thiz, jint inputMode, jstring jextra,
                                                                    jint aniso, jfloat lodBias, jboolean vsync) {
    (void)thiz;
    galvan_input_set_mode((int)inputMode);
    galvan_vk_bridge_set_quality((int)aniso, (float)lodBias, vsync ? 1 : 0);
    if (jextra) {
        const char *extra = (*env)->GetStringUTFChars(env, jextra, NULL);
        galvan_set_extra_cmdline(extra);
        (*env)->ReleaseStringUTFChars(env, jextra, extra);
    }
    return 65;
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetMouse(JNIEnv *env, jobject thiz, jint action, jint x, jint y, jint viewW, jint viewH, jint button) {
    (void)env; (void)thiz;
    if (galvan_vk_bridge_get_present_count() == 0) return;
    int sw = 1356, sh = 610;
    galvan_client_dims(&sw, &sh);
    if (sw <= 0) sw = 1356;
    if (sh <= 0) sh = 610;
    int gx = (viewW > 0) ? (int)((int64_t)x * sw / viewW) : x;
    int gy = (viewH > 0) ? (int)((int64_t)y * sh / viewH) : y;
    if (gx < 0) gx = 0;
    if (gy < 0) gy = 0;
    if (gx >= sw) gx = sw - 1;
    if (gy >= sh) gy = sh - 1;
    galvan_input_set_cursor(gx, gy);
    uint64_t lp = ((uint64_t)(uint16_t)gx) | (((uint64_t)(uint16_t)gy) << 16);
    uint64_t wbtn = (button == 1) ? 2ULL : 1ULL; /* MK_RBUTTON : MK_LBUTTON */
    if (action == 2) { /* HOVER / MOVE */
        int held = galvan_input_get_key(button == 1 ? 0x02 : 0x01);
        galvan_input_push_win32_msg(0x0200u, held ? wbtn : 0ULL, lp);
    } else if (action == 0) { /* DOWN */
        galvan_input_push_win32_msg(0x0200u, 0ULL, lp); /* hover exact spot first */
        if (button == 1) {
            galvan_input_set_key(0x02, 1);
            galvan_input_push_win32_msg(0x0204u, 2ULL, lp); /* WM_RBUTTONDOWN */
        } else {
            galvan_input_set_key(0x01, 1);
            galvan_input_push_win32_msg(0x0201u, 1ULL, lp); /* WM_LBUTTONDOWN */
        }
    } else if (action == 1) { /* UP: push LBUTTONUP cleanly without resetting hover first */
        if (button == 1) {
            galvan_input_push_win32_msg(0x0205u, 0ULL, lp); /* WM_RBUTTONUP */
            galvan_input_set_key(0x02, 0);
        } else {
            galvan_input_push_win32_msg(0x0202u, 0ULL, lp); /* WM_LBUTTONUP */
            galvan_input_set_key(0x01, 0);
        }
    }
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeOnTouch(JNIEnv *env, jobject thiz, jint action, jint x, jint y) {
    Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetMouse(env, thiz, action, x, y, 0, 0, 0);
}

JNIEXPORT jlong JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativePollIatCount(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)g_jit.iat_call_count;
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeDumpHang(JNIEnv *env, jobject thiz, jstring jreason) {
    (void)thiz;
    const char *reason = jreason ? (*env)->GetStringUTFChars(env, jreason, NULL) : "UI_WATCHDOG";
    if (g_jit.trace_fp) {
        uint64_t rip = g_jit.live_rip ? g_jit.live_rip : g_jit.ctx.rip;
        uint64_t rva = (rip >= g_jit.image_mapped_start && rip < g_jit.image_mapped_end)
                       ? (rip - g_jit.image_mapped_start) : 0ULL;
        const char *act = g_jit.active_iat_name ? g_jit.active_iat_name : "(none/in-JIT)";
        fprintf(g_jit.trace_fp,
                "[HANG_WATCHDOG %s] iat=#%llu active_iat=%s last_iat=%s RIP=0x%llx (RVA 0x%llx)\n",
                reason ? reason : "UI_WATCHDOG",
                (unsigned long long)g_jit.iat_call_count,
                act, g_jit.last_iat_name,
                (unsigned long long)rip, (unsigned long long)rva);
        fflush(g_jit.trace_fp);
        galvan_jit_sample_threads();
        usleep(200000);
        galvan_jit_sample_threads();
        fflush(g_jit.trace_fp);
    }
    if (jreason && reason) (*env)->ReleaseStringUTFChars(env, jreason, reason);
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetFpsCap(JNIEnv *env, jobject thiz, jint cap) {
    (void)env; (void)thiz;
    galvan_vk_bridge_set_fps_cap((int)cap);
}

extern void galvan_vk_bridge_flush_cache_async(void);
JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeFlushPipelineCache(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    galvan_vk_bridge_flush_cache_async();
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetAudioMute(JNIEnv *env, jobject thiz, jboolean muted) {
    (void)env; (void)thiz;
    galvan_xaudio2_set_mute(muted ? 1 : 0);
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetVulkanDriver(JNIEnv *env, jobject thiz, jstring jpath) {
    (void)thiz;
    if (!jpath) { galvan_vk_bridge_set_driver_path(NULL); return; }
    const char *path = (*env)->GetStringUTFChars(env, jpath, NULL);
    galvan_vk_bridge_set_driver_path(path);
    if (path) (*env)->ReleaseStringUTFChars(env, jpath, path);
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetAutoSkip(JNIEnv *env, jobject thiz, jboolean enabled) {
    (void)env; (void)thiz;
    galvan_vk_bridge_set_auto_skip(enabled ? 1 : 0);
}

JNIEXPORT jfloat JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeGetFrameTimeMs(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jfloat)galvan_vk_bridge_get_frametime_ms();
}

JNIEXPORT jlong JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeGetOutputPresentCount(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jlong)galvan_vk_bridge_get_output_present_count();
}

extern void galvan_vk_fg_set_enabled(int gsr_enabled, int fg_enabled);
JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetFrameGen(JNIEnv *env, jobject thiz, jboolean enabled) {
    (void)env; (void)thiz;
    galvan_vk_fg_set_enabled(0, enabled ? 1 : 0);
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetAdrenoToolsDirs(JNIEnv *env, jobject thiz, jstring jhookDir, jstring jtmpDir) {
    (void)thiz;
    const char *hook = jhookDir ? (*env)->GetStringUTFChars(env, jhookDir, NULL) : NULL;
    const char *tmp  = jtmpDir  ? (*env)->GetStringUTFChars(env, jtmpDir, NULL)  : NULL;
    galvan_vk_bridge_set_adrenotools_dirs(hook, tmp);
    if (jhookDir && hook) (*env)->ReleaseStringUTFChars(env, jhookDir, hook);
    if (jtmpDir && tmp)   (*env)->ReleaseStringUTFChars(env, jtmpDir, tmp);
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeMouseButton(JNIEnv *env, jobject thiz, jint button, jboolean down) {
    (void)env; (void)thiz;
    if (galvan_vk_bridge_get_present_count() == 0) return;
    int gx = 0, gy = 0;
    galvan_input_get_cursor(&gx, &gy);
    uint64_t lp = ((uint64_t)(uint16_t)gx) | (((uint64_t)(uint16_t)gy) << 16);
    if (button == 1) {
        galvan_input_set_key(0x02, down ? 1 : 0);
        galvan_input_push_win32_msg(down ? 0x0204u : 0x0205u, down ? 2ULL : 0ULL, lp);
    } else {
        galvan_input_set_key(0x01, down ? 1 : 0);
        galvan_input_push_win32_msg(down ? 0x0201u : 0x0202u, down ? 1ULL : 0ULL, lp);
    }
}

uint32_t galvan_xinput_polls(void);
JNIEXPORT jint JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativePadPolls(JNIEnv *env, jobject thiz) {
    (void)env; (void)thiz;
    return (jint)(galvan_xinput_polls() & 0x7fffffffu);
}

JNIEXPORT void JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativeSetInputMode(JNIEnv *env, jobject thiz, jint mode) {
    (void)env; (void)thiz;
    galvan_input_set_mode((int)mode);
}


extern int galvan_poll_pending_cutscene(char *out_buf, size_t out_sz);

JNIEXPORT jstring JNICALL
Java_com_volvision_galvan_recomp_NativePlayActivity_nativePollCutscene(JNIEnv *env, jobject thiz) {
    (void)thiz;
    char path[1024];
    if (galvan_poll_pending_cutscene(path, sizeof(path))) {
        return (*env)->NewStringUTF(env, path);
    }
    return (*env)->NewStringUTF(env, "");
}
