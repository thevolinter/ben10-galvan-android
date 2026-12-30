#define _GNU_SOURCE
#include "win64_os_shims.h"
#include "x64_jit.h"
#include "win64_shims.h"
#include "teb.h"
#include <ctype.h>
#include <dirent.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>
void galvan_window_set(int x, int y, int w, int h, int has_pos, int has_size);
void galvan_window_origin(int *x, int *y);
void galvan_client_dims(int *w, int *h);

#define MAX_HANDLES       4096
#define HANDLE_BASE       0x10000ULL
#define MAX_FIND_HANDLES  256
#define FIND_HANDLE_BASE  0x20000ULL

static int g_fds[MAX_HANDLES];
static pthread_mutex_t g_fd_lock = PTHREAD_MUTEX_INITIALIZER;
static int g_fds_inited = 0;

static char g_win_cwd[1024] = "Z:\\storage\\emulated\\0\\galvan\\Galvan\\Binaries\\Win64";
static pthread_mutex_t g_cwd_lock = PTHREAD_MUTEX_INITIALIZER;

typedef struct {
    DIR  *dir;
    char  dir_path[1024];
    char  pattern[256];
} FindSlot;

static FindSlot g_finds[MAX_FIND_HANDLES];
static pthread_mutex_t g_find_lock = PTHREAD_MUTEX_INITIALIZER;

static void set_win_last_error(uint32_t err) {
    GalvanTeb *t = galvan_teb_current();
    if (t) t->last_error = err;
}

static void set_last_error_from_errno(int e) {
    switch (e) {
        case 0:      set_win_last_error(0);   break;
        case ENOENT: set_win_last_error(2);   break; /* ERROR_FILE_NOT_FOUND */
        case ENOTDIR:set_win_last_error(3);   break; /* ERROR_PATH_NOT_FOUND */
        case EACCES:
        case EPERM:
        case EISDIR: set_win_last_error(5);   break; /* ERROR_ACCESS_DENIED */
        case EBADF:  set_win_last_error(6);   break; /* ERROR_INVALID_HANDLE */
        case EEXIST: set_win_last_error(183); break; /* ERROR_ALREADY_EXISTS */
        case ENOSPC: set_win_last_error(112); break; /* ERROR_DISK_FULL */
        default:     set_win_last_error(1);   break;
    }
}

static uint64_t unix_time_to_filetime(time_t t) {
    if (t < 0) t = 0;
    return ((uint64_t)t * 10000000ULL) + 116444736000000000ULL;
}

static void ensure_fds(void) {
    if (g_fds_inited) return;
    for (int i = 0; i < MAX_HANDLES; i++) g_fds[i] = -1;
    g_fds_inited = 1;
}

static uint64_t alloc_handle(int fd) {
    pthread_mutex_lock(&g_fd_lock);
    ensure_fds();
    for (int i = 1; i < MAX_HANDLES; i++) {
        if (g_fds[i] == -1) {
            g_fds[i] = fd;
            pthread_mutex_unlock(&g_fd_lock);
            return HANDLE_BASE + (uint64_t)i;
        }
    }
    pthread_mutex_unlock(&g_fd_lock);
    return (uint64_t)-1;
}

static int get_fd(uint64_t h) {
    if (h < HANDLE_BASE || h >= HANDLE_BASE + MAX_HANDLES) return -1;
    return g_fds[h - HANDLE_BASE];
}

int galvan_utf16_to_utf8(const uint16_t *src, int src_len, char *dst, int dst_cap) {
    if (!src || !dst || dst_cap <= 0) return 0;
    int i = 0, o = 0;
    while ((src_len < 0 || i < src_len) && src[i] != 0 && o + 4 < dst_cap) {
        uint16_t c = src[i++];
        if (c < 0x80) dst[o++] = (char)c;
        else if (c < 0x800) { dst[o++] = (char)(0xC0 | (c >> 6)); dst[o++] = (char)(0x80 | (c & 0x3F)); }
        else { dst[o++] = (char)(0xE0 | (c >> 12)); dst[o++] = (char)(0x80 | ((c >> 6) & 0x3F)); dst[o++] = (char)(0x80 | (c & 0x3F)); }
    }
    dst[o] = '\0';
    return o;
}

int galvan_utf8_to_utf16(const char *src, int src_len, uint16_t *dst, int dst_cap) {
    if (!src || !dst || dst_cap <= 0) return 0;
    int i = 0, o = 0;
    while ((src_len < 0 || i < src_len) && src[i] != '\0' && o + 1 < dst_cap) {
        dst[o++] = (uint8_t)src[i++];
    }
    dst[o] = 0;
    return o;
}

void galvan_os_get_cwd(char *dst, size_t dst_cap) {
    if (!dst || dst_cap == 0) return;
    pthread_mutex_lock(&g_cwd_lock);
    snprintf(dst, dst_cap, "%s", g_win_cwd);
    pthread_mutex_unlock(&g_cwd_lock);
}

/* Collapse /./ and /../ segments lexically in a POSIX path */
static void canonicalize_posix_path(char *path) {
    if (!path || path[0] != '/') return;
    char *parts[128];
    int nparts = 0;
    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", path);

    char *p = tmp;
    while (*p) {
        while (*p == '/') p++;
        if (!*p) break;
        char *start = p;
        while (*p && *p != '/') p++;
        if (*p) *p++ = '\0';
        if (strcmp(start, ".") == 0) {
            continue;
        } else if (strcmp(start, "..") == 0) {
            if (nparts > 0) nparts--;
        } else if (nparts < 128) {
            parts[nparts++] = start;
        }
    }
    if (nparts == 0) {
        strcpy(path, "/");
        return;
    }
    size_t pos = 0;
    for (int i = 0; i < nparts; i++) {
        size_t l = strlen(parts[i]);
        if (pos + 1 + l + 1 >= 1024) break;
        path[pos++] = '/';
        memcpy(path + pos, parts[i], l);
        pos += l;
    }
    path[pos] = '\0';
}

static void normalize_win_path_buf(const char *in, char *out, size_t out_cap) {
    if (!out || out_cap == 0) return;
    if (!in || !in[0]) { out[0] = '\0'; return; }

    char tmp[1024];
    snprintf(tmp, sizeof(tmp), "%s", in);
    for (char *s = tmp; *s; s++) {
        if (*s == '\\') *s = '/';
    }

    char *p = tmp;
    /* Strip extended-length Windows path prefix (\\?\ or \\.\) */
    if (strncmp(p, "//?/", 4) == 0 || strncmp(p, "//./", 4) == 0) {
        p += 4;
    }
    /* Strip X: drive letter prefix */
    if (p[0] && p[1] == ':' && (p[2] == '/' || p[2] == '\0')) {
        p += 2;
        if (*p == '\0') {
            snprintf(out, out_cap, "/");
            return;
        }
    }

    if (p[0] == '/') {
        snprintf(out, out_cap, "%s", p);
    } else {
        /* Resolve relative path against current Windows working directory */
        char cwd_win[1024];
        galvan_os_get_cwd(cwd_win, sizeof(cwd_win));
        char cwd_posix[1024];
        snprintf(cwd_posix, sizeof(cwd_posix), "%s", cwd_win);
        for (char *s = cwd_posix; *s; s++) {
            if (*s == '\\') *s = '/';
        }
        char *cp = cwd_posix;
        if (cp[0] && cp[1] == ':' && cp[2] == '/') cp += 2;
        snprintf(out, out_cap, "%s/%s", cp, p);
    }

    canonicalize_posix_path(out);
    size_t len = strlen(out);
    while (len > 1 && out[len - 1] == '/') {
        out[--len] = '\0';
    }
}

