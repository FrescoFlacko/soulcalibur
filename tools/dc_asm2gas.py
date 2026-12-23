#!/usr/bin/env python3
"""Hitachi asmsh -> GNU sh-elf-as: the retained asm/*.src pieces of the modern Dreamcast build.

    python3 tools/dc_asm2gas.py [--out build/dc/asm] [--layout build/dc/layout.json]
    python3 tools/dc_asm2gas.py --check          also assemble every piece and compare it with orig/1ST_READ.BIN

The sh-elf-gcc build (make -f dc/Makefile, docs/dc-gcc-port.md) replaces every C unit's address range
with gcc output, whose size differs from SHC's. What is not C stays exactly where the retail linker put
it: the functions kept as assembly (FPU-bank matrix routines, the C runtime, interrupt entry, ...) and the data
(tables, the sound driver, the variables inside the image). Their code is full of PC-relative branches and pool
loads into each other, so moving them would need a disassembler and reassembler; keeping them at their retail
addresses needs neither and keeps every absolute address in them right. This module:

  * translates asmsh syntax to GAS (translate_line: .SECTION, .EXPORT/.IMPORT, .DATA.L/W/B, .DATAB.W, .SDATA,
    .RES.B/W/L, .ALIGN, .EQU, .END, H'/D'/B'/O' literals, ; comments, instructions with @-R15 etc.);
  * builds the layout model (Layout) shared with tools/dc_gcc_link.py:
      - fixed pieces: every asm file build.sh links (tools/1-2-baseline/units.py's link order minus the
        C units), plus the C units' @data ranges that retained asm points into (kept from asm/ as is:
        gcc's copy of those constants is the unit's own), plus ROM bytes behind a symbols.txt address
        inside a C unit that is no function entry;
      - holes: the remaining C unit ranges, where tools/dc_gcc_link.py packs gcc's sections;
      - pointer relocations: every 32-bit word in a fixed piece that points to a C function entry
        (the same scan as tools/8-build/symbolize_asm_ptrs.py, audited non-pointers from
        tools/8-build/shift_kept.txt) becomes `.long _name[+top]`;
      - entry stubs: a control-flow walk of every retained code piece finds the PC-relative BSR/BRA
        into C functions; each such entry gets a register-preserving jump to the gcc function
        (tools/dc_gcc_link.py);
      - the entry function: when the boot code at the load address is C, tools/dc_gcc_link.py puts
        gcc's version of it first;
  * writes one GAS file per fixed piece (build/dc/asm/<piece>.S, section .dcfix.<addr>) and the
    layout (build/dc/layout.json) for the linker.

Symbols: gcc emits C names with a leading underscore on sh-elf (`foo` -> `_foo`), exactly the asmsh
convention of these files (.EXPORT _foo), so names pass through unchanged.

--check proves the translation: each piece is assembled with sh-elf-as, its imported names defined at
their retail addresses (--defsym), and the bytes must equal orig/1ST_READ.BIN over the piece's range.
"""
import argparse
import bisect
import concurrent.futures
import json
import os
import re
import struct
import subprocess
import sys
import tempfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'tools' / '1-2-baseline'))
sys.path.insert(0, str(ROOT / 'tools' / '8-build'))
import toolpath  # noqa: E402,F401

# Same choice as dc/Makefile: $SH_ELF, else ~/dc-tools/sh-elf if present, else the one `make toolchain` builds.
SH_ELF = os.environ.get('SH_ELF') or next(
    (p for p in (os.path.expanduser('~/dc-tools/sh-elf'),) if os.path.isdir(p)), str(ROOT / 'tools' / 'sh-elf'))
KEPT = 'tools/8-build/shift_kept.txt'
ROM = 'orig/1ST_READ.BIN'


# ----------------------------------------------------------------------------------------------------------------
# asmsh -> GAS, line by line

NUM_RE = re.compile(r"\b([HDBOQ])'([0-9A-Fa-f]+)\b")
SECTION_RE = re.compile(r'^\.SECTION\s+(\w+)\s*(?:,\s*(\w+))?\s*(?:,\s*ALIGN\s*=\s*(\d+))?', re.I)


def convert_numbers(text):
    """H'1F -> 0x1F, D'10 -> 10, B'101 -> 0b101, O'17/Q'17 -> 017 (outside strings)."""
    def one(m):
        kind, digits = m.group(1).upper(), m.group(2)
        if kind == 'H':
            return '0x' + digits
        if kind == 'D':
            return str(int(digits, 10))
        if kind == 'B':
            return '0b' + digits
        return '0' + digits
    parts = re.split(r'("(?:[^"]|"")*")', text)
    return ''.join(p if p.startswith('"') else NUM_RE.sub(one, p) for p in parts)


