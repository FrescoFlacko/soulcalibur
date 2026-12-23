#!/usr/bin/env python3
"""Link the sh-elf-gcc Dreamcast image: build/dc/1ST_READ.BIN (+ .elf, .map, link_report.json).

    python3 tools/dc_gcc_link.py --objects <gcc objects...> --pieces build/dc/asm [--lib libsh4zam.a ...]

Input: build/dc/layout.json (tools/dc_asm2gas.py: the fixed pieces at their retail addresses, the holes,
the entry stubs, the symbols.txt aliases), the assembled fixed pieces (build/dc/asm/*.o) and every gcc
object (all C units built with -ffunction-sections -fdata-sections, dc/dc_runtime.o, dc/dc_sh4zam_glue.o).

  1. Every allocatable section of every gcc object is packed into the holes, largest first, first fit,
     each at its own alignment; a hole that starts at an entry stub begins with the stub (build/dc/gen/
     dc_stubs.S: push R0, load f's address, jmp, pop R0 in the delay slot). A reserve at the end of the
     largest hole (DC_LINK_RESERVE, default 1 KB) takes whatever the archives contribute (libsh4zam.a,
     libgcc.a), through the linker script's catch-all.
  2. build/dc/layout.ld is written: one output section per fixed piece at its retail address, one per
     hole with its sections named file by file, an ASSERT per hole that it did not overflow; and
     build/dc/symbols.ld: every symbols.txt global as PROVIDE(_name = address) (asm and BSS addresses do
     not move), the aliases for those that name a C function entry. dc/dc.ld includes both.
  3. sh-elf-ld links with --orphan-handling=error (a section the script does not place stops the link),
     undefined symbols are errors, overlapping sections are errors; sh-elf-objcopy -O binary writes
     build/dc/1ST_READ.BIN from the load address (BASE).
  4. Checks: the image is no longer than the retail one and every fixed piece is byte-identical to
     orig/1ST_READ.BIN except its pointer words to C functions, each of which must now hold that function's
     new address (top bits kept); the boot code is at 0x8C010000, where IP.BIN jumps;
     no function waits in a loop it cannot leave (endless_loops).
"""
import argparse
import json
import os
import re
import struct
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
# Same choice as dc/Makefile: $SH_ELF, else ~/dc-tools/sh-elf if present, else the one `make toolchain` builds.
SH_ELF = os.environ.get('SH_ELF') or next(
    (p for p in (os.path.expanduser('~/dc-tools/sh-elf'),) if os.path.isdir(p)), str(ROOT / 'tools' / 'sh-elf'))
OUT = 'build/dc'
RESERVE = int(os.environ.get("DC_LINK_RESERVE", "0x400"), 0)         # bytes kept for archive members (libgcc/libsh4zam: ~100 today) at the end of the largest hole


def tool(name):
    return os.path.join(SH_ELF, 'bin', 'sh-elf-' + name)


SEC_RE = re.compile(r'^\s*\[\s*\d+\]\s+(\S+)\s+(\S+)\s+[0-9a-f]+\s+[0-9a-f]+\s+([0-9a-f]+)\s+[0-9a-f]+\s+(\S*)\s+\d+\s+\d+\s+(\d+)\s*$')


def sections_of(obj):
    """[(name, size, align, nobits)] of the allocatable, non-empty sections of an object."""
    r = subprocess.run([tool('readelf'), '-S', '-W', obj], capture_output=True, text=True, check=True)
    out = []
    for line in r.stdout.splitlines():
        m = SEC_RE.match(line)
        if not m:
            continue
        name, typ, size, flags, align = m.group(1), m.group(2), int(m.group(3), 16), m.group(4), int(m.group(5))
        if 'A' not in flags or size == 0:
            continue
        out.append((name, size, max(align, 1), typ == 'NOBITS'))
    return out


def defined_functions(obj):
    r = subprocess.run([tool('nm'), '--defined-only', obj], capture_output=True, text=True, check=True)
    return {p[2] for p in (l.split() for l in r.stdout.splitlines()) if len(p) == 3 and p[1] in 'Tt'}


def align_up(x, a):
    return (x + a - 1) // a * a