int galvan_os_set_cwd(const char *win_path) {
    if (!win_path || !win_path[0]) return 0;
    char posix[1024];
    normalize_win_path_buf(win_path, posix, sizeof(posix));
    struct stat st;
    if (stat(posix, &st) != 0 || !S_ISDIR(st.st_mode)) {
        set_last_error_from_errno(errno ? errno : ENOENT);
        return 0;
    }
    char next_win[1024];
    snprintf(next_win, sizeof(next_win), "Z:%s", posix);
    for (char *s = next_win; *s; s++) {
        if (*s == '/') *s = '\\';
    }
    pthread_mutex_lock(&g_cwd_lock);
    snprintf(g_win_cwd, sizeof(g_win_cwd), "%s", next_win);
    pthread_mutex_unlock(&g_cwd_lock);
    set_win_last_error(0);
    return 1;
}


/* v7.2.1: Capture real cutscene video file paths (.mp4/.wmv/.webm/.mov/.mkv) for native Android VideoView playback */
#include <pthread.h>
#include <time.h>
extern uint64_t galvan_vk_bridge_get_present_count(void);
static pthread_mutex_t g_cs_mu = PTHREAD_MUTEX_INITIALIZER;
static char g_cs_pending[1024] = {0};
static char g_cs_last[1024] = {0};
static time_t g_cs_last_ts = 0;

static void galvan_maybe_queue_cutscene(const char *path) {
    if (!path || !path[0]) return;
    if (galvan_vk_bridge_get_present_count() < 30ULL) return;
    size_t len = strlen(path);
    if (len < 5) return;
    const char *ext = path + len - 4;
    int is_vid = (strcasecmp(ext, ".mp4") == 0 || strcasecmp(ext, ".wmv") == 0 ||
                  strcasecmp(ext, ".mov") == 0 || strcasecmp(ext, ".mkv") == 0 ||
                  (len >= 6 && strcasecmp(path + len - 5, ".webm") == 0));
    if (!is_vid) return;
    struct stat st;
    if (stat(path, &st) != 0 || !S_ISREG(st.st_mode) || st.st_size < 4096) return;
    time_t now = time(NULL);
    pthread_mutex_lock(&g_cs_mu);
    if (!(strcmp(g_cs_last, path) == 0 && (now - g_cs_last_ts) < 5)) {
        snprintf(g_cs_pending, sizeof(g_cs_pending), "%s", path);
        snprintf(g_cs_last, sizeof(g_cs_last), "%s", path);
        g_cs_last_ts = now;
    }
    pthread_mutex_unlock(&g_cs_mu);
}

int galvan_poll_pending_cutscene(char *out_buf, size_t out_sz) {
    if (!out_buf || out_sz == 0) return 0;
    out_buf[0] = '\0';
    int got = 0;
    pthread_mutex_lock(&g_cs_mu);
    if (g_cs_pending[0]) {
        snprintf(out_buf, out_sz, "%s", g_cs_pending);
        g_cs_pending[0] = '\0';
        got = 1;
    }
    pthread_mutex_unlock(&g_cs_mu);
    return got;
}

void galvan_shim_CreateFileW(GalvanCpuContext *ctx) {
    char raw[1024], path[1024];
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rcx, -1, raw, sizeof(raw));
    normalize_win_path_buf(raw, path, sizeof(path));

    uint32_t access = (uint32_t)ctx->rdx;
    uint32_t disp = 3; /* OPEN_EXISTING default */
    uint32_t attrs = 0;
    if (ctx->rsp >= 0x10000ULL) {
        disp  = *(uint32_t *)(uintptr_t)(ctx->rsp + 40);
        attrs = *(uint32_t *)(uintptr_t)(ctx->rsp + 48);
    }

    struct stat st;
    int exists = (stat(path, &st) == 0);
    if (exists && S_ISREG(st.st_mode)) galvan_maybe_queue_cutscene(path);

    /* On Windows, CreateFileW on a directory fails unless FILE_FLAG_BACKUP_SEMANTICS (0x02000000) is set! */
    if (exists && S_ISDIR(st.st_mode)) {
        if ((attrs & 0x02000000U) == 0) {
            set_win_last_error(5); /* ERROR_ACCESS_DENIED */
            ctx->rax = (uint64_t)-1;
            return;
        }
        int dfd = open(path, O_RDONLY | O_DIRECTORY);
        if (dfd < 0) {
            set_last_error_from_errno(errno);
            ctx->rax = (uint64_t)-1;
            return;
        }
        set_win_last_error(0);
        ctx->rax = alloc_handle(dfd);
        return;
    }

    int flags = O_RDONLY;
    int want_read  = (access & 0x80000000U) != 0 || (access & 0x00000001U) != 0;
    int want_write = (access & 0x40000000U) != 0 || (access & 0x00000002U) != 0 || (access & 0x00000004U) != 0;
    if (want_read && want_write) flags = O_RDWR;
    else if (want_write) flags = O_WRONLY;
    else flags = O_RDONLY;

    switch (disp) {
        case 1: /* CREATE_NEW */
            flags |= O_CREAT | O_EXCL;
            break;
        case 2: /* CREATE_ALWAYS */
            flags |= O_CREAT | O_TRUNC;
            break;
        case 3: /* OPEN_EXISTING */
            break;
        case 4: /* OPEN_ALWAYS */
            flags |= O_CREAT;
            break;
        case 5: /* TRUNCATE_EXISTING */
            flags |= O_TRUNC;
            break;
        default:
            break;
    }

    int fd = open(path, flags, 0644);
    if (fd < 0) {
        set_last_error_from_errno(errno);
        ctx->rax = (uint64_t)-1;
        return;
    }
    if ((disp == 2 || disp == 4) && exists) {
        set_win_last_error(183); /* ERROR_ALREADY_EXISTS */
    } else {
        set_win_last_error(0);
    }
    ctx->rax = alloc_handle(fd);
}

#define MAX_MAP_HANDLES   512
#define MAP_HANDLE_BASE   0x30000ULL
#define MAX_MAP_VIEWS     512

typedef struct {
    int    fd;
    size_t size;
    int    prot;
    int    used;
} MapSlot;

typedef struct {
    void  *ptr;
    size_t len;
} ViewSlot;

static MapSlot  g_maps[MAX_MAP_HANDLES];
static ViewSlot g_views[MAX_MAP_VIEWS];
static pthread_mutex_t g_map_lock = PTHREAD_MUTEX_INITIALIZER;

void galvan_shim_ReadFile(GalvanCpuContext *ctx) {
    int fd = get_fd(ctx->rcx);
    void *buf = (void *)(uintptr_t)ctx->rdx;
    uint32_t to_read = (uint32_t)ctx->r8;
    uint32_t *out_read = (uint32_t *)(uintptr_t)ctx->r9;
    uint8_t *ov = NULL;
    if (ctx->rsp >= 0x10000ULL) {
        uint64_t ov_addr = *(const uint64_t *)(uintptr_t)(ctx->rsp + 40);
        if (ov_addr >= 0x10000ULL) ov = (uint8_t *)(uintptr_t)ov_addr;
    }
    if (out_read) *out_read = 0;
    if (fd < 0 || !buf) {
        set_win_last_error(6); /* ERROR_INVALID_HANDLE */
        ctx->rax = 0;
        return;
    }
    ssize_t n;
    if (ov) {
        uint32_t off_lo = 0, off_hi = 0;
        memcpy(&off_lo, ov + 0x10, 4);
        memcpy(&off_hi, ov + 0x14, 4);
        off_t offset = (off_t)(((uint64_t)off_hi << 32) | (uint64_t)off_lo);
        n = pread(fd, buf, to_read, offset);
        if (n >= 0) {
            uint64_t done = (uint64_t)n;
            memcpy(ov + 0x08, &done, 8); /* InternalHigh */
        }
    } else {
        n = read(fd, buf, to_read);
    }
    if (n < 0) {
        set_last_error_from_errno(errno);
        ctx->rax = 0;
        return;
    }
    if (out_read) *out_read = (uint32_t)n;
    set_win_last_error(0);
    ctx->rax = 1;
}