def split_comment(line):
    """(code, comment) at the first ';' outside a string."""
    q = False
    for i, c in enumerate(line):
        if c == '"':
            q = not q
        elif c == ';' and not q:
            return line[:i], line[i + 1:]
    return line, ''


def sdata_to_gas(args):
    """.SDATA operands ("text" with "" for a quote, <h'xx> codes) -> .byte list."""
    out, i = [], 0
    args = args.strip()
    while i < len(args):
        c = args[i]
        if c == '"':
            i += 1
            while i < len(args):
                if args[i] == '"':
                    if i + 1 < len(args) and args[i + 1] == '"':
                        out.append(str(ord('"')))
                        i += 2
                        continue
                    break
                out.append(str(ord(args[i])))
                i += 1
        elif c == '<':
            j = args.index('>', i)
            out.append(convert_numbers(args[i + 1:j]))
            i = j
        i += 1
    return '.byte ' + ', '.join(out) if out else ''


def section_directive(name, kind, align):
    flags = {'CODE': '"ax",@progbits', 'DATA': '"aw",@progbits', 'STACK': '"aw",@nobits',
             'DUMMY': '"aw",@nobits'}.get((kind or 'CODE').upper(), '"aw",@progbits')
    out = f'\t.section .asmsh.{name},{flags}'
    if align:
        out += f'\n\t.balign {int(align)}'
    return out


def translate_line(line, section_name=None):
    """One asmsh source line -> GAS text ('' for nothing). section_name overrides the .SECTION target."""
    code, comment = split_comment(line.rstrip('\r\n'))
    cm = f'\t/* {comment.strip()} */' if comment.strip() else ''
    s = code.strip()
    if not s:
        return cm.strip() and cm.lstrip('\t')
    label = ''
    m = re.match(r'^([A-Za-z_$?.][\w$?.]*)\s*:\s*(.*)$', s)
    if m and not s.upper().startswith('.'):
        label, s = m.group(1) + ':', m.group(2).strip()
    if not s:
        return label + cm
    word, _, args = s.partition(' ')
    up = word.upper()
    args = args.strip()
    if up == '.CPU' or up == '.END' or up == '.OUTPUT' or up == '.PRINT' or up == '.LIST' or up == '.FORM':
        out = ''
    elif up == '.SECTION':
        sm = SECTION_RE.match(s)
        if not sm:
            raise ValueError(f'unparsed .SECTION: {line!r}')
        if section_name:
            # a code piece is executable; a data piece is not ("ax" sections are padded to an even
            # size by GAS, which would grow the odd-length last piece of the image by a byte)
            flags = '"ax",@progbits' if section_name.endswith(':code') else '"aw",@progbits'
            out = f'\t.section {section_name.split(":")[0]},{flags}'
        else:
            out = section_directive(sm.group(1), sm.group(2), sm.group(3))
        if section_name and sm.group(3):
            out += f'\n\t.balign {int(sm.group(3))}'
    elif up in ('.EXPORT', '.GLOBAL'):
        out = '\t.global ' + ', '.join(a.strip() for a in args.split(','))
    elif up == '.IMPORT':
        out = '\t.global ' + ', '.join(a.strip() for a in args.split(','))
    elif up in ('.DATA.L', '.DATA'):
        out = '\t.long ' + convert_numbers(args)
    elif up == '.DATA.W':
        out = '\t.short ' + convert_numbers(args)
    elif up == '.DATAB.W':
        count, value = args.split(',')
        out = f'\t.fill {convert_numbers(count).strip()}, 2, {convert_numbers(value).strip()}'
    elif up == '.DATA.B':
        out = '\t.byte ' + convert_numbers(args)
    elif up == '.SDATA':
        out = '\t' + sdata_to_gas(args)
    elif up in ('.RES.B', '.RES'):
        out = f'\t.skip {convert_numbers(args)}'
    elif up == '.RES.W':
        out = f'\t.skip 2*({convert_numbers(args)})'
    elif up == '.RES.L':
        out = f'\t.skip 4*({convert_numbers(args)})'
    elif up == '.ALIGN':
        out = f'\t.balign {convert_numbers(args)}'
    elif up == '.EQU' or up == '.ASSIGN':
        if not label:
            raise ValueError(f'.EQU without a symbol: {line!r}')
        out, label = f'\t.set {label[:-1]}, {convert_numbers(args)}', ''
    elif up.startswith('.'):
        raise ValueError(f'unsupported asmsh directive {word}: {line!r}')
    else:
        # an instruction: GAS takes asmsh's mnemonics and operands as they are (case-insensitive,
        # #imm, @-Rn, @(disp,Rn), XMTRX, ...), only the literal syntax differs
        if up == 'FMOV.S' and '@' not in args:
            word = 'FMOV'
        out = '\t' + word + (' ' + convert_numbers(args) if args else '')
    text = (label + '\n' if label and out else label) + out
    return text + cm