def pack(holes, items, reserve_hole):
    """First-fit decreasing. holes: [{'start','end','cursor','items'}]; items: [(obj, sec, size, align)]."""
    unplaced = []
    for it in sorted(items, key=lambda it: (-it[2], it[0], it[1])):
        _o, _s, size, al = it
        for h in holes:
            limit = h['end'] - (RESERVE if h is reserve_hole else 0)
            c = align_up(h['cursor'], al)
            if c + size <= limit:
                h['items'].append(it)
                h['cursor'] = c + size
                break
        else:
            unplaced.append(it)
    return unplaced


def ld_quote(path):
    return path if re.fullmatch(r'[\w./+-]+', path) else '"' + path + '"'


# Functions whose C has a loop without an end (`while (1);` after a fatal error, retry until the disc is back): the
# retail code has the same ones. Any other loop that cannot end is a wait whose test gcc read only once.
ENDLESS = (0x8C041980, 0x8C223470, 0x8C23A7A2)     # render_init_display, kmiDefaultFatalErrorCallback, kmiInitializeDevice


def endless_loops(image, base, functions):
    """{name: address} of functions [(address, size, name)] with code from which no return, jump out or exit of
    the function can be reached."""
    def after(pc):
        w = struct.unpack_from('<H', image, pc - base)[0]
        top, high = w >> 12, w >> 8
        if top == 0xA:
            return [pc + 4 + 2 * ((w & 0xFFF ^ 0x800) - 0x800)]
        if high in (0x89, 0x8B, 0x8D, 0x8F):
            return [pc + 4 + 2 * ((w & 0xFF ^ 0x80) - 0x80), pc + (4 if high > 0x8B else 2)]
        if w in (0x000B, 0x002B) or w & 0xF0FF in (0x402B, 0x0023):         # rts, rte, jmp, braf
            return [None]
        return [pc + (4 if top == 0xB or w & 0xF0FF in (0x400B, 0x0003) else 2)]   # bsr, jsr, bsrf: + delay slot

    found = {}
    for start, size, name in functions:
        nodes, before, todo = set(), {}, [start]
        while todo:
            pc = todo.pop()
            if pc in nodes:
                continue
            nodes.add(pc)
            for nxt in after(pc) if start <= pc < start + size else [None]:
                before.setdefault(nxt, []).append(pc)
                if nxt is not None:
                    todo.append(nxt)
        ends, todo = set(), [None]
        while todo:
            for pc in before.get(todo.pop(), []):
                if pc not in ends:
                    ends.add(pc)
                    todo.append(pc)
        if nodes - ends:
            found[name] = min(nodes - ends)
    return found


