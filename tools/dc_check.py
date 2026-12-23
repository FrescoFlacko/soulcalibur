#!/usr/bin/env python3
"""make dc-check: compile and link the whole Dreamcast gcc port without a disc, and check the result.

    python3 tools/dc_check.py [-j N] [--clean]      (dc/Makefile's dc-check passes SH_ELF and SH4ZAM)

The port links gcc's output around the pieces of the retail executable that have no C (dc/Makefile, step 4).
Those bytes come from your disc. What the compiler and the linker need to know about them does not: every
piece's address, size and name is in functions.txt. So this builds the port in build/dc-check/tree/, a copy of
the tracked sources, against a placeholder orig/1ST_READ.BIN made here:

  * every byte is SH-4 `nop` filler: no byte of it comes from a disc, and orig/, asm/ and objects.txt
    of this checkout are neither read nor copied;
  * the largest data pieces carry a table of pointers to all C functions with external linkage. The
    link must resolve each one, so a function that lost its definition or its name stops the check;
  * the C functions that retained assembly reaches with BSR are called from filler code nearby, so the entry
    stubs are generated and linked as in the real build.

tools/1-2-baseline/split_asm.py, tools/dc_gcc_prepare.py, tools/dc_asm2gas.py and tools/dc_gcc_link.py then
run unchanged. Afterwards the ELF file is checked: entry point, machine and endianness, no undefined symbol, no
relocation left, no overlapping section, every section inside the retail image, the SH4ZAM glue and the
SHC-compatible runtime present, and no compiler warning from dc/.

This proves that the port compiles and links. The image it writes cannot run: it has no game data.
"""
import argparse
import bisect
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys

ROOT = Path(__file__).resolve().parents[1]
WORK = ROOT / 'build' / 'dc-check'
TREE = WORK / 'tree'
INPUTS = ('BASE', 'functions.txt', 'symbols.txt', 'sdk.txt', 'dc', 'include', 'src', 'tools')
NEVER = ('orig/', 'asm/', 'objects.txt')
IMAGE_SIZE = 3679460                    # of the supported release (README.md)
NOP = 0x0009
RTS = 0x000B
# C functions that retained assembly calls with a PC-relative BSR (tools/tests/test_dc_gcc_port.py finds the
# same ones in the real executable), by address: names change.
BSR_TARGETS = (0x8C06CE48, 0x8C06D27E, 0x8C06D552, 0x8C06D574, 0x8C23C03E)
REQUIRED = ('_dc_shz_ftrv', '_dc_shz_ld_ext', '_dc_shz_st_ext', '___sdivsi3_i4i', '___udivsi3_i4i')
BUILT = (0x8C0101A0, 0x8C031800)        # C functions the image must hold: the program's start and the frame update


def fail(message):
    raise SystemExit(f'[ERROR] dc-check: {message}')


def tracked_files():
    """The files git tracks under INPUTS (every file there when this is not a git checkout)."""
    r = subprocess.run(['git', 'ls-files', '-z', '--cached', '--others', '--exclude-standard', '--', *INPUTS],
                       cwd=ROOT, capture_output=True)
    if r.returncode == 0 and r.stdout:
        names = [n for n in r.stdout.decode().split('\0') if n]
    else:
        names = [str(p.relative_to(ROOT)) for i in INPUTS
                 for p in ([ROOT / i] if (ROOT / i).is_file() else (ROOT / i).rglob('*'))
                 if p.is_file() and '__pycache__' not in p.parts
                 and not {'sh-elf', 'sh4zam'} & set(p.relative_to(ROOT).parts[1:2])]
    return sorted(n for n in names if (ROOT / n).is_file())


def sync_tree(names):
    """Copy the inputs to TREE; unchanged files keep their time, so a second run recompiles only what moved."""
    wanted = set(names)
    for name in names:
        src, dst = ROOT / name, TREE / name
        data = src.read_bytes()
        if not dst.is_file() or dst.read_bytes() != data:
            dst.parent.mkdir(parents=True, exist_ok=True)
            dst.write_bytes(data)
    for top in INPUTS:
        for p in (TREE / top).rglob('*') if (TREE / top).is_dir() else ():
            if p.is_file() and str(p.relative_to(TREE)) not in wanted and '__pycache__' not in p.parts:
                p.unlink()


def read_functions():
    functions, labels = {}, {}
    for line in (TREE / 'functions.txt').read_text().splitlines():
        p = line.split()
        if len(p) >= 4 and p[0] in 'FD':
            (functions if p[0] == 'F' else labels)[int(p[1], 16)] = p[3]
    return functions, labels


def c_units():
    """[(start, end, path, @data range or None)] of every C unit, from the @unit lines."""
    code = ('import sys, json; sys.path.insert(0, "tools/1-2-baseline"); import units as U; '
            'paths = dict(U.unit_sources()); '
            'print(json.dumps([[s, e, str(paths[n]), d and list(d)] for n, s, e, d, *_ in U.units()]))')
    r = subprocess.run([sys.executable, '-c', code], cwd=TREE, capture_output=True, text=True)
    if r.returncode:
        fail('reading the @unit lines failed:\n' + r.stderr[-2000:])
    return [(s, e, p, tuple(d) if d else None) for s, e, p, d in json.loads(r.stdout)]