def translate(src_text, section_name=None):
    lines = ['/* translated from asmsh by tools/dc_asm2gas.py */']
    for line in src_text.splitlines():
        t = translate_line(line, section_name)
        if t:
            lines.append(t)
    return '\n'.join(lines) + '\n'


# ----------------------------------------------------------------------------------------------------------------
# the layout model

def _hex(a):
    return f'{a:08x}'


class Layout:
    """Where everything goes in the gcc image (see the module docstring). All addresses are the retail
    ones, in BASE's view of the RAM (P1, 0x8C...); canon() maps the other views (0x0C, 0xAC) to it."""

    def __init__(self, root=ROOT, retail_units=()):
        self.root = Path(root)
        # Diagnostic only (--retail-units): these C units keep their retail SHC bytes (their asm/ files) at
        # their retail addresses instead of gcc output - for bisecting a runtime difference. The real
        # build passes none: every C unit is gcc-compiled.
        self.retail_units = set(retail_units)
        r = self.root
        self.base = int((r / 'BASE').read_text().strip(), 16)
        self.rom = (r / ROM).read_bytes()
        self.end = self.base + len(self.rom)
        self.funcs, self.labels = {}, {}
        for line in (r / 'functions.txt').read_text(errors='replace').splitlines():
            p = line.split()
            if len(p) >= 4 and p[0] in ('F', 'D'):
                (self.funcs if p[0] == 'F' else self.labels)[int(p[1], 16)] = p[3]
        self.symbols = {}
        for line in (r / 'symbols.txt').read_text(errors='replace').splitlines():
            p = line.split()
            if len(p) == 2 and not line.startswith('#'):
                self.symbols[p[1]] = int(p[0], 16)
        self.objects = sorted((int(f[:8], 16), f) for f in (r / 'objects.txt').read_text().split())
        starts = [a for a, _ in self.objects]
        self.span = {}
        for i, (a, f) in enumerate(self.objects):
            self.span[f] = (a, starts[i + 1] if i + 1 < len(starts) else self.end)
        self._load_units()
        self._kept = self._load_kept()
        self._build()

    # -- inputs
    def _load_units(self):
        cwd = os.getcwd()
        os.chdir(self.root)
        try:
            import units as U
            self.units = []           # (name, start, end, data range or None, rel path)
            paths = dict(U.unit_sources())
            for name, s, e, d, *_ in U.units():
                self.units.append((name, s, e, tuple(d) if d else None, Path(paths[name]).as_posix()))
        finally:
            os.chdir(cwd)

    def c_identifiers(self):
        """Identifiers the C units use: every token of a unit source, and what tools/linkdefs.py counts in the
        headers (code outside comments and extern declarations) - the set build.sh turns into lnk defines."""
        names = set()
        for _n, _s, _e, _d, rel in self.units:
            names.update(re.findall(r'[A-Za-z_][A-Za-z0-9_]*', (self.root / rel).read_text(errors='replace')))
        headers = sorted(str(p.relative_to(self.root)) for d in ('include', 'src') for p in (self.root / d).rglob('*.h'))
        if headers:
            r = subprocess.run([sys.executable, 'tools/linkdefs.py', '--symbols', 'symbols.txt', *headers],
                               cwd=self.root, capture_output=True, text=True, check=True)
            names.update(r.stdout.split())
        return names

    def _load_kept(self):
        import shift_verify as SV
        return [(s, e) for s, e, _r, _w in SV.load_kept(str(self.root / KEPT))]

    def is_kept(self, a):
        return any(s <= a < e for s, e in self._kept)

    def word(self, a):
        return struct.unpack_from('<I', self.rom, a - self.base)[0]

    def half(self, a):
        return struct.unpack_from('<H', self.rom, a - self.base)[0]

    def in_image(self, v):
        if (v >> 24) not in (0x0C, 0x8C, 0xAC):
            return False
        return self.base <= self.canon(v) < self.end

    def canon(self, v):
        """Address v in BASE's view of the RAM."""
        return (v & 0x1FFFFFFF) | (self.base & 0xE0000000)

    # -- the model
    def _build(self):
        self.c_ranges = []          # (start, end, unit, 'code'|'data')
        for name, s, e, d, _rel in self.units:
            self.c_ranges.append((s, e, name, 'code'))
            if d:
                self.c_ranges.append((d[0], d[1], name, 'data'))
        self.c_ranges.sort()
        self._c_starts = [r[0] for r in self.c_ranges]
        unknown = self.retail_units - {u[0] for u in self.units}
        if unknown:
            raise SystemExit(f'[ERROR] --retail-units: no such C units: {sorted(unknown)[:5]}')
        retail_ranges = [(s, e, n) for s, e, n, _k in self.c_ranges if n in self.retail_units]
        active = []
        for a, f in self.objects:
            own = self.c_owner(a)
            if own is None:
                active.append(f)
        retail_files = {f: n for a, f in self.objects for s, e, n in retail_ranges if s <= a < e}
        # pinned @data ranges: retained asm points into them (strings of the sound test, PPP script)
        self.pieces = {f: self.span[f] for f in active}       # file -> (start, end), all fixed
        self.kinds = {f: 'asm' for f in active}
        pinned_data = set()
        for f in list(active):
            s, e = self.span[f]
            for a in range((s + 3) & ~3, e - 3, 4):
                v = self.word(a)
                if not self.in_image(v) or self.is_kept(a):
                    continue
                c = self.canon(v)
                own = self.c_owner(c)
                if own and own[3] == 'data':
                    pinned_data.add((own[0], own[1], own[2]))
        for f, n in retail_files.items():
            self.pieces[f] = self.span[f]
            self.kinds[f] = f'retail {n}'
        self.pinned_data = sorted(d for d in pinned_data if d[2] not in self.retail_units)
        for s, e, unit in self.pinned_data:
            for a, f in self.objects:
                if s <= a < e:
                    self.pieces[f] = self.span[f]
                    self.kinds[f] = f'data of {unit}'
        # symbols.txt addresses inside C ranges: function entries become aliases, the rest keep their ROM bytes
        # (only the names the C actually uses, counted as build.sh counts them for its lnk defines)
        used = self.c_identifiers()
        self.aliases, pins = {}, {}
        for name, a in sorted(self.symbols.items()):
            c = self.canon(a)
            own = self.c_owner(c)
            if name not in used or own is None or self.fixed_at(c):
                continue
            if c in self.funcs and own[3] == 'code':
                self.aliases[name] = self.funcs[c]
            else:
                pins.setdefault((own[2], own[1]), []).append((c, name))
        self.rom_pins = []          # (start, end, first symbol, unit): from the lowest such address to the unit end
        self.rom_pin_symbols = {}
        for (unit, uend), hits in sorted(pins.items()):
            hits.sort()
            self.rom_pins.append((hits[0][0], uend, hits[0][1], unit))
            for c, name in hits[1:]:
                self.rom_pin_symbols[name] = (hits[0][1], c - hits[0][0])
        for s, e, name, unit in self.rom_pins:
            f = f'{_hex(s)}_rompin_{name}'
            self.pieces[f] = (s, e)
            self.kinds[f] = f'ROM bytes behind {name} in {unit}'
        self.piece_order = sorted(self.pieces, key=lambda f: self.pieces[f][0])
        self._fixed_starts = [self.pieces[f][0] for f in self.piece_order]
        self._scan_pointers()
        self._scan_pcrel()
        self._holes()

    def c_owner(self, a):
        i = bisect.bisect_right(self._c_starts, a) - 1
        if i >= 0 and self.c_ranges[i][0] <= a < self.c_ranges[i][1]:
            return self.c_ranges[i]
        return None

    def fixed_at(self, a):
        """The fixed piece holding address a, or None."""
        if not hasattr(self, '_fixed_starts'):
            for f, (s, e) in self.pieces.items():
                if s <= a < e:
                    return f
            return None
        i = bisect.bisect_right(self._fixed_starts, a) - 1
        if i >= 0:
            f = self.piece_order[i]
            s, e = self.pieces[f]
            if s <= a < e:
                return f
        return None

    def _scan_pointers(self):
        """relocs[file] = {addr: (symbol, top offset)} for words that point to C function entries."""
        self.relocs = {}
        self.retail_unresolved = []
        self.pointer_stats = {'to_c_function': 0, 'fixed_target': 0}
        for f in self.piece_order:
            s, e = self.pieces[f]
            for a in range((s + 3) & ~3, e - 3, 4):
                v = self.word(a)
                if not self.in_image(v) or self.is_kept(a):
                    continue
                c = self.canon(v)
                if self.fixed_at(c):
                    self.pointer_stats['fixed_target'] += 1
                    continue
                own = self.c_owner(c)
                if own is None:
                    raise SystemExit(f'[ERROR] {f}: word at {a:08x} -> {v:08x}: neither fixed nor C (layout bug)')
                if c in self.funcs and own[3] == 'code':
                    self.relocs.setdefault(f, {})[a] = ('_' + self.funcs[c], (v - c) & 0xFFFFFFFF)
                    self.pointer_stats['to_c_function'] += 1
                    continue
                if self.kinds[f].startswith('retail'):     # diagnostic image: report, keep the retail word
                    self.retail_unresolved.append((f, a, v, own[2]))
                    continue
                raise SystemExit(f'[ERROR] {f}: word at {a:08x} -> {v:08x} points inside C unit {own[2]} '
                                 f'({own[3]}), not at a function entry; add it to {KEPT} if it is no pointer')

    def _decode(self, pc):
        w = self.half(pc)
        hi = w >> 12
        if hi == 0xA or hi == 0xB:
            d = w & 0xFFF
            d = d - 0x1000 if d & 0x800 else d
            return ('bra' if hi == 0xA else 'bsr'), pc + 4 + 2 * d, hi == 0xA, True
        if (w >> 8) in (0x89, 0x8B, 0x8D, 0x8F):
            d = w & 0xFF
            d = d - 0x100 if d & 0x80 else d
            return 'bcond', pc + 4 + 2 * d, False, (w >> 8) in (0x8D, 0x8F)
        if hi == 0xD:
            return 'movl', ((pc + 4) & ~3) + 4 * (w & 0xFF), False, False
        if hi == 0x9:
            return 'movw', pc + 4 + 2 * (w & 0xFF), False, False
        if (w >> 8) == 0xC7:
            return 'mova', ((pc + 4) & ~3) + 4 * (w & 0xFF), False, False
        if w in (0x000B, 0x002B):
            return 'rts', None, True, True
        if (w & 0xF0FF) in (0x402B, 0x0023):
            return 'jmp', None, True, True
        if (w & 0xF0FF) in (0x400B, 0x0003):
            return 'jsr', None, False, True
        return None, None, False, False

    def _scan_pcrel(self):
        """Walk every retained code piece from its function entries; collect PC-relative references
        that leave the piece and land in a C range. BSR/BRA/Bcc to a C function entry -> entry stub."""
        self.stubs = {}            # C function entry address -> function name
        self.pcrel_refs = []       # (piece, pc, kind, target, unit)
        for f in self.piece_order:
            if self.kinds[f] != 'asm' and not self.kinds[f].startswith('retail'):
                continue
            s, e = self.pieces[f]
            entries = [a for a in self.funcs if s <= a < e]
            todo, seen = list(entries), set()

            def ref(pc):
                k, t, _stop, _d = self._decode(pc)
                if t is not None and not (s <= t < e):
                    own = self.c_owner(t)
                    if own is not None and not self.fixed_at(t):
                        self.pcrel_refs.append((f, pc, k, t, own[2]))
                return k, t

            while todo:
                pc = todo.pop()
                while s <= pc < e and pc not in seen:
                    if self.is_kept(pc):
                        break
                    seen.add(pc)
                    k, t = ref(pc)
                    _k, _t, stop, delay = self._decode(pc)
                    if k in ('bra', 'bsr', 'bcond') and s <= t < e:
                        todo.append(t)
                    if delay:
                        seen.add(pc + 2)
                        if s <= pc + 2 < e:
                            ref(pc + 2)
                        if stop:
                            break
                        pc += 4
                        continue
                    if stop:
                        break
                    pc += 2
        for f, pc, k, t, unit in self.pcrel_refs:
            if k in ('bsr', 'bra', 'bcond') and t in self.funcs:
                self.stubs[t] = self.funcs[t]
            else:
                raise SystemExit(f'[ERROR] {f}: {k} at {pc:08x} reaches into C unit {unit} at {t:08x}; '
                                 f'only calls to function entries can be stubbed')

    def _holes(self):
        """Free ranges for gcc output: the C unit ranges minus fixed pieces, merged; entry stubs split them."""
        spans = sorted((s, e) for s, e, _u, _k in self.c_ranges)
        fixed = sorted(self.pieces[f] for f in self.piece_order)
        free = []
        for s, e in spans:
            cur = s
            for fs, fe in fixed:
                if fe <= cur or fs >= e:
                    continue
                if fs > cur:
                    free.append([cur, fs])
                cur = max(cur, fe)
            if cur < e:
                free.append([cur, e])
        merged = []
        for s, e in free:
            if merged and merged[-1][1] == s:
                merged[-1][1] = e
            else:
                merged.append([s, e])
        # entry stubs start a new hole at their address: the stub, then the function right behind it
        out = []
        for s, e in merged:
            cuts = sorted(a for a in self.stubs if s <= a < e)
            pts = [s] + cuts + [e]
            for a, b in zip(pts, pts[1:]):
                if a < b:
                    out.append((a, b, self.stubs.get(a)))
        self.holes = out

    def summary(self):
        code = sum(e - s for f, (s, e) in self.pieces.items() if self.kinds[f] == 'asm' and self.funcs.get(s))
        return {
            'base': f'{self.base:08x}', 'end': f'{self.end:08x}',
            'fixed_pieces': len(self.pieces),
            'fixed_asm_code_pieces': sum(1 for f, (s, e) in self.pieces.items()
                                         if self.kinds[f] == 'asm' and s in self.funcs),
            'fixed_asm_data_pieces': sum(1 for f, (s, e) in self.pieces.items()
                                         if self.kinds[f] == 'asm' and s not in self.funcs),
            'fixed_bytes': sum(e - s for s, e in self.pieces.values()),
            'fixed_asm_code_bytes': code,
            'pinned_c_data': [{'unit': u, 'range': f'{s:08x}-{e:08x}'} for s, e, u in self.pinned_data],
            'rom_pins': [{'symbol': n, 'unit': u, 'range': f'{s:08x}-{e:08x}'} for s, e, n, u in self.rom_pins],
            'aliases': self.aliases,
            'pointer_relocations': self.pointer_stats['to_c_function'],
            'pointers_to_fixed': self.pointer_stats['fixed_target'],
            'entry_stubs': {f'{a:08x}': n for a, n in sorted(self.stubs.items())},
            'pcrel_into_c': len(self.pcrel_refs),
            'holes': len(self.holes),
            'hole_bytes': sum(b - a for a, b, _ in self.holes),
        }


