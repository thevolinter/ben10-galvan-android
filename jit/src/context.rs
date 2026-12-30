//! FFI-compatible CPU context and JIT stats matching `runtime/include/cranelift_bridge.h`.

pub const GALVAN_CL_EXIT_NORMAL: u32 = 0;
pub const GALVAN_CL_EXIT_IAT_THUNK: u32 = 1;
pub const GALVAN_CL_EXIT_FALLBACK_STEP: u32 = 2;

pub const GALVAN_VK_THUNK_BASE: u64 = 0x7FFE_4000;
pub const GALVAN_VK_THUNK_SIZE: u64 = 0x1000;
pub const GALVAN_JIT_SENTINEL_RET: u64 = 0x7FFF_F000;

/// Must match `GalvanCraneliftContext` in `runtime/include/cranelift_bridge.h` byte-for-byte.
#[repr(C)]
#[derive(Debug, Clone, Copy)]
pub struct GalvanCraneliftContext {
    pub rax: u64,
    pub rbx: u64,
    pub rcx: u64,
    pub rdx: u64,
    pub rsi: u64,
    pub rdi: u64,
    pub rbp: u64,
    pub rsp: u64,
    pub r8: u64,
    pub r9: u64,
    pub r10: u64,
    pub r11: u64,
    pub r12: u64,
    pub r13: u64,
    pub r14: u64,
    pub r15: u64,
    pub rip: u64,
    pub rflags: u64,
    pub xmm: [[u64; 2]; 16],
    pub exit_code: u32,
    pub _pad: u32,
    pub image_base: u64,
    pub gs_base: u64,
}

#[repr(C)]
#[derive(Debug, Clone, Copy, Default)]
pub struct GalvanCraneliftStats {
    pub blocks_compiled: u64,
    pub blocks_cached_loaded: u64,
    pub blocks_executed: u64,
    pub fallback_steps: u64,
    pub arena_used_bytes: u64,
    pub top_fb_mnemonic: u32,
    pub top_fb_count: u32,
}

// Byte offsets into GalvanCraneliftContext (used by Cranelift IR loads/stores).
pub const OFF_RAX: i32 = 0x00;
pub const OFF_RBX: i32 = 0x08;
pub const OFF_RCX: i32 = 0x10;
pub const OFF_RDX: i32 = 0x18;
pub const OFF_RSI: i32 = 0x20;
pub const OFF_RDI: i32 = 0x28;
pub const OFF_RBP: i32 = 0x30;
pub const OFF_RSP: i32 = 0x38;
pub const OFF_R8: i32 = 0x40;
pub const OFF_R9: i32 = 0x48;
pub const OFF_R10: i32 = 0x50;
pub const OFF_R11: i32 = 0x58;
pub const OFF_R12: i32 = 0x60;
pub const OFF_R13: i32 = 0x68;
pub const OFF_R14: i32 = 0x70;
pub const OFF_R15: i32 = 0x78;
pub const OFF_RIP: i32 = 0x80;
pub const OFF_RFLAGS: i32 = 0x88;
pub const OFF_XMM0: i32 = 0x90;
pub const OFF_EXIT_CODE: i32 = 0x190;
pub const OFF_IMAGE_BASE: i32 = 0x198;
pub const OFF_GS_BASE: i32 = 0x1A0;

// Compile-time layout assertions to guarantee C ABI match.
const _: () = {
    assert!(core::mem::offset_of!(GalvanCraneliftContext, rip) == OFF_RIP as usize);
    assert!(core::mem::offset_of!(GalvanCraneliftContext, rflags) == OFF_RFLAGS as usize);
    assert!(core::mem::offset_of!(GalvanCraneliftContext, xmm) == OFF_XMM0 as usize);
    assert!(core::mem::offset_of!(GalvanCraneliftContext, exit_code) == OFF_EXIT_CODE as usize);
    assert!(core::mem::offset_of!(GalvanCraneliftContext, image_base) == OFF_IMAGE_BASE as usize);
    assert!(core::mem::offset_of!(GalvanCraneliftContext, gs_base) == OFF_GS_BASE as usize);
};