void galvan_shim_WriteFile(GalvanCpuContext *ctx) {
    uint64_t h = ctx->rcx;
    const void *buf = (const void *)(uintptr_t)ctx->rdx;
    uint32_t to_write = (uint32_t)ctx->r8;
    uint32_t *out_written = (uint32_t *)(uintptr_t)ctx->r9;
    uint8_t *ov = NULL;
    if (ctx->rsp >= 0x10000ULL) {
        uint64_t ov_addr = *(const uint64_t *)(uintptr_t)(ctx->rsp + 40);
        if (ov_addr >= 0x10000ULL) ov = (uint8_t *)(uintptr_t)ov_addr;
    }
    if (out_written) *out_written = 0;
    /* Handle stdout/stderr pseudo-handles (0x11, 0x12) */
    if (h == 0x11ULL || h == 0x12ULL) {
        if (out_written) *out_written = to_write;
        ctx->rax = 1;
        return;
    }
    int fd = get_fd(h);
    if (fd < 0 || !buf) {
        set_win_last_error(6);
        ctx->rax = 0;
        return;
    }
    ssize_t n;
    if (ov) {
        uint32_t off_lo = 0, off_hi = 0;
        memcpy(&off_lo, ov + 0x10, 4);
        memcpy(&off_hi, ov + 0x14, 4);
        off_t offset = (off_t)(((uint64_t)off_hi << 32) | (uint64_t)off_lo);
        n = pwrite(fd, buf, to_write, offset);
        if (n >= 0) {
            uint64_t done = (uint64_t)n;
            memcpy(ov + 0x08, &done, 8);
        }
    } else {
        n = write(fd, buf, to_write);
    }
    if (n < 0) {
        set_last_error_from_errno(errno);
        ctx->rax = 0;
        return;
    }
    if (out_written) *out_written = (uint32_t)n;
    set_win_last_error(0);
    ctx->rax = 1;
}

void galvan_shim_GetOverlappedResult(GalvanCpuContext *ctx) {
    /* BOOL GetOverlappedResult(HANDLE, LPOVERLAPPED ov, LPDWORD lpTransferred, BOOL bWait) */
    uint8_t *ov = (uint8_t *)(uintptr_t)ctx->rdx;
    uint32_t *out_n = (uint32_t *)(uintptr_t)ctx->r8;
    if (!ov) { set_win_last_error(87); ctx->rax = 0; return; }
    uint64_t done = 0;
    memcpy(&done, ov + 0x08, 8);
    if (out_n) *out_n = (uint32_t)done;
    set_win_last_error(0);
    ctx->rax = 1;
}

void galvan_shim_CreateFileMappingW(GalvanCpuContext *ctx) {
    /* HANDLE CreateFileMappingW(HANDLE hFile, LPSECURITY_ATTRIBUTES, DWORD flProtect, DWORD dwMaxHi, DWORD dwMaxLo, LPCWSTR lpName) */
    uint64_t hfile = ctx->rcx;
    uint32_t fl_prot = (uint32_t)ctx->r8;
    uint32_t max_hi = (uint32_t)ctx->r9;
    uint32_t max_lo = 0;
    if (ctx->rsp >= 0x10000ULL) {
        max_lo = *(const uint32_t *)(uintptr_t)(ctx->rsp + 40);
    }
    size_t sz = (size_t)(((uint64_t)max_hi << 32) | (uint64_t)max_lo);
    int prot = PROT_READ;
    if ((fl_prot & 0x04U) || (fl_prot & 0x08U) || (fl_prot & 0x40U)) prot |= PROT_WRITE;

    int dup_fd = -1;
    if (hfile != (uint64_t)-1) {
        int fd = get_fd(hfile);
        if (fd < 0) { set_win_last_error(6); ctx->rax = 0; return; }
        struct stat st;
        if (fstat(fd, &st) != 0) { set_last_error_from_errno(errno); ctx->rax = 0; return; }
        if (sz == 0) sz = (size_t)st.st_size;
        if (sz == 0) { set_win_last_error(1006); ctx->rax = 0; return; }
        dup_fd = dup(fd);
        if (dup_fd < 0) { set_last_error_from_errno(errno); ctx->rax = 0; return; }
    } else if (sz == 0) {
        sz = 0x10000u;
    }

    pthread_mutex_lock(&g_map_lock);
    int slot = -1;
    for (int i = 1; i < MAX_MAP_HANDLES; i++) {
        if (!g_maps[i].used) {
            g_maps[i].fd   = dup_fd;
            g_maps[i].size = sz;
            g_maps[i].prot = prot;
            g_maps[i].used = 1;
            slot = i;
            break;
        }
    }
    pthread_mutex_unlock(&g_map_lock);

    if (slot < 0) {
        if (dup_fd >= 0) close(dup_fd);
        set_win_last_error(8);
        ctx->rax = 0;
        return;
    }
    set_win_last_error(0);
    ctx->rax = MAP_HANDLE_BASE + (uint64_t)slot;
}

void galvan_shim_MapViewOfFile(GalvanCpuContext *ctx) {
    /* LPVOID MapViewOfFile(HANDLE hMap, DWORD dwAccess, DWORD offHi, DWORD offLo, SIZE_T bytesToMap) */
    uint64_t h = ctx->rcx;
    uint32_t access = (uint32_t)ctx->rdx;
    uint32_t off_hi = (uint32_t)ctx->r8;
    uint32_t off_lo = (uint32_t)ctx->r9;
    size_t req_len = 0;
    if (ctx->rsp >= 0x10000ULL) {
        req_len = (size_t)(*(const uint64_t *)(uintptr_t)(ctx->rsp + 40));
    }
    if (h < MAP_HANDLE_BASE || h >= MAP_HANDLE_BASE + MAX_MAP_HANDLES) {
        set_win_last_error(6);
        ctx->rax = 0;
        return;
    }
    int slot = (int)(h - MAP_HANDLE_BASE);
    pthread_mutex_lock(&g_map_lock);
    int used = g_maps[slot].used;
    int fd   = g_maps[slot].fd;
    size_t msz = g_maps[slot].size;
    int prot = g_maps[slot].prot;
    pthread_mutex_unlock(&g_map_lock);

    if (!used) { set_win_last_error(6); ctx->rax = 0; return; }
    if (access & 0x0002U) prot |= PROT_WRITE;

    off_t offset = (off_t)(((uint64_t)off_hi << 32) | (uint64_t)off_lo);
    size_t len = (req_len > 0) ? req_len : ((offset < (off_t)msz) ? (msz - (size_t)offset) : 0);
    if (len == 0) { set_win_last_error(87); ctx->rax = 0; return; }

    int mflags = (fd >= 0) ? MAP_PRIVATE : (MAP_PRIVATE | MAP_ANONYMOUS);
    void *p = mmap(NULL, len, prot, mflags, fd, offset);
    if (p == MAP_FAILED) {
        set_last_error_from_errno(errno);
        ctx->rax = 0;
        return;
    }
    pthread_mutex_lock(&g_map_lock);
    for (int i = 0; i < MAX_MAP_VIEWS; i++) {
        if (!g_views[i].ptr) {
            g_views[i].ptr = p;
            g_views[i].len = len;
            break;
        }
    }
    pthread_mutex_unlock(&g_map_lock);

    // Register entire mapped view as ONE Unicorn2 region
    galvan_jit_map_region((uint64_t)(uintptr_t)p, len);

    set_win_last_error(0);
    ctx->rax = (uint64_t)(uintptr_t)p;
}

void galvan_shim_UnmapViewOfFile(GalvanCpuContext *ctx) {
    void *p = (void *)(uintptr_t)ctx->rcx;
    if (!p) { ctx->rax = 0; return; }
    size_t len = 0;
    pthread_mutex_lock(&g_map_lock);
    for (int i = 0; i < MAX_MAP_VIEWS; i++) {
        if (g_views[i].ptr == p) {
            len = g_views[i].len;
            g_views[i].ptr = NULL;
            g_views[i].len = 0;
            break;
        }
    }
    pthread_mutex_unlock(&g_map_lock);
    if (len > 0) {
        // Unmap from Unicorn2 BEFORE releasing host virtual address space!
        galvan_jit_unmap_region((uint64_t)(uintptr_t)p, len);
        munmap(p, len);
    }
    ctx->rax = 1;
}