# ----------------------------------------------------------------------------------------------------------------
# one fixed piece -> GAS

def piece_section(start):
    return f'.dcfix.{start:08x}'


def piece_gas(layout, f):
    """GAS text of fixed piece f (an asm/*.src file translated, or ROM bytes for a pin) with its relocations."""
    s, e = layout.pieces[f]
    relocs = layout.relocs.get(f, {})
    sec = piece_section(s)
    out = [f'/* {f}: {s:08x}-{e:08x} ({layout.kinds[f]}); generated by tools/dc_asm2gas.py */']
    sec_kind = sec + (':code' if s in layout.funcs and layout.kinds[f] == 'asm' else ':data')
    if '_rompin_' in f:
        name = f.split('_rompin_', 1)[1]
        out += [f'\t.section {sec},"aw",@progbits', '\t.balign 2', f'\t.global _{name}', f'_{name}:']
        for other, (first, off) in sorted(layout.rom_pin_symbols.items()):
            if first == name:
                out += [f'\t.global _{other}', f'\t.set _{other}, _{name}+{off}']
        items = [(a, 2, f'\t.short 0x{layout.half(a):04x}', 1) for a in range(s, e - 1, 2)]
        if (e - s) % 2:
            items.append((e - 1, 1, f'\t.byte 0x{layout.rom[e - 1 - layout.base]:02x}', 1))
    else:
        src = (layout.root / 'asm' / f).read_text(encoding='latin-1').splitlines()
        items, pos, header = [], s, True     # (address, unit width, text, units)
        for line in src:
            op, _, args = line.strip().partition(' ')
            if op in ('.DATA.W', '.DATA.B', '.DATA.L'):         # one item per value: a pointer may start at any word
                width = {'W': 2, 'B': 1, 'L': 4}[op[-1]]
                for value in args.split(';')[0].split(','):
                    value = value.strip()
                    v = '0x' + value[2:] if value.startswith("H'") else convert_numbers(value)
                    items.append((pos, width, {1: '\t.byte ', 2: '\t.short ', 4: '\t.long '}[width] + v, 1))
                    pos += width
                header = False
            elif op == '.DATAB.W':                               # a run of equal words
                count = int(args.split(',')[0])
                items.append((pos, 2, translate_line(line, sec_kind), count))
                pos += 2 * count
                header = False
            else:
                t = translate_line(line, sec_kind)
                if t:
                    if header:
                        out.append(t)
                    else:
                        items.append((pos, 0, t, 1))
        if pos != e:
            raise SystemExit(f'[ERROR] asm/{f}: {pos - s} bytes of data for a {e - s}-byte span')
    # a pointer half inside a run of equal words: write that run word by word
    if relocs:
        targets = sorted(x for a in relocs for x in (a, a + 2))
        split = []
        for a, w, text, count in items:
            k = bisect.bisect_left(targets, a)
            if count > 1 and k < len(targets) and targets[k] < a + w * count:
                word = text.rsplit(',', 1)[1].strip()
                split += [(a + 2 * n, 2, f'\t.short {word}', 1) for n in range(count)]
            else:
                split.append((a, w, text, count))
        items = split
    i = 0
    imports = sorted({sym for sym, _ in relocs.values()})
    if imports:
        out.append('\t.global ' + ', '.join(imports))
    body = []
    while i < len(items):
        a, w, text, count = items[i]
        if a in relocs:
            sym, top = relocs[a]
            ok = (w == 2 and i + 1 < len(items) and items[i + 1][0] == a + 2 and items[i + 1][1] == 2) or w == 4
            if not ok:
                raise SystemExit(f'[ERROR] {f}: pointer at {a:08x} is not two .DATA.W words')
            # .ualong: the piece may start 2 bytes past a 4-byte boundary, and GAS aligns (or rejects) a
            # .long by its offset in the section; the absolute address is 4-aligned either way
            body.append(f'\t.ualong {sym}' + (f'+0x{top:08x}' if top else '') +
                        f'\t/* {layout.word(a):08x} */')
            i += 2 if w == 2 else 1
            continue
        if w and (a - s) % w:
            text = text.replace('\t.short ', '\t.uaword ').replace('\t.long ', '\t.ualong ')
        if text.startswith('\t.short ') and body and body[-1].startswith('\t.short ') and body[-1].count(',') < 7:
            body[-1] += ', ' + text[8:]
        else:
            body.append(text)
        i += 1
    return '\n'.join(out + body) + '\n'


