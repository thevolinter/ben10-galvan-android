//! Executable ARM64 JIT code arena with proper instruction cache maintenance.

use std::ptr;

/// 64 MB executable code arena for compiled ARM64 basic blocks.
pub const ARENA_CAPACITY: usize = 256 * 1024 * 1024;

pub struct CodeArena {
    base: *mut u8,
    capacity: usize,
    used: usize,
}

unsafe impl Send for CodeArena {}
unsafe impl Sync for CodeArena {}

impl CodeArena {
    pub fn new(capacity: usize) -> Result<Self, String> {
        let ptr = unsafe {
            libc::mmap(
                ptr::null_mut(),
                capacity,
                libc::PROT_READ | libc::PROT_WRITE | libc::PROT_EXEC,
                libc::MAP_PRIVATE | libc::MAP_ANONYMOUS,
                -1,
                0,
            )
        };
        if ptr == libc::MAP_FAILED || ptr.is_null() {
            return Err("mmap(RWX) failed for ARM64 JIT code arena".to_string());
        }
        Ok(Self {
            base: ptr as *mut u8,
            capacity,
            used: 0,
        })
    }

    pub fn used(&self) -> usize {
        self.used
    }

    /// Emit compiled ARM64 machine code (16-byte aligned) and flush ARM64 icache.
    pub fn emit(&mut self, code: &[u8]) -> Option<*const u8> {
        let aligned = (self.used + 15) & !15;
        let end = aligned.checked_add(code.len())?;
        if end > self.capacity {
            return None;
        }
        unsafe {
            let dst = self.base.add(aligned);
            ptr::copy_nonoverlapping(code.as_ptr(), dst, code.len());
            flush_icache(dst, code.len());
            self.used = end;
            Some(dst as *const u8)
        }
    }
}

impl Drop for CodeArena {
    fn drop(&mut self) {
        if !self.base.is_null() {
            unsafe {
                libc::munmap(self.base as *mut libc::c_void, self.capacity);
            }
            self.base = ptr::null_mut();
        }
    }
}

/// Flush ARM64 data/instruction caches for newly emitted JIT code.
#[inline]
unsafe fn flush_icache(start: *const u8, len: usize) {
    #[cfg(target_arch = "aarch64")]
    {
        let mut addr = (start as usize) & !63;
        let end = (start as usize) + len;
        while addr < end {
            core::arch::asm!("dc cvau, {0}", in(reg) addr, options(nostack, preserves_flags));
            addr += 64;
        }
        core::arch::asm!("dsb ish", options(nostack, preserves_flags));
        let mut iaddr = (start as usize) & !63;
        while iaddr < end {
            core::arch::asm!("ic ivau, {0}", in(reg) iaddr, options(nostack, preserves_flags));
            iaddr += 64;
        }
        core::arch::asm!("dsb ish", "isb", options(nostack, preserves_flags));
    }
    #[cfg(not(target_arch = "aarch64"))]
    {
        let _ = (start, len);
    }
}