def is_static(text, name):
    """Whether no other object can refer to the unit's `name`: internal linkage, or a label in an inline_asm body
    (dc_gcc_prepare.py makes those local; only the same unit reaches them)."""
    return re.search(rf'^_{re.escape(name)}:', text, re.M) is not None or re.search(r'^\s*static\b[^;{}()=]*\b' + re.escape(name) + r'\s*\(', text, re.M) is not None


def placeholder(base):
    """(image bytes, number of pointers) of the placeholder executable."""
    functions, labels = read_functions()
    units = sorted(c_units())
    spans = sorted([(s, e) for s, e, _p, _d in units] + [d for *_x, d in units if d])
    starts = [s for s, _ in spans]
    end = base + IMAGE_SIZE

    def in_c(a):
        i = bisect.bisect_right(starts, a) - 1
        return i >= 0 and a < spans[i][1]

    image = bytearray(struct.pack('<H', NOP) * (IMAGE_SIZE // 2 + 1))[:IMAGE_SIZE]

    def put(address, *halfwords):
        struct.pack_into(f'<{len(halfwords)}H', image, address - base, *halfwords)

    addresses = sorted(functions)
    texts = {p: (TREE / p).read_text(errors='replace') for _s, _e, p, _d in units}
    targets = [a for s, e, p, _d in units
               for a in addresses[bisect.bisect_left(addresses, s):bisect.bisect_left(addresses, e)]
               if not is_static(texts[p], functions[a])]

    # words the layout model reads specially must stay filler: the audited non-pointers
    sys.path[:0] = [str(TREE / 'tools'), str(TREE / 'tools/1-2-baseline'), str(TREE / 'tools/8-build')]
    import dc_asm2gas
    import shift_verify
    kept = [(s, e) for s, e, *_ in shift_verify.load_kept(str(TREE / dc_asm2gas.KEPT))]
    cuts = sorted(set(functions) | set(labels) | {base, end})
    data = sorted(((b - a, a, b) for a, b in zip(cuts, cuts[1:]) if a in labels and not in_c(a)), reverse=True)
    free = (a for _size, s, e in data for a in range((s + 3) & ~3, e - 3, 4)
            if not any(ks < a + 4 and a < ke for ks, ke in kept))
    for target in targets:
        slot = next(free, None)
        if slot is None:
            fail('no room for the pointer table')
        struct.pack_into('<I', image, slot - base, target)

    used = set()
    for target in BSR_TARGETS:
        if target not in functions:
            fail(f'no function at {target:08x} in functions.txt')
        for caller in sorted((a for a in addresses if not in_c(a) and a not in used),
                             key=lambda a: abs(a - target)):
            distance = target - (caller + 4)
            room = cuts[bisect.bisect_right(cuts, caller)] - caller
            if -4096 <= distance < 4096 and room >= 8 and not any(s < caller + 8 and caller < e for s, e in kept):
                put(caller, 0xB000 | (distance // 2) & 0xFFF, NOP, RTS, NOP)      # bsr target; nop; rts; nop
                used.add(caller)
                break
        else:
            fail(f'no retained code within BSR range of {functions[target]}')
    return bytes(image), len(targets)


def run(command, log, env=None):
    with open(log, 'w') as out:
        r = subprocess.run(command, cwd=TREE, env=env, stdout=out, stderr=subprocess.STDOUT)
    if r.returncode:
        text = log.read_text(errors='replace').splitlines()
        shown = [l for l in text if 'rror' in l][:15] + ['...'] + text[-15:]
        fail(f'{" ".join(command[:4])} failed (full log: {log.relative_to(ROOT)})\n' + '\n'.join(shown))
    return log.read_text(errors='replace')


def check_elf(sh_elf, base, pointers):
    """The problems found in the linked image, and a summary line."""
    out = TREE / 'build/dc'
    elf = out / '1ST_READ.elf'
    problems = []

    def readelf(*flags):
        return subprocess.run([str(sh_elf / 'bin/sh-elf-readelf'), '-W', *flags, str(elf)], capture_output=True,
                              text=True, check=True).stdout

    header = readelf('-h')
    for want in ('ELF32', "2's complement, little endian", 'EXEC (Executable file)'):
        if want not in header:
            problems.append(f'ELF header: no "{want}"')
    if not re.search(r'Machine:\s+(Renesas|Hitachi).*SH', header):
        problems.append('ELF header: not an SH executable')
    if f'Entry point address:               0x{base:x}' not in header:
        problems.append(f'the entry point is not 0x{base:x}')
    if 'There are no relocations' not in readelf('-r'):
        problems.append('relocations are left in a static image')

    sections, end = [], base + IMAGE_SIZE
    for line in readelf('-S').splitlines():
        m = re.match(r'\s*\[\s*\d+\]\s+(\S+)\s+(PROGBITS|NOBITS)\s+([0-9a-f]+)\s+[0-9a-f]+\s+([0-9a-f]+)\s+\S+\s+(\S*)', line)
        if m and 'A' in m.group(5) and int(m.group(4), 16):
            sections.append((int(m.group(3), 16), int(m.group(4), 16), m.group(1)))
    sections.sort()
    for address, size, name in sections:
        if address < base or address + size > end:
            problems.append(f'section {name} at {address:08x} (+{size:#x}) lies outside the retail image')
    for (a, n, first), (b, _n, second) in zip(sections, sections[1:]):
        if a + n > b:
            problems.append(f'sections {first} and {second} overlap')
    if not sections:
        problems.append('no loaded sections')

    symbols = {}
    for line in readelf('-s').splitlines():
        p = line.split()
        if len(p) >= 8 and p[0].endswith(':') and p[0][:-1].isdigit():
            if p[6] == 'UND' and p[7:] and p[4] != 'LOCAL':
                problems.append(f'undefined symbol {p[7]}')
            symbols[p[7]] = int(p[1], 16)
    functions, _labels = read_functions()
    for name in (*REQUIRED, *('_' + functions[a] for a in BUILT)):
        if not base <= symbols.get(name, 0) < end:
            problems.append(f'{name} is not in the image')

    report = json.loads((out / 'link_report.json').read_text())
    problems += report['problems']
    if report['pointer_words_relocated'] != pointers:
        problems.append(f'{report["pointer_words_relocated"]} pointers relocated, not {pointers}')
    if sorted(int(a, 16) for a in report['entry_stubs']) != sorted(BSR_TARGETS):
        problems.append('entry stubs: ' + ', '.join(sorted(report['entry_stubs'].values())))
    if len((out / '1ST_READ.BIN').read_bytes()) > IMAGE_SIZE:
        problems.append('the image is longer than the retail executable')
    return problems, (f'{report["gcc_objects"]:,} objects, {len(sections):,} sections, {len(symbols):,} symbols, '
                      f'{report["gcc_bytes_linked"]:,} bytes of gcc code, {report["hole_bytes_free"]:,} bytes free')


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('-j', '--jobs', type=int, default=os.cpu_count() or 4)
    ap.add_argument('--clean', action='store_true', help='start from an empty build/dc-check/')
    args = ap.parse_args(argv)
    sh_elf = Path(os.environ.get('SH_ELF') or ROOT / 'tools/sh-elf')
    sh4zam = Path(os.environ.get('SH4ZAM') or ROOT / 'tools/sh4zam')
    if not (sh_elf / 'bin/sh-elf-gcc').is_file():
        fail('no sh-elf-gcc: run `make -f dc/Makefile toolchain`, or set SH_ELF')
    if args.clean:
        shutil.rmtree(WORK, ignore_errors=True)
    TREE.mkdir(parents=True, exist_ok=True)

    names = tracked_files()
    if any(n.startswith(NEVER) for n in names):
        fail('an executable or its assembly would be copied')
    sync_tree(names)
    base = int((TREE / 'BASE').read_text().strip(), 16)
    image, pointers = placeholder(base)
    rom = TREE / 'orig/1ST_READ.BIN'
    rom.parent.mkdir(exist_ok=True)
    if not rom.is_file() or rom.read_bytes() != image:
        rom.write_bytes(image)
    shutil.rmtree(TREE / 'asm', ignore_errors=True)
    run([sys.executable, 'tools/1-2-baseline/split_asm.py', 'orig/1ST_READ.BIN', f'{base:08x}', 'functions.txt', '.'],
        WORK / 'split.log')
    print(f'dc-check: placeholder executable with {pointers:,} pointers to C functions; building with '
          f'{args.jobs} jobs', flush=True)
    env = dict(os.environ, SH_ELF=str(sh_elf.resolve()), SH4ZAM=str(sh4zam.resolve()))
    env.pop('MAKEFLAGS', None)
    env.pop('MAKELEVEL', None)
    log = run(['make', '-f', 'dc/Makefile', f'-j{args.jobs}', 'dc-bin', f'JOBS={args.jobs}',
               f'SH_ELF={env["SH_ELF"]}', f'SH4ZAM={env["SH4ZAM"]}'], WORK / 'build.log', env)
    problems, summary = check_elf(sh_elf, base, pointers)
    problems += [l.strip() for l in log.splitlines() if re.search(r'\bwarning:', l)]
    for p in problems[:40]:
        print('[ERROR] ' + p, file=sys.stderr)
    print(f'dc-check: {summary}')
    print(f'dc-check: {"FAIL" if problems else "PASS"} (no disc data used)')
    return 1 if problems else 0


if __name__ == '__main__':
    sys.exit(main())
