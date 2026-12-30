#include "pe.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>

static uint16_t rd16(const uint8_t *p) { return (uint16_t)p[0] | ((uint16_t)p[1] << 8); }
static uint32_t rd32(const uint8_t *p) {
    return (uint32_t)p[0] | ((uint32_t)p[1] << 8) | ((uint32_t)p[2] << 16) | ((uint32_t)p[3] << 24);
}
static uint64_t rd64(const uint8_t *p) {
    return (uint64_t)rd32(p) | ((uint64_t)rd32(p + 4) << 32);
}
static void wr32(uint8_t *p, uint32_t v) {
    p[0] = (uint8_t)(v & 0xFFu);
    p[1] = (uint8_t)((v >> 8) & 0xFFu);
    p[2] = (uint8_t)((v >> 16) & 0xFFu);
    p[3] = (uint8_t)((v >> 24) & 0xFFu);
}
static void wr64(uint8_t *p, uint64_t v) {
    wr32(p, (uint32_t)(v & 0xFFFFFFFFULL));
    wr32(p + 4, (uint32_t)(v >> 32));
}

static uint32_t rva_to_off(const GalvanPeImage *img, uint32_t rva) {
    for (uint32_t i = 0; i < img->num_sections; i++) {
        uint32_t va = img->sections[i].virtual_address;
        uint32_t sz = img->sections[i].virtual_size ? img->sections[i].virtual_size : img->sections[i].raw_size;
        if (rva >= va && rva < va + sz) {
            return img->sections[i].raw_offset + (rva - va);
        }
    }
    return 0;
}

