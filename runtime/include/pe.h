#ifndef GALVAN_PE_H
#define GALVAN_PE_H

#include <stdint.h>
#include <stddef.h>

typedef struct {
    char     name[9];
    uint32_t virtual_address;
    uint32_t virtual_size;
    uint32_t raw_offset;
    uint32_t raw_size;
    uint32_t characteristics;
} GalvanPeSection;

typedef struct {
    uint32_t begin_rva;
    uint32_t end_rva;
    uint32_t unwind_rva;
} GalvanRuntimeFunction;

typedef struct {
    uint64_t image_base;
    uint32_t size_of_image;
    uint32_t size_of_headers;
    uint32_t entry_rva;
    uint32_t import_rva;
    uint32_t reloc_rva;
    uint32_t reloc_size;
    uint32_t tls_dir_rva;
    uint32_t tls_dir_size;
    uint64_t tls_start_va;
    uint64_t tls_end_va;
    uint64_t tls_index_va;
    uint32_t tls_zero_fill;
    uint32_t tls_block_size;
    uint32_t num_sections;
    uint32_t num_pdata_funcs;
    uint32_t num_import_dlls;
    uint32_t num_import_thunks;
    uint32_t relocs_applied;
    uint32_t iat_patched;
    uint8_t *mapped_base;
    GalvanPeSection *sections;
    GalvanRuntimeFunction *pdata;
} GalvanPeImage;

int  galvan_pe_inspect(const char *path, GalvanPeImage *out_img);
int  galvan_pe_load(const char *path, GalvanPeImage *out_img);
int  galvan_pe_apply_relocs(GalvanPeImage *img, int64_t delta);
int  galvan_pe_patch_iat(GalvanPeImage *img, uint64_t thunk_base);
void galvan_pe_free(GalvanPeImage *img);

#endif
