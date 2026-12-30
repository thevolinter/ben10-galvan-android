# Ben 10: Galvan — Android ARM64 Port & Open-Source Runtime

[![Download Official APK](https://img.shields.io/badge/Download-Official%20Pre--Built%20APK-brightgreen?style=for-the-badge&logo=android&logoColor=white)](https://volvisionmods.com/game/NJoLbMRwhPMkqJAmW5IY)
[![Website](https://img.shields.io/badge/Website-volvisionmods.com-blue?style=for-the-badge)](https://volvisionmods.com)

[![Platform](https://img.shields.io/badge/Platform-Android%20ARM64%20(API%2029%2B)-3DDC84?logo=android&logoColor=white)](https://github.com/thevolinter/ben10-galvan-android)
[![Engine](https://img.shields.io/badge/Runtime-Box64%20ARM64%20DynaRec%20%2B%20Vulkan-blueviolet)](https://github.com/thevolinter/ben10-galvan-android)
[![FrameGen](https://img.shields.io/badge/GPU-Mesa%20Turnip%20%2B%202x%20FrameGen-orange)](https://github.com/thevolinter/ben10-galvan-android)
[![License](https://img.shields.io/badge/License-MIT-blue.svg)](LICENSE)

An open-source **Android ARM64 native compatibility runtime, zero-copy Vulkan bridge, and touch/controller launcher** designed to run the Windows PC Unreal Engine 5 Ben 10 fan game **GALVAN** (created by Haez / `@haezdev`) directly on Android smartphones—without PC streaming or heavy desktop emulators.

> **Legal & Content Disclaimer:** This repository contains **only** the open-source Android runtime, Win64/Vulkan translation shims, and launcher UI. **No copyrighted game files, `.exe` binaries, `.pak` archives, or private signing keys are included.** You must provide your own Windows PC files from the original creator's official release. Ben 10 and all related characters belong to Cartoon Network.

---

## Download Pre-Built Android APK

Don't want to compile from source? Download the ready-to-install, signed **ARM64 Android APK** directly from our official website:

- **[Download Ben 10: Galvan Android APK (Official Release)](https://volvisionmods.com/game/NJoLbMRwhPMkqJAmW5IY)**
- **More Ports & Updates:** [https://volvisionmods.com](https://volvisionmods.com)

---

## Why This Project Exists

Running modern Unreal Engine 5 Windows games like **Ben 10: Galvan** on Android ARM64 typically suffers from multithreaded memory-ordering crashes, Mesa Turnip `ir3` shader-compiler segfaults, and unusable touch menus. This project solves those bottlenecks natively inside a lightweight Android APK:

- **Box64 ARM64 DynaRec Turbo (`STRONGMEM=1`, `SAFEFLAGS=1`, `LSE`):** Eliminates multithreaded UE5 worker crashes across 40+ threads while preserving near-native ARM64 execution speed.
- **Zero-Copy Vulkan Bridge & Mesa Turnip Support (`libadrenotools`):** Load custom `.zip` Adreno Turnip Vulkan drivers directly from the in-app Setup Wizard or Graphics settings with full WSI support.
- **Turnip `ir3` Crash Protection & Extension Filtering:** Filters unstable Vulkan extensions before UE5 initializes (`vkEnumerateDeviceExtensionProperties` + `vkCreateDevice`) and wraps pipeline creation in zero-overhead `sigsetjmp(0)` recovery so Adventure, Sandbox, and Training modes run smoothly.
- **2x Vulkan Compute Frame Generation (`VK-FG-2X`):** Ultra-light 2-tap temporal blend compute shader doubles perceived frame rate on mobile GPUs.
- **Touch, Controller & Direct Touch Menu Mode:** Full XInput gamepad emulation, customizable on-screen layouts (Galvan, Classic, Compact, Big, Gamepad presets), and a one-tap **Direct Touch Mode** (`ENTER` / `ESC` pills) for navigating UE5 menus effortlessly.

---

## Supported Game Modes & Features

| Feature | Status | Notes |
| --- | --- | --- |
| **Adventure Mode** | Working | Turnip extension filtering + fallback PSO recovery |
| **Sandbox Mode** | Working | High FPS with 2x Vulkan Frame Generation |
| **Training Mode** | Working | Full Direct Touch Mode for enemy spawn menus |
| **Custom GPU Drivers** | Working | Import `.zip` Mesa Turnip drivers via `libadrenotools` |
| **Touch + Gamepad Controls** | Working | 1-to-1 XInput + customizable HUD layout editor |
| **XAudio2 Game Audio** | Working | Native Android audio output with mute toggle |

---

## Building From Source (Android ARM64 APK)

### Prerequisites
- **JDK 17**
- **Gradle 8.7**
- **Android SDK** (API 34 / `build-tools;34.0.0`)
- **Android NDK** `26.3.11579264`
- **CMake** `3.22.1`

### Build Steps
```bash
git clone https://github.com/thevolinter/ben10-galvan-android.git
cd ben10-galvan-android/android
gradle assembleDebug --no-daemon
```

The compiled ARM64 APK will be generated at:
```
android/app/build/outputs/apk/debug/app-debug.apk
```

### Optional Release Configuration
The built-in update checker is **disabled by default** and makes zero network requests in open-source builds. If you maintain your own fork or release channel, pass optional Gradle properties at build time:
```bash
cd android
gradle assembleDebug   -PGALVAN_APP_ID="com.example.galvan"   -PGALVAN_UPDATE_API_URL="https://example.com/api/update-check"   -PGALVAN_UPDATE_STORE_URL="https://example.com/releases"
```

---

## How to Run on Android

1. Install the built APK on an **ARM64 Android 10+ (API 29+)** device.
2. Copy your own PC **GALVAN** game folder to `/storage/emulated/0/galvan/` so that `Galvan/Binaries/Win64/Galvan-Win64-Shipping.exe` exists.
3. Open the app, complete the 3-step Setup Wizard (Storage permission + optional custom Mesa Turnip `.zip` driver), and launch **Adventure**, **Sandbox**, or **Training**.
4. Runtime diagnostics are written to `/storage/emulated/0/galvan/recomp_trace.log`.

---

## Architecture Overview

- `runtime/src/box64_bridge.c` & `third_party/box64-arm64/` — Embedded Box64 ARM64 DynaRec engine with LSE atomics and StrongMem tuning.
- `runtime/src/vulkan_bridge.c` — Zero-copy Win64-to-Android Vulkan ABI bridge, `libadrenotools` custom driver loader, extension filter, and pipeline crash shield.
- `runtime/src/android_jni.c` — JNI bridge for `ANativeWindow`, XInput gamepad, Direct Touch mouse clicks, and 2x FrameGen controls.
- `android/app/src/main/java/.../` — Kotlin Android launcher, 3-step Setup Wizard, `GpuDriverManager`, `ControlsView`, and `LayoutEditor`.

---

## Credits & Open-Source Licenses

- **GALVAN (Original PC Fan Game):** Created by indie developer **Haez (`@haezdev`)** in Unreal Engine. Support the original creator on [itch.io](https://itch.io/search?q=galvan+haez), [Game Jolt](https://gamejolt.com/search?q=galvan+haez), and [X](https://x.com/haezdev).
- **Box64** (ptitSeb) — MIT License (`third_party/box64-arm64`).
- **libadrenotools** (bylaws) — MIT License.
- **Mesa Turnip / Freedreno** — MIT License.
- **This Repository:** Released under the [MIT License](LICENSE).