void galvan_shim_CloseHandle(GalvanCpuContext *ctx) {
    uint64_t h = ctx->rcx;
    if (h >= HANDLE_BASE && h < HANDLE_BASE + MAX_HANDLES) {
        pthread_mutex_lock(&g_fd_lock);
        int fd = g_fds[h - HANDLE_BASE];
        g_fds[h - HANDLE_BASE] = -1;
        pthread_mutex_unlock(&g_fd_lock);
        if (fd >= 0) close(fd);
    } else if (h >= MAP_HANDLE_BASE && h < MAP_HANDLE_BASE + MAX_MAP_HANDLES) {
        int slot = (int)(h - MAP_HANDLE_BASE);
        pthread_mutex_lock(&g_map_lock);
        int fd = g_maps[slot].used ? g_maps[slot].fd : -1;
        g_maps[slot].used = 0;
        g_maps[slot].fd = -1;
        pthread_mutex_unlock(&g_map_lock);
        if (fd >= 0) close(fd);
    }
    ctx->rax = 1;
}

void galvan_shim_GetFileSize(GalvanCpuContext *ctx) {
    int fd = get_fd(ctx->rcx);
    uint32_t *high_out = (uint32_t *)(uintptr_t)ctx->rdx;
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0) {
        set_last_error_from_errno(errno ? errno : EBADF);
        ctx->rax = 0xFFFFFFFFULL;
        return;
    }
    uint64_t sz = (uint64_t)st.st_size;
    if (high_out) *high_out = (uint32_t)(sz >> 32);
    set_win_last_error(0);
    ctx->rax = (uint64_t)(uint32_t)(sz & 0xFFFFFFFFULL);
}

void galvan_shim_GetFileSizeEx(GalvanCpuContext *ctx) {
    int fd = get_fd(ctx->rcx);
    int64_t *out_sz = (int64_t *)(uintptr_t)ctx->rdx;
    struct stat st;
    if (fd < 0 || fstat(fd, &st) != 0) {
        set_last_error_from_errno(errno ? errno : EBADF);
        ctx->rax = 0;
        return;
    }
    if (out_sz) *out_sz = (int64_t)st.st_size;
    set_win_last_error(0);
    ctx->rax = 1;
}

void galvan_shim_SetFilePointer(GalvanCpuContext *ctx) {
    int fd = get_fd(ctx->rcx);
    int32_t dist_lo = (int32_t)ctx->rdx;
    int32_t *dist_hi_ptr = (int32_t *)(uintptr_t)ctx->r8;
    uint32_t method = (uint32_t)ctx->r9;
    int64_t dist = dist_hi_ptr
        ? (((int64_t)(*dist_hi_ptr) << 32) | (uint32_t)dist_lo)
        : (int64_t)dist_lo;
    int whence = (method == 1) ? SEEK_CUR : (method == 2 ? SEEK_END : SEEK_SET);
    off_t p = (fd >= 0) ? lseek(fd, (off_t)dist, whence) : -1;
    if (p < 0) {
        set_last_error_from_errno(errno ? errno : EBADF);
        ctx->rax = 0xFFFFFFFFULL;
        return;
    }
    if (dist_hi_ptr) *dist_hi_ptr = (int32_t)((uint64_t)p >> 32);
    set_win_last_error(0);
    ctx->rax = (uint64_t)(uint32_t)((uint64_t)p & 0xFFFFFFFFULL);
}

void galvan_shim_SetFilePointerEx(GalvanCpuContext *ctx) {
    int fd = get_fd(ctx->rcx);
    int64_t dist = (int64_t)ctx->rdx;
    int64_t *new_pos = (int64_t *)(uintptr_t)ctx->r8;
    uint32_t method = (uint32_t)ctx->r9;
    int whence = (method == 1) ? SEEK_CUR : (method == 2 ? SEEK_END : SEEK_SET);
    off_t p = (fd >= 0) ? lseek(fd, (off_t)dist, whence) : -1;
    if (p < 0) {
        set_last_error_from_errno(errno ? errno : EBADF);
        ctx->rax = 0;
        return;
    }
    if (new_pos) *new_pos = (int64_t)p;
    set_win_last_error(0);
    ctx->rax = 1;
}

void galvan_shim_GetFileAttributesW(GalvanCpuContext *ctx) {
    char raw[1024], path[1024];
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rcx, -1, raw, sizeof(raw));
    normalize_win_path_buf(raw, path, sizeof(path));
    struct stat st;
    if (stat(path, &st) != 0) {
        set_last_error_from_errno(errno);
        ctx->rax = 0xFFFFFFFFULL;
        return;
    }
    if (S_ISREG(st.st_mode)) galvan_maybe_queue_cutscene(path);
    set_win_last_error(0);
    ctx->rax = S_ISDIR(st.st_mode) ? 0x10ULL : 0x80ULL;
}

void galvan_shim_GetFileAttributesExW(GalvanCpuContext *ctx) {
    /* BOOL GetFileAttributesExW(LPCWSTR lpFileName, GET_FILEEX_INFO_LEVELS, LPVOID lpFileInformation) */
    char raw[1024], path[1024];
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rcx, -1, raw, sizeof(raw));
    normalize_win_path_buf(raw, path, sizeof(path));
    uint8_t *info = (uint8_t *)(uintptr_t)ctx->r8;
    struct stat st;
    if (!info || stat(path, &st) != 0) {
        set_last_error_from_errno(errno ? errno : ENOENT);
        ctx->rax = 0;
        return;
    }
    uint32_t attr = S_ISDIR(st.st_mode) ? 0x10U : 0x80U;
    uint64_t ctime_ft = unix_time_to_filetime(st.st_ctime);
    uint64_t atime_ft = unix_time_to_filetime(st.st_atime);
    uint64_t mtime_ft = unix_time_to_filetime(st.st_mtime);
    uint64_t sz = S_ISDIR(st.st_mode) ? 0ULL : (uint64_t)st.st_size;
    uint32_t sz_hi = (uint32_t)(sz >> 32);
    uint32_t sz_lo = (uint32_t)(sz & 0xFFFFFFFFULL);

    memcpy(info + 0,  &attr,     4);
    memcpy(info + 4,  &ctime_ft, 8);
    memcpy(info + 12, &atime_ft, 8);
    memcpy(info + 20, &mtime_ft, 8);
    memcpy(info + 28, &sz_hi,    4);
    memcpy(info + 32, &sz_lo,    4);
    set_win_last_error(0);
    ctx->rax = 1;
}

void galvan_shim_CreateDirectoryW(GalvanCpuContext *ctx) {
    char raw[1024], path[1024];
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rcx, -1, raw, sizeof(raw));
    normalize_win_path_buf(raw, path, sizeof(path));
    if (mkdir(path, 0755) == 0) {
        set_win_last_error(0);
        ctx->rax = 1;
    } else if (errno == EEXIST) {
        set_win_last_error(183); /* ERROR_ALREADY_EXISTS */
        ctx->rax = 0;
    } else {
        set_last_error_from_errno(errno);
        ctx->rax = 0;
    }
}

void galvan_shim_RemoveDirectoryW(GalvanCpuContext *ctx) {
    char raw[1024], path[1024];
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rcx, -1, raw, sizeof(raw));
    normalize_win_path_buf(raw, path, sizeof(path));
    if (rmdir(path) == 0) { set_win_last_error(0); ctx->rax = 1; }
    else { set_last_error_from_errno(errno); ctx->rax = 0; }
}

