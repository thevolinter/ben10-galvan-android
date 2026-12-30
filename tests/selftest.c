#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "cpu.h"
#include "galvan_profile.h"
#include "pe.h"
#include "teb.h"
#include "dispatch.h"
#include "x64_exec.h"
#include "win64_shims.h"

extern size_t galvan_register_all_1057_imports(uint64_t thunk_base);

int main(void) {
    galvan_teb_init();
    assert(galvan_dispatch_init(4096) == 0);
    size_t n = galvan_register_all_1057_imports(0x7FFE0000ULL);
    assert(n == 1057u);
    assert(galvan_dispatch_count() == 1057u);

    // 1. Direct IAT dispatch check
    GalvanCpuContext ctx;
    memset(&ctx, 0, sizeof(ctx));
    assert(galvan_dispatch_call(&ctx, 0x7FFE0000ULL) == 0);
    assert(ctx.rax == 0x80004005ULL);

    // 2. PE32+ DIR64 relocation test
    uint8_t fake_img[0x2000];
    memset(fake_img, 0, sizeof(fake_img));
    uint64_t orig_ptr = 0x140001234ULL;
    memcpy(fake_img + 0x1008, &orig_ptr, 8);
    uint32_t page_rva = 0x1000u, blk_sz = 12u;
    uint16_t ent0 = (uint16_t)((10u << 12) | 8u), ent1 = 0u;
    memcpy(fake_img + 0x1800, &page_rva, 4);
    memcpy(fake_img + 0x1804, &blk_sz, 4);
    memcpy(fake_img + 0x1808, &ent0, 2);
    memcpy(fake_img + 0x180A, &ent1, 2);

    GalvanPeImage pe;
    memset(&pe, 0, sizeof(pe));
    pe.mapped_base = fake_img;
    pe.size_of_image = sizeof(fake_img);
    pe.reloc_rva = 0x1800;
    pe.reloc_size = 12;
    assert(galvan_pe_apply_relocs(&pe, 0x10000LL) == 0);
    assert(pe.relocs_applied == 1u);
    uint64_t patched_ptr = 0;
    memcpy(&patched_ptr, fake_img + 0x1008, 8);
    assert(patched_ptr == 0x140011234ULL);

    // 3. x86-64 execution test: gs:[0x30] TEB, IAT call, AND EAX imm32 (0x25 F0 3F FF 0F)
    uint8_t code[64];
    memset(code, 0x90, sizeof(code));
    size_t pos = 0;
    code[pos++] = 0x48; code[pos++] = 0x83; code[pos++] = 0xEC; code[pos++] = 0x28; // sub rsp, 0x28
    code[pos++] = 0x65; code[pos++] = 0x48; code[pos++] = 0x8B; code[pos++] = 0x04;
    code[pos++] = 0x25; code[pos++] = 0x30; code[pos++] = 0x00; code[pos++] = 0x00; code[pos++] = 0x00; // mov rax, gs:[0x30]
    code[pos++] = 0x48; code[pos++] = 0x85; code[pos++] = 0xC0; // test rax, rax
    code[pos++] = 0x74; code[pos++] = 0x10; // jz fail
    size_t call_end = pos + 6;
    int32_t disp = (int32_t)(48 - (int)call_end);
    code[pos++] = 0xFF; code[pos++] = 0x15;
    memcpy(code + pos, &disp, 4); pos += 4;
    // Exact instruction hit in Galvan v0.6 trace: AND EAX, 0x0FFF3FF0
    code[pos++] = 0x25; code[pos++] = 0xF0; code[pos++] = 0x3F; code[pos++] = 0xFF; code[pos++] = 0x0F;
    code[pos++] = 0x48; code[pos++] = 0x83; code[pos++] = 0xC4; code[pos++] = 0x28;
    code[pos++] = 0xC3;
    // fail:
    code[pos++] = 0x31; code[pos++] = 0xC0;
    code[pos++] = 0x48; code[pos++] = 0x83; code[pos++] = 0xC4; code[pos++] = 0x28;
    code[pos++] = 0xC3;
    uint64_t iat_slot = 0x7FFE0000ULL;
    memcpy(code + 48, &iat_slot, 8);

    GalvanX64ExecState st;
    assert(galvan_x64_init_raw(&st, (uint64_t)(uintptr_t)code, 0x7FFE0000ULL, 1057u, NULL) == 0);
    int hr = galvan_x64_run(&st, 1000);
    assert(hr == X64_HALT_RETURNED);
    assert(st.iat_call_count == 1u);
    assert(st.ctx.rax == (0x80004005ULL & 0x0FFF3FF0ULL));
    galvan_x64_shutdown(&st);

    galvan_dispatch_shutdown();
    GalvanX64ExecState tls_st;
    uint8_t tls_code[] = {
        0x65, 0x48, 0x8B, 0x04, 0x25, 0x58, 0x00, 0x00, 0x00, // mov rax, gs:[0x58]
        0x48, 0x8B, 0x10,                                     // mov rdx, [rax]
        0x41, 0xB8, 0xD4, 0x12, 0x00, 0x00,                   // mov r8d, 0x12d4
        0x42, 0x80, 0x3C, 0x02, 0x01,                         // cmp byte ptr [rdx+r8], 1
        0x42, 0xC6, 0x04, 0x02, 0x01,                         // mov byte ptr [rdx+r8], 1
        0xC3                                                  // ret
    };
    assert(galvan_x64_init_raw(&tls_st, (uint64_t)(uintptr_t)tls_code, 0x7FFE0000ULL, 1057u, NULL) == 0);
    assert(galvan_x64_run(&tls_st, 100) == X64_HALT_RETURNED);
    assert(tls_st.static_tls_mem[0x12d4] == 1);
    galvan_x64_shutdown(&tls_st);
    printf("galvan_selftest v1.0: ALL PASS (1057/1057 imports, DIR64 relocs, 0x25 AND EAX imm32, x86-64 exec)\n");
    return 0;
}
