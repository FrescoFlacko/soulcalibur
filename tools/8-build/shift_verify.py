#!/usr/bin/env python3
"""Relocatability test (`make shift`): link the matching build at two other addresses. Stdlib only.

    python3 tools/8-build/shift_verify.py [--shifts 0x20,0x40] [--asm-override DIR] [--kept FILE] [--strict]

Links the full executable three times from the objects of the newest build (wibo or Kodachi):
  1. base   (+0x00): must match orig/1ST_READ.BIN byte for byte.
  2. shift1 (+0x20): moves section P and every `define` in [BASE, END) by +0x20.
  3. shift2 (+0x40): moves section P and every `define` in [BASE, END) by +0x40.

SoulCalibur's variables are inside the image (the zero fill 8c247480-8c3923c0, docs/image.md) and nothing in it
points past its end, so the image and its BSS are one region and move together.

Then compares every 4-byte aligned word of the three images:
  - It must move by exactly (+S1, +S2) or stay the same; anything else is a bad delta and fails.
  - A word that stays and reads as an address in [BASE, END) (top byte 0C, 8C or AC) is listed in
    <out>/fixed.txt. With --strict each of them needs a row in --kept, and each row there must be used.
"""
import argparse
import bisect
import json
import os
import re
import struct
import sys
from collections import Counter

_TOOLS_DIR = os.path.normpath(os.path.join(os.path.dirname(os.path.abspath(__file__)), '..'))
if _TOOLS_DIR not in sys.path:
    sys.path.insert(0, _TOOLS_DIR)
import toolpath  # noqa: E402,F401
import wibo  # noqa: E402


def find_sdk_tools():
    sdk_path = os.environ.get('SDK_PATH', '')
    if not sdk_path and os.path.isfile('.env'):
        for line in open('.env'):
            line = line.strip()
            if line.startswith('SDK_PATH='):
                sdk_path = line.split('=', 1)[1].strip().strip('"').strip("'")
                break
    if not sdk_path:
        sys.exit('[ERROR] SDK_PATH not set and not found in .env')
    sdk_path = os.path.realpath(sdk_path)
    tools = {}
    for root, _, files in os.walk(sdk_path):
        for fn in files:
            low = fn.lower()
            if low in ('lnk.exe', 'elf2bin.exe', 'asmsh.exe'):
                tools.setdefault(low[:-4], os.path.join(root, fn))
        if len(tools) == 3:
            break
    for need in ('lnk', 'elf2bin'):
        if need not in tools:
            sys.exit(f'[ERROR] {need}.exe not found under {sdk_path}')
    return tools


def latest_link():
    """The link script of the newest build: build.sh's own (build/obj/) or the Kodachi backend's (build/kodachi/obj/)."""
    links = [(os.path.getmtime(elf), sub) for elf, sub in (('build/out.elf', 'build/link.sub'),
                                                           ('build/kodachi/out.elf', 'build/kodachi/link.sub'))
             if os.path.isfile(elf) and os.path.isfile(sub)]
    if not links:
        sys.exit('[ERROR] no linked build found; run bash build.sh first')
    return max(links)[1]


def parse_link_sub(path):
    inputs = []
    defines = []
    def_re = re.compile(r'^define\s+([^\s(]+)\(([0-9A-Fa-f]+)\)\s*$')
    for raw in open(path):
        line = raw.strip()
        if line.startswith('input '):
            inputs.append(line.split(None, 1)[1])
        else:
            m = def_re.match(line)
            if m:
                defines.append((m.group(1), int(m.group(2), 16)))
    return inputs, defines


CANON = 0x8C000000           # the cached view the image is linked in; 0C and AC are the same memory


def canonical(val):
    return (val & 0x1FFFFFFF) | CANON


def in_image_region(val, base, end):
    top = (val >> 24) & 0xFF
    if top not in (0x0C, 0x8C, 0xAC):
        return False
    return base <= canonical(val) < end


