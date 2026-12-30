//! x86-64 -> Cranelift IR basic-block lifter targeting ARM64 (with LSE hardware atomics).

use crate::context::*;
use cranelift_codegen::ir::condcodes::{FloatCC, IntCC};
use cranelift_codegen::ir::types::{F32, F64, I16, I32, I64, I8};
use cranelift_codegen::ir::{
    AbiParam, AtomicRmwOp, InstBuilder, MemFlags, Signature, Type, UserFuncName, Value,
};
use cranelift_codegen::isa::CallConv;
use cranelift_codegen::Context as ClContext;
use cranelift_frontend::{FunctionBuilder, FunctionBuilderContext, Variable};
use iced_x86::{Decoder, DecoderOptions, Instruction, Mnemonic, OpKind, Register};

const MAX_BLOCK_INSNS: usize = 48;

pub enum LiftOutcome {
    Compiled(Vec<u8>),
    Fallback(u32),
}

// RFLAGS bit positions
const CF_BIT: i64 = 0;
const PF_BIT: i64 = 2;
const ZF_BIT: i64 = 6;
const SF_BIT: i64 = 7;
const OF_BIT: i64 = 11;

const FLAG_MASK_CF_ZF_SF_OF: i64 = (1 << CF_BIT) | (1 << ZF_BIT) | (1 << SF_BIT) | (1 << OF_BIT);
const FLAG_MASK_ALL_ARITH: i64 = FLAG_MASK_CF_ZF_SF_OF | (1 << PF_BIT);

/// Map x86-64 Register to (ctx byte offset, sub-register width in bits, is_high_8bit).
fn gpr_info(reg: Register) -> Option<(i32, u32, bool)> {
    use Register::*;
    let res = match reg {
        RAX => (OFF_RAX, 64, false), EAX => (OFF_RAX, 32, false), AX => (OFF_RAX, 16, false), AL => (OFF_RAX, 8, false), AH => (OFF_RAX, 8, true),
        RBX => (OFF_RBX, 64, false), EBX => (OFF_RBX, 32, false), BX => (OFF_RBX, 16, false), BL => (OFF_RBX, 8, false), BH => (OFF_RBX, 8, true),
        RCX => (OFF_RCX, 64, false), ECX => (OFF_RCX, 32, false), CX => (OFF_RCX, 16, false), CL => (OFF_RCX, 8, false), CH => (OFF_RCX, 8, true),
        RDX => (OFF_RDX, 64, false), EDX => (OFF_RDX, 32, false), DX => (OFF_RDX, 16, false), DL => (OFF_RDX, 8, false), DH => (OFF_RDX, 8, true),
        RSI => (OFF_RSI, 64, false), ESI => (OFF_RSI, 32, false), SI => (OFF_RSI, 16, false), SIL => (OFF_RSI, 8, false),
        RDI => (OFF_RDI, 64, false), EDI => (OFF_RDI, 32, false), DI => (OFF_RDI, 16, false), DIL => (OFF_RDI, 8, false),
        RBP => (OFF_RBP, 64, false), EBP => (OFF_RBP, 32, false), BP => (OFF_RBP, 16, false), BPL => (OFF_RBP, 8, false),
        RSP => (OFF_RSP, 64, false), ESP => (OFF_RSP, 32, false), SP => (OFF_RSP, 16, false), SPL => (OFF_RSP, 8, false),
        R8  => (OFF_R8,  64, false), R8D  => (OFF_R8,  32, false), R8W  => (OFF_R8,  16, false), R8L  => (OFF_R8,  8, false),
        R9  => (OFF_R9,  64, false), R9D  => (OFF_R9,  32, false), R9W  => (OFF_R9,  16, false), R9L  => (OFF_R9,  8, false),
        R10 => (OFF_R10, 64, false), R10D => (OFF_R10, 32, false), R10W => (OFF_R10, 16, false), R10L => (OFF_R10, 8, false),
        R11 => (OFF_R11, 64, false), R11D => (OFF_R11, 32, false), R11W => (OFF_R11, 16, false), R11L => (OFF_R11, 8, false),
        R12 => (OFF_R12, 64, false), R12D => (OFF_R12, 32, false), R12W => (OFF_R12, 16, false), R12L => (OFF_R12, 8, false),
        R13 => (OFF_R13, 64, false), R13D => (OFF_R13, 32, false), R13W => (OFF_R13, 16, false), R13L => (OFF_R13, 8, false),
        R14 => (OFF_R14, 64, false), R14D => (OFF_R14, 32, false), R14W => (OFF_R14, 16, false), R14L => (OFF_R14, 8, false),
        R15 => (OFF_R15, 64, false), R15D => (OFF_R15, 32, false), R15W => (OFF_R15, 16, false), R15L => (OFF_R15, 8, false),
        _ => return Option::None,
    };
    Some(res)
}

fn xmm_index(reg: Register) -> Option<i32> {
    use Register::*;
    let idx = match reg {
        XMM0 => 0, XMM1 => 1, XMM2 => 2, XMM3 => 3,
        XMM4 => 4, XMM5 => 5, XMM6 => 6, XMM7 => 7,
        XMM8 => 8, XMM9 => 9, XMM10 => 10, XMM11 => 11,
        XMM12 => 12, XMM13 => 13, XMM14 => 14, XMM15 => 15,
        _ => return Option::None,
    };
    Some(OFF_XMM0 + idx * 16)
}

fn ty_for_bits(bits: u32) -> Option<Type> {
    match bits {
        8 => Some(I8),
        16 => Some(I16),
        32 => Some(I32),
        64 => Some(I64),
        _ => None,
    }
}

fn mem_size_bits(insn: &Instruction) -> Option<u32> {
    let sz = insn.memory_size().size();
    match sz {
        1 => Some(8),
        2 => Some(16),
        4 => Some(32),
        8 => Some(64),
        16 => Some(128),
        _ => None,
    }
}

struct BlockLifter<'a> {
    fb: FunctionBuilder<'a>,
    ctx_ptr: Value,
    flags_var: Variable,
}