static int parse_pe_file(const char *path, GalvanPeImage *out_img, int map_memory) {
    memset(out_img, 0, sizeof(*out_img));
    FILE *fp = fopen(path, "rb");
    if (!fp) return -1;

    uint8_t dos[64];
    if (fread(dos, 1, sizeof(dos), fp) != sizeof(dos) || rd16(dos) != 0x5A4D) {
        fclose(fp);
        return -2;
    }
    uint32_t pe_off = rd32(dos + 0x3C);
    if (fseek(fp, (long)pe_off, SEEK_SET) != 0) { fclose(fp); return -3; }

    uint8_t pe_hdr[24 + 240];
    if (fread(pe_hdr, 1, 24, fp) != 24 || memcmp(pe_hdr, "PE\0\0", 4) != 0) {
        fclose(fp);
        return -4;
    }
    uint16_t machine = rd16(pe_hdr + 4);
    uint16_t num_sec = rd16(pe_hdr + 6);
    uint16_t opt_sz  = rd16(pe_hdr + 20);
    if (machine != 0x8664 || opt_sz < 112 || opt_sz > 240) {
        fclose(fp);
        return -5;
    }
    if (fread(pe_hdr + 24, 1, opt_sz, fp) != opt_sz) { fclose(fp); return -6; }

    const uint8_t *opt = pe_hdr + 24;
    if (rd16(opt) != 0x20B) { fclose(fp); return -7; } // PE32+

    out_img->entry_rva       = rd32(opt + 16);
    out_img->image_base      = rd64(opt + 24);
    out_img->size_of_image   = rd32(opt + 56);
    out_img->size_of_headers = rd32(opt + 60);
    out_img->num_sections    = num_sec;

    uint32_t num_dirs   = rd32(opt + 108);
    uint32_t import_rva = (num_dirs > 1) ? rd32(opt + 112 + 1 * 8) : 0;
    uint32_t pdata_rva  = (num_dirs > 3) ? rd32(opt + 112 + 3 * 8) : 0;
    uint32_t pdata_size = (num_dirs > 3) ? rd32(opt + 112 + 3 * 8 + 4) : 0;
    uint32_t reloc_rva  = (num_dirs > 5) ? rd32(opt + 112 + 5 * 8) : 0;
    uint32_t reloc_size = (num_dirs > 5) ? rd32(opt + 112 + 5 * 8 + 4) : 0;
    uint32_t tls_rva    = (num_dirs > 9) ? rd32(opt + 112 + 9 * 8) : 0;
    uint32_t tls_size   = (num_dirs > 9) ? rd32(opt + 112 + 9 * 8 + 4) : 0;

    out_img->import_rva = import_rva;
    out_img->reloc_rva  = reloc_rva;
    out_img->reloc_size = reloc_size;
    out_img->tls_dir_rva  = tls_rva;
    out_img->tls_dir_size = tls_size;

    out_img->sections = (GalvanPeSection *)calloc(num_sec, sizeof(GalvanPeSection));
    if (!out_img->sections) { fclose(fp); return -8; }

    for (uint16_t i = 0; i < num_sec; i++) {
        uint8_t sh[40];
        if (fread(sh, 1, 40, fp) != 40) { fclose(fp); galvan_pe_free(out_img); return -9; }
        memcpy(out_img->sections[i].name, sh, 8);
        out_img->sections[i].name[8] = '\0';
        out_img->sections[i].virtual_size    = rd32(sh + 8);
        out_img->sections[i].virtual_address = rd32(sh + 12);
        out_img->sections[i].raw_size        = rd32(sh + 16);
        out_img->sections[i].raw_offset      = rd32(sh + 20);
        out_img->sections[i].characteristics = rd32(sh + 36);
    }

    // Parse .pdata RUNTIME_FUNCTION table (12 bytes per entry)
    if (pdata_rva && pdata_size >= 12) {
        uint32_t off = rva_to_off(out_img, pdata_rva);
        uint32_t cnt = pdata_size / 12;
        out_img->num_pdata_funcs = cnt;
        if (off && map_memory) {
            out_img->pdata = (GalvanRuntimeFunction *)calloc(cnt, sizeof(GalvanRuntimeFunction));
            if (out_img->pdata && fseek(fp, (long)off, SEEK_SET) == 0) {
                for (uint32_t i = 0; i < cnt; i++) {
                    uint8_t ent[12];
                    if (fread(ent, 1, 12, fp) != 12) break;
                    out_img->pdata[i].begin_rva  = rd32(ent);
                    out_img->pdata[i].end_rva    = rd32(ent + 4);
                    out_img->pdata[i].unwind_rva = rd32(ent + 8);
                }
            }
        }
    }

    // Count imported DLLs
    if (import_rva) {
        uint32_t off = rva_to_off(out_img, import_rva);
        if (off && fseek(fp, (long)off, SEEK_SET) == 0) {
            uint8_t desc[20];
            while (fread(desc, 1, 20, fp) == 20) {
                uint32_t name_rva = rd32(desc + 12);
                uint32_t ft_rva   = rd32(desc + 16);
                if (name_rva == 0 && ft_rva == 0) break;
                out_img->num_import_dlls++;
            }
        }
    }

    if (map_memory && out_img->size_of_image > 0) {
        size_t map_sz = ((size_t)out_img->size_of_image + 0xFFFu) & ~0xFFFu;
        void *mem = mmap(NULL, map_sz, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
        if (mem == MAP_FAILED) { fclose(fp); galvan_pe_free(out_img); return -10; }
        out_img->mapped_base = (uint8_t *)mem;

        // Copy DOS/PE headers (needed by MSVC CRT _ValidateImageBase / __security_init_cookie)
        uint32_t hdr_sz = out_img->size_of_headers;
        if (hdr_sz > 0 && hdr_sz <= out_img->size_of_image) {
            if (fseek(fp, 0, SEEK_SET) == 0) {
                (void)fread(out_img->mapped_base, 1, hdr_sz, fp);
            }
        }

        for (uint32_t i = 0; i < out_img->num_sections; i++) {
            uint32_t va  = out_img->sections[i].virtual_address;
            uint32_t rsz = out_img->sections[i].raw_size;
            if (rsz == 0 || va >= out_img->size_of_image) continue;
            if (va + rsz > out_img->size_of_image) rsz = out_img->size_of_image - va;
            if (fseek(fp, (long)out_img->sections[i].raw_offset, SEEK_SET) == 0) {
                (void)fread(out_img->mapped_base + va, 1, rsz, fp);
            }
        }
    }

    // Parse PE32+ TLS Directory (DataDirectory[9], 40 bytes)
    if (map_memory && out_img->mapped_base && out_img->tls_dir_rva &&
        out_img->tls_dir_rva + 40 <= out_img->size_of_image) {
        const uint8_t *td = out_img->mapped_base + out_img->tls_dir_rva;
        out_img->tls_start_va  = rd64(td + 0);
        out_img->tls_end_va    = rd64(td + 8);
        out_img->tls_index_va  = rd64(td + 16);
        out_img->tls_zero_fill = rd32(td + 32);
        uint64_t raw_sz = (out_img->tls_end_va > out_img->tls_start_va)
                        ? (out_img->tls_end_va - out_img->tls_start_va) : 0ULL;
        uint64_t total  = raw_sz + (uint64_t)out_img->tls_zero_fill;
        out_img->tls_block_size = (total > 0x10000ULL) ? (uint32_t)total : 0x10000u;
    }

    fclose(fp);
    return 0;
}

int galvan_pe_apply_relocs(GalvanPeImage *img, int64_t delta) {
    if (!img || !img->mapped_base) return -1;
    img->relocs_applied = 0;
    if (delta == 0 || img->reloc_rva == 0 || img->reloc_size < 8) return 0;
    if (img->reloc_rva >= img->size_of_image) return -2;

    uint32_t end_rva = img->reloc_rva + img->reloc_size;
    if (end_rva > img->size_of_image) end_rva = img->size_of_image;

    uint32_t cur = img->reloc_rva;
    while (cur + 8 <= end_rva) {
        uint32_t page_rva   = rd32(img->mapped_base + cur);
        uint32_t block_size = rd32(img->mapped_base + cur + 4);
        if (block_size < 8 || cur + block_size > end_rva) break;

        uint32_t num_entries = (block_size - 8) / 2;
        const uint8_t *entries = img->mapped_base + cur + 8;
        for (uint32_t i = 0; i < num_entries; i++) {
            uint16_t ent  = rd16(entries + i * 2);
            uint16_t type = (uint16_t)(ent >> 12);
            uint16_t off  = (uint16_t)(ent & 0x0FFFu);
            uint32_t target_rva = page_rva + off;

            if (type == 0) {
                // IMAGE_REL_BASED_ABSOLUTE (padding)
                continue;
            } else if (type == 10) {
                // IMAGE_REL_BASED_DIR64
                if (target_rva + 8 <= img->size_of_image) {
                    uint64_t v = rd64(img->mapped_base + target_rva);
                    v = (uint64_t)((int64_t)v + delta);
                    wr64(img->mapped_base + target_rva, v);
                    img->relocs_applied++;
                }
            } else if (type == 3) {
                // IMAGE_REL_BASED_HIGHLOW
                if (target_rva + 4 <= img->size_of_image) {
                    uint32_t v = rd32(img->mapped_base + target_rva);
                    v = (uint32_t)((int64_t)v + delta);
                    wr32(img->mapped_base + target_rva, v);
                    img->relocs_applied++;
                }
            }
        }
        cur += block_size;
    }
    return 0;
}

int galvan_pe_patch_iat(GalvanPeImage *img, uint64_t thunk_base) {
    if (!img || !img->mapped_base) return -1;
    img->iat_patched = 0;
    if (img->import_rva == 0 || img->import_rva + 20 > img->size_of_image) return 0;

    uint32_t cur = img->import_rva;
    uint32_t idx = 0;
    while (cur + 20 <= img->size_of_image) {
        const uint8_t *desc = img->mapped_base + cur;
        uint32_t oft_rva  = rd32(desc + 0);
        uint32_t name_rva = rd32(desc + 12);
        uint32_t ft_rva   = rd32(desc + 16);
        if (name_rva == 0 && ft_rva == 0) break;

        uint32_t lookup_rva = oft_rva ? oft_rva : ft_rva;
        uint32_t slot_off = 0;
        while (lookup_rva + slot_off + 8 <= img->size_of_image &&
               ft_rva + slot_off + 8 <= img->size_of_image) {
            uint64_t entry = rd64(img->mapped_base + lookup_rva + slot_off);
            if (entry == 0) break;
            uint64_t synth_addr = thunk_base + (uint64_t)idx * 8ULL;
            switch (idx * 8u) {          /* offsets match galvan_imports_generated.c */
                /* v6.8: zero-VM-exit native x86-64 fast stubs (eliminates ~75-80% of all VM exits!) */
                case 0x938u: synth_addr = thunk_base + 0x3220ULL; break; /* GetCurrentThreadId */
                case 0x948u: synth_addr = thunk_base + 0x3240ULL; break; /* TlsGetValue */
                case 0x950u: synth_addr = thunk_base + 0x3260ULL; break; /* TlsSetValue */
                case 0x1ad8u: synth_addr = thunk_base + 0x3280ULL; break; /* _finite */
                case 0x1920u: synth_addr = thunk_base + 0x32C0ULL; break; /* memcpy */
                case 0x1910u: synth_addr = thunk_base + 0x3300ULL; break; /* memset */
                case 0x1918u: synth_addr = thunk_base + 0x3360ULL; break; /* memmove */
                case 0x1878u: synth_addr = thunk_base + 0x33C0ULL; break; /* memcmp */
                case 0x1c80u: synth_addr = thunk_base + 0x3420ULL; break; /* wcsncmp */
                case 0x1cd8u: synth_addr = thunk_base + 0x3480ULL; break; /* wcsncpy */
                case 0x1b98u: synth_addr = thunk_base + 0x34D0ULL; break; /* sqrtf (SSE) */
                case 0x1ba8u: synth_addr = thunk_base + 0x34E0ULL; break; /* floorf (SSE4.1) */
                case 0x1bb0u: synth_addr = thunk_base + 0x34F0ULL; break; /* ceilf (SSE4.1) */
                case 0x1b30u: synth_addr = thunk_base + 0x3510ULL; break; /* _isnan (SSE2) */
                case 0x1c40u: synth_addr = thunk_base + 0x3520ULL; break; /* iswspace */
                case 0x1d28u: synth_addr = thunk_base + 0x3540ULL; break; /* iswxdigit */
                case 0x1aa8u: synth_addr = thunk_base + 0x3560ULL; break; /* truncf (SSE4.1) */
                case 0x1c48u: synth_addr = thunk_base + 0x3570ULL; break; /* iswdigit */
                default: break;
            }
            wr64(img->mapped_base + ft_rva + slot_off, synth_addr);
            idx++;
            slot_off += 8;
        }
        cur += 20;
    }
    img->iat_patched = idx;
    img->num_import_thunks = idx;
    return 0;
}

int galvan_pe_inspect(const char *path, GalvanPeImage *out_img) {
    return parse_pe_file(path, out_img, 0);
}

int galvan_pe_load(const char *path, GalvanPeImage *out_img) {
    return parse_pe_file(path, out_img, 1);
}

void galvan_pe_free(GalvanPeImage *img) {
    if (!img) return;
    if (img->mapped_base && img->size_of_image) {
        munmap(img->mapped_base, img->size_of_image);
    }
    free(img->sections);
    free(img->pdata);
    memset(img, 0, sizeof(*img));
}