void galvan_shim_DeleteFileW(GalvanCpuContext *ctx) {
    char raw[1024], path[1024];
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rcx, -1, raw, sizeof(raw));
    normalize_win_path_buf(raw, path, sizeof(path));
    if (unlink(path) == 0) { set_win_last_error(0); ctx->rax = 1; }
    else { set_last_error_from_errno(errno); ctx->rax = 0; }
}

void galvan_shim_MoveFileW(GalvanCpuContext *ctx) {
    char raw1[1024], p1[1024], raw2[1024], p2[1024];
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rcx, -1, raw1, sizeof(raw1));
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rdx, -1, raw2, sizeof(raw2));
    normalize_win_path_buf(raw1, p1, sizeof(p1));
    normalize_win_path_buf(raw2, p2, sizeof(p2));
    if (rename(p1, p2) == 0) { set_win_last_error(0); ctx->rax = 1; }
    else { set_last_error_from_errno(errno); ctx->rax = 0; }
}

void galvan_shim_FlushFileBuffers(GalvanCpuContext *ctx) {
    int fd = get_fd(ctx->rcx);
    if (fd >= 0) fsync(fd);
    ctx->rax = 1;
}

void galvan_shim_SetEndOfFile(GalvanCpuContext *ctx) {
    int fd = get_fd(ctx->rcx);
    if (fd < 0) { set_win_last_error(6); ctx->rax = 0; return; }
    off_t cur = lseek(fd, 0, SEEK_CUR);
    if (cur < 0 || ftruncate(fd, cur) != 0) {
        set_last_error_from_errno(errno);
        ctx->rax = 0;
        return;
    }
    set_win_last_error(0);
    ctx->rax = 1;
}

/* Case-insensitive Windows wildcard matcher (* and ?) */
static int win_wildcard_match(const char *pat, const char *str) {
    if (strcmp(pat, "*") == 0 || strcmp(pat, "*.*") == 0) return 1;
    while (*pat) {
        if (*pat == '*') {
            while (*pat == '*') pat++;
            if (!*pat) return 1;
            while (*str) {
                if (win_wildcard_match(pat, str)) return 1;
                str++;
            }
            return 0;
        } else if (*pat == '?') {
            if (!*str) return 0;
            pat++; str++;
        } else {
            if (tolower((unsigned char)*pat) != tolower((unsigned char)*str)) return 0;
            pat++; str++;
        }
    }
    return *str == '\0';
}

static void fill_find_data_w(uint8_t *fdw, const char *dir_path, const char *name) {
    /* WIN32_FIND_DATAW is 592 bytes on Windows */
    memset(fdw, 0, 592);
    char full[1280];
    snprintf(full, sizeof(full), "%s/%s", dir_path, name);
    struct stat st;
    uint32_t attr = 0x80U;
    uint64_t ctime_ft = 0, atime_ft = 0, mtime_ft = 0, sz = 0;
    if (stat(full, &st) == 0) {
        attr = S_ISDIR(st.st_mode) ? 0x10U : 0x80U;
        ctime_ft = unix_time_to_filetime(st.st_ctime);
        atime_ft = unix_time_to_filetime(st.st_atime);
        mtime_ft = unix_time_to_filetime(st.st_mtime);
        sz = S_ISDIR(st.st_mode) ? 0ULL : (uint64_t)st.st_size;
    }
    uint32_t sz_hi = (uint32_t)(sz >> 32);
    uint32_t sz_lo = (uint32_t)(sz & 0xFFFFFFFFULL);
    memcpy(fdw + 0,  &attr,     4);
    memcpy(fdw + 4,  &ctime_ft, 8);
    memcpy(fdw + 12, &atime_ft, 8);
    memcpy(fdw + 20, &mtime_ft, 8);
    memcpy(fdw + 28, &sz_hi,    4);
    memcpy(fdw + 32, &sz_lo,    4);
    /* cFileName at offset 44, MAX_PATH = 260 WCHARs */
    galvan_utf8_to_utf16(name, -1, (uint16_t *)(fdw + 44), 260);
}

void galvan_shim_FindFirstFileW(GalvanCpuContext *ctx) {
    char raw[1024], path[1024];
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rcx, -1, raw, sizeof(raw));
    uint8_t *fdw = (uint8_t *)(uintptr_t)ctx->rdx;
    if (!raw[0] || !fdw) {
        set_win_last_error(2);
        ctx->rax = (uint64_t)-1;
        return;
    }
    normalize_win_path_buf(raw, path, sizeof(path));

    char dir_path[1024];
    char pat[256];
    char *slash = strrchr(path, '/');
    if (slash) {
        size_t dlen = (size_t)(slash - path);
        if (dlen == 0) {
            strcpy(dir_path, "/");
        } else {
            if (dlen >= sizeof(dir_path)) dlen = sizeof(dir_path) - 1;
            memcpy(dir_path, path, dlen);
            dir_path[dlen] = '\0';
        }
        snprintf(pat, sizeof(pat), "%s", slash + 1);
    } else {
        strcpy(dir_path, "/");
        snprintf(pat, sizeof(pat), "%s", path);
    }
    if (!pat[0]) strcpy(pat, "*");

    DIR *d = opendir(dir_path);
    if (!d) {
        set_last_error_from_errno(errno);
        ctx->rax = (uint64_t)-1;
        return;
    }

    struct dirent *ent;
    int found = 0;
    while ((ent = readdir(d)) != NULL) {
        if (win_wildcard_match(pat, ent->d_name)) {
            fill_find_data_w(fdw, dir_path, ent->d_name);
            found = 1;
            break;
        }
    }
    if (!found) {
        closedir(d);
        set_win_last_error(2); /* ERROR_FILE_NOT_FOUND */
        ctx->rax = (uint64_t)-1;
        return;
    }

    pthread_mutex_lock(&g_find_lock);
    int slot = -1;
    for (int i = 1; i < MAX_FIND_HANDLES; i++) {
        if (g_finds[i].dir == NULL) {
            g_finds[i].dir = d;
            snprintf(g_finds[i].dir_path, sizeof(g_finds[i].dir_path), "%s", dir_path);
            snprintf(g_finds[i].pattern, sizeof(g_finds[i].pattern), "%s", pat);
            slot = i;
            break;
        }
    }
    pthread_mutex_unlock(&g_find_lock);

    if (slot < 0) {
        closedir(d);
        set_win_last_error(8);
        ctx->rax = (uint64_t)-1;
        return;
    }
    set_win_last_error(0);
    ctx->rax = FIND_HANDLE_BASE + (uint64_t)slot;
}

void galvan_shim_FindNextFileW(GalvanCpuContext *ctx) {
    uint64_t h = ctx->rcx;
    uint8_t *fdw = (uint8_t *)(uintptr_t)ctx->rdx;
    if (h < FIND_HANDLE_BASE || h >= FIND_HANDLE_BASE + MAX_FIND_HANDLES || !fdw) {
        set_win_last_error(6);
        ctx->rax = 0;
        return;
    }
    int slot = (int)(h - FIND_HANDLE_BASE);
    pthread_mutex_lock(&g_find_lock);
    DIR *d = g_finds[slot].dir;
    char dir_path[1024], pat[256];
    if (d) {
        snprintf(dir_path, sizeof(dir_path), "%s", g_finds[slot].dir_path);
        snprintf(pat, sizeof(pat), "%s", g_finds[slot].pattern);
    }
    pthread_mutex_unlock(&g_find_lock);

    if (!d) {
        set_win_last_error(6);
        ctx->rax = 0;
        return;
    }

    struct dirent *ent;
    while ((ent = readdir(d)) != NULL) {
        if (win_wildcard_match(pat, ent->d_name)) {
            fill_find_data_w(fdw, dir_path, ent->d_name);
            set_win_last_error(0);
            ctx->rax = 1;
            return;
        }
    }
    set_win_last_error(18); /* ERROR_NO_MORE_FILES */
    ctx->rax = 0;
}