def main(argv=None):
    ap = argparse.ArgumentParser(description='Link build/dc/1ST_READ.BIN from gcc objects and the fixed asm pieces.')
    ap.add_argument('--root', default=str(ROOT))
    ap.add_argument('--objects', nargs='+', required=True, help='gcc objects (C units, runtime, glue)')
    ap.add_argument('--objects-file', help='file with more gcc objects, one per line')
    ap.add_argument('--pieces', default=f'{OUT}/asm', help='assembled fixed pieces (<piece>.o)')
    ap.add_argument('--lib', action='append', default=[], help='archives for the catch-all (libsh4zam.a, libgcc.a)')
    ap.add_argument('--script', default='dc/dc.ld')
    ap.add_argument('--out', default=OUT)
    args = ap.parse_args(argv)
    root = Path(args.root)
    os.chdir(root)
    out = Path(args.out)
    gen = out / 'gen'
    gen.mkdir(parents=True, exist_ok=True)
    layout = json.loads((out / 'layout.json').read_text())
    base = int(layout['summary']['base'], 16)
    rom = (root / 'orig/1ST_READ.BIN').read_bytes()
    objects = list(args.objects)
    if args.objects_file:
        objects += [l.strip() for l in Path(args.objects_file).read_text().splitlines() if l.strip()]
    retail = set(layout.get('retail_units', []))
    if retail:   # diagnostic bisection: those units are retail bytes among the fixed pieces
        drop = {f"{OUT}/obj/{u['path'][:-2]}.o" for u in layout['units'] if u['name'] in retail}
        objects = [o for o in objects if o not in drop]
        print(f'dc link: DIAGNOSTIC image, {len(retail)} C units kept as retail SHC bytes', file=sys.stderr)

    # -- sections to place
    items, owner_of = [], {}
    for obj in objects:
        for name, size, al, _nobits in sections_of(obj):
            items.append((obj, name, size, al))
        for fn in defined_functions(obj):
            owner_of.setdefault(fn, obj)
    holes = [{'start': h['start'], 'end': h['end'], 'cursor': h['start'], 'items': [], 'stub': h['stub']}
             for h in layout['holes']]
    # -- entry stubs at the retail entries of the C functions retained asm reaches with a PC-relative BSR:
    #      mov.l r0,@-r15 / mov.l @(lit,pc),r0 / jmp @r0 / mov.l @r15+,r0 (delay slot) / [nop] / .long f
    # Every register (R0 included) and PR reach f unchanged, so f returns straight to the asm caller, and f
    # itself can live anywhere. The literal must be 4-aligned in absolute terms: the displacement and
    # padding are computed here from the stub's retail address, so the words are emitted as data.
    stub_src = ['/* generated by tools/dc_gcc_link.py: retained asm reaches these C functions with a PC-relative',
                '   BSR at their retail address; each stub jumps on to the gcc body, registers untouched */']
    stub_obj = str(gen / 'dc_stubs.o')
    for h in holes:
        if h['stub']:
            fn = '_' + h['stub']
            if fn not in owner_of:
                sys.exit(f'[ERROR] entry stub {h["stub"]}: no gcc object defines {fn}')
            a0 = h['start']
            lit = align_up(a0 + 8, 4)
            disp = (lit - ((a0 + 2) & ~3) - 4) // 4
            words = [0x2F06, 0xD000 | disp, 0x402B, 0x60F6] + ([0x0009] if lit > a0 + 8 else [])
            size = lit + 4 - a0
            stub_src += [f'\t.section .dcstub.{a0:08x},"ax",@progbits', '\t.balign 2',
                         '\t.short ' + ', '.join(f'0x{w:04x}' for w in words) +
                         '\t/* mov.l r0,@-r15; mov.l @(lit,pc),r0; jmp @r0; mov.l @r15+,r0 */',
                         f'\t.ualong {fn}']
            h['items'] = [(stub_obj, f'.dcstub.{a0:08x}', size, 2)]
            h['cursor'] = a0 + size
            if h['cursor'] > h['end']:
                sys.exit(f'[ERROR] entry stub {h["stub"]}: {size} bytes do not fit before {h["end"]:08x}')
    (gen / 'dc_stubs.S').write_text('\n'.join(stub_src) + '\n')
    subprocess.run([tool('as'), '-little', '-o', stub_obj, str(gen / 'dc_stubs.S')], check=True)
    # -- the boot stub: IP.BIN jumps to the load address, so the C function there starts the first hole
    entry_fn = layout['entry']
    if entry_fn:
        mine = [it for it in items if it[1] == f'.text.{entry_fn}' and it[0] == owner_of.get('_' + entry_fn)]
        if holes[0]['start'] != base or len(mine) != 1 or mine[0][2] > holes[0]['end'] - base:
            sys.exit(f'[ERROR] cannot place the entry function {entry_fn} at 0x{base:08x}')
        items.remove(mine[0])
        holes[0]['items'], holes[0]['cursor'] = mine, base + mine[0][2]
    reserve_hole = max(holes, key=lambda h: h['end'] - h['cursor'])
    unplaced = pack(holes, items, reserve_hole)
    if unplaced:
        total = sum(i[2] for i in unplaced)
        sys.exit(f'[ERROR] {len(unplaced)} sections ({total:,} bytes) do not fit in the holes left by the C units')

    # -- linker script pieces
    lines = ['/* generated by tools/dc_gcc_link.py from build/dc/layout.json - included by dc/dc.ld */', 'SECTIONS', '{']
    asserts = []
    regions = []
    for p in layout['pieces']:
        regions.append((p['start'], f'  {p["section"]} 0x{p["start"]:08X} : {{ KEEP(*({p["section"]})) }}'))
    for h in holes:
        if not h['items'] and h is not reserve_hole:
            continue
        name = f'.dchole.{h["start"]:08x}'
        body = []
        for obj, sec, _size, _al in h['items']:
            body.append(f'    KEEP({ld_quote(obj)}({sec}))')
        regions.append((h['start'], f'  {name} 0x{h["start"]:08X} :\n  {{\n' + '\n'.join(body) + '\n  }'))
        if h is not reserve_hole:
            asserts.append(f'ASSERT(ADDR({name}) + SIZEOF({name}) <= 0x{h["end"]:08X}, '
                           f'"dc: hole {h["start"]:08x}-{h["end"]:08x} overflows")')
    lines += [r for _a, r in sorted(regions)]
    # the catch-all last (ld gives an input section to the first statement that matches it), placed
    # right behind the explicit contents of the hole it shares
    rname = f'.dchole.{reserve_hole["start"]:08x}'
    lines += [f'  .dchole.tail ALIGN(ADDR({rname}) + SIZEOF({rname}), 4) :', '  {',
              '    /* archive members (libsh4zam.a, libgcc.a) and anything else the compiler emitted */',
              '    *(.text .text.* .rodata .rodata.* .data .data.* .sdata .sdata.* .bss .bss.* .sbss .sbss.* COMMON)',
              '  }']
    asserts.append(f'ASSERT(ADDR(.dchole.tail) + SIZEOF(.dchole.tail) <= 0x{reserve_hole["end"]:08X}, '
                   f'"dc: hole {reserve_hole["start"]:08x}-{reserve_hole["end"]:08x} overflows")')
    # input relocation sections: consumed by the static link; ld still wants an output section to name them
    lines += ['  .rela.dyn 0 (INFO) : { *(.rela.*) }',
              '  /DISCARD/ : { *(.comment) *(.note .note.*) *(.eh_frame) *(.debug*) *(.gnu.attributes) }', '}']
    asserts.append('ASSERT(SIZEOF(.rela.dyn) == 0, "dc: dynamic relocations in a static Dreamcast image")')
    lines += asserts
    (out / 'layout.ld').write_text('\n'.join(lines) + '\n')

    # -- symbols: symbols.txt addresses (asm and BSS do not move) and the C-entry aliases
    sym_lines = ['/* generated by tools/dc_gcc_link.py: the retail addresses of the globals no object defines */']
    pieces = [(p['start'], p['end']) for p in layout['pieces']]
    units = [(u['start'], u['end']) for u in layout['units']] + \
            [(u['data'][0], u['data'][1]) for u in layout['units'] if u['data']]

    def in_c(a):
        return any(s <= a < e for s, e in units) and not any(s <= a < e for s, e in pieces)

    aliases = layout['aliases']
    for name, a in sorted(layout['symbols'].items()):
        c = (a & 0x1FFFFFFF) | (base & 0xE0000000)
        if name in aliases:
            if aliases[name] != name:
                sym_lines.append(f'PROVIDE(_{name} = _{aliases[name]});')
        elif not in_c(c):
            sym_lines.append(f'PROVIDE(_{name} = 0x{a:08X});')
    (out / 'symbols.ld').write_text('\n'.join(sym_lines) + '\n')

    # -- link
    piece_objs = [str(Path(args.pieces) / (Path(p['file']).stem + '.o')) for p in layout['pieces']]
    rsp = out / 'link.rsp'
    rsp.write_text('\n'.join(piece_objs + [stub_obj] + objects) + '\n')
    elf, mapf, binf = out / '1ST_READ.elf', out / '1ST_READ.map', out / '1ST_READ.BIN'
    cmd = [tool('ld'), '-EL', '-T', args.script, '--orphan-handling=error', '--no-undefined', '--no-warn-rwx-segments', '-e', hex(base),
           f'-Map={mapf}', '-o', str(elf), f'@{rsp}', '--start-group', *args.lib, '--end-group']
    r = subprocess.run(cmd, capture_output=True, text=True)
    if r.returncode:
        sys.stderr.write(r.stderr[-6000:])
        sys.exit('[ERROR] sh-elf-ld failed')
    if r.stderr.strip():
        sys.stderr.write(r.stderr)
    subprocess.run([tool('objcopy'), '-O', 'binary', str(elf), str(binf)], check=True)
    image = binf.read_bytes()

    # -- checks
    syms = {}
    for line in subprocess.run([tool('nm'), str(elf)], capture_output=True, text=True, check=True).stdout.splitlines():
        p = line.split()
        if len(p) == 3:
            syms.setdefault(p[2], int(p[0], 16))
        elif len(p) == 2 and p[0] == 'U':
            sys.exit(f'[ERROR] undefined symbol {p[1]}')
    problems = []
    if len(image) > len(rom):
        problems.append(f'image is {len(image):,} bytes, longer than the retail {len(rom):,}')
    relocated = 0
    for p in layout['pieces']:
        s, e = p['start'], p['end']
        got, want = bytearray(image[s - base:e - base]), bytearray(rom[s - base:e - base])
        for a_hex, (sym, top) in p['relocs'].items():
            a = int(a_hex, 16)
            new = syms.get(sym)
            if new is None:
                problems.append(f'{p["file"]}: relocation to unknown {sym}')
                continue
            if struct.unpack_from('<I', got, a - s)[0] != ((new + top) & 0xFFFFFFFF):
                problems.append(f'{p["file"]}: pointer at {a:08x} is not {sym}+{top:#x}')
            got[a - s:a - s + 4] = want[a - s:a - s + 4]
            relocated += 1
        if got != want:
            i = next(k for k in range(len(want)) if got[k] != want[k])
            problems.append(f'{p["file"]}: differs from the retail bytes at {s + i:08x}')
    for h in holes:
        if h['stub']:
            a0 = h['start']
            lit = align_up(a0 + 8, 4)
            if struct.unpack_from('<I', image, lit - base)[0] != syms.get('_' + h['stub']):
                problems.append(f'entry stub at {a0:08x} does not jump to _{h["stub"]}')
    if entry_fn and syms.get('_' + entry_fn) != base:
        problems.append(f'the entry function {entry_fn} is not at 0x{base:08x}')
    names = {}
    for line in (root / 'functions.txt').read_text(errors='replace').splitlines():
        q = line.split()
        if len(q) >= 4 and q[0] == 'F':
            names[int(q[1], 16)] = q[3]
    code = []
    for line in subprocess.run([tool('nm'), '-S', str(elf)], capture_output=True, text=True, check=True).stdout.splitlines():
        q = line.split()
        if len(q) == 4 and q[2] in 'Tt' and not any(s <= int(q[0], 16) < e for s, e in pieces):
            code.append((int(q[0], 16), int(q[1], 16), q[3]))
    allowed = {'_' + names[a] for a in ENDLESS}
    for name, a in sorted(endless_loops(image, base, code).items()):
        if name not in allowed and not retail:
            problems.append(f'{name} loops for ever at {a:08x}: gcc read what it waits for only once')
    used = sum(h['cursor'] - h['start'] for h in holes)
    hole_bytes = sum(h['end'] - h['start'] for h in holes)
    ld_sizes = {}
    for line in subprocess.run([tool('size'), '-A', str(elf)], capture_output=True, text=True).stdout.splitlines():
        q = line.split()
        if len(q) >= 3 and q[0].startswith('.dchole'):
            ld_sizes[q[0]] = int(q[1])
    gcc_bytes = sum(ld_sizes.values()) - 4 * sum(1 for h in holes if h['stub'])
    report = {
        'image_bytes': len(image), 'retail_bytes': len(rom),
        'fixed_pieces': len(layout['pieces']), 'fixed_bytes': sum(e - s for s, e in pieces),
        'pointer_words_relocated': relocated,
        'gcc_objects': len(objects), 'retail_units': sorted(retail), 'gcc_sections_packed': sum(len(h['items']) for h in holes),
        'gcc_bytes_linked': gcc_bytes, 'gcc_bytes_planned': used,
        'c_unit_bytes_retail': sum(e - s for s, e in units),
        'hole_bytes': hole_bytes, 'hole_bytes_free': hole_bytes - sum(ld_sizes.values()),
        'entry_stubs': {f'{h["start"]:08x}': h['stub'] for h in holes if h['stub']},
        'catch_all_hole': f'{reserve_hole["start"]:08x}-{reserve_hole["end"]:08x}',
        'problems': problems,
    }
    (out / 'link_report.json').write_text(json.dumps(report, indent=1, sort_keys=True) + '\n')
    for pr in problems:
        print('[ERROR] ' + pr, file=sys.stderr)
    print(f"dc link: {binf} {len(image):,} bytes (retail {len(rom):,}); {len(layout['pieces'])} fixed pieces "
          f"byte-identical to retail{' except ' + str(len(problems)) + ' problems' if problems else ''} "
          f"with {relocated:,} pointer words relocated; {report['gcc_sections_packed']:,} gcc sections "
          f"({gcc_bytes:,} bytes vs {report['c_unit_bytes_retail']:,} bytes of SHC C) in {len(holes)} holes, "
          f"{report['hole_bytes_free']:,} bytes free")
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
