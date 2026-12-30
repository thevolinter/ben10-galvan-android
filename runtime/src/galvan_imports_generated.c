#define _GNU_SOURCE
#include "cpu.h"
#include "dispatch.h"
#include "teb.h"
#include "win64_shims.h"
#include "win64_os_shims.h"
#include <math.h>
#include <sched.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <unistd.h>

/* v6.5: log each missing API once instead of a write() syscall per call */
#define GALVAN_STUB_ONCE(msg) do { static char seen_; if (!seen_) { seen_ = 1; fputs(msg, stderr); } } while (0)

extern void *galvan_win_load_library_a(const char *dll_name);

static void galvan_imp_0000_dxgi_dll_CreateDXGIFactory1(GalvanCpuContext *ctx) {
    ctx->rax = 0x80004005ULL; /* E_FAIL -> force UE5 -vulkan native path */
}
static void galvan_imp_0001_dxgi_dll_CreateDXGIFactory(GalvanCpuContext *ctx) {
    ctx->rax = 0x80004005ULL; /* E_FAIL -> force UE5 -vulkan native path */
}
static void galvan_imp_0002_DSOUND_dll_ordinal_3(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] DSOUND.dll!ordinal_3\n");
    ctx->rax = 0;
}
static void galvan_imp_0003_DSOUND_dll_ordinal_6(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] DSOUND.dll!ordinal_6\n");
    ctx->rax = 0;
}
static void galvan_imp_0004_DSOUND_dll_ordinal_8(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] DSOUND.dll!ordinal_8\n");
    ctx->rax = 0;
}
static void galvan_imp_0005_DSOUND_dll_ordinal_11(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] DSOUND.dll!ordinal_11\n");
    ctx->rax = 0;
}
static void galvan_imp_0006_DSOUND_dll_ordinal_12(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] DSOUND.dll!ordinal_12\n");
    ctx->rax = 0;
}
static void galvan_imp_0007_DSOUND_dll_ordinal_1(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] DSOUND.dll!ordinal_1\n");
    ctx->rax = 0;
}
static void galvan_imp_0008_WS2_32_dll_ordinal_14(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_14\n");
    ctx->rax = 0;
}
static void galvan_imp_0009_WS2_32_dll_ordinal_13(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_13\n");
    ctx->rax = 0;
}
static void galvan_imp_0010_WS2_32_dll_ordinal_9(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_9\n");
    ctx->rax = 0;
}
static void galvan_imp_0011_WS2_32_dll_ordinal_8(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_8\n");
    ctx->rax = 0;
}
static void galvan_imp_0012_WS2_32_dll_ordinal_7(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_7\n");
    ctx->rax = 0;
}
static void galvan_imp_0013_WS2_32_dll_ordinal_6(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_6\n");
    ctx->rax = 0;
}
static void galvan_imp_0014_WS2_32_dll_ordinal_5(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_5\n");
    ctx->rax = 0;
}
static void galvan_imp_0015_WS2_32_dll_ordinal_10(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_10\n");
    ctx->rax = 0;
}
static void galvan_imp_0016_WS2_32_dll_ordinal_20(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_20\n");
    ctx->rax = 0;
}
static void galvan_imp_0017_WS2_32_dll_ordinal_3(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_3\n");
    ctx->rax = 0;
}
static void galvan_imp_0018_WS2_32_dll_ordinal_2(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_2\n");
    ctx->rax = 0;
}
static void galvan_imp_0019_WS2_32_dll_ordinal_15(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_15\n");
    ctx->rax = 0;
}
static void galvan_imp_0020_WS2_32_dll_ordinal_21(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_21\n");
    ctx->rax = 0;
}
static void galvan_imp_0021_WS2_32_dll_ordinal_22(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_22\n");
    ctx->rax = 0;
}
static void galvan_imp_0022_WS2_32_dll_ordinal_23(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_23\n");
    ctx->rax = 0;
}
static void galvan_imp_0023_WS2_32_dll_ordinal_57(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_57\n");
    ctx->rax = 0;
}
static void galvan_imp_0024_WS2_32_dll_ordinal_115(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_115\n");
    ctx->rax = 0;
}
static void galvan_imp_0025_WS2_32_dll_ordinal_116(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_116\n");
    ctx->rax = 0;
}
static void galvan_imp_0026_WS2_32_dll_ordinal_111(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_111\n");
    ctx->rax = 0;
}
static void galvan_imp_0027_WS2_32_dll_WSAResetEvent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!WSAResetEvent\n");
    ctx->rax = 0;
}
static void galvan_imp_0028_WS2_32_dll_WSASetEvent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!WSASetEvent\n");
    ctx->rax = 0;
}
static void galvan_imp_0029_WS2_32_dll_WSAWaitForMultipleEvents(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!WSAWaitForMultipleEvents\n");
    ctx->rax = 0;
}
static void galvan_imp_0030_WS2_32_dll_inet_ntop(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!inet_ntop\n");
    ctx->rax = 0;
}
static void galvan_imp_0031_WS2_32_dll_WSAIoctl(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!WSAIoctl\n");
    ctx->rax = 0;
}
static void galvan_imp_0032_WS2_32_dll_ordinal_16(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_16\n");
    ctx->rax = 0;
}
static void galvan_imp_0033_WS2_32_dll_ordinal_17(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_17\n");
    ctx->rax = 0;
}
static void galvan_imp_0034_WS2_32_dll_ordinal_18(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_18\n");
    ctx->rax = 0;
}
static void galvan_imp_0035_WS2_32_dll_ordinal_1(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_1\n");
    ctx->rax = 0;
}
static void galvan_imp_0036_WS2_32_dll_ordinal_19(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_19\n");
    ctx->rax = 0;
}
static void galvan_imp_0037_WS2_32_dll_getaddrinfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!getaddrinfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0038_WS2_32_dll_freeaddrinfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!freeaddrinfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0039_WS2_32_dll_getnameinfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!getnameinfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0040_WS2_32_dll_inet_pton(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!inet_pton\n");
    ctx->rax = 0;
}
static void galvan_imp_0041_WS2_32_dll_ordinal_151(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_151\n");
    ctx->rax = 0;
}
static void galvan_imp_0042_WS2_32_dll_ordinal_11(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_11\n");
    ctx->rax = 0;
}
static void galvan_imp_0043_WS2_32_dll_InetNtopW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!InetNtopW\n");
    ctx->rax = 0;
}
static void galvan_imp_0044_WS2_32_dll_WSAPoll(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!WSAPoll\n");
    ctx->rax = 0;
}
static void galvan_imp_0045_WS2_32_dll_ordinal_112(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_112\n");
    ctx->rax = 0;
}
static void galvan_imp_0046_WS2_32_dll_WSACloseEvent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!WSACloseEvent\n");
    ctx->rax = 0;
}
static void galvan_imp_0047_WS2_32_dll_WSACreateEvent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!WSACreateEvent\n");
    ctx->rax = 0;
}
static void galvan_imp_0048_WS2_32_dll_WSAEventSelect(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!WSAEventSelect\n");
    ctx->rax = 0;
}
static void galvan_imp_0049_WS2_32_dll_WSAEnumNetworkEvents(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!WSAEnumNetworkEvents\n");
    ctx->rax = 0;
}
static void galvan_imp_0050_WS2_32_dll_ordinal_4(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WS2_32.dll!ordinal_4\n");
    ctx->rax = 0;
}
static void galvan_imp_0051_WINMM_dll_timeEndPeriod(GalvanCpuContext *ctx) {
    ctx->rax = 0;
}
static void galvan_imp_0052_WINMM_dll_timeBeginPeriod(GalvanCpuContext *ctx) {
    ctx->rax = 0;
}
static void galvan_imp_0053_WINMM_dll_waveOutGetNumDevs(GalvanCpuContext *ctx) {
    ctx->rax = 1;
}
static void galvan_imp_0054_KERNEL32_dll_CreateFileW(GalvanCpuContext *ctx) {
    galvan_shim_CreateFileW(ctx);
}
static void galvan_imp_0055_KERNEL32_dll_DeleteFileW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!DeleteFileW\n");
    ctx->rax = 0;
}
static void galvan_imp_0056_KERNEL32_dll_FindNextFileW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FindNextFileW\n");
    ctx->rax = 0;
}
static void galvan_imp_0057_KERNEL32_dll_FlushFileBuffers(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FlushFileBuffers\n");
    ctx->rax = 0;
}
static void galvan_imp_0058_KERNEL32_dll_GetDiskFreeSpaceExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetDiskFreeSpaceExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0059_KERNEL32_dll_GetFileAttributesW(GalvanCpuContext *ctx) {
    galvan_shim_GetFileAttributesW(ctx);
}
static void galvan_imp_0060_KERNEL32_dll_GetFileAttributesExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetFileAttributesExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0061_KERNEL32_dll_GetFileSizeEx(GalvanCpuContext *ctx) {
    galvan_shim_GetFileSizeEx(ctx);
}
static void galvan_imp_0062_KERNEL32_dll_GetFinalPathNameByHandleW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetFinalPathNameByHandleW\n");
    ctx->rax = 0;
}
static void galvan_imp_0063_KERNEL32_dll_GetFullPathNameW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetFullPathNameW\n");
    ctx->rax = 0;
}
static void galvan_imp_0064_KERNEL32_dll_GetLongPathNameW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetLongPathNameW\n");
    ctx->rax = 0;
}
static void galvan_imp_0065_KERNEL32_dll_RemoveDirectoryW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!RemoveDirectoryW\n");
    ctx->rax = 0;
}
static void galvan_imp_0066_KERNEL32_dll_SetEndOfFile(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetEndOfFile\n");
    ctx->rax = 0;
}
static void galvan_imp_0067_KERNEL32_dll_SetFileAttributesW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetFileAttributesW\n");
    ctx->rax = 0;
}
static void galvan_imp_0068_KERNEL32_dll_SetFilePointer(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetFilePointer\n");
    ctx->rax = 0;
}
static void galvan_imp_0069_KERNEL32_dll_SetFileTime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetFileTime\n");
    ctx->rax = 0;
}
static void galvan_imp_0070_KERNEL32_dll_GetTempPathW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetTempPathW\n");
    ctx->rax = 0;
}
static void galvan_imp_0071_KERNEL32_dll_OutputDebugStringW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!OutputDebugStringW\n");
    ctx->rax = 0;
}
static void galvan_imp_0072_KERNEL32_dll_CloseHandle(GalvanCpuContext *ctx) {
    galvan_shim_CloseHandle(ctx);
}
static void galvan_imp_0073_KERNEL32_dll_RaiseException(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!RaiseException\n");
    ctx->rax = 0;
}
static void galvan_imp_0074_KERNEL32_dll_SetUnhandledExceptionFilter(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetUnhandledExceptionFilter\n");
    ctx->rax = 0;
}
static void galvan_imp_0075_KERNEL32_dll_GetLastError(GalvanCpuContext *ctx) {
    GalvanTeb *t = galvan_teb_current(); ctx->rax = t ? t->last_error : 0;
}
static void galvan_imp_0076_KERNEL32_dll_SetLastError(GalvanCpuContext *ctx) {
    GalvanTeb *t = galvan_teb_current(); if (t) t->last_error = (uint32_t)ctx->rcx;
}
static void galvan_imp_0077_KERNEL32_dll_SetThreadErrorMode(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetThreadErrorMode\n");
    ctx->rax = 0;
}
static void galvan_imp_0078_KERNEL32_dll_PeekNamedPipe(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!PeekNamedPipe\n");
    ctx->rax = 0;
}
static void galvan_imp_0079_KERNEL32_dll_QueryPerformanceFrequency(GalvanCpuContext *ctx) {
    uint64_t *o=(uint64_t*)(uintptr_t)ctx->rcx; if(o)*o=galvan_win_qpf(); ctx->rax=1;
}
static void galvan_imp_0080_KERNEL32_dll_SetEvent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetEvent\n");
    ctx->rax = 0;
}
static void galvan_imp_0081_KERNEL32_dll_ResetEvent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ResetEvent\n");
    ctx->rax = 0;
}
static void galvan_imp_0082_KERNEL32_dll_ReleaseSemaphore(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ReleaseSemaphore\n");
    ctx->rax = 0;
}
static void galvan_imp_0083_KERNEL32_dll_ReleaseMutex(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ReleaseMutex\n");
    ctx->rax = 0;
}
static void galvan_imp_0084_KERNEL32_dll_WaitForSingleObject(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!WaitForSingleObject\n");
    ctx->rax = 0;
}
static void galvan_imp_0085_KERNEL32_dll_CreateMutexW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateMutexW\n");
    ctx->rax = 0;
}
static void galvan_imp_0086_KERNEL32_dll_CreateEventW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateEventW\n");
    ctx->rax = 0;
}
static void galvan_imp_0087_KERNEL32_dll_Sleep(GalvanCpuContext *ctx) {
    uint64_t ms = ctx->rcx;
    if (ms > 0) usleep(100); /* v3.18: cap sleep to 0.1ms so single-thread JIT never stalls */
}
static void galvan_imp_0088_KERNEL32_dll_WaitForMultipleObjects(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!WaitForMultipleObjects\n");
    ctx->rax = 0;
}
static void galvan_imp_0089_KERNEL32_dll_CreateSemaphoreW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateSemaphoreW\n");
    ctx->rax = 0;
}
static void galvan_imp_0090_KERNEL32_dll_GetCurrentProcessId(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)getpid();
}
static void galvan_imp_0091_KERNEL32_dll_ExitProcess(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ExitProcess\n");
    ctx->rax = 0;
}
static void galvan_imp_0092_KERNEL32_dll_TerminateProcess(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!TerminateProcess\n");
    ctx->rax = 0;
}
static void galvan_imp_0093_KERNEL32_dll_GetExitCodeProcess(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetExitCodeProcess\n");
    ctx->rax = 0;
}
static void galvan_imp_0094_KERNEL32_dll_SwitchToThread(GalvanCpuContext *ctx) {
    sched_yield(); ctx->rax = 1;
}
static void galvan_imp_0095_KERNEL32_dll_CreateThread(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateThread\n");
    ctx->rax = 0;
}
static void galvan_imp_0096_KERNEL32_dll_GetCurrentThread(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)-2;
}
static void galvan_imp_0097_KERNEL32_dll_OpenThread(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!OpenThread\n");
    ctx->rax = 0;
}
static void galvan_imp_0098_KERNEL32_dll_SetThreadPriority(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetThreadPriority\n");
    ctx->rax = 0;
}
static void galvan_imp_0099_KERNEL32_dll_SuspendThread(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SuspendThread\n");
    ctx->rax = 0;
}
static void galvan_imp_0100_KERNEL32_dll_ResumeThread(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ResumeThread\n");
    ctx->rax = 0;
}
static void galvan_imp_0101_KERNEL32_dll_CreateProcessW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateProcessW\n");
    ctx->rax = 0;
}
static void galvan_imp_0102_KERNEL32_dll_GetProcessId(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetProcessId\n");
    ctx->rax = 0;
}
static void galvan_imp_0103_KERNEL32_dll_FlushProcessWriteBuffers(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FlushProcessWriteBuffers\n");
    ctx->rax = 0;
}
static void galvan_imp_0104_KERNEL32_dll_GetThreadContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetThreadContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0105_KERNEL32_dll_OpenProcess(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!OpenProcess\n");
    ctx->rax = 0;
}
static void galvan_imp_0106_KERNEL32_dll_GetCurrentProcessorNumber(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetCurrentProcessorNumber\n");
    ctx->rax = 0;
}
static void galvan_imp_0107_KERNEL32_dll_GetThreadIdealProcessorEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetThreadIdealProcessorEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0108_KERNEL32_dll_GlobalMemoryStatusEx(GalvanCpuContext *ctx) {
    galvan_shim_GlobalMemoryStatusEx(ctx);
}
static void galvan_imp_0109_KERNEL32_dll_GetSystemInfo(GalvanCpuContext *ctx) {
    galvan_shim_GetSystemInfo(ctx);
}
static void galvan_imp_0110_KERNEL32_dll_GetVersionExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetVersionExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0111_KERNEL32_dll_GetLogicalProcessorInformationEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetLogicalProcessorInformationEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0112_KERNEL32_dll_GetNativeSystemInfo(GalvanCpuContext *ctx) {
    galvan_shim_GetSystemInfo(ctx);
}
static void galvan_imp_0113_KERNEL32_dll_VirtualAlloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)galvan_win_virtual_alloc((void *)(uintptr_t)ctx->rcx, (size_t)ctx->rdx, (uint32_t)ctx->r8, (uint32_t)ctx->r9);
}
static void galvan_imp_0114_KERNEL32_dll_VirtualProtect(GalvanCpuContext *ctx) {
    ctx->rax = 1;
}
static void galvan_imp_0115_KERNEL32_dll_VirtualFree(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)galvan_win_virtual_free((void *)(uintptr_t)ctx->rcx, (size_t)ctx->rdx, (uint32_t)ctx->r8);
}
static void galvan_imp_0116_KERNEL32_dll_CreateFileMappingW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateFileMappingW\n");
    ctx->rax = 0;
}
static void galvan_imp_0117_KERNEL32_dll_MapViewOfFile(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!MapViewOfFile\n");
    ctx->rax = 0;
}
static void galvan_imp_0118_KERNEL32_dll_UnmapViewOfFile(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!UnmapViewOfFile\n");
    ctx->rax = 0;
}
static void galvan_imp_0119_KERNEL32_dll_CreateMemoryResourceNotification(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateMemoryResourceNotification\n");
    ctx->rax = 0;
}
static void galvan_imp_0120_KERNEL32_dll_QueryMemoryResourceNotification(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!QueryMemoryResourceNotification\n");
    ctx->rax = 0;
}
static void galvan_imp_0121_KERNEL32_dll_IsProcessInJob(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!IsProcessInJob\n");
    ctx->rax = 0;
}
static void galvan_imp_0122_KERNEL32_dll_CreateJobObjectW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateJobObjectW\n");
    ctx->rax = 0;
}
static void galvan_imp_0123_KERNEL32_dll_SetInformationJobObject(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetInformationJobObject\n");
    ctx->rax = 0;
}
static void galvan_imp_0124_KERNEL32_dll_QueryInformationJobObject(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!QueryInformationJobObject\n");
    ctx->rax = 0;
}
static void galvan_imp_0125_KERNEL32_dll_FreeLibrary(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FreeLibrary\n");
    ctx->rax = 0;
}
static void galvan_imp_0126_KERNEL32_dll_GetModuleFileNameW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetModuleFileNameW\n");
    ctx->rax = 0;
}
static void galvan_imp_0127_KERNEL32_dll_GetModuleHandleW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetModuleHandleW\n");
    ctx->rax = 0;
}
static void galvan_imp_0128_KERNEL32_dll_GetModuleHandleExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetModuleHandleExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0129_KERNEL32_dll_GetProcAddress(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetProcAddress\n");
    ctx->rax = 0;
}
static void galvan_imp_0130_KERNEL32_dll_LoadResource(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!LoadResource\n");
    ctx->rax = 0;
}
static void galvan_imp_0131_KERNEL32_dll_LockResource(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!LockResource\n");
    ctx->rax = 0;
}
static void galvan_imp_0132_KERNEL32_dll_SizeofResource(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SizeofResource\n");
    ctx->rax = 0;
}
static void galvan_imp_0133_KERNEL32_dll_FindResourceW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FindResourceW\n");
    ctx->rax = 0;
}
static void galvan_imp_0134_KERNEL32_dll_LoadLibraryW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!LoadLibraryW\n");
    ctx->rax = 0;
}
static void galvan_imp_0135_KERNEL32_dll_GetNumaNodeProcessorMaskEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetNumaNodeProcessorMaskEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0136_KERNEL32_dll_GlobalAlloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)calloc(1, (size_t)ctx->rdx);
}
static void galvan_imp_0137_KERNEL32_dll_GlobalUnlock(GalvanCpuContext *ctx) {
    ctx->rax = 1;
}
static void galvan_imp_0138_KERNEL32_dll_GlobalLock(GalvanCpuContext *ctx) {
    ctx->rax = ctx->rcx;
}
static void galvan_imp_0139_KERNEL32_dll_SetProcessAffinityMask(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetProcessAffinityMask\n");
    ctx->rax = 0;
}
static void galvan_imp_0140_KERNEL32_dll_SetThreadAffinityMask(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetThreadAffinityMask\n");
    ctx->rax = 0;
}
static void galvan_imp_0141_KERNEL32_dll_FormatMessageW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FormatMessageW\n");
    ctx->rax = 0;
}
static void galvan_imp_0142_KERNEL32_dll_QueryFullProcessImageNameW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!QueryFullProcessImageNameW\n");
    ctx->rax = 0;
}
static void galvan_imp_0143_KERNEL32_dll_GetPrivateProfileIntW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetPrivateProfileIntW\n");
    ctx->rax = 0;
}
static void galvan_imp_0144_KERNEL32_dll_GetPrivateProfileStringW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetPrivateProfileStringW\n");
    ctx->rax = 0;
}
static void galvan_imp_0145_KERNEL32_dll_WritePrivateProfileStringW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!WritePrivateProfileStringW\n");
    ctx->rax = 0;
}
static void galvan_imp_0146_KERNEL32_dll_SetDllDirectoryW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetDllDirectoryW\n");
    ctx->rax = 0;
}
static void galvan_imp_0147_KERNEL32_dll_GetDllDirectoryW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetDllDirectoryW\n");
    ctx->rax = 0;
}
static void galvan_imp_0148_KERNEL32_dll_ReOpenFile(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ReOpenFile\n");
    ctx->rax = 0;
}
static void galvan_imp_0149_KERNEL32_dll_MoveFileW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!MoveFileW\n");
    ctx->rax = 0;
}
static void galvan_imp_0150_KERNEL32_dll_GetComputerNameW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetComputerNameW\n");
    ctx->rax = 0;
}
static void galvan_imp_0151_KERNEL32_dll_VerifyVersionInfoW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!VerifyVersionInfoW\n");
    ctx->rax = 0;
}
static void galvan_imp_0152_KERNEL32_dll_FileTimeToSystemTime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FileTimeToSystemTime\n");
    ctx->rax = 0;
}
static void galvan_imp_0153_KERNEL32_dll_SystemTimeToFileTime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SystemTimeToFileTime\n");
    ctx->rax = 0;
}
static void galvan_imp_0154_KERNEL32_dll_GetSystemPowerStatus(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetSystemPowerStatus\n");
    ctx->rax = 0;
}
static void galvan_imp_0155_KERNEL32_dll_GetNumaProcessorNodeEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetNumaProcessorNodeEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0156_KERNEL32_dll_GetUserPreferredUILanguages(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetUserPreferredUILanguages\n");
    ctx->rax = 0;
}
static void galvan_imp_0157_KERNEL32_dll_GetUserDefaultLocaleName(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetUserDefaultLocaleName\n");
    ctx->rax = 0;
}
static void galvan_imp_0158_KERNEL32_dll_SetConsoleCtrlHandler(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetConsoleCtrlHandler\n");
    ctx->rax = 0;
}
static void galvan_imp_0159_KERNEL32_dll_SetConsoleOutputCP(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetConsoleOutputCP\n");
    ctx->rax = 0;
}
static void galvan_imp_0160_KERNEL32_dll_GetConsoleWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetConsoleWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0161_KERNEL32_dll_K32GetProcessMemoryInfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!K32GetProcessMemoryInfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0162_KERNEL32_dll_GetCurrentDirectoryW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetCurrentDirectoryW\n");
    ctx->rax = 0;
}
static void galvan_imp_0163_KERNEL32_dll_Process32FirstW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!Process32FirstW\n");
    ctx->rax = 0;
}
static void galvan_imp_0164_KERNEL32_dll_Process32NextW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!Process32NextW\n");
    ctx->rax = 0;
}
static void galvan_imp_0165_KERNEL32_dll_Thread32First(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!Thread32First\n");
    ctx->rax = 0;
}
static void galvan_imp_0166_KERNEL32_dll_Thread32Next(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!Thread32Next\n");
    ctx->rax = 0;
}
static void galvan_imp_0167_KERNEL32_dll_GetProcessTimes(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetProcessTimes\n");
    ctx->rax = 0;
}
static void galvan_imp_0168_KERNEL32_dll_GetThreadTimes(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetThreadTimes\n");
    ctx->rax = 0;
}
static void galvan_imp_0169_KERNEL32_dll_GetSystemTime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetSystemTime\n");
    ctx->rax = 0;
}
static void galvan_imp_0170_KERNEL32_dll_GetSystemTimeAsFileTime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetSystemTimeAsFileTime\n");
    ctx->rax = 0;
}
static void galvan_imp_0171_KERNEL32_dll_GetLocalTime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetLocalTime\n");
    ctx->rax = 0;
}
static void galvan_imp_0172_KERNEL32_dll_SetThreadGroupAffinity(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetThreadGroupAffinity\n");
    ctx->rax = 0;
}
static void galvan_imp_0173_KERNEL32_dll_GetEnvironmentVariableA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetEnvironmentVariableA\n");
    ctx->rax = 0;
}
static void galvan_imp_0174_KERNEL32_dll_FlsAlloc(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FlsAlloc\n");
    ctx->rax = 0;
}
static void galvan_imp_0175_KERNEL32_dll_FlsSetValue(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FlsSetValue\n");
    ctx->rax = 0;
}
static void galvan_imp_0176_KERNEL32_dll_FlsFree(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FlsFree\n");
    ctx->rax = 0;
}
static void galvan_imp_0177_KERNEL32_dll_GetLargePageMinimum(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetLargePageMinimum\n");
    ctx->rax = 0;
}
static void galvan_imp_0178_KERNEL32_dll_VirtualUnlock(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!VirtualUnlock\n");
    ctx->rax = 0;
}
static void galvan_imp_0179_KERNEL32_dll_GetNumaHighestNodeNumber(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetNumaHighestNodeNumber\n");
    ctx->rax = 0;
}
static void galvan_imp_0180_KERNEL32_dll_GetNumaProcessorNode(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetNumaProcessorNode\n");
    ctx->rax = 0;
}
static void galvan_imp_0181_KERNEL32_dll_GetNumaNodeProcessorMask(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetNumaNodeProcessorMask\n");
    ctx->rax = 0;
}
static void galvan_imp_0182_KERNEL32_dll_SetWaitableTimer(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetWaitableTimer\n");
    ctx->rax = 0;
}
static void galvan_imp_0183_KERNEL32_dll_CreateWaitableTimerW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateWaitableTimerW\n");
    ctx->rax = 0;
}
static void galvan_imp_0184_KERNEL32_dll_MulDiv(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!MulDiv\n");
    ctx->rax = 0;
}
static void galvan_imp_0185_KERNEL32_dll_AllocConsole(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!AllocConsole\n");
    ctx->rax = 0;
}
static void galvan_imp_0186_KERNEL32_dll_FreeConsole(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FreeConsole\n");
    ctx->rax = 0;
}
static void galvan_imp_0187_KERNEL32_dll_AttachConsole(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!AttachConsole\n");
    ctx->rax = 0;
}
static void galvan_imp_0188_KERNEL32_dll_GetConsoleScreenBufferInfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetConsoleScreenBufferInfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0189_KERNEL32_dll_SetConsoleScreenBufferSize(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetConsoleScreenBufferSize\n");
    ctx->rax = 0;
}
static void galvan_imp_0190_KERNEL32_dll_SetConsoleTextAttribute(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetConsoleTextAttribute\n");
    ctx->rax = 0;
}
static void galvan_imp_0191_KERNEL32_dll_SetConsoleWindowInfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetConsoleWindowInfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0192_KERNEL32_dll_SetConsoleTitleW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetConsoleTitleW\n");
    ctx->rax = 0;
}
static void galvan_imp_0193_KERNEL32_dll_GetProcessHandleCount(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetProcessHandleCount\n");
    ctx->rax = 0;
}
static void galvan_imp_0194_KERNEL32_dll_GetVersion(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetVersion\n");
    ctx->rax = 0;
}
static void galvan_imp_0195_KERNEL32_dll_GetLocaleInfoW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetLocaleInfoW\n");
    ctx->rax = 0;
}
static void galvan_imp_0196_KERNEL32_dll_DeviceIoControl(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!DeviceIoControl\n");
    ctx->rax = 0;
}
static void galvan_imp_0197_KERNEL32_dll_AddVectoredExceptionHandler(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!AddVectoredExceptionHandler\n");
    ctx->rax = 0;
}
static void galvan_imp_0198_KERNEL32_dll_RemoveVectoredExceptionHandler(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!RemoveVectoredExceptionHandler\n");
    ctx->rax = 0;
}
static void galvan_imp_0199_KERNEL32_dll_InitializeCriticalSectionAndSpinCount(GalvanCpuContext *ctx) {
    galvan_shim_InitCS(ctx);
}
static void galvan_imp_0200_KERNEL32_dll_HeapAlloc(GalvanCpuContext *ctx) {
    size_t sz = (size_t)ctx->r8; ctx->rax = (uint64_t)(uintptr_t)((ctx->rdx & 8) ? calloc(1, sz) : malloc(sz));
}
static void galvan_imp_0201_KERNEL32_dll_HeapFree(GalvanCpuContext *ctx) {
    free((void *)(uintptr_t)ctx->r8); ctx->rax = 1;
}
static void galvan_imp_0202_KERNEL32_dll_GetProcessHeap(GalvanCpuContext *ctx) {
    ctx->rax = 0x1000ULL;
}
static void galvan_imp_0203_KERNEL32_dll_GetFileSize(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetFileSize\n");
    ctx->rax = 0;
}
static void galvan_imp_0204_KERNEL32_dll_IsDebuggerPresent(GalvanCpuContext *ctx) {
    ctx->rax = 0;
}
static void galvan_imp_0205_KERNEL32_dll_FlushViewOfFile(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FlushViewOfFile\n");
    ctx->rax = 0;
}
static void galvan_imp_0206_KERNEL32_dll_CreateIoCompletionPort(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateIoCompletionPort\n");
    ctx->rax = 0;
}
static void galvan_imp_0207_KERNEL32_dll_SetErrorMode(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetErrorMode\n");
    ctx->rax = 0;
}
static void galvan_imp_0208_KERNEL32_dll_LocalFree(GalvanCpuContext *ctx) {
    free((void *)(uintptr_t)ctx->rcx); ctx->rax = 0;
}
static void galvan_imp_0209_KERNEL32_dll_LoadLibraryExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!LoadLibraryExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0210_KERNEL32_dll_LocalAlloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)calloc(1, (size_t)ctx->rdx);
}
static void galvan_imp_0211_KERNEL32_dll_WideCharToMultiByte(GalvanCpuContext *ctx) {
    galvan_shim_WideCharToMultiByte(ctx);
}
static void galvan_imp_0212_KERNEL32_dll_VirtualQueryEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!VirtualQueryEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0213_KERNEL32_dll_SetFilePointerEx(GalvanCpuContext *ctx) {
    galvan_shim_SetFilePointerEx(ctx);
}
static void galvan_imp_0214_KERNEL32_dll_MultiByteToWideChar(GalvanCpuContext *ctx) {
    galvan_shim_MultiByteToWideChar(ctx);
}
static void galvan_imp_0215_KERNEL32_dll_LoadLibraryA(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)galvan_win_load_library_a((const char *)(uintptr_t)ctx->rcx);
}
static void galvan_imp_0216_KERNEL32_dll_GetACP(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetACP\n");
    ctx->rax = 0;
}
static void galvan_imp_0217_KERNEL32_dll_GetLocaleInfoEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetLocaleInfoEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0218_KERNEL32_dll_GetDynamicTimeZoneInformation(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetDynamicTimeZoneInformation\n");
    ctx->rax = 0;
}
static void galvan_imp_0219_KERNEL32_dll_GetGeoInfoW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetGeoInfoW\n");
    ctx->rax = 0;
}
static void galvan_imp_0220_KERNEL32_dll_GetUserGeoID(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetUserGeoID\n");
    ctx->rax = 0;
}
static void galvan_imp_0221_KERNEL32_dll_LCIDToLocaleName(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!LCIDToLocaleName\n");
    ctx->rax = 0;
}
static void galvan_imp_0222_KERNEL32_dll_LocaleNameToLCID(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!LocaleNameToLCID\n");
    ctx->rax = 0;
}
static void galvan_imp_0223_KERNEL32_dll_GetNumberFormatEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetNumberFormatEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0224_KERNEL32_dll_GetCurrencyFormatEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetCurrencyFormatEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0225_KERNEL32_dll_ResolveLocaleName(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ResolveLocaleName\n");
    ctx->rax = 0;
}
static void galvan_imp_0226_KERNEL32_dll_SystemTimeToTzSpecificLocalTime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SystemTimeToTzSpecificLocalTime\n");
    ctx->rax = 0;
}
static void galvan_imp_0227_KERNEL32_dll_GetTimeZoneInformation(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetTimeZoneInformation\n");
    ctx->rax = 0;
}
static void galvan_imp_0228_KERNEL32_dll_GetTimeFormatEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetTimeFormatEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0229_KERNEL32_dll_GetDateFormatEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetDateFormatEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0230_KERNEL32_dll_OutputDebugStringA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!OutputDebugStringA\n");
    ctx->rax = 0;
}
static void galvan_imp_0231_KERNEL32_dll_DuplicateHandle(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!DuplicateHandle\n");
    ctx->rax = 0;
}
static void galvan_imp_0232_KERNEL32_dll_GetThreadId(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetThreadId\n");
    ctx->rax = 0;
}
static void galvan_imp_0233_KERNEL32_dll_QueryUnbiasedInterruptTime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!QueryUnbiasedInterruptTime\n");
    ctx->rax = 0;
}
static void galvan_imp_0234_KERNEL32_dll_InitializeConditionVariable(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!InitializeConditionVariable\n");
    ctx->rax = 0;
}
static void galvan_imp_0235_KERNEL32_dll_SleepConditionVariableCS(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SleepConditionVariableCS\n");
    ctx->rax = 0;
}
static void galvan_imp_0236_KERNEL32_dll_WakeAllConditionVariable(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!WakeAllConditionVariable\n");
    ctx->rax = 0;
}
static void galvan_imp_0237_KERNEL32_dll_InitOnceExecuteOnce(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!InitOnceExecuteOnce\n");
    ctx->rax = 0;
}
static void galvan_imp_0238_KERNEL32_dll_VirtualQuery(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!VirtualQuery\n");
    ctx->rax = 0;
}
static void galvan_imp_0239_KERNEL32_dll_CreateFile2(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateFile2\n");
    ctx->rax = 0;
}
static void galvan_imp_0240_KERNEL32_dll_FormatMessageA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FormatMessageA\n");
    ctx->rax = 0;
}
static void galvan_imp_0241_KERNEL32_dll_lstrlenA(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)strlen((const char *)(uintptr_t)ctx->rcx);
}
static void galvan_imp_0242_KERNEL32_dll_ReplaceFileW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ReplaceFileW\n");
    ctx->rax = 0;
}
static void galvan_imp_0243_KERNEL32_dll_SwitchToFiber(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SwitchToFiber\n");
    ctx->rax = 0;
}
static void galvan_imp_0244_KERNEL32_dll_DeleteFiber(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!DeleteFiber\n");
    ctx->rax = 0;
}
static void galvan_imp_0245_KERNEL32_dll_CreateFiber(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateFiber\n");
    ctx->rax = 0;
}
static void galvan_imp_0246_KERNEL32_dll_ConvertFiberToThread(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ConvertFiberToThread\n");
    ctx->rax = 0;
}
static void galvan_imp_0247_KERNEL32_dll_ConvertThreadToFiber(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ConvertThreadToFiber\n");
    ctx->rax = 0;
}
static void galvan_imp_0248_KERNEL32_dll_RtlCaptureStackBackTrace(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!RtlCaptureStackBackTrace\n");
    ctx->rax = 0;
}
static void galvan_imp_0249_KERNEL32_dll_SetConsoleMode(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetConsoleMode\n");
    ctx->rax = 0;
}
static void galvan_imp_0250_KERNEL32_dll_ReadConsoleA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ReadConsoleA\n");
    ctx->rax = 0;
}
static void galvan_imp_0251_KERNEL32_dll_ReadConsoleW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!ReadConsoleW\n");
    ctx->rax = 0;
}
static void galvan_imp_0252_KERNEL32_dll_InitializeCriticalSectionEx(GalvanCpuContext *ctx) {
    galvan_shim_InitCS(ctx);
}
static void galvan_imp_0253_KERNEL32_dll_GetSystemDirectoryA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetSystemDirectoryA\n");
    ctx->rax = 0;
}
static void galvan_imp_0254_KERNEL32_dll_GetModuleHandleA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetModuleHandleA\n");
    ctx->rax = 0;
}
static void galvan_imp_0255_KERNEL32_dll_SleepEx(GalvanCpuContext *ctx) {
    if (ctx->rcx > 0) usleep(100); /* v5.1: cap SleepEx to 0.1ms so SleepEx(INFINITE) never hangs JIT */
    ctx->rax = 0;
}
static void galvan_imp_0256_KERNEL32_dll_GetTickCount(GalvanCpuContext *ctx) {
    ctx->rax = (galvan_win_qpc() / 10000ULL) & 0xFFFFFFFFULL;
}
static void galvan_imp_0257_KERNEL32_dll_MoveFileExA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!MoveFileExA\n");
    ctx->rax = 0;
}
static void galvan_imp_0258_KERNEL32_dll_WaitForSingleObjectEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!WaitForSingleObjectEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0259_KERNEL32_dll_CompareFileTime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CompareFileTime\n");
    ctx->rax = 0;
}
static void galvan_imp_0260_KERNEL32_dll_GetModuleFileNameA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetModuleFileNameA\n");
    ctx->rax = 0;
}
static void galvan_imp_0261_KERNEL32_dll_K32EnumProcessModules(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!K32EnumProcessModules\n");
    ctx->rax = 0;
}
static void galvan_imp_0262_KERNEL32_dll_GetSystemDirectoryW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetSystemDirectoryW\n");
    ctx->rax = 0;
}
static void galvan_imp_0263_KERNEL32_dll_CreateProcessA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateProcessA\n");
    ctx->rax = 0;
}
static void galvan_imp_0264_KERNEL32_dll_WriteConsoleA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!WriteConsoleA\n");
    ctx->rax = 0;
}
static void galvan_imp_0265_KERNEL32_dll_SetConsoleTitleA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetConsoleTitleA\n");
    ctx->rax = 0;
}
static void galvan_imp_0266_KERNEL32_dll_GetCommandLineA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetCommandLineA\n");
    ctx->rax = 0;
}
static void galvan_imp_0267_KERNEL32_dll_GetTempPathA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetTempPathA\n");
    ctx->rax = 0;
}
static void galvan_imp_0268_KERNEL32_dll_GetTempFileNameA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetTempFileNameA\n");
    ctx->rax = 0;
}
static void galvan_imp_0269_KERNEL32_dll_DebugBreak(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!DebugBreak\n");
    ctx->rax = 0;
}
static void galvan_imp_0270_KERNEL32_dll_GetThreadPriority(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetThreadPriority\n");
    ctx->rax = 0;
}
static void galvan_imp_0271_KERNEL32_dll_WakeConditionVariable(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!WakeConditionVariable\n");
    ctx->rax = 0;
}
static void galvan_imp_0272_KERNEL32_dll_LoadLibraryExA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!LoadLibraryExA\n");
    ctx->rax = 0;
}
static void galvan_imp_0273_KERNEL32_dll_SetCurrentDirectoryW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetCurrentDirectoryW\n");
    ctx->rax = 0;
}
static void galvan_imp_0274_KERNEL32_dll_SleepConditionVariableSRW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SleepConditionVariableSRW\n");
    ctx->rax = 0;
}
static void galvan_imp_0275_KERNEL32_dll_RtlCaptureContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!RtlCaptureContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0276_KERNEL32_dll_UnhandledExceptionFilter(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!UnhandledExceptionFilter\n");
    ctx->rax = 0;
}
static void galvan_imp_0277_KERNEL32_dll_CreateDirectoryW(GalvanCpuContext *ctx) {
    galvan_shim_CreateDirectoryW(ctx);
}
static void galvan_imp_0278_KERNEL32_dll_SetEnvironmentVariableW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetEnvironmentVariableW\n");
    ctx->rax = 0;
}
static void galvan_imp_0279_KERNEL32_dll_GetEnvironmentVariableW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetEnvironmentVariableW\n");
    ctx->rax = 0;
}
static void galvan_imp_0280_KERNEL32_dll_GetCommandLineW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetCommandLineW\n");
    ctx->rax = 0;
}
static void galvan_imp_0281_KERNEL32_dll_CreateToolhelp32Snapshot(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateToolhelp32Snapshot\n");
    ctx->rax = 0;
}
static void galvan_imp_0282_KERNEL32_dll_VerSetConditionMask(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!VerSetConditionMask\n");
    ctx->rax = 0;
}
static void galvan_imp_0283_KERNEL32_dll_IsProcessorFeaturePresent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!IsProcessorFeaturePresent\n");
    ctx->rax = 0;
}
static void galvan_imp_0284_KERNEL32_dll_InitializeSListHead(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!InitializeSListHead\n");
    ctx->rax = 0;
}
static void galvan_imp_0285_KERNEL32_dll_GetStartupInfoW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetStartupInfoW\n");
    ctx->rax = 0;
}
static void galvan_imp_0286_KERNEL32_dll_CreateSemaphoreA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreateSemaphoreA\n");
    ctx->rax = 0;
}
static void galvan_imp_0287_KERNEL32_dll_GetConsoleMode(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetConsoleMode\n");
    ctx->rax = 0;
}
static void galvan_imp_0288_KERNEL32_dll_GetFileTime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetFileTime\n");
    ctx->rax = 0;
}
static void galvan_imp_0289_KERNEL32_dll_InitializeCriticalSection(GalvanCpuContext *ctx) {
    galvan_shim_InitCS(ctx);
}
static void galvan_imp_0290_KERNEL32_dll_SetCriticalSectionSpinCount(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetCriticalSectionSpinCount\n");
    ctx->rax = 0;
}
static void galvan_imp_0291_KERNEL32_dll_EnterCriticalSection(GalvanCpuContext *ctx) {
    galvan_shim_EnterCS(ctx);
}
static void galvan_imp_0292_KERNEL32_dll_LeaveCriticalSection(GalvanCpuContext *ctx) {
    galvan_shim_LeaveCS(ctx);
}
static void galvan_imp_0293_KERNEL32_dll_DeleteCriticalSection(GalvanCpuContext *ctx) {
    galvan_shim_DeleteCS(ctx);
}
static void galvan_imp_0294_KERNEL32_dll_QueryPerformanceCounter(GalvanCpuContext *ctx) {
    uint64_t *o=(uint64_t*)(uintptr_t)ctx->rcx; if(o)*o=galvan_win_qpc(); ctx->rax=1;
}
static void galvan_imp_0295_KERNEL32_dll_GetCurrentThreadId(GalvanCpuContext *ctx) {
    GalvanTeb *t = galvan_teb_current(); ctx->rax = t ? t->thread_id : 1;
}
static void galvan_imp_0296_KERNEL32_dll_TlsAlloc(GalvanCpuContext *ctx) {
    ctx->rax = galvan_tls_alloc();
}
static void galvan_imp_0297_KERNEL32_dll_TlsGetValue(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)galvan_tls_get((uint32_t)ctx->rcx);
}
static void galvan_imp_0298_KERNEL32_dll_TlsSetValue(GalvanCpuContext *ctx) {
    ctx->rax = galvan_tls_set((uint32_t)ctx->rcx, (void *)(uintptr_t)ctx->rdx);
}
static void galvan_imp_0299_KERNEL32_dll_TlsFree(GalvanCpuContext *ctx) {
    ctx->rax = galvan_tls_free((uint32_t)ctx->rcx);
}
static void galvan_imp_0300_KERNEL32_dll_TryEnterCriticalSection(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!TryEnterCriticalSection\n");
    ctx->rax = 0;
}
static void galvan_imp_0301_KERNEL32_dll_InitializeSRWLock(GalvanCpuContext *ctx) {
    galvan_shim_InitSRW(ctx);
}
static void galvan_imp_0302_KERNEL32_dll_AcquireSRWLockShared(GalvanCpuContext *ctx) {
    galvan_shim_AcqSRW(ctx);
}
static void galvan_imp_0303_KERNEL32_dll_ReleaseSRWLockShared(GalvanCpuContext *ctx) {
    galvan_shim_RelSRW(ctx);
}
static void galvan_imp_0304_KERNEL32_dll_AcquireSRWLockExclusive(GalvanCpuContext *ctx) {
    galvan_shim_AcqSRW(ctx);
}
static void galvan_imp_0305_KERNEL32_dll_ReleaseSRWLockExclusive(GalvanCpuContext *ctx) {
    galvan_shim_RelSRW(ctx);
}
static void galvan_imp_0306_KERNEL32_dll_HeapSetInformation(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!HeapSetInformation\n");
    ctx->rax = 0;
}
static void galvan_imp_0307_KERNEL32_dll_RtlLookupFunctionEntry(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!RtlLookupFunctionEntry\n");
    ctx->rax = 0;
}
static void galvan_imp_0308_KERNEL32_dll_RtlVirtualUnwind(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!RtlVirtualUnwind\n");
    ctx->rax = 0;
}
static void galvan_imp_0309_KERNEL32_dll_GetCurrentProcess(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)-1;
}
static void galvan_imp_0310_KERNEL32_dll_K32EnumProcessModulesEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!K32EnumProcessModulesEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0311_KERNEL32_dll_K32GetModuleFileNameExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!K32GetModuleFileNameExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0312_KERNEL32_dll_TryAcquireSRWLockExclusive(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!TryAcquireSRWLockExclusive\n");
    ctx->rax = 0;
}
static void galvan_imp_0313_KERNEL32_dll_GetStdHandle(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetStdHandle\n");
    ctx->rax = 0;
}
static void galvan_imp_0314_KERNEL32_dll_GetFileType(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetFileType\n");
    ctx->rax = 0;
}
static void galvan_imp_0315_KERNEL32_dll_SetHandleInformation(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!SetHandleInformation\n");
    ctx->rax = 0;
}
static void galvan_imp_0316_KERNEL32_dll_CreatePipe(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!CreatePipe\n");
    ctx->rax = 0;
}
static void galvan_imp_0317_KERNEL32_dll_WriteConsoleW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!WriteConsoleW\n");
    ctx->rax = 0;
}
static void galvan_imp_0318_KERNEL32_dll_FindClose(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FindClose\n");
    ctx->rax = 0;
}
static void galvan_imp_0319_KERNEL32_dll_FindFirstFileW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!FindFirstFileW\n");
    ctx->rax = 0;
}
static void galvan_imp_0320_KERNEL32_dll_GetOverlappedResult(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] KERNEL32.dll!GetOverlappedResult\n");
    ctx->rax = 0;
}
static void galvan_imp_0321_KERNEL32_dll_WriteFile(GalvanCpuContext *ctx) {
    galvan_shim_WriteFile(ctx);
}
static void galvan_imp_0322_KERNEL32_dll_ReadFile(GalvanCpuContext *ctx) {
    galvan_shim_ReadFile(ctx);
}
static void galvan_imp_0323_USER32_dll_DestroyAcceleratorTable(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!DestroyAcceleratorTable\n");
    ctx->rax = 0;
}
static void galvan_imp_0324_USER32_dll_LoadAcceleratorsW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!LoadAcceleratorsW\n");
    ctx->rax = 0;
}
static void galvan_imp_0325_USER32_dll_EmptyClipboard(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!EmptyClipboard\n");
    ctx->rax = 0;
}
static void galvan_imp_0326_USER32_dll_SetClipboardData(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetClipboardData\n");
    ctx->rax = 0;
}
static void galvan_imp_0327_USER32_dll_CloseClipboard(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!CloseClipboard\n");
    ctx->rax = 0;
}
static void galvan_imp_0328_USER32_dll_SetDlgItemTextW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetDlgItemTextW\n");
    ctx->rax = 0;
}
static void galvan_imp_0329_USER32_dll_GetDlgItem(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetDlgItem\n");
    ctx->rax = 0;
}
static void galvan_imp_0330_USER32_dll_CreateDialogParamW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!CreateDialogParamW\n");
    ctx->rax = 0;
}
static void galvan_imp_0331_USER32_dll_IsWindowVisible(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!IsWindowVisible\n");
    ctx->rax = 0;
}
static void galvan_imp_0332_USER32_dll_SetWindowPos(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetWindowPos\n");
    ctx->rax = 0;
}
static void galvan_imp_0333_USER32_dll_ShowWindow(GalvanCpuContext *ctx) {
    galvan_shim_ShowWindow(ctx);
}
static void galvan_imp_0334_USER32_dll_DestroyWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!DestroyWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0335_USER32_dll_IsChild(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!IsChild\n");
    ctx->rax = 0;
}
static void galvan_imp_0336_USER32_dll_PostQuitMessage(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!PostQuitMessage\n");
    ctx->rax = 0;
}
static void galvan_imp_0337_USER32_dll_SendMessageW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SendMessageW\n");
    ctx->rax = 0;
}
static void galvan_imp_0338_USER32_dll_PeekMessageW(GalvanCpuContext *ctx) {
    galvan_shim_PeekMessageW(ctx);
}
static void galvan_imp_0339_USER32_dll_DispatchMessageW(GalvanCpuContext *ctx) {
    galvan_shim_DispatchMessageW(ctx);
}
static void galvan_imp_0340_USER32_dll_TranslateMessage(GalvanCpuContext *ctx) {
    galvan_shim_TranslateMessage(ctx);
}
static void galvan_imp_0341_USER32_dll_GetMessageW(GalvanCpuContext *ctx) {
    galvan_shim_GetMessageW(ctx);
}
static void galvan_imp_0342_USER32_dll_TranslateAcceleratorW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!TranslateAcceleratorW\n");
    ctx->rax = 0;
}
static void galvan_imp_0343_USER32_dll_OpenClipboard(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!OpenClipboard\n");
    ctx->rax = 0;
}
static void galvan_imp_0344_USER32_dll_GetSystemMetrics(GalvanCpuContext *ctx) {
    galvan_shim_GetSystemMetrics(ctx);
}
static void galvan_imp_0345_USER32_dll_MessageBoxA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!MessageBoxA\n");
    ctx->rax = 0;
}
static void galvan_imp_0346_USER32_dll_EnumDisplayDevicesA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!EnumDisplayDevicesA\n");
    ctx->rax = 0;
}
static void galvan_imp_0347_USER32_dll_GetUserObjectInformationW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetUserObjectInformationW\n");
    ctx->rax = 0;
}
static void galvan_imp_0348_USER32_dll_GetProcessWindowStation(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetProcessWindowStation\n");
    ctx->rax = 0;
}
static void galvan_imp_0349_USER32_dll_GetIconInfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetIconInfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0350_USER32_dll_DestroyIcon(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!DestroyIcon\n");
    ctx->rax = 0;
}
static void galvan_imp_0351_USER32_dll_DestroyCursor(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!DestroyCursor\n");
    ctx->rax = 0;
}
static void galvan_imp_0352_USER32_dll_GetDesktopWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetDesktopWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0353_USER32_dll_SetWindowDisplayAffinity(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetWindowDisplayAffinity\n");
    ctx->rax = 0;
}
static void galvan_imp_0354_USER32_dll_GetWindowDisplayAffinity(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetWindowDisplayAffinity\n");
    ctx->rax = 0;
}
static void galvan_imp_0355_USER32_dll_ChangeDisplaySettingsExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!ChangeDisplaySettingsExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0356_USER32_dll_ChangeDisplaySettingsW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!ChangeDisplaySettingsW\n");
    ctx->rax = 0;
}
static void galvan_imp_0357_USER32_dll_MonitorFromPoint(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!MonitorFromPoint\n");
    ctx->rax = 0;
}
static void galvan_imp_0358_USER32_dll_CreateIconIndirect(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!CreateIconIndirect\n");
    ctx->rax = 0;
}
static void galvan_imp_0359_USER32_dll_LoadImageW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!LoadImageW\n");
    ctx->rax = 0;
}
static void galvan_imp_0360_USER32_dll_LoadCursorFromFileW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!LoadCursorFromFileW\n");
    ctx->rax = 0;
}
static void galvan_imp_0361_USER32_dll_GetClassLongPtrW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetClassLongPtrW\n");
    ctx->rax = 0;
}
static void galvan_imp_0362_USER32_dll_SetCursor(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetCursor\n");
    ctx->rax = 0;
}
static void galvan_imp_0363_USER32_dll_SetCursorPos(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetCursorPos\n");
    ctx->rax = 0;
}
static void galvan_imp_0364_USER32_dll_SetWindowRgn(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetWindowRgn\n");
    ctx->rax = 0;
}
static void galvan_imp_0365_USER32_dll_GetForegroundWindow(GalvanCpuContext *ctx) {
    galvan_shim_GetForegroundWindow(ctx);
}
static void galvan_imp_0366_USER32_dll_SetActiveWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetActiveWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0367_USER32_dll_DrawStateW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!DrawStateW\n");
    ctx->rax = 0;
}
static void galvan_imp_0368_USER32_dll_DeleteMenu(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!DeleteMenu\n");
    ctx->rax = 0;
}
static void galvan_imp_0369_USER32_dll_EnableMenuItem(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!EnableMenuItem\n");
    ctx->rax = 0;
}
static void galvan_imp_0370_USER32_dll_GetSystemMenu(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetSystemMenu\n");
    ctx->rax = 0;
}
static void galvan_imp_0371_USER32_dll_IsWindowEnabled(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!IsWindowEnabled\n");
    ctx->rax = 0;
}
static void galvan_imp_0372_USER32_dll_EnableWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!EnableWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0373_USER32_dll_RegisterTouchWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!RegisterTouchWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0374_USER32_dll_SendInput(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SendInput\n");
    ctx->rax = 0;
}
static void galvan_imp_0375_USER32_dll_GetFocus(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetFocus\n");
    ctx->rax = 0;
}
static void galvan_imp_0376_USER32_dll_GetActiveWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetActiveWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0377_USER32_dll_AddClipboardFormatListener(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!AddClipboardFormatListener\n");
    ctx->rax = 0;
}
static void galvan_imp_0378_USER32_dll_GetClipboardData(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetClipboardData\n");
    ctx->rax = 0;
}
static void galvan_imp_0379_USER32_dll_IsZoomed(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!IsZoomed\n");
    ctx->rax = 0;
}
static void galvan_imp_0380_USER32_dll_SetWindowPlacement(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetWindowPlacement\n");
    ctx->rax = 0;
}
static void galvan_imp_0381_USER32_dll_FlashWindowEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!FlashWindowEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0382_USER32_dll_SetLayeredWindowAttributes(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetLayeredWindowAttributes\n");
    ctx->rax = 0;
}
static void galvan_imp_0383_USER32_dll_PrintWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!PrintWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0384_USER32_dll_IsWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!IsWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0385_USER32_dll_GetKeyboardLayout(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetKeyboardLayout\n");
    ctx->rax = 0;
}
static void galvan_imp_0386_USER32_dll_GetKeyboardLayoutList(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetKeyboardLayoutList\n");
    ctx->rax = 0;
}
static void galvan_imp_0387_USER32_dll_ActivateKeyboardLayout(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!ActivateKeyboardLayout\n");
    ctx->rax = 0;
}
static void galvan_imp_0388_USER32_dll_GetRawInputDeviceList(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetRawInputDeviceList\n");
    ctx->rax = 0;
}
static void galvan_imp_0389_USER32_dll_RegisterRawInputDevices(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!RegisterRawInputDevices\n");
    ctx->rax = 0;
}
static void galvan_imp_0390_USER32_dll_GetRawInputDeviceInfoA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetRawInputDeviceInfoA\n");
    ctx->rax = 0;
}
static void galvan_imp_0391_USER32_dll_GetRawInputData(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetRawInputData\n");
    ctx->rax = 0;
}
static void galvan_imp_0392_USER32_dll_GetWindowInfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetWindowInfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0393_USER32_dll_MonitorFromRect(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!MonitorFromRect\n");
    ctx->rax = 0;
}
static void galvan_imp_0394_USER32_dll_SystemParametersInfoW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SystemParametersInfoW\n");
    ctx->rax = 0;
}
static void galvan_imp_0395_USER32_dll_DrawIconEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!DrawIconEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0396_USER32_dll_LoadIconW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!LoadIconW\n");
    ctx->rax = 0;
}
static void galvan_imp_0397_USER32_dll_LoadCursorW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!LoadCursorW\n");
    ctx->rax = 0;
}
static void galvan_imp_0398_USER32_dll_CallNextHookEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!CallNextHookEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0399_USER32_dll_UnhookWindowsHookEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!UnhookWindowsHookEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0400_USER32_dll_SetWindowsHookExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetWindowsHookExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0401_USER32_dll_EnumChildWindows(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!EnumChildWindows\n");
    ctx->rax = 0;
}
static void galvan_imp_0402_USER32_dll_GetParent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetParent\n");
    ctx->rax = 0;
}
static void galvan_imp_0403_USER32_dll_PtInRect(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!PtInRect\n");
    ctx->rax = 0;
}
static void galvan_imp_0404_USER32_dll_GetSysColor(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetSysColor\n");
    ctx->rax = 0;
}
static void galvan_imp_0405_USER32_dll_ClipCursor(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!ClipCursor\n");
    ctx->rax = 0;
}
static void galvan_imp_0406_USER32_dll_WindowFromPoint(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!WindowFromPoint\n");
    ctx->rax = 0;
}
static void galvan_imp_0407_USER32_dll_MapWindowPoints(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!MapWindowPoints\n");
    ctx->rax = 0;
}
static void galvan_imp_0408_USER32_dll_ClientToScreen(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!ClientToScreen\n");
    ctx->rax = 0;
}
static void galvan_imp_0409_USER32_dll_GetClipCursor(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetClipCursor\n");
    ctx->rax = 0;
}
static void galvan_imp_0410_USER32_dll_GetCursorPos(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetCursorPos\n");
    ctx->rax = 0;
}
static void galvan_imp_0411_USER32_dll_ShowCursor(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!ShowCursor\n");
    ctx->rax = 0;
}
static void galvan_imp_0412_USER32_dll_MessageBoxW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!MessageBoxW\n");
    ctx->rax = 0;
}
static void galvan_imp_0413_USER32_dll_AdjustWindowRectEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!AdjustWindowRectEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0414_USER32_dll_GetWindowTextLengthW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetWindowTextLengthW\n");
    ctx->rax = 0;
}
static void galvan_imp_0415_USER32_dll_GetWindowTextW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetWindowTextW\n");
    ctx->rax = 0;
}
static void galvan_imp_0416_USER32_dll_RedrawWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!RedrawWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0417_USER32_dll_ReleaseDC(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!ReleaseDC\n");
    ctx->rax = 0;
}
static void galvan_imp_0418_USER32_dll_GetDCEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetDCEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0419_USER32_dll_GetDC(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetDC\n");
    ctx->rax = 0;
}
static void galvan_imp_0420_USER32_dll_UpdateWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!UpdateWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0421_USER32_dll_InsertMenuItemW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!InsertMenuItemW\n");
    ctx->rax = 0;
}
static void galvan_imp_0422_USER32_dll_TrackPopupMenu(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!TrackPopupMenu\n");
    ctx->rax = 0;
}
static void galvan_imp_0423_USER32_dll_CreatePopupMenu(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!CreatePopupMenu\n");
    ctx->rax = 0;
}
static void galvan_imp_0424_USER32_dll_MsgWaitForMultipleObjects(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!MsgWaitForMultipleObjects\n");
    ctx->rax = 0;
}
static void galvan_imp_0425_USER32_dll_ReleaseCapture(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!ReleaseCapture\n");
    ctx->rax = 0;
}
static void galvan_imp_0426_USER32_dll_SetCapture(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetCapture\n");
    ctx->rax = 0;
}
static void galvan_imp_0427_USER32_dll_GetCapture(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetCapture\n");
    ctx->rax = 0;
}
static void galvan_imp_0428_USER32_dll_CloseTouchInputHandle(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!CloseTouchInputHandle\n");
    ctx->rax = 0;
}
static void galvan_imp_0429_USER32_dll_GetTouchInputInfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetTouchInputInfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0430_USER32_dll_GetAsyncKeyState(GalvanCpuContext *ctx) {
    galvan_shim_GetAsyncKeyState(ctx);
}
static void galvan_imp_0431_USER32_dll_GetKeyState(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetKeyState\n");
    ctx->rax = 0;
}
static void galvan_imp_0432_USER32_dll_SetFocus(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetFocus\n");
    ctx->rax = 0;
}
static void galvan_imp_0433_USER32_dll_GetDlgItemTextW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetDlgItemTextW\n");
    ctx->rax = 0;
}
static void galvan_imp_0434_USER32_dll_IsIconic(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!IsIconic\n");
    ctx->rax = 0;
}
static void galvan_imp_0435_USER32_dll_GetWindowPlacement(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetWindowPlacement\n");
    ctx->rax = 0;
}
static void galvan_imp_0436_USER32_dll_MoveWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!MoveWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0437_USER32_dll_CreateWindowExW(GalvanCpuContext *ctx) {
    galvan_shim_CreateWindowExW(ctx);
}
static void galvan_imp_0438_USER32_dll_RegisterClassExW(GalvanCpuContext *ctx) {
    galvan_shim_RegisterClassExW(ctx);
}
static void galvan_imp_0439_USER32_dll_UnregisterClassW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!UnregisterClassW\n");
    ctx->rax = 0;
}
static void galvan_imp_0440_USER32_dll_RegisterClassW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!RegisterClassW\n");
    ctx->rax = 0;
}
static void galvan_imp_0441_USER32_dll_DefWindowProcW(GalvanCpuContext *ctx) {
    galvan_shim_DefWindowProcW(ctx);
}
static void galvan_imp_0442_USER32_dll_PostMessageW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!PostMessageW\n");
    ctx->rax = 0;
}
static void galvan_imp_0443_USER32_dll_GetMessageExtraInfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetMessageExtraInfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0444_USER32_dll_TrackMouseEvent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!TrackMouseEvent\n");
    ctx->rax = 0;
}
static void galvan_imp_0445_USER32_dll_DisableProcessWindowsGhosting(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!DisableProcessWindowsGhosting\n");
    ctx->rax = 0;
}
static void galvan_imp_0446_USER32_dll_MapVirtualKeyW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!MapVirtualKeyW\n");
    ctx->rax = 0;
}
static void galvan_imp_0447_USER32_dll_EnumDisplayMonitors(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!EnumDisplayMonitors\n");
    ctx->rax = 0;
}
static void galvan_imp_0448_USER32_dll_GetMonitorInfoW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetMonitorInfoW\n");
    ctx->rax = 0;
}
static void galvan_imp_0449_USER32_dll_MonitorFromWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!MonitorFromWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0450_USER32_dll_EnumDisplayDevicesW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!EnumDisplayDevicesW\n");
    ctx->rax = 0;
}
static void galvan_imp_0451_USER32_dll_EnumDisplaySettingsW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!EnumDisplaySettingsW\n");
    ctx->rax = 0;
}
static void galvan_imp_0452_USER32_dll_IsDialogMessageW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!IsDialogMessageW\n");
    ctx->rax = 0;
}
static void galvan_imp_0453_USER32_dll_GetWindowThreadProcessId(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetWindowThreadProcessId\n");
    ctx->rax = 0;
}
static void galvan_imp_0454_USER32_dll_GetTopWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetTopWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0455_USER32_dll_SetWindowLongPtrW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetWindowLongPtrW\n");
    ctx->rax = 0;
}
static void galvan_imp_0456_USER32_dll_GetWindowLongPtrW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetWindowLongPtrW\n");
    ctx->rax = 0;
}
static void galvan_imp_0457_USER32_dll_SetWindowLongW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetWindowLongW\n");
    ctx->rax = 0;
}
static void galvan_imp_0458_USER32_dll_GetWindowLongW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetWindowLongW\n");
    ctx->rax = 0;
}
static void galvan_imp_0459_USER32_dll_FillRect(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!FillRect\n");
    ctx->rax = 0;
}
static void galvan_imp_0460_USER32_dll_GetSysColorBrush(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!GetSysColorBrush\n");
    ctx->rax = 0;
}
static void galvan_imp_0461_USER32_dll_ScreenToClient(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!ScreenToClient\n");
    ctx->rax = 0;
}
static void galvan_imp_0462_USER32_dll_GetWindowRect(GalvanCpuContext *ctx) {
    galvan_shim_GetWindowRect(ctx);
}
static void galvan_imp_0463_USER32_dll_GetClientRect(GalvanCpuContext *ctx) {
    galvan_shim_GetClientRect(ctx);
}
static void galvan_imp_0464_USER32_dll_SetWindowTextW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetWindowTextW\n");
    ctx->rax = 0;
}
static void galvan_imp_0465_USER32_dll_InvalidateRect(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!InvalidateRect\n");
    ctx->rax = 0;
}
static void galvan_imp_0466_USER32_dll_EndPaint(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!EndPaint\n");
    ctx->rax = 0;
}
static void galvan_imp_0467_USER32_dll_BeginPaint(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!BeginPaint\n");
    ctx->rax = 0;
}
static void galvan_imp_0468_USER32_dll_AllowSetForegroundWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!AllowSetForegroundWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0469_USER32_dll_SetForegroundWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!SetForegroundWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0470_USER32_dll_DrawTextW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] USER32.dll!DrawTextW\n");
    ctx->rax = 0;
}
static void galvan_imp_0471_GDI32_dll_GetTextExtentPoint32W(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!GetTextExtentPoint32W\n");
    ctx->rax = 0;
}
static void galvan_imp_0472_GDI32_dll_DeleteDC(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!DeleteDC\n");
    ctx->rax = 0;
}
static void galvan_imp_0473_GDI32_dll_SelectObject(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!SelectObject\n");
    ctx->rax = 0;
}
static void galvan_imp_0474_GDI32_dll_SetBkMode(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!SetBkMode\n");
    ctx->rax = 0;
}
static void galvan_imp_0475_GDI32_dll_CombineRgn(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CombineRgn\n");
    ctx->rax = 0;
}
static void galvan_imp_0476_GDI32_dll_CreateFontIndirectW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CreateFontIndirectW\n");
    ctx->rax = 0;
}
static void galvan_imp_0477_GDI32_dll_CreateFontW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CreateFontW\n");
    ctx->rax = 0;
}
static void galvan_imp_0478_GDI32_dll_CreatePen(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CreatePen\n");
    ctx->rax = 0;
}
static void galvan_imp_0479_GDI32_dll_CreateRectRgn(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CreateRectRgn\n");
    ctx->rax = 0;
}
static void galvan_imp_0480_GDI32_dll_CreateSolidBrush(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CreateSolidBrush\n");
    ctx->rax = 0;
}
static void galvan_imp_0481_GDI32_dll_DeleteObject(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!DeleteObject\n");
    ctx->rax = 0;
}
static void galvan_imp_0482_GDI32_dll_GetDeviceCaps(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!GetDeviceCaps\n");
    ctx->rax = 0;
}
static void galvan_imp_0483_GDI32_dll_SetPixel(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!SetPixel\n");
    ctx->rax = 0;
}
static void galvan_imp_0484_GDI32_dll_SwapBuffers(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!SwapBuffers\n");
    ctx->rax = 0;
}
static void galvan_imp_0485_GDI32_dll_SetPixelFormat(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!SetPixelFormat\n");
    ctx->rax = 0;
}
static void galvan_imp_0486_GDI32_dll_ChoosePixelFormat(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!ChoosePixelFormat\n");
    ctx->rax = 0;
}
static void galvan_imp_0487_GDI32_dll_GetObjectW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!GetObjectW\n");
    ctx->rax = 0;
}
static void galvan_imp_0488_GDI32_dll_CreateDIBSection(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CreateDIBSection\n");
    ctx->rax = 0;
}
static void galvan_imp_0489_GDI32_dll_SetTextAlign(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!SetTextAlign\n");
    ctx->rax = 0;
}
static void galvan_imp_0490_GDI32_dll_PtInRegion(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!PtInRegion\n");
    ctx->rax = 0;
}
static void galvan_imp_0491_GDI32_dll_GetPixel(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!GetPixel\n");
    ctx->rax = 0;
}
static void galvan_imp_0492_GDI32_dll_GetDIBits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!GetDIBits\n");
    ctx->rax = 0;
}
static void galvan_imp_0493_GDI32_dll_CreateRoundRectRgn(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CreateRoundRectRgn\n");
    ctx->rax = 0;
}
static void galvan_imp_0494_GDI32_dll_CreateCompatibleBitmap(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CreateCompatibleBitmap\n");
    ctx->rax = 0;
}
static void galvan_imp_0495_GDI32_dll_CreateBitmap(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CreateBitmap\n");
    ctx->rax = 0;
}
static void galvan_imp_0496_GDI32_dll_Polygon(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!Polygon\n");
    ctx->rax = 0;
}
static void galvan_imp_0497_GDI32_dll_ExtTextOutW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!ExtTextOutW\n");
    ctx->rax = 0;
}
static void galvan_imp_0498_GDI32_dll_TextOutW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!TextOutW\n");
    ctx->rax = 0;
}
static void galvan_imp_0499_GDI32_dll_MoveToEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!MoveToEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0500_GDI32_dll_SetTextColor(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!SetTextColor\n");
    ctx->rax = 0;
}
static void galvan_imp_0501_GDI32_dll_SetBkColor(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!SetBkColor\n");
    ctx->rax = 0;
}
static void galvan_imp_0502_GDI32_dll_RoundRect(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!RoundRect\n");
    ctx->rax = 0;
}
static void galvan_imp_0503_GDI32_dll_Rectangle(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!Rectangle\n");
    ctx->rax = 0;
}
static void galvan_imp_0504_GDI32_dll_LineTo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!LineTo\n");
    ctx->rax = 0;
}
static void galvan_imp_0505_GDI32_dll_GetStockObject(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!GetStockObject\n");
    ctx->rax = 0;
}
static void galvan_imp_0506_GDI32_dll_CreateCompatibleDC(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] GDI32.dll!CreateCompatibleDC\n");
    ctx->rax = 0;
}
static void galvan_imp_0507_ADVAPI32_dll_RegQueryValueExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!RegQueryValueExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0508_ADVAPI32_dll_DeregisterEventSource(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!DeregisterEventSource\n");
    ctx->rax = 0;
}
static void galvan_imp_0509_ADVAPI32_dll_RegisterEventSourceW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!RegisterEventSourceW\n");
    ctx->rax = 0;
}
static void galvan_imp_0510_ADVAPI32_dll_ReportEventW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!ReportEventW\n");
    ctx->rax = 0;
}
static void galvan_imp_0511_ADVAPI32_dll_GetUserNameW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!GetUserNameW\n");
    ctx->rax = 0;
}
static void galvan_imp_0512_ADVAPI32_dll_RegCloseKey(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!RegCloseKey\n");
    ctx->rax = 0;
}
static void galvan_imp_0513_ADVAPI32_dll_RegCreateKeyExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!RegCreateKeyExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0514_ADVAPI32_dll_RegDeleteKeyW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!RegDeleteKeyW\n");
    ctx->rax = 0;
}
static void galvan_imp_0515_ADVAPI32_dll_RegDeleteValueW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!RegDeleteValueW\n");
    ctx->rax = 0;
}
static void galvan_imp_0516_ADVAPI32_dll_RegEnumKeyExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!RegEnumKeyExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0517_ADVAPI32_dll_RegEnumValueW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!RegEnumValueW\n");
    ctx->rax = 0;
}
static void galvan_imp_0518_ADVAPI32_dll_RegOpenKeyExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!RegOpenKeyExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0519_ADVAPI32_dll_CryptDestroyKey(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptDestroyKey\n");
    ctx->rax = 0;
}
static void galvan_imp_0520_ADVAPI32_dll_RegSetValueExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!RegSetValueExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0521_ADVAPI32_dll_OpenProcessToken(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!OpenProcessToken\n");
    ctx->rax = 0;
}
static void galvan_imp_0522_ADVAPI32_dll_AdjustTokenPrivileges(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!AdjustTokenPrivileges\n");
    ctx->rax = 0;
}
static void galvan_imp_0523_ADVAPI32_dll_LookupPrivilegeValueW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!LookupPrivilegeValueW\n");
    ctx->rax = 0;
}
static void galvan_imp_0524_ADVAPI32_dll_AllocateLocallyUniqueId(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!AllocateLocallyUniqueId\n");
    ctx->rax = 0;
}
static void galvan_imp_0525_ADVAPI32_dll_CryptSetHashParam(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptSetHashParam\n");
    ctx->rax = 0;
}
static void galvan_imp_0526_ADVAPI32_dll_CryptGetProvParam(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptGetProvParam\n");
    ctx->rax = 0;
}
static void galvan_imp_0527_ADVAPI32_dll_CryptReleaseContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptReleaseContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0528_ADVAPI32_dll_CryptGetUserKey(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptGetUserKey\n");
    ctx->rax = 0;
}
static void galvan_imp_0529_ADVAPI32_dll_CryptExportKey(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptExportKey\n");
    ctx->rax = 0;
}
static void galvan_imp_0530_ADVAPI32_dll_CryptDecrypt(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptDecrypt\n");
    ctx->rax = 0;
}
static void galvan_imp_0531_ADVAPI32_dll_CryptCreateHash(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptCreateHash\n");
    ctx->rax = 0;
}
static void galvan_imp_0532_ADVAPI32_dll_CryptDestroyHash(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptDestroyHash\n");
    ctx->rax = 0;
}
static void galvan_imp_0533_ADVAPI32_dll_CryptSignHashW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptSignHashW\n");
    ctx->rax = 0;
}
static void galvan_imp_0534_ADVAPI32_dll_CryptEnumProvidersW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptEnumProvidersW\n");
    ctx->rax = 0;
}
static void galvan_imp_0535_ADVAPI32_dll_CryptAcquireContextW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ADVAPI32.dll!CryptAcquireContextW\n");
    ctx->rax = 0;
}
static void galvan_imp_0536_SHELL32_dll_ShellExecuteExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SHELL32.dll!ShellExecuteExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0537_SHELL32_dll_CommandLineToArgvW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SHELL32.dll!CommandLineToArgvW\n");
    ctx->rax = 0;
}
static void galvan_imp_0538_SHELL32_dll_SHGetKnownFolderPath(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SHELL32.dll!SHGetKnownFolderPath\n");
    ctx->rax = 0;
}
static void galvan_imp_0539_SHELL32_dll_SHGetFolderPathW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SHELL32.dll!SHGetFolderPathW\n");
    ctx->rax = 0;
}
static void galvan_imp_0540_SHELL32_dll_ShellExecuteW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SHELL32.dll!ShellExecuteW\n");
    ctx->rax = 0;
}
static void galvan_imp_0541_ole32_dll_RevokeDragDrop(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!RevokeDragDrop\n");
    ctx->rax = 0;
}
static void galvan_imp_0542_ole32_dll_RegisterDragDrop(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!RegisterDragDrop\n");
    ctx->rax = 0;
}
static void galvan_imp_0543_ole32_dll_PropVariantCopy(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!PropVariantCopy\n");
    ctx->rax = 0;
}
static void galvan_imp_0544_ole32_dll_OleUninitialize(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!OleUninitialize\n");
    ctx->rax = 0;
}
static void galvan_imp_0545_ole32_dll_OleInitialize(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!OleInitialize\n");
    ctx->rax = 0;
}
static void galvan_imp_0546_ole32_dll_IIDFromString(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!IIDFromString\n");
    ctx->rax = 0;
}
static void galvan_imp_0547_ole32_dll_CoCreateGuid(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!CoCreateGuid\n");
    ctx->rax = 0;
}
static void galvan_imp_0548_ole32_dll_StringFromGUID2(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!StringFromGUID2\n");
    ctx->rax = 0;
}
static void galvan_imp_0549_ole32_dll_CoCreateInstance(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!CoCreateInstance\n");
    ctx->rax = 0;
}
static void galvan_imp_0550_ole32_dll_CoInitializeEx(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!CoInitializeEx\n");
    ctx->rax = 0;
}
static void galvan_imp_0551_ole32_dll_CoUninitialize(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!CoUninitialize\n");
    ctx->rax = 0;
}
static void galvan_imp_0552_ole32_dll_ReleaseStgMedium(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!ReleaseStgMedium\n");
    ctx->rax = 0;
}
static void galvan_imp_0553_ole32_dll_CoTaskMemFree(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!CoTaskMemFree\n");
    ctx->rax = 0;
}
static void galvan_imp_0554_ole32_dll_PropVariantClear(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!PropVariantClear\n");
    ctx->rax = 0;
}
static void galvan_imp_0555_ole32_dll_CoInitialize(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] ole32.dll!CoInitialize\n");
    ctx->rax = 0;
}
static void galvan_imp_0556_OLEAUT32_dll_ordinal_411(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OLEAUT32.dll!ordinal_411\n");
    ctx->rax = 0;
}
static void galvan_imp_0557_OLEAUT32_dll_ordinal_26(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OLEAUT32.dll!ordinal_26\n");
    ctx->rax = 0;
}
static void galvan_imp_0558_OLEAUT32_dll_ordinal_6(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OLEAUT32.dll!ordinal_6\n");
    ctx->rax = 0;
}
static void galvan_imp_0559_OLEAUT32_dll_ordinal_2(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OLEAUT32.dll!ordinal_2\n");
    ctx->rax = 0;
}
static void galvan_imp_0560_OLEAUT32_dll_ordinal_10(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OLEAUT32.dll!ordinal_10\n");
    ctx->rax = 0;
}
static void galvan_imp_0561_IPHLPAPI_DLL_IcmpCloseHandle(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IPHLPAPI.DLL!IcmpCloseHandle\n");
    ctx->rax = 0;
}
static void galvan_imp_0562_IPHLPAPI_DLL_IcmpSendEcho(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IPHLPAPI.DLL!IcmpSendEcho\n");
    ctx->rax = 0;
}
static void galvan_imp_0563_IPHLPAPI_DLL_IcmpCreateFile(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IPHLPAPI.DLL!IcmpCreateFile\n");
    ctx->rax = 0;
}
static void galvan_imp_0564_IPHLPAPI_DLL_GetAdaptersInfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IPHLPAPI.DLL!GetAdaptersInfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0565_IPHLPAPI_DLL_GetAdaptersAddresses(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IPHLPAPI.DLL!GetAdaptersAddresses\n");
    ctx->rax = 0;
}
static void galvan_imp_0566_SETUPAPI_dll_SetupDiGetClassDevsW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SETUPAPI.dll!SetupDiGetClassDevsW\n");
    ctx->rax = 0;
}
static void galvan_imp_0567_SETUPAPI_dll_CM_Get_Device_IDW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SETUPAPI.dll!CM_Get_Device_IDW\n");
    ctx->rax = 0;
}
static void galvan_imp_0568_SETUPAPI_dll_SetupDiEnumDeviceInfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SETUPAPI.dll!SetupDiEnumDeviceInfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0569_SETUPAPI_dll_SetupDiDestroyDeviceInfoList(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SETUPAPI.dll!SetupDiDestroyDeviceInfoList\n");
    ctx->rax = 0;
}
static void galvan_imp_0570_SETUPAPI_dll_SetupDiGetDevicePropertyW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SETUPAPI.dll!SetupDiGetDevicePropertyW\n");
    ctx->rax = 0;
}
static void galvan_imp_0571_SETUPAPI_dll_SetupDiOpenDevRegKey(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SETUPAPI.dll!SetupDiOpenDevRegKey\n");
    ctx->rax = 0;
}
static void galvan_imp_0572_SETUPAPI_dll_SetupDiGetClassDevsExW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] SETUPAPI.dll!SetupDiGetClassDevsExW\n");
    ctx->rax = 0;
}
static void galvan_imp_0573_api_ms_win_core_synch_l1_2_0_dll_WaitOnAddress(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-core-synch-l1-2-0.dll!WaitOnAddress\n");
    ctx->rax = 0;
}
static void galvan_imp_0574_api_ms_win_core_synch_l1_2_0_dll_WakeByAddressSingle(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-core-synch-l1-2-0.dll!WakeByAddressSingle\n");
    ctx->rax = 0;
}
static void galvan_imp_0575_dwmapi_dll_DwmIsCompositionEnabled(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] dwmapi.dll!DwmIsCompositionEnabled\n");
    ctx->rax = 0;
}
static void galvan_imp_0576_dwmapi_dll_DwmGetCompositionTimingInfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] dwmapi.dll!DwmGetCompositionTimingInfo\n");
    ctx->rax = 0;
}
static void galvan_imp_0577_dwmapi_dll_DwmFlush(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] dwmapi.dll!DwmFlush\n");
    ctx->rax = 0;
}
static void galvan_imp_0578_dwmapi_dll_DwmSetWindowAttribute(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] dwmapi.dll!DwmSetWindowAttribute\n");
    ctx->rax = 0;
}
static void galvan_imp_0579_IMM32_dll_ImmSetCompositionWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmSetCompositionWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0580_IMM32_dll_ImmNotifyIME(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmNotifyIME\n");
    ctx->rax = 0;
}
static void galvan_imp_0581_IMM32_dll_ImmGetCompositionStringW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmGetCompositionStringW\n");
    ctx->rax = 0;
}
static void galvan_imp_0582_IMM32_dll_ImmAssociateContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmAssociateContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0583_IMM32_dll_ImmSetCandidateWindow(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmSetCandidateWindow\n");
    ctx->rax = 0;
}
static void galvan_imp_0584_IMM32_dll_ImmGetContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmGetContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0585_IMM32_dll_ImmDestroyContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmDestroyContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0586_IMM32_dll_ImmCreateContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmCreateContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0587_IMM32_dll_ImmGetProperty(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmGetProperty\n");
    ctx->rax = 0;
}
static void galvan_imp_0588_IMM32_dll_ImmGetIMEFileNameW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmGetIMEFileNameW\n");
    ctx->rax = 0;
}
static void galvan_imp_0589_IMM32_dll_ImmReleaseContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmReleaseContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0590_IMM32_dll_ImmGetDescriptionW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] IMM32.dll!ImmGetDescriptionW\n");
    ctx->rax = 0;
}
static void galvan_imp_0591_UIAutomationCore_DLL_UiaHostProviderFromHwnd(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] UIAutomationCore.DLL!UiaHostProviderFromHwnd\n");
    ctx->rax = 0;
}
static void galvan_imp_0592_UIAutomationCore_DLL_UiaReturnRawElementProvider(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] UIAutomationCore.DLL!UiaReturnRawElementProvider\n");
    ctx->rax = 0;
}
static void galvan_imp_0593_UIAutomationCore_DLL_UiaRaiseAutomationEvent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] UIAutomationCore.DLL!UiaRaiseAutomationEvent\n");
    ctx->rax = 0;
}
static void galvan_imp_0594_UIAutomationCore_DLL_UiaClientsAreListening(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] UIAutomationCore.DLL!UiaClientsAreListening\n");
    ctx->rax = 0;
}
static void galvan_imp_0595_UIAutomationCore_DLL_UiaRaiseAutomationPropertyChangedEvent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] UIAutomationCore.DLL!UiaRaiseAutomationPropertyChangedEvent\n");
    ctx->rax = 0;
}
static void galvan_imp_0596_CRYPT32_dll_CertOpenSystemStoreA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertOpenSystemStoreA\n");
    ctx->rax = 0;
}
static void galvan_imp_0597_CRYPT32_dll_CertGetIntendedKeyUsage(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertGetIntendedKeyUsage\n");
    ctx->rax = 0;
}
static void galvan_imp_0598_CRYPT32_dll_CertGetEnhancedKeyUsage(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertGetEnhancedKeyUsage\n");
    ctx->rax = 0;
}
static void galvan_imp_0599_CRYPT32_dll_CertGetCertificateContextProperty(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertGetCertificateContextProperty\n");
    ctx->rax = 0;
}
static void galvan_imp_0600_CRYPT32_dll_CertFreeCertificateContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertFreeCertificateContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0601_CRYPT32_dll_CertDuplicateCertificateContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertDuplicateCertificateContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0602_CRYPT32_dll_CertFindCertificateInStore(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertFindCertificateInStore\n");
    ctx->rax = 0;
}
static void galvan_imp_0603_CRYPT32_dll_CertOpenStore(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertOpenStore\n");
    ctx->rax = 0;
}
static void galvan_imp_0604_CRYPT32_dll_CertGetNameStringW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertGetNameStringW\n");
    ctx->rax = 0;
}
static void galvan_imp_0605_CRYPT32_dll_CertEnumCertificatesInStore(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertEnumCertificatesInStore\n");
    ctx->rax = 0;
}
static void galvan_imp_0606_CRYPT32_dll_CertCloseStore(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertCloseStore\n");
    ctx->rax = 0;
}
static void galvan_imp_0607_CRYPT32_dll_CertOpenSystemStoreW(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] CRYPT32.dll!CertOpenSystemStoreW\n");
    ctx->rax = 0;
}
static void galvan_imp_0608_WINHTTP_dll_WinHttpGetIEProxyConfigForCurrentUser(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WINHTTP.dll!WinHttpGetIEProxyConfigForCurrentUser\n");
    ctx->rax = 0;
}
static void galvan_imp_0609_WINHTTP_dll_WinHttpGetDefaultProxyConfiguration(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] WINHTTP.dll!WinHttpGetDefaultProxyConfiguration\n");
    ctx->rax = 0;
}
static void galvan_imp_0610_OPENGL32_dll_wglGetCurrentDC(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OPENGL32.dll!wglGetCurrentDC\n");
    ctx->rax = 0;
}
static void galvan_imp_0611_OPENGL32_dll_wglDeleteContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OPENGL32.dll!wglDeleteContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0612_OPENGL32_dll_wglGetCurrentContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OPENGL32.dll!wglGetCurrentContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0613_OPENGL32_dll_wglMakeCurrent(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OPENGL32.dll!wglMakeCurrent\n");
    ctx->rax = 0;
}
static void galvan_imp_0614_OPENGL32_dll_wglCreateContext(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OPENGL32.dll!wglCreateContext\n");
    ctx->rax = 0;
}
static void galvan_imp_0615_OPENGL32_dll_wglGetProcAddress(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] OPENGL32.dll!wglGetProcAddress\n");
    ctx->rax = 0;
}
static void galvan_imp_0616_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0617_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAG@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0618_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAF@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0619_MSVCP140_dll___Ipfx___basic_istream_DU__char_traits_D(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Ipfx@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAA_N_N@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0620_MSVCP140_dll__snextc___basic_streambuf_DU__char_trait(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?snextc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0621_MSVCP140_dll__sgetc___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?sgetc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0622_MSVCP140_dll__getloc_ios_base_std__QEBA_AVlocale_2_XZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?getloc@ios_base@std@@QEBA?AVlocale@2@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0623_MSVCP140_dll___Getcat___ctype_D_std__SA_KPEAPEBVfacet(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Getcat@?$ctype@D@std@@SA_KPEAPEBVfacet@locale@2@PEBV42@@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0624_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@F@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0625_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0626_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@G@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0627_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@PEBX@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0628_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@N@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0629_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_K@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0630_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@K@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0631_MSVCP140_dll___1__basic_iostream_DU__char_traits_D_st(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??1?$basic_iostream@DU?$char_traits@D@std@@@std@@UEAA@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0632_MSVCP140_dll___0__basic_iostream_DU__char_traits_D_st(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??0?$basic_iostream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0633_MSVCP140_dll__tellg___basic_istream_DU__char_traits_D(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?tellg@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAA?AV?$fpos@U_Mbstatet@@@2@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0634_MSVCP140_dll___1__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??1?$basic_istream@DU?$char_traits@D@std@@@std@@UEAA@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0635_MSVCP140_dll___0__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??0?$basic_istream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@_N@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0636_MSVCP140_dll__seekp___basic_ostream_DU__char_traits_D(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?seekp@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@V?$fpos@U_Mbstatet@@@2@@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0637_MSVCP140_dll___Fiopen_std__YAPEAU_iobuf__PEB_WHH_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Fiopen@std@@YAPEAU_iobuf@@PEB_WHH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0638_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0639_MSVCP140_dll__read___basic_istream_DU__char_traits_D_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?read@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEAD_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0640_MSVCP140_dll__write___basic_ostream_DU__char_traits_D(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?write@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEBD_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0641_MSVCP140_dll__Mtx_destroy_in_situ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Mtx_destroy_in_situ\n");
    ctx->rax = 0;
}
static void galvan_imp_0642_MSVCP140_dll__Mtx_init_in_situ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Mtx_init_in_situ\n");
    ctx->rax = 0;
}
static void galvan_imp_0643_MSVCP140_dll___Xbad_function_call_std__YAXXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Xbad_function_call@std@@YAXXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0644_MSVCP140_dll__cerr_std__3V__basic_ostream_DU__char_tr(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?cerr@std@@3V?$basic_ostream@DU?$char_traits@D@std@@@1@A\n");
    ctx->rax = 0;
}
static void galvan_imp_0645_MSVCP140_dll___Lock___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Lock@?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAAXXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0646_MSVCP140_dll___Unlock___basic_streambuf_DU__char_trai(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Unlock@?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAAXXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0647_MSVCP140_dll__uflow___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?uflow@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0648_MSVCP140_dll__setbuf___basic_streambuf_DU__char_trait(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?setbuf@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAPEAV12@PEAD_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0649_MSVCP140_dll__sync___basic_streambuf_DU__char_traits_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?sync@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0650_MSVCP140_dll__imbue___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?imbue@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAXAEBVlocale@2@@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0651_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@I@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0652_MSVCP140_dll__fill___basic_ios_DU__char_traits_D_std_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?fill@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBADXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0653_MSVCP140_dll__rdbuf___basic_ios_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?rdbuf@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBAPEAV?$basic_streambuf@DU?$char_traits@D@std@@@2@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0654_MSVCP140_dll__tie___basic_ios_DU__char_traits_D_std__(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?tie@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBAPEAV?$basic_ostream@DU?$char_traits@D@std@@@2@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0655_MSVCP140_dll__setp___basic_streambuf_DU__char_traits_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?setp@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXPEAD00@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0656_MSVCP140_dll__setp___basic_streambuf_DU__char_traits_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?setp@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXPEAD0@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0657_MSVCP140_dll__epptr___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?epptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0658_MSVCP140_dll__setg___basic_streambuf_DU__char_traits_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?setg@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXPEAD00@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0659_MSVCP140_dll__gbump___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?gbump@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0660_MSVCP140_dll__egptr___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?egptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0661_MSVCP140_dll__pptr___basic_streambuf_DU__char_traits_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?pptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0662_MSVCP140_dll__pbase___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?pbase@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0663_MSVCP140_dll__gptr___basic_streambuf_DU__char_traits_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?gptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0664_MSVCP140_dll__eback___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?eback@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0665_MSVCP140_dll__width_ios_base_std__QEAA_J_J_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?width@ios_base@std@@QEAA_J_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0666_MSVCP140_dll__width_ios_base_std__QEBA_JXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?width@ios_base@std@@QEBA_JXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0667_MSVCP140_dll__flags_ios_base_std__QEBAHXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?flags@ios_base@std@@QEBAHXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0668_MSVCP140_dll__good_ios_base_std__QEBA_NXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?good@ios_base@std@@QEBA_NXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0669_MSVCP140_dll__uncaught_exceptions_std__YAHXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?uncaught_exceptions@std@@YAHXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0670_MSVCP140_dll__id___codecvt_DDU_Mbstatet___std__2V0loc(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?id@?$codecvt@DDU_Mbstatet@@@std@@2V0locale@2@A\n");
    ctx->rax = 0;
}
static void galvan_imp_0671_MSVCP140_dll__showmanyc___basic_streambuf_DU__char_tr(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?showmanyc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA_JXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0672_MSVCP140_dll___Fiopen_std__YAPEAU_iobuf__PEBDHH_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Fiopen@std@@YAPEAU_iobuf@@PEBDHH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0673_MSVCP140_dll__flush___basic_ostream_DU__char_traits_D(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?flush@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0674_MSVCP140_dll__put___basic_ostream_DU__char_traits_D_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?put@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@D@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0675_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@M@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0676_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@H@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0677_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAV01@AEAV01@@Z@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0678_MSVCP140_dll___Osfx___basic_ostream_DU__char_traits_D(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Osfx@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAXXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0679_MSVCP140_dll___1__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??1?$basic_ostream@DU?$char_traits@D@std@@@std@@UEAA@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0680_MSVCP140_dll___0__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??0?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@_N@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0681_MSVCP140_dll___0__basic_ios_DU__char_traits_D_std___s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??0?$basic_ios@DU?$char_traits@D@std@@@std@@IEAA@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0682_MSVCP140_dll__widen___basic_ios_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?widen@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBADD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0683_MSVCP140_dll__setstate___basic_ios_DU__char_traits_D_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?setstate@?$basic_ios@DU?$char_traits@D@std@@@std@@QEAAXH_N@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0684_MSVCP140_dll__clear___basic_ios_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?clear@?$basic_ios@DU?$char_traits@D@std@@@std@@QEAAXH_N@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0685_MSVCP140_dll___1__basic_ios_DU__char_traits_D_std___s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??1?$basic_ios@DU?$char_traits@D@std@@@std@@UEAA@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0686_MSVCP140_dll__xsputn___basic_streambuf_DU__char_trait(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?xsputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA_JPEBD_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0687_MSVCP140_dll__xsgetn___basic_streambuf_DU__char_trait(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?xsgetn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA_JPEAD_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0688_MSVCP140_dll___Init___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Init@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0689_MSVCP140_dll___Pninc___basic_streambuf_DU__char_trait(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Pninc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAPEADXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0690_MSVCP140_dll___Gninc___basic_streambuf_DU__char_trait(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Gninc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAPEADXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0691_MSVCP140_dll__sputn___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?sputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAA_JPEBD_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0692_MSVCP140_dll__sputc___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?sputc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0693_MSVCP140_dll__getloc___basic_streambuf_DU__char_trait(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?getloc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEBA?AVlocale@2@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0694_MSVCP140_dll___1__basic_streambuf_DU__char_traits_D_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??1?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAA@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0695_MSVCP140_dll___0__basic_streambuf_DU__char_traits_D_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??0?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAA@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0696_MSVCP140_dll___Getcat___codecvt_DDU_Mbstatet___std__S(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Getcat@?$codecvt@DDU_Mbstatet@@@std@@SA_KPEAPEBVfacet@locale@2@PEBV42@@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0697_MSVCP140_dll__unshift___codecvt_DDU_Mbstatet___std__Q(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?unshift@?$codecvt@DDU_Mbstatet@@@std@@QEBAHAEAU_Mbstatet@@PEAD1AEAPEAD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0698_MSVCP140_dll__out___codecvt_DDU_Mbstatet___std__QEBAH(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?out@?$codecvt@DDU_Mbstatet@@@std@@QEBAHAEAU_Mbstatet@@PEBD1AEAPEBDPEAD3AEAPEAD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0699_MSVCP140_dll__in___codecvt_DDU_Mbstatet___std__QEBAHA(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?in@?$codecvt@DDU_Mbstatet@@@std@@QEBAHAEAU_Mbstatet@@PEBD1AEAPEBDPEAD3AEAPEAD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0700_MSVCP140_dll__always_noconv_codecvt_base_std__QEBA_NX(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?always_noconv@codecvt_base@std@@QEBA_NXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0701_MSVCP140_dll___Getgloballocale_locale_std__CAPEAV_Loc(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Getgloballocale@locale@std@@CAPEAV_Locimp@12@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0702_MSVCP140_dll___Bid_locale_std__QEAA_KXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??Bid@locale@std@@QEAA_KXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0703_MSVCP140_dll___Xout_of_range_std__YAXPEBD_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Xout_of_range@std@@YAXPEBD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0704_MSVCP140_dll___1_Lockit_std__QEAA_XZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??1_Lockit@std@@QEAA@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0705_MSVCP140_dll___0_Lockit_std__QEAA_H_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??0_Lockit@std@@QEAA@H@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0706_MSVCP140_dll___Raise_handler_std__3P6AXAEBVexception_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Raise_handler@std@@3P6AXAEBVexception@stdext@@@ZEA\n");
    ctx->rax = 0;
}
static void galvan_imp_0707_MSVCP140_dll__peek___basic_istream_DU__char_traits_D_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?peek@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAHXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0708_MSVCP140_dll____D__basic_istream_DU__char_traits_D_st(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??_D?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAXXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0709_MSVCP140_dll__seekpos___basic_streambuf_DU__char_trai(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?seekpos@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA?AV?$fpos@U_Mbstatet@@@2@V32@H@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0710_MSVCP140_dll__seekoff___basic_streambuf_DU__char_trai(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?seekoff@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA?AV?$fpos@U_Mbstatet@@@2@_JHH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0711_MSVCP140_dll__pbackfail___basic_streambuf_DU__char_tr(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?pbackfail@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0712_MSVCP140_dll__overflow___basic_streambuf_DU__char_tra(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?overflow@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0713_MSVCP140_dll__id___ctype_D_std__2V0locale_2_A(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?id@?$ctype@D@std@@2V0locale@2@A\n");
    ctx->rax = 0;
}
static void galvan_imp_0714_MSVCP140_dll____D__basic_ostream_DU__char_traits_D_st(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??_D?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAXXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0715_MSVCP140_dll__underflow___basic_streambuf_DU__char_tr(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?underflow@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0716_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAM@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0717_MSVCP140_dll__Cnd_init_in_situ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Cnd_init_in_situ\n");
    ctx->rax = 0;
}
static void galvan_imp_0718_MSVCP140_dll__Cnd_destroy_in_situ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Cnd_destroy_in_situ\n");
    ctx->rax = 0;
}
static void galvan_imp_0719_MSVCP140_dll__Thrd_join(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Thrd_join\n");
    ctx->rax = 0;
}
static void galvan_imp_0720_MSVCP140_dll__Thrd_id(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Thrd_id\n");
    ctx->rax = 0;
}
static void galvan_imp_0721_MSVCP140_dll__Cnd_do_broadcast_at_thread_exit(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Cnd_do_broadcast_at_thread_exit\n");
    ctx->rax = 0;
}
static void galvan_imp_0722_MSVCP140_dll___Init___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Init@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXPEAPEAD0PEAH001@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0723_MSVCP140_dll__Cnd_broadcast(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Cnd_broadcast\n");
    ctx->rax = 0;
}
static void galvan_imp_0724_MSVCP140_dll___Throw_C_error_std__YAXH_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Throw_C_error@std@@YAXH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0725_MSVCP140_dll___Syserror_map_std__YAPEBDH_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Syserror_map@std@@YAPEBDH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0726_MSVCP140_dll___7ios_base_std__QEBA_NXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??7ios_base@std@@QEBA_NXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0727_MSVCP140_dll__tellp___basic_ostream_DU__char_traits_D(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?tellp@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAA?AV?$fpos@U_Mbstatet@@@2@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0728_MSVCP140_dll__seekg___basic_istream_DU__char_traits_D(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?seekg@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@V?$fpos@U_Mbstatet@@@2@@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0729_MSVCP140_dll___Init_locale_std__CAPEAV_Locimp_12__N_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Init@locale@std@@CAPEAV_Locimp@12@_N@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0730_MSVCP140_dll__swap___basic_iostream_DU__char_traits_D(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?swap@?$basic_iostream@DU?$char_traits@D@std@@@std@@IEAAXAEAV12@@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0731_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_N@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0732_MSVCP140_dll__setf_ios_base_std__QEAAHHH_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?setf@ios_base@std@@QEAAHHH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0733_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAVios_base@1@AEAV21@@Z@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0734_MSVCP140_dll__eof_ios_base_std__QEBA_NXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?eof@ios_base@std@@QEBA_NXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0735_MSVCP140_dll__unsetf_ios_base_std__QEAAXH_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?unsetf@ios_base@std@@QEAAXH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0736_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAV01@AEAV01@@Z@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0737_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAVios_base@1@AEAV21@@Z@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0738_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEA_K@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0739_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAN@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0740_MSVCP140_dll___Xlength_error_std__YAXPEBD_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Xlength_error@std@@YAXPEBD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0741_MSVCP140_dll___Xbad_alloc_std__YAXXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Xbad_alloc@std@@YAXXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0742_MSVCP140_dll__Thrd_yield(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Thrd_yield\n");
    ctx->rax = 0;
}
static void galvan_imp_0743_MSVCP140_dll___Incref_facet_locale_std__UEAAXXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Incref@facet@locale@std@@UEAAXXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0744_MSVCP140_dll__precision_ios_base_std__QEAA_J_J_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?precision@ios_base@std@@QEAA_J_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0745_MSVCP140_dll__Strcoll(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Strcoll\n");
    ctx->rax = 0;
}
static void galvan_imp_0746_MSVCP140_dll__Strxfrm(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Strxfrm\n");
    ctx->rax = 0;
}
static void galvan_imp_0747_MSVCP140_dll___0_Locinfo_std__QEAA_PEBD_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??0_Locinfo@std@@QEAA@PEBD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0748_MSVCP140_dll___1_Locinfo_std__QEAA_XZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??1_Locinfo@std@@QEAA@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0749_MSVCP140_dll___Getcoll__Locinfo_std__QEBA_AU_Collvec_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Getcoll@_Locinfo@std@@QEBA?AU_Collvec@@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0750_MSVCP140_dll__c_str____Yarn_D_std__QEBAPEBDXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?c_str@?$_Yarn@D@std@@QEBAPEBDXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0751_MSVCP140_dll___0facet_locale_std__IEAA__K_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??0facet@locale@std@@IEAA@_K@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0752_MSVCP140_dll___1facet_locale_std__MEAA_XZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??1facet@locale@std@@MEAA@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0753_MSVCP140_dll__tolower___ctype_D_std__QEBADD_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?tolower@?$ctype@D@std@@QEBADD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0754_MSVCP140_dll__tolower___ctype_D_std__QEBAPEBDPEADPEBD(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?tolower@?$ctype@D@std@@QEBAPEBDPEADPEBD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0755_MSVCP140_dll___Bios_base_std__QEBA_NXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??Bios_base@std@@QEBA_NXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0756_MSVCP140_dll__fail_ios_base_std__QEBA_NXZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?fail@ios_base@std@@QEBA_NXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0757_MSVCP140_dll___Throw_Cpp_error_std__YAXH_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Throw_Cpp_error@std@@YAXH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0758_MSVCP140_dll__Cnd_wait(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Cnd_wait\n");
    ctx->rax = 0;
}
static void galvan_imp_0759_MSVCP140_dll__Mtx_unlock(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Mtx_unlock\n");
    ctx->rax = 0;
}
static void galvan_imp_0760_MSVCP140_dll__Mtx_lock(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Mtx_lock\n");
    ctx->rax = 0;
}
static void galvan_imp_0761_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAI@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0762_MSVCP140_dll__putback___basic_istream_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?putback@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@D@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0763_MSVCP140_dll__swap___basic_streambuf_DU__char_traits_(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?swap@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXAEAV12@@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0764_MSVCP140_dll__sbumpc___basic_streambuf_DU__char_trait(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?sbumpc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0765_MSVCP140_dll___Xregex_error_std__YAXW4error_type_rege(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Xregex_error@std@@YAXW4error_type@regex_constants@1@@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0766_MSVCP140_dll__id___collate_D_std__2V0locale_2_A(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?id@?$collate@D@std@@2V0locale@2@A\n");
    ctx->rax = 0;
}
static void galvan_imp_0767_MSVCP140_dll___Xinvalid_argument_std__YAXPEBD_Z(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Xinvalid_argument@std@@YAXPEBD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0768_MSVCP140_dll__classic_locale_std__SAAEBV12_XZ(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?classic@locale@std@@SAAEBV12@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0769_MSVCP140_dll__imbue___basic_ios_DU__char_traits_D_std(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?imbue@?$basic_ios@DU?$char_traits@D@std@@@std@@QEAA?AVlocale@2@AEBV32@@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0770_MSVCP140_dll__get___basic_istream_DU__char_traits_D_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?get@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@AEAD@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0771_MSVCP140_dll__getline___basic_istream_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?getline@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEAD_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0772_MSVCP140_dll__setprecision_std__YA_AU___Smanip__J_1__(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?setprecision@std@@YA?AU?$_Smanip@_J@1@_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0773_MSVCP140_dll__seekg___basic_istream_DU__char_traits_D(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?seekg@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@_JH@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0774_MSVCP140_dll__Lock_shared_ptr_spin_lock(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Lock_shared_ptr_spin_lock\n");
    ctx->rax = 0;
}
static void galvan_imp_0775_MSVCP140_dll__Unlock_shared_ptr_spin_lock(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!_Unlock_shared_ptr_spin_lock\n");
    ctx->rax = 0;
}
static void galvan_imp_0776_MSVCP140_dll__get___basic_istream_DU__char_traits_D_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?get@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAHXZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0777_MSVCP140_dll__sgetn___basic_streambuf_DU__char_traits(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?sgetn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAA_JPEAD_J@Z\n");
    ctx->rax = 0;
}
static void galvan_imp_0778_MSVCP140_dll___Decref_facet_locale_std__UEAAPEAV_Face(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] MSVCP140.dll!?_Decref@facet@locale@std@@UEAAPEAV_Facet_base@3@XZ\n");
    ctx->rax = 0;
}
static void galvan_imp_0779_bcrypt_dll_BCryptGenRandom(GalvanCpuContext *ctx) {
    uint8_t *b=(uint8_t*)(uintptr_t)ctx->rdx; size_t n=(size_t)ctx->r8; FILE *f=fopen("/dev/urandom","rb"); if(f&&b&&n){(void)fread(b,1,n,f);fclose(f);} ctx->rax=0;
}
static void galvan_imp_0780_UxTheme_dll_SetWindowTheme(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] UxTheme.dll!SetWindowTheme\n");
    ctx->rax = 0;
}
static void galvan_imp_0781_VCRUNTIME140_dll_strrchr(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)strrchr((const char *)(uintptr_t)ctx->rcx, (int)ctx->rdx);
}
static void galvan_imp_0782_VCRUNTIME140_dll_wcschr(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!wcschr\n");
    ctx->rax = 0;
}
static void galvan_imp_0783_VCRUNTIME140_dll_memcmp(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(int64_t)memcmp((const void *)(uintptr_t)ctx->rcx, (const void *)(uintptr_t)ctx->rdx, (size_t)ctx->r8);
}
static void galvan_imp_0784_VCRUNTIME140_dll_wcsrchr(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!wcsrchr\n");
    ctx->rax = 0;
}
static void galvan_imp_0785_VCRUNTIME140_dll__set_purecall_handler(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!_set_purecall_handler\n");
    ctx->rax = 0;
}
static void galvan_imp_0786_VCRUNTIME140_dll___C_specific_handler(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__C_specific_handler\n");
    ctx->rax = 0;
}
static void galvan_imp_0787_VCRUNTIME140_dll_memchr(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)memchr((const void *)(uintptr_t)ctx->rcx, (int)ctx->rdx, (size_t)ctx->r8);
}
static void galvan_imp_0788_VCRUNTIME140_dll___std_terminate(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__std_terminate\n");
    ctx->rax = 0;
}
static void galvan_imp_0789_VCRUNTIME140_dll___std_exception_copy(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__std_exception_copy\n");
    ctx->rax = 0;
}
static void galvan_imp_0790_VCRUNTIME140_dll___std_exception_destroy(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__std_exception_destroy\n");
    ctx->rax = 0;
}
static void galvan_imp_0791_VCRUNTIME140_dll_longjmp(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!longjmp\n");
    ctx->rax = 0;
}
static void galvan_imp_0792_VCRUNTIME140_dll__CxxThrowException(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!_CxxThrowException\n");
    ctx->rax = 0;
}
static void galvan_imp_0793_VCRUNTIME140_dll_wcsstr(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!wcsstr\n");
    ctx->rax = 0;
}
static void galvan_imp_0794_VCRUNTIME140_dll___RTDynamicCast(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__RTDynamicCast\n");
    ctx->rax = 0;
}
static void galvan_imp_0795_VCRUNTIME140_dll___CxxFrameHandler3(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__CxxFrameHandler3\n");
    ctx->rax = 0;
}
static void galvan_imp_0796_VCRUNTIME140_dll___RTtypeid(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__RTtypeid\n");
    ctx->rax = 0;
}
static void galvan_imp_0797_VCRUNTIME140_dll___std_type_info_name(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__std_type_info_name\n");
    ctx->rax = 0;
}
static void galvan_imp_0798_VCRUNTIME140_dll___intrinsic_setjmp(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__intrinsic_setjmp\n");
    ctx->rax = 0;
}
static void galvan_imp_0799_VCRUNTIME140_dll___current_exception(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__current_exception\n");
    ctx->rax = 0;
}
static void galvan_imp_0800_VCRUNTIME140_dll_strstr(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)strstr((const char *)(uintptr_t)ctx->rcx, (const char *)(uintptr_t)ctx->rdx);
}
static void galvan_imp_0801_VCRUNTIME140_dll__purecall(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!_purecall\n");
    ctx->rax = 0;
}
static void galvan_imp_0802_VCRUNTIME140_dll_memset(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)memset((void *)(uintptr_t)ctx->rcx, (int)ctx->rdx, (size_t)ctx->r8);
}
static void galvan_imp_0803_VCRUNTIME140_dll_memmove(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)memmove((void *)(uintptr_t)ctx->rcx, (const void *)(uintptr_t)ctx->rdx, (size_t)ctx->r8);
}
static void galvan_imp_0804_VCRUNTIME140_dll_memcpy(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)memcpy((void *)(uintptr_t)ctx->rcx, (const void *)(uintptr_t)ctx->rdx, (size_t)ctx->r8);
}
static void galvan_imp_0805_VCRUNTIME140_dll___current_exception_context(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__current_exception_context\n");
    ctx->rax = 0;
}
static void galvan_imp_0806_VCRUNTIME140_dll_strchr(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)strchr((const char *)(uintptr_t)ctx->rcx, (int)ctx->rdx);
}
static void galvan_imp_0807_VCRUNTIME140_dll___std_type_info_compare(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140.dll!__std_type_info_compare\n");
    ctx->rax = 0;
}
static void galvan_imp_0808_VCRUNTIME140_1_dll___CxxFrameHandler4(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] VCRUNTIME140_1.dll!__CxxFrameHandler4\n");
    ctx->rax = 0;
}
static void galvan_imp_0809_api_ms_win_crt_heap_l1_1_0_dll_free(GalvanCpuContext *ctx) {
    free((void *)(uintptr_t)ctx->rcx); ctx->rax = 0;
}
static void galvan_imp_0810_api_ms_win_crt_heap_l1_1_0_dll_realloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)realloc((void *)(uintptr_t)ctx->rcx, (size_t)ctx->rdx);
}
static void galvan_imp_0811_api_ms_win_crt_heap_l1_1_0_dll_malloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)malloc((size_t)ctx->rcx);
}
static void galvan_imp_0812_api_ms_win_crt_heap_l1_1_0_dll__get_heap_handle(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-heap-l1-1-0.dll!_get_heap_handle\n");
    ctx->rax = 0;
}
static void galvan_imp_0813_api_ms_win_crt_heap_l1_1_0_dll__aligned_realloc(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-heap-l1-1-0.dll!_aligned_realloc\n");
    ctx->rax = 0;
}
static void galvan_imp_0814_api_ms_win_crt_heap_l1_1_0_dll_calloc(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)calloc((size_t)ctx->rcx, (size_t)ctx->rdx);
}
static void galvan_imp_0815_api_ms_win_crt_heap_l1_1_0_dll__set_new_mode(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-heap-l1-1-0.dll!_set_new_mode\n");
    ctx->rax = 0;
}
static void galvan_imp_0816_api_ms_win_crt_heap_l1_1_0_dll__aligned_malloc(GalvanCpuContext *ctx) {
    void *p = NULL; size_t a = (size_t)ctx->rdx < sizeof(void*) ? sizeof(void*) : (size_t)ctx->rdx; if (posix_memalign(&p, a, (size_t)ctx->rcx) != 0) p = NULL; ctx->rax = (uint64_t)(uintptr_t)p;
}
static void galvan_imp_0817_api_ms_win_crt_heap_l1_1_0_dll__aligned_free(GalvanCpuContext *ctx) {
    free((void *)(uintptr_t)ctx->rcx); ctx->rax = 0;
}
static void galvan_imp_0818_api_ms_win_crt_heap_l1_1_0_dll__heapchk(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-heap-l1-1-0.dll!_heapchk\n");
    ctx->rax = 0;
}
static void galvan_imp_0819_api_ms_win_crt_convert_l1_1_0_dll_strtoll(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!strtoll\n");
    ctx->rax = 0;
}
static void galvan_imp_0820_api_ms_win_crt_convert_l1_1_0_dll__strtoui64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!_strtoui64\n");
    ctx->rax = 0;
}
static void galvan_imp_0821_api_ms_win_crt_convert_l1_1_0_dll__strtoi64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!_strtoi64\n");
    ctx->rax = 0;
}
static void galvan_imp_0822_api_ms_win_crt_convert_l1_1_0_dll__wcstoui64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!_wcstoui64\n");
    ctx->rax = 0;
}
static void galvan_imp_0823_api_ms_win_crt_convert_l1_1_0_dll__wtoi64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!_wtoi64\n");
    ctx->rax = 0;
}
static void galvan_imp_0824_api_ms_win_crt_convert_l1_1_0_dll_wcstod(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!wcstod\n");
    ctx->rax = 0;
}
static void galvan_imp_0825_api_ms_win_crt_convert_l1_1_0_dll_strtoul(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!strtoul\n");
    ctx->rax = 0;
}
static void galvan_imp_0826_api_ms_win_crt_convert_l1_1_0_dll__wtoi(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!_wtoi\n");
    ctx->rax = 0;
}
static void galvan_imp_0827_api_ms_win_crt_convert_l1_1_0_dll_strtod(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!strtod\n");
    ctx->rax = 0;
}
static void galvan_imp_0828_api_ms_win_crt_convert_l1_1_0_dll__strtol_l(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!_strtol_l\n");
    ctx->rax = 0;
}
static void galvan_imp_0829_api_ms_win_crt_convert_l1_1_0_dll__strtod_l(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!_strtod_l\n");
    ctx->rax = 0;
}
static void galvan_imp_0830_api_ms_win_crt_convert_l1_1_0_dll_mbstowcs(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!mbstowcs\n");
    ctx->rax = 0;
}
static void galvan_imp_0831_api_ms_win_crt_convert_l1_1_0_dll__strtof_l(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!_strtof_l\n");
    ctx->rax = 0;
}
static void galvan_imp_0832_api_ms_win_crt_convert_l1_1_0_dll_atof(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = atof((const char *)(uintptr_t)ctx->rcx);
}
static void galvan_imp_0833_api_ms_win_crt_convert_l1_1_0_dll__wcstoi64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!_wcstoi64\n");
    ctx->rax = 0;
}
static void galvan_imp_0834_api_ms_win_crt_convert_l1_1_0_dll_wcstol(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!wcstol\n");
    ctx->rax = 0;
}
static void galvan_imp_0835_api_ms_win_crt_convert_l1_1_0_dll_wcstoul(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!wcstoul\n");
    ctx->rax = 0;
}
static void galvan_imp_0836_api_ms_win_crt_convert_l1_1_0_dll__wtof(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!_wtof\n");
    ctx->rax = 0;
}
static void galvan_imp_0837_api_ms_win_crt_convert_l1_1_0_dll_atoi(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(int64_t)atoi((const char *)(uintptr_t)ctx->rcx);
}
static void galvan_imp_0838_api_ms_win_crt_convert_l1_1_0_dll_strtol(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!strtol\n");
    ctx->rax = 0;
}
static void galvan_imp_0839_api_ms_win_crt_convert_l1_1_0_dll_wcstombs(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-convert-l1-1-0.dll!wcstombs\n");
    ctx->rax = 0;
}
static void galvan_imp_0840_api_ms_win_crt_math_l1_1_0_dll_sin(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = sin(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0841_api_ms_win_crt_math_l1_1_0_dll_sinf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = sinf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0842_api_ms_win_crt_math_l1_1_0_dll___setusermatherr(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!__setusermatherr\n");
    ctx->rax = 0;
}
static void galvan_imp_0843_api_ms_win_crt_math_l1_1_0_dll_logf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = logf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0844_api_ms_win_crt_math_l1_1_0_dll_fabs(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = fabs(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0845_api_ms_win_crt_math_l1_1_0_dll_exp2f(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = exp2f(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0846_api_ms_win_crt_math_l1_1_0_dll_powf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = powf(ctx->xmm[0].f32[0], ctx->xmm[1].f32[0]);
}
static void galvan_imp_0847_api_ms_win_crt_math_l1_1_0_dll_copysign(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = copysign(ctx->xmm[0].f64[0], ctx->xmm[1].f64[0]);
}
static void galvan_imp_0848_api_ms_win_crt_math_l1_1_0_dll_cos(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = cos(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0849_api_ms_win_crt_math_l1_1_0_dll_asinf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = asinf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0850_api_ms_win_crt_math_l1_1_0_dll_asin(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = asin(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0851_api_ms_win_crt_math_l1_1_0_dll__fdsign(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!_fdsign\n");
    ctx->rax = 0;
}
static void galvan_imp_0852_api_ms_win_crt_math_l1_1_0_dll_cosf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = cosf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0853_api_ms_win_crt_math_l1_1_0_dll_truncf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = truncf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0854_api_ms_win_crt_math_l1_1_0_dll__fdopen(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!_fdopen\n");
    ctx->rax = 0;
}
static void galvan_imp_0855_api_ms_win_crt_math_l1_1_0_dll_atan2(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = atan2(ctx->xmm[0].f64[0], ctx->xmm[1].f64[0]);
}
static void galvan_imp_0856_api_ms_win_crt_math_l1_1_0_dll_fmod(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = fmod(ctx->xmm[0].f64[0], ctx->xmm[1].f64[0]);
}
static void galvan_imp_0857_api_ms_win_crt_math_l1_1_0_dll_acosf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = acosf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0858_api_ms_win_crt_math_l1_1_0_dll_acos(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = acos(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0859_api_ms_win_crt_math_l1_1_0_dll__finite(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!_finite\n");
    ctx->rax = 0;
}
static void galvan_imp_0860_api_ms_win_crt_math_l1_1_0_dll__dclass(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!_dclass\n");
    ctx->rax = 0;
}
static void galvan_imp_0861_api_ms_win_crt_math_l1_1_0_dll__fdclass(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!_fdclass\n");
    ctx->rax = 0;
}
static void galvan_imp_0862_api_ms_win_crt_math_l1_1_0_dll_frexp(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!frexp\n");
    ctx->rax = 0;
}
static void galvan_imp_0863_api_ms_win_crt_math_l1_1_0_dll_expf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = expf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0864_api_ms_win_crt_math_l1_1_0_dll_fmodf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = fmodf(ctx->xmm[0].f32[0], ctx->xmm[1].f32[0]);
}
static void galvan_imp_0865_api_ms_win_crt_math_l1_1_0_dll__dtest(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!_dtest\n");
    ctx->rax = 0;
}
static void galvan_imp_0866_api_ms_win_crt_math_l1_1_0_dll__dsign(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!_dsign\n");
    ctx->rax = 0;
}
static void galvan_imp_0867_api_ms_win_crt_math_l1_1_0_dll_floor(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = floor(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0868_api_ms_win_crt_math_l1_1_0_dll_ceil(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = ceil(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0869_api_ms_win_crt_math_l1_1_0_dll_modf(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!modf\n");
    ctx->rax = 0;
}
static void galvan_imp_0870_api_ms_win_crt_math_l1_1_0_dll__isnan(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!_isnan\n");
    ctx->rax = 0;
}
static void galvan_imp_0871_api_ms_win_crt_math_l1_1_0_dll_modff(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!modff\n");
    ctx->rax = 0;
}
static void galvan_imp_0872_api_ms_win_crt_math_l1_1_0_dll_logbf(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!logbf\n");
    ctx->rax = 0;
}
static void galvan_imp_0873_api_ms_win_crt_math_l1_1_0_dll_pow(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = pow(ctx->xmm[0].f64[0], ctx->xmm[1].f64[0]);
}
static void galvan_imp_0874_api_ms_win_crt_math_l1_1_0_dll_tanf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = tanf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0875_api_ms_win_crt_math_l1_1_0_dll_log(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = log(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0876_api_ms_win_crt_math_l1_1_0_dll_trunc(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = trunc(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0877_api_ms_win_crt_math_l1_1_0_dll_tanhf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = tanhf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0878_api_ms_win_crt_math_l1_1_0_dll_tan(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = tan(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0879_api_ms_win_crt_math_l1_1_0_dll_lroundf(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(int64_t)lroundf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0880_api_ms_win_crt_math_l1_1_0_dll_round(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = round(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0881_api_ms_win_crt_math_l1_1_0_dll_exp(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = exp(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0882_api_ms_win_crt_math_l1_1_0_dll_copysignf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = copysignf(ctx->xmm[0].f32[0], ctx->xmm[1].f32[0]);
}
static void galvan_imp_0883_api_ms_win_crt_math_l1_1_0_dll_sqrtf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = sqrtf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0884_api_ms_win_crt_math_l1_1_0_dll_sqrt(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = sqrt(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0885_api_ms_win_crt_math_l1_1_0_dll_floorf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = floorf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0886_api_ms_win_crt_math_l1_1_0_dll_ceilf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = ceilf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0887_api_ms_win_crt_math_l1_1_0_dll_roundf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = roundf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0888_api_ms_win_crt_math_l1_1_0_dll_log2(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = log2(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0889_api_ms_win_crt_math_l1_1_0_dll_exp2(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = exp2(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0890_api_ms_win_crt_math_l1_1_0_dll_log10f(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = log10f(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0891_api_ms_win_crt_math_l1_1_0_dll_ldexp(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!ldexp\n");
    ctx->rax = 0;
}
static void galvan_imp_0892_api_ms_win_crt_math_l1_1_0_dll_log10(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = log10(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0893_api_ms_win_crt_math_l1_1_0_dll_nextafterf(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-math-l1-1-0.dll!nextafterf\n");
    ctx->rax = 0;
}
static void galvan_imp_0894_api_ms_win_crt_math_l1_1_0_dll_atan(GalvanCpuContext *ctx) {
    ctx->xmm[0].f64[0] = atan(ctx->xmm[0].f64[0]);
}
static void galvan_imp_0895_api_ms_win_crt_math_l1_1_0_dll_sinhf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = sinhf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0896_api_ms_win_crt_math_l1_1_0_dll_atanf(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = atanf(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0897_api_ms_win_crt_math_l1_1_0_dll_log2f(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = log2f(ctx->xmm[0].f32[0]);
}
static void galvan_imp_0898_api_ms_win_crt_math_l1_1_0_dll_atan2f(GalvanCpuContext *ctx) {
    ctx->xmm[0].f32[0] = atan2f(ctx->xmm[0].f32[0], ctx->xmm[1].f32[0]);
}
static void galvan_imp_0899_api_ms_win_crt_string_l1_1_0_dll__wcsicmp(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!_wcsicmp\n");
    ctx->rax = 0;
}
static void galvan_imp_0900_api_ms_win_crt_string_l1_1_0_dll__wcsnicmp(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!_wcsnicmp\n");
    ctx->rax = 0;
}
static void galvan_imp_0901_api_ms_win_crt_string_l1_1_0_dll_isupper(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!isupper\n");
    ctx->rax = 0;
}
static void galvan_imp_0902_api_ms_win_crt_string_l1_1_0_dll_isspace(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!isspace\n");
    ctx->rax = 0;
}
static void galvan_imp_0903_api_ms_win_crt_string_l1_1_0_dll_iswupper(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!iswupper\n");
    ctx->rax = 0;
}
static void galvan_imp_0904_api_ms_win_crt_string_l1_1_0_dll_iswspace(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!iswspace\n");
    ctx->rax = 0;
}
static void galvan_imp_0905_api_ms_win_crt_string_l1_1_0_dll_iswdigit(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!iswdigit\n");
    ctx->rax = 0;
}
static void galvan_imp_0906_api_ms_win_crt_string_l1_1_0_dll_strcat_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!strcat_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0907_api_ms_win_crt_string_l1_1_0_dll_iswlower(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!iswlower\n");
    ctx->rax = 0;
}
static void galvan_imp_0908_api_ms_win_crt_string_l1_1_0_dll_wcscpy_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!wcscpy_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0909_api_ms_win_crt_string_l1_1_0_dll_isalnum(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!isalnum\n");
    ctx->rax = 0;
}
static void galvan_imp_0910_api_ms_win_crt_string_l1_1_0_dll_strcpy_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!strcpy_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0911_api_ms_win_crt_string_l1_1_0_dll_strpbrk(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!strpbrk\n");
    ctx->rax = 0;
}
static void galvan_imp_0912_api_ms_win_crt_string_l1_1_0_dll_wcsncmp(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!wcsncmp\n");
    ctx->rax = 0;
}
static void galvan_imp_0913_api_ms_win_crt_string_l1_1_0_dll_wcsnlen(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!wcsnlen\n");
    ctx->rax = 0;
}
static void galvan_imp_0914_api_ms_win_crt_string_l1_1_0_dll_isxdigit(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!isxdigit\n");
    ctx->rax = 0;
}
static void galvan_imp_0915_api_ms_win_crt_string_l1_1_0_dll_iscntrl(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!iscntrl\n");
    ctx->rax = 0;
}
static void galvan_imp_0916_api_ms_win_crt_string_l1_1_0_dll__wcsdup(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!_wcsdup\n");
    ctx->rax = 0;
}
static void galvan_imp_0917_api_ms_win_crt_string_l1_1_0_dll_strncmp(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(int64_t)strncmp((const char *)(uintptr_t)ctx->rcx, (const char *)(uintptr_t)ctx->rdx, (size_t)ctx->r8);
}
static void galvan_imp_0918_api_ms_win_crt_string_l1_1_0_dll_toupper(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!toupper\n");
    ctx->rax = 0;
}
static void galvan_imp_0919_api_ms_win_crt_string_l1_1_0_dll__strdup(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(uintptr_t)strdup((const char *)(uintptr_t)ctx->rcx);
}
static void galvan_imp_0920_api_ms_win_crt_string_l1_1_0_dll__strnicmp(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(int64_t)strncasecmp((const char *)(uintptr_t)ctx->rcx, (const char *)(uintptr_t)ctx->rdx, (size_t)ctx->r8);
}
static void galvan_imp_0921_api_ms_win_crt_string_l1_1_0_dll__stricmp(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(int64_t)strcasecmp((const char *)(uintptr_t)ctx->rcx, (const char *)(uintptr_t)ctx->rdx);
}
static void galvan_imp_0922_api_ms_win_crt_string_l1_1_0_dll_tolower(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!tolower\n");
    ctx->rax = 0;
}
static void galvan_imp_0923_api_ms_win_crt_string_l1_1_0_dll_wcsncpy(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!wcsncpy\n");
    ctx->rax = 0;
}
static void galvan_imp_0924_api_ms_win_crt_string_l1_1_0_dll_strncpy(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!strncpy\n");
    ctx->rax = 0;
}
static void galvan_imp_0925_api_ms_win_crt_string_l1_1_0_dll_strncat(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!strncat\n");
    ctx->rax = 0;
}
static void galvan_imp_0926_api_ms_win_crt_string_l1_1_0_dll_strlen(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)strlen((const char *)(uintptr_t)ctx->rcx);
}
static void galvan_imp_0927_api_ms_win_crt_string_l1_1_0_dll_isalpha(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!isalpha\n");
    ctx->rax = 0;
}
static void galvan_imp_0928_api_ms_win_crt_string_l1_1_0_dll_isdigit(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!isdigit\n");
    ctx->rax = 0;
}
static void galvan_imp_0929_api_ms_win_crt_string_l1_1_0_dll_iswalpha(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!iswalpha\n");
    ctx->rax = 0;
}
static void galvan_imp_0930_api_ms_win_crt_string_l1_1_0_dll_isprint(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!isprint\n");
    ctx->rax = 0;
}
static void galvan_imp_0931_api_ms_win_crt_string_l1_1_0_dll_strcmp(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)(int64_t)strcmp((const char *)(uintptr_t)ctx->rcx, (const char *)(uintptr_t)ctx->rdx);
}
static void galvan_imp_0932_api_ms_win_crt_string_l1_1_0_dll_strncpy_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!strncpy_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0933_api_ms_win_crt_string_l1_1_0_dll_iswxdigit(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!iswxdigit\n");
    ctx->rax = 0;
}
static void galvan_imp_0934_api_ms_win_crt_string_l1_1_0_dll_strspn(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!strspn\n");
    ctx->rax = 0;
}
static void galvan_imp_0935_api_ms_win_crt_string_l1_1_0_dll_strcspn(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!strcspn\n");
    ctx->rax = 0;
}
static void galvan_imp_0936_api_ms_win_crt_string_l1_1_0_dll_strnlen(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)strnlen((const char *)(uintptr_t)ctx->rcx, (size_t)ctx->rdx);
}
static void galvan_imp_0937_api_ms_win_crt_string_l1_1_0_dll_wcscat_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!wcscat_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0938_api_ms_win_crt_string_l1_1_0_dll_iswalnum(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-string-l1-1-0.dll!iswalnum\n");
    ctx->rax = 0;
}
static void galvan_imp_0939_api_ms_win_crt_stdio_l1_1_0_dll__dup2(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_dup2\n");
    ctx->rax = 0;
}
static void galvan_imp_0940_api_ms_win_crt_stdio_l1_1_0_dll_fopen(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fopen\n");
    ctx->rax = 0;
}
static void galvan_imp_0941_api_ms_win_crt_stdio_l1_1_0_dll__dup(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_dup\n");
    ctx->rax = 0;
}
static void galvan_imp_0942_api_ms_win_crt_stdio_l1_1_0_dll_ferror(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!ferror\n");
    ctx->rax = 0;
}
static void galvan_imp_0943_api_ms_win_crt_stdio_l1_1_0_dll_fread(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fread\n");
    ctx->rax = 0;
}
static void galvan_imp_0944_api_ms_win_crt_stdio_l1_1_0_dll_fflush(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fflush\n");
    ctx->rax = 0;
}
static void galvan_imp_0945_api_ms_win_crt_stdio_l1_1_0_dll_fseek(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fseek\n");
    ctx->rax = 0;
}
static void galvan_imp_0946_api_ms_win_crt_stdio_l1_1_0_dll_ftell(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!ftell\n");
    ctx->rax = 0;
}
static void galvan_imp_0947_api_ms_win_crt_stdio_l1_1_0_dll_fgets(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fgets\n");
    ctx->rax = 0;
}
static void galvan_imp_0948_api_ms_win_crt_stdio_l1_1_0_dll_feof(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!feof\n");
    ctx->rax = 0;
}
static void galvan_imp_0949_api_ms_win_crt_stdio_l1_1_0_dll__creat(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_creat\n");
    ctx->rax = 0;
}
static void galvan_imp_0950_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vsscanf(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsscanf\n");
    ctx->rax = 0;
}
static void galvan_imp_0951_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vsnprintf_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsnprintf_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0952_api_ms_win_crt_stdio_l1_1_0_dll_fclose(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fclose\n");
    ctx->rax = 0;
}
static void galvan_imp_0953_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vfwprintf(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vfwprintf\n");
    ctx->rax = 0;
}
static void galvan_imp_0954_api_ms_win_crt_stdio_l1_1_0_dll___acrt_iob_func(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__acrt_iob_func\n");
    ctx->rax = 0;
}
static void galvan_imp_0955_api_ms_win_crt_stdio_l1_1_0_dll__close(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_close\n");
    ctx->rax = 0;
}
static void galvan_imp_0956_api_ms_win_crt_stdio_l1_1_0_dll_fopen_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fopen_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0957_api_ms_win_crt_stdio_l1_1_0_dll__fileno(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_fileno\n");
    ctx->rax = 0;
}
static void galvan_imp_0958_api_ms_win_crt_stdio_l1_1_0_dll__setmode(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_setmode\n");
    ctx->rax = 0;
}
static void galvan_imp_0959_api_ms_win_crt_stdio_l1_1_0_dll_puts(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!puts\n");
    ctx->rax = 0;
}
static void galvan_imp_0960_api_ms_win_crt_stdio_l1_1_0_dll__set_fmode(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_set_fmode\n");
    ctx->rax = 0;
}
static void galvan_imp_0961_api_ms_win_crt_stdio_l1_1_0_dll__get_stream_buffer_pointers(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_get_stream_buffer_pointers\n");
    ctx->rax = 0;
}
static void galvan_imp_0962_api_ms_win_crt_stdio_l1_1_0_dll__wfopen(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_wfopen\n");
    ctx->rax = 0;
}
static void galvan_imp_0963_api_ms_win_crt_stdio_l1_1_0_dll__open_osfhandle(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_open_osfhandle\n");
    ctx->rax = 0;
}
static void galvan_imp_0964_api_ms_win_crt_stdio_l1_1_0_dll_fputs(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fputs\n");
    ctx->rax = 0;
}
static void galvan_imp_0965_api_ms_win_crt_stdio_l1_1_0_dll_fgetc(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fgetc\n");
    ctx->rax = 0;
}
static void galvan_imp_0966_api_ms_win_crt_stdio_l1_1_0_dll_fgetpos(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fgetpos\n");
    ctx->rax = 0;
}
static void galvan_imp_0967_api_ms_win_crt_stdio_l1_1_0_dll_fputc(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fputc\n");
    ctx->rax = 0;
}
static void galvan_imp_0968_api_ms_win_crt_stdio_l1_1_0_dll_fsetpos(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fsetpos\n");
    ctx->rax = 0;
}
static void galvan_imp_0969_api_ms_win_crt_stdio_l1_1_0_dll__isatty(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_isatty\n");
    ctx->rax = 0;
}
static void galvan_imp_0970_api_ms_win_crt_stdio_l1_1_0_dll__fseeki64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_fseeki64\n");
    ctx->rax = 0;
}
static void galvan_imp_0971_api_ms_win_crt_stdio_l1_1_0_dll__open(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_open\n");
    ctx->rax = 0;
}
static void galvan_imp_0972_api_ms_win_crt_stdio_l1_1_0_dll_fwrite(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!fwrite\n");
    ctx->rax = 0;
}
static void galvan_imp_0973_api_ms_win_crt_stdio_l1_1_0_dll_setvbuf(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!setvbuf\n");
    ctx->rax = 0;
}
static void galvan_imp_0974_api_ms_win_crt_stdio_l1_1_0_dll_ungetc(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!ungetc\n");
    ctx->rax = 0;
}
static void galvan_imp_0975_api_ms_win_crt_stdio_l1_1_0_dll__lseeki64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_lseeki64\n");
    ctx->rax = 0;
}
static void galvan_imp_0976_api_ms_win_crt_stdio_l1_1_0_dll__read(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_read\n");
    ctx->rax = 0;
}
static void galvan_imp_0977_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vfprintf(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vfprintf\n");
    ctx->rax = 0;
}
static void galvan_imp_0978_api_ms_win_crt_stdio_l1_1_0_dll__write(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_write\n");
    ctx->rax = 0;
}
static void galvan_imp_0979_api_ms_win_crt_stdio_l1_1_0_dll__getcwd(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_getcwd\n");
    ctx->rax = 0;
}
static void galvan_imp_0980_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vsprintf(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsprintf\n");
    ctx->rax = 0;
}
static void galvan_imp_0981_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vswprintf(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vswprintf\n");
    ctx->rax = 0;
}
static void galvan_imp_0982_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vsprintf_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsprintf_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0983_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vfprintf_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vfprintf_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0984_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vswprintf_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vswprintf_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0985_api_ms_win_crt_stdio_l1_1_0_dll__wfsopen(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!_wfsopen\n");
    ctx->rax = 0;
}
static void galvan_imp_0986_api_ms_win_crt_stdio_l1_1_0_dll___p__commode(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-stdio-l1-1-0.dll!__p__commode\n");
    ctx->rax = 0;
}
static void galvan_imp_0987_api_ms_win_crt_utility_l1_1_0_dll_bsearch(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-utility-l1-1-0.dll!bsearch\n");
    ctx->rax = 0;
}
static void galvan_imp_0988_api_ms_win_crt_utility_l1_1_0_dll_qsort(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-utility-l1-1-0.dll!qsort\n");
    ctx->rax = 0;
}
static void galvan_imp_0989_api_ms_win_crt_utility_l1_1_0_dll_rand(GalvanCpuContext *ctx) {
    ctx->rax = (uint64_t)rand();
}
static void galvan_imp_0990_api_ms_win_crt_utility_l1_1_0_dll_rand_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-utility-l1-1-0.dll!rand_s\n");
    ctx->rax = 0;
}
static void galvan_imp_0991_api_ms_win_crt_utility_l1_1_0_dll_srand(GalvanCpuContext *ctx) {
    srand((unsigned int)ctx->rcx);
}
static void galvan_imp_0992_api_ms_win_crt_utility_l1_1_0_dll_div(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-utility-l1-1-0.dll!div\n");
    ctx->rax = 0;
}
static void galvan_imp_0993_api_ms_win_crt_runtime_l1_1_0_dll_signal(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!signal\n");
    ctx->rax = 0;
}
static void galvan_imp_0994_api_ms_win_crt_runtime_l1_1_0_dll__beginthreadex(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_beginthreadex\n");
    ctx->rax = 0;
}
static void galvan_imp_0995_api_ms_win_crt_runtime_l1_1_0_dll__endthreadex(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_endthreadex\n");
    ctx->rax = 0;
}
static void galvan_imp_0996_api_ms_win_crt_runtime_l1_1_0_dll__wassert(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_wassert\n");
    ctx->rax = 0;
}
static void galvan_imp_0997_api_ms_win_crt_runtime_l1_1_0_dll__register_thread_local_exe_atexit_callba(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_register_thread_local_exe_atexit_callback\n");
    ctx->rax = 0;
}
static void galvan_imp_0998_api_ms_win_crt_runtime_l1_1_0_dll__set_invalid_parameter_handler(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_set_invalid_parameter_handler\n");
    ctx->rax = 0;
}
static void galvan_imp_0999_api_ms_win_crt_runtime_l1_1_0_dll__invalid_parameter_noinfo(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_invalid_parameter_noinfo\n");
    ctx->rax = 0;
}
static void galvan_imp_1000_api_ms_win_crt_runtime_l1_1_0_dll__errno(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_errno\n");
    ctx->rax = 0;
}
static void galvan_imp_1001_api_ms_win_crt_runtime_l1_1_0_dll__c_exit(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_c_exit\n");
    ctx->rax = 0;
}
static void galvan_imp_1002_api_ms_win_crt_runtime_l1_1_0_dll___sys_nerr(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!__sys_nerr\n");
    ctx->rax = 0;
}
static void galvan_imp_1003_api_ms_win_crt_runtime_l1_1_0_dll___sys_errlist(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!__sys_errlist\n");
    ctx->rax = 0;
}
static void galvan_imp_1004_api_ms_win_crt_runtime_l1_1_0_dll_raise(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!raise\n");
    ctx->rax = 0;
}
static void galvan_imp_1005_api_ms_win_crt_runtime_l1_1_0_dll__initterm_e(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_initterm_e\n");
    ctx->rax = 0;
}
static void galvan_imp_1006_api_ms_win_crt_runtime_l1_1_0_dll__initterm(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_initterm\n");
    ctx->rax = 0;
}
static void galvan_imp_1007_api_ms_win_crt_runtime_l1_1_0_dll__exit(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_exit\n");
    ctx->rax = 0;
}
static void galvan_imp_1008_api_ms_win_crt_runtime_l1_1_0_dll__get_narrow_winmain_command_line(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_get_narrow_winmain_command_line\n");
    ctx->rax = 0;
}
static void galvan_imp_1009_api_ms_win_crt_runtime_l1_1_0_dll_strerror_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!strerror_s\n");
    ctx->rax = 0;
}
static void galvan_imp_1010_api_ms_win_crt_runtime_l1_1_0_dll__invoke_watson(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_invoke_watson\n");
    ctx->rax = 0;
}
static void galvan_imp_1011_api_ms_win_crt_runtime_l1_1_0_dll_exit(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!exit\n");
    ctx->rax = 0;
}
static void galvan_imp_1012_api_ms_win_crt_runtime_l1_1_0_dll_abort(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!abort\n");
    ctx->rax = 0;
}
static void galvan_imp_1013_api_ms_win_crt_runtime_l1_1_0_dll__configure_narrow_argv(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_configure_narrow_argv\n");
    ctx->rax = 0;
}
static void galvan_imp_1014_api_ms_win_crt_runtime_l1_1_0_dll__set_app_type(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_set_app_type\n");
    ctx->rax = 0;
}
static void galvan_imp_1015_api_ms_win_crt_runtime_l1_1_0_dll__initialize_narrow_environment(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_initialize_narrow_environment\n");
    ctx->rax = 0;
}
static void galvan_imp_1016_api_ms_win_crt_runtime_l1_1_0_dll__seh_filter_exe(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_seh_filter_exe\n");
    ctx->rax = 0;
}
static void galvan_imp_1017_api_ms_win_crt_runtime_l1_1_0_dll__initialize_onexit_table(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_initialize_onexit_table\n");
    ctx->rax = 0;
}
static void galvan_imp_1018_api_ms_win_crt_runtime_l1_1_0_dll__register_onexit_function(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_register_onexit_function\n");
    ctx->rax = 0;
}
static void galvan_imp_1019_api_ms_win_crt_runtime_l1_1_0_dll_strerror(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!strerror\n");
    ctx->rax = 0;
}
static void galvan_imp_1020_api_ms_win_crt_runtime_l1_1_0_dll__crt_atexit(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_crt_atexit\n");
    ctx->rax = 0;
}
static void galvan_imp_1021_api_ms_win_crt_runtime_l1_1_0_dll__cexit(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_cexit\n");
    ctx->rax = 0;
}
static void galvan_imp_1022_api_ms_win_crt_runtime_l1_1_0_dll__invalid_parameter_noinfo_noreturn(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_invalid_parameter_noinfo_noreturn\n");
    ctx->rax = 0;
}
static void galvan_imp_1023_api_ms_win_crt_runtime_l1_1_0_dll__getpid(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!_getpid\n");
    ctx->rax = 0;
}
static void galvan_imp_1024_api_ms_win_crt_runtime_l1_1_0_dll_terminate(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-runtime-l1-1-0.dll!terminate\n");
    ctx->rax = 0;
}
static void galvan_imp_1025_api_ms_win_crt_locale_l1_1_0_dll_setlocale(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-locale-l1-1-0.dll!setlocale\n");
    ctx->rax = 0;
}
static void galvan_imp_1026_api_ms_win_crt_locale_l1_1_0_dll__free_locale(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-locale-l1-1-0.dll!_free_locale\n");
    ctx->rax = 0;
}
static void galvan_imp_1027_api_ms_win_crt_locale_l1_1_0_dll__configthreadlocale(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-locale-l1-1-0.dll!_configthreadlocale\n");
    ctx->rax = 0;
}
static void galvan_imp_1028_api_ms_win_crt_locale_l1_1_0_dll__create_locale(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-locale-l1-1-0.dll!_create_locale\n");
    ctx->rax = 0;
}
static void galvan_imp_1029_api_ms_win_crt_locale_l1_1_0_dll___initialize_lconv_for_unsigned_char(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-locale-l1-1-0.dll!__initialize_lconv_for_unsigned_char\n");
    ctx->rax = 0;
}
static void galvan_imp_1030_api_ms_win_crt_environment_l1_1_0_dll___p__wenviron(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-environment-l1-1-0.dll!__p__wenviron\n");
    ctx->rax = 0;
}
static void galvan_imp_1031_api_ms_win_crt_environment_l1_1_0_dll_getenv(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-environment-l1-1-0.dll!getenv\n");
    ctx->rax = 0;
}
static void galvan_imp_1032_api_ms_win_crt_environment_l1_1_0_dll__wgetenv_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-environment-l1-1-0.dll!_wgetenv_s\n");
    ctx->rax = 0;
}
static void galvan_imp_1033_api_ms_win_crt_environment_l1_1_0_dll_getenv_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-environment-l1-1-0.dll!getenv_s\n");
    ctx->rax = 0;
}
static void galvan_imp_1034_api_ms_win_crt_environment_l1_1_0_dll__putenv_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-environment-l1-1-0.dll!_putenv_s\n");
    ctx->rax = 0;
}
static void galvan_imp_1035_api_ms_win_crt_conio_l1_1_0_dll__cputs(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-conio-l1-1-0.dll!_cputs\n");
    ctx->rax = 0;
}
static void galvan_imp_1036_api_ms_win_crt_filesystem_l1_1_0_dll__fstat64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-filesystem-l1-1-0.dll!_fstat64\n");
    ctx->rax = 0;
}
static void galvan_imp_1037_api_ms_win_crt_filesystem_l1_1_0_dll__waccess(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-filesystem-l1-1-0.dll!_waccess\n");
    ctx->rax = 0;
}
static void galvan_imp_1038_api_ms_win_crt_filesystem_l1_1_0_dll__unlink(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-filesystem-l1-1-0.dll!_unlink\n");
    ctx->rax = 0;
}
static void galvan_imp_1039_api_ms_win_crt_filesystem_l1_1_0_dll__wstat64i32(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-filesystem-l1-1-0.dll!_wstat64i32\n");
    ctx->rax = 0;
}
static void galvan_imp_1040_api_ms_win_crt_filesystem_l1_1_0_dll__stat64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-filesystem-l1-1-0.dll!_stat64\n");
    ctx->rax = 0;
}
static void galvan_imp_1041_api_ms_win_crt_filesystem_l1_1_0_dll__lock_file(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-filesystem-l1-1-0.dll!_lock_file\n");
    ctx->rax = 0;
}
static void galvan_imp_1042_api_ms_win_crt_filesystem_l1_1_0_dll__unlock_file(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-filesystem-l1-1-0.dll!_unlock_file\n");
    ctx->rax = 0;
}
static void galvan_imp_1043_api_ms_win_crt_filesystem_l1_1_0_dll_remove(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-filesystem-l1-1-0.dll!remove\n");
    ctx->rax = 0;
}
static void galvan_imp_1044_api_ms_win_crt_filesystem_l1_1_0_dll__fullpath(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-filesystem-l1-1-0.dll!_fullpath\n");
    ctx->rax = 0;
}
static void galvan_imp_1045_api_ms_win_crt_filesystem_l1_1_0_dll__stat64i32(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-filesystem-l1-1-0.dll!_stat64i32\n");
    ctx->rax = 0;
}
static void galvan_imp_1046_api_ms_win_crt_time_l1_1_0_dll__gmtime64_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-time-l1-1-0.dll!_gmtime64_s\n");
    ctx->rax = 0;
}
static void galvan_imp_1047_api_ms_win_crt_time_l1_1_0_dll__time64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-time-l1-1-0.dll!_time64\n");
    ctx->rax = 0;
}
static void galvan_imp_1048_api_ms_win_crt_time_l1_1_0_dll__mktime64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-time-l1-1-0.dll!_mktime64\n");
    ctx->rax = 0;
}
static void galvan_imp_1049_api_ms_win_crt_time_l1_1_0_dll__gmtime64(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-time-l1-1-0.dll!_gmtime64\n");
    ctx->rax = 0;
}
static void galvan_imp_1050_api_ms_win_crt_time_l1_1_0_dll_strftime(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-time-l1-1-0.dll!strftime\n");
    ctx->rax = 0;
}
static void galvan_imp_1051_api_ms_win_crt_time_l1_1_0_dll__tzset(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-time-l1-1-0.dll!_tzset\n");
    ctx->rax = 0;
}
static void galvan_imp_1052_api_ms_win_crt_time_l1_1_0_dll___tzname(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-time-l1-1-0.dll!__tzname\n");
    ctx->rax = 0;
}
static void galvan_imp_1053_api_ms_win_crt_time_l1_1_0_dll___timezone(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-time-l1-1-0.dll!__timezone\n");
    ctx->rax = 0;
}
static void galvan_imp_1054_api_ms_win_crt_time_l1_1_0_dll__localtime64_s(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-time-l1-1-0.dll!_localtime64_s\n");
    ctx->rax = 0;
}
static void galvan_imp_1055_api_ms_win_crt_multibyte_l1_1_0_dll__mbspbrk(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-multibyte-l1-1-0.dll!_mbspbrk\n");
    ctx->rax = 0;
}
static void galvan_imp_1056_api_ms_win_crt_multibyte_l1_1_0_dll__mbsnbcmp(GalvanCpuContext *ctx) {
    (void)ctx;
    GALVAN_STUB_ONCE("[galvan-stub] api-ms-win-crt-multibyte-l1-1-0.dll!_mbsnbcmp\n");
    ctx->rax = 0;
}

size_t galvan_register_all_1057_imports(uint64_t thunk_base) {
    galvan_dispatch_register(thunk_base + 0x0ULL, galvan_imp_0000_dxgi_dll_CreateDXGIFactory1, "dxgi.dll!CreateDXGIFactory1");
    galvan_dispatch_register(thunk_base + 0x8ULL, galvan_imp_0001_dxgi_dll_CreateDXGIFactory, "dxgi.dll!CreateDXGIFactory");
    galvan_dispatch_register(thunk_base + 0x10ULL, galvan_imp_0002_DSOUND_dll_ordinal_3, "DSOUND.dll!ordinal_3");
    galvan_dispatch_register(thunk_base + 0x18ULL, galvan_imp_0003_DSOUND_dll_ordinal_6, "DSOUND.dll!ordinal_6");
    galvan_dispatch_register(thunk_base + 0x20ULL, galvan_imp_0004_DSOUND_dll_ordinal_8, "DSOUND.dll!ordinal_8");
    galvan_dispatch_register(thunk_base + 0x28ULL, galvan_imp_0005_DSOUND_dll_ordinal_11, "DSOUND.dll!ordinal_11");
    galvan_dispatch_register(thunk_base + 0x30ULL, galvan_imp_0006_DSOUND_dll_ordinal_12, "DSOUND.dll!ordinal_12");
    galvan_dispatch_register(thunk_base + 0x38ULL, galvan_imp_0007_DSOUND_dll_ordinal_1, "DSOUND.dll!ordinal_1");
    galvan_dispatch_register(thunk_base + 0x40ULL, galvan_imp_0008_WS2_32_dll_ordinal_14, "WS2_32.dll!ordinal_14");
    galvan_dispatch_register(thunk_base + 0x48ULL, galvan_imp_0009_WS2_32_dll_ordinal_13, "WS2_32.dll!ordinal_13");
    galvan_dispatch_register(thunk_base + 0x50ULL, galvan_imp_0010_WS2_32_dll_ordinal_9, "WS2_32.dll!ordinal_9");
    galvan_dispatch_register(thunk_base + 0x58ULL, galvan_imp_0011_WS2_32_dll_ordinal_8, "WS2_32.dll!ordinal_8");
    galvan_dispatch_register(thunk_base + 0x60ULL, galvan_imp_0012_WS2_32_dll_ordinal_7, "WS2_32.dll!ordinal_7");
    galvan_dispatch_register(thunk_base + 0x68ULL, galvan_imp_0013_WS2_32_dll_ordinal_6, "WS2_32.dll!ordinal_6");
    galvan_dispatch_register(thunk_base + 0x70ULL, galvan_imp_0014_WS2_32_dll_ordinal_5, "WS2_32.dll!ordinal_5");
    galvan_dispatch_register(thunk_base + 0x78ULL, galvan_imp_0015_WS2_32_dll_ordinal_10, "WS2_32.dll!ordinal_10");
    galvan_dispatch_register(thunk_base + 0x80ULL, galvan_imp_0016_WS2_32_dll_ordinal_20, "WS2_32.dll!ordinal_20");
    galvan_dispatch_register(thunk_base + 0x88ULL, galvan_imp_0017_WS2_32_dll_ordinal_3, "WS2_32.dll!ordinal_3");
    galvan_dispatch_register(thunk_base + 0x90ULL, galvan_imp_0018_WS2_32_dll_ordinal_2, "WS2_32.dll!ordinal_2");
    galvan_dispatch_register(thunk_base + 0x98ULL, galvan_imp_0019_WS2_32_dll_ordinal_15, "WS2_32.dll!ordinal_15");
    galvan_dispatch_register(thunk_base + 0xa0ULL, galvan_imp_0020_WS2_32_dll_ordinal_21, "WS2_32.dll!ordinal_21");
    galvan_dispatch_register(thunk_base + 0xa8ULL, galvan_imp_0021_WS2_32_dll_ordinal_22, "WS2_32.dll!ordinal_22");
    galvan_dispatch_register(thunk_base + 0xb0ULL, galvan_imp_0022_WS2_32_dll_ordinal_23, "WS2_32.dll!ordinal_23");
    galvan_dispatch_register(thunk_base + 0xb8ULL, galvan_imp_0023_WS2_32_dll_ordinal_57, "WS2_32.dll!ordinal_57");
    galvan_dispatch_register(thunk_base + 0xc0ULL, galvan_imp_0024_WS2_32_dll_ordinal_115, "WS2_32.dll!ordinal_115");
    galvan_dispatch_register(thunk_base + 0xc8ULL, galvan_imp_0025_WS2_32_dll_ordinal_116, "WS2_32.dll!ordinal_116");
    galvan_dispatch_register(thunk_base + 0xd0ULL, galvan_imp_0026_WS2_32_dll_ordinal_111, "WS2_32.dll!ordinal_111");
    galvan_dispatch_register(thunk_base + 0xd8ULL, galvan_imp_0027_WS2_32_dll_WSAResetEvent, "WS2_32.dll!WSAResetEvent");
    galvan_dispatch_register(thunk_base + 0xe0ULL, galvan_imp_0028_WS2_32_dll_WSASetEvent, "WS2_32.dll!WSASetEvent");
    galvan_dispatch_register(thunk_base + 0xe8ULL, galvan_imp_0029_WS2_32_dll_WSAWaitForMultipleEvents, "WS2_32.dll!WSAWaitForMultipleEvents");
    galvan_dispatch_register(thunk_base + 0xf0ULL, galvan_imp_0030_WS2_32_dll_inet_ntop, "WS2_32.dll!inet_ntop");
    galvan_dispatch_register(thunk_base + 0xf8ULL, galvan_imp_0031_WS2_32_dll_WSAIoctl, "WS2_32.dll!WSAIoctl");
    galvan_dispatch_register(thunk_base + 0x100ULL, galvan_imp_0032_WS2_32_dll_ordinal_16, "WS2_32.dll!ordinal_16");
    galvan_dispatch_register(thunk_base + 0x108ULL, galvan_imp_0033_WS2_32_dll_ordinal_17, "WS2_32.dll!ordinal_17");
    galvan_dispatch_register(thunk_base + 0x110ULL, galvan_imp_0034_WS2_32_dll_ordinal_18, "WS2_32.dll!ordinal_18");
    galvan_dispatch_register(thunk_base + 0x118ULL, galvan_imp_0035_WS2_32_dll_ordinal_1, "WS2_32.dll!ordinal_1");
    galvan_dispatch_register(thunk_base + 0x120ULL, galvan_imp_0036_WS2_32_dll_ordinal_19, "WS2_32.dll!ordinal_19");
    galvan_dispatch_register(thunk_base + 0x128ULL, galvan_imp_0037_WS2_32_dll_getaddrinfo, "WS2_32.dll!getaddrinfo");
    galvan_dispatch_register(thunk_base + 0x130ULL, galvan_imp_0038_WS2_32_dll_freeaddrinfo, "WS2_32.dll!freeaddrinfo");
    galvan_dispatch_register(thunk_base + 0x138ULL, galvan_imp_0039_WS2_32_dll_getnameinfo, "WS2_32.dll!getnameinfo");
    galvan_dispatch_register(thunk_base + 0x140ULL, galvan_imp_0040_WS2_32_dll_inet_pton, "WS2_32.dll!inet_pton");
    galvan_dispatch_register(thunk_base + 0x148ULL, galvan_imp_0041_WS2_32_dll_ordinal_151, "WS2_32.dll!ordinal_151");
    galvan_dispatch_register(thunk_base + 0x150ULL, galvan_imp_0042_WS2_32_dll_ordinal_11, "WS2_32.dll!ordinal_11");
    galvan_dispatch_register(thunk_base + 0x158ULL, galvan_imp_0043_WS2_32_dll_InetNtopW, "WS2_32.dll!InetNtopW");
    galvan_dispatch_register(thunk_base + 0x160ULL, galvan_imp_0044_WS2_32_dll_WSAPoll, "WS2_32.dll!WSAPoll");
    galvan_dispatch_register(thunk_base + 0x168ULL, galvan_imp_0045_WS2_32_dll_ordinal_112, "WS2_32.dll!ordinal_112");
    galvan_dispatch_register(thunk_base + 0x170ULL, galvan_imp_0046_WS2_32_dll_WSACloseEvent, "WS2_32.dll!WSACloseEvent");
    galvan_dispatch_register(thunk_base + 0x178ULL, galvan_imp_0047_WS2_32_dll_WSACreateEvent, "WS2_32.dll!WSACreateEvent");
    galvan_dispatch_register(thunk_base + 0x180ULL, galvan_imp_0048_WS2_32_dll_WSAEventSelect, "WS2_32.dll!WSAEventSelect");
    galvan_dispatch_register(thunk_base + 0x188ULL, galvan_imp_0049_WS2_32_dll_WSAEnumNetworkEvents, "WS2_32.dll!WSAEnumNetworkEvents");
    galvan_dispatch_register(thunk_base + 0x190ULL, galvan_imp_0050_WS2_32_dll_ordinal_4, "WS2_32.dll!ordinal_4");
    galvan_dispatch_register(thunk_base + 0x198ULL, galvan_imp_0051_WINMM_dll_timeEndPeriod, "WINMM.dll!timeEndPeriod");
    galvan_dispatch_register(thunk_base + 0x1a0ULL, galvan_imp_0052_WINMM_dll_timeBeginPeriod, "WINMM.dll!timeBeginPeriod");
    galvan_dispatch_register(thunk_base + 0x1a8ULL, galvan_imp_0053_WINMM_dll_waveOutGetNumDevs, "WINMM.dll!waveOutGetNumDevs");
    galvan_dispatch_register(thunk_base + 0x1b0ULL, galvan_imp_0054_KERNEL32_dll_CreateFileW, "KERNEL32.dll!CreateFileW");
    galvan_dispatch_register(thunk_base + 0x1b8ULL, galvan_imp_0055_KERNEL32_dll_DeleteFileW, "KERNEL32.dll!DeleteFileW");
    galvan_dispatch_register(thunk_base + 0x1c0ULL, galvan_imp_0056_KERNEL32_dll_FindNextFileW, "KERNEL32.dll!FindNextFileW");
    galvan_dispatch_register(thunk_base + 0x1c8ULL, galvan_imp_0057_KERNEL32_dll_FlushFileBuffers, "KERNEL32.dll!FlushFileBuffers");
    galvan_dispatch_register(thunk_base + 0x1d0ULL, galvan_imp_0058_KERNEL32_dll_GetDiskFreeSpaceExW, "KERNEL32.dll!GetDiskFreeSpaceExW");
    galvan_dispatch_register(thunk_base + 0x1d8ULL, galvan_imp_0059_KERNEL32_dll_GetFileAttributesW, "KERNEL32.dll!GetFileAttributesW");
    galvan_dispatch_register(thunk_base + 0x1e0ULL, galvan_imp_0060_KERNEL32_dll_GetFileAttributesExW, "KERNEL32.dll!GetFileAttributesExW");
    galvan_dispatch_register(thunk_base + 0x1e8ULL, galvan_imp_0061_KERNEL32_dll_GetFileSizeEx, "KERNEL32.dll!GetFileSizeEx");
    galvan_dispatch_register(thunk_base + 0x1f0ULL, galvan_imp_0062_KERNEL32_dll_GetFinalPathNameByHandleW, "KERNEL32.dll!GetFinalPathNameByHandleW");
    galvan_dispatch_register(thunk_base + 0x1f8ULL, galvan_imp_0063_KERNEL32_dll_GetFullPathNameW, "KERNEL32.dll!GetFullPathNameW");
    galvan_dispatch_register(thunk_base + 0x200ULL, galvan_imp_0064_KERNEL32_dll_GetLongPathNameW, "KERNEL32.dll!GetLongPathNameW");
    galvan_dispatch_register(thunk_base + 0x208ULL, galvan_imp_0065_KERNEL32_dll_RemoveDirectoryW, "KERNEL32.dll!RemoveDirectoryW");
    galvan_dispatch_register(thunk_base + 0x210ULL, galvan_imp_0066_KERNEL32_dll_SetEndOfFile, "KERNEL32.dll!SetEndOfFile");
    galvan_dispatch_register(thunk_base + 0x218ULL, galvan_imp_0067_KERNEL32_dll_SetFileAttributesW, "KERNEL32.dll!SetFileAttributesW");
    galvan_dispatch_register(thunk_base + 0x220ULL, galvan_imp_0068_KERNEL32_dll_SetFilePointer, "KERNEL32.dll!SetFilePointer");
    galvan_dispatch_register(thunk_base + 0x228ULL, galvan_imp_0069_KERNEL32_dll_SetFileTime, "KERNEL32.dll!SetFileTime");
    galvan_dispatch_register(thunk_base + 0x230ULL, galvan_imp_0070_KERNEL32_dll_GetTempPathW, "KERNEL32.dll!GetTempPathW");
    galvan_dispatch_register(thunk_base + 0x238ULL, galvan_imp_0071_KERNEL32_dll_OutputDebugStringW, "KERNEL32.dll!OutputDebugStringW");
    galvan_dispatch_register(thunk_base + 0x240ULL, galvan_imp_0072_KERNEL32_dll_CloseHandle, "KERNEL32.dll!CloseHandle");
    galvan_dispatch_register(thunk_base + 0x248ULL, galvan_imp_0073_KERNEL32_dll_RaiseException, "KERNEL32.dll!RaiseException");
    galvan_dispatch_register(thunk_base + 0x250ULL, galvan_imp_0074_KERNEL32_dll_SetUnhandledExceptionFilter, "KERNEL32.dll!SetUnhandledExceptionFilter");
    galvan_dispatch_register(thunk_base + 0x258ULL, galvan_imp_0075_KERNEL32_dll_GetLastError, "KERNEL32.dll!GetLastError");
    galvan_dispatch_register(thunk_base + 0x260ULL, galvan_imp_0076_KERNEL32_dll_SetLastError, "KERNEL32.dll!SetLastError");
    galvan_dispatch_register(thunk_base + 0x268ULL, galvan_imp_0077_KERNEL32_dll_SetThreadErrorMode, "KERNEL32.dll!SetThreadErrorMode");
    galvan_dispatch_register(thunk_base + 0x270ULL, galvan_imp_0078_KERNEL32_dll_PeekNamedPipe, "KERNEL32.dll!PeekNamedPipe");
    galvan_dispatch_register(thunk_base + 0x278ULL, galvan_imp_0079_KERNEL32_dll_QueryPerformanceFrequency, "KERNEL32.dll!QueryPerformanceFrequency");
    galvan_dispatch_register(thunk_base + 0x280ULL, galvan_imp_0080_KERNEL32_dll_SetEvent, "KERNEL32.dll!SetEvent");
    galvan_dispatch_register(thunk_base + 0x288ULL, galvan_imp_0081_KERNEL32_dll_ResetEvent, "KERNEL32.dll!ResetEvent");
    galvan_dispatch_register(thunk_base + 0x290ULL, galvan_imp_0082_KERNEL32_dll_ReleaseSemaphore, "KERNEL32.dll!ReleaseSemaphore");
    galvan_dispatch_register(thunk_base + 0x298ULL, galvan_imp_0083_KERNEL32_dll_ReleaseMutex, "KERNEL32.dll!ReleaseMutex");
    galvan_dispatch_register(thunk_base + 0x2a0ULL, galvan_imp_0084_KERNEL32_dll_WaitForSingleObject, "KERNEL32.dll!WaitForSingleObject");
    galvan_dispatch_register(thunk_base + 0x2a8ULL, galvan_imp_0085_KERNEL32_dll_CreateMutexW, "KERNEL32.dll!CreateMutexW");
    galvan_dispatch_register(thunk_base + 0x2b0ULL, galvan_imp_0086_KERNEL32_dll_CreateEventW, "KERNEL32.dll!CreateEventW");
    galvan_dispatch_register(thunk_base + 0x2b8ULL, galvan_imp_0087_KERNEL32_dll_Sleep, "KERNEL32.dll!Sleep");
    galvan_dispatch_register(thunk_base + 0x2c0ULL, galvan_imp_0088_KERNEL32_dll_WaitForMultipleObjects, "KERNEL32.dll!WaitForMultipleObjects");
    galvan_dispatch_register(thunk_base + 0x2c8ULL, galvan_imp_0089_KERNEL32_dll_CreateSemaphoreW, "KERNEL32.dll!CreateSemaphoreW");
    galvan_dispatch_register(thunk_base + 0x2d0ULL, galvan_imp_0090_KERNEL32_dll_GetCurrentProcessId, "KERNEL32.dll!GetCurrentProcessId");
    galvan_dispatch_register(thunk_base + 0x2d8ULL, galvan_imp_0091_KERNEL32_dll_ExitProcess, "KERNEL32.dll!ExitProcess");
    galvan_dispatch_register(thunk_base + 0x2e0ULL, galvan_imp_0092_KERNEL32_dll_TerminateProcess, "KERNEL32.dll!TerminateProcess");
    galvan_dispatch_register(thunk_base + 0x2e8ULL, galvan_imp_0093_KERNEL32_dll_GetExitCodeProcess, "KERNEL32.dll!GetExitCodeProcess");
    galvan_dispatch_register(thunk_base + 0x2f0ULL, galvan_imp_0094_KERNEL32_dll_SwitchToThread, "KERNEL32.dll!SwitchToThread");
    galvan_dispatch_register(thunk_base + 0x2f8ULL, galvan_imp_0095_KERNEL32_dll_CreateThread, "KERNEL32.dll!CreateThread");
    galvan_dispatch_register(thunk_base + 0x300ULL, galvan_imp_0096_KERNEL32_dll_GetCurrentThread, "KERNEL32.dll!GetCurrentThread");
    galvan_dispatch_register(thunk_base + 0x308ULL, galvan_imp_0097_KERNEL32_dll_OpenThread, "KERNEL32.dll!OpenThread");
    galvan_dispatch_register(thunk_base + 0x310ULL, galvan_imp_0098_KERNEL32_dll_SetThreadPriority, "KERNEL32.dll!SetThreadPriority");
    galvan_dispatch_register(thunk_base + 0x318ULL, galvan_imp_0099_KERNEL32_dll_SuspendThread, "KERNEL32.dll!SuspendThread");
    galvan_dispatch_register(thunk_base + 0x320ULL, galvan_imp_0100_KERNEL32_dll_ResumeThread, "KERNEL32.dll!ResumeThread");
    galvan_dispatch_register(thunk_base + 0x328ULL, galvan_imp_0101_KERNEL32_dll_CreateProcessW, "KERNEL32.dll!CreateProcessW");
    galvan_dispatch_register(thunk_base + 0x330ULL, galvan_imp_0102_KERNEL32_dll_GetProcessId, "KERNEL32.dll!GetProcessId");
    galvan_dispatch_register(thunk_base + 0x338ULL, galvan_imp_0103_KERNEL32_dll_FlushProcessWriteBuffers, "KERNEL32.dll!FlushProcessWriteBuffers");
    galvan_dispatch_register(thunk_base + 0x340ULL, galvan_imp_0104_KERNEL32_dll_GetThreadContext, "KERNEL32.dll!GetThreadContext");
    galvan_dispatch_register(thunk_base + 0x348ULL, galvan_imp_0105_KERNEL32_dll_OpenProcess, "KERNEL32.dll!OpenProcess");
    galvan_dispatch_register(thunk_base + 0x350ULL, galvan_imp_0106_KERNEL32_dll_GetCurrentProcessorNumber, "KERNEL32.dll!GetCurrentProcessorNumber");
    galvan_dispatch_register(thunk_base + 0x358ULL, galvan_imp_0107_KERNEL32_dll_GetThreadIdealProcessorEx, "KERNEL32.dll!GetThreadIdealProcessorEx");
    galvan_dispatch_register(thunk_base + 0x360ULL, galvan_imp_0108_KERNEL32_dll_GlobalMemoryStatusEx, "KERNEL32.dll!GlobalMemoryStatusEx");
    galvan_dispatch_register(thunk_base + 0x368ULL, galvan_imp_0109_KERNEL32_dll_GetSystemInfo, "KERNEL32.dll!GetSystemInfo");
    galvan_dispatch_register(thunk_base + 0x370ULL, galvan_imp_0110_KERNEL32_dll_GetVersionExW, "KERNEL32.dll!GetVersionExW");
    galvan_dispatch_register(thunk_base + 0x378ULL, galvan_imp_0111_KERNEL32_dll_GetLogicalProcessorInformationEx, "KERNEL32.dll!GetLogicalProcessorInformationEx");
    galvan_dispatch_register(thunk_base + 0x380ULL, galvan_imp_0112_KERNEL32_dll_GetNativeSystemInfo, "KERNEL32.dll!GetNativeSystemInfo");
    galvan_dispatch_register(thunk_base + 0x388ULL, galvan_imp_0113_KERNEL32_dll_VirtualAlloc, "KERNEL32.dll!VirtualAlloc");
    galvan_dispatch_register(thunk_base + 0x390ULL, galvan_imp_0114_KERNEL32_dll_VirtualProtect, "KERNEL32.dll!VirtualProtect");
    galvan_dispatch_register(thunk_base + 0x398ULL, galvan_imp_0115_KERNEL32_dll_VirtualFree, "KERNEL32.dll!VirtualFree");
    galvan_dispatch_register(thunk_base + 0x3a0ULL, galvan_imp_0116_KERNEL32_dll_CreateFileMappingW, "KERNEL32.dll!CreateFileMappingW");
    galvan_dispatch_register(thunk_base + 0x3a8ULL, galvan_imp_0117_KERNEL32_dll_MapViewOfFile, "KERNEL32.dll!MapViewOfFile");
    galvan_dispatch_register(thunk_base + 0x3b0ULL, galvan_imp_0118_KERNEL32_dll_UnmapViewOfFile, "KERNEL32.dll!UnmapViewOfFile");
    galvan_dispatch_register(thunk_base + 0x3b8ULL, galvan_imp_0119_KERNEL32_dll_CreateMemoryResourceNotification, "KERNEL32.dll!CreateMemoryResourceNotification");
    galvan_dispatch_register(thunk_base + 0x3c0ULL, galvan_imp_0120_KERNEL32_dll_QueryMemoryResourceNotification, "KERNEL32.dll!QueryMemoryResourceNotification");
    galvan_dispatch_register(thunk_base + 0x3c8ULL, galvan_imp_0121_KERNEL32_dll_IsProcessInJob, "KERNEL32.dll!IsProcessInJob");
    galvan_dispatch_register(thunk_base + 0x3d0ULL, galvan_imp_0122_KERNEL32_dll_CreateJobObjectW, "KERNEL32.dll!CreateJobObjectW");
    galvan_dispatch_register(thunk_base + 0x3d8ULL, galvan_imp_0123_KERNEL32_dll_SetInformationJobObject, "KERNEL32.dll!SetInformationJobObject");
    galvan_dispatch_register(thunk_base + 0x3e0ULL, galvan_imp_0124_KERNEL32_dll_QueryInformationJobObject, "KERNEL32.dll!QueryInformationJobObject");
    galvan_dispatch_register(thunk_base + 0x3e8ULL, galvan_imp_0125_KERNEL32_dll_FreeLibrary, "KERNEL32.dll!FreeLibrary");
    galvan_dispatch_register(thunk_base + 0x3f0ULL, galvan_imp_0126_KERNEL32_dll_GetModuleFileNameW, "KERNEL32.dll!GetModuleFileNameW");
    galvan_dispatch_register(thunk_base + 0x3f8ULL, galvan_imp_0127_KERNEL32_dll_GetModuleHandleW, "KERNEL32.dll!GetModuleHandleW");
    galvan_dispatch_register(thunk_base + 0x400ULL, galvan_imp_0128_KERNEL32_dll_GetModuleHandleExW, "KERNEL32.dll!GetModuleHandleExW");
    galvan_dispatch_register(thunk_base + 0x408ULL, galvan_imp_0129_KERNEL32_dll_GetProcAddress, "KERNEL32.dll!GetProcAddress");
    galvan_dispatch_register(thunk_base + 0x410ULL, galvan_imp_0130_KERNEL32_dll_LoadResource, "KERNEL32.dll!LoadResource");
    galvan_dispatch_register(thunk_base + 0x418ULL, galvan_imp_0131_KERNEL32_dll_LockResource, "KERNEL32.dll!LockResource");
    galvan_dispatch_register(thunk_base + 0x420ULL, galvan_imp_0132_KERNEL32_dll_SizeofResource, "KERNEL32.dll!SizeofResource");
    galvan_dispatch_register(thunk_base + 0x428ULL, galvan_imp_0133_KERNEL32_dll_FindResourceW, "KERNEL32.dll!FindResourceW");
    galvan_dispatch_register(thunk_base + 0x430ULL, galvan_imp_0134_KERNEL32_dll_LoadLibraryW, "KERNEL32.dll!LoadLibraryW");
    galvan_dispatch_register(thunk_base + 0x438ULL, galvan_imp_0135_KERNEL32_dll_GetNumaNodeProcessorMaskEx, "KERNEL32.dll!GetNumaNodeProcessorMaskEx");
    galvan_dispatch_register(thunk_base + 0x440ULL, galvan_imp_0136_KERNEL32_dll_GlobalAlloc, "KERNEL32.dll!GlobalAlloc");
    galvan_dispatch_register(thunk_base + 0x448ULL, galvan_imp_0137_KERNEL32_dll_GlobalUnlock, "KERNEL32.dll!GlobalUnlock");
    galvan_dispatch_register(thunk_base + 0x450ULL, galvan_imp_0138_KERNEL32_dll_GlobalLock, "KERNEL32.dll!GlobalLock");
    galvan_dispatch_register(thunk_base + 0x458ULL, galvan_imp_0139_KERNEL32_dll_SetProcessAffinityMask, "KERNEL32.dll!SetProcessAffinityMask");
    galvan_dispatch_register(thunk_base + 0x460ULL, galvan_imp_0140_KERNEL32_dll_SetThreadAffinityMask, "KERNEL32.dll!SetThreadAffinityMask");
    galvan_dispatch_register(thunk_base + 0x468ULL, galvan_imp_0141_KERNEL32_dll_FormatMessageW, "KERNEL32.dll!FormatMessageW");
    galvan_dispatch_register(thunk_base + 0x470ULL, galvan_imp_0142_KERNEL32_dll_QueryFullProcessImageNameW, "KERNEL32.dll!QueryFullProcessImageNameW");
    galvan_dispatch_register(thunk_base + 0x478ULL, galvan_imp_0143_KERNEL32_dll_GetPrivateProfileIntW, "KERNEL32.dll!GetPrivateProfileIntW");
    galvan_dispatch_register(thunk_base + 0x480ULL, galvan_imp_0144_KERNEL32_dll_GetPrivateProfileStringW, "KERNEL32.dll!GetPrivateProfileStringW");
    galvan_dispatch_register(thunk_base + 0x488ULL, galvan_imp_0145_KERNEL32_dll_WritePrivateProfileStringW, "KERNEL32.dll!WritePrivateProfileStringW");
    galvan_dispatch_register(thunk_base + 0x490ULL, galvan_imp_0146_KERNEL32_dll_SetDllDirectoryW, "KERNEL32.dll!SetDllDirectoryW");
    galvan_dispatch_register(thunk_base + 0x498ULL, galvan_imp_0147_KERNEL32_dll_GetDllDirectoryW, "KERNEL32.dll!GetDllDirectoryW");
    galvan_dispatch_register(thunk_base + 0x4a0ULL, galvan_imp_0148_KERNEL32_dll_ReOpenFile, "KERNEL32.dll!ReOpenFile");
    galvan_dispatch_register(thunk_base + 0x4a8ULL, galvan_imp_0149_KERNEL32_dll_MoveFileW, "KERNEL32.dll!MoveFileW");
    galvan_dispatch_register(thunk_base + 0x4b0ULL, galvan_imp_0150_KERNEL32_dll_GetComputerNameW, "KERNEL32.dll!GetComputerNameW");
    galvan_dispatch_register(thunk_base + 0x4b8ULL, galvan_imp_0151_KERNEL32_dll_VerifyVersionInfoW, "KERNEL32.dll!VerifyVersionInfoW");
    galvan_dispatch_register(thunk_base + 0x4c0ULL, galvan_imp_0152_KERNEL32_dll_FileTimeToSystemTime, "KERNEL32.dll!FileTimeToSystemTime");
    galvan_dispatch_register(thunk_base + 0x4c8ULL, galvan_imp_0153_KERNEL32_dll_SystemTimeToFileTime, "KERNEL32.dll!SystemTimeToFileTime");
    galvan_dispatch_register(thunk_base + 0x4d0ULL, galvan_imp_0154_KERNEL32_dll_GetSystemPowerStatus, "KERNEL32.dll!GetSystemPowerStatus");
    galvan_dispatch_register(thunk_base + 0x4d8ULL, galvan_imp_0155_KERNEL32_dll_GetNumaProcessorNodeEx, "KERNEL32.dll!GetNumaProcessorNodeEx");
    galvan_dispatch_register(thunk_base + 0x4e0ULL, galvan_imp_0156_KERNEL32_dll_GetUserPreferredUILanguages, "KERNEL32.dll!GetUserPreferredUILanguages");
    galvan_dispatch_register(thunk_base + 0x4e8ULL, galvan_imp_0157_KERNEL32_dll_GetUserDefaultLocaleName, "KERNEL32.dll!GetUserDefaultLocaleName");
    galvan_dispatch_register(thunk_base + 0x4f0ULL, galvan_imp_0158_KERNEL32_dll_SetConsoleCtrlHandler, "KERNEL32.dll!SetConsoleCtrlHandler");
    galvan_dispatch_register(thunk_base + 0x4f8ULL, galvan_imp_0159_KERNEL32_dll_SetConsoleOutputCP, "KERNEL32.dll!SetConsoleOutputCP");
    galvan_dispatch_register(thunk_base + 0x500ULL, galvan_imp_0160_KERNEL32_dll_GetConsoleWindow, "KERNEL32.dll!GetConsoleWindow");
    galvan_dispatch_register(thunk_base + 0x508ULL, galvan_imp_0161_KERNEL32_dll_K32GetProcessMemoryInfo, "KERNEL32.dll!K32GetProcessMemoryInfo");
    galvan_dispatch_register(thunk_base + 0x510ULL, galvan_imp_0162_KERNEL32_dll_GetCurrentDirectoryW, "KERNEL32.dll!GetCurrentDirectoryW");
    galvan_dispatch_register(thunk_base + 0x518ULL, galvan_imp_0163_KERNEL32_dll_Process32FirstW, "KERNEL32.dll!Process32FirstW");
    galvan_dispatch_register(thunk_base + 0x520ULL, galvan_imp_0164_KERNEL32_dll_Process32NextW, "KERNEL32.dll!Process32NextW");
    galvan_dispatch_register(thunk_base + 0x528ULL, galvan_imp_0165_KERNEL32_dll_Thread32First, "KERNEL32.dll!Thread32First");
    galvan_dispatch_register(thunk_base + 0x530ULL, galvan_imp_0166_KERNEL32_dll_Thread32Next, "KERNEL32.dll!Thread32Next");
    galvan_dispatch_register(thunk_base + 0x538ULL, galvan_imp_0167_KERNEL32_dll_GetProcessTimes, "KERNEL32.dll!GetProcessTimes");
    galvan_dispatch_register(thunk_base + 0x540ULL, galvan_imp_0168_KERNEL32_dll_GetThreadTimes, "KERNEL32.dll!GetThreadTimes");
    galvan_dispatch_register(thunk_base + 0x548ULL, galvan_imp_0169_KERNEL32_dll_GetSystemTime, "KERNEL32.dll!GetSystemTime");
    galvan_dispatch_register(thunk_base + 0x550ULL, galvan_imp_0170_KERNEL32_dll_GetSystemTimeAsFileTime, "KERNEL32.dll!GetSystemTimeAsFileTime");
    galvan_dispatch_register(thunk_base + 0x558ULL, galvan_imp_0171_KERNEL32_dll_GetLocalTime, "KERNEL32.dll!GetLocalTime");
    galvan_dispatch_register(thunk_base + 0x560ULL, galvan_imp_0172_KERNEL32_dll_SetThreadGroupAffinity, "KERNEL32.dll!SetThreadGroupAffinity");
    galvan_dispatch_register(thunk_base + 0x568ULL, galvan_imp_0173_KERNEL32_dll_GetEnvironmentVariableA, "KERNEL32.dll!GetEnvironmentVariableA");
    galvan_dispatch_register(thunk_base + 0x570ULL, galvan_imp_0174_KERNEL32_dll_FlsAlloc, "KERNEL32.dll!FlsAlloc");
    galvan_dispatch_register(thunk_base + 0x578ULL, galvan_imp_0175_KERNEL32_dll_FlsSetValue, "KERNEL32.dll!FlsSetValue");
    galvan_dispatch_register(thunk_base + 0x580ULL, galvan_imp_0176_KERNEL32_dll_FlsFree, "KERNEL32.dll!FlsFree");
    galvan_dispatch_register(thunk_base + 0x588ULL, galvan_imp_0177_KERNEL32_dll_GetLargePageMinimum, "KERNEL32.dll!GetLargePageMinimum");
    galvan_dispatch_register(thunk_base + 0x590ULL, galvan_imp_0178_KERNEL32_dll_VirtualUnlock, "KERNEL32.dll!VirtualUnlock");
    galvan_dispatch_register(thunk_base + 0x598ULL, galvan_imp_0179_KERNEL32_dll_GetNumaHighestNodeNumber, "KERNEL32.dll!GetNumaHighestNodeNumber");
    galvan_dispatch_register(thunk_base + 0x5a0ULL, galvan_imp_0180_KERNEL32_dll_GetNumaProcessorNode, "KERNEL32.dll!GetNumaProcessorNode");
    galvan_dispatch_register(thunk_base + 0x5a8ULL, galvan_imp_0181_KERNEL32_dll_GetNumaNodeProcessorMask, "KERNEL32.dll!GetNumaNodeProcessorMask");
    galvan_dispatch_register(thunk_base + 0x5b0ULL, galvan_imp_0182_KERNEL32_dll_SetWaitableTimer, "KERNEL32.dll!SetWaitableTimer");
    galvan_dispatch_register(thunk_base + 0x5b8ULL, galvan_imp_0183_KERNEL32_dll_CreateWaitableTimerW, "KERNEL32.dll!CreateWaitableTimerW");
    galvan_dispatch_register(thunk_base + 0x5c0ULL, galvan_imp_0184_KERNEL32_dll_MulDiv, "KERNEL32.dll!MulDiv");
    galvan_dispatch_register(thunk_base + 0x5c8ULL, galvan_imp_0185_KERNEL32_dll_AllocConsole, "KERNEL32.dll!AllocConsole");
    galvan_dispatch_register(thunk_base + 0x5d0ULL, galvan_imp_0186_KERNEL32_dll_FreeConsole, "KERNEL32.dll!FreeConsole");
    galvan_dispatch_register(thunk_base + 0x5d8ULL, galvan_imp_0187_KERNEL32_dll_AttachConsole, "KERNEL32.dll!AttachConsole");
    galvan_dispatch_register(thunk_base + 0x5e0ULL, galvan_imp_0188_KERNEL32_dll_GetConsoleScreenBufferInfo, "KERNEL32.dll!GetConsoleScreenBufferInfo");
    galvan_dispatch_register(thunk_base + 0x5e8ULL, galvan_imp_0189_KERNEL32_dll_SetConsoleScreenBufferSize, "KERNEL32.dll!SetConsoleScreenBufferSize");
    galvan_dispatch_register(thunk_base + 0x5f0ULL, galvan_imp_0190_KERNEL32_dll_SetConsoleTextAttribute, "KERNEL32.dll!SetConsoleTextAttribute");
    galvan_dispatch_register(thunk_base + 0x5f8ULL, galvan_imp_0191_KERNEL32_dll_SetConsoleWindowInfo, "KERNEL32.dll!SetConsoleWindowInfo");
    galvan_dispatch_register(thunk_base + 0x600ULL, galvan_imp_0192_KERNEL32_dll_SetConsoleTitleW, "KERNEL32.dll!SetConsoleTitleW");
    galvan_dispatch_register(thunk_base + 0x608ULL, galvan_imp_0193_KERNEL32_dll_GetProcessHandleCount, "KERNEL32.dll!GetProcessHandleCount");
    galvan_dispatch_register(thunk_base + 0x610ULL, galvan_imp_0194_KERNEL32_dll_GetVersion, "KERNEL32.dll!GetVersion");
    galvan_dispatch_register(thunk_base + 0x618ULL, galvan_imp_0195_KERNEL32_dll_GetLocaleInfoW, "KERNEL32.dll!GetLocaleInfoW");
    galvan_dispatch_register(thunk_base + 0x620ULL, galvan_imp_0196_KERNEL32_dll_DeviceIoControl, "KERNEL32.dll!DeviceIoControl");
    galvan_dispatch_register(thunk_base + 0x628ULL, galvan_imp_0197_KERNEL32_dll_AddVectoredExceptionHandler, "KERNEL32.dll!AddVectoredExceptionHandler");
    galvan_dispatch_register(thunk_base + 0x630ULL, galvan_imp_0198_KERNEL32_dll_RemoveVectoredExceptionHandler, "KERNEL32.dll!RemoveVectoredExceptionHandler");
    galvan_dispatch_register(thunk_base + 0x638ULL, galvan_imp_0199_KERNEL32_dll_InitializeCriticalSectionAndSpinCount, "KERNEL32.dll!InitializeCriticalSectionAndSpinCount");
    galvan_dispatch_register(thunk_base + 0x640ULL, galvan_imp_0200_KERNEL32_dll_HeapAlloc, "KERNEL32.dll!HeapAlloc");
    galvan_dispatch_register(thunk_base + 0x648ULL, galvan_imp_0201_KERNEL32_dll_HeapFree, "KERNEL32.dll!HeapFree");
    galvan_dispatch_register(thunk_base + 0x650ULL, galvan_imp_0202_KERNEL32_dll_GetProcessHeap, "KERNEL32.dll!GetProcessHeap");
    galvan_dispatch_register(thunk_base + 0x658ULL, galvan_imp_0203_KERNEL32_dll_GetFileSize, "KERNEL32.dll!GetFileSize");
    galvan_dispatch_register(thunk_base + 0x660ULL, galvan_imp_0204_KERNEL32_dll_IsDebuggerPresent, "KERNEL32.dll!IsDebuggerPresent");
    galvan_dispatch_register(thunk_base + 0x668ULL, galvan_imp_0205_KERNEL32_dll_FlushViewOfFile, "KERNEL32.dll!FlushViewOfFile");
    galvan_dispatch_register(thunk_base + 0x670ULL, galvan_imp_0206_KERNEL32_dll_CreateIoCompletionPort, "KERNEL32.dll!CreateIoCompletionPort");
    galvan_dispatch_register(thunk_base + 0x678ULL, galvan_imp_0207_KERNEL32_dll_SetErrorMode, "KERNEL32.dll!SetErrorMode");
    galvan_dispatch_register(thunk_base + 0x680ULL, galvan_imp_0208_KERNEL32_dll_LocalFree, "KERNEL32.dll!LocalFree");
    galvan_dispatch_register(thunk_base + 0x688ULL, galvan_imp_0209_KERNEL32_dll_LoadLibraryExW, "KERNEL32.dll!LoadLibraryExW");
    galvan_dispatch_register(thunk_base + 0x690ULL, galvan_imp_0210_KERNEL32_dll_LocalAlloc, "KERNEL32.dll!LocalAlloc");
    galvan_dispatch_register(thunk_base + 0x698ULL, galvan_imp_0211_KERNEL32_dll_WideCharToMultiByte, "KERNEL32.dll!WideCharToMultiByte");
    galvan_dispatch_register(thunk_base + 0x6a0ULL, galvan_imp_0212_KERNEL32_dll_VirtualQueryEx, "KERNEL32.dll!VirtualQueryEx");
    galvan_dispatch_register(thunk_base + 0x6a8ULL, galvan_imp_0213_KERNEL32_dll_SetFilePointerEx, "KERNEL32.dll!SetFilePointerEx");
    galvan_dispatch_register(thunk_base + 0x6b0ULL, galvan_imp_0214_KERNEL32_dll_MultiByteToWideChar, "KERNEL32.dll!MultiByteToWideChar");
    galvan_dispatch_register(thunk_base + 0x6b8ULL, galvan_imp_0215_KERNEL32_dll_LoadLibraryA, "KERNEL32.dll!LoadLibraryA");
    galvan_dispatch_register(thunk_base + 0x6c0ULL, galvan_imp_0216_KERNEL32_dll_GetACP, "KERNEL32.dll!GetACP");
    galvan_dispatch_register(thunk_base + 0x6c8ULL, galvan_imp_0217_KERNEL32_dll_GetLocaleInfoEx, "KERNEL32.dll!GetLocaleInfoEx");
    galvan_dispatch_register(thunk_base + 0x6d0ULL, galvan_imp_0218_KERNEL32_dll_GetDynamicTimeZoneInformation, "KERNEL32.dll!GetDynamicTimeZoneInformation");
    galvan_dispatch_register(thunk_base + 0x6d8ULL, galvan_imp_0219_KERNEL32_dll_GetGeoInfoW, "KERNEL32.dll!GetGeoInfoW");
    galvan_dispatch_register(thunk_base + 0x6e0ULL, galvan_imp_0220_KERNEL32_dll_GetUserGeoID, "KERNEL32.dll!GetUserGeoID");
    galvan_dispatch_register(thunk_base + 0x6e8ULL, galvan_imp_0221_KERNEL32_dll_LCIDToLocaleName, "KERNEL32.dll!LCIDToLocaleName");
    galvan_dispatch_register(thunk_base + 0x6f0ULL, galvan_imp_0222_KERNEL32_dll_LocaleNameToLCID, "KERNEL32.dll!LocaleNameToLCID");
    galvan_dispatch_register(thunk_base + 0x6f8ULL, galvan_imp_0223_KERNEL32_dll_GetNumberFormatEx, "KERNEL32.dll!GetNumberFormatEx");
    galvan_dispatch_register(thunk_base + 0x700ULL, galvan_imp_0224_KERNEL32_dll_GetCurrencyFormatEx, "KERNEL32.dll!GetCurrencyFormatEx");
    galvan_dispatch_register(thunk_base + 0x708ULL, galvan_imp_0225_KERNEL32_dll_ResolveLocaleName, "KERNEL32.dll!ResolveLocaleName");
    galvan_dispatch_register(thunk_base + 0x710ULL, galvan_imp_0226_KERNEL32_dll_SystemTimeToTzSpecificLocalTime, "KERNEL32.dll!SystemTimeToTzSpecificLocalTime");
    galvan_dispatch_register(thunk_base + 0x718ULL, galvan_imp_0227_KERNEL32_dll_GetTimeZoneInformation, "KERNEL32.dll!GetTimeZoneInformation");
    galvan_dispatch_register(thunk_base + 0x720ULL, galvan_imp_0228_KERNEL32_dll_GetTimeFormatEx, "KERNEL32.dll!GetTimeFormatEx");
    galvan_dispatch_register(thunk_base + 0x728ULL, galvan_imp_0229_KERNEL32_dll_GetDateFormatEx, "KERNEL32.dll!GetDateFormatEx");
    galvan_dispatch_register(thunk_base + 0x730ULL, galvan_imp_0230_KERNEL32_dll_OutputDebugStringA, "KERNEL32.dll!OutputDebugStringA");
    galvan_dispatch_register(thunk_base + 0x738ULL, galvan_imp_0231_KERNEL32_dll_DuplicateHandle, "KERNEL32.dll!DuplicateHandle");
    galvan_dispatch_register(thunk_base + 0x740ULL, galvan_imp_0232_KERNEL32_dll_GetThreadId, "KERNEL32.dll!GetThreadId");
    galvan_dispatch_register(thunk_base + 0x748ULL, galvan_imp_0233_KERNEL32_dll_QueryUnbiasedInterruptTime, "KERNEL32.dll!QueryUnbiasedInterruptTime");
    galvan_dispatch_register(thunk_base + 0x750ULL, galvan_imp_0234_KERNEL32_dll_InitializeConditionVariable, "KERNEL32.dll!InitializeConditionVariable");
    galvan_dispatch_register(thunk_base + 0x758ULL, galvan_imp_0235_KERNEL32_dll_SleepConditionVariableCS, "KERNEL32.dll!SleepConditionVariableCS");
    galvan_dispatch_register(thunk_base + 0x760ULL, galvan_imp_0236_KERNEL32_dll_WakeAllConditionVariable, "KERNEL32.dll!WakeAllConditionVariable");
    galvan_dispatch_register(thunk_base + 0x768ULL, galvan_imp_0237_KERNEL32_dll_InitOnceExecuteOnce, "KERNEL32.dll!InitOnceExecuteOnce");
    galvan_dispatch_register(thunk_base + 0x770ULL, galvan_imp_0238_KERNEL32_dll_VirtualQuery, "KERNEL32.dll!VirtualQuery");
    galvan_dispatch_register(thunk_base + 0x778ULL, galvan_imp_0239_KERNEL32_dll_CreateFile2, "KERNEL32.dll!CreateFile2");
    galvan_dispatch_register(thunk_base + 0x780ULL, galvan_imp_0240_KERNEL32_dll_FormatMessageA, "KERNEL32.dll!FormatMessageA");
    galvan_dispatch_register(thunk_base + 0x788ULL, galvan_imp_0241_KERNEL32_dll_lstrlenA, "KERNEL32.dll!lstrlenA");
    galvan_dispatch_register(thunk_base + 0x790ULL, galvan_imp_0242_KERNEL32_dll_ReplaceFileW, "KERNEL32.dll!ReplaceFileW");
    galvan_dispatch_register(thunk_base + 0x798ULL, galvan_imp_0243_KERNEL32_dll_SwitchToFiber, "KERNEL32.dll!SwitchToFiber");
    galvan_dispatch_register(thunk_base + 0x7a0ULL, galvan_imp_0244_KERNEL32_dll_DeleteFiber, "KERNEL32.dll!DeleteFiber");
    galvan_dispatch_register(thunk_base + 0x7a8ULL, galvan_imp_0245_KERNEL32_dll_CreateFiber, "KERNEL32.dll!CreateFiber");
    galvan_dispatch_register(thunk_base + 0x7b0ULL, galvan_imp_0246_KERNEL32_dll_ConvertFiberToThread, "KERNEL32.dll!ConvertFiberToThread");
    galvan_dispatch_register(thunk_base + 0x7b8ULL, galvan_imp_0247_KERNEL32_dll_ConvertThreadToFiber, "KERNEL32.dll!ConvertThreadToFiber");
    galvan_dispatch_register(thunk_base + 0x7c0ULL, galvan_imp_0248_KERNEL32_dll_RtlCaptureStackBackTrace, "KERNEL32.dll!RtlCaptureStackBackTrace");
    galvan_dispatch_register(thunk_base + 0x7c8ULL, galvan_imp_0249_KERNEL32_dll_SetConsoleMode, "KERNEL32.dll!SetConsoleMode");
    galvan_dispatch_register(thunk_base + 0x7d0ULL, galvan_imp_0250_KERNEL32_dll_ReadConsoleA, "KERNEL32.dll!ReadConsoleA");
    galvan_dispatch_register(thunk_base + 0x7d8ULL, galvan_imp_0251_KERNEL32_dll_ReadConsoleW, "KERNEL32.dll!ReadConsoleW");
    galvan_dispatch_register(thunk_base + 0x7e0ULL, galvan_imp_0252_KERNEL32_dll_InitializeCriticalSectionEx, "KERNEL32.dll!InitializeCriticalSectionEx");
    galvan_dispatch_register(thunk_base + 0x7e8ULL, galvan_imp_0253_KERNEL32_dll_GetSystemDirectoryA, "KERNEL32.dll!GetSystemDirectoryA");
    galvan_dispatch_register(thunk_base + 0x7f0ULL, galvan_imp_0254_KERNEL32_dll_GetModuleHandleA, "KERNEL32.dll!GetModuleHandleA");
    galvan_dispatch_register(thunk_base + 0x7f8ULL, galvan_imp_0255_KERNEL32_dll_SleepEx, "KERNEL32.dll!SleepEx");
    galvan_dispatch_register(thunk_base + 0x800ULL, galvan_imp_0256_KERNEL32_dll_GetTickCount, "KERNEL32.dll!GetTickCount");
    galvan_dispatch_register(thunk_base + 0x808ULL, galvan_imp_0257_KERNEL32_dll_MoveFileExA, "KERNEL32.dll!MoveFileExA");
    galvan_dispatch_register(thunk_base + 0x810ULL, galvan_imp_0258_KERNEL32_dll_WaitForSingleObjectEx, "KERNEL32.dll!WaitForSingleObjectEx");
    galvan_dispatch_register(thunk_base + 0x818ULL, galvan_imp_0259_KERNEL32_dll_CompareFileTime, "KERNEL32.dll!CompareFileTime");
    galvan_dispatch_register(thunk_base + 0x820ULL, galvan_imp_0260_KERNEL32_dll_GetModuleFileNameA, "KERNEL32.dll!GetModuleFileNameA");
    galvan_dispatch_register(thunk_base + 0x828ULL, galvan_imp_0261_KERNEL32_dll_K32EnumProcessModules, "KERNEL32.dll!K32EnumProcessModules");
    galvan_dispatch_register(thunk_base + 0x830ULL, galvan_imp_0262_KERNEL32_dll_GetSystemDirectoryW, "KERNEL32.dll!GetSystemDirectoryW");
    galvan_dispatch_register(thunk_base + 0x838ULL, galvan_imp_0263_KERNEL32_dll_CreateProcessA, "KERNEL32.dll!CreateProcessA");
    galvan_dispatch_register(thunk_base + 0x840ULL, galvan_imp_0264_KERNEL32_dll_WriteConsoleA, "KERNEL32.dll!WriteConsoleA");
    galvan_dispatch_register(thunk_base + 0x848ULL, galvan_imp_0265_KERNEL32_dll_SetConsoleTitleA, "KERNEL32.dll!SetConsoleTitleA");
    galvan_dispatch_register(thunk_base + 0x850ULL, galvan_imp_0266_KERNEL32_dll_GetCommandLineA, "KERNEL32.dll!GetCommandLineA");
    galvan_dispatch_register(thunk_base + 0x858ULL, galvan_imp_0267_KERNEL32_dll_GetTempPathA, "KERNEL32.dll!GetTempPathA");
    galvan_dispatch_register(thunk_base + 0x860ULL, galvan_imp_0268_KERNEL32_dll_GetTempFileNameA, "KERNEL32.dll!GetTempFileNameA");
    galvan_dispatch_register(thunk_base + 0x868ULL, galvan_imp_0269_KERNEL32_dll_DebugBreak, "KERNEL32.dll!DebugBreak");
    galvan_dispatch_register(thunk_base + 0x870ULL, galvan_imp_0270_KERNEL32_dll_GetThreadPriority, "KERNEL32.dll!GetThreadPriority");
    galvan_dispatch_register(thunk_base + 0x878ULL, galvan_imp_0271_KERNEL32_dll_WakeConditionVariable, "KERNEL32.dll!WakeConditionVariable");
    galvan_dispatch_register(thunk_base + 0x880ULL, galvan_imp_0272_KERNEL32_dll_LoadLibraryExA, "KERNEL32.dll!LoadLibraryExA");
    galvan_dispatch_register(thunk_base + 0x888ULL, galvan_imp_0273_KERNEL32_dll_SetCurrentDirectoryW, "KERNEL32.dll!SetCurrentDirectoryW");
    galvan_dispatch_register(thunk_base + 0x890ULL, galvan_imp_0274_KERNEL32_dll_SleepConditionVariableSRW, "KERNEL32.dll!SleepConditionVariableSRW");
    galvan_dispatch_register(thunk_base + 0x898ULL, galvan_imp_0275_KERNEL32_dll_RtlCaptureContext, "KERNEL32.dll!RtlCaptureContext");
    galvan_dispatch_register(thunk_base + 0x8a0ULL, galvan_imp_0276_KERNEL32_dll_UnhandledExceptionFilter, "KERNEL32.dll!UnhandledExceptionFilter");
    galvan_dispatch_register(thunk_base + 0x8a8ULL, galvan_imp_0277_KERNEL32_dll_CreateDirectoryW, "KERNEL32.dll!CreateDirectoryW");
    galvan_dispatch_register(thunk_base + 0x8b0ULL, galvan_imp_0278_KERNEL32_dll_SetEnvironmentVariableW, "KERNEL32.dll!SetEnvironmentVariableW");
    galvan_dispatch_register(thunk_base + 0x8b8ULL, galvan_imp_0279_KERNEL32_dll_GetEnvironmentVariableW, "KERNEL32.dll!GetEnvironmentVariableW");
    galvan_dispatch_register(thunk_base + 0x8c0ULL, galvan_imp_0280_KERNEL32_dll_GetCommandLineW, "KERNEL32.dll!GetCommandLineW");
    galvan_dispatch_register(thunk_base + 0x8c8ULL, galvan_imp_0281_KERNEL32_dll_CreateToolhelp32Snapshot, "KERNEL32.dll!CreateToolhelp32Snapshot");
    galvan_dispatch_register(thunk_base + 0x8d0ULL, galvan_imp_0282_KERNEL32_dll_VerSetConditionMask, "KERNEL32.dll!VerSetConditionMask");
    galvan_dispatch_register(thunk_base + 0x8d8ULL, galvan_imp_0283_KERNEL32_dll_IsProcessorFeaturePresent, "KERNEL32.dll!IsProcessorFeaturePresent");
    galvan_dispatch_register(thunk_base + 0x8e0ULL, galvan_imp_0284_KERNEL32_dll_InitializeSListHead, "KERNEL32.dll!InitializeSListHead");
    galvan_dispatch_register(thunk_base + 0x8e8ULL, galvan_imp_0285_KERNEL32_dll_GetStartupInfoW, "KERNEL32.dll!GetStartupInfoW");
    galvan_dispatch_register(thunk_base + 0x8f0ULL, galvan_imp_0286_KERNEL32_dll_CreateSemaphoreA, "KERNEL32.dll!CreateSemaphoreA");
    galvan_dispatch_register(thunk_base + 0x8f8ULL, galvan_imp_0287_KERNEL32_dll_GetConsoleMode, "KERNEL32.dll!GetConsoleMode");
    galvan_dispatch_register(thunk_base + 0x900ULL, galvan_imp_0288_KERNEL32_dll_GetFileTime, "KERNEL32.dll!GetFileTime");
    galvan_dispatch_register(thunk_base + 0x908ULL, galvan_imp_0289_KERNEL32_dll_InitializeCriticalSection, "KERNEL32.dll!InitializeCriticalSection");
    galvan_dispatch_register(thunk_base + 0x910ULL, galvan_imp_0290_KERNEL32_dll_SetCriticalSectionSpinCount, "KERNEL32.dll!SetCriticalSectionSpinCount");
    galvan_dispatch_register(thunk_base + 0x918ULL, galvan_imp_0291_KERNEL32_dll_EnterCriticalSection, "KERNEL32.dll!EnterCriticalSection");
    galvan_dispatch_register(thunk_base + 0x920ULL, galvan_imp_0292_KERNEL32_dll_LeaveCriticalSection, "KERNEL32.dll!LeaveCriticalSection");
    galvan_dispatch_register(thunk_base + 0x928ULL, galvan_imp_0293_KERNEL32_dll_DeleteCriticalSection, "KERNEL32.dll!DeleteCriticalSection");
    galvan_dispatch_register(thunk_base + 0x930ULL, galvan_imp_0294_KERNEL32_dll_QueryPerformanceCounter, "KERNEL32.dll!QueryPerformanceCounter");
    galvan_dispatch_register(thunk_base + 0x938ULL, galvan_imp_0295_KERNEL32_dll_GetCurrentThreadId, "KERNEL32.dll!GetCurrentThreadId");
    galvan_dispatch_register(thunk_base + 0x940ULL, galvan_imp_0296_KERNEL32_dll_TlsAlloc, "KERNEL32.dll!TlsAlloc");
    galvan_dispatch_register(thunk_base + 0x948ULL, galvan_imp_0297_KERNEL32_dll_TlsGetValue, "KERNEL32.dll!TlsGetValue");
    galvan_dispatch_register(thunk_base + 0x950ULL, galvan_imp_0298_KERNEL32_dll_TlsSetValue, "KERNEL32.dll!TlsSetValue");
    galvan_dispatch_register(thunk_base + 0x958ULL, galvan_imp_0299_KERNEL32_dll_TlsFree, "KERNEL32.dll!TlsFree");
    galvan_dispatch_register(thunk_base + 0x960ULL, galvan_imp_0300_KERNEL32_dll_TryEnterCriticalSection, "KERNEL32.dll!TryEnterCriticalSection");
    galvan_dispatch_register(thunk_base + 0x968ULL, galvan_imp_0301_KERNEL32_dll_InitializeSRWLock, "KERNEL32.dll!InitializeSRWLock");
    galvan_dispatch_register(thunk_base + 0x970ULL, galvan_imp_0302_KERNEL32_dll_AcquireSRWLockShared, "KERNEL32.dll!AcquireSRWLockShared");
    galvan_dispatch_register(thunk_base + 0x978ULL, galvan_imp_0303_KERNEL32_dll_ReleaseSRWLockShared, "KERNEL32.dll!ReleaseSRWLockShared");
    galvan_dispatch_register(thunk_base + 0x980ULL, galvan_imp_0304_KERNEL32_dll_AcquireSRWLockExclusive, "KERNEL32.dll!AcquireSRWLockExclusive");
    galvan_dispatch_register(thunk_base + 0x988ULL, galvan_imp_0305_KERNEL32_dll_ReleaseSRWLockExclusive, "KERNEL32.dll!ReleaseSRWLockExclusive");
    galvan_dispatch_register(thunk_base + 0x990ULL, galvan_imp_0306_KERNEL32_dll_HeapSetInformation, "KERNEL32.dll!HeapSetInformation");
    galvan_dispatch_register(thunk_base + 0x998ULL, galvan_imp_0307_KERNEL32_dll_RtlLookupFunctionEntry, "KERNEL32.dll!RtlLookupFunctionEntry");
    galvan_dispatch_register(thunk_base + 0x9a0ULL, galvan_imp_0308_KERNEL32_dll_RtlVirtualUnwind, "KERNEL32.dll!RtlVirtualUnwind");
    galvan_dispatch_register(thunk_base + 0x9a8ULL, galvan_imp_0309_KERNEL32_dll_GetCurrentProcess, "KERNEL32.dll!GetCurrentProcess");
    galvan_dispatch_register(thunk_base + 0x9b0ULL, galvan_imp_0310_KERNEL32_dll_K32EnumProcessModulesEx, "KERNEL32.dll!K32EnumProcessModulesEx");
    galvan_dispatch_register(thunk_base + 0x9b8ULL, galvan_imp_0311_KERNEL32_dll_K32GetModuleFileNameExW, "KERNEL32.dll!K32GetModuleFileNameExW");
    galvan_dispatch_register(thunk_base + 0x9c0ULL, galvan_imp_0312_KERNEL32_dll_TryAcquireSRWLockExclusive, "KERNEL32.dll!TryAcquireSRWLockExclusive");
    galvan_dispatch_register(thunk_base + 0x9c8ULL, galvan_imp_0313_KERNEL32_dll_GetStdHandle, "KERNEL32.dll!GetStdHandle");
    galvan_dispatch_register(thunk_base + 0x9d0ULL, galvan_imp_0314_KERNEL32_dll_GetFileType, "KERNEL32.dll!GetFileType");
    galvan_dispatch_register(thunk_base + 0x9d8ULL, galvan_imp_0315_KERNEL32_dll_SetHandleInformation, "KERNEL32.dll!SetHandleInformation");
    galvan_dispatch_register(thunk_base + 0x9e0ULL, galvan_imp_0316_KERNEL32_dll_CreatePipe, "KERNEL32.dll!CreatePipe");
    galvan_dispatch_register(thunk_base + 0x9e8ULL, galvan_imp_0317_KERNEL32_dll_WriteConsoleW, "KERNEL32.dll!WriteConsoleW");
    galvan_dispatch_register(thunk_base + 0x9f0ULL, galvan_imp_0318_KERNEL32_dll_FindClose, "KERNEL32.dll!FindClose");
    galvan_dispatch_register(thunk_base + 0x9f8ULL, galvan_imp_0319_KERNEL32_dll_FindFirstFileW, "KERNEL32.dll!FindFirstFileW");
    galvan_dispatch_register(thunk_base + 0xa00ULL, galvan_imp_0320_KERNEL32_dll_GetOverlappedResult, "KERNEL32.dll!GetOverlappedResult");
    galvan_dispatch_register(thunk_base + 0xa08ULL, galvan_imp_0321_KERNEL32_dll_WriteFile, "KERNEL32.dll!WriteFile");
    galvan_dispatch_register(thunk_base + 0xa10ULL, galvan_imp_0322_KERNEL32_dll_ReadFile, "KERNEL32.dll!ReadFile");
    galvan_dispatch_register(thunk_base + 0xa18ULL, galvan_imp_0323_USER32_dll_DestroyAcceleratorTable, "USER32.dll!DestroyAcceleratorTable");
    galvan_dispatch_register(thunk_base + 0xa20ULL, galvan_imp_0324_USER32_dll_LoadAcceleratorsW, "USER32.dll!LoadAcceleratorsW");
    galvan_dispatch_register(thunk_base + 0xa28ULL, galvan_imp_0325_USER32_dll_EmptyClipboard, "USER32.dll!EmptyClipboard");
    galvan_dispatch_register(thunk_base + 0xa30ULL, galvan_imp_0326_USER32_dll_SetClipboardData, "USER32.dll!SetClipboardData");
    galvan_dispatch_register(thunk_base + 0xa38ULL, galvan_imp_0327_USER32_dll_CloseClipboard, "USER32.dll!CloseClipboard");
    galvan_dispatch_register(thunk_base + 0xa40ULL, galvan_imp_0328_USER32_dll_SetDlgItemTextW, "USER32.dll!SetDlgItemTextW");
    galvan_dispatch_register(thunk_base + 0xa48ULL, galvan_imp_0329_USER32_dll_GetDlgItem, "USER32.dll!GetDlgItem");
    galvan_dispatch_register(thunk_base + 0xa50ULL, galvan_imp_0330_USER32_dll_CreateDialogParamW, "USER32.dll!CreateDialogParamW");
    galvan_dispatch_register(thunk_base + 0xa58ULL, galvan_imp_0331_USER32_dll_IsWindowVisible, "USER32.dll!IsWindowVisible");
    galvan_dispatch_register(thunk_base + 0xa60ULL, galvan_imp_0332_USER32_dll_SetWindowPos, "USER32.dll!SetWindowPos");
    galvan_dispatch_register(thunk_base + 0xa68ULL, galvan_imp_0333_USER32_dll_ShowWindow, "USER32.dll!ShowWindow");
    galvan_dispatch_register(thunk_base + 0xa70ULL, galvan_imp_0334_USER32_dll_DestroyWindow, "USER32.dll!DestroyWindow");
    galvan_dispatch_register(thunk_base + 0xa78ULL, galvan_imp_0335_USER32_dll_IsChild, "USER32.dll!IsChild");
    galvan_dispatch_register(thunk_base + 0xa80ULL, galvan_imp_0336_USER32_dll_PostQuitMessage, "USER32.dll!PostQuitMessage");
    galvan_dispatch_register(thunk_base + 0xa88ULL, galvan_imp_0337_USER32_dll_SendMessageW, "USER32.dll!SendMessageW");
    galvan_dispatch_register(thunk_base + 0xa90ULL, galvan_imp_0338_USER32_dll_PeekMessageW, "USER32.dll!PeekMessageW");
    galvan_dispatch_register(thunk_base + 0xa98ULL, galvan_imp_0339_USER32_dll_DispatchMessageW, "USER32.dll!DispatchMessageW");
    galvan_dispatch_register(thunk_base + 0xaa0ULL, galvan_imp_0340_USER32_dll_TranslateMessage, "USER32.dll!TranslateMessage");
    galvan_dispatch_register(thunk_base + 0xaa8ULL, galvan_imp_0341_USER32_dll_GetMessageW, "USER32.dll!GetMessageW");
    galvan_dispatch_register(thunk_base + 0xab0ULL, galvan_imp_0342_USER32_dll_TranslateAcceleratorW, "USER32.dll!TranslateAcceleratorW");
    galvan_dispatch_register(thunk_base + 0xab8ULL, galvan_imp_0343_USER32_dll_OpenClipboard, "USER32.dll!OpenClipboard");
    galvan_dispatch_register(thunk_base + 0xac0ULL, galvan_imp_0344_USER32_dll_GetSystemMetrics, "USER32.dll!GetSystemMetrics");
    galvan_dispatch_register(thunk_base + 0xac8ULL, galvan_imp_0345_USER32_dll_MessageBoxA, "USER32.dll!MessageBoxA");
    galvan_dispatch_register(thunk_base + 0xad0ULL, galvan_imp_0346_USER32_dll_EnumDisplayDevicesA, "USER32.dll!EnumDisplayDevicesA");
    galvan_dispatch_register(thunk_base + 0xad8ULL, galvan_imp_0347_USER32_dll_GetUserObjectInformationW, "USER32.dll!GetUserObjectInformationW");
    galvan_dispatch_register(thunk_base + 0xae0ULL, galvan_imp_0348_USER32_dll_GetProcessWindowStation, "USER32.dll!GetProcessWindowStation");
    galvan_dispatch_register(thunk_base + 0xae8ULL, galvan_imp_0349_USER32_dll_GetIconInfo, "USER32.dll!GetIconInfo");
    galvan_dispatch_register(thunk_base + 0xaf0ULL, galvan_imp_0350_USER32_dll_DestroyIcon, "USER32.dll!DestroyIcon");
    galvan_dispatch_register(thunk_base + 0xaf8ULL, galvan_imp_0351_USER32_dll_DestroyCursor, "USER32.dll!DestroyCursor");
    galvan_dispatch_register(thunk_base + 0xb00ULL, galvan_imp_0352_USER32_dll_GetDesktopWindow, "USER32.dll!GetDesktopWindow");
    galvan_dispatch_register(thunk_base + 0xb08ULL, galvan_imp_0353_USER32_dll_SetWindowDisplayAffinity, "USER32.dll!SetWindowDisplayAffinity");
    galvan_dispatch_register(thunk_base + 0xb10ULL, galvan_imp_0354_USER32_dll_GetWindowDisplayAffinity, "USER32.dll!GetWindowDisplayAffinity");
    galvan_dispatch_register(thunk_base + 0xb18ULL, galvan_imp_0355_USER32_dll_ChangeDisplaySettingsExW, "USER32.dll!ChangeDisplaySettingsExW");
    galvan_dispatch_register(thunk_base + 0xb20ULL, galvan_imp_0356_USER32_dll_ChangeDisplaySettingsW, "USER32.dll!ChangeDisplaySettingsW");
    galvan_dispatch_register(thunk_base + 0xb28ULL, galvan_imp_0357_USER32_dll_MonitorFromPoint, "USER32.dll!MonitorFromPoint");
    galvan_dispatch_register(thunk_base + 0xb30ULL, galvan_imp_0358_USER32_dll_CreateIconIndirect, "USER32.dll!CreateIconIndirect");
    galvan_dispatch_register(thunk_base + 0xb38ULL, galvan_imp_0359_USER32_dll_LoadImageW, "USER32.dll!LoadImageW");
    galvan_dispatch_register(thunk_base + 0xb40ULL, galvan_imp_0360_USER32_dll_LoadCursorFromFileW, "USER32.dll!LoadCursorFromFileW");
    galvan_dispatch_register(thunk_base + 0xb48ULL, galvan_imp_0361_USER32_dll_GetClassLongPtrW, "USER32.dll!GetClassLongPtrW");
    galvan_dispatch_register(thunk_base + 0xb50ULL, galvan_imp_0362_USER32_dll_SetCursor, "USER32.dll!SetCursor");
    galvan_dispatch_register(thunk_base + 0xb58ULL, galvan_imp_0363_USER32_dll_SetCursorPos, "USER32.dll!SetCursorPos");
    galvan_dispatch_register(thunk_base + 0xb60ULL, galvan_imp_0364_USER32_dll_SetWindowRgn, "USER32.dll!SetWindowRgn");
    galvan_dispatch_register(thunk_base + 0xb68ULL, galvan_imp_0365_USER32_dll_GetForegroundWindow, "USER32.dll!GetForegroundWindow");
    galvan_dispatch_register(thunk_base + 0xb70ULL, galvan_imp_0366_USER32_dll_SetActiveWindow, "USER32.dll!SetActiveWindow");
    galvan_dispatch_register(thunk_base + 0xb78ULL, galvan_imp_0367_USER32_dll_DrawStateW, "USER32.dll!DrawStateW");
    galvan_dispatch_register(thunk_base + 0xb80ULL, galvan_imp_0368_USER32_dll_DeleteMenu, "USER32.dll!DeleteMenu");
    galvan_dispatch_register(thunk_base + 0xb88ULL, galvan_imp_0369_USER32_dll_EnableMenuItem, "USER32.dll!EnableMenuItem");
    galvan_dispatch_register(thunk_base + 0xb90ULL, galvan_imp_0370_USER32_dll_GetSystemMenu, "USER32.dll!GetSystemMenu");
    galvan_dispatch_register(thunk_base + 0xb98ULL, galvan_imp_0371_USER32_dll_IsWindowEnabled, "USER32.dll!IsWindowEnabled");
    galvan_dispatch_register(thunk_base + 0xba0ULL, galvan_imp_0372_USER32_dll_EnableWindow, "USER32.dll!EnableWindow");
    galvan_dispatch_register(thunk_base + 0xba8ULL, galvan_imp_0373_USER32_dll_RegisterTouchWindow, "USER32.dll!RegisterTouchWindow");
    galvan_dispatch_register(thunk_base + 0xbb0ULL, galvan_imp_0374_USER32_dll_SendInput, "USER32.dll!SendInput");
    galvan_dispatch_register(thunk_base + 0xbb8ULL, galvan_imp_0375_USER32_dll_GetFocus, "USER32.dll!GetFocus");
    galvan_dispatch_register(thunk_base + 0xbc0ULL, galvan_imp_0376_USER32_dll_GetActiveWindow, "USER32.dll!GetActiveWindow");
    galvan_dispatch_register(thunk_base + 0xbc8ULL, galvan_imp_0377_USER32_dll_AddClipboardFormatListener, "USER32.dll!AddClipboardFormatListener");
    galvan_dispatch_register(thunk_base + 0xbd0ULL, galvan_imp_0378_USER32_dll_GetClipboardData, "USER32.dll!GetClipboardData");
    galvan_dispatch_register(thunk_base + 0xbd8ULL, galvan_imp_0379_USER32_dll_IsZoomed, "USER32.dll!IsZoomed");
    galvan_dispatch_register(thunk_base + 0xbe0ULL, galvan_imp_0380_USER32_dll_SetWindowPlacement, "USER32.dll!SetWindowPlacement");
    galvan_dispatch_register(thunk_base + 0xbe8ULL, galvan_imp_0381_USER32_dll_FlashWindowEx, "USER32.dll!FlashWindowEx");
    galvan_dispatch_register(thunk_base + 0xbf0ULL, galvan_imp_0382_USER32_dll_SetLayeredWindowAttributes, "USER32.dll!SetLayeredWindowAttributes");
    galvan_dispatch_register(thunk_base + 0xbf8ULL, galvan_imp_0383_USER32_dll_PrintWindow, "USER32.dll!PrintWindow");
    galvan_dispatch_register(thunk_base + 0xc00ULL, galvan_imp_0384_USER32_dll_IsWindow, "USER32.dll!IsWindow");
    galvan_dispatch_register(thunk_base + 0xc08ULL, galvan_imp_0385_USER32_dll_GetKeyboardLayout, "USER32.dll!GetKeyboardLayout");
    galvan_dispatch_register(thunk_base + 0xc10ULL, galvan_imp_0386_USER32_dll_GetKeyboardLayoutList, "USER32.dll!GetKeyboardLayoutList");
    galvan_dispatch_register(thunk_base + 0xc18ULL, galvan_imp_0387_USER32_dll_ActivateKeyboardLayout, "USER32.dll!ActivateKeyboardLayout");
    galvan_dispatch_register(thunk_base + 0xc20ULL, galvan_imp_0388_USER32_dll_GetRawInputDeviceList, "USER32.dll!GetRawInputDeviceList");
    galvan_dispatch_register(thunk_base + 0xc28ULL, galvan_imp_0389_USER32_dll_RegisterRawInputDevices, "USER32.dll!RegisterRawInputDevices");
    galvan_dispatch_register(thunk_base + 0xc30ULL, galvan_imp_0390_USER32_dll_GetRawInputDeviceInfoA, "USER32.dll!GetRawInputDeviceInfoA");
    galvan_dispatch_register(thunk_base + 0xc38ULL, galvan_imp_0391_USER32_dll_GetRawInputData, "USER32.dll!GetRawInputData");
    galvan_dispatch_register(thunk_base + 0xc40ULL, galvan_imp_0392_USER32_dll_GetWindowInfo, "USER32.dll!GetWindowInfo");
    galvan_dispatch_register(thunk_base + 0xc48ULL, galvan_imp_0393_USER32_dll_MonitorFromRect, "USER32.dll!MonitorFromRect");
    galvan_dispatch_register(thunk_base + 0xc50ULL, galvan_imp_0394_USER32_dll_SystemParametersInfoW, "USER32.dll!SystemParametersInfoW");
    galvan_dispatch_register(thunk_base + 0xc58ULL, galvan_imp_0395_USER32_dll_DrawIconEx, "USER32.dll!DrawIconEx");
    galvan_dispatch_register(thunk_base + 0xc60ULL, galvan_imp_0396_USER32_dll_LoadIconW, "USER32.dll!LoadIconW");
    galvan_dispatch_register(thunk_base + 0xc68ULL, galvan_imp_0397_USER32_dll_LoadCursorW, "USER32.dll!LoadCursorW");
    galvan_dispatch_register(thunk_base + 0xc70ULL, galvan_imp_0398_USER32_dll_CallNextHookEx, "USER32.dll!CallNextHookEx");
    galvan_dispatch_register(thunk_base + 0xc78ULL, galvan_imp_0399_USER32_dll_UnhookWindowsHookEx, "USER32.dll!UnhookWindowsHookEx");
    galvan_dispatch_register(thunk_base + 0xc80ULL, galvan_imp_0400_USER32_dll_SetWindowsHookExW, "USER32.dll!SetWindowsHookExW");
    galvan_dispatch_register(thunk_base + 0xc88ULL, galvan_imp_0401_USER32_dll_EnumChildWindows, "USER32.dll!EnumChildWindows");
    galvan_dispatch_register(thunk_base + 0xc90ULL, galvan_imp_0402_USER32_dll_GetParent, "USER32.dll!GetParent");
    galvan_dispatch_register(thunk_base + 0xc98ULL, galvan_imp_0403_USER32_dll_PtInRect, "USER32.dll!PtInRect");
    galvan_dispatch_register(thunk_base + 0xca0ULL, galvan_imp_0404_USER32_dll_GetSysColor, "USER32.dll!GetSysColor");
    galvan_dispatch_register(thunk_base + 0xca8ULL, galvan_imp_0405_USER32_dll_ClipCursor, "USER32.dll!ClipCursor");
    galvan_dispatch_register(thunk_base + 0xcb0ULL, galvan_imp_0406_USER32_dll_WindowFromPoint, "USER32.dll!WindowFromPoint");
    galvan_dispatch_register(thunk_base + 0xcb8ULL, galvan_imp_0407_USER32_dll_MapWindowPoints, "USER32.dll!MapWindowPoints");
    galvan_dispatch_register(thunk_base + 0xcc0ULL, galvan_imp_0408_USER32_dll_ClientToScreen, "USER32.dll!ClientToScreen");
    galvan_dispatch_register(thunk_base + 0xcc8ULL, galvan_imp_0409_USER32_dll_GetClipCursor, "USER32.dll!GetClipCursor");
    galvan_dispatch_register(thunk_base + 0xcd0ULL, galvan_imp_0410_USER32_dll_GetCursorPos, "USER32.dll!GetCursorPos");
    galvan_dispatch_register(thunk_base + 0xcd8ULL, galvan_imp_0411_USER32_dll_ShowCursor, "USER32.dll!ShowCursor");
    galvan_dispatch_register(thunk_base + 0xce0ULL, galvan_imp_0412_USER32_dll_MessageBoxW, "USER32.dll!MessageBoxW");
    galvan_dispatch_register(thunk_base + 0xce8ULL, galvan_imp_0413_USER32_dll_AdjustWindowRectEx, "USER32.dll!AdjustWindowRectEx");
    galvan_dispatch_register(thunk_base + 0xcf0ULL, galvan_imp_0414_USER32_dll_GetWindowTextLengthW, "USER32.dll!GetWindowTextLengthW");
    galvan_dispatch_register(thunk_base + 0xcf8ULL, galvan_imp_0415_USER32_dll_GetWindowTextW, "USER32.dll!GetWindowTextW");
    galvan_dispatch_register(thunk_base + 0xd00ULL, galvan_imp_0416_USER32_dll_RedrawWindow, "USER32.dll!RedrawWindow");
    galvan_dispatch_register(thunk_base + 0xd08ULL, galvan_imp_0417_USER32_dll_ReleaseDC, "USER32.dll!ReleaseDC");
    galvan_dispatch_register(thunk_base + 0xd10ULL, galvan_imp_0418_USER32_dll_GetDCEx, "USER32.dll!GetDCEx");
    galvan_dispatch_register(thunk_base + 0xd18ULL, galvan_imp_0419_USER32_dll_GetDC, "USER32.dll!GetDC");
    galvan_dispatch_register(thunk_base + 0xd20ULL, galvan_imp_0420_USER32_dll_UpdateWindow, "USER32.dll!UpdateWindow");
    galvan_dispatch_register(thunk_base + 0xd28ULL, galvan_imp_0421_USER32_dll_InsertMenuItemW, "USER32.dll!InsertMenuItemW");
    galvan_dispatch_register(thunk_base + 0xd30ULL, galvan_imp_0422_USER32_dll_TrackPopupMenu, "USER32.dll!TrackPopupMenu");
    galvan_dispatch_register(thunk_base + 0xd38ULL, galvan_imp_0423_USER32_dll_CreatePopupMenu, "USER32.dll!CreatePopupMenu");
    galvan_dispatch_register(thunk_base + 0xd40ULL, galvan_imp_0424_USER32_dll_MsgWaitForMultipleObjects, "USER32.dll!MsgWaitForMultipleObjects");
    galvan_dispatch_register(thunk_base + 0xd48ULL, galvan_imp_0425_USER32_dll_ReleaseCapture, "USER32.dll!ReleaseCapture");
    galvan_dispatch_register(thunk_base + 0xd50ULL, galvan_imp_0426_USER32_dll_SetCapture, "USER32.dll!SetCapture");
    galvan_dispatch_register(thunk_base + 0xd58ULL, galvan_imp_0427_USER32_dll_GetCapture, "USER32.dll!GetCapture");
    galvan_dispatch_register(thunk_base + 0xd60ULL, galvan_imp_0428_USER32_dll_CloseTouchInputHandle, "USER32.dll!CloseTouchInputHandle");
    galvan_dispatch_register(thunk_base + 0xd68ULL, galvan_imp_0429_USER32_dll_GetTouchInputInfo, "USER32.dll!GetTouchInputInfo");
    galvan_dispatch_register(thunk_base + 0xd70ULL, galvan_imp_0430_USER32_dll_GetAsyncKeyState, "USER32.dll!GetAsyncKeyState");
    galvan_dispatch_register(thunk_base + 0xd78ULL, galvan_imp_0431_USER32_dll_GetKeyState, "USER32.dll!GetKeyState");
    galvan_dispatch_register(thunk_base + 0xd80ULL, galvan_imp_0432_USER32_dll_SetFocus, "USER32.dll!SetFocus");
    galvan_dispatch_register(thunk_base + 0xd88ULL, galvan_imp_0433_USER32_dll_GetDlgItemTextW, "USER32.dll!GetDlgItemTextW");
    galvan_dispatch_register(thunk_base + 0xd90ULL, galvan_imp_0434_USER32_dll_IsIconic, "USER32.dll!IsIconic");
    galvan_dispatch_register(thunk_base + 0xd98ULL, galvan_imp_0435_USER32_dll_GetWindowPlacement, "USER32.dll!GetWindowPlacement");
    galvan_dispatch_register(thunk_base + 0xda0ULL, galvan_imp_0436_USER32_dll_MoveWindow, "USER32.dll!MoveWindow");
    galvan_dispatch_register(thunk_base + 0xda8ULL, galvan_imp_0437_USER32_dll_CreateWindowExW, "USER32.dll!CreateWindowExW");
    galvan_dispatch_register(thunk_base + 0xdb0ULL, galvan_imp_0438_USER32_dll_RegisterClassExW, "USER32.dll!RegisterClassExW");
    galvan_dispatch_register(thunk_base + 0xdb8ULL, galvan_imp_0439_USER32_dll_UnregisterClassW, "USER32.dll!UnregisterClassW");
    galvan_dispatch_register(thunk_base + 0xdc0ULL, galvan_imp_0440_USER32_dll_RegisterClassW, "USER32.dll!RegisterClassW");
    galvan_dispatch_register(thunk_base + 0xdc8ULL, galvan_imp_0441_USER32_dll_DefWindowProcW, "USER32.dll!DefWindowProcW");
    galvan_dispatch_register(thunk_base + 0xdd0ULL, galvan_imp_0442_USER32_dll_PostMessageW, "USER32.dll!PostMessageW");
    galvan_dispatch_register(thunk_base + 0xdd8ULL, galvan_imp_0443_USER32_dll_GetMessageExtraInfo, "USER32.dll!GetMessageExtraInfo");
    galvan_dispatch_register(thunk_base + 0xde0ULL, galvan_imp_0444_USER32_dll_TrackMouseEvent, "USER32.dll!TrackMouseEvent");
    galvan_dispatch_register(thunk_base + 0xde8ULL, galvan_imp_0445_USER32_dll_DisableProcessWindowsGhosting, "USER32.dll!DisableProcessWindowsGhosting");
    galvan_dispatch_register(thunk_base + 0xdf0ULL, galvan_imp_0446_USER32_dll_MapVirtualKeyW, "USER32.dll!MapVirtualKeyW");
    galvan_dispatch_register(thunk_base + 0xdf8ULL, galvan_imp_0447_USER32_dll_EnumDisplayMonitors, "USER32.dll!EnumDisplayMonitors");
    galvan_dispatch_register(thunk_base + 0xe00ULL, galvan_imp_0448_USER32_dll_GetMonitorInfoW, "USER32.dll!GetMonitorInfoW");
    galvan_dispatch_register(thunk_base + 0xe08ULL, galvan_imp_0449_USER32_dll_MonitorFromWindow, "USER32.dll!MonitorFromWindow");
    galvan_dispatch_register(thunk_base + 0xe10ULL, galvan_imp_0450_USER32_dll_EnumDisplayDevicesW, "USER32.dll!EnumDisplayDevicesW");
    galvan_dispatch_register(thunk_base + 0xe18ULL, galvan_imp_0451_USER32_dll_EnumDisplaySettingsW, "USER32.dll!EnumDisplaySettingsW");
    galvan_dispatch_register(thunk_base + 0xe20ULL, galvan_imp_0452_USER32_dll_IsDialogMessageW, "USER32.dll!IsDialogMessageW");
    galvan_dispatch_register(thunk_base + 0xe28ULL, galvan_imp_0453_USER32_dll_GetWindowThreadProcessId, "USER32.dll!GetWindowThreadProcessId");
    galvan_dispatch_register(thunk_base + 0xe30ULL, galvan_imp_0454_USER32_dll_GetTopWindow, "USER32.dll!GetTopWindow");
    galvan_dispatch_register(thunk_base + 0xe38ULL, galvan_imp_0455_USER32_dll_SetWindowLongPtrW, "USER32.dll!SetWindowLongPtrW");
    galvan_dispatch_register(thunk_base + 0xe40ULL, galvan_imp_0456_USER32_dll_GetWindowLongPtrW, "USER32.dll!GetWindowLongPtrW");
    galvan_dispatch_register(thunk_base + 0xe48ULL, galvan_imp_0457_USER32_dll_SetWindowLongW, "USER32.dll!SetWindowLongW");
    galvan_dispatch_register(thunk_base + 0xe50ULL, galvan_imp_0458_USER32_dll_GetWindowLongW, "USER32.dll!GetWindowLongW");
    galvan_dispatch_register(thunk_base + 0xe58ULL, galvan_imp_0459_USER32_dll_FillRect, "USER32.dll!FillRect");
    galvan_dispatch_register(thunk_base + 0xe60ULL, galvan_imp_0460_USER32_dll_GetSysColorBrush, "USER32.dll!GetSysColorBrush");
    galvan_dispatch_register(thunk_base + 0xe68ULL, galvan_imp_0461_USER32_dll_ScreenToClient, "USER32.dll!ScreenToClient");
    galvan_dispatch_register(thunk_base + 0xe70ULL, galvan_imp_0462_USER32_dll_GetWindowRect, "USER32.dll!GetWindowRect");
    galvan_dispatch_register(thunk_base + 0xe78ULL, galvan_imp_0463_USER32_dll_GetClientRect, "USER32.dll!GetClientRect");
    galvan_dispatch_register(thunk_base + 0xe80ULL, galvan_imp_0464_USER32_dll_SetWindowTextW, "USER32.dll!SetWindowTextW");
    galvan_dispatch_register(thunk_base + 0xe88ULL, galvan_imp_0465_USER32_dll_InvalidateRect, "USER32.dll!InvalidateRect");
    galvan_dispatch_register(thunk_base + 0xe90ULL, galvan_imp_0466_USER32_dll_EndPaint, "USER32.dll!EndPaint");
    galvan_dispatch_register(thunk_base + 0xe98ULL, galvan_imp_0467_USER32_dll_BeginPaint, "USER32.dll!BeginPaint");
    galvan_dispatch_register(thunk_base + 0xea0ULL, galvan_imp_0468_USER32_dll_AllowSetForegroundWindow, "USER32.dll!AllowSetForegroundWindow");
    galvan_dispatch_register(thunk_base + 0xea8ULL, galvan_imp_0469_USER32_dll_SetForegroundWindow, "USER32.dll!SetForegroundWindow");
    galvan_dispatch_register(thunk_base + 0xeb0ULL, galvan_imp_0470_USER32_dll_DrawTextW, "USER32.dll!DrawTextW");
    galvan_dispatch_register(thunk_base + 0xeb8ULL, galvan_imp_0471_GDI32_dll_GetTextExtentPoint32W, "GDI32.dll!GetTextExtentPoint32W");
    galvan_dispatch_register(thunk_base + 0xec0ULL, galvan_imp_0472_GDI32_dll_DeleteDC, "GDI32.dll!DeleteDC");
    galvan_dispatch_register(thunk_base + 0xec8ULL, galvan_imp_0473_GDI32_dll_SelectObject, "GDI32.dll!SelectObject");
    galvan_dispatch_register(thunk_base + 0xed0ULL, galvan_imp_0474_GDI32_dll_SetBkMode, "GDI32.dll!SetBkMode");
    galvan_dispatch_register(thunk_base + 0xed8ULL, galvan_imp_0475_GDI32_dll_CombineRgn, "GDI32.dll!CombineRgn");
    galvan_dispatch_register(thunk_base + 0xee0ULL, galvan_imp_0476_GDI32_dll_CreateFontIndirectW, "GDI32.dll!CreateFontIndirectW");
    galvan_dispatch_register(thunk_base + 0xee8ULL, galvan_imp_0477_GDI32_dll_CreateFontW, "GDI32.dll!CreateFontW");
    galvan_dispatch_register(thunk_base + 0xef0ULL, galvan_imp_0478_GDI32_dll_CreatePen, "GDI32.dll!CreatePen");
    galvan_dispatch_register(thunk_base + 0xef8ULL, galvan_imp_0479_GDI32_dll_CreateRectRgn, "GDI32.dll!CreateRectRgn");
    galvan_dispatch_register(thunk_base + 0xf00ULL, galvan_imp_0480_GDI32_dll_CreateSolidBrush, "GDI32.dll!CreateSolidBrush");
    galvan_dispatch_register(thunk_base + 0xf08ULL, galvan_imp_0481_GDI32_dll_DeleteObject, "GDI32.dll!DeleteObject");
    galvan_dispatch_register(thunk_base + 0xf10ULL, galvan_imp_0482_GDI32_dll_GetDeviceCaps, "GDI32.dll!GetDeviceCaps");
    galvan_dispatch_register(thunk_base + 0xf18ULL, galvan_imp_0483_GDI32_dll_SetPixel, "GDI32.dll!SetPixel");
    galvan_dispatch_register(thunk_base + 0xf20ULL, galvan_imp_0484_GDI32_dll_SwapBuffers, "GDI32.dll!SwapBuffers");
    galvan_dispatch_register(thunk_base + 0xf28ULL, galvan_imp_0485_GDI32_dll_SetPixelFormat, "GDI32.dll!SetPixelFormat");
    galvan_dispatch_register(thunk_base + 0xf30ULL, galvan_imp_0486_GDI32_dll_ChoosePixelFormat, "GDI32.dll!ChoosePixelFormat");
    galvan_dispatch_register(thunk_base + 0xf38ULL, galvan_imp_0487_GDI32_dll_GetObjectW, "GDI32.dll!GetObjectW");
    galvan_dispatch_register(thunk_base + 0xf40ULL, galvan_imp_0488_GDI32_dll_CreateDIBSection, "GDI32.dll!CreateDIBSection");
    galvan_dispatch_register(thunk_base + 0xf48ULL, galvan_imp_0489_GDI32_dll_SetTextAlign, "GDI32.dll!SetTextAlign");
    galvan_dispatch_register(thunk_base + 0xf50ULL, galvan_imp_0490_GDI32_dll_PtInRegion, "GDI32.dll!PtInRegion");
    galvan_dispatch_register(thunk_base + 0xf58ULL, galvan_imp_0491_GDI32_dll_GetPixel, "GDI32.dll!GetPixel");
    galvan_dispatch_register(thunk_base + 0xf60ULL, galvan_imp_0492_GDI32_dll_GetDIBits, "GDI32.dll!GetDIBits");
    galvan_dispatch_register(thunk_base + 0xf68ULL, galvan_imp_0493_GDI32_dll_CreateRoundRectRgn, "GDI32.dll!CreateRoundRectRgn");
    galvan_dispatch_register(thunk_base + 0xf70ULL, galvan_imp_0494_GDI32_dll_CreateCompatibleBitmap, "GDI32.dll!CreateCompatibleBitmap");
    galvan_dispatch_register(thunk_base + 0xf78ULL, galvan_imp_0495_GDI32_dll_CreateBitmap, "GDI32.dll!CreateBitmap");
    galvan_dispatch_register(thunk_base + 0xf80ULL, galvan_imp_0496_GDI32_dll_Polygon, "GDI32.dll!Polygon");
    galvan_dispatch_register(thunk_base + 0xf88ULL, galvan_imp_0497_GDI32_dll_ExtTextOutW, "GDI32.dll!ExtTextOutW");
    galvan_dispatch_register(thunk_base + 0xf90ULL, galvan_imp_0498_GDI32_dll_TextOutW, "GDI32.dll!TextOutW");
    galvan_dispatch_register(thunk_base + 0xf98ULL, galvan_imp_0499_GDI32_dll_MoveToEx, "GDI32.dll!MoveToEx");
    galvan_dispatch_register(thunk_base + 0xfa0ULL, galvan_imp_0500_GDI32_dll_SetTextColor, "GDI32.dll!SetTextColor");
    galvan_dispatch_register(thunk_base + 0xfa8ULL, galvan_imp_0501_GDI32_dll_SetBkColor, "GDI32.dll!SetBkColor");
    galvan_dispatch_register(thunk_base + 0xfb0ULL, galvan_imp_0502_GDI32_dll_RoundRect, "GDI32.dll!RoundRect");
    galvan_dispatch_register(thunk_base + 0xfb8ULL, galvan_imp_0503_GDI32_dll_Rectangle, "GDI32.dll!Rectangle");
    galvan_dispatch_register(thunk_base + 0xfc0ULL, galvan_imp_0504_GDI32_dll_LineTo, "GDI32.dll!LineTo");
    galvan_dispatch_register(thunk_base + 0xfc8ULL, galvan_imp_0505_GDI32_dll_GetStockObject, "GDI32.dll!GetStockObject");
    galvan_dispatch_register(thunk_base + 0xfd0ULL, galvan_imp_0506_GDI32_dll_CreateCompatibleDC, "GDI32.dll!CreateCompatibleDC");
    galvan_dispatch_register(thunk_base + 0xfd8ULL, galvan_imp_0507_ADVAPI32_dll_RegQueryValueExW, "ADVAPI32.dll!RegQueryValueExW");
    galvan_dispatch_register(thunk_base + 0xfe0ULL, galvan_imp_0508_ADVAPI32_dll_DeregisterEventSource, "ADVAPI32.dll!DeregisterEventSource");
    galvan_dispatch_register(thunk_base + 0xfe8ULL, galvan_imp_0509_ADVAPI32_dll_RegisterEventSourceW, "ADVAPI32.dll!RegisterEventSourceW");
    galvan_dispatch_register(thunk_base + 0xff0ULL, galvan_imp_0510_ADVAPI32_dll_ReportEventW, "ADVAPI32.dll!ReportEventW");
    galvan_dispatch_register(thunk_base + 0xff8ULL, galvan_imp_0511_ADVAPI32_dll_GetUserNameW, "ADVAPI32.dll!GetUserNameW");
    galvan_dispatch_register(thunk_base + 0x1000ULL, galvan_imp_0512_ADVAPI32_dll_RegCloseKey, "ADVAPI32.dll!RegCloseKey");
    galvan_dispatch_register(thunk_base + 0x1008ULL, galvan_imp_0513_ADVAPI32_dll_RegCreateKeyExW, "ADVAPI32.dll!RegCreateKeyExW");
    galvan_dispatch_register(thunk_base + 0x1010ULL, galvan_imp_0514_ADVAPI32_dll_RegDeleteKeyW, "ADVAPI32.dll!RegDeleteKeyW");
    galvan_dispatch_register(thunk_base + 0x1018ULL, galvan_imp_0515_ADVAPI32_dll_RegDeleteValueW, "ADVAPI32.dll!RegDeleteValueW");
    galvan_dispatch_register(thunk_base + 0x1020ULL, galvan_imp_0516_ADVAPI32_dll_RegEnumKeyExW, "ADVAPI32.dll!RegEnumKeyExW");
    galvan_dispatch_register(thunk_base + 0x1028ULL, galvan_imp_0517_ADVAPI32_dll_RegEnumValueW, "ADVAPI32.dll!RegEnumValueW");
    galvan_dispatch_register(thunk_base + 0x1030ULL, galvan_imp_0518_ADVAPI32_dll_RegOpenKeyExW, "ADVAPI32.dll!RegOpenKeyExW");
    galvan_dispatch_register(thunk_base + 0x1038ULL, galvan_imp_0519_ADVAPI32_dll_CryptDestroyKey, "ADVAPI32.dll!CryptDestroyKey");
    galvan_dispatch_register(thunk_base + 0x1040ULL, galvan_imp_0520_ADVAPI32_dll_RegSetValueExW, "ADVAPI32.dll!RegSetValueExW");
    galvan_dispatch_register(thunk_base + 0x1048ULL, galvan_imp_0521_ADVAPI32_dll_OpenProcessToken, "ADVAPI32.dll!OpenProcessToken");
    galvan_dispatch_register(thunk_base + 0x1050ULL, galvan_imp_0522_ADVAPI32_dll_AdjustTokenPrivileges, "ADVAPI32.dll!AdjustTokenPrivileges");
    galvan_dispatch_register(thunk_base + 0x1058ULL, galvan_imp_0523_ADVAPI32_dll_LookupPrivilegeValueW, "ADVAPI32.dll!LookupPrivilegeValueW");
    galvan_dispatch_register(thunk_base + 0x1060ULL, galvan_imp_0524_ADVAPI32_dll_AllocateLocallyUniqueId, "ADVAPI32.dll!AllocateLocallyUniqueId");
    galvan_dispatch_register(thunk_base + 0x1068ULL, galvan_imp_0525_ADVAPI32_dll_CryptSetHashParam, "ADVAPI32.dll!CryptSetHashParam");
    galvan_dispatch_register(thunk_base + 0x1070ULL, galvan_imp_0526_ADVAPI32_dll_CryptGetProvParam, "ADVAPI32.dll!CryptGetProvParam");
    galvan_dispatch_register(thunk_base + 0x1078ULL, galvan_imp_0527_ADVAPI32_dll_CryptReleaseContext, "ADVAPI32.dll!CryptReleaseContext");
    galvan_dispatch_register(thunk_base + 0x1080ULL, galvan_imp_0528_ADVAPI32_dll_CryptGetUserKey, "ADVAPI32.dll!CryptGetUserKey");
    galvan_dispatch_register(thunk_base + 0x1088ULL, galvan_imp_0529_ADVAPI32_dll_CryptExportKey, "ADVAPI32.dll!CryptExportKey");
    galvan_dispatch_register(thunk_base + 0x1090ULL, galvan_imp_0530_ADVAPI32_dll_CryptDecrypt, "ADVAPI32.dll!CryptDecrypt");
    galvan_dispatch_register(thunk_base + 0x1098ULL, galvan_imp_0531_ADVAPI32_dll_CryptCreateHash, "ADVAPI32.dll!CryptCreateHash");
    galvan_dispatch_register(thunk_base + 0x10a0ULL, galvan_imp_0532_ADVAPI32_dll_CryptDestroyHash, "ADVAPI32.dll!CryptDestroyHash");
    galvan_dispatch_register(thunk_base + 0x10a8ULL, galvan_imp_0533_ADVAPI32_dll_CryptSignHashW, "ADVAPI32.dll!CryptSignHashW");
    galvan_dispatch_register(thunk_base + 0x10b0ULL, galvan_imp_0534_ADVAPI32_dll_CryptEnumProvidersW, "ADVAPI32.dll!CryptEnumProvidersW");
    galvan_dispatch_register(thunk_base + 0x10b8ULL, galvan_imp_0535_ADVAPI32_dll_CryptAcquireContextW, "ADVAPI32.dll!CryptAcquireContextW");
    galvan_dispatch_register(thunk_base + 0x10c0ULL, galvan_imp_0536_SHELL32_dll_ShellExecuteExW, "SHELL32.dll!ShellExecuteExW");
    galvan_dispatch_register(thunk_base + 0x10c8ULL, galvan_imp_0537_SHELL32_dll_CommandLineToArgvW, "SHELL32.dll!CommandLineToArgvW");
    galvan_dispatch_register(thunk_base + 0x10d0ULL, galvan_imp_0538_SHELL32_dll_SHGetKnownFolderPath, "SHELL32.dll!SHGetKnownFolderPath");
    galvan_dispatch_register(thunk_base + 0x10d8ULL, galvan_imp_0539_SHELL32_dll_SHGetFolderPathW, "SHELL32.dll!SHGetFolderPathW");
    galvan_dispatch_register(thunk_base + 0x10e0ULL, galvan_imp_0540_SHELL32_dll_ShellExecuteW, "SHELL32.dll!ShellExecuteW");
    galvan_dispatch_register(thunk_base + 0x10e8ULL, galvan_imp_0541_ole32_dll_RevokeDragDrop, "ole32.dll!RevokeDragDrop");
    galvan_dispatch_register(thunk_base + 0x10f0ULL, galvan_imp_0542_ole32_dll_RegisterDragDrop, "ole32.dll!RegisterDragDrop");
    galvan_dispatch_register(thunk_base + 0x10f8ULL, galvan_imp_0543_ole32_dll_PropVariantCopy, "ole32.dll!PropVariantCopy");
    galvan_dispatch_register(thunk_base + 0x1100ULL, galvan_imp_0544_ole32_dll_OleUninitialize, "ole32.dll!OleUninitialize");
    galvan_dispatch_register(thunk_base + 0x1108ULL, galvan_imp_0545_ole32_dll_OleInitialize, "ole32.dll!OleInitialize");
    galvan_dispatch_register(thunk_base + 0x1110ULL, galvan_imp_0546_ole32_dll_IIDFromString, "ole32.dll!IIDFromString");
    galvan_dispatch_register(thunk_base + 0x1118ULL, galvan_imp_0547_ole32_dll_CoCreateGuid, "ole32.dll!CoCreateGuid");
    galvan_dispatch_register(thunk_base + 0x1120ULL, galvan_imp_0548_ole32_dll_StringFromGUID2, "ole32.dll!StringFromGUID2");
    galvan_dispatch_register(thunk_base + 0x1128ULL, galvan_imp_0549_ole32_dll_CoCreateInstance, "ole32.dll!CoCreateInstance");
    galvan_dispatch_register(thunk_base + 0x1130ULL, galvan_imp_0550_ole32_dll_CoInitializeEx, "ole32.dll!CoInitializeEx");
    galvan_dispatch_register(thunk_base + 0x1138ULL, galvan_imp_0551_ole32_dll_CoUninitialize, "ole32.dll!CoUninitialize");
    galvan_dispatch_register(thunk_base + 0x1140ULL, galvan_imp_0552_ole32_dll_ReleaseStgMedium, "ole32.dll!ReleaseStgMedium");
    galvan_dispatch_register(thunk_base + 0x1148ULL, galvan_imp_0553_ole32_dll_CoTaskMemFree, "ole32.dll!CoTaskMemFree");
    galvan_dispatch_register(thunk_base + 0x1150ULL, galvan_imp_0554_ole32_dll_PropVariantClear, "ole32.dll!PropVariantClear");
    galvan_dispatch_register(thunk_base + 0x1158ULL, galvan_imp_0555_ole32_dll_CoInitialize, "ole32.dll!CoInitialize");
    galvan_dispatch_register(thunk_base + 0x1160ULL, galvan_imp_0556_OLEAUT32_dll_ordinal_411, "OLEAUT32.dll!ordinal_411");
    galvan_dispatch_register(thunk_base + 0x1168ULL, galvan_imp_0557_OLEAUT32_dll_ordinal_26, "OLEAUT32.dll!ordinal_26");
    galvan_dispatch_register(thunk_base + 0x1170ULL, galvan_imp_0558_OLEAUT32_dll_ordinal_6, "OLEAUT32.dll!ordinal_6");
    galvan_dispatch_register(thunk_base + 0x1178ULL, galvan_imp_0559_OLEAUT32_dll_ordinal_2, "OLEAUT32.dll!ordinal_2");
    galvan_dispatch_register(thunk_base + 0x1180ULL, galvan_imp_0560_OLEAUT32_dll_ordinal_10, "OLEAUT32.dll!ordinal_10");
    galvan_dispatch_register(thunk_base + 0x1188ULL, galvan_imp_0561_IPHLPAPI_DLL_IcmpCloseHandle, "IPHLPAPI.DLL!IcmpCloseHandle");
    galvan_dispatch_register(thunk_base + 0x1190ULL, galvan_imp_0562_IPHLPAPI_DLL_IcmpSendEcho, "IPHLPAPI.DLL!IcmpSendEcho");
    galvan_dispatch_register(thunk_base + 0x1198ULL, galvan_imp_0563_IPHLPAPI_DLL_IcmpCreateFile, "IPHLPAPI.DLL!IcmpCreateFile");
    galvan_dispatch_register(thunk_base + 0x11a0ULL, galvan_imp_0564_IPHLPAPI_DLL_GetAdaptersInfo, "IPHLPAPI.DLL!GetAdaptersInfo");
    galvan_dispatch_register(thunk_base + 0x11a8ULL, galvan_imp_0565_IPHLPAPI_DLL_GetAdaptersAddresses, "IPHLPAPI.DLL!GetAdaptersAddresses");
    galvan_dispatch_register(thunk_base + 0x11b0ULL, galvan_imp_0566_SETUPAPI_dll_SetupDiGetClassDevsW, "SETUPAPI.dll!SetupDiGetClassDevsW");
    galvan_dispatch_register(thunk_base + 0x11b8ULL, galvan_imp_0567_SETUPAPI_dll_CM_Get_Device_IDW, "SETUPAPI.dll!CM_Get_Device_IDW");
    galvan_dispatch_register(thunk_base + 0x11c0ULL, galvan_imp_0568_SETUPAPI_dll_SetupDiEnumDeviceInfo, "SETUPAPI.dll!SetupDiEnumDeviceInfo");
    galvan_dispatch_register(thunk_base + 0x11c8ULL, galvan_imp_0569_SETUPAPI_dll_SetupDiDestroyDeviceInfoList, "SETUPAPI.dll!SetupDiDestroyDeviceInfoList");
    galvan_dispatch_register(thunk_base + 0x11d0ULL, galvan_imp_0570_SETUPAPI_dll_SetupDiGetDevicePropertyW, "SETUPAPI.dll!SetupDiGetDevicePropertyW");
    galvan_dispatch_register(thunk_base + 0x11d8ULL, galvan_imp_0571_SETUPAPI_dll_SetupDiOpenDevRegKey, "SETUPAPI.dll!SetupDiOpenDevRegKey");
    galvan_dispatch_register(thunk_base + 0x11e0ULL, galvan_imp_0572_SETUPAPI_dll_SetupDiGetClassDevsExW, "SETUPAPI.dll!SetupDiGetClassDevsExW");
    galvan_dispatch_register(thunk_base + 0x11e8ULL, galvan_imp_0573_api_ms_win_core_synch_l1_2_0_dll_WaitOnAddress, "api-ms-win-core-synch-l1-2-0.dll!WaitOnAddress");
    galvan_dispatch_register(thunk_base + 0x11f0ULL, galvan_imp_0574_api_ms_win_core_synch_l1_2_0_dll_WakeByAddressSingle, "api-ms-win-core-synch-l1-2-0.dll!WakeByAddressSingle");
    galvan_dispatch_register(thunk_base + 0x11f8ULL, galvan_imp_0575_dwmapi_dll_DwmIsCompositionEnabled, "dwmapi.dll!DwmIsCompositionEnabled");
    galvan_dispatch_register(thunk_base + 0x1200ULL, galvan_imp_0576_dwmapi_dll_DwmGetCompositionTimingInfo, "dwmapi.dll!DwmGetCompositionTimingInfo");
    galvan_dispatch_register(thunk_base + 0x1208ULL, galvan_imp_0577_dwmapi_dll_DwmFlush, "dwmapi.dll!DwmFlush");
    galvan_dispatch_register(thunk_base + 0x1210ULL, galvan_imp_0578_dwmapi_dll_DwmSetWindowAttribute, "dwmapi.dll!DwmSetWindowAttribute");
    galvan_dispatch_register(thunk_base + 0x1218ULL, galvan_imp_0579_IMM32_dll_ImmSetCompositionWindow, "IMM32.dll!ImmSetCompositionWindow");
    galvan_dispatch_register(thunk_base + 0x1220ULL, galvan_imp_0580_IMM32_dll_ImmNotifyIME, "IMM32.dll!ImmNotifyIME");
    galvan_dispatch_register(thunk_base + 0x1228ULL, galvan_imp_0581_IMM32_dll_ImmGetCompositionStringW, "IMM32.dll!ImmGetCompositionStringW");
    galvan_dispatch_register(thunk_base + 0x1230ULL, galvan_imp_0582_IMM32_dll_ImmAssociateContext, "IMM32.dll!ImmAssociateContext");
    galvan_dispatch_register(thunk_base + 0x1238ULL, galvan_imp_0583_IMM32_dll_ImmSetCandidateWindow, "IMM32.dll!ImmSetCandidateWindow");
    galvan_dispatch_register(thunk_base + 0x1240ULL, galvan_imp_0584_IMM32_dll_ImmGetContext, "IMM32.dll!ImmGetContext");
    galvan_dispatch_register(thunk_base + 0x1248ULL, galvan_imp_0585_IMM32_dll_ImmDestroyContext, "IMM32.dll!ImmDestroyContext");
    galvan_dispatch_register(thunk_base + 0x1250ULL, galvan_imp_0586_IMM32_dll_ImmCreateContext, "IMM32.dll!ImmCreateContext");
    galvan_dispatch_register(thunk_base + 0x1258ULL, galvan_imp_0587_IMM32_dll_ImmGetProperty, "IMM32.dll!ImmGetProperty");
    galvan_dispatch_register(thunk_base + 0x1260ULL, galvan_imp_0588_IMM32_dll_ImmGetIMEFileNameW, "IMM32.dll!ImmGetIMEFileNameW");
    galvan_dispatch_register(thunk_base + 0x1268ULL, galvan_imp_0589_IMM32_dll_ImmReleaseContext, "IMM32.dll!ImmReleaseContext");
    galvan_dispatch_register(thunk_base + 0x1270ULL, galvan_imp_0590_IMM32_dll_ImmGetDescriptionW, "IMM32.dll!ImmGetDescriptionW");
    galvan_dispatch_register(thunk_base + 0x1278ULL, galvan_imp_0591_UIAutomationCore_DLL_UiaHostProviderFromHwnd, "UIAutomationCore.DLL!UiaHostProviderFromHwnd");
    galvan_dispatch_register(thunk_base + 0x1280ULL, galvan_imp_0592_UIAutomationCore_DLL_UiaReturnRawElementProvider, "UIAutomationCore.DLL!UiaReturnRawElementProvider");
    galvan_dispatch_register(thunk_base + 0x1288ULL, galvan_imp_0593_UIAutomationCore_DLL_UiaRaiseAutomationEvent, "UIAutomationCore.DLL!UiaRaiseAutomationEvent");
    galvan_dispatch_register(thunk_base + 0x1290ULL, galvan_imp_0594_UIAutomationCore_DLL_UiaClientsAreListening, "UIAutomationCore.DLL!UiaClientsAreListening");
    galvan_dispatch_register(thunk_base + 0x1298ULL, galvan_imp_0595_UIAutomationCore_DLL_UiaRaiseAutomationPropertyChangedEvent, "UIAutomationCore.DLL!UiaRaiseAutomationPropertyChangedEvent");
    galvan_dispatch_register(thunk_base + 0x12a0ULL, galvan_imp_0596_CRYPT32_dll_CertOpenSystemStoreA, "CRYPT32.dll!CertOpenSystemStoreA");
    galvan_dispatch_register(thunk_base + 0x12a8ULL, galvan_imp_0597_CRYPT32_dll_CertGetIntendedKeyUsage, "CRYPT32.dll!CertGetIntendedKeyUsage");
    galvan_dispatch_register(thunk_base + 0x12b0ULL, galvan_imp_0598_CRYPT32_dll_CertGetEnhancedKeyUsage, "CRYPT32.dll!CertGetEnhancedKeyUsage");
    galvan_dispatch_register(thunk_base + 0x12b8ULL, galvan_imp_0599_CRYPT32_dll_CertGetCertificateContextProperty, "CRYPT32.dll!CertGetCertificateContextProperty");
    galvan_dispatch_register(thunk_base + 0x12c0ULL, galvan_imp_0600_CRYPT32_dll_CertFreeCertificateContext, "CRYPT32.dll!CertFreeCertificateContext");
    galvan_dispatch_register(thunk_base + 0x12c8ULL, galvan_imp_0601_CRYPT32_dll_CertDuplicateCertificateContext, "CRYPT32.dll!CertDuplicateCertificateContext");
    galvan_dispatch_register(thunk_base + 0x12d0ULL, galvan_imp_0602_CRYPT32_dll_CertFindCertificateInStore, "CRYPT32.dll!CertFindCertificateInStore");
    galvan_dispatch_register(thunk_base + 0x12d8ULL, galvan_imp_0603_CRYPT32_dll_CertOpenStore, "CRYPT32.dll!CertOpenStore");
    galvan_dispatch_register(thunk_base + 0x12e0ULL, galvan_imp_0604_CRYPT32_dll_CertGetNameStringW, "CRYPT32.dll!CertGetNameStringW");
    galvan_dispatch_register(thunk_base + 0x12e8ULL, galvan_imp_0605_CRYPT32_dll_CertEnumCertificatesInStore, "CRYPT32.dll!CertEnumCertificatesInStore");
    galvan_dispatch_register(thunk_base + 0x12f0ULL, galvan_imp_0606_CRYPT32_dll_CertCloseStore, "CRYPT32.dll!CertCloseStore");
    galvan_dispatch_register(thunk_base + 0x12f8ULL, galvan_imp_0607_CRYPT32_dll_CertOpenSystemStoreW, "CRYPT32.dll!CertOpenSystemStoreW");
    galvan_dispatch_register(thunk_base + 0x1300ULL, galvan_imp_0608_WINHTTP_dll_WinHttpGetIEProxyConfigForCurrentUser, "WINHTTP.dll!WinHttpGetIEProxyConfigForCurrentUser");
    galvan_dispatch_register(thunk_base + 0x1308ULL, galvan_imp_0609_WINHTTP_dll_WinHttpGetDefaultProxyConfiguration, "WINHTTP.dll!WinHttpGetDefaultProxyConfiguration");
    galvan_dispatch_register(thunk_base + 0x1310ULL, galvan_imp_0610_OPENGL32_dll_wglGetCurrentDC, "OPENGL32.dll!wglGetCurrentDC");
    galvan_dispatch_register(thunk_base + 0x1318ULL, galvan_imp_0611_OPENGL32_dll_wglDeleteContext, "OPENGL32.dll!wglDeleteContext");
    galvan_dispatch_register(thunk_base + 0x1320ULL, galvan_imp_0612_OPENGL32_dll_wglGetCurrentContext, "OPENGL32.dll!wglGetCurrentContext");
    galvan_dispatch_register(thunk_base + 0x1328ULL, galvan_imp_0613_OPENGL32_dll_wglMakeCurrent, "OPENGL32.dll!wglMakeCurrent");
    galvan_dispatch_register(thunk_base + 0x1330ULL, galvan_imp_0614_OPENGL32_dll_wglCreateContext, "OPENGL32.dll!wglCreateContext");
    galvan_dispatch_register(thunk_base + 0x1338ULL, galvan_imp_0615_OPENGL32_dll_wglGetProcAddress, "OPENGL32.dll!wglGetProcAddress");
    galvan_dispatch_register(thunk_base + 0x1340ULL, galvan_imp_0616_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAH@Z");
    galvan_dispatch_register(thunk_base + 0x1348ULL, galvan_imp_0617_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAG@Z");
    galvan_dispatch_register(thunk_base + 0x1350ULL, galvan_imp_0618_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAF@Z");
    galvan_dispatch_register(thunk_base + 0x1358ULL, galvan_imp_0619_MSVCP140_dll___Ipfx___basic_istream_DU__char_traits_D, "MSVCP140.dll!?_Ipfx@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAA_N_N@Z");
    galvan_dispatch_register(thunk_base + 0x1360ULL, galvan_imp_0620_MSVCP140_dll__snextc___basic_streambuf_DU__char_trait, "MSVCP140.dll!?snextc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHXZ");
    galvan_dispatch_register(thunk_base + 0x1368ULL, galvan_imp_0621_MSVCP140_dll__sgetc___basic_streambuf_DU__char_traits, "MSVCP140.dll!?sgetc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHXZ");
    galvan_dispatch_register(thunk_base + 0x1370ULL, galvan_imp_0622_MSVCP140_dll__getloc_ios_base_std__QEBA_AVlocale_2_XZ, "MSVCP140.dll!?getloc@ios_base@std@@QEBA?AVlocale@2@XZ");
    galvan_dispatch_register(thunk_base + 0x1378ULL, galvan_imp_0623_MSVCP140_dll___Getcat___ctype_D_std__SA_KPEAPEBVfacet, "MSVCP140.dll!?_Getcat@?$ctype@D@std@@SA_KPEAPEBVfacet@locale@2@PEBV42@@Z");
    galvan_dispatch_register(thunk_base + 0x1380ULL, galvan_imp_0624_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@F@Z");
    galvan_dispatch_register(thunk_base + 0x1388ULL, galvan_imp_0625_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@J@Z");
    galvan_dispatch_register(thunk_base + 0x1390ULL, galvan_imp_0626_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@G@Z");
    galvan_dispatch_register(thunk_base + 0x1398ULL, galvan_imp_0627_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@PEBX@Z");
    galvan_dispatch_register(thunk_base + 0x13a0ULL, galvan_imp_0628_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@N@Z");
    galvan_dispatch_register(thunk_base + 0x13a8ULL, galvan_imp_0629_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_K@Z");
    galvan_dispatch_register(thunk_base + 0x13b0ULL, galvan_imp_0630_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@K@Z");
    galvan_dispatch_register(thunk_base + 0x13b8ULL, galvan_imp_0631_MSVCP140_dll___1__basic_iostream_DU__char_traits_D_st, "MSVCP140.dll!??1?$basic_iostream@DU?$char_traits@D@std@@@std@@UEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x13c0ULL, galvan_imp_0632_MSVCP140_dll___0__basic_iostream_DU__char_traits_D_st, "MSVCP140.dll!??0?$basic_iostream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@@Z");
    galvan_dispatch_register(thunk_base + 0x13c8ULL, galvan_imp_0633_MSVCP140_dll__tellg___basic_istream_DU__char_traits_D, "MSVCP140.dll!?tellg@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAA?AV?$fpos@U_Mbstatet@@@2@XZ");
    galvan_dispatch_register(thunk_base + 0x13d0ULL, galvan_imp_0634_MSVCP140_dll___1__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??1?$basic_istream@DU?$char_traits@D@std@@@std@@UEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x13d8ULL, galvan_imp_0635_MSVCP140_dll___0__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??0?$basic_istream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@_N@Z");
    galvan_dispatch_register(thunk_base + 0x13e0ULL, galvan_imp_0636_MSVCP140_dll__seekp___basic_ostream_DU__char_traits_D, "MSVCP140.dll!?seekp@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@V?$fpos@U_Mbstatet@@@2@@Z");
    galvan_dispatch_register(thunk_base + 0x13e8ULL, galvan_imp_0637_MSVCP140_dll___Fiopen_std__YAPEAU_iobuf__PEB_WHH_Z, "MSVCP140.dll!?_Fiopen@std@@YAPEAU_iobuf@@PEB_WHH@Z");
    galvan_dispatch_register(thunk_base + 0x13f0ULL, galvan_imp_0638_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_J@Z");
    galvan_dispatch_register(thunk_base + 0x13f8ULL, galvan_imp_0639_MSVCP140_dll__read___basic_istream_DU__char_traits_D_, "MSVCP140.dll!?read@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEAD_J@Z");
    galvan_dispatch_register(thunk_base + 0x1400ULL, galvan_imp_0640_MSVCP140_dll__write___basic_ostream_DU__char_traits_D, "MSVCP140.dll!?write@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEBD_J@Z");
    galvan_dispatch_register(thunk_base + 0x1408ULL, galvan_imp_0641_MSVCP140_dll__Mtx_destroy_in_situ, "MSVCP140.dll!_Mtx_destroy_in_situ");
    galvan_dispatch_register(thunk_base + 0x1410ULL, galvan_imp_0642_MSVCP140_dll__Mtx_init_in_situ, "MSVCP140.dll!_Mtx_init_in_situ");
    galvan_dispatch_register(thunk_base + 0x1418ULL, galvan_imp_0643_MSVCP140_dll___Xbad_function_call_std__YAXXZ, "MSVCP140.dll!?_Xbad_function_call@std@@YAXXZ");
    galvan_dispatch_register(thunk_base + 0x1420ULL, galvan_imp_0644_MSVCP140_dll__cerr_std__3V__basic_ostream_DU__char_tr, "MSVCP140.dll!?cerr@std@@3V?$basic_ostream@DU?$char_traits@D@std@@@1@A");
    galvan_dispatch_register(thunk_base + 0x1428ULL, galvan_imp_0645_MSVCP140_dll___Lock___basic_streambuf_DU__char_traits, "MSVCP140.dll!?_Lock@?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAAXXZ");
    galvan_dispatch_register(thunk_base + 0x1430ULL, galvan_imp_0646_MSVCP140_dll___Unlock___basic_streambuf_DU__char_trai, "MSVCP140.dll!?_Unlock@?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAAXXZ");
    galvan_dispatch_register(thunk_base + 0x1438ULL, galvan_imp_0647_MSVCP140_dll__uflow___basic_streambuf_DU__char_traits, "MSVCP140.dll!?uflow@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHXZ");
    galvan_dispatch_register(thunk_base + 0x1440ULL, galvan_imp_0648_MSVCP140_dll__setbuf___basic_streambuf_DU__char_trait, "MSVCP140.dll!?setbuf@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAPEAV12@PEAD_J@Z");
    galvan_dispatch_register(thunk_base + 0x1448ULL, galvan_imp_0649_MSVCP140_dll__sync___basic_streambuf_DU__char_traits_, "MSVCP140.dll!?sync@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHXZ");
    galvan_dispatch_register(thunk_base + 0x1450ULL, galvan_imp_0650_MSVCP140_dll__imbue___basic_streambuf_DU__char_traits, "MSVCP140.dll!?imbue@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAXAEBVlocale@2@@Z");
    galvan_dispatch_register(thunk_base + 0x1458ULL, galvan_imp_0651_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@I@Z");
    galvan_dispatch_register(thunk_base + 0x1460ULL, galvan_imp_0652_MSVCP140_dll__fill___basic_ios_DU__char_traits_D_std_, "MSVCP140.dll!?fill@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBADXZ");
    galvan_dispatch_register(thunk_base + 0x1468ULL, galvan_imp_0653_MSVCP140_dll__rdbuf___basic_ios_DU__char_traits_D_std, "MSVCP140.dll!?rdbuf@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBAPEAV?$basic_streambuf@DU?$char_traits@D@std@@@2@XZ");
    galvan_dispatch_register(thunk_base + 0x1470ULL, galvan_imp_0654_MSVCP140_dll__tie___basic_ios_DU__char_traits_D_std__, "MSVCP140.dll!?tie@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBAPEAV?$basic_ostream@DU?$char_traits@D@std@@@2@XZ");
    galvan_dispatch_register(thunk_base + 0x1478ULL, galvan_imp_0655_MSVCP140_dll__setp___basic_streambuf_DU__char_traits_, "MSVCP140.dll!?setp@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXPEAD00@Z");
    galvan_dispatch_register(thunk_base + 0x1480ULL, galvan_imp_0656_MSVCP140_dll__setp___basic_streambuf_DU__char_traits_, "MSVCP140.dll!?setp@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXPEAD0@Z");
    galvan_dispatch_register(thunk_base + 0x1488ULL, galvan_imp_0657_MSVCP140_dll__epptr___basic_streambuf_DU__char_traits, "MSVCP140.dll!?epptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ");
    galvan_dispatch_register(thunk_base + 0x1490ULL, galvan_imp_0658_MSVCP140_dll__setg___basic_streambuf_DU__char_traits_, "MSVCP140.dll!?setg@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXPEAD00@Z");
    galvan_dispatch_register(thunk_base + 0x1498ULL, galvan_imp_0659_MSVCP140_dll__gbump___basic_streambuf_DU__char_traits, "MSVCP140.dll!?gbump@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXH@Z");
    galvan_dispatch_register(thunk_base + 0x14a0ULL, galvan_imp_0660_MSVCP140_dll__egptr___basic_streambuf_DU__char_traits, "MSVCP140.dll!?egptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ");
    galvan_dispatch_register(thunk_base + 0x14a8ULL, galvan_imp_0661_MSVCP140_dll__pptr___basic_streambuf_DU__char_traits_, "MSVCP140.dll!?pptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ");
    galvan_dispatch_register(thunk_base + 0x14b0ULL, galvan_imp_0662_MSVCP140_dll__pbase___basic_streambuf_DU__char_traits, "MSVCP140.dll!?pbase@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ");
    galvan_dispatch_register(thunk_base + 0x14b8ULL, galvan_imp_0663_MSVCP140_dll__gptr___basic_streambuf_DU__char_traits_, "MSVCP140.dll!?gptr@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ");
    galvan_dispatch_register(thunk_base + 0x14c0ULL, galvan_imp_0664_MSVCP140_dll__eback___basic_streambuf_DU__char_traits, "MSVCP140.dll!?eback@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEBAPEADXZ");
    galvan_dispatch_register(thunk_base + 0x14c8ULL, galvan_imp_0665_MSVCP140_dll__width_ios_base_std__QEAA_J_J_Z, "MSVCP140.dll!?width@ios_base@std@@QEAA_J_J@Z");
    galvan_dispatch_register(thunk_base + 0x14d0ULL, galvan_imp_0666_MSVCP140_dll__width_ios_base_std__QEBA_JXZ, "MSVCP140.dll!?width@ios_base@std@@QEBA_JXZ");
    galvan_dispatch_register(thunk_base + 0x14d8ULL, galvan_imp_0667_MSVCP140_dll__flags_ios_base_std__QEBAHXZ, "MSVCP140.dll!?flags@ios_base@std@@QEBAHXZ");
    galvan_dispatch_register(thunk_base + 0x14e0ULL, galvan_imp_0668_MSVCP140_dll__good_ios_base_std__QEBA_NXZ, "MSVCP140.dll!?good@ios_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x14e8ULL, galvan_imp_0669_MSVCP140_dll__uncaught_exceptions_std__YAHXZ, "MSVCP140.dll!?uncaught_exceptions@std@@YAHXZ");
    galvan_dispatch_register(thunk_base + 0x14f0ULL, galvan_imp_0670_MSVCP140_dll__id___codecvt_DDU_Mbstatet___std__2V0loc, "MSVCP140.dll!?id@?$codecvt@DDU_Mbstatet@@@std@@2V0locale@2@A");
    galvan_dispatch_register(thunk_base + 0x14f8ULL, galvan_imp_0671_MSVCP140_dll__showmanyc___basic_streambuf_DU__char_tr, "MSVCP140.dll!?showmanyc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA_JXZ");
    galvan_dispatch_register(thunk_base + 0x1500ULL, galvan_imp_0672_MSVCP140_dll___Fiopen_std__YAPEAU_iobuf__PEBDHH_Z, "MSVCP140.dll!?_Fiopen@std@@YAPEAU_iobuf@@PEBDHH@Z");
    galvan_dispatch_register(thunk_base + 0x1508ULL, galvan_imp_0673_MSVCP140_dll__flush___basic_ostream_DU__char_traits_D, "MSVCP140.dll!?flush@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@XZ");
    galvan_dispatch_register(thunk_base + 0x1510ULL, galvan_imp_0674_MSVCP140_dll__put___basic_ostream_DU__char_traits_D_s, "MSVCP140.dll!?put@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@D@Z");
    galvan_dispatch_register(thunk_base + 0x1518ULL, galvan_imp_0675_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@M@Z");
    galvan_dispatch_register(thunk_base + 0x1520ULL, galvan_imp_0676_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@H@Z");
    galvan_dispatch_register(thunk_base + 0x1528ULL, galvan_imp_0677_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAV01@AEAV01@@Z@Z");
    galvan_dispatch_register(thunk_base + 0x1530ULL, galvan_imp_0678_MSVCP140_dll___Osfx___basic_ostream_DU__char_traits_D, "MSVCP140.dll!?_Osfx@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAXXZ");
    galvan_dispatch_register(thunk_base + 0x1538ULL, galvan_imp_0679_MSVCP140_dll___1__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??1?$basic_ostream@DU?$char_traits@D@std@@@std@@UEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x1540ULL, galvan_imp_0680_MSVCP140_dll___0__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??0?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAA@PEAV?$basic_streambuf@DU?$char_traits@D@std@@@1@_N@Z");
    galvan_dispatch_register(thunk_base + 0x1548ULL, galvan_imp_0681_MSVCP140_dll___0__basic_ios_DU__char_traits_D_std___s, "MSVCP140.dll!??0?$basic_ios@DU?$char_traits@D@std@@@std@@IEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x1550ULL, galvan_imp_0682_MSVCP140_dll__widen___basic_ios_DU__char_traits_D_std, "MSVCP140.dll!?widen@?$basic_ios@DU?$char_traits@D@std@@@std@@QEBADD@Z");
    galvan_dispatch_register(thunk_base + 0x1558ULL, galvan_imp_0683_MSVCP140_dll__setstate___basic_ios_DU__char_traits_D_, "MSVCP140.dll!?setstate@?$basic_ios@DU?$char_traits@D@std@@@std@@QEAAXH_N@Z");
    galvan_dispatch_register(thunk_base + 0x1560ULL, galvan_imp_0684_MSVCP140_dll__clear___basic_ios_DU__char_traits_D_std, "MSVCP140.dll!?clear@?$basic_ios@DU?$char_traits@D@std@@@std@@QEAAXH_N@Z");
    galvan_dispatch_register(thunk_base + 0x1568ULL, galvan_imp_0685_MSVCP140_dll___1__basic_ios_DU__char_traits_D_std___s, "MSVCP140.dll!??1?$basic_ios@DU?$char_traits@D@std@@@std@@UEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x1570ULL, galvan_imp_0686_MSVCP140_dll__xsputn___basic_streambuf_DU__char_trait, "MSVCP140.dll!?xsputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA_JPEBD_J@Z");
    galvan_dispatch_register(thunk_base + 0x1578ULL, galvan_imp_0687_MSVCP140_dll__xsgetn___basic_streambuf_DU__char_trait, "MSVCP140.dll!?xsgetn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA_JPEAD_J@Z");
    galvan_dispatch_register(thunk_base + 0x1580ULL, galvan_imp_0688_MSVCP140_dll___Init___basic_streambuf_DU__char_traits, "MSVCP140.dll!?_Init@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXXZ");
    galvan_dispatch_register(thunk_base + 0x1588ULL, galvan_imp_0689_MSVCP140_dll___Pninc___basic_streambuf_DU__char_trait, "MSVCP140.dll!?_Pninc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAPEADXZ");
    galvan_dispatch_register(thunk_base + 0x1590ULL, galvan_imp_0690_MSVCP140_dll___Gninc___basic_streambuf_DU__char_trait, "MSVCP140.dll!?_Gninc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAPEADXZ");
    galvan_dispatch_register(thunk_base + 0x1598ULL, galvan_imp_0691_MSVCP140_dll__sputn___basic_streambuf_DU__char_traits, "MSVCP140.dll!?sputn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAA_JPEBD_J@Z");
    galvan_dispatch_register(thunk_base + 0x15a0ULL, galvan_imp_0692_MSVCP140_dll__sputc___basic_streambuf_DU__char_traits, "MSVCP140.dll!?sputc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHD@Z");
    galvan_dispatch_register(thunk_base + 0x15a8ULL, galvan_imp_0693_MSVCP140_dll__getloc___basic_streambuf_DU__char_trait, "MSVCP140.dll!?getloc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEBA?AVlocale@2@XZ");
    galvan_dispatch_register(thunk_base + 0x15b0ULL, galvan_imp_0694_MSVCP140_dll___1__basic_streambuf_DU__char_traits_D_s, "MSVCP140.dll!??1?$basic_streambuf@DU?$char_traits@D@std@@@std@@UEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x15b8ULL, galvan_imp_0695_MSVCP140_dll___0__basic_streambuf_DU__char_traits_D_s, "MSVCP140.dll!??0?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x15c0ULL, galvan_imp_0696_MSVCP140_dll___Getcat___codecvt_DDU_Mbstatet___std__S, "MSVCP140.dll!?_Getcat@?$codecvt@DDU_Mbstatet@@@std@@SA_KPEAPEBVfacet@locale@2@PEBV42@@Z");
    galvan_dispatch_register(thunk_base + 0x15c8ULL, galvan_imp_0697_MSVCP140_dll__unshift___codecvt_DDU_Mbstatet___std__Q, "MSVCP140.dll!?unshift@?$codecvt@DDU_Mbstatet@@@std@@QEBAHAEAU_Mbstatet@@PEAD1AEAPEAD@Z");
    galvan_dispatch_register(thunk_base + 0x15d0ULL, galvan_imp_0698_MSVCP140_dll__out___codecvt_DDU_Mbstatet___std__QEBAH, "MSVCP140.dll!?out@?$codecvt@DDU_Mbstatet@@@std@@QEBAHAEAU_Mbstatet@@PEBD1AEAPEBDPEAD3AEAPEAD@Z");
    galvan_dispatch_register(thunk_base + 0x15d8ULL, galvan_imp_0699_MSVCP140_dll__in___codecvt_DDU_Mbstatet___std__QEBAHA, "MSVCP140.dll!?in@?$codecvt@DDU_Mbstatet@@@std@@QEBAHAEAU_Mbstatet@@PEBD1AEAPEBDPEAD3AEAPEAD@Z");
    galvan_dispatch_register(thunk_base + 0x15e0ULL, galvan_imp_0700_MSVCP140_dll__always_noconv_codecvt_base_std__QEBA_NX, "MSVCP140.dll!?always_noconv@codecvt_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x15e8ULL, galvan_imp_0701_MSVCP140_dll___Getgloballocale_locale_std__CAPEAV_Loc, "MSVCP140.dll!?_Getgloballocale@locale@std@@CAPEAV_Locimp@12@XZ");
    galvan_dispatch_register(thunk_base + 0x15f0ULL, galvan_imp_0702_MSVCP140_dll___Bid_locale_std__QEAA_KXZ, "MSVCP140.dll!??Bid@locale@std@@QEAA_KXZ");
    galvan_dispatch_register(thunk_base + 0x15f8ULL, galvan_imp_0703_MSVCP140_dll___Xout_of_range_std__YAXPEBD_Z, "MSVCP140.dll!?_Xout_of_range@std@@YAXPEBD@Z");
    galvan_dispatch_register(thunk_base + 0x1600ULL, galvan_imp_0704_MSVCP140_dll___1_Lockit_std__QEAA_XZ, "MSVCP140.dll!??1_Lockit@std@@QEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x1608ULL, galvan_imp_0705_MSVCP140_dll___0_Lockit_std__QEAA_H_Z, "MSVCP140.dll!??0_Lockit@std@@QEAA@H@Z");
    galvan_dispatch_register(thunk_base + 0x1610ULL, galvan_imp_0706_MSVCP140_dll___Raise_handler_std__3P6AXAEBVexception_, "MSVCP140.dll!?_Raise_handler@std@@3P6AXAEBVexception@stdext@@@ZEA");
    galvan_dispatch_register(thunk_base + 0x1618ULL, galvan_imp_0707_MSVCP140_dll__peek___basic_istream_DU__char_traits_D_, "MSVCP140.dll!?peek@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAHXZ");
    galvan_dispatch_register(thunk_base + 0x1620ULL, galvan_imp_0708_MSVCP140_dll____D__basic_istream_DU__char_traits_D_st, "MSVCP140.dll!??_D?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAXXZ");
    galvan_dispatch_register(thunk_base + 0x1628ULL, galvan_imp_0709_MSVCP140_dll__seekpos___basic_streambuf_DU__char_trai, "MSVCP140.dll!?seekpos@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA?AV?$fpos@U_Mbstatet@@@2@V32@H@Z");
    galvan_dispatch_register(thunk_base + 0x1630ULL, galvan_imp_0710_MSVCP140_dll__seekoff___basic_streambuf_DU__char_trai, "MSVCP140.dll!?seekoff@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAA?AV?$fpos@U_Mbstatet@@@2@_JHH@Z");
    galvan_dispatch_register(thunk_base + 0x1638ULL, galvan_imp_0711_MSVCP140_dll__pbackfail___basic_streambuf_DU__char_tr, "MSVCP140.dll!?pbackfail@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHH@Z");
    galvan_dispatch_register(thunk_base + 0x1640ULL, galvan_imp_0712_MSVCP140_dll__overflow___basic_streambuf_DU__char_tra, "MSVCP140.dll!?overflow@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHH@Z");
    galvan_dispatch_register(thunk_base + 0x1648ULL, galvan_imp_0713_MSVCP140_dll__id___ctype_D_std__2V0locale_2_A, "MSVCP140.dll!?id@?$ctype@D@std@@2V0locale@2@A");
    galvan_dispatch_register(thunk_base + 0x1650ULL, galvan_imp_0714_MSVCP140_dll____D__basic_ostream_DU__char_traits_D_st, "MSVCP140.dll!??_D?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAXXZ");
    galvan_dispatch_register(thunk_base + 0x1658ULL, galvan_imp_0715_MSVCP140_dll__underflow___basic_streambuf_DU__char_tr, "MSVCP140.dll!?underflow@?$basic_streambuf@DU?$char_traits@D@std@@@std@@MEAAHXZ");
    galvan_dispatch_register(thunk_base + 0x1660ULL, galvan_imp_0716_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAM@Z");
    galvan_dispatch_register(thunk_base + 0x1668ULL, galvan_imp_0717_MSVCP140_dll__Cnd_init_in_situ, "MSVCP140.dll!_Cnd_init_in_situ");
    galvan_dispatch_register(thunk_base + 0x1670ULL, galvan_imp_0718_MSVCP140_dll__Cnd_destroy_in_situ, "MSVCP140.dll!_Cnd_destroy_in_situ");
    galvan_dispatch_register(thunk_base + 0x1678ULL, galvan_imp_0719_MSVCP140_dll__Thrd_join, "MSVCP140.dll!_Thrd_join");
    galvan_dispatch_register(thunk_base + 0x1680ULL, galvan_imp_0720_MSVCP140_dll__Thrd_id, "MSVCP140.dll!_Thrd_id");
    galvan_dispatch_register(thunk_base + 0x1688ULL, galvan_imp_0721_MSVCP140_dll__Cnd_do_broadcast_at_thread_exit, "MSVCP140.dll!_Cnd_do_broadcast_at_thread_exit");
    galvan_dispatch_register(thunk_base + 0x1690ULL, galvan_imp_0722_MSVCP140_dll___Init___basic_streambuf_DU__char_traits, "MSVCP140.dll!?_Init@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXPEAPEAD0PEAH001@Z");
    galvan_dispatch_register(thunk_base + 0x1698ULL, galvan_imp_0723_MSVCP140_dll__Cnd_broadcast, "MSVCP140.dll!_Cnd_broadcast");
    galvan_dispatch_register(thunk_base + 0x16a0ULL, galvan_imp_0724_MSVCP140_dll___Throw_C_error_std__YAXH_Z, "MSVCP140.dll!?_Throw_C_error@std@@YAXH@Z");
    galvan_dispatch_register(thunk_base + 0x16a8ULL, galvan_imp_0725_MSVCP140_dll___Syserror_map_std__YAPEBDH_Z, "MSVCP140.dll!?_Syserror_map@std@@YAPEBDH@Z");
    galvan_dispatch_register(thunk_base + 0x16b0ULL, galvan_imp_0726_MSVCP140_dll___7ios_base_std__QEBA_NXZ, "MSVCP140.dll!??7ios_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x16b8ULL, galvan_imp_0727_MSVCP140_dll__tellp___basic_ostream_DU__char_traits_D, "MSVCP140.dll!?tellp@?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAA?AV?$fpos@U_Mbstatet@@@2@XZ");
    galvan_dispatch_register(thunk_base + 0x16c0ULL, galvan_imp_0728_MSVCP140_dll__seekg___basic_istream_DU__char_traits_D, "MSVCP140.dll!?seekg@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@V?$fpos@U_Mbstatet@@@2@@Z");
    galvan_dispatch_register(thunk_base + 0x16c8ULL, galvan_imp_0729_MSVCP140_dll___Init_locale_std__CAPEAV_Locimp_12__N_Z, "MSVCP140.dll!?_Init@locale@std@@CAPEAV_Locimp@12@_N@Z");
    galvan_dispatch_register(thunk_base + 0x16d0ULL, galvan_imp_0730_MSVCP140_dll__swap___basic_iostream_DU__char_traits_D, "MSVCP140.dll!?swap@?$basic_iostream@DU?$char_traits@D@std@@@std@@IEAAXAEAV12@@Z");
    galvan_dispatch_register(thunk_base + 0x16d8ULL, galvan_imp_0731_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@_N@Z");
    galvan_dispatch_register(thunk_base + 0x16e0ULL, galvan_imp_0732_MSVCP140_dll__setf_ios_base_std__QEAAHHH_Z, "MSVCP140.dll!?setf@ios_base@std@@QEAAHHH@Z");
    galvan_dispatch_register(thunk_base + 0x16e8ULL, galvan_imp_0733_MSVCP140_dll___6__basic_ostream_DU__char_traits_D_std, "MSVCP140.dll!??6?$basic_ostream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAVios_base@1@AEAV21@@Z@Z");
    galvan_dispatch_register(thunk_base + 0x16f0ULL, galvan_imp_0734_MSVCP140_dll__eof_ios_base_std__QEBA_NXZ, "MSVCP140.dll!?eof@ios_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x16f8ULL, galvan_imp_0735_MSVCP140_dll__unsetf_ios_base_std__QEAAXH_Z, "MSVCP140.dll!?unsetf@ios_base@std@@QEAAXH@Z");
    galvan_dispatch_register(thunk_base + 0x1700ULL, galvan_imp_0736_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAV01@AEAV01@@Z@Z");
    galvan_dispatch_register(thunk_base + 0x1708ULL, galvan_imp_0737_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@P6AAEAVios_base@1@AEAV21@@Z@Z");
    galvan_dispatch_register(thunk_base + 0x1710ULL, galvan_imp_0738_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEA_K@Z");
    galvan_dispatch_register(thunk_base + 0x1718ULL, galvan_imp_0739_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAN@Z");
    galvan_dispatch_register(thunk_base + 0x1720ULL, galvan_imp_0740_MSVCP140_dll___Xlength_error_std__YAXPEBD_Z, "MSVCP140.dll!?_Xlength_error@std@@YAXPEBD@Z");
    galvan_dispatch_register(thunk_base + 0x1728ULL, galvan_imp_0741_MSVCP140_dll___Xbad_alloc_std__YAXXZ, "MSVCP140.dll!?_Xbad_alloc@std@@YAXXZ");
    galvan_dispatch_register(thunk_base + 0x1730ULL, galvan_imp_0742_MSVCP140_dll__Thrd_yield, "MSVCP140.dll!_Thrd_yield");
    galvan_dispatch_register(thunk_base + 0x1738ULL, galvan_imp_0743_MSVCP140_dll___Incref_facet_locale_std__UEAAXXZ, "MSVCP140.dll!?_Incref@facet@locale@std@@UEAAXXZ");
    galvan_dispatch_register(thunk_base + 0x1740ULL, galvan_imp_0744_MSVCP140_dll__precision_ios_base_std__QEAA_J_J_Z, "MSVCP140.dll!?precision@ios_base@std@@QEAA_J_J@Z");
    galvan_dispatch_register(thunk_base + 0x1748ULL, galvan_imp_0745_MSVCP140_dll__Strcoll, "MSVCP140.dll!_Strcoll");
    galvan_dispatch_register(thunk_base + 0x1750ULL, galvan_imp_0746_MSVCP140_dll__Strxfrm, "MSVCP140.dll!_Strxfrm");
    galvan_dispatch_register(thunk_base + 0x1758ULL, galvan_imp_0747_MSVCP140_dll___0_Locinfo_std__QEAA_PEBD_Z, "MSVCP140.dll!??0_Locinfo@std@@QEAA@PEBD@Z");
    galvan_dispatch_register(thunk_base + 0x1760ULL, galvan_imp_0748_MSVCP140_dll___1_Locinfo_std__QEAA_XZ, "MSVCP140.dll!??1_Locinfo@std@@QEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x1768ULL, galvan_imp_0749_MSVCP140_dll___Getcoll__Locinfo_std__QEBA_AU_Collvec_, "MSVCP140.dll!?_Getcoll@_Locinfo@std@@QEBA?AU_Collvec@@XZ");
    galvan_dispatch_register(thunk_base + 0x1770ULL, galvan_imp_0750_MSVCP140_dll__c_str____Yarn_D_std__QEBAPEBDXZ, "MSVCP140.dll!?c_str@?$_Yarn@D@std@@QEBAPEBDXZ");
    galvan_dispatch_register(thunk_base + 0x1778ULL, galvan_imp_0751_MSVCP140_dll___0facet_locale_std__IEAA__K_Z, "MSVCP140.dll!??0facet@locale@std@@IEAA@_K@Z");
    galvan_dispatch_register(thunk_base + 0x1780ULL, galvan_imp_0752_MSVCP140_dll___1facet_locale_std__MEAA_XZ, "MSVCP140.dll!??1facet@locale@std@@MEAA@XZ");
    galvan_dispatch_register(thunk_base + 0x1788ULL, galvan_imp_0753_MSVCP140_dll__tolower___ctype_D_std__QEBADD_Z, "MSVCP140.dll!?tolower@?$ctype@D@std@@QEBADD@Z");
    galvan_dispatch_register(thunk_base + 0x1790ULL, galvan_imp_0754_MSVCP140_dll__tolower___ctype_D_std__QEBAPEBDPEADPEBD, "MSVCP140.dll!?tolower@?$ctype@D@std@@QEBAPEBDPEADPEBD@Z");
    galvan_dispatch_register(thunk_base + 0x1798ULL, galvan_imp_0755_MSVCP140_dll___Bios_base_std__QEBA_NXZ, "MSVCP140.dll!??Bios_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x17a0ULL, galvan_imp_0756_MSVCP140_dll__fail_ios_base_std__QEBA_NXZ, "MSVCP140.dll!?fail@ios_base@std@@QEBA_NXZ");
    galvan_dispatch_register(thunk_base + 0x17a8ULL, galvan_imp_0757_MSVCP140_dll___Throw_Cpp_error_std__YAXH_Z, "MSVCP140.dll!?_Throw_Cpp_error@std@@YAXH@Z");
    galvan_dispatch_register(thunk_base + 0x17b0ULL, galvan_imp_0758_MSVCP140_dll__Cnd_wait, "MSVCP140.dll!_Cnd_wait");
    galvan_dispatch_register(thunk_base + 0x17b8ULL, galvan_imp_0759_MSVCP140_dll__Mtx_unlock, "MSVCP140.dll!_Mtx_unlock");
    galvan_dispatch_register(thunk_base + 0x17c0ULL, galvan_imp_0760_MSVCP140_dll__Mtx_lock, "MSVCP140.dll!_Mtx_lock");
    galvan_dispatch_register(thunk_base + 0x17c8ULL, galvan_imp_0761_MSVCP140_dll___5__basic_istream_DU__char_traits_D_std, "MSVCP140.dll!??5?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV01@AEAI@Z");
    galvan_dispatch_register(thunk_base + 0x17d0ULL, galvan_imp_0762_MSVCP140_dll__putback___basic_istream_DU__char_traits, "MSVCP140.dll!?putback@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@D@Z");
    galvan_dispatch_register(thunk_base + 0x17d8ULL, galvan_imp_0763_MSVCP140_dll__swap___basic_streambuf_DU__char_traits_, "MSVCP140.dll!?swap@?$basic_streambuf@DU?$char_traits@D@std@@@std@@IEAAXAEAV12@@Z");
    galvan_dispatch_register(thunk_base + 0x17e0ULL, galvan_imp_0764_MSVCP140_dll__sbumpc___basic_streambuf_DU__char_trait, "MSVCP140.dll!?sbumpc@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAAHXZ");
    galvan_dispatch_register(thunk_base + 0x17e8ULL, galvan_imp_0765_MSVCP140_dll___Xregex_error_std__YAXW4error_type_rege, "MSVCP140.dll!?_Xregex_error@std@@YAXW4error_type@regex_constants@1@@Z");
    galvan_dispatch_register(thunk_base + 0x17f0ULL, galvan_imp_0766_MSVCP140_dll__id___collate_D_std__2V0locale_2_A, "MSVCP140.dll!?id@?$collate@D@std@@2V0locale@2@A");
    galvan_dispatch_register(thunk_base + 0x17f8ULL, galvan_imp_0767_MSVCP140_dll___Xinvalid_argument_std__YAXPEBD_Z, "MSVCP140.dll!?_Xinvalid_argument@std@@YAXPEBD@Z");
    galvan_dispatch_register(thunk_base + 0x1800ULL, galvan_imp_0768_MSVCP140_dll__classic_locale_std__SAAEBV12_XZ, "MSVCP140.dll!?classic@locale@std@@SAAEBV12@XZ");
    galvan_dispatch_register(thunk_base + 0x1808ULL, galvan_imp_0769_MSVCP140_dll__imbue___basic_ios_DU__char_traits_D_std, "MSVCP140.dll!?imbue@?$basic_ios@DU?$char_traits@D@std@@@std@@QEAA?AVlocale@2@AEBV32@@Z");
    galvan_dispatch_register(thunk_base + 0x1810ULL, galvan_imp_0770_MSVCP140_dll__get___basic_istream_DU__char_traits_D_s, "MSVCP140.dll!?get@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@AEAD@Z");
    galvan_dispatch_register(thunk_base + 0x1818ULL, galvan_imp_0771_MSVCP140_dll__getline___basic_istream_DU__char_traits, "MSVCP140.dll!?getline@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@PEAD_J@Z");
    galvan_dispatch_register(thunk_base + 0x1820ULL, galvan_imp_0772_MSVCP140_dll__setprecision_std__YA_AU___Smanip__J_1__, "MSVCP140.dll!?setprecision@std@@YA?AU?$_Smanip@_J@1@_J@Z");
    galvan_dispatch_register(thunk_base + 0x1828ULL, galvan_imp_0773_MSVCP140_dll__seekg___basic_istream_DU__char_traits_D, "MSVCP140.dll!?seekg@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAAEAV12@_JH@Z");
    galvan_dispatch_register(thunk_base + 0x1830ULL, galvan_imp_0774_MSVCP140_dll__Lock_shared_ptr_spin_lock, "MSVCP140.dll!_Lock_shared_ptr_spin_lock");
    galvan_dispatch_register(thunk_base + 0x1838ULL, galvan_imp_0775_MSVCP140_dll__Unlock_shared_ptr_spin_lock, "MSVCP140.dll!_Unlock_shared_ptr_spin_lock");
    galvan_dispatch_register(thunk_base + 0x1840ULL, galvan_imp_0776_MSVCP140_dll__get___basic_istream_DU__char_traits_D_s, "MSVCP140.dll!?get@?$basic_istream@DU?$char_traits@D@std@@@std@@QEAAHXZ");
    galvan_dispatch_register(thunk_base + 0x1848ULL, galvan_imp_0777_MSVCP140_dll__sgetn___basic_streambuf_DU__char_traits, "MSVCP140.dll!?sgetn@?$basic_streambuf@DU?$char_traits@D@std@@@std@@QEAA_JPEAD_J@Z");
    galvan_dispatch_register(thunk_base + 0x1850ULL, galvan_imp_0778_MSVCP140_dll___Decref_facet_locale_std__UEAAPEAV_Face, "MSVCP140.dll!?_Decref@facet@locale@std@@UEAAPEAV_Facet_base@3@XZ");
    galvan_dispatch_register(thunk_base + 0x1858ULL, galvan_imp_0779_bcrypt_dll_BCryptGenRandom, "bcrypt.dll!BCryptGenRandom");
    galvan_dispatch_register(thunk_base + 0x1860ULL, galvan_imp_0780_UxTheme_dll_SetWindowTheme, "UxTheme.dll!SetWindowTheme");
    galvan_dispatch_register(thunk_base + 0x1868ULL, galvan_imp_0781_VCRUNTIME140_dll_strrchr, "VCRUNTIME140.dll!strrchr");
    galvan_dispatch_register(thunk_base + 0x1870ULL, galvan_imp_0782_VCRUNTIME140_dll_wcschr, "VCRUNTIME140.dll!wcschr");
    galvan_dispatch_register(thunk_base + 0x1878ULL, galvan_imp_0783_VCRUNTIME140_dll_memcmp, "VCRUNTIME140.dll!memcmp");
    galvan_dispatch_register(thunk_base + 0x1880ULL, galvan_imp_0784_VCRUNTIME140_dll_wcsrchr, "VCRUNTIME140.dll!wcsrchr");
    galvan_dispatch_register(thunk_base + 0x1888ULL, galvan_imp_0785_VCRUNTIME140_dll__set_purecall_handler, "VCRUNTIME140.dll!_set_purecall_handler");
    galvan_dispatch_register(thunk_base + 0x1890ULL, galvan_imp_0786_VCRUNTIME140_dll___C_specific_handler, "VCRUNTIME140.dll!__C_specific_handler");
    galvan_dispatch_register(thunk_base + 0x1898ULL, galvan_imp_0787_VCRUNTIME140_dll_memchr, "VCRUNTIME140.dll!memchr");
    galvan_dispatch_register(thunk_base + 0x18a0ULL, galvan_imp_0788_VCRUNTIME140_dll___std_terminate, "VCRUNTIME140.dll!__std_terminate");
    galvan_dispatch_register(thunk_base + 0x18a8ULL, galvan_imp_0789_VCRUNTIME140_dll___std_exception_copy, "VCRUNTIME140.dll!__std_exception_copy");
    galvan_dispatch_register(thunk_base + 0x18b0ULL, galvan_imp_0790_VCRUNTIME140_dll___std_exception_destroy, "VCRUNTIME140.dll!__std_exception_destroy");
    galvan_dispatch_register(thunk_base + 0x18b8ULL, galvan_imp_0791_VCRUNTIME140_dll_longjmp, "VCRUNTIME140.dll!longjmp");
    galvan_dispatch_register(thunk_base + 0x18c0ULL, galvan_imp_0792_VCRUNTIME140_dll__CxxThrowException, "VCRUNTIME140.dll!_CxxThrowException");
    galvan_dispatch_register(thunk_base + 0x18c8ULL, galvan_imp_0793_VCRUNTIME140_dll_wcsstr, "VCRUNTIME140.dll!wcsstr");
    galvan_dispatch_register(thunk_base + 0x18d0ULL, galvan_imp_0794_VCRUNTIME140_dll___RTDynamicCast, "VCRUNTIME140.dll!__RTDynamicCast");
    galvan_dispatch_register(thunk_base + 0x18d8ULL, galvan_imp_0795_VCRUNTIME140_dll___CxxFrameHandler3, "VCRUNTIME140.dll!__CxxFrameHandler3");
    galvan_dispatch_register(thunk_base + 0x18e0ULL, galvan_imp_0796_VCRUNTIME140_dll___RTtypeid, "VCRUNTIME140.dll!__RTtypeid");
    galvan_dispatch_register(thunk_base + 0x18e8ULL, galvan_imp_0797_VCRUNTIME140_dll___std_type_info_name, "VCRUNTIME140.dll!__std_type_info_name");
    galvan_dispatch_register(thunk_base + 0x18f0ULL, galvan_imp_0798_VCRUNTIME140_dll___intrinsic_setjmp, "VCRUNTIME140.dll!__intrinsic_setjmp");
    galvan_dispatch_register(thunk_base + 0x18f8ULL, galvan_imp_0799_VCRUNTIME140_dll___current_exception, "VCRUNTIME140.dll!__current_exception");
    galvan_dispatch_register(thunk_base + 0x1900ULL, galvan_imp_0800_VCRUNTIME140_dll_strstr, "VCRUNTIME140.dll!strstr");
    galvan_dispatch_register(thunk_base + 0x1908ULL, galvan_imp_0801_VCRUNTIME140_dll__purecall, "VCRUNTIME140.dll!_purecall");
    galvan_dispatch_register(thunk_base + 0x1910ULL, galvan_imp_0802_VCRUNTIME140_dll_memset, "VCRUNTIME140.dll!memset");
    galvan_dispatch_register(thunk_base + 0x1918ULL, galvan_imp_0803_VCRUNTIME140_dll_memmove, "VCRUNTIME140.dll!memmove");
    galvan_dispatch_register(thunk_base + 0x1920ULL, galvan_imp_0804_VCRUNTIME140_dll_memcpy, "VCRUNTIME140.dll!memcpy");
    galvan_dispatch_register(thunk_base + 0x1928ULL, galvan_imp_0805_VCRUNTIME140_dll___current_exception_context, "VCRUNTIME140.dll!__current_exception_context");
    galvan_dispatch_register(thunk_base + 0x1930ULL, galvan_imp_0806_VCRUNTIME140_dll_strchr, "VCRUNTIME140.dll!strchr");
    galvan_dispatch_register(thunk_base + 0x1938ULL, galvan_imp_0807_VCRUNTIME140_dll___std_type_info_compare, "VCRUNTIME140.dll!__std_type_info_compare");
    galvan_dispatch_register(thunk_base + 0x1940ULL, galvan_imp_0808_VCRUNTIME140_1_dll___CxxFrameHandler4, "VCRUNTIME140_1.dll!__CxxFrameHandler4");
    galvan_dispatch_register(thunk_base + 0x1948ULL, galvan_imp_0809_api_ms_win_crt_heap_l1_1_0_dll_free, "api-ms-win-crt-heap-l1-1-0.dll!free");
    galvan_dispatch_register(thunk_base + 0x1950ULL, galvan_imp_0810_api_ms_win_crt_heap_l1_1_0_dll_realloc, "api-ms-win-crt-heap-l1-1-0.dll!realloc");
    galvan_dispatch_register(thunk_base + 0x1958ULL, galvan_imp_0811_api_ms_win_crt_heap_l1_1_0_dll_malloc, "api-ms-win-crt-heap-l1-1-0.dll!malloc");
    galvan_dispatch_register(thunk_base + 0x1960ULL, galvan_imp_0812_api_ms_win_crt_heap_l1_1_0_dll__get_heap_handle, "api-ms-win-crt-heap-l1-1-0.dll!_get_heap_handle");
    galvan_dispatch_register(thunk_base + 0x1968ULL, galvan_imp_0813_api_ms_win_crt_heap_l1_1_0_dll__aligned_realloc, "api-ms-win-crt-heap-l1-1-0.dll!_aligned_realloc");
    galvan_dispatch_register(thunk_base + 0x1970ULL, galvan_imp_0814_api_ms_win_crt_heap_l1_1_0_dll_calloc, "api-ms-win-crt-heap-l1-1-0.dll!calloc");
    galvan_dispatch_register(thunk_base + 0x1978ULL, galvan_imp_0815_api_ms_win_crt_heap_l1_1_0_dll__set_new_mode, "api-ms-win-crt-heap-l1-1-0.dll!_set_new_mode");
    galvan_dispatch_register(thunk_base + 0x1980ULL, galvan_imp_0816_api_ms_win_crt_heap_l1_1_0_dll__aligned_malloc, "api-ms-win-crt-heap-l1-1-0.dll!_aligned_malloc");
    galvan_dispatch_register(thunk_base + 0x1988ULL, galvan_imp_0817_api_ms_win_crt_heap_l1_1_0_dll__aligned_free, "api-ms-win-crt-heap-l1-1-0.dll!_aligned_free");
    galvan_dispatch_register(thunk_base + 0x1990ULL, galvan_imp_0818_api_ms_win_crt_heap_l1_1_0_dll__heapchk, "api-ms-win-crt-heap-l1-1-0.dll!_heapchk");
    galvan_dispatch_register(thunk_base + 0x1998ULL, galvan_imp_0819_api_ms_win_crt_convert_l1_1_0_dll_strtoll, "api-ms-win-crt-convert-l1-1-0.dll!strtoll");
    galvan_dispatch_register(thunk_base + 0x19a0ULL, galvan_imp_0820_api_ms_win_crt_convert_l1_1_0_dll__strtoui64, "api-ms-win-crt-convert-l1-1-0.dll!_strtoui64");
    galvan_dispatch_register(thunk_base + 0x19a8ULL, galvan_imp_0821_api_ms_win_crt_convert_l1_1_0_dll__strtoi64, "api-ms-win-crt-convert-l1-1-0.dll!_strtoi64");
    galvan_dispatch_register(thunk_base + 0x19b0ULL, galvan_imp_0822_api_ms_win_crt_convert_l1_1_0_dll__wcstoui64, "api-ms-win-crt-convert-l1-1-0.dll!_wcstoui64");
    galvan_dispatch_register(thunk_base + 0x19b8ULL, galvan_imp_0823_api_ms_win_crt_convert_l1_1_0_dll__wtoi64, "api-ms-win-crt-convert-l1-1-0.dll!_wtoi64");
    galvan_dispatch_register(thunk_base + 0x19c0ULL, galvan_imp_0824_api_ms_win_crt_convert_l1_1_0_dll_wcstod, "api-ms-win-crt-convert-l1-1-0.dll!wcstod");
    galvan_dispatch_register(thunk_base + 0x19c8ULL, galvan_imp_0825_api_ms_win_crt_convert_l1_1_0_dll_strtoul, "api-ms-win-crt-convert-l1-1-0.dll!strtoul");
    galvan_dispatch_register(thunk_base + 0x19d0ULL, galvan_imp_0826_api_ms_win_crt_convert_l1_1_0_dll__wtoi, "api-ms-win-crt-convert-l1-1-0.dll!_wtoi");
    galvan_dispatch_register(thunk_base + 0x19d8ULL, galvan_imp_0827_api_ms_win_crt_convert_l1_1_0_dll_strtod, "api-ms-win-crt-convert-l1-1-0.dll!strtod");
    galvan_dispatch_register(thunk_base + 0x19e0ULL, galvan_imp_0828_api_ms_win_crt_convert_l1_1_0_dll__strtol_l, "api-ms-win-crt-convert-l1-1-0.dll!_strtol_l");
    galvan_dispatch_register(thunk_base + 0x19e8ULL, galvan_imp_0829_api_ms_win_crt_convert_l1_1_0_dll__strtod_l, "api-ms-win-crt-convert-l1-1-0.dll!_strtod_l");
    galvan_dispatch_register(thunk_base + 0x19f0ULL, galvan_imp_0830_api_ms_win_crt_convert_l1_1_0_dll_mbstowcs, "api-ms-win-crt-convert-l1-1-0.dll!mbstowcs");
    galvan_dispatch_register(thunk_base + 0x19f8ULL, galvan_imp_0831_api_ms_win_crt_convert_l1_1_0_dll__strtof_l, "api-ms-win-crt-convert-l1-1-0.dll!_strtof_l");
    galvan_dispatch_register(thunk_base + 0x1a00ULL, galvan_imp_0832_api_ms_win_crt_convert_l1_1_0_dll_atof, "api-ms-win-crt-convert-l1-1-0.dll!atof");
    galvan_dispatch_register(thunk_base + 0x1a08ULL, galvan_imp_0833_api_ms_win_crt_convert_l1_1_0_dll__wcstoi64, "api-ms-win-crt-convert-l1-1-0.dll!_wcstoi64");
    galvan_dispatch_register(thunk_base + 0x1a10ULL, galvan_imp_0834_api_ms_win_crt_convert_l1_1_0_dll_wcstol, "api-ms-win-crt-convert-l1-1-0.dll!wcstol");
    galvan_dispatch_register(thunk_base + 0x1a18ULL, galvan_imp_0835_api_ms_win_crt_convert_l1_1_0_dll_wcstoul, "api-ms-win-crt-convert-l1-1-0.dll!wcstoul");
    galvan_dispatch_register(thunk_base + 0x1a20ULL, galvan_imp_0836_api_ms_win_crt_convert_l1_1_0_dll__wtof, "api-ms-win-crt-convert-l1-1-0.dll!_wtof");
    galvan_dispatch_register(thunk_base + 0x1a28ULL, galvan_imp_0837_api_ms_win_crt_convert_l1_1_0_dll_atoi, "api-ms-win-crt-convert-l1-1-0.dll!atoi");
    galvan_dispatch_register(thunk_base + 0x1a30ULL, galvan_imp_0838_api_ms_win_crt_convert_l1_1_0_dll_strtol, "api-ms-win-crt-convert-l1-1-0.dll!strtol");
    galvan_dispatch_register(thunk_base + 0x1a38ULL, galvan_imp_0839_api_ms_win_crt_convert_l1_1_0_dll_wcstombs, "api-ms-win-crt-convert-l1-1-0.dll!wcstombs");
    galvan_dispatch_register(thunk_base + 0x1a40ULL, galvan_imp_0840_api_ms_win_crt_math_l1_1_0_dll_sin, "api-ms-win-crt-math-l1-1-0.dll!sin");
    galvan_dispatch_register(thunk_base + 0x1a48ULL, galvan_imp_0841_api_ms_win_crt_math_l1_1_0_dll_sinf, "api-ms-win-crt-math-l1-1-0.dll!sinf");
    galvan_dispatch_register(thunk_base + 0x1a50ULL, galvan_imp_0842_api_ms_win_crt_math_l1_1_0_dll___setusermatherr, "api-ms-win-crt-math-l1-1-0.dll!__setusermatherr");
    galvan_dispatch_register(thunk_base + 0x1a58ULL, galvan_imp_0843_api_ms_win_crt_math_l1_1_0_dll_logf, "api-ms-win-crt-math-l1-1-0.dll!logf");
    galvan_dispatch_register(thunk_base + 0x1a60ULL, galvan_imp_0844_api_ms_win_crt_math_l1_1_0_dll_fabs, "api-ms-win-crt-math-l1-1-0.dll!fabs");
    galvan_dispatch_register(thunk_base + 0x1a68ULL, galvan_imp_0845_api_ms_win_crt_math_l1_1_0_dll_exp2f, "api-ms-win-crt-math-l1-1-0.dll!exp2f");
    galvan_dispatch_register(thunk_base + 0x1a70ULL, galvan_imp_0846_api_ms_win_crt_math_l1_1_0_dll_powf, "api-ms-win-crt-math-l1-1-0.dll!powf");
    galvan_dispatch_register(thunk_base + 0x1a78ULL, galvan_imp_0847_api_ms_win_crt_math_l1_1_0_dll_copysign, "api-ms-win-crt-math-l1-1-0.dll!copysign");
    galvan_dispatch_register(thunk_base + 0x1a80ULL, galvan_imp_0848_api_ms_win_crt_math_l1_1_0_dll_cos, "api-ms-win-crt-math-l1-1-0.dll!cos");
    galvan_dispatch_register(thunk_base + 0x1a88ULL, galvan_imp_0849_api_ms_win_crt_math_l1_1_0_dll_asinf, "api-ms-win-crt-math-l1-1-0.dll!asinf");
    galvan_dispatch_register(thunk_base + 0x1a90ULL, galvan_imp_0850_api_ms_win_crt_math_l1_1_0_dll_asin, "api-ms-win-crt-math-l1-1-0.dll!asin");
    galvan_dispatch_register(thunk_base + 0x1a98ULL, galvan_imp_0851_api_ms_win_crt_math_l1_1_0_dll__fdsign, "api-ms-win-crt-math-l1-1-0.dll!_fdsign");
    galvan_dispatch_register(thunk_base + 0x1aa0ULL, galvan_imp_0852_api_ms_win_crt_math_l1_1_0_dll_cosf, "api-ms-win-crt-math-l1-1-0.dll!cosf");
    galvan_dispatch_register(thunk_base + 0x1aa8ULL, galvan_imp_0853_api_ms_win_crt_math_l1_1_0_dll_truncf, "api-ms-win-crt-math-l1-1-0.dll!truncf");
    galvan_dispatch_register(thunk_base + 0x1ab0ULL, galvan_imp_0854_api_ms_win_crt_math_l1_1_0_dll__fdopen, "api-ms-win-crt-math-l1-1-0.dll!_fdopen");
    galvan_dispatch_register(thunk_base + 0x1ab8ULL, galvan_imp_0855_api_ms_win_crt_math_l1_1_0_dll_atan2, "api-ms-win-crt-math-l1-1-0.dll!atan2");
    galvan_dispatch_register(thunk_base + 0x1ac0ULL, galvan_imp_0856_api_ms_win_crt_math_l1_1_0_dll_fmod, "api-ms-win-crt-math-l1-1-0.dll!fmod");
    galvan_dispatch_register(thunk_base + 0x1ac8ULL, galvan_imp_0857_api_ms_win_crt_math_l1_1_0_dll_acosf, "api-ms-win-crt-math-l1-1-0.dll!acosf");
    galvan_dispatch_register(thunk_base + 0x1ad0ULL, galvan_imp_0858_api_ms_win_crt_math_l1_1_0_dll_acos, "api-ms-win-crt-math-l1-1-0.dll!acos");
    galvan_dispatch_register(thunk_base + 0x1ad8ULL, galvan_imp_0859_api_ms_win_crt_math_l1_1_0_dll__finite, "api-ms-win-crt-math-l1-1-0.dll!_finite");
    galvan_dispatch_register(thunk_base + 0x1ae0ULL, galvan_imp_0860_api_ms_win_crt_math_l1_1_0_dll__dclass, "api-ms-win-crt-math-l1-1-0.dll!_dclass");
    galvan_dispatch_register(thunk_base + 0x1ae8ULL, galvan_imp_0861_api_ms_win_crt_math_l1_1_0_dll__fdclass, "api-ms-win-crt-math-l1-1-0.dll!_fdclass");
    galvan_dispatch_register(thunk_base + 0x1af0ULL, galvan_imp_0862_api_ms_win_crt_math_l1_1_0_dll_frexp, "api-ms-win-crt-math-l1-1-0.dll!frexp");
    galvan_dispatch_register(thunk_base + 0x1af8ULL, galvan_imp_0863_api_ms_win_crt_math_l1_1_0_dll_expf, "api-ms-win-crt-math-l1-1-0.dll!expf");
    galvan_dispatch_register(thunk_base + 0x1b00ULL, galvan_imp_0864_api_ms_win_crt_math_l1_1_0_dll_fmodf, "api-ms-win-crt-math-l1-1-0.dll!fmodf");
    galvan_dispatch_register(thunk_base + 0x1b08ULL, galvan_imp_0865_api_ms_win_crt_math_l1_1_0_dll__dtest, "api-ms-win-crt-math-l1-1-0.dll!_dtest");
    galvan_dispatch_register(thunk_base + 0x1b10ULL, galvan_imp_0866_api_ms_win_crt_math_l1_1_0_dll__dsign, "api-ms-win-crt-math-l1-1-0.dll!_dsign");
    galvan_dispatch_register(thunk_base + 0x1b18ULL, galvan_imp_0867_api_ms_win_crt_math_l1_1_0_dll_floor, "api-ms-win-crt-math-l1-1-0.dll!floor");
    galvan_dispatch_register(thunk_base + 0x1b20ULL, galvan_imp_0868_api_ms_win_crt_math_l1_1_0_dll_ceil, "api-ms-win-crt-math-l1-1-0.dll!ceil");
    galvan_dispatch_register(thunk_base + 0x1b28ULL, galvan_imp_0869_api_ms_win_crt_math_l1_1_0_dll_modf, "api-ms-win-crt-math-l1-1-0.dll!modf");
    galvan_dispatch_register(thunk_base + 0x1b30ULL, galvan_imp_0870_api_ms_win_crt_math_l1_1_0_dll__isnan, "api-ms-win-crt-math-l1-1-0.dll!_isnan");
    galvan_dispatch_register(thunk_base + 0x1b38ULL, galvan_imp_0871_api_ms_win_crt_math_l1_1_0_dll_modff, "api-ms-win-crt-math-l1-1-0.dll!modff");
    galvan_dispatch_register(thunk_base + 0x1b40ULL, galvan_imp_0872_api_ms_win_crt_math_l1_1_0_dll_logbf, "api-ms-win-crt-math-l1-1-0.dll!logbf");
    galvan_dispatch_register(thunk_base + 0x1b48ULL, galvan_imp_0873_api_ms_win_crt_math_l1_1_0_dll_pow, "api-ms-win-crt-math-l1-1-0.dll!pow");
    galvan_dispatch_register(thunk_base + 0x1b50ULL, galvan_imp_0874_api_ms_win_crt_math_l1_1_0_dll_tanf, "api-ms-win-crt-math-l1-1-0.dll!tanf");
    galvan_dispatch_register(thunk_base + 0x1b58ULL, galvan_imp_0875_api_ms_win_crt_math_l1_1_0_dll_log, "api-ms-win-crt-math-l1-1-0.dll!log");
    galvan_dispatch_register(thunk_base + 0x1b60ULL, galvan_imp_0876_api_ms_win_crt_math_l1_1_0_dll_trunc, "api-ms-win-crt-math-l1-1-0.dll!trunc");
    galvan_dispatch_register(thunk_base + 0x1b68ULL, galvan_imp_0877_api_ms_win_crt_math_l1_1_0_dll_tanhf, "api-ms-win-crt-math-l1-1-0.dll!tanhf");
    galvan_dispatch_register(thunk_base + 0x1b70ULL, galvan_imp_0878_api_ms_win_crt_math_l1_1_0_dll_tan, "api-ms-win-crt-math-l1-1-0.dll!tan");
    galvan_dispatch_register(thunk_base + 0x1b78ULL, galvan_imp_0879_api_ms_win_crt_math_l1_1_0_dll_lroundf, "api-ms-win-crt-math-l1-1-0.dll!lroundf");
    galvan_dispatch_register(thunk_base + 0x1b80ULL, galvan_imp_0880_api_ms_win_crt_math_l1_1_0_dll_round, "api-ms-win-crt-math-l1-1-0.dll!round");
    galvan_dispatch_register(thunk_base + 0x1b88ULL, galvan_imp_0881_api_ms_win_crt_math_l1_1_0_dll_exp, "api-ms-win-crt-math-l1-1-0.dll!exp");
    galvan_dispatch_register(thunk_base + 0x1b90ULL, galvan_imp_0882_api_ms_win_crt_math_l1_1_0_dll_copysignf, "api-ms-win-crt-math-l1-1-0.dll!copysignf");
    galvan_dispatch_register(thunk_base + 0x1b98ULL, galvan_imp_0883_api_ms_win_crt_math_l1_1_0_dll_sqrtf, "api-ms-win-crt-math-l1-1-0.dll!sqrtf");
    galvan_dispatch_register(thunk_base + 0x1ba0ULL, galvan_imp_0884_api_ms_win_crt_math_l1_1_0_dll_sqrt, "api-ms-win-crt-math-l1-1-0.dll!sqrt");
    galvan_dispatch_register(thunk_base + 0x1ba8ULL, galvan_imp_0885_api_ms_win_crt_math_l1_1_0_dll_floorf, "api-ms-win-crt-math-l1-1-0.dll!floorf");
    galvan_dispatch_register(thunk_base + 0x1bb0ULL, galvan_imp_0886_api_ms_win_crt_math_l1_1_0_dll_ceilf, "api-ms-win-crt-math-l1-1-0.dll!ceilf");
    galvan_dispatch_register(thunk_base + 0x1bb8ULL, galvan_imp_0887_api_ms_win_crt_math_l1_1_0_dll_roundf, "api-ms-win-crt-math-l1-1-0.dll!roundf");
    galvan_dispatch_register(thunk_base + 0x1bc0ULL, galvan_imp_0888_api_ms_win_crt_math_l1_1_0_dll_log2, "api-ms-win-crt-math-l1-1-0.dll!log2");
    galvan_dispatch_register(thunk_base + 0x1bc8ULL, galvan_imp_0889_api_ms_win_crt_math_l1_1_0_dll_exp2, "api-ms-win-crt-math-l1-1-0.dll!exp2");
    galvan_dispatch_register(thunk_base + 0x1bd0ULL, galvan_imp_0890_api_ms_win_crt_math_l1_1_0_dll_log10f, "api-ms-win-crt-math-l1-1-0.dll!log10f");
    galvan_dispatch_register(thunk_base + 0x1bd8ULL, galvan_imp_0891_api_ms_win_crt_math_l1_1_0_dll_ldexp, "api-ms-win-crt-math-l1-1-0.dll!ldexp");
    galvan_dispatch_register(thunk_base + 0x1be0ULL, galvan_imp_0892_api_ms_win_crt_math_l1_1_0_dll_log10, "api-ms-win-crt-math-l1-1-0.dll!log10");
    galvan_dispatch_register(thunk_base + 0x1be8ULL, galvan_imp_0893_api_ms_win_crt_math_l1_1_0_dll_nextafterf, "api-ms-win-crt-math-l1-1-0.dll!nextafterf");
    galvan_dispatch_register(thunk_base + 0x1bf0ULL, galvan_imp_0894_api_ms_win_crt_math_l1_1_0_dll_atan, "api-ms-win-crt-math-l1-1-0.dll!atan");
    galvan_dispatch_register(thunk_base + 0x1bf8ULL, galvan_imp_0895_api_ms_win_crt_math_l1_1_0_dll_sinhf, "api-ms-win-crt-math-l1-1-0.dll!sinhf");
    galvan_dispatch_register(thunk_base + 0x1c00ULL, galvan_imp_0896_api_ms_win_crt_math_l1_1_0_dll_atanf, "api-ms-win-crt-math-l1-1-0.dll!atanf");
    galvan_dispatch_register(thunk_base + 0x1c08ULL, galvan_imp_0897_api_ms_win_crt_math_l1_1_0_dll_log2f, "api-ms-win-crt-math-l1-1-0.dll!log2f");
    galvan_dispatch_register(thunk_base + 0x1c10ULL, galvan_imp_0898_api_ms_win_crt_math_l1_1_0_dll_atan2f, "api-ms-win-crt-math-l1-1-0.dll!atan2f");
    galvan_dispatch_register(thunk_base + 0x1c18ULL, galvan_imp_0899_api_ms_win_crt_string_l1_1_0_dll__wcsicmp, "api-ms-win-crt-string-l1-1-0.dll!_wcsicmp");
    galvan_dispatch_register(thunk_base + 0x1c20ULL, galvan_imp_0900_api_ms_win_crt_string_l1_1_0_dll__wcsnicmp, "api-ms-win-crt-string-l1-1-0.dll!_wcsnicmp");
    galvan_dispatch_register(thunk_base + 0x1c28ULL, galvan_imp_0901_api_ms_win_crt_string_l1_1_0_dll_isupper, "api-ms-win-crt-string-l1-1-0.dll!isupper");
    galvan_dispatch_register(thunk_base + 0x1c30ULL, galvan_imp_0902_api_ms_win_crt_string_l1_1_0_dll_isspace, "api-ms-win-crt-string-l1-1-0.dll!isspace");
    galvan_dispatch_register(thunk_base + 0x1c38ULL, galvan_imp_0903_api_ms_win_crt_string_l1_1_0_dll_iswupper, "api-ms-win-crt-string-l1-1-0.dll!iswupper");
    galvan_dispatch_register(thunk_base + 0x1c40ULL, galvan_imp_0904_api_ms_win_crt_string_l1_1_0_dll_iswspace, "api-ms-win-crt-string-l1-1-0.dll!iswspace");
    galvan_dispatch_register(thunk_base + 0x1c48ULL, galvan_imp_0905_api_ms_win_crt_string_l1_1_0_dll_iswdigit, "api-ms-win-crt-string-l1-1-0.dll!iswdigit");
    galvan_dispatch_register(thunk_base + 0x1c50ULL, galvan_imp_0906_api_ms_win_crt_string_l1_1_0_dll_strcat_s, "api-ms-win-crt-string-l1-1-0.dll!strcat_s");
    galvan_dispatch_register(thunk_base + 0x1c58ULL, galvan_imp_0907_api_ms_win_crt_string_l1_1_0_dll_iswlower, "api-ms-win-crt-string-l1-1-0.dll!iswlower");
    galvan_dispatch_register(thunk_base + 0x1c60ULL, galvan_imp_0908_api_ms_win_crt_string_l1_1_0_dll_wcscpy_s, "api-ms-win-crt-string-l1-1-0.dll!wcscpy_s");
    galvan_dispatch_register(thunk_base + 0x1c68ULL, galvan_imp_0909_api_ms_win_crt_string_l1_1_0_dll_isalnum, "api-ms-win-crt-string-l1-1-0.dll!isalnum");
    galvan_dispatch_register(thunk_base + 0x1c70ULL, galvan_imp_0910_api_ms_win_crt_string_l1_1_0_dll_strcpy_s, "api-ms-win-crt-string-l1-1-0.dll!strcpy_s");
    galvan_dispatch_register(thunk_base + 0x1c78ULL, galvan_imp_0911_api_ms_win_crt_string_l1_1_0_dll_strpbrk, "api-ms-win-crt-string-l1-1-0.dll!strpbrk");
    galvan_dispatch_register(thunk_base + 0x1c80ULL, galvan_imp_0912_api_ms_win_crt_string_l1_1_0_dll_wcsncmp, "api-ms-win-crt-string-l1-1-0.dll!wcsncmp");
    galvan_dispatch_register(thunk_base + 0x1c88ULL, galvan_imp_0913_api_ms_win_crt_string_l1_1_0_dll_wcsnlen, "api-ms-win-crt-string-l1-1-0.dll!wcsnlen");
    galvan_dispatch_register(thunk_base + 0x1c90ULL, galvan_imp_0914_api_ms_win_crt_string_l1_1_0_dll_isxdigit, "api-ms-win-crt-string-l1-1-0.dll!isxdigit");
    galvan_dispatch_register(thunk_base + 0x1c98ULL, galvan_imp_0915_api_ms_win_crt_string_l1_1_0_dll_iscntrl, "api-ms-win-crt-string-l1-1-0.dll!iscntrl");
    galvan_dispatch_register(thunk_base + 0x1ca0ULL, galvan_imp_0916_api_ms_win_crt_string_l1_1_0_dll__wcsdup, "api-ms-win-crt-string-l1-1-0.dll!_wcsdup");
    galvan_dispatch_register(thunk_base + 0x1ca8ULL, galvan_imp_0917_api_ms_win_crt_string_l1_1_0_dll_strncmp, "api-ms-win-crt-string-l1-1-0.dll!strncmp");
    galvan_dispatch_register(thunk_base + 0x1cb0ULL, galvan_imp_0918_api_ms_win_crt_string_l1_1_0_dll_toupper, "api-ms-win-crt-string-l1-1-0.dll!toupper");
    galvan_dispatch_register(thunk_base + 0x1cb8ULL, galvan_imp_0919_api_ms_win_crt_string_l1_1_0_dll__strdup, "api-ms-win-crt-string-l1-1-0.dll!_strdup");
    galvan_dispatch_register(thunk_base + 0x1cc0ULL, galvan_imp_0920_api_ms_win_crt_string_l1_1_0_dll__strnicmp, "api-ms-win-crt-string-l1-1-0.dll!_strnicmp");
    galvan_dispatch_register(thunk_base + 0x1cc8ULL, galvan_imp_0921_api_ms_win_crt_string_l1_1_0_dll__stricmp, "api-ms-win-crt-string-l1-1-0.dll!_stricmp");
    galvan_dispatch_register(thunk_base + 0x1cd0ULL, galvan_imp_0922_api_ms_win_crt_string_l1_1_0_dll_tolower, "api-ms-win-crt-string-l1-1-0.dll!tolower");
    galvan_dispatch_register(thunk_base + 0x1cd8ULL, galvan_imp_0923_api_ms_win_crt_string_l1_1_0_dll_wcsncpy, "api-ms-win-crt-string-l1-1-0.dll!wcsncpy");
    galvan_dispatch_register(thunk_base + 0x1ce0ULL, galvan_imp_0924_api_ms_win_crt_string_l1_1_0_dll_strncpy, "api-ms-win-crt-string-l1-1-0.dll!strncpy");
    galvan_dispatch_register(thunk_base + 0x1ce8ULL, galvan_imp_0925_api_ms_win_crt_string_l1_1_0_dll_strncat, "api-ms-win-crt-string-l1-1-0.dll!strncat");
    galvan_dispatch_register(thunk_base + 0x1cf0ULL, galvan_imp_0926_api_ms_win_crt_string_l1_1_0_dll_strlen, "api-ms-win-crt-string-l1-1-0.dll!strlen");
    galvan_dispatch_register(thunk_base + 0x1cf8ULL, galvan_imp_0927_api_ms_win_crt_string_l1_1_0_dll_isalpha, "api-ms-win-crt-string-l1-1-0.dll!isalpha");
    galvan_dispatch_register(thunk_base + 0x1d00ULL, galvan_imp_0928_api_ms_win_crt_string_l1_1_0_dll_isdigit, "api-ms-win-crt-string-l1-1-0.dll!isdigit");
    galvan_dispatch_register(thunk_base + 0x1d08ULL, galvan_imp_0929_api_ms_win_crt_string_l1_1_0_dll_iswalpha, "api-ms-win-crt-string-l1-1-0.dll!iswalpha");
    galvan_dispatch_register(thunk_base + 0x1d10ULL, galvan_imp_0930_api_ms_win_crt_string_l1_1_0_dll_isprint, "api-ms-win-crt-string-l1-1-0.dll!isprint");
    galvan_dispatch_register(thunk_base + 0x1d18ULL, galvan_imp_0931_api_ms_win_crt_string_l1_1_0_dll_strcmp, "api-ms-win-crt-string-l1-1-0.dll!strcmp");
    galvan_dispatch_register(thunk_base + 0x1d20ULL, galvan_imp_0932_api_ms_win_crt_string_l1_1_0_dll_strncpy_s, "api-ms-win-crt-string-l1-1-0.dll!strncpy_s");
    galvan_dispatch_register(thunk_base + 0x1d28ULL, galvan_imp_0933_api_ms_win_crt_string_l1_1_0_dll_iswxdigit, "api-ms-win-crt-string-l1-1-0.dll!iswxdigit");
    galvan_dispatch_register(thunk_base + 0x1d30ULL, galvan_imp_0934_api_ms_win_crt_string_l1_1_0_dll_strspn, "api-ms-win-crt-string-l1-1-0.dll!strspn");
    galvan_dispatch_register(thunk_base + 0x1d38ULL, galvan_imp_0935_api_ms_win_crt_string_l1_1_0_dll_strcspn, "api-ms-win-crt-string-l1-1-0.dll!strcspn");
    galvan_dispatch_register(thunk_base + 0x1d40ULL, galvan_imp_0936_api_ms_win_crt_string_l1_1_0_dll_strnlen, "api-ms-win-crt-string-l1-1-0.dll!strnlen");
    galvan_dispatch_register(thunk_base + 0x1d48ULL, galvan_imp_0937_api_ms_win_crt_string_l1_1_0_dll_wcscat_s, "api-ms-win-crt-string-l1-1-0.dll!wcscat_s");
    galvan_dispatch_register(thunk_base + 0x1d50ULL, galvan_imp_0938_api_ms_win_crt_string_l1_1_0_dll_iswalnum, "api-ms-win-crt-string-l1-1-0.dll!iswalnum");
    galvan_dispatch_register(thunk_base + 0x1d58ULL, galvan_imp_0939_api_ms_win_crt_stdio_l1_1_0_dll__dup2, "api-ms-win-crt-stdio-l1-1-0.dll!_dup2");
    galvan_dispatch_register(thunk_base + 0x1d60ULL, galvan_imp_0940_api_ms_win_crt_stdio_l1_1_0_dll_fopen, "api-ms-win-crt-stdio-l1-1-0.dll!fopen");
    galvan_dispatch_register(thunk_base + 0x1d68ULL, galvan_imp_0941_api_ms_win_crt_stdio_l1_1_0_dll__dup, "api-ms-win-crt-stdio-l1-1-0.dll!_dup");
    galvan_dispatch_register(thunk_base + 0x1d70ULL, galvan_imp_0942_api_ms_win_crt_stdio_l1_1_0_dll_ferror, "api-ms-win-crt-stdio-l1-1-0.dll!ferror");
    galvan_dispatch_register(thunk_base + 0x1d78ULL, galvan_imp_0943_api_ms_win_crt_stdio_l1_1_0_dll_fread, "api-ms-win-crt-stdio-l1-1-0.dll!fread");
    galvan_dispatch_register(thunk_base + 0x1d80ULL, galvan_imp_0944_api_ms_win_crt_stdio_l1_1_0_dll_fflush, "api-ms-win-crt-stdio-l1-1-0.dll!fflush");
    galvan_dispatch_register(thunk_base + 0x1d88ULL, galvan_imp_0945_api_ms_win_crt_stdio_l1_1_0_dll_fseek, "api-ms-win-crt-stdio-l1-1-0.dll!fseek");
    galvan_dispatch_register(thunk_base + 0x1d90ULL, galvan_imp_0946_api_ms_win_crt_stdio_l1_1_0_dll_ftell, "api-ms-win-crt-stdio-l1-1-0.dll!ftell");
    galvan_dispatch_register(thunk_base + 0x1d98ULL, galvan_imp_0947_api_ms_win_crt_stdio_l1_1_0_dll_fgets, "api-ms-win-crt-stdio-l1-1-0.dll!fgets");
    galvan_dispatch_register(thunk_base + 0x1da0ULL, galvan_imp_0948_api_ms_win_crt_stdio_l1_1_0_dll_feof, "api-ms-win-crt-stdio-l1-1-0.dll!feof");
    galvan_dispatch_register(thunk_base + 0x1da8ULL, galvan_imp_0949_api_ms_win_crt_stdio_l1_1_0_dll__creat, "api-ms-win-crt-stdio-l1-1-0.dll!_creat");
    galvan_dispatch_register(thunk_base + 0x1db0ULL, galvan_imp_0950_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vsscanf, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsscanf");
    galvan_dispatch_register(thunk_base + 0x1db8ULL, galvan_imp_0951_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vsnprintf_s, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsnprintf_s");
    galvan_dispatch_register(thunk_base + 0x1dc0ULL, galvan_imp_0952_api_ms_win_crt_stdio_l1_1_0_dll_fclose, "api-ms-win-crt-stdio-l1-1-0.dll!fclose");
    galvan_dispatch_register(thunk_base + 0x1dc8ULL, galvan_imp_0953_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vfwprintf, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vfwprintf");
    galvan_dispatch_register(thunk_base + 0x1dd0ULL, galvan_imp_0954_api_ms_win_crt_stdio_l1_1_0_dll___acrt_iob_func, "api-ms-win-crt-stdio-l1-1-0.dll!__acrt_iob_func");
    galvan_dispatch_register(thunk_base + 0x1dd8ULL, galvan_imp_0955_api_ms_win_crt_stdio_l1_1_0_dll__close, "api-ms-win-crt-stdio-l1-1-0.dll!_close");
    galvan_dispatch_register(thunk_base + 0x1de0ULL, galvan_imp_0956_api_ms_win_crt_stdio_l1_1_0_dll_fopen_s, "api-ms-win-crt-stdio-l1-1-0.dll!fopen_s");
    galvan_dispatch_register(thunk_base + 0x1de8ULL, galvan_imp_0957_api_ms_win_crt_stdio_l1_1_0_dll__fileno, "api-ms-win-crt-stdio-l1-1-0.dll!_fileno");
    galvan_dispatch_register(thunk_base + 0x1df0ULL, galvan_imp_0958_api_ms_win_crt_stdio_l1_1_0_dll__setmode, "api-ms-win-crt-stdio-l1-1-0.dll!_setmode");
    galvan_dispatch_register(thunk_base + 0x1df8ULL, galvan_imp_0959_api_ms_win_crt_stdio_l1_1_0_dll_puts, "api-ms-win-crt-stdio-l1-1-0.dll!puts");
    galvan_dispatch_register(thunk_base + 0x1e00ULL, galvan_imp_0960_api_ms_win_crt_stdio_l1_1_0_dll__set_fmode, "api-ms-win-crt-stdio-l1-1-0.dll!_set_fmode");
    galvan_dispatch_register(thunk_base + 0x1e08ULL, galvan_imp_0961_api_ms_win_crt_stdio_l1_1_0_dll__get_stream_buffer_pointers, "api-ms-win-crt-stdio-l1-1-0.dll!_get_stream_buffer_pointers");
    galvan_dispatch_register(thunk_base + 0x1e10ULL, galvan_imp_0962_api_ms_win_crt_stdio_l1_1_0_dll__wfopen, "api-ms-win-crt-stdio-l1-1-0.dll!_wfopen");
    galvan_dispatch_register(thunk_base + 0x1e18ULL, galvan_imp_0963_api_ms_win_crt_stdio_l1_1_0_dll__open_osfhandle, "api-ms-win-crt-stdio-l1-1-0.dll!_open_osfhandle");
    galvan_dispatch_register(thunk_base + 0x1e20ULL, galvan_imp_0964_api_ms_win_crt_stdio_l1_1_0_dll_fputs, "api-ms-win-crt-stdio-l1-1-0.dll!fputs");
    galvan_dispatch_register(thunk_base + 0x1e28ULL, galvan_imp_0965_api_ms_win_crt_stdio_l1_1_0_dll_fgetc, "api-ms-win-crt-stdio-l1-1-0.dll!fgetc");
    galvan_dispatch_register(thunk_base + 0x1e30ULL, galvan_imp_0966_api_ms_win_crt_stdio_l1_1_0_dll_fgetpos, "api-ms-win-crt-stdio-l1-1-0.dll!fgetpos");
    galvan_dispatch_register(thunk_base + 0x1e38ULL, galvan_imp_0967_api_ms_win_crt_stdio_l1_1_0_dll_fputc, "api-ms-win-crt-stdio-l1-1-0.dll!fputc");
    galvan_dispatch_register(thunk_base + 0x1e40ULL, galvan_imp_0968_api_ms_win_crt_stdio_l1_1_0_dll_fsetpos, "api-ms-win-crt-stdio-l1-1-0.dll!fsetpos");
    galvan_dispatch_register(thunk_base + 0x1e48ULL, galvan_imp_0969_api_ms_win_crt_stdio_l1_1_0_dll__isatty, "api-ms-win-crt-stdio-l1-1-0.dll!_isatty");
    galvan_dispatch_register(thunk_base + 0x1e50ULL, galvan_imp_0970_api_ms_win_crt_stdio_l1_1_0_dll__fseeki64, "api-ms-win-crt-stdio-l1-1-0.dll!_fseeki64");
    galvan_dispatch_register(thunk_base + 0x1e58ULL, galvan_imp_0971_api_ms_win_crt_stdio_l1_1_0_dll__open, "api-ms-win-crt-stdio-l1-1-0.dll!_open");
    galvan_dispatch_register(thunk_base + 0x1e60ULL, galvan_imp_0972_api_ms_win_crt_stdio_l1_1_0_dll_fwrite, "api-ms-win-crt-stdio-l1-1-0.dll!fwrite");
    galvan_dispatch_register(thunk_base + 0x1e68ULL, galvan_imp_0973_api_ms_win_crt_stdio_l1_1_0_dll_setvbuf, "api-ms-win-crt-stdio-l1-1-0.dll!setvbuf");
    galvan_dispatch_register(thunk_base + 0x1e70ULL, galvan_imp_0974_api_ms_win_crt_stdio_l1_1_0_dll_ungetc, "api-ms-win-crt-stdio-l1-1-0.dll!ungetc");
    galvan_dispatch_register(thunk_base + 0x1e78ULL, galvan_imp_0975_api_ms_win_crt_stdio_l1_1_0_dll__lseeki64, "api-ms-win-crt-stdio-l1-1-0.dll!_lseeki64");
    galvan_dispatch_register(thunk_base + 0x1e80ULL, galvan_imp_0976_api_ms_win_crt_stdio_l1_1_0_dll__read, "api-ms-win-crt-stdio-l1-1-0.dll!_read");
    galvan_dispatch_register(thunk_base + 0x1e88ULL, galvan_imp_0977_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vfprintf, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vfprintf");
    galvan_dispatch_register(thunk_base + 0x1e90ULL, galvan_imp_0978_api_ms_win_crt_stdio_l1_1_0_dll__write, "api-ms-win-crt-stdio-l1-1-0.dll!_write");
    galvan_dispatch_register(thunk_base + 0x1e98ULL, galvan_imp_0979_api_ms_win_crt_stdio_l1_1_0_dll__getcwd, "api-ms-win-crt-stdio-l1-1-0.dll!_getcwd");
    galvan_dispatch_register(thunk_base + 0x1ea0ULL, galvan_imp_0980_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vsprintf, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsprintf");
    galvan_dispatch_register(thunk_base + 0x1ea8ULL, galvan_imp_0981_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vswprintf, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vswprintf");
    galvan_dispatch_register(thunk_base + 0x1eb0ULL, galvan_imp_0982_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vsprintf_s, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vsprintf_s");
    galvan_dispatch_register(thunk_base + 0x1eb8ULL, galvan_imp_0983_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vfprintf_s, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vfprintf_s");
    galvan_dispatch_register(thunk_base + 0x1ec0ULL, galvan_imp_0984_api_ms_win_crt_stdio_l1_1_0_dll___stdio_common_vswprintf_s, "api-ms-win-crt-stdio-l1-1-0.dll!__stdio_common_vswprintf_s");
    galvan_dispatch_register(thunk_base + 0x1ec8ULL, galvan_imp_0985_api_ms_win_crt_stdio_l1_1_0_dll__wfsopen, "api-ms-win-crt-stdio-l1-1-0.dll!_wfsopen");
    galvan_dispatch_register(thunk_base + 0x1ed0ULL, galvan_imp_0986_api_ms_win_crt_stdio_l1_1_0_dll___p__commode, "api-ms-win-crt-stdio-l1-1-0.dll!__p__commode");
    galvan_dispatch_register(thunk_base + 0x1ed8ULL, galvan_imp_0987_api_ms_win_crt_utility_l1_1_0_dll_bsearch, "api-ms-win-crt-utility-l1-1-0.dll!bsearch");
    galvan_dispatch_register(thunk_base + 0x1ee0ULL, galvan_imp_0988_api_ms_win_crt_utility_l1_1_0_dll_qsort, "api-ms-win-crt-utility-l1-1-0.dll!qsort");
    galvan_dispatch_register(thunk_base + 0x1ee8ULL, galvan_imp_0989_api_ms_win_crt_utility_l1_1_0_dll_rand, "api-ms-win-crt-utility-l1-1-0.dll!rand");
    galvan_dispatch_register(thunk_base + 0x1ef0ULL, galvan_imp_0990_api_ms_win_crt_utility_l1_1_0_dll_rand_s, "api-ms-win-crt-utility-l1-1-0.dll!rand_s");
    galvan_dispatch_register(thunk_base + 0x1ef8ULL, galvan_imp_0991_api_ms_win_crt_utility_l1_1_0_dll_srand, "api-ms-win-crt-utility-l1-1-0.dll!srand");
    galvan_dispatch_register(thunk_base + 0x1f00ULL, galvan_imp_0992_api_ms_win_crt_utility_l1_1_0_dll_div, "api-ms-win-crt-utility-l1-1-0.dll!div");
    galvan_dispatch_register(thunk_base + 0x1f08ULL, galvan_imp_0993_api_ms_win_crt_runtime_l1_1_0_dll_signal, "api-ms-win-crt-runtime-l1-1-0.dll!signal");
    galvan_dispatch_register(thunk_base + 0x1f10ULL, galvan_imp_0994_api_ms_win_crt_runtime_l1_1_0_dll__beginthreadex, "api-ms-win-crt-runtime-l1-1-0.dll!_beginthreadex");
    galvan_dispatch_register(thunk_base + 0x1f18ULL, galvan_imp_0995_api_ms_win_crt_runtime_l1_1_0_dll__endthreadex, "api-ms-win-crt-runtime-l1-1-0.dll!_endthreadex");
    galvan_dispatch_register(thunk_base + 0x1f20ULL, galvan_imp_0996_api_ms_win_crt_runtime_l1_1_0_dll__wassert, "api-ms-win-crt-runtime-l1-1-0.dll!_wassert");
    galvan_dispatch_register(thunk_base + 0x1f28ULL, galvan_imp_0997_api_ms_win_crt_runtime_l1_1_0_dll__register_thread_local_exe_atexit_callba, "api-ms-win-crt-runtime-l1-1-0.dll!_register_thread_local_exe_atexit_callback");
    galvan_dispatch_register(thunk_base + 0x1f30ULL, galvan_imp_0998_api_ms_win_crt_runtime_l1_1_0_dll__set_invalid_parameter_handler, "api-ms-win-crt-runtime-l1-1-0.dll!_set_invalid_parameter_handler");
    galvan_dispatch_register(thunk_base + 0x1f38ULL, galvan_imp_0999_api_ms_win_crt_runtime_l1_1_0_dll__invalid_parameter_noinfo, "api-ms-win-crt-runtime-l1-1-0.dll!_invalid_parameter_noinfo");
    galvan_dispatch_register(thunk_base + 0x1f40ULL, galvan_imp_1000_api_ms_win_crt_runtime_l1_1_0_dll__errno, "api-ms-win-crt-runtime-l1-1-0.dll!_errno");
    galvan_dispatch_register(thunk_base + 0x1f48ULL, galvan_imp_1001_api_ms_win_crt_runtime_l1_1_0_dll__c_exit, "api-ms-win-crt-runtime-l1-1-0.dll!_c_exit");
    galvan_dispatch_register(thunk_base + 0x1f50ULL, galvan_imp_1002_api_ms_win_crt_runtime_l1_1_0_dll___sys_nerr, "api-ms-win-crt-runtime-l1-1-0.dll!__sys_nerr");
    galvan_dispatch_register(thunk_base + 0x1f58ULL, galvan_imp_1003_api_ms_win_crt_runtime_l1_1_0_dll___sys_errlist, "api-ms-win-crt-runtime-l1-1-0.dll!__sys_errlist");
    galvan_dispatch_register(thunk_base + 0x1f60ULL, galvan_imp_1004_api_ms_win_crt_runtime_l1_1_0_dll_raise, "api-ms-win-crt-runtime-l1-1-0.dll!raise");
    galvan_dispatch_register(thunk_base + 0x1f68ULL, galvan_imp_1005_api_ms_win_crt_runtime_l1_1_0_dll__initterm_e, "api-ms-win-crt-runtime-l1-1-0.dll!_initterm_e");
    galvan_dispatch_register(thunk_base + 0x1f70ULL, galvan_imp_1006_api_ms_win_crt_runtime_l1_1_0_dll__initterm, "api-ms-win-crt-runtime-l1-1-0.dll!_initterm");
    galvan_dispatch_register(thunk_base + 0x1f78ULL, galvan_imp_1007_api_ms_win_crt_runtime_l1_1_0_dll__exit, "api-ms-win-crt-runtime-l1-1-0.dll!_exit");
    galvan_dispatch_register(thunk_base + 0x1f80ULL, galvan_imp_1008_api_ms_win_crt_runtime_l1_1_0_dll__get_narrow_winmain_command_line, "api-ms-win-crt-runtime-l1-1-0.dll!_get_narrow_winmain_command_line");
    galvan_dispatch_register(thunk_base + 0x1f88ULL, galvan_imp_1009_api_ms_win_crt_runtime_l1_1_0_dll_strerror_s, "api-ms-win-crt-runtime-l1-1-0.dll!strerror_s");
    galvan_dispatch_register(thunk_base + 0x1f90ULL, galvan_imp_1010_api_ms_win_crt_runtime_l1_1_0_dll__invoke_watson, "api-ms-win-crt-runtime-l1-1-0.dll!_invoke_watson");
    galvan_dispatch_register(thunk_base + 0x1f98ULL, galvan_imp_1011_api_ms_win_crt_runtime_l1_1_0_dll_exit, "api-ms-win-crt-runtime-l1-1-0.dll!exit");
    galvan_dispatch_register(thunk_base + 0x1fa0ULL, galvan_imp_1012_api_ms_win_crt_runtime_l1_1_0_dll_abort, "api-ms-win-crt-runtime-l1-1-0.dll!abort");
    galvan_dispatch_register(thunk_base + 0x1fa8ULL, galvan_imp_1013_api_ms_win_crt_runtime_l1_1_0_dll__configure_narrow_argv, "api-ms-win-crt-runtime-l1-1-0.dll!_configure_narrow_argv");
    galvan_dispatch_register(thunk_base + 0x1fb0ULL, galvan_imp_1014_api_ms_win_crt_runtime_l1_1_0_dll__set_app_type, "api-ms-win-crt-runtime-l1-1-0.dll!_set_app_type");
    galvan_dispatch_register(thunk_base + 0x1fb8ULL, galvan_imp_1015_api_ms_win_crt_runtime_l1_1_0_dll__initialize_narrow_environment, "api-ms-win-crt-runtime-l1-1-0.dll!_initialize_narrow_environment");
    galvan_dispatch_register(thunk_base + 0x1fc0ULL, galvan_imp_1016_api_ms_win_crt_runtime_l1_1_0_dll__seh_filter_exe, "api-ms-win-crt-runtime-l1-1-0.dll!_seh_filter_exe");
    galvan_dispatch_register(thunk_base + 0x1fc8ULL, galvan_imp_1017_api_ms_win_crt_runtime_l1_1_0_dll__initialize_onexit_table, "api-ms-win-crt-runtime-l1-1-0.dll!_initialize_onexit_table");
    galvan_dispatch_register(thunk_base + 0x1fd0ULL, galvan_imp_1018_api_ms_win_crt_runtime_l1_1_0_dll__register_onexit_function, "api-ms-win-crt-runtime-l1-1-0.dll!_register_onexit_function");
    galvan_dispatch_register(thunk_base + 0x1fd8ULL, galvan_imp_1019_api_ms_win_crt_runtime_l1_1_0_dll_strerror, "api-ms-win-crt-runtime-l1-1-0.dll!strerror");
    galvan_dispatch_register(thunk_base + 0x1fe0ULL, galvan_imp_1020_api_ms_win_crt_runtime_l1_1_0_dll__crt_atexit, "api-ms-win-crt-runtime-l1-1-0.dll!_crt_atexit");
    galvan_dispatch_register(thunk_base + 0x1fe8ULL, galvan_imp_1021_api_ms_win_crt_runtime_l1_1_0_dll__cexit, "api-ms-win-crt-runtime-l1-1-0.dll!_cexit");
    galvan_dispatch_register(thunk_base + 0x1ff0ULL, galvan_imp_1022_api_ms_win_crt_runtime_l1_1_0_dll__invalid_parameter_noinfo_noreturn, "api-ms-win-crt-runtime-l1-1-0.dll!_invalid_parameter_noinfo_noreturn");
    galvan_dispatch_register(thunk_base + 0x1ff8ULL, galvan_imp_1023_api_ms_win_crt_runtime_l1_1_0_dll__getpid, "api-ms-win-crt-runtime-l1-1-0.dll!_getpid");
    galvan_dispatch_register(thunk_base + 0x2000ULL, galvan_imp_1024_api_ms_win_crt_runtime_l1_1_0_dll_terminate, "api-ms-win-crt-runtime-l1-1-0.dll!terminate");
    galvan_dispatch_register(thunk_base + 0x2008ULL, galvan_imp_1025_api_ms_win_crt_locale_l1_1_0_dll_setlocale, "api-ms-win-crt-locale-l1-1-0.dll!setlocale");
    galvan_dispatch_register(thunk_base + 0x2010ULL, galvan_imp_1026_api_ms_win_crt_locale_l1_1_0_dll__free_locale, "api-ms-win-crt-locale-l1-1-0.dll!_free_locale");
    galvan_dispatch_register(thunk_base + 0x2018ULL, galvan_imp_1027_api_ms_win_crt_locale_l1_1_0_dll__configthreadlocale, "api-ms-win-crt-locale-l1-1-0.dll!_configthreadlocale");
    galvan_dispatch_register(thunk_base + 0x2020ULL, galvan_imp_1028_api_ms_win_crt_locale_l1_1_0_dll__create_locale, "api-ms-win-crt-locale-l1-1-0.dll!_create_locale");
    galvan_dispatch_register(thunk_base + 0x2028ULL, galvan_imp_1029_api_ms_win_crt_locale_l1_1_0_dll___initialize_lconv_for_unsigned_char, "api-ms-win-crt-locale-l1-1-0.dll!__initialize_lconv_for_unsigned_char");
    galvan_dispatch_register(thunk_base + 0x2030ULL, galvan_imp_1030_api_ms_win_crt_environment_l1_1_0_dll___p__wenviron, "api-ms-win-crt-environment-l1-1-0.dll!__p__wenviron");
    galvan_dispatch_register(thunk_base + 0x2038ULL, galvan_imp_1031_api_ms_win_crt_environment_l1_1_0_dll_getenv, "api-ms-win-crt-environment-l1-1-0.dll!getenv");
    galvan_dispatch_register(thunk_base + 0x2040ULL, galvan_imp_1032_api_ms_win_crt_environment_l1_1_0_dll__wgetenv_s, "api-ms-win-crt-environment-l1-1-0.dll!_wgetenv_s");
    galvan_dispatch_register(thunk_base + 0x2048ULL, galvan_imp_1033_api_ms_win_crt_environment_l1_1_0_dll_getenv_s, "api-ms-win-crt-environment-l1-1-0.dll!getenv_s");
    galvan_dispatch_register(thunk_base + 0x2050ULL, galvan_imp_1034_api_ms_win_crt_environment_l1_1_0_dll__putenv_s, "api-ms-win-crt-environment-l1-1-0.dll!_putenv_s");
    galvan_dispatch_register(thunk_base + 0x2058ULL, galvan_imp_1035_api_ms_win_crt_conio_l1_1_0_dll__cputs, "api-ms-win-crt-conio-l1-1-0.dll!_cputs");
    galvan_dispatch_register(thunk_base + 0x2060ULL, galvan_imp_1036_api_ms_win_crt_filesystem_l1_1_0_dll__fstat64, "api-ms-win-crt-filesystem-l1-1-0.dll!_fstat64");
    galvan_dispatch_register(thunk_base + 0x2068ULL, galvan_imp_1037_api_ms_win_crt_filesystem_l1_1_0_dll__waccess, "api-ms-win-crt-filesystem-l1-1-0.dll!_waccess");
    galvan_dispatch_register(thunk_base + 0x2070ULL, galvan_imp_1038_api_ms_win_crt_filesystem_l1_1_0_dll__unlink, "api-ms-win-crt-filesystem-l1-1-0.dll!_unlink");
    galvan_dispatch_register(thunk_base + 0x2078ULL, galvan_imp_1039_api_ms_win_crt_filesystem_l1_1_0_dll__wstat64i32, "api-ms-win-crt-filesystem-l1-1-0.dll!_wstat64i32");
    galvan_dispatch_register(thunk_base + 0x2080ULL, galvan_imp_1040_api_ms_win_crt_filesystem_l1_1_0_dll__stat64, "api-ms-win-crt-filesystem-l1-1-0.dll!_stat64");
    galvan_dispatch_register(thunk_base + 0x2088ULL, galvan_imp_1041_api_ms_win_crt_filesystem_l1_1_0_dll__lock_file, "api-ms-win-crt-filesystem-l1-1-0.dll!_lock_file");
    galvan_dispatch_register(thunk_base + 0x2090ULL, galvan_imp_1042_api_ms_win_crt_filesystem_l1_1_0_dll__unlock_file, "api-ms-win-crt-filesystem-l1-1-0.dll!_unlock_file");
    galvan_dispatch_register(thunk_base + 0x2098ULL, galvan_imp_1043_api_ms_win_crt_filesystem_l1_1_0_dll_remove, "api-ms-win-crt-filesystem-l1-1-0.dll!remove");
    galvan_dispatch_register(thunk_base + 0x20a0ULL, galvan_imp_1044_api_ms_win_crt_filesystem_l1_1_0_dll__fullpath, "api-ms-win-crt-filesystem-l1-1-0.dll!_fullpath");
    galvan_dispatch_register(thunk_base + 0x20a8ULL, galvan_imp_1045_api_ms_win_crt_filesystem_l1_1_0_dll__stat64i32, "api-ms-win-crt-filesystem-l1-1-0.dll!_stat64i32");
    galvan_dispatch_register(thunk_base + 0x20b0ULL, galvan_imp_1046_api_ms_win_crt_time_l1_1_0_dll__gmtime64_s, "api-ms-win-crt-time-l1-1-0.dll!_gmtime64_s");
    galvan_dispatch_register(thunk_base + 0x20b8ULL, galvan_imp_1047_api_ms_win_crt_time_l1_1_0_dll__time64, "api-ms-win-crt-time-l1-1-0.dll!_time64");
    galvan_dispatch_register(thunk_base + 0x20c0ULL, galvan_imp_1048_api_ms_win_crt_time_l1_1_0_dll__mktime64, "api-ms-win-crt-time-l1-1-0.dll!_mktime64");
    galvan_dispatch_register(thunk_base + 0x20c8ULL, galvan_imp_1049_api_ms_win_crt_time_l1_1_0_dll__gmtime64, "api-ms-win-crt-time-l1-1-0.dll!_gmtime64");
    galvan_dispatch_register(thunk_base + 0x20d0ULL, galvan_imp_1050_api_ms_win_crt_time_l1_1_0_dll_strftime, "api-ms-win-crt-time-l1-1-0.dll!strftime");
    galvan_dispatch_register(thunk_base + 0x20d8ULL, galvan_imp_1051_api_ms_win_crt_time_l1_1_0_dll__tzset, "api-ms-win-crt-time-l1-1-0.dll!_tzset");
    galvan_dispatch_register(thunk_base + 0x20e0ULL, galvan_imp_1052_api_ms_win_crt_time_l1_1_0_dll___tzname, "api-ms-win-crt-time-l1-1-0.dll!__tzname");
    galvan_dispatch_register(thunk_base + 0x20e8ULL, galvan_imp_1053_api_ms_win_crt_time_l1_1_0_dll___timezone, "api-ms-win-crt-time-l1-1-0.dll!__timezone");
    galvan_dispatch_register(thunk_base + 0x20f0ULL, galvan_imp_1054_api_ms_win_crt_time_l1_1_0_dll__localtime64_s, "api-ms-win-crt-time-l1-1-0.dll!_localtime64_s");
    galvan_dispatch_register(thunk_base + 0x20f8ULL, galvan_imp_1055_api_ms_win_crt_multibyte_l1_1_0_dll__mbspbrk, "api-ms-win-crt-multibyte-l1-1-0.dll!_mbspbrk");
    galvan_dispatch_register(thunk_base + 0x2100ULL, galvan_imp_1056_api_ms_win_crt_multibyte_l1_1_0_dll__mbsnbcmp, "api-ms-win-crt-multibyte-l1-1-0.dll!_mbsnbcmp");
    return 1057u;
}