void galvan_shim_FindClose(GalvanCpuContext *ctx) {
    uint64_t h = ctx->rcx;
    if (h >= FIND_HANDLE_BASE && h < FIND_HANDLE_BASE + MAX_FIND_HANDLES) {
        int slot = (int)(h - FIND_HANDLE_BASE);
        pthread_mutex_lock(&g_find_lock);
        DIR *d = g_finds[slot].dir;
        g_finds[slot].dir = NULL;
        pthread_mutex_unlock(&g_find_lock);
        if (d) closedir(d);
    }
    ctx->rax = 1;
}

void galvan_shim_GetFullPathNameW(GalvanCpuContext *ctx) {
    /* DWORD GetFullPathNameW(LPCWSTR lpFileName, DWORD nBufferLength, LPWSTR lpBuffer, LPWSTR *lpFilePart) */
    char raw[1024], posix[1024], win_out[1024];
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rcx, -1, raw, sizeof(raw));
    uint32_t cap = (uint32_t)ctx->rdx;
    uint16_t *dst = (uint16_t *)(uintptr_t)ctx->r8;
    uint64_t *file_part = (uint64_t *)(uintptr_t)ctx->r9;

    normalize_win_path_buf(raw, posix, sizeof(posix));
    snprintf(win_out, sizeof(win_out), "Z:%s", posix);
    for (char *s = win_out; *s; s++) {
        if (*s == '/') *s = '\\';
    }
    size_t len = strlen(win_out);
    if (!dst || cap == 0 || cap <= len) {
        ctx->rax = (uint64_t)(len + 1);
        return;
    }
    for (size_t i = 0; i <= len; i++) {
        dst[i] = (uint16_t)(unsigned char)win_out[i];
    }
    if (file_part) {
        const char *bs = strrchr(win_out, '\\');
        if (bs && bs[1] != '\0') {
            size_t off = (size_t)((bs + 1) - win_out);
            *file_part = (uint64_t)(uintptr_t)(dst + off);
        } else {
            *file_part = 0;
        }
    }
    set_win_last_error(0);
    ctx->rax = (uint64_t)len;
}

void galvan_shim_SetCurrentDirectoryW(GalvanCpuContext *ctx) {
    char raw[1024];
    galvan_utf16_to_utf8((const uint16_t *)(uintptr_t)ctx->rcx, -1, raw, sizeof(raw));
    ctx->rax = (uint64_t)galvan_os_set_cwd(raw);
}

void galvan_shim_GetDiskFreeSpaceExW(GalvanCpuContext *ctx) {
    uint64_t avail = 32ULL * 1024ULL * 1024ULL * 1024ULL;
    uint64_t total = 64ULL * 1024ULL * 1024ULL * 1024ULL;
    if (ctx->rdx) memcpy((void *)(uintptr_t)ctx->rdx, &avail, 8);
    if (ctx->r8)  memcpy((void *)(uintptr_t)ctx->r8,  &total, 8);
    if (ctx->r9)  memcpy((void *)(uintptr_t)ctx->r9,  &avail, 8);
    ctx->rax = 1;
}

void galvan_shim_GetTempPathW(GalvanCpuContext *ctx) {
    static const char k_tmp[] = "Z:\\storage\\emulated\\0\\galvan\\Saved\\Temp\\";
    uint32_t cap = (uint32_t)ctx->rcx;
    uint16_t *dst = (uint16_t *)(uintptr_t)ctx->rdx;
    size_t len = strlen(k_tmp);
    if (!dst || cap == 0 || cap <= len) { ctx->rax = (uint64_t)(len + 1); return; }
    for (size_t i = 0; i <= len; i++) dst[i] = (uint16_t)(unsigned char)k_tmp[i];
    ctx->rax = (uint64_t)len;
}

void galvan_shim_GetTempPathA(GalvanCpuContext *ctx) {
    static const char k_tmp[] = "Z:\\storage\\emulated\\0\\galvan\\Saved\\Temp\\";
    uint32_t cap = (uint32_t)ctx->rcx;
    char *dst = (char *)(uintptr_t)ctx->rdx;
    size_t len = strlen(k_tmp);
    if (!dst || cap == 0 || cap <= len) { ctx->rax = (uint64_t)(len + 1); return; }
    memcpy(dst, k_tmp, len + 1);
    ctx->rax = (uint64_t)len;
}

/* CriticalSection & SRWLock backed by recursive pthread_mutex (Windows CS is re-entrant!) */
static pthread_mutex_t g_global_cs;
static pthread_once_t  g_global_cs_once = PTHREAD_ONCE_INIT;
static void init_global_cs(void) {
    pthread_mutexattr_t attr;
    pthread_mutexattr_init(&attr);
    pthread_mutexattr_settype(&attr, PTHREAD_MUTEX_RECURSIVE);
    pthread_mutex_init(&g_global_cs, &attr);
    pthread_mutexattr_destroy(&attr);
}
static inline void ensure_global_cs(void) { pthread_once(&g_global_cs_once, init_global_cs); }
void galvan_shim_InitCS(GalvanCpuContext *ctx)   { (void)ctx; ensure_global_cs(); ctx->rax = 1; }
void galvan_shim_EnterCS(GalvanCpuContext *ctx)  { (void)ctx; }
void galvan_shim_LeaveCS(GalvanCpuContext *ctx)  { (void)ctx; }
void galvan_shim_DeleteCS(GalvanCpuContext *ctx) { (void)ctx; }
void galvan_shim_InitSRW(GalvanCpuContext *ctx)  { if (ctx->rcx) *(uint64_t *)(uintptr_t)ctx->rcx = 0; }
void galvan_shim_AcqSRW(GalvanCpuContext *ctx)   { (void)ctx; }
void galvan_shim_RelSRW(GalvanCpuContext *ctx)   { (void)ctx; }

void galvan_shim_GetSystemInfo(GalvanCpuContext *ctx) {
    uint8_t *si = (uint8_t *)(uintptr_t)ctx->rcx;
    if (!si) return;
    memset(si, 0, 48);
    *(uint16_t *)(si + 0)  = 9;     /* PROCESSOR_ARCHITECTURE_AMD64 */
    *(uint32_t *)(si + 4)  = 4096;  /* dwPageSize */
    *(uint32_t *)(si + 32) = 8;     /* dwNumberOfProcessors */
    *(uint32_t *)(si + 40) = 65536; /* dwAllocationGranularity */
}

void galvan_shim_GlobalMemoryStatusEx(GalvanCpuContext *ctx) {
    uint8_t *ms = (uint8_t *)(uintptr_t)ctx->rcx;
    if (!ms) { ctx->rax = 0; return; }
    uint64_t total = 12ULL * 1024ULL * 1024ULL * 1024ULL;
    uint64_t avail = 8ULL * 1024ULL * 1024ULL * 1024ULL;
    *(uint32_t *)(ms + 4)  = 33;
    *(uint64_t *)(ms + 8)  = total;
    *(uint64_t *)(ms + 16) = avail;
    *(uint64_t *)(ms + 24) = total;
    *(uint64_t *)(ms + 32) = avail;
    *(uint64_t *)(ms + 40) = 0x7FFFFFFE0000ULL;
    *(uint64_t *)(ms + 48) = 0x7FFFFFFE0000ULL;
    ctx->rax = 1;
}

void galvan_shim_MultiByteToWideChar(GalvanCpuContext *ctx) {
    const char *src = (const char *)(uintptr_t)ctx->r8;
    int slen = (int)ctx->r9;
    uint16_t *dst = (uint16_t *)(uintptr_t)(*(uint64_t *)(uintptr_t)(ctx->rsp + 40));
    int dcap = (int)(*(uint64_t *)(uintptr_t)(ctx->rsp + 48));
    if (!src) { ctx->rax = 0; return; }
    int n = (slen < 0) ? (int)strlen(src) + 1 : slen;
    if (!dst || dcap == 0) { ctx->rax = (uint64_t)n; return; }
    ctx->rax = (uint64_t)galvan_utf8_to_utf16(src, slen, dst, dcap);
}

