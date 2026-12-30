//! Galvan ARM64 Lazy JIT (iced-x86 + Cranelift) FFI entrypoints — Thread-Safe 8-Core Edition (v10.0.0).

mod arena;
mod context;
mod lifter;

use arena::{CodeArena, ARENA_CAPACITY};
use context::*;
use cranelift_codegen::isa;
use cranelift_codegen::settings::{self, Configurable};
use cranelift_codegen::Context as ClContext;
use cranelift_frontend::FunctionBuilderContext;
use lifter::{compile_block, LiftOutcome};
use rustc_hash::FxHashMap;
use std::cell::RefCell;
use std::ffi::{CStr, CString};
use std::fs::File;
use std::io::{Read, Write};
use std::os::raw::{c_char, c_int, c_void};
use std::sync::atomic::{AtomicU32, AtomicU64, Ordering};
use std::sync::{Arc, Mutex, RwLock};
use target_lexicon::Triple;

type BlockFn = unsafe extern "C" fn(*mut GalvanCraneliftContext) -> u32;

const CACHE_MAGIC: [u8; 8] = *b"GLVNJIT3";

static LAST_ERROR: Mutex<Option<CString>> = Mutex::new(None);

thread_local! {
    static TL_CL_CTX: RefCell<ClContext> = RefCell::new(ClContext::new());
    static TL_FB_CTX: RefCell<FunctionBuilderContext> = RefCell::new(FunctionBuilderContext::new());
}

fn set_last_error(msg: &str) {
    if let Ok(mut g) = LAST_ERROR.lock() {
        *g = CString::new(msg).ok();
    }
}

pub struct GalvanJitEngine {
    image_base: u64,
    image_end: u64,
    thunk_base: u64,
    thunk_end: u64,
    cache_path: String,
    isa: Arc<dyn isa::TargetIsa>,
    arena: Mutex<CodeArena>,
    /// Thread-safe Guest RIP -> compiled ARM64 function pointer (RwLock: lock-free parallel reads across all 8 cores)
    blocks: RwLock<FxHashMap<u64, Option<BlockFn>>>,
    /// Saved machine-code bytes per RVA for persistent disk cache
    cache_entries: Mutex<Vec<(u64, Vec<u8>)>>,
    fb_counts: Mutex<FxHashMap<u32, u32>>,
    blocks_compiled: AtomicU64,
    blocks_cached_loaded: AtomicU64,
    blocks_executed: AtomicU64,
    fallback_steps: AtomicU64,
    arena_used_bytes: AtomicU64,
    top_fb_mnemonic: AtomicU32,
    top_fb_count: AtomicU32,
}

impl GalvanJitEngine {
    fn new(
        image_base: u64,
        image_size: u64,
        thunk_base: u64,
        thunk_end: u64,
        cache_path: String,
    ) -> Result<Self, String> {
        let mut flag_builder = settings::builder();
        flag_builder
            .set("opt_level", "none")
            .map_err(|e| format!("opt_level: {e}"))?;
        flag_builder
            .set("is_pic", "true")
            .map_err(|e| format!("is_pic: {e}"))?;

        let triple: Triple = "aarch64-unknown-linux-gnu"
            .parse()
            .map_err(|e| format!("triple: {e}"))?;
        let mut isa_builder = isa::lookup(triple).map_err(|e| format!("isa::lookup: {e}"))?;
        // Enable ARMv8.1 LSE hardware atomics (CASAL/LDADDAL/SWPAL) on Snapdragon 8s Gen 3
        let _ = isa_builder.enable("has_lse");
        let isa = isa_builder
            .finish(settings::Flags::new(flag_builder))
            .map_err(|e| format!("isa finish: {e}"))?;

        let arena = CodeArena::new(ARENA_CAPACITY)?;

        let eng = Self {
            image_base,
            image_end: image_base.saturating_add(image_size),
            thunk_base,
            thunk_end,
            cache_path,
            isa,
            arena: Mutex::new(arena),
            blocks: RwLock::new(FxHashMap::default()),
            cache_entries: Mutex::new(Vec::new()),
            fb_counts: Mutex::new(FxHashMap::default()),
            blocks_compiled: AtomicU64::new(0),
            blocks_cached_loaded: AtomicU64::new(0),
            blocks_executed: AtomicU64::new(0),
            fallback_steps: AtomicU64::new(0),
            arena_used_bytes: AtomicU64::new(0),
            top_fb_mnemonic: AtomicU32::new(0),
            top_fb_count: AtomicU32::new(0),
        };

        eng.load_disk_cache();
        Ok(eng)
    }

