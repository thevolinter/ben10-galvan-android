#!/usr/bin/env python3
"""Ahead-of-time x86-64 -> C lifter & Win64 IAT shim generator for Galvan-Win64-Shipping.exe."""
import argparse, json, os, struct

REG64 = {'rax','rcx','rdx','rbx','rsp','rbp','rsi','rdi','r8','r9','r10','r11','r12','r13','r14','r15'}

def generate_import_stubs(imports_json_path, out_c_path):
    with open(imports_json_path) as f:
        imp = json.load(f)
    lines = [
        '#include "cpu.h"',
        '#include "dispatch.h"',
        '#include <stdio.h>',
        '',
    ]
    reg = ['void galvan_register_all_import_stubs(uint64_t base) {']
    idx = 0
    for dll, syms in imp.items():
        clean_dll = ''.join(c if c.isalnum() else '_' for c in dll)
        for s in syms:
            clean_s = ''.join(c if c.isalnum() else '_' for c in s)
            fn = f'imp_{clean_dll}__{clean_s}_{idx}'
            lines.append(f'static void {fn}(GalvanCpuContext *ctx) {{')
            lines.append(f'    fprintf(stderr, "[UNIMPL IMPORT] {dll}!{s}\n");')
            lines.append('    ctx->rax = 0;')
            lines.append('}')
            reg.append(f'    galvan_dispatch_register(base + 0x{idx*8:x}ULL, {fn}, "{dll}!{s}");')
            idx += 1
    reg.append('}')
    with open(out_c_path, 'w') as f:
        f.write('\n'.join(lines + [''] + reg) + '\n')
    print(f"Generated {idx} typed Win64 import stubs -> {out_c_path}")

def lift_instruction(ins):
    m = ins.mnemonic
    ops = [o.strip() for o in ins.op_str.split(',')] if ins.op_str else []
    if m == 'nop':
        return '/* nop */'
    if m == 'ret':
        return 'return;'
    if m == 'xor' and len(ops) == 2 and ops[0] == ops[1] and ops[0] in REG64:
        return f'ctx->{ops[0]} = 0; ctx->rflags |= FLAG_ZF;'
    if m == 'mov' and len(ops) == 2 and ops[0] in REG64 and ops[1] in REG64:
        return f'ctx->{ops[0]} = ctx->{ops[1]};'
    if m == 'add' and len(ops) == 2 and ops[0] in REG64 and ops[1] in REG64:
        return f'ctx->{ops[0]} += ctx->{ops[1]};'
    if m == 'sub' and len(ops) == 2 and ops[0] in REG64 and ops[1] in REG64:
        return f'ctx->{ops[0]} -= ctx->{ops[1]};'
    if m == 'push' and len(ops) == 1 and ops[0] in REG64:
        return f'ctx->rsp -= 8; *(uint64_t *)(uintptr_t)ctx->rsp = ctx->{ops[0]};'
    if m == 'pop' and len(ops) == 1 and ops[0] in REG64:
        return f'ctx->{ops[0]} = *(uint64_t *)(uintptr_t)ctx->rsp; ctx->rsp += 8;'
    return f'/* TODO lift: {m} {ins.op_str} @ 0x{ins.address:x} */'

def main():
    ap = argparse.ArgumentParser()
    ap.add_argument('--imports', help='Path to imports_report.json to emit all 1,057 Win64 import stubs')
    ap.add_argument('--out', default='build/recomp')
    args = ap.parse_args()
    os.makedirs(args.out, exist_ok=True)
    if args.imports:
        generate_import_stubs(args.imports, os.path.join(args.out, 'import_stubs.c'))

if __name__ == '__main__':
    main()