def write_pieces(layout, out_dir):
    out = Path(out_dir)
    out.mkdir(parents=True, exist_ok=True)
    wanted = set()
    for f in layout.piece_order:
        name = Path(f).stem + '.S'
        wanted.add(name)
        text = piece_gas(layout, f)
        p = out / name
        if not p.is_file() or p.read_text(encoding='latin-1') != text:
            p.write_text(text, encoding='latin-1')
    for p in out.glob('*.S'):
        if p.name not in wanted:
            p.unlink()
    return wanted


def layout_json(layout):
    return {
        'summary': layout.summary(),
        'pieces': [{'file': f, 'gas': Path(f).stem + '.S', 'section': piece_section(layout.pieces[f][0]),
                    'start': layout.pieces[f][0], 'end': layout.pieces[f][1], 'kind': layout.kinds[f],
                    'relocs': {f'{a:08x}': [s, t] for a, (s, t) in sorted(layout.relocs.get(f, {}).items())}}
                   for f in layout.piece_order],
        # the function at the load address, when it is C: IP.BIN jumps there, so the linker puts it first
        'entry': layout.funcs[layout.base] if layout.fixed_at(layout.base) is None else None,
        'holes': [{'start': a, 'end': b, 'stub': n} for a, b, n in layout.holes],
        'aliases': layout.aliases,
        'retail_units': sorted(layout.retail_units),
        'units': [{'name': n, 'start': s, 'end': e, 'data': list(d) if d else None, 'path': rel}
                  for n, s, e, d, rel in layout.units],
        'symbols': layout.symbols,
    }