    fn load_disk_cache(&self) {
        if self.cache_path.is_empty() {
            return;
        }
        let mut f = match File::open(&self.cache_path) {
            Ok(f) => f,
            Err(_) => return,
        };
        let mut magic = [0u8; 8];
        if f.read_exact(&mut magic).is_err() || magic != CACHE_MAGIC {
            return;
        }
        let mut hdr = [0u8; 16];
        if f.read_exact(&mut hdr).is_err() {
            return;
        }
        let cached_base = u64::from_le_bytes(hdr[0..8].try_into().unwrap());
        if cached_base != self.image_base {
            return;
        }
        let count = u64::from_le_bytes(hdr[8..16].try_into().unwrap()) as usize;
        if count > 500_000 {
            return;
        }
        let mut arena = self.arena.lock().unwrap();
        let mut blocks = self.blocks.write().unwrap();
        let mut entries = self.cache_entries.lock().unwrap();
        let mut loaded = 0u64;
        for _ in 0..count {
            let mut rec = [0u8; 12];
            if f.read_exact(&mut rec).is_err() {
                break;
            }
            let rva = u64::from_le_bytes(rec[0..8].try_into().unwrap());
            let len = u32::from_le_bytes(rec[8..12].try_into().unwrap()) as usize;
            if len == 0 || len > 131_072 {
                break;
            }
            let mut code = vec![0u8; len];
            if f.read_exact(&mut code).is_err() {
                break;
            }
            if let Some(ptr) = arena.emit(&code) {
                let rip = self.image_base.wrapping_add(rva);
                let func: BlockFn = unsafe { core::mem::transmute(ptr) };
                blocks.insert(rip, Some(func));
                if entries.len() < 300_000 {
                    entries.push((rva, code));
                }
                loaded += 1;
            } else {
                break;
            }
        }
        self.blocks_cached_loaded.store(loaded, Ordering::Relaxed);
        self.arena_used_bytes.store(arena.used() as u64, Ordering::Relaxed);
    }

    fn save_disk_cache(&self) -> Result<(), String> {
        if self.cache_path.is_empty() {
            return Ok(());
        }
        let entries = self.cache_entries.lock().map_err(|_| "lock".to_string())?;
        if entries.is_empty() {
            return Ok(());
        }
        let mut f = File::create(&self.cache_path).map_err(|e| format!("create cache: {e}"))?;
        f.write_all(&CACHE_MAGIC).map_err(|e| format!("{e}"))?;
        f.write_all(&self.image_base.to_le_bytes()).map_err(|e| format!("{e}"))?;
        let count = entries.len() as u64;
        f.write_all(&count.to_le_bytes()).map_err(|e| format!("{e}"))?;
        for (rva, code) in entries.iter() {
            f.write_all(&rva.to_le_bytes()).map_err(|e| format!("{e}"))?;
            let len = code.len() as u32;
            f.write_all(&len.to_le_bytes()).map_err(|e| format!("{e}"))?;
            f.write_all(code).map_err(|e| format!("{e}"))?;
        }
        Ok(())
    }

    #[inline]
    fn is_thunk(&self, rip: u64) -> bool {
        (rip >= self.thunk_base && rip < self.thunk_end)
            || (rip >= self.thunk_base + 0x3200 && rip < self.thunk_base + 0x3900 && rip != self.thunk_base + 0x3590)
            || (rip >= self.thunk_base + 0x3900 && rip < self.thunk_base + 0x4000)
            || (rip >= GALVAN_VK_THUNK_BASE && rip < GALVAN_VK_THUNK_BASE + GALVAN_VK_THUNK_SIZE)
    }