def link_at(tools, out_dir, tag, base, end, shift, inputs, defines, env):
    os.makedirs(out_dir, exist_ok=True)
    sub_path = os.path.join(out_dir, f'{tag}.sub')
    elf_rel = os.path.join(out_dir, f'{tag}.elf').replace('/', '\\')
    elf_path = os.path.join(out_dir, f'{tag}.elf')
    bin_path = os.path.join(out_dir, f'{tag}.bin')
    map_rel = os.path.join(out_dir, f'{tag}.map').replace('/', '\\')

    for p in (elf_path, bin_path):
        if os.path.exists(p):
            os.remove(p)

    start_addr = base + shift
    lines = [
        'elf',
        f'start P({start_addr:08X})',
        f'output {elf_rel}',
        f'print {map_rel}',
    ]
    for inp in inputs:
        lines.append(f'input {inp}')
    for sym, addr in defines:
        if shift and in_image_region(addr, base, end):
            lines.append(f'define {sym}(0{addr + shift:08X})')   # lnk reads a hex value that starts with a letter as a name
        else:
            lines.append(f'define {sym}(0{addr:08X})')
    lines.append('exit')
    with open(sub_path, 'w') as f:
        f.write('\n'.join(lines) + '\n')

    sub_win = sub_path.replace('/', '\\')
    res = wibo.run_wibo(tools['lnk'], [f'-subcommand={sub_win}'], env=env, timeout=120)
    out = wibo.process_output(res)
    if res.returncode != 0 or 'UNDEFINED' in out.upper() or not os.path.isfile(elf_path):
        sys.stderr.write(out[-4000:] + '\n')
        sys.exit(f'[ERROR] lnk failed for {tag} (rc={res.returncode})')

    res2 = wibo.run_wibo(tools['elf2bin'], ['-s', f'{start_addr:08X}', elf_rel], env=env, timeout=60)
    out2 = wibo.process_output(res2)
    if res2.returncode != 0 or not os.path.isfile(bin_path):
        sys.stderr.write(out2[-2000:] + '\n')
        sys.exit(f'[ERROR] elf2bin failed for {tag} (rc={res2.returncode})')

    return open(bin_path, 'rb').read()