impl<'a> BlockLifter<'a> {
    fn load_gpr64_off(&mut self, off: i32) -> Value {
        self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, off)
    }

    fn store_gpr64_off(&mut self, off: i32, val: Value) {
        self.fb.ins().store(MemFlags::trusted(), val, self.ctx_ptr, off);
    }

    fn read_reg(&mut self, reg: Register) -> Option<(Value, u32)> {
        let (off, bits, is_hi) = gpr_info(reg)?;
        let full = self.load_gpr64_off(off);
        let val = match (bits, is_hi) {
            (64, _) => full,
            (32, _) => self.fb.ins().ireduce(I32, full),
            (16, _) => self.fb.ins().ireduce(I16, full),
            (8, false) => self.fb.ins().ireduce(I8, full),
            (8, true) => {
                let s = self.fb.ins().ushr_imm(full, 8);
                self.fb.ins().ireduce(I8, s)
            }
            _ => return Option::None,
        };
        Some((val, bits))
    }

    fn write_reg(&mut self, reg: Register, val: Value) -> Option<()> {
        let (off, bits, is_hi) = gpr_info(reg)?;
        match (bits, is_hi) {
            (64, _) => {
                self.store_gpr64_off(off, val);
            }
            (32, _) => {
                // x86-64: 32-bit GPR write zero-extends to 64 bits!
                let zext = self.fb.ins().uextend(I64, val);
                self.store_gpr64_off(off, zext);
            }
            (16, _) => {
                let cur = self.load_gpr64_off(off);
                let masked = self.fb.ins().band_imm(cur, !0xFFFFi64);
                let z = self.fb.ins().uextend(I64, val);
                let merged = self.fb.ins().bor(masked, z);
                self.store_gpr64_off(off, merged);
            }
            (8, false) => {
                let cur = self.load_gpr64_off(off);
                let masked = self.fb.ins().band_imm(cur, !0xFFi64);
                let z = self.fb.ins().uextend(I64, val);
                let merged = self.fb.ins().bor(masked, z);
                self.store_gpr64_off(off, merged);
            }
            (8, true) => {
                let cur = self.load_gpr64_off(off);
                let masked = self.fb.ins().band_imm(cur, !0xFF00i64);
                let z = self.fb.ins().uextend(I64, val);
                let sh = self.fb.ins().ishl_imm(z, 8);
                let merged = self.fb.ins().bor(masked, sh);
                self.store_gpr64_off(off, merged);
            }
            _ => return Option::None,
        }
        Some(())
    }

    fn compute_ea(&mut self, insn: &Instruction) -> Option<Value> {
        // Reject FS or unusual segments; support GS (Windows x64 TEB) and DS/SS/ES/None
        let seg = insn.segment_prefix();
        if seg != Register::None
            && seg != Register::DS
            && seg != Register::SS
            && seg != Register::ES
            && seg != Register::GS
        {
            return None;
        }
        let mut addr: Option<Value> = None;
        let base = insn.memory_base();
        if base == Register::RIP {
            addr = Some(self.fb.ins().iconst(I64, insn.memory_displacement64() as i64));
        } else {
            if base != Register::None {
                let (bv, bbits) = self.read_reg(base)?;
                let b64 = if bbits == 64 { bv } else { self.fb.ins().uextend(I64, bv) };
                addr = Some(b64);
            }
            let idx = insn.memory_index();
            if idx != Register::None {
                let (iv, ibits) = self.read_reg(idx)?;
                let i64v = if ibits == 64 { iv } else { self.fb.ins().uextend(I64, iv) };
                let scale = insn.memory_index_scale();
                let scaled = match scale {
                    1 => i64v,
                    2 => self.fb.ins().ishl_imm(i64v, 1),
                    4 => self.fb.ins().ishl_imm(i64v, 2),
                    8 => self.fb.ins().ishl_imm(i64v, 3),
                    _ => return Option::None,
                };
                addr = Some(match addr {
                    Some(a) => self.fb.ins().iadd(a, scaled),
                    None => scaled,
                });
            }
            let disp = insn.memory_displacement64() as i64;
            if disp != 0 || addr.is_none() {
                addr = Some(match addr {
                    Some(a) => self.fb.ins().iadd_imm(a, disp),
                    None => self.fb.ins().iconst(I64, disp),
                });
            }
        }
        let mut final_ea = addr?;
        if seg == Register::GS {
            let gs = self.load_gpr64_off(OFF_GS_BASE);
            final_ea = self.fb.ins().iadd(final_ea, gs);
        }
        Some(final_ea)
    }

    fn read_op(&mut self, insn: &Instruction, op: u32, expected_bits: Option<u32>) -> Option<(Value, u32)> {
        match insn.op_kind(op) {
            OpKind::Register => self.read_reg(insn.op_register(op)),
            OpKind::Memory => {
                let bits = expected_bits.or_else(|| mem_size_bits(insn))?;
                let ty = ty_for_bits(bits)?;
                let ea = self.compute_ea(insn)?;
                let v = self.fb.ins().load(ty, MemFlags::new(), ea, 0);
                Some((v, bits))
            }
            OpKind::Immediate8 => {
                let bits = expected_bits.unwrap_or(8);
                let ty = ty_for_bits(bits)?;
                Some((self.fb.ins().iconst(ty, insn.immediate8() as i64), bits))
            }
            OpKind::Immediate8to16 => {
                let bits = expected_bits.unwrap_or(16);
                let ty = ty_for_bits(bits)?;
                Some((self.fb.ins().iconst(ty, insn.immediate8to16() as i64), bits))
            }
            OpKind::Immediate8to32 => {
                let bits = expected_bits.unwrap_or(32);
                let ty = ty_for_bits(bits)?;
                Some((self.fb.ins().iconst(ty, insn.immediate8to32() as i64), bits))
            }
            OpKind::Immediate8to64 => {
                let bits = expected_bits.unwrap_or(64);
                let ty = ty_for_bits(bits)?;
                Some((self.fb.ins().iconst(ty, insn.immediate8to64()), bits))
            }
            OpKind::Immediate16 => {
                let bits = expected_bits.unwrap_or(16);
                let ty = ty_for_bits(bits)?;
                Some((self.fb.ins().iconst(ty, insn.immediate16() as i64), bits))
            }
            OpKind::Immediate32 => {
                let bits = expected_bits.unwrap_or(32);
                let ty = ty_for_bits(bits)?;
                Some((self.fb.ins().iconst(ty, insn.immediate32() as i64), bits))
            }
            OpKind::Immediate32to64 => {
                let bits = expected_bits.unwrap_or(64);
                let ty = ty_for_bits(bits)?;
                Some((self.fb.ins().iconst(ty, insn.immediate32to64()), bits))
            }
            OpKind::Immediate64 => {
                let bits = expected_bits.unwrap_or(64);
                let ty = ty_for_bits(bits)?;
                Some((self.fb.ins().iconst(ty, insn.immediate64() as i64), bits))
            }
            _ => None,
        }
    }

    fn write_op(&mut self, insn: &Instruction, op: u32, val: Value) -> Option<()> {
        match insn.op_kind(op) {
            OpKind::Register => self.write_reg(insn.op_register(op), val),
            OpKind::Memory => {
                let ea = self.compute_ea(insn)?;
                self.fb.ins().store(MemFlags::new(), val, ea, 0);
                Some(())
            }
            _ => None,
        }
    }

    fn op_bits(&self, insn: &Instruction, op: u32) -> Option<u32> {
        match insn.op_kind(op) {
            OpKind::Register => gpr_info(insn.op_register(op)).map(|x| x.1),
            OpKind::Memory => mem_size_bits(insn),
            _ => None,
        }
    }

    fn set_flags_bits(&mut self, mask: i64, cf: Option<Value>, zf: Option<Value>, sf: Option<Value>, of: Option<Value>, pf: Option<Value>) {
        let cur = self.fb.use_var(self.flags_var);
        let mut f = self.fb.ins().band_imm(cur, !mask);
        if let Some(b) = cf {
            let b64 = self.fb.ins().uextend(I64, b);
            f = self.fb.ins().bor(f, b64);
        }
        if let Some(b) = pf {
            let b64 = self.fb.ins().uextend(I64, b);
            let sh = self.fb.ins().ishl_imm(b64, PF_BIT);
            f = self.fb.ins().bor(f, sh);
        }
        if let Some(b) = zf {
            let b64 = self.fb.ins().uextend(I64, b);
            let sh = self.fb.ins().ishl_imm(b64, ZF_BIT);
            f = self.fb.ins().bor(f, sh);
        }
        if let Some(b) = sf {
            let b64 = self.fb.ins().uextend(I64, b);
            let sh = self.fb.ins().ishl_imm(b64, SF_BIT);
            f = self.fb.ins().bor(f, sh);
        }
        if let Some(b) = of {
            let b64 = self.fb.ins().uextend(I64, b);
            let sh = self.fb.ins().ishl_imm(b64, OF_BIT);
            f = self.fb.ins().bor(f, sh);
        }
        self.fb.def_var(self.flags_var, f);
    }

    fn update_flags_logic(&mut self, res: Value) {
        let ty = self.fb.func.dfg.value_type(res);
        let zero = self.fb.ins().iconst(ty, 0);
        let zf = self.fb.ins().icmp(IntCC::Equal, res, zero);
        let sf = self.fb.ins().icmp(IntCC::SignedLessThan, res, zero);
        self.set_flags_bits(FLAG_MASK_ALL_ARITH, None, Some(zf), Some(sf), None, None);
    }

    fn update_flags_add(&mut self, a: Value, b: Value, res: Value, write_cf: bool) {
        let ty = self.fb.func.dfg.value_type(res);
        let zero = self.fb.ins().iconst(ty, 0);
        let zf = self.fb.ins().icmp(IntCC::Equal, res, zero);
        let sf = self.fb.ins().icmp(IntCC::SignedLessThan, res, zero);
        let cf = if write_cf { Some(self.fb.ins().icmp(IntCC::UnsignedLessThan, res, a)) } else { None };
        // OF = ((a ^ res) & (b ^ res)) < 0
        let xr1 = self.fb.ins().bxor(a, res);
        let xr2 = self.fb.ins().bxor(b, res);
        let ov = self.fb.ins().band(xr1, xr2);
        let of = self.fb.ins().icmp(IntCC::SignedLessThan, ov, zero);
        let mask = if write_cf { FLAG_MASK_ALL_ARITH } else { FLAG_MASK_ALL_ARITH & !(1 << CF_BIT) };
        self.set_flags_bits(mask, cf, Some(zf), Some(sf), Some(of), None);
    }

    fn update_flags_sub(&mut self, a: Value, b: Value, res: Value, write_cf: bool) {
        let ty = self.fb.func.dfg.value_type(res);
        let zero = self.fb.ins().iconst(ty, 0);
        let zf = self.fb.ins().icmp(IntCC::Equal, res, zero);
        let sf = self.fb.ins().icmp(IntCC::SignedLessThan, res, zero);
        let cf = if write_cf { Some(self.fb.ins().icmp(IntCC::UnsignedLessThan, a, b)) } else { None };
        // OF = ((a ^ b) & (a ^ res)) < 0
        let xr1 = self.fb.ins().bxor(a, b);
        let xr2 = self.fb.ins().bxor(a, res);
        let ov = self.fb.ins().band(xr1, xr2);
        let of = self.fb.ins().icmp(IntCC::SignedLessThan, ov, zero);
        let mask = if write_cf { FLAG_MASK_ALL_ARITH } else { FLAG_MASK_ALL_ARITH & !(1 << CF_BIT) };
        self.set_flags_bits(mask, cf, Some(zf), Some(sf), Some(of), None);
    }

    fn flag_bit(&mut self, bit: i64) -> Value {
        let f = self.fb.use_var(self.flags_var);
        let s = if bit == 0 { f } else { self.fb.ins().ushr_imm(f, bit) };
        let b = self.fb.ins().band_imm(s, 1);
        self.fb.ins().icmp_imm(IntCC::NotEqual, b, 0)
    }

    fn eval_cc(&mut self, cc: u8) -> Value {
        // Standard x86 4-bit condition code (0..15)
        match cc {
            0 => self.flag_bit(OF_BIT),                                     // O
            1 => { let v = self.flag_bit(OF_BIT); self.fb.ins().icmp_imm(IntCC::Equal, v, 0) } // NO
            2 => self.flag_bit(CF_BIT),                                     // B / C
            3 => { let v = self.flag_bit(CF_BIT); self.fb.ins().icmp_imm(IntCC::Equal, v, 0) } // AE / NC
            4 => self.flag_bit(ZF_BIT),                                     // E / Z
            5 => { let v = self.flag_bit(ZF_BIT); self.fb.ins().icmp_imm(IntCC::Equal, v, 0) } // NE / NZ
            6 => { let c = self.flag_bit(CF_BIT); let z = self.flag_bit(ZF_BIT); self.fb.ins().bor(c, z) } // BE
            7 => { let c = self.flag_bit(CF_BIT); let z = self.flag_bit(ZF_BIT); let cz = self.fb.ins().bor(c, z); self.fb.ins().icmp_imm(IntCC::Equal, cz, 0) } // A
            8 => self.flag_bit(SF_BIT),                                     // S
            9 => { let v = self.flag_bit(SF_BIT); self.fb.ins().icmp_imm(IntCC::Equal, v, 0) } // NS
            10 => self.flag_bit(PF_BIT),                                    // P
            11 => { let v = self.flag_bit(PF_BIT); self.fb.ins().icmp_imm(IntCC::Equal, v, 0) } // NP
            12 => { let s = self.flag_bit(SF_BIT); let o = self.flag_bit(OF_BIT); self.fb.ins().icmp(IntCC::NotEqual, s, o) } // L
            13 => { let s = self.flag_bit(SF_BIT); let o = self.flag_bit(OF_BIT); self.fb.ins().icmp(IntCC::Equal, s, o) } // GE
            14 => { let z = self.flag_bit(ZF_BIT); let s = self.flag_bit(SF_BIT); let o = self.flag_bit(OF_BIT); let l = self.fb.ins().icmp(IntCC::NotEqual, s, o); self.fb.ins().bor(z, l) } // LE
            _ => { let z = self.flag_bit(ZF_BIT); let s = self.flag_bit(SF_BIT); let o = self.flag_bit(OF_BIT); let l = self.fb.ins().icmp(IntCC::NotEqual, s, o); let le = self.fb.ins().bor(z, l); self.fb.ins().icmp_imm(IntCC::Equal, le, 0) } // G
        }
    }

    fn finish_block(&mut self, next_rip: Value) {
        let f = self.fb.use_var(self.flags_var);
        self.store_gpr64_off(OFF_RFLAGS, f);
        self.store_gpr64_off(OFF_RIP, next_rip);
        let zero = self.fb.ins().iconst(I32, GALVAN_CL_EXIT_NORMAL as i64);
        self.fb.ins().return_(&[zero]);
    }

    fn finish_block_imm(&mut self, next_rip: u64) {
        let r = self.fb.ins().iconst(I64, next_rip as i64);
        self.finish_block(r);
    }

    fn read_xmm_f32(&mut self, insn: &Instruction, op: u32) -> Option<Value> {
        match insn.op_kind(op) {
            OpKind::Register => {
                let off = xmm_index(insn.op_register(op))?;
                Some(self.fb.ins().load(F32, MemFlags::trusted(), self.ctx_ptr, off))
            }
            OpKind::Memory => {
                let ea = self.compute_ea(insn)?;
                Some(self.fb.ins().load(F32, MemFlags::new(), ea, 0))
            }
            _ => None,
        }
    }

    fn read_xmm_i64x2(&mut self, insn: &Instruction, op: u32) -> Option<(Value, Value)> {
        match insn.op_kind(op) {
            OpKind::Register => {
                let off = xmm_index(insn.op_register(op))?;
                let lo = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, off);
                let hi = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, off + 8);
                Some((lo, hi))
            }
            OpKind::Memory => {
                let ea = self.compute_ea(insn)?;
                let lo = self.fb.ins().load(I64, MemFlags::new(), ea, 0);
                let hi = self.fb.ins().load(I64, MemFlags::new(), ea, 8);
                Some((lo, hi))
            }
            _ => Option::None,
        }
    }

    fn read_xmm_f64x2(&mut self, insn: &Instruction, op: u32) -> Option<(Value, Value)> {
        match insn.op_kind(op) {
            OpKind::Register => {
                let off = xmm_index(insn.op_register(op))?;
                let lo = self.fb.ins().load(F64, MemFlags::trusted(), self.ctx_ptr, off);
                let hi = self.fb.ins().load(F64, MemFlags::trusted(), self.ctx_ptr, off + 8);
                Some((lo, hi))
            }
            OpKind::Memory => {
                let ea = self.compute_ea(insn)?;
                let lo = self.fb.ins().load(F64, MemFlags::new(), ea, 0);
                let hi = self.fb.ins().load(F64, MemFlags::new(), ea, 8);
                Some((lo, hi))
            }
            _ => Option::None,
        }
    }

    fn read_xmm_f32x4(&mut self, insn: &Instruction, op: u32) -> Option<[Value; 4]> {
        match insn.op_kind(op) {
            OpKind::Register => {
                let off = xmm_index(insn.op_register(op))?;
                Some([
                    self.fb.ins().load(F32, MemFlags::trusted(), self.ctx_ptr, off),
                    self.fb.ins().load(F32, MemFlags::trusted(), self.ctx_ptr, off + 4),
                    self.fb.ins().load(F32, MemFlags::trusted(), self.ctx_ptr, off + 8),
                    self.fb.ins().load(F32, MemFlags::trusted(), self.ctx_ptr, off + 12),
                ])
            }
            OpKind::Memory => {
                let ea = self.compute_ea(insn)?;
                Some([
                    self.fb.ins().load(F32, MemFlags::new(), ea, 0),
                    self.fb.ins().load(F32, MemFlags::new(), ea, 4),
                    self.fb.ins().load(F32, MemFlags::new(), ea, 8),
                    self.fb.ins().load(F32, MemFlags::new(), ea, 12),
                ])
            }
            _ => Option::None,
        }
    }

    fn read_xmm_i32x4(&mut self, insn: &Instruction, op: u32) -> Option<[Value; 4]> {
        match insn.op_kind(op) {
            OpKind::Register => {
                let off = xmm_index(insn.op_register(op))?;
                Some([
                    self.fb.ins().load(I32, MemFlags::trusted(), self.ctx_ptr, off),
                    self.fb.ins().load(I32, MemFlags::trusted(), self.ctx_ptr, off + 4),
                    self.fb.ins().load(I32, MemFlags::trusted(), self.ctx_ptr, off + 8),
                    self.fb.ins().load(I32, MemFlags::trusted(), self.ctx_ptr, off + 12),
                ])
            }
            OpKind::Memory => {
                let ea = self.compute_ea(insn)?;
                Some([
                    self.fb.ins().load(I32, MemFlags::new(), ea, 0),
                    self.fb.ins().load(I32, MemFlags::new(), ea, 4),
                    self.fb.ins().load(I32, MemFlags::new(), ea, 8),
                    self.fb.ins().load(I32, MemFlags::new(), ea, 12),
                ])
            }
            _ => Option::None,
        }
    }

    fn read_xmm_f64(&mut self, insn: &Instruction, op: u32) -> Option<Value> {
        match insn.op_kind(op) {
            OpKind::Register => {
                let off = xmm_index(insn.op_register(op))?;
                Some(self.fb.ins().load(F64, MemFlags::trusted(), self.ctx_ptr, off))
            }
            OpKind::Memory => {
                let ea = self.compute_ea(insn)?;
                Some(self.fb.ins().load(F64, MemFlags::new(), ea, 0))
            }
            _ => None,
        }
    }

    /// Lift one instruction. Returns:
    /// - Some(true)  => lifted and terminated the block (branch/call/ret)
    /// - Some(false) => lifted and continues to next instruction
    /// - None        => unsupported instruction (caller should stop before it or fallback)
    fn lift_insn(&mut self, insn: &Instruction) -> Option<bool> {
        use Mnemonic::*;

        // Reject unsupported segment prefixes upfront before emitting any IR
        let seg = insn.segment_prefix();
        if seg != Register::None && seg != Register::DS && seg != Register::SS && seg != Register::ES && seg != Register::GS {
            return Option::None;
        }

        // Handle LOCK-prefixed atomic instructions -> real ARM64 LSE hardware atomics!
        if insn.has_lock_prefix() {
            return self.lift_lock_insn(insn);
        }

        let m = insn.mnemonic();
        match m {
            Nop | Endbr64 | Endbr32 | Pause | Prefetcht0 | Prefetcht1 | Prefetcht2 | Prefetchnta => {
                return Some(false);
            }

            Mov => {
                let bits = self.op_bits(insn, 0)?;
                let (v, _) = self.read_op(insn, 1, Some(bits))?;
                self.write_op(insn, 0, v)?;
                return Some(false);
            }

            Movzx => {
                let dst_bits = self.op_bits(insn, 0)?;
                let dst_ty = ty_for_bits(dst_bits)?;
                let (src, src_bits) = self.read_op(insn, 1, None)?;
                let v = if src_bits < dst_bits { self.fb.ins().uextend(dst_ty, src) } else { src };
                self.write_op(insn, 0, v)?;
                return Some(false);
            }

            Movsx | Movsxd => {
                let dst_bits = self.op_bits(insn, 0)?;
                let dst_ty = ty_for_bits(dst_bits)?;
                let (src, src_bits) = self.read_op(insn, 1, None)?;
                let v = if src_bits < dst_bits { self.fb.ins().sextend(dst_ty, src) } else { src };
                self.write_op(insn, 0, v)?;
                return Some(false);
            }

            Lea => {
                if insn.segment_prefix() == Register::GS { return Option::None; }
                let dst_bits = self.op_bits(insn, 0)?;
                let ea = self.compute_ea(insn)?;
                let v = match dst_bits {
                    64 => ea,
                    32 => self.fb.ins().ireduce(I32, ea),
                    16 => self.fb.ins().ireduce(I16, ea),
                    _ => return Option::None,
                };
                self.write_op(insn, 0, v)?;
                return Some(false);
            }

            Push => {
                if insn.op_kind(0) == OpKind::Register && self.op_bits(insn, 0) != Some(64) {
                    return Option::None;
                }
                if insn.op_kind(0) == OpKind::Memory && mem_size_bits(insn) != Some(64) {
                    return Option::None;
                }
                let (v, bits) = self.read_op(insn, 0, Some(64))?;
                let v64 = if bits == 64 { v } else { self.fb.ins().sextend(I64, v) };
                let rsp = self.load_gpr64_off(OFF_RSP);
                let new_rsp = self.fb.ins().iadd_imm(rsp, -8);
                self.fb.ins().store(MemFlags::new(), v64, new_rsp, 0);
                self.store_gpr64_off(OFF_RSP, new_rsp);
                return Some(false);
            }

            Pop => {
                if self.op_bits(insn, 0) != Some(64) {
                    return Option::None;
                }
                let rsp = self.load_gpr64_off(OFF_RSP);
                let v = self.fb.ins().load(I64, MemFlags::new(), rsp, 0);
                let new_rsp = self.fb.ins().iadd_imm(rsp, 8);
                self.store_gpr64_off(OFF_RSP, new_rsp);
                self.write_op(insn, 0, v)?;
                return Some(false);
            }

            Xchg => {
                let bits = self.op_bits(insn, 0)?;
                if insn.op_kind(0) == OpKind::Memory || insn.op_kind(1) == OpKind::Memory {
                    // x86 XCHG with memory has implicit LOCK semantics -> atomic_rmw(Xchg)!
                    return self.lift_lock_xchg(insn, bits);
                }
                let (a, _) = self.read_op(insn, 0, Some(bits))?;
                let (b, _) = self.read_op(insn, 1, Some(bits))?;
                self.write_op(insn, 0, b)?;
                self.write_op(insn, 1, a)?;
                return Some(false);
            }

            Cdqe => {
                let eax = self.read_reg(Register::EAX)?.0;
                let rax = self.fb.ins().sextend(I64, eax);
                self.store_gpr64_off(OFF_RAX, rax);
                return Some(false);
            }
            Cwde => {
                let ax = self.read_reg(Register::AX)?.0;
                let eax = self.fb.ins().sextend(I32, ax);
                self.write_reg(Register::EAX, eax)?;
                return Some(false);
            }
            Cdq => {
                let eax = self.read_reg(Register::EAX)?.0;
                let sign = self.fb.ins().sshr_imm(eax, 31);
                self.write_reg(Register::EDX, sign)?;
                return Some(false);
            }
            Cqo => {
                let rax = self.load_gpr64_off(OFF_RAX);
                let sign = self.fb.ins().sshr_imm(rax, 63);
                self.store_gpr64_off(OFF_RDX, sign);
                return Some(false);
            }
            Bswap => {
                let bits = self.op_bits(insn, 0)?;
                let (v, _) = self.read_op(insn, 0, Some(bits))?;
                let swapped = self.fb.ins().bswap(v);
                self.write_op(insn, 0, swapped)?;
                return Some(false);
            }

            Add | Sub | And | Or | Xor | Cmp | Test => {
                let bits = self.op_bits(insn, 0)?;
                let (a, _) = self.read_op(insn, 0, Some(bits))?;
                let (b, _) = self.read_op(insn, 1, Some(bits))?;
                match m {
                    Add => {
                        let r = self.fb.ins().iadd(a, b);
                        self.write_op(insn, 0, r)?;
                        self.update_flags_add(a, b, r, true);
                    }
                    Sub => {
                        let r = self.fb.ins().isub(a, b);
                        self.write_op(insn, 0, r)?;
                        self.update_flags_sub(a, b, r, true);
                    }
                    Cmp => {
                        let r = self.fb.ins().isub(a, b);
                        self.update_flags_sub(a, b, r, true);
                    }
                    And => {
                        let r = self.fb.ins().band(a, b);
                        self.write_op(insn, 0, r)?;
                        self.update_flags_logic(r);
                    }
                    Test => {
                        let r = self.fb.ins().band(a, b);
                        self.update_flags_logic(r);
                    }
                    Or => {
                        let r = self.fb.ins().bor(a, b);
                        self.write_op(insn, 0, r)?;
                        self.update_flags_logic(r);
                    }
                    Xor => {
                        let r = self.fb.ins().bxor(a, b);
                        self.write_op(insn, 0, r)?;
                        self.update_flags_logic(r);
                    }
                    _ => unreachable!(),
                }
                return Some(false);
            }

            Inc | Dec => {
                let bits = self.op_bits(insn, 0)?;
                let ty = ty_for_bits(bits)?;
                let (a, _) = self.read_op(insn, 0, Some(bits))?;
                let one = self.fb.ins().iconst(ty, 1);
                if m == Inc {
                    let r = self.fb.ins().iadd(a, one);
                    self.write_op(insn, 0, r)?;
                    self.update_flags_add(a, one, r, false);
                } else {
                    let r = self.fb.ins().isub(a, one);
                    self.write_op(insn, 0, r)?;
                    self.update_flags_sub(a, one, r, false);
                }
                return Some(false);
            }

            Neg => {
                let bits = self.op_bits(insn, 0)?;
                let ty = ty_for_bits(bits)?;
                let (a, _) = self.read_op(insn, 0, Some(bits))?;
                let zero = self.fb.ins().iconst(ty, 0);
                let r = self.fb.ins().isub(zero, a);
                self.write_op(insn, 0, r)?;
                self.update_flags_sub(zero, a, r, true);
                return Some(false);
            }

            Not => {
                let bits = self.op_bits(insn, 0)?;
                let (a, _) = self.read_op(insn, 0, Some(bits))?;
                let r = self.fb.ins().bnot(a);
                self.write_op(insn, 0, r)?;
                return Some(false);
            }

            Imul => {
                if insn.op_count() == 1 {
                    let bits = self.op_bits(insn, 0)?;
                    if bits == 64 {
                        let a = self.load_gpr64_off(OFF_RAX);
                        let (b, _) = self.read_op(insn, 0, Some(64))?;
                        let lo = self.fb.ins().imul(a, b);
                        let hi = self.fb.ins().smulhi(a, b);
                        self.store_gpr64_off(OFF_RAX, lo);
                        self.store_gpr64_off(OFF_RDX, hi);
                        return Some(false);
                    } else if bits == 32 {
                        let a = self.read_reg(Register::EAX)?.0;
                        let (b, _) = self.read_op(insn, 0, Some(32))?;
                        let a64 = self.fb.ins().sextend(I64, a);
                        let b64 = self.fb.ins().sextend(I64, b);
                        let p = self.fb.ins().imul(a64, b64);
                        let lo = self.fb.ins().ireduce(I32, p);
                        let hi64 = self.fb.ins().ushr_imm(p, 32);
                        let hi = self.fb.ins().ireduce(I32, hi64);
                        self.write_reg(Register::EAX, lo)?;
                        self.write_reg(Register::EDX, hi)?;
                        return Some(false);
                    }
                    return Option::None;
                } else if insn.op_count() == 2 {
                    let bits = self.op_bits(insn, 0)?;
                    let (a, _) = self.read_op(insn, 0, Some(bits))?;
                    let (b, _) = self.read_op(insn, 1, Some(bits))?;
                    let r = self.fb.ins().imul(a, b);
                    self.write_op(insn, 0, r)?;
                    return Some(false);
                } else if insn.op_count() == 3 {
                    let bits = self.op_bits(insn, 0)?;
                    let (a, _) = self.read_op(insn, 1, Some(bits))?;
                    let (b, _) = self.read_op(insn, 2, Some(bits))?;
                    let r = self.fb.ins().imul(a, b);
                    self.write_op(insn, 0, r)?;
                    return Some(false);
                }
                return Option::None;
            }

            Mul => {
                if insn.op_count() == 1 {
                    let bits = self.op_bits(insn, 0)?;
                    if bits == 64 {
                        let a = self.load_gpr64_off(OFF_RAX);
                        let (b, _) = self.read_op(insn, 0, Some(64))?;
                        let lo = self.fb.ins().imul(a, b);
                        let hi = self.fb.ins().umulhi(a, b);
                        self.store_gpr64_off(OFF_RAX, lo);
                        self.store_gpr64_off(OFF_RDX, hi);
                        return Some(false);
                    } else if bits == 32 {
                        let a = self.read_reg(Register::EAX)?.0;
                        let (b, _) = self.read_op(insn, 0, Some(32))?;
                        let a64 = self.fb.ins().uextend(I64, a);
                        let b64 = self.fb.ins().uextend(I64, b);
                        let p = self.fb.ins().imul(a64, b64);
                        let lo = self.fb.ins().ireduce(I32, p);
                        let hi64 = self.fb.ins().ushr_imm(p, 32);
                        let hi = self.fb.ins().ireduce(I32, hi64);
                        self.write_reg(Register::EAX, lo)?;
                        self.write_reg(Register::EDX, hi)?;
                        return Some(false);
                    }
                }
                return Option::None;
            }

            Shl | Sal | Shr | Sar => {
                let bits = self.op_bits(insn, 0)?;
                let ty = ty_for_bits(bits)?;
                let mask: i64 = if bits == 64 { 63 } else { 31 };
                if insn.op_kind(1) == OpKind::Immediate8 {
                    let cnt = (insn.immediate8() as i64) & mask;
                    if cnt == 0 {
                        return Some(false);
                    }
                    if cnt >= bits as i64 {
                        return Option::None;
                    }
                    let (a, _) = self.read_op(insn, 0, Some(bits))?;
                    let (r, cf_val) = match m {
                        Shl | Sal => {
                            let r = self.fb.ins().ishl_imm(a, cnt);
                            let cf_sh = (bits as i64) - cnt;
                            let s = self.fb.ins().ushr_imm(a, cf_sh);
                            let c = self.fb.ins().band_imm(s, 1);
                            let cf = self.fb.ins().icmp_imm(IntCC::NotEqual, c, 0);
                            (r, cf)
                        }
                        Shr => {
                            let r = self.fb.ins().ushr_imm(a, cnt);
                            let s = if cnt > 1 { self.fb.ins().ushr_imm(a, cnt - 1) } else { a };
                            let c = self.fb.ins().band_imm(s, 1);
                            let cf = self.fb.ins().icmp_imm(IntCC::NotEqual, c, 0);
                            (r, cf)
                        }
                        Sar => {
                            let r = self.fb.ins().sshr_imm(a, cnt);
                            let s = if cnt > 1 { self.fb.ins().ushr_imm(a, cnt - 1) } else { a };
                            let c = self.fb.ins().band_imm(s, 1);
                            let cf = self.fb.ins().icmp_imm(IntCC::NotEqual, c, 0);
                            (r, cf)
                        }
                        _ => unreachable!(),
                    };
                    self.write_op(insn, 0, r)?;
                    let zero = self.fb.ins().iconst(ty, 0);
                    let zf = self.fb.ins().icmp(IntCC::Equal, r, zero);
                    let sf = self.fb.ins().icmp(IntCC::SignedLessThan, r, zero);
                    self.set_flags_bits(FLAG_MASK_ALL_ARITH, Some(cf_val), Some(zf), Some(sf), None, None);
                    return Some(false);
                } else if insn.op_kind(1) == OpKind::Register && insn.op_register(1) == Register::CL && (bits == 32 || bits == 64) {
                    // Variable shift by CL (critical for Oodle/Zlib bitstream decoding in UE5!)
                    let (a, _) = self.read_op(insn, 0, Some(bits))?;
                    let rcx = self.load_gpr64_off(OFF_RCX);
                    let cnt64 = self.fb.ins().band_imm(rcx, mask);
                    let cnt = if bits == 64 { cnt64 } else { self.fb.ins().ireduce(I32, cnt64) };
                    let r = match m {
                        Shl | Sal => self.fb.ins().ishl(a, cnt),
                        Shr => self.fb.ins().ushr(a, cnt),
                        Sar => self.fb.ins().sshr(a, cnt),
                        _ => unreachable!(),
                    };
                    self.write_op(insn, 0, r)?;
                    // Preserve old flags if cnt == 0
                    let old_f = self.fb.use_var(self.flags_var);
                    let is_zero_cnt = self.fb.ins().icmp_imm(IntCC::Equal, cnt64, 0);
                    let zero = self.fb.ins().iconst(ty, 0);
                    let zf = self.fb.ins().icmp(IntCC::Equal, r, zero);
                    let sf = self.fb.ins().icmp(IntCC::SignedLessThan, r, zero);
                    let one = self.fb.ins().iconst(ty, 1);
                    let cf_val = match m {
                        Shl | Sal => {
                            let b_c = self.fb.ins().iconst(ty, bits as i64);
                            let sh = self.fb.ins().isub(b_c, cnt);
                            let s = self.fb.ins().ushr(a, sh);
                            let c = self.fb.ins().band(s, one);
                            self.fb.ins().icmp_imm(IntCC::NotEqual, c, 0)
                        }
                        Shr | Sar => {
                            let sh = self.fb.ins().isub(cnt, one);
                            let s = self.fb.ins().ushr(a, sh);
                            let c = self.fb.ins().band(s, one);
                            self.fb.ins().icmp_imm(IntCC::NotEqual, c, 0)
                        }
                        _ => unreachable!(),
                    };
                    self.set_flags_bits(FLAG_MASK_ALL_ARITH, Some(cf_val), Some(zf), Some(sf), None, None);
                    let new_f = self.fb.use_var(self.flags_var);
                    let merged_f = self.fb.ins().select(is_zero_cnt, old_f, new_f);
                    self.fb.def_var(self.flags_var, merged_f);
                    return Some(false);
                }
                return Option::None;
            }

            Rol | Ror => {
                let bits = self.op_bits(insn, 0)?;
                if bits != 32 && bits != 64 { return Option::None; }
                let mask: i64 = if bits == 64 { 63 } else { 31 };
                let (a, _) = self.read_op(insn, 0, Some(bits))?;
                let r = if insn.op_kind(1) == OpKind::Immediate8 {
                    let cnt = (insn.immediate8() as i64) & mask;
                    if cnt == 0 { return Some(false); }
                    if m == Rol { self.fb.ins().rotl_imm(a, cnt) } else { self.fb.ins().rotr_imm(a, cnt) }
                } else if insn.op_kind(1) == OpKind::Register && insn.op_register(1) == Register::CL {
                    let rcx = self.load_gpr64_off(OFF_RCX);
                    let cnt64 = self.fb.ins().band_imm(rcx, mask);
                    let cnt = if bits == 64 { cnt64 } else { self.fb.ins().ireduce(I32, cnt64) };
                    if m == Rol { self.fb.ins().rotl(a, cnt) } else { self.fb.ins().rotr(a, cnt) }
                } else {
                    return Option::None;
                };
                self.write_op(insn, 0, r)?;
                return Some(false);
            }

            Shlx | Shrx | Sarx => {
                // BMI2 flagless shifts (3 operands: dst, src, cnt)
                let bits = self.op_bits(insn, 0)?;
                if bits != 32 && bits != 64 { return Option::None; }
                let (a, _) = self.read_op(insn, 1, Some(bits))?;
                let (c, _) = self.read_op(insn, 2, Some(bits))?;
                let mask: i64 = if bits == 64 { 63 } else { 31 };
                let cnt = self.fb.ins().band_imm(c, mask);
                let r = match m {
                    Shlx => self.fb.ins().ishl(a, cnt),
                    Shrx => self.fb.ins().ushr(a, cnt),
                    Sarx => self.fb.ins().sshr(a, cnt),
                    _ => unreachable!(),
                };
                self.write_op(insn, 0, r)?;
                return Some(false);
            }

            Andn => {
                // BMI1: dst = (~src1) & src2
                let bits = self.op_bits(insn, 0)?;
                let (s1, _) = self.read_op(insn, 1, Some(bits))?;
                let (s2, _) = self.read_op(insn, 2, Some(bits))?;
                let ns1 = self.fb.ins().bnot(s1);
                let r = self.fb.ins().band(ns1, s2);
                self.write_op(insn, 0, r)?;
                self.update_flags_logic(r);
                return Some(false);
            }

            Adc | Sbb => {
                let bits = self.op_bits(insn, 0)?;
                let ty = ty_for_bits(bits)?;
                let (a, _) = self.read_op(insn, 0, Some(bits))?;
                let (b, _) = self.read_op(insn, 1, Some(bits))?;
                let cf_in_i8 = self.flag_bit(CF_BIT);
                let cf_in = if bits == 8 { cf_in_i8 } else { self.fb.ins().uextend(ty, cf_in_i8) };
                if m == Adc {
                    let s1 = self.fb.ins().iadd(a, b);
                    let r = self.fb.ins().iadd(s1, cf_in);
                    self.write_op(insn, 0, r)?;
                    let c1 = self.fb.ins().icmp(IntCC::UnsignedLessThan, s1, a);
                    let c2 = self.fb.ins().icmp(IntCC::UnsignedLessThan, r, s1);
                    let cf = self.fb.ins().bor(c1, c2);
                    let zero = self.fb.ins().iconst(ty, 0);
                    let zf = self.fb.ins().icmp(IntCC::Equal, r, zero);
                    let sf = self.fb.ins().icmp(IntCC::SignedLessThan, r, zero);
                    let xr1 = self.fb.ins().bxor(a, r);
                    let xr2 = self.fb.ins().bxor(b, r);
                    let ov = self.fb.ins().band(xr1, xr2);
                    let of = self.fb.ins().icmp(IntCC::SignedLessThan, ov, zero);
                    self.set_flags_bits(FLAG_MASK_ALL_ARITH, Some(cf), Some(zf), Some(sf), Some(of), None);
                } else {
                    let d1 = self.fb.ins().isub(a, b);
                    let r = self.fb.ins().isub(d1, cf_in);
                    self.write_op(insn, 0, r)?;
                    let c1 = self.fb.ins().icmp(IntCC::UnsignedLessThan, a, b);
                    let c2 = self.fb.ins().icmp(IntCC::UnsignedLessThan, d1, cf_in);
                    let cf = self.fb.ins().bor(c1, c2);
                    let zero = self.fb.ins().iconst(ty, 0);
                    let zf = self.fb.ins().icmp(IntCC::Equal, r, zero);
                    let sf = self.fb.ins().icmp(IntCC::SignedLessThan, r, zero);
                    let xr1 = self.fb.ins().bxor(a, b);
                    let xr2 = self.fb.ins().bxor(a, r);
                    let ov = self.fb.ins().band(xr1, xr2);
                    let of = self.fb.ins().icmp(IntCC::SignedLessThan, ov, zero);
                    self.set_flags_bits(FLAG_MASK_ALL_ARITH, Some(cf), Some(zf), Some(sf), Some(of), None);
                }
                return Some(false);
            }

            Bt | Bts | Btr | Btc => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let bits = self.op_bits(insn, 0)?;
                if bits != 32 && bits != 64 { return Option::None; }
                let ty = ty_for_bits(bits)?;
                let (a, _) = self.read_op(insn, 0, Some(bits))?;
                let (b, _) = self.read_op(insn, 1, Some(bits))?;
                let mask: i64 = if bits == 64 { 63 } else { 31 };
                let bit_idx = self.fb.ins().band_imm(b, mask);
                let s = self.fb.ins().ushr(a, bit_idx);
                let c = self.fb.ins().band_imm(s, 1);
                let cf = self.fb.ins().icmp_imm(IntCC::NotEqual, c, 0);
                self.set_flags_bits(1 << CF_BIT, Some(cf), None, None, None, None);
                if m != Bt {
                    let one = self.fb.ins().iconst(ty, 1);
                    let bit_mask = self.fb.ins().ishl(one, bit_idx);
                    let r = match m {
                        Bts => self.fb.ins().bor(a, bit_mask),
                        Btr => { let inv = self.fb.ins().bnot(bit_mask); self.fb.ins().band(a, inv) }
                        Btc => self.fb.ins().bxor(a, bit_mask),
                        _ => unreachable!(),
                    };
                    self.write_op(insn, 0, r)?;
                }
                return Some(false);
            }

            Tzcnt | Lzcnt | Popcnt => {
                let bits = self.op_bits(insn, 0)?;
                let ty = ty_for_bits(bits)?;
                let (src, _) = self.read_op(insn, 1, Some(bits))?;
                let zero = self.fb.ins().iconst(ty, 0);
                let r = match m {
                    Tzcnt => self.fb.ins().ctz(src),
                    Lzcnt => self.fb.ins().clz(src),
                    Popcnt => self.fb.ins().popcnt(src),
                    _ => unreachable!(),
                };
                self.write_op(insn, 0, r)?;
                let zf = if m == Popcnt {
                    self.fb.ins().icmp(IntCC::Equal, src, zero)
                } else {
                    self.fb.ins().icmp(IntCC::Equal, r, zero)
                };
                let cf = if m == Popcnt {
                    self.fb.ins().iconst(I8, 0)
                } else {
                    self.fb.ins().icmp(IntCC::Equal, src, zero)
                };
                self.set_flags_bits(FLAG_MASK_ALL_ARITH, Some(cf), Some(zf), None, None, None);
                return Some(false);
            }

            Bsf | Bsr => {
                let bits = self.op_bits(insn, 0)?;
                if bits != 32 && bits != 64 { return Option::None; }
                let ty = ty_for_bits(bits)?;
                let (dst_old, _) = self.read_op(insn, 0, Some(bits))?;
                let (src, _) = self.read_op(insn, 1, Some(bits))?;
                let zero = self.fb.ins().iconst(ty, 0);
                let is_zero = self.fb.ins().icmp(IntCC::Equal, src, zero);
                let idx = if m == Bsf {
                    self.fb.ins().ctz(src)
                } else {
                    let lz = self.fb.ins().clz(src);
                    let top = self.fb.ins().iconst(ty, (bits - 1) as i64);
                    self.fb.ins().isub(top, lz)
                };
                let res = self.fb.ins().select(is_zero, dst_old, idx);
                self.write_op(insn, 0, res)?;
                self.set_flags_bits(1 << ZF_BIT, None, Some(is_zero), None, None, None);
                return Some(false);
            }

            Clc => {
                let z = self.fb.ins().iconst(I8, 0);
                self.set_flags_bits(1 << CF_BIT, Some(z), None, None, None, None);
                return Some(false);
            }
            Stc => {
                let o = self.fb.ins().iconst(I8, 1);
                self.set_flags_bits(1 << CF_BIT, Some(o), None, None, None, None);
                return Some(false);
            }

            // All 16 CMOVcc
            Cmovo | Cmovno | Cmovb | Cmovae | Cmove | Cmovne | Cmovbe | Cmova
            | Cmovs | Cmovns | Cmovp | Cmovnp | Cmovl | Cmovge | Cmovle | Cmovg => {
                let cc = match m {
                    Cmovo => 0, Cmovno => 1, Cmovb => 2, Cmovae => 3,
                    Cmove => 4, Cmovne => 5, Cmovbe => 6, Cmova => 7,
                    Cmovs => 8, Cmovns => 9, Cmovp => 10, Cmovnp => 11,
                    Cmovl => 12, Cmovge => 13, Cmovle => 14, Cmovg => 15,
                    _ => unreachable!(),
                };
                let bits = self.op_bits(insn, 0)?;
                let (dst, _) = self.read_op(insn, 0, Some(bits))?;
                let (src, _) = self.read_op(insn, 1, Some(bits))?;
                let cond = self.eval_cc(cc);
                let sel = self.fb.ins().select(cond, src, dst);
                self.write_op(insn, 0, sel)?;
                return Some(false);
            }

            // All 16 SETcc
            Seto | Setno | Setb | Setae | Sete | Setne | Setbe | Seta
            | Sets | Setns | Setp | Setnp | Setl | Setge | Setle | Setg => {
                let cc = match m {
                    Seto => 0, Setno => 1, Setb => 2, Setae => 3,
                    Sete => 4, Setne => 5, Setbe => 6, Seta => 7,
                    Sets => 8, Setns => 9, Setp => 10, Setnp => 11,
                    Setl => 12, Setge => 13, Setle => 14, Setg => 15,
                    _ => unreachable!(),
                };
                let cond = self.eval_cc(cc);
                self.write_op(insn, 0, cond)?;
                return Some(false);
            }

            // Control flow (terminates basic block)
            Jmp => {
                match insn.op_kind(0) {
                    OpKind::NearBranch64 | OpKind::NearBranch32 | OpKind::NearBranch16 => {
                        self.finish_block_imm(insn.near_branch_target());
                        return Some(true);
                    }
                    OpKind::Register | OpKind::Memory => {
                        let (tgt, bits) = self.read_op(insn, 0, Some(64))?;
                        if bits != 64 { return None; }
                        self.finish_block(tgt);
                        return Some(true);
                    }
                    _ => return Option::None,
                }
            }

            Jo | Jno | Jb | Jae | Je | Jne | Jbe | Ja
            | Js | Jns | Jp | Jnp | Jl | Jge | Jle | Jg => {
                let cc = match m {
                    Jo => 0, Jno => 1, Jb => 2, Jae => 3,
                    Je => 4, Jne => 5, Jbe => 6, Ja => 7,
                    Js => 8, Jns => 9, Jp => 10, Jnp => 11,
                    Jl => 12, Jge => 13, Jle => 14, Jg => 15,
                    _ => unreachable!(),
                };
                let cond = self.eval_cc(cc);
                let taken = self.fb.ins().iconst(I64, insn.near_branch_target() as i64);
                let fall = self.fb.ins().iconst(I64, insn.next_ip() as i64);
                let next_rip = self.fb.ins().select(cond, taken, fall);
                self.finish_block(next_rip);
                return Some(true);
            }

            Call => {
                let tgt = match insn.op_kind(0) {
                    OpKind::NearBranch64 | OpKind::NearBranch32 | OpKind::NearBranch16 => {
                        self.fb.ins().iconst(I64, insn.near_branch_target() as i64)
                    }
                    OpKind::Register | OpKind::Memory => {
                        let (v, bits) = self.read_op(insn, 0, Some(64))?;
                        if bits != 64 { return None; }
                        v
                    }
                    _ => return Option::None,
                };
                let rsp = self.load_gpr64_off(OFF_RSP);
                let new_rsp = self.fb.ins().iadd_imm(rsp, -8);
                let ret_addr = self.fb.ins().iconst(I64, insn.next_ip() as i64);
                self.fb.ins().store(MemFlags::new(), ret_addr, new_rsp, 0);
                self.store_gpr64_off(OFF_RSP, new_rsp);
                self.finish_block(tgt);
                return Some(true);
            }

            Ret => {
                let rsp = self.load_gpr64_off(OFF_RSP);
                let ret_addr = self.fb.ins().load(I64, MemFlags::new(), rsp, 0);
                let pop_extra = if insn.op_count() == 1 && insn.op_kind(0) == OpKind::Immediate16 {
                    insn.immediate16() as i64
                } else {
                    0
                };
                let new_rsp = self.fb.ins().iadd_imm(rsp, 8 + pop_extra);
                self.store_gpr64_off(OFF_RSP, new_rsp);
                self.finish_block(ret_addr);
                return Some(true);
            }

            // SSE / SSE2 scalar & 128-bit moves and arithmetic (huge win for UE5!)
            Movss => {
                match (insn.op_kind(0), insn.op_kind(1)) {
                    (OpKind::Register, OpKind::Register) => {
                        let d = xmm_index(insn.op_register(0))?;
                        let s = xmm_index(insn.op_register(1))?;
                        let v = self.fb.ins().load(I32, MemFlags::trusted(), self.ctx_ptr, s);
                        self.fb.ins().store(MemFlags::trusted(), v, self.ctx_ptr, d);
                    }
                    (OpKind::Register, OpKind::Memory) => {
                        let d = xmm_index(insn.op_register(0))?;
                        let ea = self.compute_ea(insn)?;
                        let v = self.fb.ins().load(I32, MemFlags::new(), ea, 0);
                        let z64 = self.fb.ins().uextend(I64, v);
                        let zero = self.fb.ins().iconst(I64, 0);
                        self.fb.ins().store(MemFlags::trusted(), z64, self.ctx_ptr, d);
                        self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d + 8);
                    }
                    (OpKind::Memory, OpKind::Register) => {
                        let s = xmm_index(insn.op_register(1))?;
                        let ea = self.compute_ea(insn)?;
                        let v = self.fb.ins().load(I32, MemFlags::trusted(), self.ctx_ptr, s);
                        self.fb.ins().store(MemFlags::new(), v, ea, 0);
                    }
                    _ => return Option::None,
                }
                return Some(false);
            }

            Movsd => {
                match (insn.op_kind(0), insn.op_kind(1)) {
                    (OpKind::Register, OpKind::Register) => {
                        let d = xmm_index(insn.op_register(0))?;
                        let s = xmm_index(insn.op_register(1))?;
                        let v = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s);
                        self.fb.ins().store(MemFlags::trusted(), v, self.ctx_ptr, d);
                    }
                    (OpKind::Register, OpKind::Memory) => {
                        let d = xmm_index(insn.op_register(0))?;
                        let ea = self.compute_ea(insn)?;
                        let v = self.fb.ins().load(I64, MemFlags::new(), ea, 0);
                        let zero = self.fb.ins().iconst(I64, 0);
                        self.fb.ins().store(MemFlags::trusted(), v, self.ctx_ptr, d);
                        self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d + 8);
                    }
                    (OpKind::Memory, OpKind::Register) => {
                        let s = xmm_index(insn.op_register(1))?;
                        let ea = self.compute_ea(insn)?;
                        let v = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s);
                        self.fb.ins().store(MemFlags::new(), v, ea, 0);
                    }
                    _ => return Option::None,
                }
                return Some(false);
            }

            Movaps | Movups | Movdqa | Movdqu => {
                match (insn.op_kind(0), insn.op_kind(1)) {
                    (OpKind::Register, OpKind::Register) => {
                        let d = xmm_index(insn.op_register(0))?;
                        let s = xmm_index(insn.op_register(1))?;
                        let lo = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s);
                        let hi = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s + 8);
                        self.fb.ins().store(MemFlags::trusted(), lo, self.ctx_ptr, d);
                        self.fb.ins().store(MemFlags::trusted(), hi, self.ctx_ptr, d + 8);
                    }
                    (OpKind::Register, OpKind::Memory) => {
                        let d = xmm_index(insn.op_register(0))?;
                        let ea = self.compute_ea(insn)?;
                        let lo = self.fb.ins().load(I64, MemFlags::new(), ea, 0);
                        let hi = self.fb.ins().load(I64, MemFlags::new(), ea, 8);
                        self.fb.ins().store(MemFlags::trusted(), lo, self.ctx_ptr, d);
                        self.fb.ins().store(MemFlags::trusted(), hi, self.ctx_ptr, d + 8);
                    }
                    (OpKind::Memory, OpKind::Register) => {
                        let s = xmm_index(insn.op_register(1))?;
                        let ea = self.compute_ea(insn)?;
                        let lo = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s);
                        let hi = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s + 8);
                        self.fb.ins().store(MemFlags::new(), lo, ea, 0);
                        self.fb.ins().store(MemFlags::new(), hi, ea, 8);
                    }
                    _ => return Option::None,
                }
                return Some(false);
            }

            Movq => {
                if insn.op_kind(0) == OpKind::Register && xmm_index(insn.op_register(0)).is_some() {
                    let d = xmm_index(insn.op_register(0))?;
                    let v = match insn.op_kind(1) {
                        OpKind::Register => {
                            if let Some(s) = xmm_index(insn.op_register(1)) {
                                self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s)
                            } else {
                                self.read_reg(insn.op_register(1))?.0
                            }
                        }
                        OpKind::Memory => {
                            let ea = self.compute_ea(insn)?;
                            self.fb.ins().load(I64, MemFlags::new(), ea, 0)
                        }
                        _ => return Option::None,
                    };
                    let zero = self.fb.ins().iconst(I64, 0);
                    self.fb.ins().store(MemFlags::trusted(), v, self.ctx_ptr, d);
                    self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d + 8);
                    return Some(false);
                } else if insn.op_kind(1) == OpKind::Register && xmm_index(insn.op_register(1)).is_some() {
                    let s = xmm_index(insn.op_register(1))?;
                    let v = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s);
                    self.write_op(insn, 0, v)?;
                    return Some(false);
                }
                return None;
            }

            Movd => {
                if insn.op_kind(0) == OpKind::Register && xmm_index(insn.op_register(0)).is_some() {
                    let d = xmm_index(insn.op_register(0))?;
                    let (v, _) = self.read_op(insn, 1, Some(32))?;
                    let z64 = self.fb.ins().uextend(I64, v);
                    let zero = self.fb.ins().iconst(I64, 0);
                    self.fb.ins().store(MemFlags::trusted(), z64, self.ctx_ptr, d);
                    self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d + 8);
                    return Some(false);
                } else if insn.op_kind(1) == OpKind::Register && xmm_index(insn.op_register(1)).is_some() {
                    let s = xmm_index(insn.op_register(1))?;
                    let v = self.fb.ins().load(I32, MemFlags::trusted(), self.ctx_ptr, s);
                    self.write_op(insn, 0, v)?;
                    return Some(false);
                }
                return None;
            }

            Xorps | Xorpd | Pxor | Andps | Andpd | Orps | Orpd => {
                if insn.op_kind(0) != OpKind::Register { return None; }
                let d = xmm_index(insn.op_register(0))?;
                let d_lo = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d);
                let d_hi = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d + 8);
                let (s_lo, s_hi) = match insn.op_kind(1) {
                    OpKind::Register => {
                        let s = xmm_index(insn.op_register(1))?;
                        (
                            self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s),
                            self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s + 8),
                        )
                    }
                    OpKind::Memory => {
                        let ea = self.compute_ea(insn)?;
                        (
                            self.fb.ins().load(I64, MemFlags::new(), ea, 0),
                            self.fb.ins().load(I64, MemFlags::new(), ea, 8),
                        )
                    }
                    _ => return Option::None,
                };
                let (r_lo, r_hi) = match m {
                    Xorps | Xorpd | Pxor => (self.fb.ins().bxor(d_lo, s_lo), self.fb.ins().bxor(d_hi, s_hi)),
                    Andps | Andpd => (self.fb.ins().band(d_lo, s_lo), self.fb.ins().band(d_hi, s_hi)),
                    Orps | Orpd => (self.fb.ins().bor(d_lo, s_lo), self.fb.ins().bor(d_hi, s_hi)),
                    _ => unreachable!(),
                };
                self.fb.ins().store(MemFlags::trusted(), r_lo, self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), r_hi, self.ctx_ptr, d + 8);
                return Some(false);
            }

            Addss | Subss | Mulss | Divss | Minss | Maxss => {
                let d = xmm_index(insn.op_register(0))?;
                let a = self.fb.ins().load(F32, MemFlags::trusted(), self.ctx_ptr, d);
                let b = self.read_xmm_f32(insn, 1)?;
                let r = match m {
                    Addss => self.fb.ins().fadd(a, b),
                    Subss => self.fb.ins().fsub(a, b),
                    Mulss => self.fb.ins().fmul(a, b),
                    Divss => self.fb.ins().fdiv(a, b),
                    Minss => {
                        let lt = self.fb.ins().fcmp(FloatCC::LessThan, a, b);
                        self.fb.ins().select(lt, a, b)
                    }
                    Maxss => {
                        let gt = self.fb.ins().fcmp(FloatCC::GreaterThan, a, b);
                        self.fb.ins().select(gt, a, b)
                    }
                    _ => unreachable!(),
                };
                self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d);
                return Some(false);
            }

            Sqrtss => {
                let d = xmm_index(insn.op_register(0))?;
                let b = self.read_xmm_f32(insn, 1)?;
                let r = self.fb.ins().sqrt(b);
                self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d);
                return Some(false);
            }

            Addsd | Subsd | Mulsd | Divsd | Minsd | Maxsd => {
                let d = xmm_index(insn.op_register(0))?;
                let a = self.fb.ins().load(F64, MemFlags::trusted(), self.ctx_ptr, d);
                let b = self.read_xmm_f64(insn, 1)?;
                let r = match m {
                    Addsd => self.fb.ins().fadd(a, b),
                    Subsd => self.fb.ins().fsub(a, b),
                    Mulsd => self.fb.ins().fmul(a, b),
                    Divsd => self.fb.ins().fdiv(a, b),
                    Minsd => {
                        let lt = self.fb.ins().fcmp(FloatCC::LessThan, a, b);
                        self.fb.ins().select(lt, a, b)
                    }
                    Maxsd => {
                        let gt = self.fb.ins().fcmp(FloatCC::GreaterThan, a, b);
                        self.fb.ins().select(gt, a, b)
                    }
                    _ => unreachable!(),
                };
                self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d);
                return Some(false);
            }

            Sqrtsd => {
                let d = xmm_index(insn.op_register(0))?;
                let b = self.read_xmm_f64(insn, 1)?;
                let r = self.fb.ins().sqrt(b);
                self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d);
                return Some(false);
            }

            Ucomiss | Comiss => {
                let a = self.read_xmm_f32(insn, 0)?;
                let b = self.read_xmm_f32(insn, 1)?;
                let unord = self.fb.ins().fcmp(FloatCC::Unordered, a, b);
                let eq_o = self.fb.ins().fcmp(FloatCC::Equal, a, b);
                let lt_o = self.fb.ins().fcmp(FloatCC::LessThan, a, b);
                let eq = self.fb.ins().bor(unord, eq_o);
                let lt = self.fb.ins().bor(unord, lt_o);
                self.set_flags_bits(FLAG_MASK_ALL_ARITH, Some(lt), Some(eq), None, None, Some(unord));
                return Some(false);
            }

            Ucomisd | Comisd => {
                let a = self.read_xmm_f64(insn, 0)?;
                let b = self.read_xmm_f64(insn, 1)?;
                let unord = self.fb.ins().fcmp(FloatCC::Unordered, a, b);
                let eq_o = self.fb.ins().fcmp(FloatCC::Equal, a, b);
                let lt_o = self.fb.ins().fcmp(FloatCC::LessThan, a, b);
                let eq = self.fb.ins().bor(unord, eq_o);
                let lt = self.fb.ins().bor(unord, lt_o);
                self.set_flags_bits(FLAG_MASK_ALL_ARITH, Some(lt), Some(eq), None, None, Some(unord));
                return Some(false);
            }

            Cvtss2sd => {
                let d = xmm_index(insn.op_register(0))?;
                let s = self.read_xmm_f32(insn, 1)?;
                let r = self.fb.ins().fpromote(F64, s);
                self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d);
                return Some(false);
            }

            Cvtsd2ss => {
                let d = xmm_index(insn.op_register(0))?;
                let s = self.read_xmm_f64(insn, 1)?;
                let r = self.fb.ins().fdemote(F32, s);
                self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d);
                return Some(false);
            }

            Cvtsi2ss => {
                let d = xmm_index(insn.op_register(0))?;
                let (s, _) = self.read_op(insn, 1, None)?;
                let r = self.fb.ins().fcvt_from_sint(F32, s);
                self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d);
                return Some(false);
            }

            Cvtsi2sd => {
                let d = xmm_index(insn.op_register(0))?;
                let (s, _) = self.read_op(insn, 1, None)?;
                let r = self.fb.ins().fcvt_from_sint(F64, s);
                self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d);
                return Some(false);
            }

            Cvttss2si => {
                let dst_bits = self.op_bits(insn, 0)?;
                let dst_ty = ty_for_bits(dst_bits)?;
                let s = self.read_xmm_f32(insn, 1)?;
                let r = self.fb.ins().fcvt_to_sint_sat(dst_ty, s);
                self.write_op(insn, 0, r)?;
                return Some(false);
            }

            Cvttsd2si => {
                let dst_bits = self.op_bits(insn, 0)?;
                let dst_ty = ty_for_bits(dst_bits)?;
                let s = self.read_xmm_f64(insn, 1)?;
                let r = self.fb.ins().fcvt_to_sint_sat(dst_ty, s);
                self.write_op(insn, 0, r)?;
                return Some(false);
            }

            Cvtss2si => {
                let dst_bits = self.op_bits(insn, 0)?;
                let dst_ty = ty_for_bits(dst_bits)?;
                let s = self.read_xmm_f32(insn, 1)?;
                let rounded = self.fb.ins().nearest(s);
                let r = self.fb.ins().fcvt_to_sint_sat(dst_ty, rounded);
                self.write_op(insn, 0, r)?;
                return Some(false);
            }

            Cvtsd2si => {
                let dst_bits = self.op_bits(insn, 0)?;
                let dst_ty = ty_for_bits(dst_bits)?;
                let s = self.read_xmm_f64(insn, 1)?;
                let rounded = self.fb.ins().nearest(s);
                let r = self.fb.ins().fcvt_to_sint_sat(dst_ty, rounded);
                self.write_op(insn, 0, r)?;
                return Some(false);
            }

            Cvtps2pd => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let (s0, s1) = match insn.op_kind(1) {
                    OpKind::Register => {
                        let s = xmm_index(insn.op_register(1))?;
                        (self.fb.ins().load(F32, MemFlags::trusted(), self.ctx_ptr, s),
                         self.fb.ins().load(F32, MemFlags::trusted(), self.ctx_ptr, s + 4))
                    }
                    OpKind::Memory => {
                        let ea = self.compute_ea(insn)?;
                        (self.fb.ins().load(F32, MemFlags::new(), ea, 0),
                         self.fb.ins().load(F32, MemFlags::new(), ea, 4))
                    }
                    _ => return Option::None,
                };
                let d0 = self.fb.ins().fpromote(F64, s0);
                let d1 = self.fb.ins().fpromote(F64, s1);
                self.fb.ins().store(MemFlags::trusted(), d0, self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), d1, self.ctx_ptr, d + 8);
                return Some(false);
            }

            Cvtpd2ps => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let (s0, s1) = self.read_xmm_f64x2(insn, 1)?;
                let f0 = self.fb.ins().fdemote(F32, s0);
                let f1 = self.fb.ins().fdemote(F32, s1);
                let zero = self.fb.ins().iconst(I64, 0);
                self.fb.ins().store(MemFlags::trusted(), f0, self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), f1, self.ctx_ptr, d + 4);
                self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d + 8);
                return Some(false);
            }

            Pand | Por | Pandn | Andnps | Andnpd => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let d_lo = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d);
                let d_hi = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d + 8);
                let (s_lo, s_hi) = self.read_xmm_i64x2(insn, 1)?;
                let (r_lo, r_hi) = match m {
                    Pand => (self.fb.ins().band(d_lo, s_lo), self.fb.ins().band(d_hi, s_hi)),
                    Por  => (self.fb.ins().bor(d_lo, s_lo),  self.fb.ins().bor(d_hi, s_hi)),
                    Pandn | Andnps | Andnpd => {
                        let nd_lo = self.fb.ins().bnot(d_lo);
                        let nd_hi = self.fb.ins().bnot(d_hi);
                        (self.fb.ins().band(nd_lo, s_lo), self.fb.ins().band(nd_hi, s_hi))
                    }
                    _ => unreachable!(),
                };
                self.fb.ins().store(MemFlags::trusted(), r_lo, self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), r_hi, self.ctx_ptr, d + 8);
                return Some(false);
            }

            // Packed 4xF32 SSE arithmetic (UE5 VectorRegister4Float)
            Addps | Subps | Mulps | Divps | Minps | Maxps => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let a = self.read_xmm_f32x4(insn, 0)?;
                let b = self.read_xmm_f32x4(insn, 1)?;
                for i in 0..4 {
                    let r = match m {
                        Addps => self.fb.ins().fadd(a[i], b[i]),
                        Subps => self.fb.ins().fsub(a[i], b[i]),
                        Mulps => self.fb.ins().fmul(a[i], b[i]),
                        Divps => self.fb.ins().fdiv(a[i], b[i]),
                        Minps => { let lt = self.fb.ins().fcmp(FloatCC::LessThan, a[i], b[i]); self.fb.ins().select(lt, a[i], b[i]) }
                        Maxps => { let gt = self.fb.ins().fcmp(FloatCC::GreaterThan, a[i], b[i]); self.fb.ins().select(gt, a[i], b[i]) }
                        _ => unreachable!(),
                    };
                    self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d + (i as i32) * 4);
                }
                return Some(false);
            }

            Sqrtps => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let b = self.read_xmm_f32x4(insn, 1)?;
                for i in 0..4 {
                    let r = self.fb.ins().sqrt(b[i]);
                    self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d + (i as i32) * 4);
                }
                return Some(false);
            }

            // Packed 2xF64 SSE2 arithmetic (UE5 LWC VectorRegister4Double!)
            Addpd | Subpd | Mulpd | Divpd | Minpd | Maxpd => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let (a0, a1) = self.read_xmm_f64x2(insn, 0)?;
                let (b0, b1) = self.read_xmm_f64x2(insn, 1)?;
                let pairs = [(a0, b0, 0i32), (a1, b1, 8i32)];
                for (ai, bi, off) in pairs {
                    let r = match m {
                        Addpd => self.fb.ins().fadd(ai, bi),
                        Subpd => self.fb.ins().fsub(ai, bi),
                        Mulpd => self.fb.ins().fmul(ai, bi),
                        Divpd => self.fb.ins().fdiv(ai, bi),
                        Minpd => { let lt = self.fb.ins().fcmp(FloatCC::LessThan, ai, bi); self.fb.ins().select(lt, ai, bi) }
                        Maxpd => { let gt = self.fb.ins().fcmp(FloatCC::GreaterThan, ai, bi); self.fb.ins().select(gt, ai, bi) }
                        _ => unreachable!(),
                    };
                    self.fb.ins().store(MemFlags::trusted(), r, self.ctx_ptr, d + off);
                }
                return Some(false);
            }

            Sqrtpd => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let (b0, b1) = self.read_xmm_f64x2(insn, 1)?;
                let r0 = self.fb.ins().sqrt(b0);
                let r1 = self.fb.ins().sqrt(b1);
                self.fb.ins().store(MemFlags::trusted(), r0, self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), r1, self.ctx_ptr, d + 8);
                return Some(false);
            }

            // Top UE5 Sandbox fallback #1: Unpckhpd / Unpcklpd / Movlhps / Movhlps / Shufpd
            Unpcklpd | Movlhps => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let (s_lo, _) = self.read_xmm_i64x2(insn, 1)?;
                self.fb.ins().store(MemFlags::trusted(), s_lo, self.ctx_ptr, d + 8);
                return Some(false);
            }

            Unpckhpd => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let d_hi = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d + 8);
                let (_, s_hi) = self.read_xmm_i64x2(insn, 1)?;
                self.fb.ins().store(MemFlags::trusted(), d_hi, self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), s_hi, self.ctx_ptr, d + 8);
                return Some(false);
            }

            Movhlps => {
                if insn.op_kind(0) != OpKind::Register || insn.op_kind(1) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let s = xmm_index(insn.op_register(1))?;
                let s_hi = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s + 8);
                self.fb.ins().store(MemFlags::trusted(), s_hi, self.ctx_ptr, d);
                return Some(false);
            }

            Movlps | Movlpd => {
                match (insn.op_kind(0), insn.op_kind(1)) {
                    (OpKind::Register, OpKind::Memory) => {
                        let d = xmm_index(insn.op_register(0))?;
                        let ea = self.compute_ea(insn)?;
                        let v = self.fb.ins().load(I64, MemFlags::new(), ea, 0);
                        self.fb.ins().store(MemFlags::trusted(), v, self.ctx_ptr, d);
                    }
                    (OpKind::Memory, OpKind::Register) => {
                        let s = xmm_index(insn.op_register(1))?;
                        let ea = self.compute_ea(insn)?;
                        let v = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s);
                        self.fb.ins().store(MemFlags::new(), v, ea, 0);
                    }
                    _ => return Option::None,
                }
                return Some(false);
            }

            Movhps | Movhpd => {
                match (insn.op_kind(0), insn.op_kind(1)) {
                    (OpKind::Register, OpKind::Memory) => {
                        let d = xmm_index(insn.op_register(0))?;
                        let ea = self.compute_ea(insn)?;
                        let v = self.fb.ins().load(I64, MemFlags::new(), ea, 0);
                        self.fb.ins().store(MemFlags::trusted(), v, self.ctx_ptr, d + 8);
                    }
                    (OpKind::Memory, OpKind::Register) => {
                        let s = xmm_index(insn.op_register(1))?;
                        let ea = self.compute_ea(insn)?;
                        let v = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, s + 8);
                        self.fb.ins().store(MemFlags::new(), v, ea, 0);
                    }
                    _ => return Option::None,
                }
                return Some(false);
            }

            Unpcklps | Punpckldq => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let a = self.read_xmm_i32x4(insn, 0)?;
                let b = self.read_xmm_i32x4(insn, 1)?;
                self.fb.ins().store(MemFlags::trusted(), a[0], self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), b[0], self.ctx_ptr, d + 4);
                self.fb.ins().store(MemFlags::trusted(), a[1], self.ctx_ptr, d + 8);
                self.fb.ins().store(MemFlags::trusted(), b[1], self.ctx_ptr, d + 12);
                return Some(false);
            }

            Unpckhps | Punpckhdq => {
                if insn.op_kind(0) != OpKind::Register { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let a = self.read_xmm_i32x4(insn, 0)?;
                let b = self.read_xmm_i32x4(insn, 1)?;
                self.fb.ins().store(MemFlags::trusted(), a[2], self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), b[2], self.ctx_ptr, d + 4);
                self.fb.ins().store(MemFlags::trusted(), a[3], self.ctx_ptr, d + 8);
                self.fb.ins().store(MemFlags::trusted(), b[3], self.ctx_ptr, d + 12);
                return Some(false);
            }

            Shufps => {
                if insn.op_kind(0) != OpKind::Register || insn.op_kind(2) != OpKind::Immediate8 { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let a = self.read_xmm_i32x4(insn, 0)?;
                let b = self.read_xmm_i32x4(insn, 1)?;
                let imm = insn.immediate8() as usize;
                self.fb.ins().store(MemFlags::trusted(), a[imm & 3], self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), a[(imm >> 2) & 3], self.ctx_ptr, d + 4);
                self.fb.ins().store(MemFlags::trusted(), b[(imm >> 4) & 3], self.ctx_ptr, d + 8);
                self.fb.ins().store(MemFlags::trusted(), b[(imm >> 6) & 3], self.ctx_ptr, d + 12);
                return Some(false);
            }

            Shufpd => {
                if insn.op_kind(0) != OpKind::Register || insn.op_kind(2) != OpKind::Immediate8 { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let (a0, a1) = self.read_xmm_i64x2(insn, 0)?;
                let (b0, b1) = self.read_xmm_i64x2(insn, 1)?;
                let imm = insn.immediate8();
                let r0 = if (imm & 1) == 0 { a0 } else { a1 };
                let r1 = if (imm & 2) == 0 { b0 } else { b1 };
                self.fb.ins().store(MemFlags::trusted(), r0, self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), r1, self.ctx_ptr, d + 8);
                return Some(false);
            }

            Pshufd => {
                if insn.op_kind(0) != OpKind::Register || insn.op_kind(2) != OpKind::Immediate8 { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let s = self.read_xmm_i32x4(insn, 1)?;
                let imm = insn.immediate8() as usize;
                self.fb.ins().store(MemFlags::trusted(), s[imm & 3], self.ctx_ptr, d);
                self.fb.ins().store(MemFlags::trusted(), s[(imm >> 2) & 3], self.ctx_ptr, d + 4);
                self.fb.ins().store(MemFlags::trusted(), s[(imm >> 4) & 3], self.ctx_ptr, d + 8);
                self.fb.ins().store(MemFlags::trusted(), s[(imm >> 6) & 3], self.ctx_ptr, d + 12);
                return Some(false);
            }

            // Top UE5 boot fallback #1: Psrldq / Pslldq (128-bit byte shift!)
            Psrldq => {
                if insn.op_kind(0) != OpKind::Register || insn.op_kind(1) != OpKind::Immediate8 { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let cnt = insn.immediate8() as i64;
                if cnt == 0 { return Some(false); }
                let zero = self.fb.ins().iconst(I64, 0);
                if cnt >= 16 {
                    self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d);
                    self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d + 8);
                } else if cnt >= 8 {
                    let hi = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d + 8);
                    let r_lo = if cnt == 8 { hi } else { self.fb.ins().ushr_imm(hi, (cnt - 8) * 8) };
                    self.fb.ins().store(MemFlags::trusted(), r_lo, self.ctx_ptr, d);
                    self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d + 8);
                } else {
                    let lo = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d);
                    let hi = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d + 8);
                    let bits = cnt * 8;
                    let lo_sh = self.fb.ins().ushr_imm(lo, bits);
                    let hi_carry = self.fb.ins().ishl_imm(hi, 64 - bits);
                    let r_lo = self.fb.ins().bor(lo_sh, hi_carry);
                    let r_hi = self.fb.ins().ushr_imm(hi, bits);
                    self.fb.ins().store(MemFlags::trusted(), r_lo, self.ctx_ptr, d);
                    self.fb.ins().store(MemFlags::trusted(), r_hi, self.ctx_ptr, d + 8);
                }
                return Some(false);
            }

            Pslldq => {
                if insn.op_kind(0) != OpKind::Register || insn.op_kind(1) != OpKind::Immediate8 { return Option::None; }
                let d = xmm_index(insn.op_register(0))?;
                let cnt = insn.immediate8() as i64;
                if cnt == 0 { return Some(false); }
                let zero = self.fb.ins().iconst(I64, 0);
                if cnt >= 16 {
                    self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d);
                    self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d + 8);
                } else if cnt >= 8 {
                    let lo = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d);
                    let r_hi = if cnt == 8 { lo } else { self.fb.ins().ishl_imm(lo, (cnt - 8) * 8) };
                    self.fb.ins().store(MemFlags::trusted(), zero, self.ctx_ptr, d);
                    self.fb.ins().store(MemFlags::trusted(), r_hi, self.ctx_ptr, d + 8);
                } else {
                    let lo = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d);
                    let hi = self.fb.ins().load(I64, MemFlags::trusted(), self.ctx_ptr, d + 8);
                    let bits = cnt * 8;
                    let r_lo = self.fb.ins().ishl_imm(lo, bits);
                    let hi_sh = self.fb.ins().ishl_imm(hi, bits);
                    let lo_carry = self.fb.ins().ushr_imm(lo, 64 - bits);
                    let r_hi = self.fb.ins().bor(hi_sh, lo_carry);
                    self.fb.ins().store(MemFlags::trusted(), r_lo, self.ctx_ptr, d);
                    self.fb.ins().store(MemFlags::trusted(), r_hi, self.ctx_ptr, d + 8);
                }
                return Some(false);
            }

            _ => return Option::None,
        }
    }

    fn lift_lock_xchg(&mut self, insn: &Instruction, bits: u32) -> Option<bool> {
        let (mem_op, reg_op) = if insn.op_kind(0) == OpKind::Memory { (0, 1) } else { (1, 0) };
        let _ = mem_op;
        let ea = self.compute_ea(insn)?;
        let (rv, _) = self.read_op(insn, reg_op, Some(bits))?;
        let old = self.fb.ins().atomic_rmw(ty_for_bits(bits)?, MemFlags::new(), AtomicRmwOp::Xchg, ea, rv);
        self.write_op(insn, reg_op, old)?;
        Some(false)
    }

    /// Lift LOCK-prefixed x86-64 atomic instructions to real ARM64 LSE hardware atomics!
    fn lift_lock_insn(&mut self, insn: &Instruction) -> Option<bool> {
        use Mnemonic::*;
        let bits = self.op_bits(insn, 0)?;
        let ty = ty_for_bits(bits)?;
        if insn.op_kind(0) != OpKind::Memory {
            return None;
        }
        let ea = self.compute_ea(insn)?;
        match insn.mnemonic() {
            Cmpxchg => {
                let acc_reg = match bits {
                    8 => Register::AL,
                    16 => Register::AX,
                    32 => Register::EAX,
                    64 => Register::RAX,
                    _ => return Option::None,
                };
                let (expected, _) = self.read_reg(acc_reg)?;
                let (desired, _) = self.read_op(insn, 1, Some(bits))?;
                let old = self.fb.ins().atomic_cas(MemFlags::new(), ea, expected, desired);
                let eq = self.fb.ins().icmp(IntCC::Equal, old, expected);
                // If mismatch, write old into RAX/EAX/AX/AL
                let new_acc = self.fb.ins().select(eq, expected, old);
                self.write_reg(acc_reg, new_acc)?;
                let diff = self.fb.ins().isub(expected, old);
                self.update_flags_sub(expected, old, diff, true);
                Some(false)
            }
            Xadd => {
                let (src, _) = self.read_op(insn, 1, Some(bits))?;
                let old = self.fb.ins().atomic_rmw(ty, MemFlags::new(), AtomicRmwOp::Add, ea, src);
                self.write_op(insn, 1, old)?;
                let res = self.fb.ins().iadd(old, src);
                self.update_flags_add(old, src, res, true);
                Some(false)
            }
            Xchg => self.lift_lock_xchg(insn, bits),
            Add => {
                let (src, _) = self.read_op(insn, 1, Some(bits))?;
                let old = self.fb.ins().atomic_rmw(ty, MemFlags::new(), AtomicRmwOp::Add, ea, src);
                let res = self.fb.ins().iadd(old, src);
                self.update_flags_add(old, src, res, true);
                Some(false)
            }
            Sub => {
                let (src, _) = self.read_op(insn, 1, Some(bits))?;
                let old = self.fb.ins().atomic_rmw(ty, MemFlags::new(), AtomicRmwOp::Sub, ea, src);
                let res = self.fb.ins().isub(old, src);
                self.update_flags_sub(old, src, res, true);
                Some(false)
            }
            Inc => {
                let one = self.fb.ins().iconst(ty, 1);
                let old = self.fb.ins().atomic_rmw(ty, MemFlags::new(), AtomicRmwOp::Add, ea, one);
                let res = self.fb.ins().iadd(old, one);
                self.update_flags_add(old, one, res, false);
                Some(false)
            }
            Dec => {
                let one = self.fb.ins().iconst(ty, 1);
                let old = self.fb.ins().atomic_rmw(ty, MemFlags::new(), AtomicRmwOp::Sub, ea, one);
                let res = self.fb.ins().isub(old, one);
                self.update_flags_sub(old, one, res, false);
                Some(false)
            }
            Or => {
                let (src, _) = self.read_op(insn, 1, Some(bits))?;
                let old = self.fb.ins().atomic_rmw(ty, MemFlags::new(), AtomicRmwOp::Or, ea, src);
                let res = self.fb.ins().bor(old, src);
                self.update_flags_logic(res);
                Some(false)
            }
            And => {
                let (src, _) = self.read_op(insn, 1, Some(bits))?;
                let old = self.fb.ins().atomic_rmw(ty, MemFlags::new(), AtomicRmwOp::And, ea, src);
                let res = self.fb.ins().band(old, src);
                self.update_flags_logic(res);
                Some(false)
            }
            Xor => {
                let (src, _) = self.read_op(insn, 1, Some(bits))?;
                let old = self.fb.ins().atomic_rmw(ty, MemFlags::new(), AtomicRmwOp::Xor, ea, src);
                let res = self.fb.ins().bxor(old, src);
                self.update_flags_logic(res);
                Some(false)
            }
            _ => None,
        }
    }
}