# ----------------------------------------------------------------------------------------------------------------
# --check: assemble every piece at its retail address and compare

def assemble_piece(gas_path, start, end, defsyms, rom_bytes, tool_dir):
    """Assemble one piece with sh-elf-as (imports at their retail addresses) and return the bytes."""
    with tempfile.TemporaryDirectory() as td:
        obj = os.path.join(td, 'p.o')
        lnk = os.path.join(td, 'p.elf')
        binf = os.path.join(td, 'p.bin')
        r = subprocess.run([os.path.join(tool_dir, 'sh-elf-as'), '-little', '-o', obj, gas_path],
                           capture_output=True, text=True)
        if r.returncode:
            return None, r.stderr
        args = [os.path.join(tool_dir, 'sh-elf-ld'), '-EL', '-o', lnk, f'--section-start=.dcfix.{start:08x}=0x{start:08x}',
                '-e', '0', obj]
        for sym, addr in defsyms.items():
            args.append(f'--defsym={sym}=0x{addr:08x}')
        r = subprocess.run(args, capture_output=True, text=True)
        if r.returncode:
            return None, r.stderr
        subprocess.run([os.path.join(tool_dir, 'sh-elf-objcopy'), '-O', 'binary', '-j', f'.dcfix.{start:08x}', lnk, binf],
                       check=True)
        return Path(binf).read_bytes(), ''