    fn get_or_compile(&self, rip: u64) -> Option<BlockFn> {
        // Fast concurrent read path (zero contention across all 8 cores!)
        if let Ok(map) = self.blocks.read() {
            if let Some(&entry) = map.get(&rip) {
                return entry;
            }
        }

        // Compile outside any lock using thread-local Cranelift contexts!
        let avail = (self.image_end - rip).min(512) as usize;
        let slice = unsafe { core::slice::from_raw_parts(rip as *const u8, avail) };
        let compile_res = TL_CL_CTX.with(|cl_cell| {
            TL_FB_CTX.with(|fb_cell| {
                let mut cl_ctx = cl_cell.borrow_mut();
                let mut fb_ctx = fb_cell.borrow_mut();
                std::panic::catch_unwind(std::panic::AssertUnwindSafe(|| {
                    compile_block(self.isa.as_ref(), &mut cl_ctx, &mut fb_ctx, rip, slice)
                }))
                .unwrap_or_else(|_| Err(format!("cranelift panic @ 0x{rip:x}")))
            })
        });

        match compile_res {
            Ok(LiftOutcome::Compiled(bytes)) => {
                // Double-check before emitting into arena
                if let Ok(map) = self.blocks.read() {
                    if let Some(&entry) = map.get(&rip) {
                        return entry;
                    }
                }
                let ptr_opt = {
                    let mut arena = self.arena.lock().unwrap();
                    let p = arena.emit(&bytes);
                    self.arena_used_bytes.store(arena.used() as u64, Ordering::Relaxed);
                    p
                };
                if let Some(ptr) = ptr_opt {
                    let func: BlockFn = unsafe { core::mem::transmute(ptr) };
                    if let Ok(mut map) = self.blocks.write() {
                        map.insert(rip, Some(func));
                    }
                    self.blocks_compiled.fetch_add(1, Ordering::Relaxed);
                    if let Ok(mut entries) = self.cache_entries.lock() {
                        if entries.len() < 300_000 {
                            entries.push((rip - self.image_base, bytes));
                        }
                    }
                    Some(func)
                } else {
                    None
                }
            }
            Ok(LiftOutcome::Fallback(mnem)) => {
                if let Ok(mut map) = self.blocks.write() {
                    map.insert(rip, None);
                }
                if let Ok(mut counts) = self.fb_counts.lock() {
                    let c = counts.entry(mnem).or_insert(0);
                    *c = c.saturating_add(1);
                    if *c > self.top_fb_count.load(Ordering::Relaxed) {
                        self.top_fb_count.store(*c, Ordering::Relaxed);
                        self.top_fb_mnemonic.store(mnem, Ordering::Relaxed);
                    }
                }
                None
            }
            Err(e) => {
                set_last_error(&e);
                if let Ok(mut map) = self.blocks.write() {
                    map.insert(rip, None);
                }
                None
            }
        }
    }

    fn run_blocks(&self, ctx: &mut GalvanCraneliftContext, max_blocks: u32) -> u32 {
        ctx.image_base = self.image_base;
        let mut local_exec = 0u64;
        for _ in 0..max_blocks {
            let rip = ctx.rip;
            if rip == GALVAN_JIT_SENTINEL_RET {
                if local_exec > 0 {
                    self.blocks_executed.fetch_add(local_exec, Ordering::Relaxed);
                }
                return GALVAN_CL_EXIT_NORMAL;
            }
            if self.is_thunk(rip) {
                if local_exec > 0 {
                    self.blocks_executed.fetch_add(local_exec, Ordering::Relaxed);
                }
                return GALVAN_CL_EXIT_IAT_THUNK;
            }
            if rip < self.image_base || rip >= self.image_end {
                if local_exec > 0 {
                    self.blocks_executed.fetch_add(local_exec, Ordering::Relaxed);
                }
                self.fallback_steps.fetch_add(1, Ordering::Relaxed);
                return GALVAN_CL_EXIT_FALLBACK_STEP;
            }

            match self.get_or_compile(rip) {
                Some(func) => {
                    local_exec += 1;
                    let rc = unsafe { func(ctx as *mut GalvanCraneliftContext) };
                    if rc != GALVAN_CL_EXIT_NORMAL {
                        self.blocks_executed.fetch_add(local_exec, Ordering::Relaxed);
                        return rc;
                    }
                }
                None => {
                    if local_exec > 0 {
                        self.blocks_executed.fetch_add(local_exec, Ordering::Relaxed);
                    }
                    self.fallback_steps.fetch_add(1, Ordering::Relaxed);
                    return GALVAN_CL_EXIT_FALLBACK_STEP;
                }
            }
        }
        if local_exec > 0 {
            self.blocks_executed.fetch_add(local_exec, Ordering::Relaxed);
        }
        GALVAN_CL_EXIT_NORMAL
    }