pub fn compile_block(
    isa: &dyn cranelift_codegen::isa::TargetIsa,
    cl_ctx: &mut ClContext,
    fb_ctx: &mut FunctionBuilderContext,
    rip: u64,
    code_slice: &[u8],
) -> Result<LiftOutcome, String> {
    let mut decoder = Decoder::with_ip(64, code_slice, rip, DecoderOptions::NONE);
    let mut insns = Vec::with_capacity(MAX_BLOCK_INSNS);
    let mut insn = Instruction::default();

    while insns.len() < MAX_BLOCK_INSNS && decoder.can_decode() {
        decoder.decode_out(&mut insn);
        if insn.is_invalid() {
            break;
        }
        insns.push(insn);
        // Stop collecting at block-ending control flow
        if matches!(
            insn.mnemonic(),
            Mnemonic::Jmp
                | Mnemonic::Call
                | Mnemonic::Ret
                | Mnemonic::Jo | Mnemonic::Jno | Mnemonic::Jb | Mnemonic::Jae
                | Mnemonic::Je | Mnemonic::Jne | Mnemonic::Jbe | Mnemonic::Ja
                | Mnemonic::Js | Mnemonic::Jns | Mnemonic::Jp | Mnemonic::Jnp
                | Mnemonic::Jl | Mnemonic::Jge | Mnemonic::Jle | Mnemonic::Jg
        ) {
            break;
        }
    }

    if insns.is_empty() {
        return Ok(LiftOutcome::Fallback(0));
    }

    cl_ctx.clear();
    let mut sig = Signature::new(CallConv::SystemV);
    sig.params.push(AbiParam::new(I64)); // ctx_ptr: *mut GalvanCraneliftContext
    sig.returns.push(AbiParam::new(I32)); // exit_code
    cl_ctx.func.signature = sig;
    cl_ctx.func.name = UserFuncName::user(0, (rip & 0xFFFF_FFFF) as u32);

    let mut lifted_count = 0usize;
    let mut first_fb_mnemonic = 0u32;
    let mut terminated = false;

    {
        let mut fb = FunctionBuilder::new(&mut cl_ctx.func, fb_ctx);
        let entry = fb.create_block();
        fb.append_block_params_for_function_params(entry);
        fb.switch_to_block(entry);
        fb.seal_block(entry);

        let ctx_ptr = fb.block_params(entry)[0];
        let flags_var = Variable::from_u32(0);
        fb.declare_var(flags_var, I64);
        let init_flags = fb.ins().load(I64, MemFlags::trusted(), ctx_ptr, OFF_RFLAGS);
        fb.def_var(flags_var, init_flags);

        let mut lifter = BlockLifter { fb, ctx_ptr, flags_var };

        for ins in &insns {
            match lifter.lift_insn(ins) {
                Some(true) => {
                    lifted_count += 1;
                    terminated = true;
                    break;
                }
                Some(false) => {
                    lifted_count += 1;
                }
                None => {
                    first_fb_mnemonic = ins.mnemonic() as u32;
                    break;
                }
            }
        }

        if lifted_count == 0 {
            // Abandon empty function cleanly
            let dummy = lifter.fb.ins().iconst(I32, GALVAN_CL_EXIT_FALLBACK_STEP as i64);
            lifter.fb.ins().return_(&[dummy]);
            lifter.fb.finalize();
            return Ok(LiftOutcome::Fallback(first_fb_mnemonic));
        }

        if !terminated {
            let next_rip = insns[lifted_count - 1].next_ip();
            lifter.finish_block_imm(next_rip);
        }

        lifter.fb.finalize();
    }

    let compiled = cl_ctx
        .compile(isa, &mut Default::default())
        .map_err(|e| format!("cranelift compile error @ 0x{rip:x}: {e:?}"))?;

    Ok(LiftOutcome::Compiled(compiled.code_buffer().to_vec()))
}