def load_metadata(base, end):
    funcs = {}
    func_ranges = []
    data_syms = {}
    for line in open('functions.txt'):
        parts = line.split()
        if not parts:
            continue
        if parts[0] == 'F':
            a, s, n = int(parts[1], 16), int(parts[2]), parts[3]
            funcs[a] = n
            func_ranges.append((a, a + s, n))
        elif parts[0] == 'D':
            a, s, n = int(parts[1], 16), int(parts[2]), parts[3]
            data_syms[a] = n
    func_ranges.sort()
    func_starts = [r[0] for r in func_ranges]

    sym_by_addr = dict(data_syms)
    if os.path.isfile('symbols.txt'):
        for line in open('symbols.txt'):
            line = line.split('#', 1)[0].strip()
            parts = line.split()
            if len(parts) == 2:
                try:
                    a = int(parts[0], 16)
                except ValueError:
                    continue
                if base <= a < end:
                    sym_by_addr.setdefault(a, parts[1])

    # Build exact piece ownership spans covering [base, end)
    # First from objects.txt (all asm pieces)
    asm_pieces = []
    for line in open('objects.txt'):
        fn = line.strip()
        if not fn:
            continue
        m = re.match(r'^([0-9a-fA-F]{8})_(.+)\.src$', fn)
        if m:
            asm_pieces.append((int(m.group(1), 16), fn))
    asm_pieces.sort()
    asm_spans = []
    for i, (a, fn) in enumerate(asm_pieces):
        nxt = asm_pieces[i + 1][0] if i + 1 < len(asm_pieces) else end
        kind = 'ASM_F' if a in funcs else 'ASM_D'
        asm_spans.append((a, nxt, kind, fn))

    # Overlay C units (code + @data) from build/units.txt
    c_spans = []
    # build.sh writes each unit's source path (any folder under src/) to build/unit_sources.txt.
    unit_src = {}
    if os.path.isfile('build/unit_sources.txt'):
        for line in open('build/unit_sources.txt'):
            parts = line.split(None, 1)
            if len(parts) == 2:
                unit_src[parts[0]] = parts[1].strip()
    if os.path.isfile('build/units.txt'):
        for line in open('build/units.txt'):
            parts = line.split()
            if not parts:
                continue
            name = parts[0]
            path = unit_src.get(name, f'src/{name}.c')
            s, e = int(parts[1], 16), int(parts[2], 16)
            c_spans.append((s, e, 'C_CODE', path))
            if len(parts) > 4 and parts[3] != '-':
                ds, de = int(parts[3], 16), int(parts[4], 16)
                c_spans.append((ds, de, 'C_DATA', f'{path} (@data)'))
    c_spans.sort()
    c_starts = [r[0] for r in c_spans]
    asm_starts = [r[0] for r in asm_spans]

    def owner_of(addr):
        idx = bisect.bisect_right(c_starts, addr) - 1
        if idx >= 0 and c_spans[idx][0] <= addr < c_spans[idx][1]:
            return c_spans[idx][2], c_spans[idx][3]
        idx = bisect.bisect_right(asm_starts, addr) - 1
        if idx >= 0 and asm_spans[idx][0] <= addr < asm_spans[idx][1]:
            return asm_spans[idx][2], asm_spans[idx][3]
        return 'UNKNOWN', 'unknown'

    def target_kind(canon):
        if canon in funcs:
            return 'FUNC_ENTRY', funcs[canon]
        if canon in sym_by_addr:
            return 'SYM_EXACT', sym_by_addr[canon]
        idx = bisect.bisect_right(func_starts, canon) - 1
        if idx >= 0 and func_ranges[idx][0] <= canon < func_ranges[idx][1]:
            return 'IN_CODE', f'{func_ranges[idx][2]}+0x{canon - func_ranges[idx][0]:x}'
        okind, oname = owner_of(canon)
        return 'IN_DATA', f'{oname}'

    return owner_of, target_kind


def load_kept(path):
    """Load audited non-pointer fixed ranges from a kept file:
    each non-comment line is: <start_hex> <end_hex> <reason...>  (or single addr <addr_hex> <reason...>)
    """
    rows = []
    if not path or not os.path.isfile(path):
        return rows
    for lineno, raw in enumerate(open(path), 1):
        line = raw.split('#', 1)[0].strip()
        if not line:
            continue
        parts = line.split(None, 2)
        if len(parts) < 2:
            sys.exit(f'[ERROR] {path}:{lineno}: malformed line')
        if re.fullmatch(r'[0-9A-Fa-f]{8}-[0-9A-Fa-f]{8}', parts[0]):
            s_hex, e_hex = parts[0].split('-')
            s, e = int(s_hex, 16), int(e_hex, 16)
            reason = line.split(None, 1)[1]
        elif len(parts) >= 3 and re.fullmatch(r'[0-9A-Fa-f]{8}', parts[1]):
            s, e = int(parts[0], 16), int(parts[1], 16)
            reason = parts[2]
        else:
            s = int(parts[0], 16)
            e = s + 4
            reason = line.split(None, 1)[1]
        rows.append((s, e, reason, f'{path}:{lineno}'))
    return rows