void galvan_shim_WideCharToMultiByte(GalvanCpuContext *ctx) {
    const uint16_t *src = (const uint16_t *)(uintptr_t)ctx->r8;
    int slen = (int)ctx->r9;
    char *dst = (char *)(uintptr_t)(*(uint64_t *)(uintptr_t)(ctx->rsp + 40));
    int dcap = (int)(*(uint64_t *)(uintptr_t)(ctx->rsp + 48));
    if (!src) { ctx->rax = 0; return; }
    char tmp[1024];
    int n = galvan_utf16_to_utf8(src, slen, tmp, sizeof(tmp));
    if (!dst || dcap == 0) { ctx->rax = (uint64_t)(n + 1); return; }
    int cpy = (n < dcap) ? n : dcap - 1;
    memcpy(dst, tmp, (size_t)cpy);
    dst[cpy] = '\0';
    ctx->rax = (uint64_t)cpy;
}

/* USER32 Window & Message Loop -> Android SurfaceView */
static const uint64_t MAIN_HWND = 0x00010001ULL;

static volatile uint8_t  g_vk_key_state[256];
static volatile int32_t  g_cursor_x = 678;
static volatile int32_t  g_cursor_y = 305;
static volatile uint64_t g_ue5_wndproc = 0;

void galvan_input_set_key(int vk, int down) {
    if (vk >= 0 && vk < 256) g_vk_key_state[vk] = down ? 1u : 0u;
}
int galvan_input_get_key(int vk) {
    return (vk >= 0 && vk < 256) ? (int)g_vk_key_state[vk] : 0;
}
void galvan_input_set_cursor(int x, int y) {
    g_cursor_x = x;
    g_cursor_y = y;
}
void galvan_input_get_cursor(int *out_x, int *out_y) {
    if (out_x) *out_x = g_cursor_x;
    if (out_y) *out_y = g_cursor_y;
}
void galvan_input_set_wndproc(uint64_t proc) {
    if (proc >= 0x10000ULL && !(proc >= 0x7FFE0000ULL && proc < 0x80000000ULL)) {
        if (g_ue5_wndproc != proc) {
            g_ue5_wndproc = proc;
            galvan_jit_trace_printf("[INPUT] Captured UE5 WndProc=0x%llx\n", (unsigned long long)proc);
        }
    }
}
uint64_t galvan_input_get_wndproc(void) { return g_ue5_wndproc; }

void galvan_shim_RegisterClassExW(GalvanCpuContext *ctx) {
    if (ctx->rcx >= 0x10000ULL) {
        /* Both WNDCLASSEXW and WNDCLASSW have lpfnWndProc at byte offset +8 on Win64 */
        uint64_t proc = 0;
        memcpy(&proc, (const void *)(uintptr_t)(ctx->rcx + 8ULL), 8);
        galvan_input_set_wndproc(proc);
    }
    ctx->rax = 0xC001ULL;
}
void galvan_shim_CreateWindowExW(GalvanCpuContext *ctx)  { (void)ctx; ctx->rax = MAIN_HWND; }
void galvan_shim_ShowWindow(GalvanCpuContext *ctx)       { (void)ctx; ctx->rax = 1; }
void galvan_shim_GetForegroundWindow(GalvanCpuContext *ctx) { ctx->rax = MAIN_HWND; }
#define GALVAN_MSG_CAP 512u
typedef struct { uint32_t msg; uint64_t wp; uint64_t lp; } GalvanWin32Msg;
static pthread_mutex_t g_msg_lock = PTHREAD_MUTEX_INITIALIZER;
static GalvanWin32Msg  g_msg_q[GALVAN_MSG_CAP];
static uint32_t        g_msg_head = 0, g_msg_tail = 0;

void galvan_input_push_win32_msg(uint32_t msg, uint64_t wparam, uint64_t lparam) {
    pthread_mutex_lock(&g_msg_lock);
    uint32_t next = (g_msg_tail + 1u) & (GALVAN_MSG_CAP - 1u);
    /* v6.5: fold consecutive mouse moves into one; they arrive at 240 Hz and used to push key-ups out */
    if (msg == 0x0200u && g_msg_head != g_msg_tail) {
        uint32_t last = (g_msg_tail - 1u) & (GALVAN_MSG_CAP - 1u);
        if (g_msg_q[last].msg == 0x0200u) {
            g_msg_q[last].wp = wparam; g_msg_q[last].lp = lparam;
            pthread_mutex_unlock(&g_msg_lock);
            return;
        }
    }
    if (next != g_msg_head) {
        g_msg_q[g_msg_tail].msg = msg;
        g_msg_q[g_msg_tail].wp  = wparam;
        g_msg_q[g_msg_tail].lp  = lparam;
        g_msg_tail = next;
    }
    pthread_mutex_unlock(&g_msg_lock);
}

int galvan_input_pop_win32_msg(uint32_t *out_msg, uint64_t *out_wp, uint64_t *out_lp) {
    pthread_mutex_lock(&g_msg_lock);
    if (g_msg_head == g_msg_tail) {
        pthread_mutex_unlock(&g_msg_lock);
        return 0;
    }
    if (out_msg) *out_msg = g_msg_q[g_msg_head].msg;
    if (out_wp)  *out_wp  = g_msg_q[g_msg_head].wp;
    if (out_lp)  *out_lp  = g_msg_q[g_msg_head].lp;
    g_msg_head = (g_msg_head + 1u) & (GALVAN_MSG_CAP - 1u);
    pthread_mutex_unlock(&g_msg_lock);
    return 1;
}

static void galvan_win32_pop_or_peek_msg(GalvanCpuContext *ctx, int force_remove) {
    uint8_t *pMsg = (uint8_t *)(uintptr_t)ctx->rcx;
    uint32_t wRemoveMsg = force_remove ? 1u : 0u;
    if (!force_remove && ctx->rsp >= 0x10000ULL) {
        memcpy(&wRemoveMsg, (const void *)(uintptr_t)(ctx->rsp + 40ULL), 4);
    }
    uint32_t msg = 0; uint64_t wp = 0, lp = 0;
    pthread_mutex_lock(&g_msg_lock);
    if (g_msg_head == g_msg_tail) {
        pthread_mutex_unlock(&g_msg_lock);
        ctx->rax = 0;
        return;
    }
    msg = g_msg_q[g_msg_head].msg;
    wp  = g_msg_q[g_msg_head].wp;
    lp  = g_msg_q[g_msg_head].lp;
    if (force_remove || (wRemoveMsg & 1u)) { /* Always pop for GetMessageW or PM_REMOVE */
        g_msg_head = (g_msg_head + 1u) & (GALVAN_MSG_CAP - 1u);
    }
    pthread_mutex_unlock(&g_msg_lock);
    if (pMsg) {
        /* Win64 MSG struct (48 bytes): hwnd(0), message(8), wParam(16), lParam(24), time(32), pt(36..44) */
        memset(pMsg, 0, 48);
        uint64_t hwnd = MAIN_HWND;
        memcpy(pMsg + 0,  &hwnd, 8);
        memcpy(pMsg + 8,  &msg, 4);
        memcpy(pMsg + 16, &wp, 8);
        memcpy(pMsg + 24, &lp, 8);
        uint32_t t = (uint32_t)(galvan_win_qpc() / 10000ULL);
        memcpy(pMsg + 32, &t, 4);
        int32_t px = (int16_t)(lp & 0xFFFFu);
        int32_t py = (int16_t)((lp >> 16) & 0xFFFFu);
        memcpy(pMsg + 36, &px, 4);
        memcpy(pMsg + 40, &py, 4);
    }
    ctx->rax = 1;
}
void galvan_shim_PeekMessageW(GalvanCpuContext *ctx)     { galvan_win32_pop_or_peek_msg(ctx, 0); }
void galvan_shim_GetMessageW(GalvanCpuContext *ctx)      { galvan_win32_pop_or_peek_msg(ctx, 1); }
void galvan_shim_TranslateMessage(GalvanCpuContext *ctx) { (void)ctx; ctx->rax = 1; }
void galvan_shim_DispatchMessageW(GalvanCpuContext *ctx) {
    uint64_t wndproc = g_ue5_wndproc;
    const uint8_t *pMsg = (const uint8_t *)(uintptr_t)ctx->rcx;
    if (wndproc && pMsg && ctx->rcx >= 0x10000ULL) {
        uint64_t hwnd = MAIN_HWND;
        uint32_t msg = 0;
        uint64_t wp = 0, lp = 0;
        memcpy(&hwnd, pMsg + 0, 8);
        memcpy(&msg,  pMsg + 8, 4);
        memcpy(&wp,   pMsg + 16, 8);
        memcpy(&lp,   pMsg + 24, 8);
        if (hwnd == 0) hwnd = MAIN_HWND;
        static uint32_t g_disp_logs = 0;
        if (g_disp_logs < 20) {
            g_disp_logs++;
            galvan_jit_trace_printf("[INPUT-DISP #%u] WndProc(0x%llx) msg=0x%x wp=0x%llx lp=0x%llx\n",
                g_disp_logs, (unsigned long long)wndproc, msg, (unsigned long long)wp, (unsigned long long)lp);
        }
        /* Tail-call UE5's real WndProc(hwnd, msg, wParam, lParam) directly inside Unicorn2! */
        ctx->rcx = hwnd;
        ctx->rdx = (uint64_t)msg;
        ctx->r8  = wp;
        ctx->r9  = lp;
        ctx->tail_call_rip = wndproc;
        ctx->rax = 0;
        return;
    }
    ctx->rax = 0;
}
void galvan_shim_DefWindowProcW(GalvanCpuContext *ctx)   { (void)ctx; ctx->rax = 0; }

