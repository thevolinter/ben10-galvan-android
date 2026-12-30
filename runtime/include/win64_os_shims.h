#ifndef GALVAN_OS_SHIMS_H
#define GALVAN_OS_SHIMS_H

#include "cpu.h"
#include <stddef.h>

/* UTF-16LE <-> UTF-8 helpers */
int galvan_utf16_to_utf8(const uint16_t *src, int src_len, char *dst, int dst_cap);
int galvan_utf8_to_utf16(const char *src, int src_len, uint16_t *dst, int dst_cap);

/* Shared Windows CWD helpers */
void galvan_os_get_cwd(char *dst, size_t dst_cap);
int  galvan_os_set_cwd(const char *win_path);

/* File, Directory & Handle shims */
void galvan_shim_CreateFileW(GalvanCpuContext *ctx);
void galvan_shim_ReadFile(GalvanCpuContext *ctx);
void galvan_shim_WriteFile(GalvanCpuContext *ctx);
void galvan_shim_CloseHandle(GalvanCpuContext *ctx);
void galvan_shim_GetFileSize(GalvanCpuContext *ctx);
void galvan_shim_GetFileSizeEx(GalvanCpuContext *ctx);
void galvan_shim_SetFilePointer(GalvanCpuContext *ctx);
void galvan_shim_SetFilePointerEx(GalvanCpuContext *ctx);
void galvan_shim_GetFileAttributesW(GalvanCpuContext *ctx);
void galvan_shim_GetFileAttributesExW(GalvanCpuContext *ctx);
void galvan_shim_CreateDirectoryW(GalvanCpuContext *ctx);
void galvan_shim_RemoveDirectoryW(GalvanCpuContext *ctx);
void galvan_shim_DeleteFileW(GalvanCpuContext *ctx);
void galvan_shim_MoveFileW(GalvanCpuContext *ctx);
void galvan_shim_FlushFileBuffers(GalvanCpuContext *ctx);
void galvan_shim_SetEndOfFile(GalvanCpuContext *ctx);
void galvan_shim_FindFirstFileW(GalvanCpuContext *ctx);
void galvan_shim_FindNextFileW(GalvanCpuContext *ctx);
void galvan_shim_FindClose(GalvanCpuContext *ctx);
void galvan_shim_GetFullPathNameW(GalvanCpuContext *ctx);
void galvan_shim_SetCurrentDirectoryW(GalvanCpuContext *ctx);
void galvan_shim_GetDiskFreeSpaceExW(GalvanCpuContext *ctx);
void galvan_shim_GetTempPathW(GalvanCpuContext *ctx);
void galvan_shim_GetTempPathA(GalvanCpuContext *ctx);
void galvan_shim_GetOverlappedResult(GalvanCpuContext *ctx);
void galvan_shim_CreateFileMappingW(GalvanCpuContext *ctx);
void galvan_shim_MapViewOfFile(GalvanCpuContext *ctx);
void galvan_shim_UnmapViewOfFile(GalvanCpuContext *ctx);

/* Sync & System shims */
void galvan_shim_InitCS(GalvanCpuContext *ctx);
void galvan_shim_EnterCS(GalvanCpuContext *ctx);
void galvan_shim_LeaveCS(GalvanCpuContext *ctx);
void galvan_shim_DeleteCS(GalvanCpuContext *ctx);
void galvan_shim_InitSRW(GalvanCpuContext *ctx);
void galvan_shim_AcqSRW(GalvanCpuContext *ctx);
void galvan_shim_RelSRW(GalvanCpuContext *ctx);
void galvan_shim_GetSystemInfo(GalvanCpuContext *ctx);
void galvan_shim_GlobalMemoryStatusEx(GalvanCpuContext *ctx);
void galvan_shim_MultiByteToWideChar(GalvanCpuContext *ctx);
void galvan_shim_WideCharToMultiByte(GalvanCpuContext *ctx);

/* USER32 Window & Message Loop shims bridged to Android SurfaceView */
void galvan_shim_RegisterClassExW(GalvanCpuContext *ctx);
void galvan_shim_CreateWindowExW(GalvanCpuContext *ctx);
void galvan_shim_ShowWindow(GalvanCpuContext *ctx);
void galvan_shim_GetClientRect(GalvanCpuContext *ctx);
void galvan_shim_GetWindowRect(GalvanCpuContext *ctx);
void galvan_shim_PeekMessageW(GalvanCpuContext *ctx);
void galvan_shim_GetMessageW(GalvanCpuContext *ctx);
void galvan_shim_TranslateMessage(GalvanCpuContext *ctx);
void galvan_shim_DispatchMessageW(GalvanCpuContext *ctx);
void galvan_shim_DefWindowProcW(GalvanCpuContext *ctx);
void galvan_shim_GetSystemMetrics(GalvanCpuContext *ctx);
void galvan_shim_GetForegroundWindow(GalvanCpuContext *ctx);
void galvan_shim_GetAsyncKeyState(GalvanCpuContext *ctx);


/* v11.2.0: Zero-copy lock-free-hit CS / SRWLock / QPC fast-paths for Box64 thunk wrapper */
uint64_t galvan_win_qpc(void);
void     galvan_fast_enter_cs(uint64_t addr);
void     galvan_fast_leave_cs(uint64_t addr);
uint64_t galvan_fast_try_enter_cs(uint64_t addr);
void     galvan_fast_acq_srw(uint64_t addr);
void     galvan_fast_rel_srw(uint64_t addr);
uint64_t galvan_fast_try_acq_srw(uint64_t addr);

#endif