def main(argv=None):
    ap = argparse.ArgumentParser(description='Relocatability shift test')
    ap.add_argument('--shifts', default='0x20,0x40', help='Two hex shift amounts, default 0x20,0x40')
    ap.add_argument('--out', default='build/shift', help='Output directory, default build/shift')
    ap.add_argument('--asm-override', default='', help='Optional dir with replacement .obj files for asm pieces')
    ap.add_argument('--kept', default='', help='Optional audited non-pointer fixed ranges file')
    ap.add_argument('--strict', action='store_true',
                    help='Exit non-zero if any unkept fixed_in_image word remains')
    args = ap.parse_args(argv)

    s1, s2 = [int(x, 0) for x in args.shifts.split(',')]
    if s1 <= 0 or s2 <= 0 or s1 == s2 or (s1 % 32) or (s2 % 32):
        sys.exit('[ERROR] shifts must be two distinct positive multiples of 32 bytes')

    base = int(open('BASE').read().strip(), 16)
    orig = open('orig/1ST_READ.BIN', 'rb').read()
    end = base + len(orig)

    tools = find_sdk_tools()
    env = os.environ.copy()
    tools_bin = os.environ.get('DC_TOOLS_BIN', os.path.expanduser('~/dc-tools/bin'))
    if tools_bin not in env.get('PATH', '').split(os.pathsep) and os.path.isdir(tools_bin):
        env['PATH'] = tools_bin + os.pathsep + env.get('PATH', '')

    link_sub = latest_link()
    inputs, defines = parse_link_sub(link_sub)
    print(f'[shift] objects and symbols from {link_sub}')
    if args.asm_override:
        ov_dir = args.asm_override
        replaced = 0
        new_inputs = []
        for inp in inputs:
            bn = os.path.basename(inp.replace('\\', '/'))
            cand = os.path.join(ov_dir, bn)
            if os.path.isfile(cand):
                new_inputs.append(cand.replace('/', '\\'))
                replaced += 1
            else:
                new_inputs.append(inp)
        inputs = new_inputs
        print(f'[shift] applied {replaced} override objects from {ov_dir}')

    print(f'[shift] linking base (+0x00), shift1 (+0x{s1:x}), shift2 (+0x{s2:x}) over {len(inputs)} objects...')
    b0 = link_at(tools, args.out, 'base', base, end, 0, inputs, defines, env)
    if b0 != orig:
        first_diff = next((i for i, (x, y) in enumerate(zip(b0, orig)) if x != y), min(len(b0), len(orig)))
        sys.exit(f'[FAIL] base (+0x00) differs from orig/1ST_READ.BIN at 0x{base + first_diff:08x} '
                 f'(len {len(b0)} vs {len(orig)})')
    print(f'[shift] base (+0x00): MATCH ({len(b0):,} bytes)')

    b1 = link_at(tools, args.out, 'shift1', base, end, s1, inputs, defines, env)
    b2 = link_at(tools, args.out, 'shift2', base, end, s2, inputs, defines, env)
    if len(b1) != len(b0) or len(b2) != len(b0):
        sys.exit(f'[FAIL] shifted length changed: base={len(b0)}, shift1={len(b1)}, shift2={len(b2)}')
    print(f'[shift] shift1 (+0x{s1:x}) and shift2 (+0x{s2:x}): length invariant ({len(b0):,} bytes)')

    owner_of, target_kind = load_metadata(base, end)

    moved = 0
    fixed_other = 0
    fixed_in_image = []
    bad_deltas = []

    n_words = len(b0) // 4
    for i in range(n_words):
        off = i * 4
        w0 = struct.unpack_from('<I', b0, off)[0]
        w1 = struct.unpack_from('<I', b1, off)[0]
        w2 = struct.unpack_from('<I', b2, off)[0]
        if w1 == w0 and w2 == w0:
            if in_image_region(w0, base, end):
                addr = base + off
                canon = canonical(w0)
                okind, oname = owner_of(addr)
                tkind, tname = target_kind(canon)
                fixed_in_image.append((addr, w0, canon, okind, oname, tkind, tname))
            else:
                fixed_other += 1
        elif ((w1 - w0) & 0xFFFFFFFF) == s1 and ((w2 - w0) & 0xFFFFFFFF) == s2:
            moved += 1
        else:
            addr = base + off
            okind, oname = owner_of(addr)
            bad_deltas.append((addr, w0, w1, w2, okind, oname))

    # Check tail bytes beyond last full 4-byte word
    tail_off = n_words * 4
    if b0[tail_off:] != b1[tail_off:] or b0[tail_off:] != b2[tail_off:]:
        bad_deltas.append((base + tail_off, 0, 1, 2, 'TAIL', 'tail_bytes'))

    # Write fixed.txt
    fixed_path = os.path.join(args.out, 'fixed.txt')
    with open(fixed_path, 'w') as f:
        f.write(f'# Fixed in-image 32-bit words (not shifted by +0x{s1:x}/+0x{s2:x})\n')
        f.write(f'# Total: {len(fixed_in_image)}\n')
        for addr, w0, canon, okind, oname, tkind, tname in fixed_in_image:
            f.write(f'0x{addr:08x}  0x{w0:08x}  {okind:6s}  {tkind:10s}  {oname}  -> {tname}\n')

    # Summarize
    by_owner_kind = Counter((okind, tkind) for _, _, _, okind, _, tkind, _ in fixed_in_image)
    by_owner_file = Counter((okind, oname) for _, _, _, okind, oname, _, _ in fixed_in_image)

    print('\n=== SHIFT VERIFICATION SUMMARY ===')
    print(f'  4-byte words total:    {n_words:,}')
    print(f'  Cleanly shifted:       {moved:,}  (moved by +0x{s1:x} and +0x{s2:x})')
    print(f'  Fixed non-image:       {fixed_other:,}')
    print(f'  BAD DELTAS:            {len(bad_deltas):,}')
    print(f'  Fixed IN-IMAGE words:  {len(fixed_in_image):,}  (details -> {fixed_path})')

    if bad_deltas:
        print('\n[FAIL] BAD DELTAS (first 25):')
        for addr, w0, w1, w2, okind, oname in bad_deltas[:25]:
            print(f'  0x{addr:08x}: base=0x{w0:08x} s1=0x{w1:08x} (d1=0x{(w1-w0)&0xffffffff:x}) '
                  f's2=0x{w2:08x} (d2=0x{(w2-w0)&0xffffffff:x})  [{okind} {oname}]')

    if fixed_in_image:
        print('\n  Fixed in-image breakdown by (owner_kind, target_kind):')
        for (okind, tkind), cnt in sorted(by_owner_kind.items()):
            print(f'    {okind:6s} -> {tkind:10s}: {cnt:,}')
        print('\n  Top 20 files with fixed in-image words:')
        for (okind, oname), cnt in by_owner_file.most_common(20):
            print(f'    {cnt:5d}  [{okind:6s}] {oname}')

    # Check kept file if provided
    unkept = fixed_in_image
    if args.kept:
        kept_rows = load_kept(args.kept)
        used = set()
        unkept = []
        for item in fixed_in_image:
            addr = item[0]
            hit = next((r for r in kept_rows if r[0] <= addr < r[1]), None)
            if hit is not None:
                used.add(hit)
            else:
                unkept.append(item)
        unused = [r for r in kept_rows if r not in used]
        print(f'\n  Kept audit ({args.kept}): {len(fixed_in_image) - len(unkept)} kept, '
              f'{len(unkept)} unkept, {len(unused)} stale kept rows')
        for item in unkept[:20]:
            print(f'    UNKEPT 0x{item[0]:08x} val=0x{item[1]:08x} [{item[3]} {item[4]}] -> {item[5]} {item[6]}')
        for r in unused[:10]:
            print(f'    STALE  {r[3]}: 0x{r[0]:08x}-0x{r[1]:08x} ({r[2]})')
        if unused and args.strict:
            sys.exit(1)

    report = {
        'base': f'0x{base:08x}',
        'end': f'0x{end:08x}',
        'size': len(b0),
        'shifts': [s1, s2],
        'moved': moved,
        'fixed_other': fixed_other,
        'bad_deltas': len(bad_deltas),
        'fixed_in_image': len(fixed_in_image),
        'unkept': len(unkept),
        'breakdown': {f'{ok}:{tk}': cnt for (ok, tk), cnt in sorted(by_owner_kind.items())},
    }
    with open(os.path.join(args.out, 'report.json'), 'w') as f:
        json.dump(report, f, indent=2)

    if bad_deltas:
        sys.exit(1)
    if args.strict and unkept:
        sys.exit(1)


if __name__ == '__main__':
    main()
