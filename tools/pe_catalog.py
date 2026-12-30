#!/usr/bin/env python3
"""PE32+ analyzer for Galvan-Win64-Shipping.exe (modeled on openwse2/tools/pe_catalog.py).
Extracts sections, exact Win64 .pdata RUNTIME_FUNCTION boundaries, and every Win64 DLL/API import.
"""
import argparse, json, os, struct

def rva_to_offset(sections, rva):
    for s in sections:
        va = s['virtual_address']
        sz = max(s['virtual_size'], s['raw_size'])
        if va <= rva < va + sz:
            return s['raw_offset'] + (rva - va)
    return None

def read_cstr(buf, off):
    end = buf.find(b'\x00', off)
    return buf[off:end].decode('ascii', errors='replace') if end != -1 else ''

def analyze_pe64(exe_path, out_dir):
    with open(exe_path, 'rb') as f:
        data = f.read()

    if data[:2] != b'MZ':
        raise ValueError("Not a valid MZ/PE executable")
    pe_off = struct.unpack_from('<I', data, 0x3C)[0]
    if data[pe_off:pe_off+4] != b'PE\x00\x00':
        raise ValueError("Missing PE signature")

    machine, num_sec, _, _, _, opt_size, _ = struct.unpack_from('<HHIIIHH', data, pe_off + 4)
    if machine != 0x8664:
        raise ValueError(f"Expected x86-64 (0x8664), got 0x{machine:04x}")

    opt_off = pe_off + 24
    magic = struct.unpack_from('<H', data, opt_off)[0]
    if magic != 0x20B:
        raise ValueError("Not a PE32+ (64-bit) image")

    entry_rva = struct.unpack_from('<I', data, opt_off + 16)[0]
    image_base = struct.unpack_from('<Q', data, opt_off + 24)[0]
    size_of_image = struct.unpack_from('<I', data, opt_off + 56)[0]
    num_dirs = struct.unpack_from('<I', data, opt_off + 108)[0]

    dirs = []
    for i in range(min(num_dirs, 16)):
        rva, sz = struct.unpack_from('<II', data, opt_off + 112 + i * 8)
        dirs.append((rva, sz))

    sec_off = opt_off + opt_size
    sections = []
    for i in range(num_sec):
        o = sec_off + i * 40
        name = data[o:o+8].rstrip(b'\x00').decode('ascii', errors='replace')
        vsize, va, rsize, roff, _, _, _, _, chars = struct.unpack_from('<IIIIIIHHI', data, o + 8)
        sections.append({
            'name': name, 'virtual_size': vsize, 'virtual_address': va,
            'raw_size': rsize, 'raw_offset': roff, 'characteristics': hex(chars)
        })

    # .pdata RUNTIME_FUNCTION entries (exact Win64 function table)
    functions = []
    if len(dirs) > 3 and dirs[3][0] and dirs[3][1]:
        pdata_off = rva_to_offset(sections, dirs[3][0])
        if pdata_off is not None:
            cnt = dirs[3][1] // 12
            for i in range(cnt):
                b, e, u = struct.unpack_from('<III', data, pdata_off + i * 12)
                if b and e > b:
                    functions.append({
                        'va': hex(image_base + b),
                        'rva': b,
                        'size': e - b,
                        'name': f'sub_{image_base + b:x}'
                    })

    # Import table
    imports = {}
    if len(dirs) > 1 and dirs[1][0]:
        imp_off = rva_to_offset(sections, dirs[1][0])
        if imp_off is not None:
            pos = imp_off
            while pos + 20 <= len(data):
                ilt_rva, _, _, name_rva, iat_rva = struct.unpack_from('<IIIII', data, pos)
                if name_rva == 0 and iat_rva == 0:
                    break
                name_off = rva_to_offset(sections, name_rva)
                dll = read_cstr(data, name_off) if name_off else f'unknown_{name_rva:x}'
                thunk_rva = ilt_rva or iat_rva
                thunk_off = rva_to_offset(sections, thunk_rva)
                syms = []
                if thunk_off is not None:
                    tpos = thunk_off
                    while tpos + 8 <= len(data):
                        val = struct.unpack_from('<Q', data, tpos)[0]
                        if val == 0:
                            break
                        if val & (1 << 63):
                            syms.append(f'ordinal_{val & 0xFFFF}')
                        else:
                            hint_off = rva_to_offset(sections, val & 0x7FFFFFFF)
                            if hint_off is not None:
                                syms.append(read_cstr(data, hint_off + 2))
                        tpos += 8
                imports[dll] = syms
                pos += 20

    os.makedirs(out_dir, exist_ok=True)
    summary = {
        'image_base': hex(image_base),
        'entry_va': hex(image_base + entry_rva),
        'size_of_image_mb': round(size_of_image / (1024 * 1024), 2),
        'sections': sections,
        'function_count': len(functions),
        'import_dll_count': len(imports),
        'import_symbol_count': sum(len(v) for v in imports.values()),
    }
    with open(os.path.join(out_dir, 'summary.json'), 'w') as f:
        json.dump(summary, f, indent=2)
    with open(os.path.join(out_dir, 'function_map.json'), 'w') as f:
        json.dump(functions, f)
    with open(os.path.join(out_dir, 'imports_report.json'), 'w') as f:
        json.dump(imports, f, indent=2)

    print(f"Analyzed {exe_path}: {len(functions)} Win64 functions, {len(imports)} DLLs ({summary['import_symbol_count']} imports)")
    return summary

if __name__ == '__main__':
    ap = argparse.ArgumentParser()
    ap.add_argument('exe', help='Path to Galvan-Win64-Shipping.exe')
    ap.add_argument('--out', default='build/analysis')
    args = ap.parse_args()
    analyze_pe64(args.exe, args.out)