    fn snapshot_stats(&self) -> GalvanCraneliftStats {
        GalvanCraneliftStats {
            blocks_compiled: self.blocks_compiled.load(Ordering::Relaxed),
            blocks_cached_loaded: self.blocks_cached_loaded.load(Ordering::Relaxed),
            blocks_executed: self.blocks_executed.load(Ordering::Relaxed),
            fallback_steps: self.fallback_steps.load(Ordering::Relaxed),
            arena_used_bytes: self.arena_used_bytes.load(Ordering::Relaxed),
            top_fb_mnemonic: self.top_fb_mnemonic.load(Ordering::Relaxed),
            top_fb_count: self.top_fb_count.load(Ordering::Relaxed),
        }
    }
}

#[no_mangle]
pub extern "C" fn galvan_cranelift_init(
    image_base: u64,
    image_size: u64,
    thunk_base: u64,
    thunk_end: u64,
    cache_path: *const c_char,
) -> *mut c_void {
    let path = if cache_path.is_null() {
        String::new()
    } else {
        unsafe { CStr::from_ptr(cache_path) }
            .to_string_lossy()
            .into_owned()
    };
    match GalvanJitEngine::new(image_base, image_size, thunk_base, thunk_end, path) {
        Ok(eng) => Box::into_raw(Box::new(eng)) as *mut c_void,
        Err(e) => {
            set_last_error(&e);
            core::ptr::null_mut()
        }
    }
}

#[no_mangle]
pub extern "C" fn galvan_cranelift_run_blocks(
    handle: *mut c_void,
    ctx: *mut GalvanCraneliftContext,
    max_blocks: u32,
) -> u32 {
    if handle.is_null() || ctx.is_null() {
        return GALVAN_CL_EXIT_FALLBACK_STEP;
    }
    let eng = unsafe { &*(handle as *const GalvanJitEngine) };
    let ctx_ref = unsafe { &mut *ctx };
    eng.run_blocks(ctx_ref, max_blocks)
}

#[no_mangle]
pub extern "C" fn galvan_cranelift_save_cache(handle: *mut c_void) -> c_int {
    if handle.is_null() {
        return -1;
    }
    let eng = unsafe { &*(handle as *const GalvanJitEngine) };
    match eng.save_disk_cache() {
        Ok(()) => 0,
        Err(e) => {
            set_last_error(&e);
            -1
        }
    }
}

#[no_mangle]
pub extern "C" fn galvan_cranelift_stats(
    handle: *mut c_void,
    out: *mut GalvanCraneliftStats,
) -> c_int {
    if handle.is_null() || out.is_null() {
        return -1;
    }
    let eng = unsafe { &*(handle as *const GalvanJitEngine) };
    unsafe {
        *out = eng.snapshot_stats();
    }
    0
}

#[no_mangle]
pub extern "C" fn galvan_cranelift_last_error() -> *const c_char {
    static DEFAULT_ERR: &[u8] = b"ok\0";
    if let Ok(g) = LAST_ERROR.lock() {
        if let Some(ref cs) = *g {
            return cs.as_ptr();
        }
    }
    DEFAULT_ERR.as_ptr() as *const c_char
}

#[no_mangle]
pub extern "C" fn galvan_cranelift_shutdown(handle: *mut c_void) {
    if !handle.is_null() {
        unsafe {
            let _ = Box::from_raw(handle as *mut GalvanJitEngine);
        }
    }
}
