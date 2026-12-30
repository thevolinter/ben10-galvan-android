cmake_minimum_required(VERSION 3.22.1)
project(galvan_recomp C CXX)

set(CMAKE_C_STANDARD 11)
set(CMAKE_C_STANDARD_REQUIRED ON)
set(CMAKE_CXX_STANDARD 17)
set(CMAKE_CXX_STANDARD_REQUIRED ON)

set(RUNTIME_SOURCES
    runtime/src/pe.c
    runtime/src/teb.c
    runtime/src/dispatch.c
    runtime/src/x64_exec.c
    runtime/src/win64_shims.c
    runtime/src/win64_os_shims.c
    runtime/src/win64_crt_overrides.c
    runtime/src/galvan_imports_generated.c
)

if(ANDROID)
    set(BOX64_ROOT "${CMAKE_CURRENT_SOURCE_DIR}/third_party/box64-arm64")
    # Official bylaws/libadrenotools (MIT/BSD) for custom Mesa Turnip / Adreno Vulkan WSI & turbo clocks
    add_subdirectory(runtime/third_party/libadrenotools)

    # Microsoft mimalloc v2.1.7 (MIT) lock-free multi-threaded allocator for Win64/UE5 guest heap
    add_library(mimalloc_static STATIC runtime/third_party/mimalloc/src/static.c)
    target_include_directories(mimalloc_static PUBLIC runtime/third_party/mimalloc/include)
    target_compile_definitions(mimalloc_static PRIVATE MI_OVERRIDE=0 MI_BUILD_RELEASE=1 _GNU_SOURCE)
    target_compile_options(mimalloc_static PRIVATE -O3 -march=armv8.2-a+simd+fp16+lse -Wno-unused-parameter -Wno-unused-function -Wno-deprecated-declarations)

    add_library(galvan_native SHARED
        ${RUNTIME_SOURCES}
        runtime/src/x64_jit.c
        runtime/src/box64_bridge.c
        runtime/src/android_jni.c
        runtime/src/vulkan_renderer.c
        runtime/src/vulkan_bridge.c
        runtime/src/vk_framegen_gsr.c
        runtime/src/xaudio2_aaudio.c
    )
    target_compile_definitions(galvan_native PRIVATE
        ANDROID
        ARM64
        DYNAREC
        _GNU_SOURCE
    )
    target_include_directories(galvan_native PUBLIC
        runtime/include
        runtime/third_party/mimalloc/include
        runtime/third_party/libadrenotools/include
        "${BOX64_ROOT}/src/include"
        "${BOX64_ROOT}/src"
    )
    target_compile_options(galvan_native PRIVATE -O3 -march=armv8.2-a+simd+fp16+lse -funroll-loops -fno-math-errno -fno-trapping-math -Wall -Wextra -Wno-unused-parameter)
    find_library(log-lib log)
    find_library(android-lib android)
    find_library(vulkan-lib vulkan)
    find_library(aaudio-lib aaudio)
    set(BOX64_LIB "${CMAKE_CURRENT_SOURCE_DIR}/third_party/box64-arm64/lib/libbox64_arm64.a")
    target_link_options(galvan_native PRIVATE -Wl,-Bsymbolic)
    target_link_libraries(galvan_native
        adrenotools
        mimalloc_static
        "${BOX64_LIB}"
        ${log-lib} ${android-lib} ${vulkan-lib} ${aaudio-lib} dl m
    )
else()
    add_library(galvan_runtime STATIC ${RUNTIME_SOURCES})
    target_include_directories(galvan_runtime PUBLIC runtime/include)
    target_compile_options(galvan_runtime PRIVATE -O2 -Wall -Wextra -Wno-unused-parameter)

    add_executable(galvan_selftest tests/selftest.c)
    target_link_libraries(galvan_selftest galvan_runtime pthread m)
endif()