void galvan_shim_GetClientRect(GalvanCpuContext *ctx) {
    int32_t *r = (int32_t *)(uintptr_t)ctx->rdx;
    int w, h;
    galvan_client_dims(&w, &h);
    if (r) { r[0] = 0; r[1] = 0; r[2] = w; r[3] = h; }
    ctx->rax = 1;
}

void galvan_shim_GetWindowRect(GalvanCpuContext *ctx) {
    int32_t *r = (int32_t *)(uintptr_t)ctx->rdx;
    int w, h, x, y;
    galvan_client_dims(&w, &h);
    galvan_window_origin(&x, &y);
    if (r) { r[0] = x; r[1] = y; r[2] = x + w; r[3] = y + h; }
    ctx->rax = 1;
}

void galvan_shim_GetSystemMetrics(GalvanCpuContext *ctx) {
    int w = 1280, h = 720;
    galvan_vulkan_get_surface_dims(&w, &h);
    if (w <= 0) w = 1280;
    if (h <= 0) h = 720;
    switch ((int)ctx->rcx) {
        case 0: ctx->rax = (uint64_t)w; break; /* SM_CXSCREEN */
        case 1: ctx->rax = (uint64_t)h; break; /* SM_CYSCREEN */
        default: ctx->rax = 0; break;
    }
}

/* v6.5: relative camera look. Moves the cursor from wherever the game last put it and,
 * once the game has registered raw mouse input, also delivers WM_INPUT. */
static volatile int g_raw_mouse = 0;
void galvan_input_set_raw_registered(int on) { g_raw_mouse = on; }
int  galvan_input_raw_registered(void) { return g_raw_mouse; }
void galvan_input_look(int dx, int dy, int max_w, int max_h) {
    int x = g_cursor_x + dx, y = g_cursor_y + dy;
    if (x < 1 || x >= max_w - 1) x = max_w / 2;
    if (y < 1 || y >= max_h - 1) y = max_h / 2;
    g_cursor_x = x; g_cursor_y = y;
    if (g_raw_mouse) {
        uint64_t lp = (uint64_t)(uint16_t)(int16_t)dx | ((uint64_t)(uint16_t)(int16_t)dy << 16)
                    | (1ULL << 63); /* marks a handle made by us */
        galvan_input_push_win32_msg(0x00FFu, 0ULL, lp); /* WM_INPUT */
    } else {
        uint64_t lp = (uint64_t)(uint16_t)x | ((uint64_t)(uint16_t)y << 16);
        galvan_input_push_win32_msg(0x0200u, 0ULL, lp);
    }
}

void galvan_shim_GetAsyncKeyState(GalvanCpuContext *ctx) {
    int vk = (int)(ctx->rcx & 0xFFu);
    uint16_t down = galvan_input_get_key(vk) ? 0x8001u : 0u;
    if (!down && galvan_input_get_mode() == GALVAN_INPUT_HYBRID) {
        GalvanGamepadState st;
        galvan_input_get_state(&st);
        if ((vk == 0x20 || vk == 0x0D) && (st.buttons & 0x1000)) down = 0x8001u;
        if (vk == 0x1B && (st.buttons & 0x2000)) down = 0x8001u;
        if (vk == 0x26 && (st.buttons & 0x0001)) down = 0x8001u;
        if (vk == 0x28 && (st.buttons & 0x0002)) down = 0x8001u;
        if (vk == 0x25 && (st.buttons & 0x0004)) down = 0x8001u;
        if (vk == 0x27 && (st.buttons & 0x0008)) down = 0x8001u;
    }
    ctx->rax = (uint64_t)down;
}
void galvan_shim_GetKeyState(GalvanCpuContext *ctx) {
    galvan_shim_GetAsyncKeyState(ctx);
}
void galvan_shim_GetCursorPos(GalvanCpuContext *ctx) {
    int32_t *pt = (int32_t *)(uintptr_t)ctx->rcx;
    if (pt && ctx->rcx >= 0x10000ULL) {
        int x = 0, y = 0;
        galvan_input_get_cursor(&x, &y);      /* client coordinates */
        int ox, oy;
        galvan_window_origin(&ox, &oy);
        pt[0] = x + ox;                       /* GetCursorPos is in screen coordinates */
        pt[1] = y + oy;
        ctx->rax = 1;
        return;
    }
    ctx->rax = 0;
}
void galvan_shim_SetCursorPos(GalvanCpuContext *ctx) {
    int ox, oy;
    galvan_window_origin(&ox, &oy);
    galvan_input_set_cursor((int)(int32_t)ctx->rcx - ox, (int)(int32_t)ctx->rdx - oy);
    ctx->rax = 1;
}
static void shift_point(GalvanCpuContext *ctx, int sign) {
    int32_t *pt = (int32_t *)(uintptr_t)ctx->rdx;
    if (pt && ctx->rdx >= 0x10000ULL) {
        int ox, oy;
        galvan_window_origin(&ox, &oy);
        pt[0] += sign * ox;
        pt[1] += sign * oy;
    }
    ctx->rax = 1;
}
void galvan_shim_ScreenToClient(GalvanCpuContext *ctx) { shift_point(ctx, -1); }
void galvan_shim_ClientToScreen(GalvanCpuContext *ctx) { shift_point(ctx, 1); }
static uint64_t g_capture_hwnd = 0;
void galvan_shim_WindowFromPoint(GalvanCpuContext *ctx) { (void)ctx; ctx->rax = MAIN_HWND; }
void galvan_shim_SetCapture(GalvanCpuContext *ctx) {
    uint64_t prev = g_capture_hwnd;
    g_capture_hwnd = ctx->rcx ? ctx->rcx : MAIN_HWND;
    ctx->rax = prev;
}
void galvan_shim_GetCapture(GalvanCpuContext *ctx) { ctx->rax = g_capture_hwnd; }
void galvan_shim_ReleaseCapture(GalvanCpuContext *ctx) { g_capture_hwnd = 0; ctx->rax = 1; }