def check(layout, out_dir, jobs):
    tool_dir = os.path.join(SH_ELF, 'bin')
    entry = {n: a for a, n in layout.funcs.items()}

    def one(f):
        s, e = layout.pieces[f]
        defs = {sym: entry[sym[1:]] for sym, _t in layout.relocs.get(f, {}).values()}
        data, err = assemble_piece(str(Path(out_dir) / (Path(f).stem + '.S')), s, e, defs, None, tool_dir)
        if data is None:
            return f, f'assembly failed: {err.strip()[:300]}'
        want = layout.rom[s - layout.base:e - layout.base]
        if data != want:
            i = next((k for k in range(min(len(data), len(want))) if data[k] != want[k]), min(len(data), len(want)))
            return f, f'differs at {s + i:08x} (got {len(data)} bytes, want {len(want)})'
        return f, None

    bad = []
    with concurrent.futures.ThreadPoolExecutor(max_workers=jobs) as pool:
        for f, err in pool.map(one, layout.piece_order):
            if err:
                bad.append((f, err))
    return bad


def main(argv=None):
    ap = argparse.ArgumentParser(description='Translate the retained asm/*.src pieces to GNU as (build/dc/asm).')
    ap.add_argument('--root', default=str(ROOT))
    ap.add_argument('--out', default='build/dc/asm')
    ap.add_argument('--layout', default='build/dc/layout.json')
    ap.add_argument('--check', action='store_true', help='assemble every piece and compare it with orig/1ST_READ.BIN')
    ap.add_argument('--retail-units', help='diagnostic: file of C unit names to keep as retail SHC bytes (bisection)')
    ap.add_argument('-j', '--jobs', type=int, default=min(6, os.cpu_count() or 1))
    args = ap.parse_args(argv)
    root = Path(args.root)
    retail = []
    if args.retail_units:
        retail = [w for w in Path(args.retail_units).read_text().split() if not w.startswith('#')]
    layout = Layout(root, retail)
    write_pieces(layout, root / args.out)
    lj = layout_json(layout)
    p = root / args.layout
    p.parent.mkdir(parents=True, exist_ok=True)
    text = json.dumps(lj, indent=1, sort_keys=True) + '\n'
    if not p.is_file() or p.read_text() != text:
        p.write_text(text)
    s = lj['summary']
    print(f"asm2gas: {s['fixed_pieces']} fixed pieces ({s['fixed_asm_code_pieces']} code, "
          f"{s['fixed_asm_data_pieces']} data, {len(s['pinned_c_data'])} pinned C data ranges, "
          f"{len(s['rom_pins'])} ROM pins; {s['fixed_bytes']:,} bytes) -> {args.out}/; "
          f"{s['pointer_relocations']:,} pointer relocations to C functions, {len(s['entry_stubs'])} entry stubs, "
          f"{s['holes']} holes ({s['hole_bytes']:,} bytes) for gcc output")
    if layout.retail_units:
        print(f'asm2gas: DIAGNOSTIC layout, {len(layout.retail_units)} C units kept as retail bytes; '
              f'{len(layout.retail_unresolved)} retail words into gcc data left unrelocated', file=sys.stderr)
        for f, a, v, u in layout.retail_unresolved[:20]:
            print(f'  {f}: {a:08x} -> {v:08x} ({u})', file=sys.stderr)
    if args.check:
        bad = check(layout, root / args.out, args.jobs)
        for f, err in bad:
            print(f'[ERROR] {f}: {err}', file=sys.stderr)
        print(f"asm2gas --check: {len(layout.piece_order) - len(bad)}/{len(layout.piece_order)} pieces assemble "
              f"byte-identical to orig/1ST_READ.BIN")
        return 1 if bad else 0
    return 0


if __name__ == '__main__':
    sys.exit(main())
