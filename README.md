<div align="center">

# Ben 10: Galvan — Android ARM64 Port & Open-Source Runtime

**Run the Unreal Engine 5 Ben 10: Galvan PC fan game natively on Android ARM64 with Box64 DynaRec, Mesa Turnip Vulkan drivers, and 2x Frame Generation.**

[![Download GitHub Release APK](https://img.shields.io/badge/GitHub%20Releases-Download%20APK%20v12.4.6-2ea44f?style=for-the-badge&logo=github&logoColor=white)](https://github.com/thevolinter/ben10-galvan-android/releases/latest)
[![Download Official Release](https://img.shields.io/badge/Official%20Site-Pre--Built%20APK-00b894?style=for-the-badge&logo=android&logoColor=white)](https://volvisionmods.com/game/NJoLbMRwhPMkqJAmW5IY)

[![Latest Release](https://img.shields.io/github/v/release/thevolinter/ben10-galvan-android?style=flat-square&color=blue)](https://github.com/thevolinter/ben10-galvan-android/releases)
[![GitHub Downloads](https://img.shields.io/github/downloads/thevolinter/ben10-galvan-android/total?style=flat-square&color=brightgreen)](https://github.com/thevolinter/ben10-galvan-android/releases)
[![GitHub Stars](https://img.shields.io/github/stars/thevolinter/ben10-galvan-android?style=flat-square&color=yellow)](https://github.com/thevolinter/ben10-galvan-android/stargazers)
[![Platform](https://img.shields.io/badge/Android-ARM64%20(API%2029%2B)-3DDC84?style=flat-square&logo=android&logoColor=white)](https://github.com/thevolinter/ben10-galvan-android)
[![Runtime](https://img.shields.io/badge/Runtime-Box64%20DynaRec%20%2B%20Vulkan-8A2BE2?style=flat-square)](https://github.com/thevolinter/ben10-galvan-android)
[![GPU](https://img.shields.io/badge/GPU-Mesa%20Turnip%20%2B%202x%20FrameGen-orange?style=flat-square)](https://github.com/thevolinter/ben10-galvan-android)
[![License](https://img.shields.io/badge/License-MIT-blue?style=flat-square)](LICENSE)

<br/>

<img src="docs/media/launcher_home.jpg" alt="Ben 10: Galvan Android Launcher" width="90%" />

</div>

> **Legal & Content Disclaimer:** This repository contains **only** the open-source Android ARM64 runtime, Win64/Vulkan translation shims, and touch/gamepad launcher UI. **No copyrighted game files, `.exe` binaries, `.pak` archives, or private signing keys are included.** You must supply your own Windows PC files from the original creator's official release. Ben 10 and all related characters belong to Cartoon Network.

---

## Live Android Gameplay Preview

Captured directly on an Android smartphone running **Ben 10: Galvan (Unreal Engine 5)** through this ARM64 runtime with **Mesa Turnip** and **2x Vulkan Frame Generation**:

<div align="center">
  <img src="docs/media/gameplay_preview.gif" alt="Ben 10: Galvan Live Android Gameplay — Heatblast Fire & Lava Ultimate" width="85%" />
  <br/>
  <sub><i>Heatblast fire & lava ultimate running natively on Android ARM64 via Box64 DynaRec + Zero-Copy Vulkan Bridge</i></sub>
</div>

---

## Download Android APK

Choose either the open-source GitHub Release build or the official pre-built package:

- **[GitHub Releases — Ben 10: Galvan Android APK (v12.4.6 ARM64)](https://github.com/thevolinter/ben10-galvan-android/releases/latest)** — Open-source community runtime build compiled directly from this repository.
- **[Official Pre-Built Release & Setup Page](https://volvisionmods.com/game/NJoLbMRwhPMkqJAmW5IY)** — Signed official release package, guides, and updates on [volvisionmods.com](https://volvisionmods.com).

---

## On-Device Screenshots

### Gameplay on Android (41–55 FPS)

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/media/gameplay_ben.jpg" alt="Ben Tennyson running in Sandbox Mode on Android" width="100%" />
      <br/><sub><b>Ben Tennyson — Sandbox Mode (~50 FPS)</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/media/gameplay_omnitrix.jpg" alt="Omnitrix Hologram Alien Selector on Android" width="100%" />
      <br/><sub><b>Omnitrix Hologram Alien Wheel (~55 FPS)</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="docs/media/gameplay_heatblast.jpg" alt="Heatblast Gameplay on Android" width="100%" />
      <br/><sub><b>Heatblast Combat (~52 FPS)</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/media/gameplay_heatblast_ult.jpg" alt="Heatblast Lava Ultimate on Android" width="100%" />
      <br/><sub><b>Heatblast Lava &amp; Fire Ultimate</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" colspan="2">
      <img src="docs/media/gameplay_fourarms.jpg" alt="Four Arms Gameplay on Android" width="68%" />
      <br/><sub><b>Four Arms Gameplay (~41 FPS)</b></sub>
    </td>
  </tr>
</table>

### Launcher, Custom GPU Drivers & Touch Controls

<table>
  <tr>
    <td align="center" width="50%">
      <img src="docs/media/graphics_settings.jpg" alt="Graphics Settings with Turnip v26.0.0 and 2x FrameGen" width="100%" />
      <br/><sub><b>Graphics Settings — Mesa Turnip &amp; 2x FrameGen</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/media/driver_library.jpg" alt="In-App Custom GPU Driver Library" width="100%" />
      <br/><sub><b>In-App GPU Driver Library (Turnip &amp; Adreno)</b></sub>
    </td>
  </tr>
  <tr>
    <td align="center" width="50%">
      <img src="docs/media/layout_editor.jpg" alt="Interactive Touch Controls Layout Editor" width="100%" />
      <br/><sub><b>Interactive Touch Controls Layout Editor</b></sub>
    </td>
    <td align="center" width="50%">
      <img src="docs/media/launcher_home.jpg" alt="Ben 10: Galvan Launcher Home Screen" width="100%" />
      <br/><sub><b>Launcher Home — Adventure, Sandbox &amp; Training</b></sub>
    </td>
  </tr>
</table>

---

## Why This Project Exists

Running modern **Unreal Engine 5** Windows games like **Ben 10: Galvan** on Android ARM64 usually triggers multithreaded memory-ordering crashes, Mesa Turnip `ir3` shader-compiler segfaults, and unusable touch menus. This project solves those bottlenecks natively inside a lightweight Android APK:

- **Box64 ARM64 DynaRec Turbo (`STRONGMEM=1`, `SAFEFLAGS=1`, `LSE`):** Eliminates multithreaded UE5 worker crashes across 40+ threads while preserving near-native ARM64 execution speed.
- **Zero-Copy Vulkan Bridge & Mesa Turnip Support (`libadrenotools`):** Load custom `.zip` Adreno Turnip Vulkan drivers directly from the in-app Setup Wizard or GPU Driver Library with full WSI support.
- **Turnip `ir3` Crash Shield & Extension Filtering:** Filters unstable Vulkan extensions before UE5 initializes (`vkEnumerateDeviceExtensionProperties` + `vkCreateDevice`) and wraps pipeline compilation in zero-overhead `sigsetjmp(0)` recovery so Adventure, Sandbox, and Training modes stay stable.
- **2x Vulkan Compute Frame Generation (`VK-FG-2X`):** Ultra-light 2-tap temporal blend compute shader doubles perceived frame rate on mobile GPUs.
- **Touch, Gamepad & Direct Touch Menu Mode:** 1-to-1 XInput gamepad emulation, customizable on-screen layouts (`Galvan`, `Classic`, `Compact`, `Big`, `Gamepad` presets), and one-tap **Direct Touch Mode** (`ENTER` / `ESC` pills) for navigating UE5 menus effortlessly.

---

## System Architecture

```mermaid
flowchart LR
    A["UE5 Win64 Game<br/>(Galvan-Win64-Shipping.exe)"] --> B["Box64 ARM64 DynaRec<br/>(LSE + StrongMem)"]
    B --> C["Zero-Copy Vulkan Bridge<br/>(Extension Filter + Crash Shield)"]
    C --> D["GPU Driver Layer<br/>(Mesa Turnip / libadrenotools / Adreno)"]
    D --> E["2x Vulkan FrameGen<br/>(VK-FG-2X Compute Shader)"]
    E --> F["Android Surface &amp; Controls<br/>(ANativeWindow + XInput + XAudio2)"]
```

- `runtime/src/box64_bridge.c` & `third_party/box64-arm64/` — Embedded Box64 ARM64 DynaRec engine with LSE atomics and StrongMem tuning.
- `runtime/src/vulkan_bridge.c` — Zero-copy Win64-to-Android Vulkan ABI bridge, `libadrenotools` custom driver loader, extension filter, and pipeline crash shield.
- `runtime/src/android_jni.c` — JNI bridge for `ANativeWindow`, XInput gamepad, Direct Touch mouse clicks, and 2x FrameGen controls.
- `android/app/src/main/java/.../` — Kotlin Android launcher, 3-step Setup Wizard, `GpuDriverManager`, `ControlsView`, and `LayoutEditor`.

---

## Supported Game Modes & Features

| Feature | Status | Notes |
| --- | --- | --- |
| **Adventure Mode** | Working | Turnip extension filtering + fallback PSO recovery |
| **Sandbox Mode** | Working | High FPS with 2x Vulkan Frame Generation |
| **Training Mode** | Working | Full Direct Touch Mode for enemy spawn menus |
| **Custom GPU Drivers** | Working | Import `.zip` Mesa Turnip drivers via `libadrenotools` |
| **Touch + Gamepad Controls** | Working | 1-to-1 XInput + visual drag-and-drop HUD layout editor |
| **XAudio2 Game Audio** | Working | Native Android audio output with mute toggle |

---

## How to Run on Android

1. Download and install the APK from **[GitHub Releases](https://github.com/thevolinter/ben10-galvan-android/releases/latest)** or **[volvisionmods.com](https://volvisionmods.com/game/NJoLbMRwhPMkqJAmW5IY)** on an **ARM64 Android 10+ (API 29+)** device.
2. Copy your own PC **GALVAN** game folder to `/storage/emulated/0/galvan/` so that `Galvan/Binaries/Win64/Galvan-Win64-Shipping.exe` exists.
3. Open the app, complete the 3-step Setup Wizard (Storage permission + optional custom Mesa Turnip `.zip` driver), and launch **Adventure**, **Sandbox**, or **Training**.
4. Runtime diagnostics are written to `/storage/emulated/0/galvan/recomp_trace.log`.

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

The compiled ARM64 APK is generated at:
```text
android/app/build/outputs/apk/debug/app-debug.apk
```

### Optional Fork / Release Configuration
The built-in update checker is **disabled by default** and makes zero network requests in open-source builds. If you maintain your own fork or release channel, pass optional Gradle properties at build time:
```bash
cd android
gradle assembleDebug \
  -PGALVAN_APP_ID="com.example.galvan" \
  -PGALVAN_UPDATE_API_URL="https://example.com/api/update-check" \
  -PGALVAN_UPDATE_STORE_URL="https://example.com/releases"
```

---

## Frequently Asked Questions (FAQ)

<details>
<summary><b>What Android phone specs are recommended for Ben 10: Galvan?</b></summary>

An **ARM64 Android 10+ (API 29+)** device with at least **6–8 GB RAM** and a **Qualcomm Snapdragon (Adreno 6xx/7xx/8xx)** GPU is recommended for best performance with custom Mesa Turnip Vulkan drivers. MediaTek/Mali/Xclipse devices can use the built-in System Vulkan driver.
</details>

<details>
<summary><b>Why should I install a custom Mesa Turnip Vulkan driver?</b></summary>

Unreal Engine 5 uses modern Vulkan shader features that older stock Android GPU drivers sometimes miscompile. Loading a recent **Mesa Turnip `.zip` driver** via the in-app **GPU Driver Library** dramatically improves stability, lighting accuracy, and frame rate on Snapdragon Adreno GPUs.
</details>

<details>
<summary><b>Where do I get the Ben 10: Galvan PC game files?</b></summary>

This repository only distributes the open-source Android runtime and launcher—not copyrighted game assets. Download the official Windows PC release of **GALVAN** from the original indie developer **Haez (`@haezdev`)** and place the extracted folder inside `/storage/emulated/0/galvan/`.
</details>

<details>
<summary><b>How does 2x Vulkan Frame Generation (VK-FG-2X) work?</b></summary>

When enabled in **Graphics Settings**, the Vulkan bridge runs a lightweight temporal compute shader between rendered frames, doubling perceived smoothness (e.g., 25–30 FPS base to 50–60 FPS output) with minimal GPU overhead.
</details>

---

## Credits & Open-Source Licenses

- **GALVAN (Original PC Fan Game):** Created by indie developer **Haez (`@haezdev`)** in Unreal Engine. Support the original creator on [itch.io](https://itch.io/search?q=galvan+haez), [Game Jolt](https://gamejolt.com/search?q=galvan+haez), and [X](https://x.com/haezdev).
- **Box64** (ptitSeb) — MIT License (`third_party/box64-arm64`).
- **libadrenotools** (bylaws) — MIT License.
- **Mesa Turnip / Freedreno** — MIT License.
- **This Repository:** Released under the [MIT License](LICENSE).