#[cfg(test)]
mod tests {
    use super::*;
    use cranelift_codegen::isa;
    use cranelift_codegen::settings::{self, Configurable};
    use target_lexicon::Triple;

    fn make_arm64_isa() -> std::sync::Arc<dyn isa::TargetIsa> {
        let mut fb = settings::builder();
        fb.set("opt_level", "speed").unwrap();
        fb.set("is_pic", "true").unwrap();
        fb.set("enable_verifier", "true").unwrap();
        let triple: Triple = "aarch64-unknown-linux-gnu".parse().unwrap();
        let mut ib = isa::lookup(triple).unwrap();
        let _ = ib.enable("has_lse");
        ib.finish(settings::Flags::new(fb)).unwrap()
    }

    #[test]
    fn test_all_major_x64_categories_compile_cleanly() {
        let isa = make_arm64_isa();
        let mut cl_ctx = ClContext::new();
        let mut fb_ctx = FunctionBuilderContext::new();

        // Real x86-64 machine code snippets covering GPR, flags, SETcc, CMOVcc, Jcc, SSE, LOCK LSE atomics
        let cases: &[(&str, &[u8])] = &[
            ("prologue_alu_setcc_ret", &[
                0x55,                         // push rbp
                0x48, 0x89, 0xE5,             // mov rbp, rsp
                0x48, 0x83, 0xEC, 0x20,       // sub rsp, 0x20
                0x48, 0x85, 0xC9,             // test rcx, rcx
                0x0F, 0x94, 0xC0,             // sete al
                0x0F, 0x95, 0xC2,             // setne dl
                0x0F, 0x9F, 0xC1,             // setg cl
                0x48, 0x0F, 0x45, 0xC2,       // cmovne rax, rdx
                0x48, 0x0F, 0xB6, 0xC0,       // movzx rax, al
                0x48, 0x63, 0xD2,             // movsxd rdx, edx
                0x48, 0x8D, 0x44, 0x8A, 0x10, // lea rax, [rdx + rcx*4 + 0x10]
                0x48, 0xC1, 0xE0, 0x03,       // shl rax, 3
                0x48, 0xC1, 0xF8, 0x02,       // sar rax, 2
                0x48, 0xC1, 0xE8, 0x01,       // shr rax, 1
                0x48, 0x83, 0xC4, 0x20,       // add rsp, 0x20
                0x5D,                         // pop rbp
                0xC3,                         // ret
            ]),
            ("sse_float_ucomiss_jcc", &[
                0x0F, 0x57, 0xC0,             // xorps xmm0, xmm0
                0xF3, 0x0F, 0x58, 0xC1,       // addss xmm0, xmm1
                0xF3, 0x0F, 0x59, 0xC2,       // mulss xmm0, xmm2
                0xF3, 0x0F, 0x2A, 0xC8,       // cvtsi2ss xmm1, eax
                0xF3, 0x0F, 0x2C, 0xC0,       // cvttss2si eax, xmm0
                0x0F, 0x2E, 0xC1,             // ucomiss xmm0, xmm1
                0x7A, 0x05,                   // jp +5
            ]),
            ("lock_lse_atomics", &[
                0xF0, 0x48, 0x0F, 0xB1, 0x11, // lock cmpxchg [rcx], rdx
                0xF0, 0x48, 0x0F, 0xC1, 0x01, // lock xadd [rcx], rax
                0xF0, 0x48, 0xFF, 0x01,       // lock inc qword ptr [rcx]
                0xF0, 0x48, 0xFF, 0x09,       // lock dec qword ptr [rcx]
                0xF0, 0x83, 0x01, 0x01,       // lock add dword ptr [rcx], 1
                0x48, 0x87, 0x01,             // xchg [rcx], rax (implicit lock)
                0xC3,                         // ret
            ]),
            ("gs_teb_read", &[
                0x65, 0x48, 0x8B, 0x04, 0x25, 0x30, 0x00, 0x00, 0x00, // mov rax, gs:[0x30]
                0xC3,
            ]),
            ("ue5_packed_simd_lwc_vectors", &[
                0x66, 0x0F, 0x15, 0xC1,       // unpckhpd xmm0, xmm1
                0x66, 0x0F, 0x14, 0xC1,       // unpcklpd xmm0, xmm1
                0x66, 0x0F, 0x73, 0xD8, 0x04, // psrldq xmm0, 4
                0x66, 0x0F, 0x73, 0xF8, 0x08, // pslldq xmm0, 8
                0x0F, 0x58, 0xC1,             // addps xmm0, xmm1
                0x0F, 0x59, 0xC2,             // mulps xmm0, xmm2
                0x66, 0x0F, 0x58, 0xC1,       // addpd xmm0, xmm1
                0x66, 0x0F, 0x59, 0xC2,       // mulpd xmm0, xmm2
                0x0F, 0xC6, 0xC1, 0xE4,       // shufps xmm0, xmm1, 0xE4
                0x66, 0x0F, 0x70, 0xC1, 0x1B, // pshufd xmm0, xmm1, 0x1B
                0xF3, 0x0F, 0x2D, 0xC0,       // cvtss2si eax, xmm0
                0xF2, 0x0F, 0x2D, 0xC0,       // cvtsd2si eax, xmm0
                0xC3,                         // ret
            ]),
            ("bitstream_cl_shifts_adc_bitops", &[
                0x48, 0xD3, 0xE0,             // shl rax, cl
                0x48, 0xD3, 0xE8,             // shr rax, cl
                0x48, 0xD3, 0xF8,             // sar rax, cl
                0x48, 0xC1, 0xC0, 0x07,       // rol rax, 7
                0x48, 0xC1, 0xC8, 0x05,       // ror rax, 5
                0x48, 0x11, 0xD0,             // adc rax, rdx
                0x48, 0x19, 0xD0,             // sbb rax, rdx
                0x48, 0x0F, 0xA3, 0xD0,       // bt rax, rdx
                0xF3, 0x48, 0x0F, 0xBC, 0xC0, // tzcnt rax, rax
                0xF3, 0x48, 0x0F, 0xBD, 0xC0, // lzcnt rax, rax
                0xF3, 0x48, 0x0F, 0xB8, 0xC0, // popcnt rax, rax
                0x48, 0x0F, 0xBC, 0xC0,       // bsf rax, rax
                0x48, 0x0F, 0xBD, 0xC0,       // bsr rax, rax
                0xF8,                         // clc
                0xF9,                         // stc
                0xC3,                         // ret
            ]),
        ];

        for (name, bytes) in cases {
            let res = compile_block(isa.as_ref(), &mut cl_ctx, &mut fb_ctx, 0x140001000, bytes)
                .unwrap_or_else(|e| panic!("failed {name}: {e}"));
            match res {
                LiftOutcome::Compiled(code) => assert!(!code.is_empty(), "{name} empty"),
                LiftOutcome::Fallback(m) => panic!("{name} unexpectedly fell back on mnemonic {m}"),
            }
        }
    }
}
