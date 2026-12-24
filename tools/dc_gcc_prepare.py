#!/usr/bin/env python3
"""The sh-elf-gcc view of every C unit: build/dc/src/<path>.c, written from src/<path>.c (never edited).

    python3 tools/dc_gcc_prepare.py [--cflags "..."] [-j N] [--unit NAME ...] [--json build/dc/prepare.json]

The modern Dreamcast build (make -f dc/Makefile, docs/dc-gcc-port.md) compiles every C unit under
src/ (whatever its name or folder; the set build.sh links) with sh-elf-gcc 16.2.0. The sources are written
for Hitachi SHC 5.x; the few places where gcc reads the same text differently are rewritten in the
scratch copy, each keeping the unit's line count so gcc's diagnostics point at the real line:

  * `#pragma inline_asm(f)` + `static T f(...) { SHC asm }`: SHC pastes the body at the call site
    with the arguments in R4-R7/FR4-FR11 and takes the result from R0/FR0. Here the body becomes a
    real SH-4 function in a top-level __asm__ block (section .text.dcasm.<unit>.<f>, GAS syntax:
    labels made local, H'xx -> 0x, .DATA.L/.DATA.W -> .long/.short, `rts; nop` appended unless the
    body already ends in its own RTS + delay slot), and the C definition becomes a declaration
    bound to that label with __asm__("..."). Calling it is the same contract: the SH ABI's argument
    and result registers, R0-R7/FR0-FR11 free, R8-R14/FR12-FR15 kept (audited below), XMTRX shared.
  * `a % b` with a non-literal b becomes `a % ((b) ?: 1)` (`%=` likewise): SHC's runtime gives
    x % 0 == 0 (src: asm _modls), gcc computes x - (x / 0) * 0 == x. The division itself goes
    through SHC's own _divls/_divlu (dc/dc_runtime.c), so x / 0 == 0 as on the retail disc.
  * a call whose arguments depend on each other's order (`f(pp[5]->m, (pp = o->p)[0]->m)`) is given temporaries that
    evaluate them right to left as SHC does; gcc for SH goes left to right. Checked on the preprocessed view.
  * a product that SHC rounds before it subtracts it (`c - a * b`, `a * b - c`) goes into __dc_unfused(): with
    -ffp-contract=on gcc would use one FMAC there too, as both do for `a * b + c`. And `x += f() * y` gets its factors
    in temporaries, because gcc would otherwise miss the FMAC. docs/dc-gcc-port.md, "Floating point".
  * a float sum or product of three or more terms is written in the order SHC computes it: `a - b + c * d` is
    (c * d + a) - b there, and another order gives another last bit. class Sums has the rule.
  * a polling loop - one whose test reads no variable the loop itself writes, so it only ends because an
    interrupt, DMA or callee changes something - reads the fixed-address globals of its test as volatile:
    `g` -> `(*(volatile __typeof__(g) *)&(g))`. gcc otherwise keeps them in a register where SHC re-reads
    them (the GD-ROM loader's wait for the next vblank spun 0x600000 iterations instead).
  * a loop with an empty body that only counts a local is a delay (the sound driver's start): its body gets an
    __asm__ gcc has to keep, because gcc removes the loop otherwise and SHC does not.
  * a hardware register or uncached address reached through a plain pointer (`*(int *)0xa080005c`, `REG(a)`, a
    pointer set from one) becomes volatile, so every access happens, in the order written.
  * an assignment to a cast (`(char *)p += n`) goes through a pointer, and `register` is dropped (it forbids taking
    the variable's address).
  * `extern volatile Fn f;` with a function typedef Fn loses the volatile: to GNU C it means "never returns".
  * va_start, as a macro (`&last + sizeof(last)`, rounded up to 4) or already expanded in place,
    becomes __dc_va_start (dc/dc_machine.h, gcc's __builtin_va_start): the units' own va_arg macros
    stay. SHC's frame layout is what made the original macro work; gcc's is different.
  * a hex pp-number glued to a sign (`0x12e-0x120`: one invalid token for gcc, two for SHC) gets a
    space (tools/dc_ctext.fix_text).
  * in a unit built with SHC -round=zero, a decimal float literal whose nearest float lies further from zero than
    the literal becomes the hexadecimal literal of the float below it (0.1f -> 0x1.999998p-4f), the value SHC
    stores. Those units are compiled with -frounding-math, so gcc leaves inexact constant arithmetic to the FPU.
  * a local declaration gcc reports as conflicting with dc/dc_machine.h (the _builtin_* intrinsics)
    or with a later definition in the same unit is cut (tools/dc_ctext.strip_declarations).

  * FIXUPS: the functions that fall off their end with the result still used, read a variable before it is set, leave
    out an argument or call assembly that breaks the ABI get the value the SHC code really has there (read from the
    ROM); gcc would pick any register.

Per-unit flags (unit_flags): -m4-single instead of -m4-single-only for SHC -fpu=mixed or -fpu=double (the 64-bit
`long double` runtime: 64-bit doubles, single-precision mode at entry, the FPSCR contract of SHC -fpu=mixed; the DR4
argument layout is the same), -frounding-math for -round=zero, and no -mnomacsave for -macsave=1.

Writes build/dc/units.mk (the object list and per-unit flags for dc/Makefile) and, with --json, a
report of every rewrite. Unchanged views keep their timestamps, so make only recompiles what moved.
Exit status 1 when a unit still fails to compile (the errors are printed).
"""
import argparse
import concurrent.futures
import json
import os
import re
import shlex
import struct
import subprocess
import sys
from fractions import Fraction
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
sys.path.insert(0, str(ROOT / 'tools' / '1-2-baseline'))
import toolpath  # noqa: E402,F401
import dc_ctext as prep  # noqa: E402
from dc_ctext import parse_output  # noqa: E402

SCRATCH = 'build/dc'
MACHINE_H = 'dc/dc_machine.h'
# Same choice as dc/Makefile: $SH_ELF, else ~/dc-tools/sh-elf if present, else the one `make toolchain` builds.
SH_ELF = os.environ.get('SH_ELF') or next(
    (p for p in (os.path.expanduser('~/dc-tools/sh-elf'),) if os.path.isdir(p)), str(ROOT / 'tools' / 'sh-elf'))
# Kept in sync with dc/Makefile (which passes its own with --cflags).
DEFAULT_CFLAGS = ('-ml -O2 -mrenesas -std=gnu89 -ffreestanding -fno-builtin '
                  '-fno-strict-aliasing -fwrapv -fno-delete-null-pointer-checks -ffp-contract=on '
                  '-fno-tree-loop-distribute-patterns -fno-aggressive-loop-optimizations -fno-inline -fno-ipa-pure-const -fno-ipa-modref '
                  '-ffunction-sections -fdata-sections -fno-common -fno-merge-constants '
                  '-w -DTARGET_DC_GCC -DDREAMCAST -include dc/dc_machine.h -Iinclude -Isrc')
FPU_SINGLE_ONLY = '-m4-single-only'
FPU_MIXED = '-m4-single'
DEFAULT_UNIT_FLAGS = '-m4-single-only -mnomacsave -frounding-math'      # dc/Makefile's DC_UNIT_FLAGS
MAX_PASSES = 6
ARITY_MSG = re.compile(r"^too (?:many|few) arguments to function '([^']+)'; expected (\d+), have \d+$")


# ----------------------------------------------------------------------------------------------------------------
# units

def load_units(root=ROOT):
    """[(name, rel path, SHC options)] of every C unit build.sh links (tools/1-2-baseline/units.py)."""
    cwd = os.getcwd()
    os.chdir(root)
    try:
        import units as U
        paths = dict(U.unit_sources())
        out = []
        for name, _s, _e, _d, _fill, _align, _tag, opts in U.units():
            out.append((name, Path(paths[name]).as_posix(), list(opts)))
        return out
    finally:
        os.chdir(cwd)


def unit_flags(opts):
    """The gcc flags that follow from the unit's SHC options."""
    flags = [FPU_MIXED if any(o in ('-fpu=mixed', '-fpu=double') for o in opts) else FPU_SINGLE_ONLY]
    if '-macsave=1' not in opts:
        flags.append('-mnomacsave')
    if '-round=zero' in opts:
        flags.append('-frounding-math')
    return ' '.join(flags)


def object_path(rel):
    return f'{SCRATCH}/obj/{rel[:-2]}.o'


# ----------------------------------------------------------------------------------------------------------------
# #pragma inline_asm -> GAS function

PRAGMA_ASM = re.compile(r'^[ \t]*#[ \t]*pragma[ \t]+inline_asm[ \t]*\(((?:[^()]|\(\s*size\s*=\s*\d+\s*\))*)\)[^\n]*$', re.M)
PRAGMA_SIZE = re.compile(r'\(\s*size\s*=\s*\d+\s*\)')
LABEL_RE = re.compile(r'^([A-Za-z_$][\w$]*)\s*:\s*(.*)$')
HEX_RE = re.compile(r"\bH'([0-9A-Fa-f]+)")
CALLEE_SAVED_GPR = re.compile(r'^R(8|9|1[0-5])$', re.I)


def asm_symbol(unit, func):
    return f'dcasm_{unit}_{func}'


def _operands(stmt):
    parts = stmt.split(None, 1)
    return parts[0].upper(), (parts[1] if len(parts) > 1 else '')


def audit_body(stmts):
    """Registers an inline_asm body changes that a gcc caller expects preserved: [(statement, reason)].

    Tracks FPSCR.FR (after FRCHG, FR0-FR15 name the back bank) and FPSCR.SZ (after FSCHG an odd FRn is XDn-1,
    a back-bank pair), so XMTRX writes are not mistaken for FR12-FR15 writes. FR12-FR15 pushed on the stack
    by the body itself count as saved; R15 must come back balanced; R8-R14 must not be written."""
    bad, fr, sz, saved, fpul_saved, r15 = [], False, False, set(), set(), 0
    for kind, text in stmts:
        if kind != 'insn':
            continue
        op, args = _operands(text)
        ops = [a.strip().upper() for a in args.split(',')] if args else []
        if op == 'FRCHG':
            fr = not fr
            continue
        if op == 'FSCHG':
            sz = not sz
            continue
        if any(a == '@-R15' for a in ops):
            r15 -= 4 if not (op.endswith('.W') or op.endswith('.B')) else 0
            if op.startswith('FMOV') and ops[0].startswith('FR') and not fr:
                saved.add(int(ops[0][2:]))
        if any(a == '@R15+' for a in ops):
            r15 += 4
        if op == 'FLDS' and len(ops) == 2 and ops[0].startswith('FR') and ops[1] == 'FPUL' and not fr:
            n = int(ops[0][2:])
            saved.add(n)
            fpul_saved.add(n)
            continue
        if op == 'FSTS' and len(ops) == 2 and ops[0] == 'FPUL' and ops[1].startswith('FR'):
            fpul_saved.discard(int(ops[1][2:]))
            continue
        if op == 'ADD' and len(ops) == 2 and ops[1] == 'R15':
            r15 += int(ops[0].lstrip('#'), 0)
        if not ops or op in ('CMP/EQ', 'CMP/HI', 'CMP/HS', 'CMP/GE', 'CMP/GT', 'CMP/PL', 'CMP/PZ', 'TST', 'FCMP/EQ',
                             'FCMP/GT', 'PREF', 'OCBI', 'OCBP', 'OCBWB', 'BF', 'BT', 'BRA', 'BSR', 'JMP', 'JSR',
                             'BF/S', 'BT/S', 'MOVCA.L'):
            continue
        dest = ops[-1]
        for a in ops:
            m = re.match(r'^@-?(R\d+)\+?$', a)
            if m and m.group(1) != 'R15' and CALLEE_SAVED_GPR.match(m.group(1)) and (a.startswith('@-') or a.endswith('+')):
                bad.append((text, f'modifies {m.group(1)}'))
        if CALLEE_SAVED_GPR.match(dest) and dest != 'R15':
            bad.append((text, f'writes {dest}'))
        m = re.match(r'^(FR|DR|FV)(\d+)$', dest)
        if m and not fr:
            kind_, n = m.group(1), int(m.group(2))
            regs = {'FR': [n], 'DR': [n, n + 1], 'FV': [n, n + 1, n + 2, n + 3]}[kind_]
            if kind_ == 'FR' and sz:
                regs = [] if n % 2 else [n, n + 1]
            if any(12 <= r <= 15 and r not in saved for r in regs):
                bad.append((text, f'writes {dest} (callee-saved FR12-FR15)'))
    if fpul_saved:
        bad.append(('(whole body)', f'FPUL-saved FR{sorted(fpul_saved)} not restored with FSTS'))
    if r15:
        bad.append(('(whole body)', f'R15 not restored ({r15:+d})'))
    return bad


def translate_inline_asm(unit, func, body_lines):
    """SHC inline_asm body -> (GAS lines, audit problems). Labels become .L<sym>_<label>."""
    sym = asm_symbol(unit, func)
    stmts = []
    for raw in body_lines:
        line = re.sub(r'/\*.*?\*/', '', raw).split(';', 1)[0].strip()
        while line:
            m = LABEL_RE.match(line)
            if m and not line.upper().startswith(('.DATA', '.IMPORT')):
                stmts.append(('label', m.group(1)))
                line = m.group(2).strip()
                continue
            stmts.append(('insn' if not line.startswith('.') else 'dir', line))
            break
    labels = {t for k, t in stmts if k == 'label'}

    def ren(text):
        text = HEX_RE.sub(lambda m: '0x' + m.group(1), text)
        return re.sub(r'\b[A-Za-z_$][\w$]*\b', lambda m: f'.L{sym}_{m.group(0)}' if m.group(0) in labels else m.group(0),
                      text)

    out = []
    i = 0
    while i < len(stmts):
        kind, text = stmts[i]
        if kind == 'label':
            # a label in front of .DATA.L needs the alignment before it
            j = i
            while j < len(stmts) and stmts[j][0] == 'label':
                j += 1
            if j < len(stmts) and stmts[j][1].upper().startswith('.DATA.L'):
                out.append('.balign 4')
            out.append(f'.L{sym}_{text}:')
            i += 1
            continue
        up = text.upper()
        if up.startswith('.IMPORT') or up.startswith('.EXPORT'):
            pass
        elif up.startswith('.DATA.L'):
            if not (i > 0 and stmts[i - 1][0] == 'label'):
                out.append('.balign 4')
            out.append('.long ' + ren(text[7:].strip()))
        elif up.startswith('.DATA.W'):
            out.append('.short ' + ren(text[7:].strip()))
        elif up.startswith('.DATA.B'):
            out.append('.byte ' + ren(text[7:].strip()))
        elif kind == 'dir':
            raise ValueError(f'{unit}: unsupported inline_asm directive in {func}: {text}')
        else:
            op, args = _operands(text)
            if op == 'FMOV.S' and '@' not in args:
                text = 'FMOV ' + args      # SHC spells the register move FMOV.S; GAS only accepts FMOV
            out.append(ren(text))
        i += 1
    insns = [t for k, t in stmts if k == 'insn']
    ends_with_rts = len(insns) >= 2 and _operands(insns[-2])[0] in ('RTS', 'RTE')
    if not ends_with_rts:
        out += ['rts', 'nop']
    return out, audit_body(stmts)


def c_string(s):
    return '"' + s.replace('\\', '\\\\').replace('"', '\\"') + '\\n"'


def _bank_state(body_lines):
    """(FRCHG parity, FSCHG parity, R15 change in bytes) of a body: what it leaves for the next piece."""
    fr = sz = r15 = 0
    for l in body_lines:
        s = re.sub(r'/\*.*?\*/', '', l).split(';', 1)[0].strip()
        s = LABEL_RE.match(s).group(2).strip() if LABEL_RE.match(s) and not s.startswith('.') else s
        if not s:
            continue
        op, args = _operands(s)
        ops = [x.strip().upper() for x in args.split(',')] if args else []
        fr ^= op == 'FRCHG'
        sz ^= op == 'FSCHG'
        r15 -= 4 * sum(1 for x in ops if x == '@-R15')
        r15 += 4 * sum(1 for x in ops if x == '@R15+')
        if op == 'ADD' and len(ops) == 2 and ops[1] == 'R15':
            r15 += int(ops[0].lstrip('#'), 0)
    return fr, sz, r15


DEF_RE = r'(^|\n)([ \t]*)((?:static[ \t]+)?)([^\n;{{}}#]*?\b{name}[ \t]*\((?:[^()]|\([^()]*\))*\))[ \t]*\n?[ \t]*\{{'


def find_inline_asm(unit, text):
    """[{'name', 'pragma': (start, end), 'start', 'end', 'head', 'body'}] in source order."""
    funcs = []
    for pm in PRAGMA_ASM.finditer(text):
        names = [n.strip() for n in PRAGMA_SIZE.sub('', pm.group(1)).split(',') if n.strip()]
        pos = pm.end()
        for name in names:
            dm = re.compile(DEF_RE.format(name=re.escape(name))).search(text, pos)
            if not dm:
                raise ValueError(f'{unit}: inline_asm function {name} has no definition after its #pragma')
            close = text.find('\n}', dm.end())
            if close < 0:
                raise ValueError(f'{unit}: inline_asm function {name}: no closing brace')
            funcs.append({'name': name, 'pragma': (pm.start(), pm.end()), 'start': dm.start(2), 'end': close + 2,
                          'head': ' '.join(dm.group(4).split()), 'body': text[dm.end():close].split('\n')})
    funcs.sort(key=lambda f: f['start'])
    return funcs


def chain_inline_asm(unit, text, funcs):
    """Group inline_asm pieces that SHC relies on running back to back: a piece that leaves FPSCR.FR or
    FPSCR.SZ flipped (and the live R4/R5 cursor) is continued by the following pieces until both bits are
    restored. Each chain's caller must call its pieces consecutively; the chain becomes one GAS function at
    its head and the others are empty. Returns [[func, ...], ...] (singletons for ordinary pieces)."""
    chains, i = [], 0
    while i < len(funcs):
        fr, sz, r15 = _bank_state(funcs[i]['body'])
        chain = [funcs[i]]
        j = i + 1
        while (fr or sz or r15) and j < len(funcs) and funcs[j]['head'].split('(')[1].strip(' )') in ('void', ''):
            f2, s2, r2 = _bank_state(funcs[j]['body'])
            fr ^= f2
            sz ^= s2
            r15 += r2
            chain.append(funcs[j])
            j += 1
        if len(chain) > 1:
            if sz or r15:
                raise ValueError(f'{unit}: inline_asm chain {[f["name"] for f in chain]} leaves FPSCR.SZ or R15 changed')
            call = r'\s*'.join(re.escape(f['name']) + (r'\s*\([^;]*\)\s*;' if k == 0 else r'\s*\(\s*\)\s*;')
                               for k, f in enumerate(chain))
            if not re.search(call, text):
                raise ValueError(f'{unit}: inline_asm chain {[f["name"] for f in chain]} is not called back to back')
        chains.append(chain)
        i = j
    return chains


def rewrite_inline_asm(unit, text):
    """Replace every #pragma inline_asm function with a GAS function. (text, [records], [audit problems])"""
    funcs = find_inline_asm(unit, text)
    if not funcs:
        return text, [], []
    chains = chain_inline_asm(unit, text, funcs)
    records, problems, repl = [], [], {}
    for chain in chains:
        for k, f in enumerate(chain):
            body = sum((g['body'] for g in chain), []) if k == 0 else []
            gas, bad = translate_inline_asm(unit, f['name'], body)
            problems += [(f['name'], s, r) for s, r in bad]
            sym = asm_symbol(unit, f['name'])
            lines = [c_string(f'\t.section .text.dcasm.{unit}.{f["name"]},"ax",@progbits'), c_string('\t.balign 4'),
                     c_string(f'\t.type {sym},@function'), c_string(f'{sym}:')]
            lines += [c_string(g if g.endswith(':') else '\t' + g) for g in gas]
            lines += [c_string(f'\t.size {sym},.-{sym}'), c_string('\t.previous')]
            # spread over the definition's lines so the unit keeps its line count
            n_nl = text.count('\n', f['start'], f['end'])
            first = f'extern {f["head"]} __asm__("{sym}"); __asm__(' + lines[0]
            chunks = [''] * n_nl
            for i, s in enumerate(lines[1:]):
                chunks[min(i, n_nl - 1)] += s
            chunks[-1] += ');'
            repl[f['start']] = (f['end'], '\n'.join([first] + chunks))
            records.append({'function': f['name'], 'symbol': sym, 'gas_lines': len(gas),
                            'chain': [g['name'] for g in chain] if len(chain) > 1 else []})
    for f in funcs:
        a, b = f['pragma']
        repl.setdefault(a, (b, f'/* dc: inline_asm({f["name"]}) -> GAS */'))
    out, pos = [], 0
    for a in sorted(repl):
        b, s = repl[a]
        if a < pos:
            continue
        out += [text[pos:a], s]
        pos = b
    out.append(text[pos:])
    return ''.join(out), records, problems


# ----------------------------------------------------------------------------------------------------------------
# va_start

VA_START_DEFINE = re.compile(r'^[ \t]*#[ \t]*define[ \t]+va_start[ \t]*\([^)]*\)(?:[^\n]*\\\n)*[^\n]*$', re.M)
# an already-expanded va_start statement: (ap) = ... &(last) + sizeof(last) ... % 4u ... ;
VA_START_EXPANDED = re.compile(
    r'(?P<lead>^[ \t]*)(?P<stmt>\(\s*\(?\s*void\s*\)\s*\(\s*\(\s*(?P<ap>\w+)\s*\)\s*=[^;\n]*?'
    r'&\s*\(\s*(?P<last>\w+)\s*\)\)?\s*\+\s*\(?\s*sizeof\s*\(\s*(?P=last)\s*\)[^;\n]*%\s*4[uU][^;\n]*);', re.M)


def rewrite_va_start(text):
    fixes = []

    def define(m):
        nl = m.group(0).count('\n')
        fixes.append({'kind': 'va_start macro', 'line': text.count('\n', 0, m.start()) + 1})
        return '#define va_start(ap, last) __dc_va_start(ap, last)' + '\n' * nl

    text = VA_START_DEFINE.sub(define, text)

    def expanded(m):
        fixes.append({'kind': 'va_start expanded', 'line': text.count('\n', 0, m.start()) + 1,
                      'function': m.group('last')})
        return f"{m.group('lead')}__dc_va_start({m.group('ap')}, {m.group('last')});"

    return VA_START_EXPANDED.sub(expanded, text), fixes


# ----------------------------------------------------------------------------------------------------------------
# a % b -> a % ((b) ?: 1)

PUNCT = ('->', '++', '--', '<<=', '>>=', '<<', '>>', '<=', '>=', '==', '!=', '&&', '||', '%=', '+=', '-=', '*=',
         '/=', '&=', '|=', '^=')
TYPE_WORDS = {'void', 'char', 'short', 'int', 'long', 'float', 'double', 'signed', 'unsigned', 'const', 'volatile',
              'struct', 'union', 'enum'}
INT_LITERAL = re.compile(r'^(0[xX][0-9a-fA-F]+|\d+)[uUlL]*$')


def merged_tokens(text):
    """Code tokens (dc_ctext.scan) with the multi-character punctuators joined."""
    toks, _ = prep.scan(text)
    out = []
    for t in toks:
        prev = out[-1] if out else None
        if (prev is not None and prev.end == t.start and len(t.text) == 1 and not re.match(r'[\w"\'.]', t.text)
                and not re.match(r'[\w"\'.]', prev.text)
                and any(p.startswith(prev.text + t.text) for p in PUNCT)):
            out[-1] = prep.Tok(prev.start, t.end, prev.line, prev.col, prev.text + t.text)
            continue
        out.append(t)
    return out


def _match(toks, i):
    """Index of the bracket closing toks[i]."""
    pair = {'(': ')', '[': ']', '{': '}'}[toks[i].text]
    depth = 0
    for j in range(i, len(toks)):
        if toks[j].text == toks[i].text:
            depth += 1
        elif toks[j].text == pair:
            depth -= 1
            if depth == 0:
                return j
    raise ValueError('unbalanced brackets')


def _is_type_name(toks, i, j, after):
    """toks[i:j] is the inside of '( ... )' and `after` the token that follows: a cast?"""
    inner = [t.text for t in toks[i:j]]
    if not inner or not all(re.match(r'^[A-Za-z_]\w*$', x) or x == '*' for x in inner):
        return False
    if any(x in TYPE_WORDS for x in inner) or inner[-1] == '*':
        return True
    return bool(after) and (re.match(r'^[A-Za-z_\d"\']', after.text) is not None or after.text in ('(', '~', '!'))


def _postfix(toks, j):
    while j < len(toks):
        x = toks[j].text
        if x in ('[', '('):
            j = _match(toks, j) + 1
        elif x in ('.', '->'):
            j += 2
        elif x in ('++', '--'):
            j += 1
        else:
            break
    return j


def _cast_expr(toks, j):
    """End index (exclusive) of the cast-expression starting at toks[j]."""
    x = toks[j].text
    if x == '(':
        k = _match(toks, j)
        after = toks[k + 1] if k + 1 < len(toks) else None
        if _is_type_name(toks, j + 1, k, after):
            return _cast_expr(toks, k + 1)
        return _postfix(toks, k + 1)
    if x in ('++', '--'):
        return _cast_expr(toks, j + 1)
    if x in ('&', '*', '+', '-', '~', '!'):
        return _cast_expr(toks, j + 1)
    if x == 'sizeof':
        if toks[j + 1].text == '(':
            k = _match(toks, j + 1)
            after = toks[k + 1] if k + 1 < len(toks) else None
            if _is_type_name(toks, j + 2, k, after) and not (after and after.text in ('[', '.', '->')):
                return k + 1
        return _cast_expr(toks, j + 1)
    j += 1
    while x.startswith('"') and j < len(toks) and toks[j].text.startswith('"'):
        j += 1
    return _postfix(toks, j)


def _assign_rhs_end(toks, j):
    depth = 0
    while j < len(toks):
        x = toks[j].text
        if x in ('(', '[', '{'):
            depth += 1
        elif x in (')', ']', '}'):
            if depth == 0:
                return j
            depth -= 1
        elif x in (';', ',') and depth == 0:
            return j
        j += 1
    return j


def rewrite_modulo(text):
    """`a % b` -> `a % ((b) ?: 1)` and `a %= b` -> `a %= ((b) ?: 1)` for every non-literal b. (text, n)"""
    toks = merged_tokens(text)
    edits = []
    for i, t in enumerate(toks):
        if t.text not in ('%', '%='):
            continue
        j = i + 1
        end = _cast_expr(toks, j) if t.text == '%' else _assign_rhs_end(toks, j)
        if end - j == 1 and INT_LITERAL.match(toks[j].text) and int(re.sub(r'[uUlL]+$', '', toks[j].text), 0):
            continue
        edits.append((toks[j].start, toks[j].start, '(('))
        edits.append((toks[end - 1].end, toks[end - 1].end, ') ?: 1)'))
    return prep.apply_edits(text, edits), len(edits) // 2


# ----------------------------------------------------------------------------------------------------------------
# polling loops: volatile reads of the globals an interrupt changes

KEYWORDS = {'__dc_unfused', '__builtin_assoc_barrier', 'if', 'while', 'for', 'switch', 'return', 'sizeof', 'do', 'else', 'case', 'default', 'goto', 'break',
            'continue'} | TYPE_WORDS | {'static', 'extern', 'register', 'auto', 'typedef'}
ASSIGN_OPS = {'=', '+=', '-=', '*=', '/=', '%=', '&=', '|=', '^=', '<<=', '>>=', '++', '--'}
_GLOBALS = None


def fixed_globals(root=ROOT):
    """Names of the globals at fixed addresses (symbols.txt): the ones interrupt handlers and DMA write."""
    global _GLOBALS
    if _GLOBALS is None:
        _GLOBALS = {p[1] for p in (l.split() for l in (Path(root) / 'symbols.txt').read_text(errors='replace')
                                   .splitlines()) if len(p) == 2 and not p[0].startswith('#')}
    return _GLOBALS


def _ident(tok):
    return re.match(r'^[A-Za-z_]\w*$', tok.text) is not None and tok.text not in KEYWORDS


def _stmt_end(toks, j):
    """End index (inclusive) of the statement starting at toks[j]."""
    if toks[j].text == '{':
        return _match(toks, j)
    if toks[j].text in ('if', 'while', 'for', 'switch'):
        k = _match(toks, j + 1)
        e = _stmt_end(toks, k + 1)
        if toks[j].text == 'if' and e + 1 < len(toks) and toks[e + 1].text == 'else':
            e = _stmt_end(toks, e + 2)
        return e
    if toks[j].text == 'do':
        e = _stmt_end(toks, j + 1)
        return _match(toks, e + 2) + 1          # while ( ... ) ;
    while j < len(toks) and toks[j].text != ';':
        if toks[j].text in ('(', '[', '{'):
            j = _match(toks, j)
        j += 1
    return j


def _assigned(toks, a, b):
    """Base identifiers written in toks[a:b] (x = , x.f = , x[i] += , p->f++ , ++x ...)."""
    out = set()
    for k in range(a, b):
        if toks[k].text not in ASSIGN_OPS:
            continue
        if toks[k].text in ('++', '--') and k + 1 < b and _ident(toks[k + 1]):
            out.add(toks[k + 1].text)               # prefix
        q = k - 1                                    # walk back over the lvalue to its base identifier
        while q >= a:
            x = toks[q].text
            if x in (')', ']'):
                o = next((i for i in range(q, a - 1, -1) if toks[i].text == {')': '(', ']': '['}[x]
                          and _match(toks, i) == q), None)
                if o is None:
                    break
                q = o - 1
            elif _ident(toks[q]) and q > a and toks[q - 1].text in ('.', '->'):
                q -= 2
            else:
                break
        if q >= a and _ident(toks[q]):
            out.add(toks[q].text)
    return out


def _chain_end(toks, k, end):
    """Last token of the member/index chain starting at identifier k if it goes through a pointer and calls or
    writes nothing (`p->done`, `p->list[i].busy`), else None."""
    j, deref = k, False
    while j + 1 < end:
        t = toks[j + 1].text
        if t in ('->', '.') and j + 2 < end:
            deref |= t == '->'
            j += 2
        elif t == '[':
            m = _match(toks, j + 1)
            if any(x.text in ('(', '++', '--', '=') for x in toks[j + 2:m]):
                return None
            deref, j = True, m
        else:
            break
    if not deref or (j + 1 < len(toks) and toks[j + 1].text == '('):
        return None
    return j


def rewrite_polls(text, globals_):
    """In a loop whose test reads no variable the loop itself writes, gcc may keep a global the test reads in a
    register (on every path without a call: a call on some paths only is not enough, as the GD-ROM loader's
    vblank wait showed); SHC re-reads it every pass. Such a loop ends because an interrupt, DMA or a callee
    changes the global, so its fixed-address globals are read as volatile there (never wrong, at worst a reload):
    `g` -> `(*(volatile __typeof__(g) *)&(g))`. Also the `if (...) break/return/goto` tests of for(;;)/while(1)
    loops, and memory read through a pointer (`while (sys->loaded == 0) ;`). (text, [(line, names)])"""
    toks = merged_tokens(text)
    tests = []                                       # (cond start, cond end, body start, body end)
    for i, t in enumerate(toks):
        if t.text not in ('while', 'for') or i + 1 >= len(toks) or toks[i + 1].text != '(':
            continue
        try:
            ce = _match(toks, i + 1)
            if t.text == 'while' and i > 0 and toks[i - 1].text == '}':
                k = next(k for k in range(i - 1, -1, -1) if toks[k].text == '{' and _match(toks, k) == i - 1)
                if k > 0 and toks[k - 1].text == 'do':
                    tests.append((i + 2, ce, k, i - 1))
                    continue
            if ce + 1 >= len(toks):
                continue
            be = _stmt_end(toks, ce + 1)
        except (ValueError, StopIteration):
            continue
        cs = i + 2
        if t.text == 'for':                          # the test is the middle clause
            semis = [k for k in range(cs, ce) if toks[k].text == ';']
            if len(semis) != 2:
                continue
            cs, cend = semis[0] + 1, semis[1]
        else:
            cend = ce
        forever = (cs == cend) or (cend - cs == 1 and toks[cs].text == '1')
        if forever:                                  # for(;;) / while(1): the break/return tests inside
            for k in range(ce + 1, be):
                if toks[k].text == 'if' and toks[k + 1].text == '(':
                    ke = _match(toks, k + 1)
                    if toks[ke + 1].text in ('break', 'return', 'goto') or \
                            (toks[ke + 1].text == '{' and toks[ke + 2].text in ('break', 'return', 'goto')):
                        tests.append((k + 2, ke, ce + 1, be))
        else:
            tests.append((cs, cend, ce + 1, be))
    edits, done = {}, []
    for cs, cend, bs, be in tests:
        lo, hi = min(cs, bs), max(cend, be)
        written = _assigned(toks, lo, hi + 1)
        names = [k for k in range(cs, cend) if _ident(toks[k]) and not (k > 0 and toks[k - 1].text in ('.', '->'))
                 and not (k + 1 < len(toks) and toks[k + 1].text == '(')]
        if any(toks[k].text in written for k in names):
            continue
        inside = -1                                  # the last token of the chain before
        hits = []
        for k in names:
            if k <= inside:
                continue
            g = toks[k].text
            e = _chain_end(toks, k, cend)
            if e is not None and not (k > 0 and toks[k - 1].text in ('&', '*')):
                inside = e                           # memory reached through a pointer: p->done, p->busy[i]
                base = f'(*(volatile __typeof__({g}) *)&({g}))' if g in globals_ else g
                chain = text[toks[k].start:toks[e].end]
                new = base + text[toks[k].end:toks[e].end]
                edits[toks[k].start] = (toks[k].start, toks[e].end, f'(*(volatile __typeof__({chain}) *)&({new}))')
                hits.append(chain)
            elif g in globals_:
                edits[toks[k].start] = (toks[k].start, toks[k].end, f'(*(volatile __typeof__({g}) *)&({g}))')
                hits.append(g)
        if hits:
            done.append((toks[cs].line, sorted(set(hits))))
    return prep.apply_edits(text, list(edits.values())), done


DELAY = '{ __asm__ volatile ("nop\\n\\tnop"); }'       # with the count and the branch about SHC's instructions a pass


def rewrite_delays(text, globals_):
    """A loop that only counts a local (`for (i = 0x200000; i != 0; i--) ;`) waits: SHC keeps it, gcc removes it.
    The sound driver's start is such a wait; without it the driver clears the bank table written too early, and
    there is no sound. The empty body gets a statement gcc has to keep. (text, [line])"""
    toks, edits, lines = merged_tokens(text), [], []
    for i, t in enumerate(toks):
        if t.text not in ('while', 'for') or i + 1 >= len(toks) or toks[i + 1].text != '(':
            continue
        try:
            ce = _match(toks, i + 1)
        except (ValueError, StopIteration):
            continue
        if ce + 1 >= len(toks):
            continue
        if toks[ce + 1].text == ';':
            if t.text == 'while' and i > 0 and toks[i - 1].text in ('}', ';'):      # the end of a do statement?
                if toks[i - 1].text == '}':
                    k = next((k for k in range(i - 1, -1, -1) if toks[k].text == '{' and _match(toks, k) == i - 1), 0)
                    k -= 1
                else:
                    k = next((k for k in range(i - 2, -1, -1) if toks[k].text in (';', '{', '}', 'do')), 0)
                if k >= 0 and toks[k].text == 'do':
                    continue
            last = ce + 1
        elif toks[ce + 1].text == '{' and toks[ce + 2].text == '}':
            last = ce + 2
        else:
            continue
        semis = [k for k in range(i + 2, ce) if toks[k].text == ';']
        a = semis[0] + 1 if t.text == 'for' and semis else i + 2         # the first clause runs once
        head = range(a, ce)
        names = {toks[k].text for k in head if _ident(toks[k])}
        if len(names) != 1 or names & globals_ or not names & _assigned(toks, a, ce) \
                or any(toks[k].text in ('(', '[', '->', '.', '*') for k in head):
            continue
        edits.append((toks[ce + 1].start, toks[last].end, DELAY))
        lines.append(t.line)
    return prep.apply_edits(text, edits), lines


# ----------------------------------------------------------------------------------------------------------------
# what only SHC accepts: an assignment to a cast, the address of a register variable

def rewrite_cast_lvalues(text):
    """`(char *)p += n;` -> `(*(char * *)&(p)) += n;`: SHC assigns through a cast. (text, count)"""
    toks, edits = merged_tokens(text), []
    for i, t in enumerate(toks):
        # `*(char *)p = c` writes what p points to: no assignment to a cast
        if t.text != '(' or i and (_ident(toks[i - 1]) or toks[i - 1].text in ('*', ')', ']', 'sizeof', 'if', 'while', 'for', 'switch')):
            continue
        try:
            k = _match(toks, i)
            if k + 1 >= len(toks) or not _is_type_name(toks, i + 1, k, toks[k + 1]) or not _ident(toks[k + 1]):
                continue
            end = _postfix(toks, k + 2)
        except ValueError:
            continue
        if end < len(toks) and toks[end].text in ASSIGN_OPS - {'++', '--'}:
            edits += [(toks[i].start, toks[i].end, '(*('), (toks[k].start, toks[k].end, ' *)&('),
                      (toks[end - 1].end, toks[end - 1].end, '))')]
    return prep.apply_edits(text, edits), len(edits) // 3


def rewrite_register(text):
    """Drop `register`: it says nothing to gcc here, but forbids taking the variable's address. (text, count)"""
    edits = [(t.start, t.end, '') for t in merged_tokens(text) if t.text == 'register']
    return prep.apply_edits(text, edits), len(edits)


# ----------------------------------------------------------------------------------------------------------------
# what SHC does by itself and gcc only when told: every hardware access happens, in order; every call returns

HEX = re.compile(r'0[xX]([0-9a-fA-F]+)[uUlL]*$')
TYPE_WORDS = {'unsigned', 'signed', 'char', 'short', 'int', 'long', 'float', 'const', 'struct'}
OBJECT_MACRO = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(\w+)[ \t]+([^\n]*)$', re.M)
MACRO_DEREF = re.compile(r'(\*\s*\()((?:unsigned\s+|signed\s+)?\w+\s*\*+\s*\))')


def is_hardware(tok):
    """A literal in P2 (uncached), or in P4: store queues, on-chip registers."""
    m = HEX.match(tok)
    return bool(m) and (0xA0000000 <= int(m.group(1), 16) < 0xC0000000 or 0xE0000000 <= int(m.group(1), 16) < 1 << 32)


def rewrite_hardware(text):
    """`*(T *)0xa080005c`, REG(a) macros and the pointers set from such an address get a volatile T: gcc may
    otherwise read a register once and wait for ever on the copy. (text, number of edits)"""
    names = {m.group(1) for m in OBJECT_MACRO.finditer(text) if any(is_hardware(w) for w in re.findall(r'\w+', m.group(2)))}
    hot = lambda toks: any(is_hardware(t.text) or t.text in names for t in toks)  # noqa: E731
    toks = merged_tokens(text)
    if not hot(toks):
        return text, 0
    edits, pointers = {}, []
    for i, t in enumerate(toks):
        if t.text != '(':
            continue
        k = i + 1
        while k < len(toks) and (_ident(toks[k]) or toks[k].text in TYPE_WORDS):
            k += 1
        if k == i + 1 or k + 2 >= len(toks) or toks[k].text != '*' or toks[k + 1].text != ')':
            continue
        if any(x.text == 'volatile' for x in toks[i:k]):
            continue
        end = _match(toks, k + 2) if toks[k + 2].text == '(' else k + 2
        if not hot(toks[k + 2:end + 1]):
            continue
        edits[toks[i + 1].start] = (toks[i + 1].start, toks[i + 1].start, 'volatile ')
        back = i - 1
        while back > 0 and toks[back].text == '(':
            back -= 1
        if toks[back].text == '=' and _ident(toks[back - 1]) and toks[back - 2].text not in ('.', '->', ']'):
            pointers.append((back - 1, toks[back - 1].text))
    for at, name in pointers:                                # the declaration of the pointer: `[register] T *name`
        for k in range(at, 1, -1):
            if toks[k].text != name or toks[k - 1].text != '*':
                continue
            first = k - 1
            while first > 0 and toks[first - 1].text not in (';', '{', '}', '(', ')'):
                first -= 1
            if toks[first - 1].text in ('(', ')') or not _ident(toks[first]) and toks[first].text not in TYPE_WORDS | {
                    'register', 'extern', 'static'}:
                continue
            if not any(x.text in ('volatile', 'return') for x in toks[first:k]):
                edits[toks[first].start] = (toks[first].start, toks[first].start, 'volatile ')
            break
    for m in re.finditer(r'^[ \t]*#[ \t]*define[ \t]+\w+\([^)]*\)[^\n]*$', text, re.M):   # #define REG(a) (*(int *)(a))
        for d in MACRO_DEREF.finditer(m.group(0)):
            if 'volatile' not in d.group(0):
                at = m.start() + d.start(2)
                edits[at] = (at, at, 'volatile ')
    return prep.apply_edits(text, list(edits.values())), len(edits)


def rewrite_function_qualifiers(text):
    """`typedef void Fn(int); extern volatile Fn f;`: to GNU C a volatile function never returns (and a const one
    reads no memory), so gcc drops the code behind the call. The qualifier goes. (text, number of edits)"""
    n = 0
    for name in re.findall(r'\btypedef\s+[\w\s*]*?\b(\w+)\s*\([^()]*\)\s*;', text):
        text, k = re.subn(r'\b(?:volatile|const)\s+(?=' + name + r'\s+\w+\s*;)', '', text)
        n += k
    return text, n


# ----------------------------------------------------------------------------------------------------------------
# argument order: SHC evaluates a call's arguments right to left, gcc for SH left to right

DEFINE_BODY = re.compile(r'^[ \t]*#[ \t]*define[ \t]+(\w+)(\([^)]*\))?((?:[^\n]*\\\n)*[^\n]*)', re.M)


def function_macros(*texts):
    """Names of the function-like macros, without those that only rename a function (`#define fsca(a, s, c)
    _builtin_fsca(a, s, c)`): a use of one of these is a call like any other."""
    out = set()
    for t in texts:
        for m in DEFINE_BODY.finditer(t):
            if m.group(2) and not re.fullmatch(r'\w+' + re.escape(''.join(m.group(2).split())), ''.join(m.group(3).split())):
                out.add(m.group(1))
    return out


def _callee_start(toks, i):
    """Index of the first token of the expression called by the '(' at toks[i], or None when that '(' is no call
    (a cast, a parenthesised expression, if/while/for/switch, a declaration's parameter list)."""
    j = i - 1
    if j < 0:
        return None
    while True:
        x = toks[j].text
        if x in (')', ']'):
            o = next((k for k in range(j - 1, -1, -1) if toks[k].text == {')': '(', ']': '['}[x]
                      and _match(toks, k) == j), None)
            if o is None:
                return None
            if x == ')' and toks[o + 1].text != '*' and _is_type_name(toks, o + 1, j, toks[j + 1]):
                return None
            before = toks[o - 1] if o else None
            if before is not None and (_ident(before) or before.text in (')', ']')):
                j = o - 1
                continue
            return None if before is not None and before.text in KEYWORDS and x == ')' else o
        if not _ident(toks[j]):
            return None
        if j and toks[j - 1].text in ('.', '->'):
            j -= 2
            continue
        return j


def _arguments(toks, i, e):
    """[(first, end)] of the arguments between toks[i] = '(' and toks[e] = ')'."""
    out, cur, k = [], i + 1, i + 1
    while k < e:
        if toks[k].text in ('(', '[', '{'):
            k = _match(toks, k)
        elif toks[k].text == ',':
            out.append((cur, k))
            cur = k + 1
        k += 1
    return out + [(cur, e)] if cur < e else out


def _is_constant(toks, a, b):
    return all(re.match(r'^[\d."\'(){}+*/|&<>~-]', t.text) or t.text in TYPE_WORDS for t in toks[a:b]) or \
        (b - a == 2 and toks[a].text == '&' and _ident(toks[a + 1]))


def _has_effect(toks, a, b, effects=()):
    return any(toks[k].text in ASSIGN_OPS or toks[k].text in effects or
               (toks[k].text == '(' and k > a and _callee_start(toks, k) is not None) for k in range(a, b))


def ordered_calls(toks, depth=0, macros=(), effects=()):
    """{index of '(': (callee start, index of ')', arguments)} of the calls whose result can depend on the order
    their arguments are evaluated in: one argument calls or assigns, and another is not a constant. `effects` names
    the macro parameters that stand for a call or an assignment."""
    out, declaration = {}, False
    for i, t in enumerate(toks):
        if t.text in ('{', '}'):
            depth += 1 if t.text == '{' else -1
        if t.text in (';', '{', '}'):
            declaration = i + 1 < len(toks) and toks[i + 1].text in ('extern', 'typedef')
        if t.text != '(' or depth <= 0 or declaration or toks[i - 1].text in macros:
            continue
        s = _callee_start(toks, i)
        if s is None:
            continue
        e = _match(toks, i)
        args = _arguments(toks, i, e)
        active = [k for k, (a, b) in enumerate(args) if _has_effect(toks, a, b, effects)]
        if active and any(not _is_constant(toks, a, b) for k, (a, b) in enumerate(args) if [k] != active):
            out[i] = (s, e, args)
    return out


def rewrite_argument_order(text, macros=(), depth=0):
    """`f(A, B)` -> `({ __auto_type t2 = (B); __auto_type t1 = (A); f(t1, t2); })` for the calls ordered_calls()
    finds, in functions and in macro bodies. A plain variable stays in the call, as SHC reads it last, unless an
    argument to its left assigns it. (text, count)"""
    count = 0

    def one_pass(text, depth, effects=()):
        toks = merged_tokens(text)
        calls = ordered_calls(toks, depth, macros, effects)
        starts = {s: (i, e, args) for i, (s, e, args) in calls.items()}

        def render(a, b):
            """The text of toks[a:b], its calls rewritten."""
            nonlocal count
            out, pos, k = [], toks[a].start, a
            while k < b:
                if k not in starts or starts[k][1] >= b:
                    k += 1
                    continue
                i, e, args = starts.pop(k)
                count += 1
                n, temps, names = count, [], []
                for j in range(len(args) - 1, -1, -1):
                    x, y = args[j]
                    left = set().union(*(_assigned(toks, p, q) for p, q in args[:j]))
                    if _is_constant(toks, x, y) or (y - x == 1 and toks[x].text not in left
                                                       and toks[x].text not in effects):
                        names.append(render(x, y))
                        continue
                    temps.append(f'__auto_type __dc{n}_{j + 1} = ({render(x, y)}); ')
                    names.append(f'__dc{n}_{j + 1}')
                out += [text[pos:toks[k].start], '({ ', *temps, render(k, i), '(', ', '.join(reversed(names)), '); })']
                pos, k = toks[e].end, e + 1
            return ''.join(out) + text[pos:toks[b - 1].end]

        if not calls:
            return text
        return text[:toks[0].start] + render(0, len(toks)) + text[toks[-1].end:]

    def body(m):
        inner = m.group(3)
        if '#' in inner or '(' not in inner:
            return m.group(0)
        parameters = re.findall(r'\w+', m.group(2) or '')
        effects = [p for k, p in enumerate(parameters) if (m.group(1), k) in active]
        return m.group(0)[:m.start(3) - m.start()] + one_pass(inner, 1, effects)

    # the macro parameters that some use of the macro gives a call or an assignment
    toks, active = merged_tokens(text), set()
    for i, t in enumerate(toks[1:], 1):
        if t.text == '(' and toks[i - 1].text in macros:
            for k, (a, b) in enumerate(_arguments(toks, i, _match(toks, i))):
                if _has_effect(toks, a, b):
                    active.add((toks[i - 1].text, k))
    text = DEFINE_BODY.sub(body, text)
    return one_pass(text, depth), count


# ----------------------------------------------------------------------------------------------------------------
# a * b + c is one FMAC (rounded once) with SHC, a * b - c and c - a * b are not

SUM_START = {'(', '[', '{', '}', ',', ';', '?', ':', '&&', '||', '<', '>', '<=', '>=', '==', '!=', 'return',
             '=', '+=', '-=', '*=', '/='}
NUMBER = re.compile(r'^\.?\d')
POWER_OF_TWO = re.compile(r'^(?:1|2|4|8|16|32|64|128|256|512|1024)(?:\.0*)?[fFuUlL]*$')


def _strip(toks, a, b):
    """toks[a:b] without the parentheses and float casts around all of it, and the sign in front of it."""
    sign = 1
    while a < b:
        x = toks[a].text
        if x in ('-', '+') and _cast_expr(toks, a) == b:
            sign, a = -sign if x == '-' else sign, a + 1
        elif x == '(':
            e = _match(toks, a)
            if e == b - 1 and not _is_type_name(toks, a + 1, e, None):
                a, b = a + 1, e
            elif [t.text for t in toks[a + 1:e]] in (['float'], ['f32'], ['F32']):
                a = e + 1
            else:
                break
        else:
            break
    return sign, a, b


def _sum(toks, a, b, constants=()):
    """The terms of the additive expression at toks[a], at most up to b: ([(sign, start, end, kind)], end), kind being
    'product' (its last operation is a multiplication that can round), 'constant' or 'other'."""
    terms, sign = [], 1
    while a < b:
        k, op, factors = a, None, []
        while k < b:
            e = min(_cast_expr(toks, k), b)
            factors.append((op, k, e))
            if e >= b or toks[e].text not in ('*', '/', '%'):
                break
            op, k = toks[e].text, e + 1
        s = sign
        for _op, x, y in factors:
            s *= _strip(toks, x, y)[0]
        kind = 'other'
        if len(factors) > 1:
            exact = any(y - x == 1 and POWER_OF_TWO.match(toks[x].text) for _op, x, y in factors)
            if factors[-1][0] == '*' and not (exact and len(factors) == 2):
                kind = 'product'
        else:
            _s, x, y = _strip(toks, a, e)
            if y - x == 1 and (NUMBER.match(toks[x].text) or toks[x].text in constants):
                kind = 'constant'
            elif (x, y) != (a, e) and y > x:
                inner, end = _sum(toks, x, y, constants)
                if end == y and len(inner) == 1:
                    s *= inner[0][0]
                    kind = inner[0][3]
        terms.append((s, a, e, kind))
        a = e
        if a >= b or toks[a].text not in ('+', '-'):
            break
        sign, a = 1 if toks[a].text == '+' else -1, a + 1
    return terms, a


def unfused_products(toks, constants=()):
    """[(start, end)] of the products that SHC multiplies and rounds first and then adds or subtracts, where gcc's
    -ffp-contract=on would use one FMAC. SHC fuses a sum only: `a * b - c`, `c - a * b` and `a * -b + c` stay two
    operations, `a * b - 1.5f` is a sum with a constant."""
    out = []
    for i in range(1, len(toks)):
        if toks[i - 1].text not in SUM_START or toks[i].text in SUM_START and toks[i].text != '(':
            continue
        try:
            if toks[i - 1].text == '(' and _is_type_name(toks, i, _match(toks, i - 1), None):
                continue
            terms, _end = _sum(toks, i, len(toks), constants)
        except (ValueError, IndexError):
            continue
        before = toks[i - 1].text
        for k, (sign, a, b, kind) in enumerate(terms):
            if kind != 'product':
                continue
            if k == 0 and len(terms) > 1:
                other = terms[1]
                alone = sign < 0 or (other[0] < 0 and other[3] != 'constant')
            elif k == 0:
                alone = (before == '-=' and sign > 0) or (before == '+=' and sign < 0)
            else:
                alone = sign < 0
            if alone:
                out.append((a, b))
    return out


def saved_products(toks, constants=()):
    """[(start, operator, first token of the last factor, end)] of the statements `x += f() * b`: gcc evaluates a right
    side with a call into a temporary before it adds, so it would not use the FMAC SHC does."""
    out = []
    for i in range(1, len(toks) - 1):
        if toks[i].text not in ('+=', '-='):
            continue
        end = _assign_rhs_end(toks, i + 1)
        terms, e = _sum(toks, i + 1, end, constants)
        if e != end or len(terms) != 1 or terms[0][3] != 'product' or (terms[0][0] > 0) != (toks[i].text == '+='):
            continue
        k = i + 1
        while True:
            x = _cast_expr(toks, k)
            if x >= end:
                break
            k = x + 1
        start = _callee_start(toks, i)
        if k == i + 1 or start is None or not _has_effect(toks, i + 1, end):
            continue
        while toks[start - 1].text == '*':
            start -= 1
        if toks[start - 1].text in (';', '{', '}', ')', ':', 'else') and not _has_effect(toks, start, i):
            out.append((start, i, k, end))
    return out


def rewrite_products(text, constants=()):
    """Put the products unfused_products() finds in __dc_unfused() (dc/dc_machine.h), in functions and in macro
    bodies, and the factors of saved_products() in temporaries. (text, count)"""
    count = 0

    def one_pass(text, depth):
        nonlocal count
        toks = merged_tokens(text)
        if depth:
            toks = [prep.Tok(0, 0, 0, 0, '(')] + toks
        level, inside = depth, []
        for t in toks:
            level += {'{': 1, '}': -1}.get(t.text, 0)
            inside.append(level > 0)
        edits = []
        for a, b in unfused_products(toks, constants):
            if inside[a] and not all(NUMBER.match(t.text) or not re.match(r'\w', t.text) for t in toks[a:b]):
                edits += [(toks[a].start, 1, '__dc_unfused('), (toks[b - 1].end, 0, ')')]
        count += len(edits) // 2
        out, pos = [], 0
        for at, _order, rep in sorted(edits):
            out += [text[pos:at], rep]
            pos = at
        return ''.join(out) + text[pos:]

    def body(m):
        inner = m.group(3)
        if not m.group(2) or '#' in inner or '*' not in inner or '-' not in inner:
            return m.group(0)
        return m.group(0)[:m.start(3) - m.start()] + one_pass(inner, 1)

    text = DEFINE_BODY.sub(body, text)
    toks, edits = merged_tokens(text), []
    part = lambda a, b: text[toks[a].start:toks[b - 1].end]  # noqa: E731
    for n, (a, op, k, b) in enumerate(saved_products(toks, constants), 1):
        edits.append((toks[a].start, toks[b - 1].end, f'({{ __auto_type __dcf{n} = ({part(op + 1, k - 1)}); __auto_type '
                      f'__dcg{n} = ({part(k, b)}); {part(a, op + 1)} __dcf{n} * __dcg{n}; }})'))
    return one_pass(prep.apply_edits(text, edits), 0), count + len(edits)


# ----------------------------------------------------------------------------------------------------------------
# the order in which SHC adds and multiplies: each step rounds, so another order gives another last bit

class Term:
    """A float expression as SHC orders it. kind: 'sum' (parts: (sign, Term)), 'product' (parts: Term), 'quotient' (two
    parts), 'constant' or 'leaf'. deep: operations on its longest path. fixed: reads a struct member or calls something.
    name: the token of a plain variable."""

    def __init__(self, kind, start, end, parts=(), deep=0, fixed=False, name=None):
        self.kind, self.start, self.end, self.parts, self.name = kind, start, end, list(parts), name
        self.deep, self.fixed = deep, fixed


class Sums:
    """SHC's order for the float sums and products of a text's functions (measured with SHC 5.1r04, all options the
    units use). It drops the brackets inside a sum (`a - (b - c)` is `a - b + c`) and inside a product, and moves the
    constants to the end. If nothing in the expression reads a struct member or calls a function it also sorts the terms:
    more operations first, then variables next to each other by their declaration, and a sum starts with its first
    positive term. gcc keeps the order of the text.

    is_float: the set of token ranges (start, end) that gcc says are float, or None to find the questions to ask."""

    def __init__(self, text, macros=(), constants=(), is_float=None, globals_=frozenset()):
        self.text, self.macros, self.constants, self.is_float = text, set(macros) - set(constants), constants, is_float
        self.toks = merged_tokens(text)
        self.globals, self.asked, self.first = globals_, set(), {}
        self.function = []                           # for every token inside a function: where its definition starts
        depth, start, body = 0, 0, False
        for i, t in enumerate(self.toks):
            if t.text == '{':
                if depth == 0:                       # not a structure, an initializer or a list of constants
                    head = [x.text for x in self.toks[start:i]]
                    body = '(' in head and '=' not in head and 'typedef' not in head
                depth += 1
            self.function.append(start if depth and body else None)
            if t.text == '}':
                depth -= 1
            if depth == 0 and t.text in ('}', ';'):
                start = i + 1

    def float_at(self, a, b):
        self.asked.add((a, b))
        return self.is_float is None or (a, b) in self.is_float

    def declared(self, i):
        """Sort key of the variable toks[i]: globals, then parameters and locals, each in the order of the text."""
        name, start = self.toks[i].text, self.function[i]
        if name in self.globals:
            start = 0
        key = (start, name)
        if key not in self.first:
            self.first[key] = next(k for k in range(start, len(self.toks)) if self.toks[k].text == name)
        return (name not in self.globals, self.first[key])

    # -- reading an expression
    def unary(self, a, b):
        """(sign, Term) of the operand toks[a:b]."""
        toks, sign = self.toks, 1
        x = toks[a].text
        if x in ('-', '+') and _cast_expr(toks, a) == b:
            s, t = self.unary(a + 1, b)
            return (-s if x == '-' else s), t
        if x == '(':
            e = _match(toks, a)
            if e == b - 1 and not _is_type_name(toks, a + 1, e, None):
                terms, end = self.sum(a + 1, e)
                if end == e:
                    if not self.float_at(a + 1, e):
                        return 1, Term('leaf', a, b, deep=terms.deep + 1, fixed=terms.fixed)
                    if terms.kind == 'sum' and len(terms.parts) == 1:
                        return terms.parts[0]
                    return 1, terms
            elif e < b - 1 and [t.text for t in toks[a + 1:e]] in (['float'], ['f32'], ['F32']):
                if self.float_at(e + 1, b):
                    return self.unary(e + 1, b)
        inside = range(a, b)
        texts = [toks[k].text for k in inside]
        if b - a == 1 and (NUMBER.match(x) or x in self.constants):
            return 1, Term('constant', a, b)
        fixed = any(t in ('.', '->', '=', '++', '--') or t in self.macros or t.startswith('_builtin_') for t in texts) or \
            any(toks[k].text == '(' and k > a and _callee_start(toks, k) is not None for k in inside)
        if b - a == 1:
            whole = not self.float_at(a, b)          # an integer is converted first: one operation
            return 1, Term('leaf', a, b, deep=int(whole), fixed=fixed, name=None if whole else a)
        operators = sum(t in ('+', '-', '*', '/', '%', '&', '|', '^', '<<', '>>', '[', '(', '?', ':') for t in texts[1:])
        return sign, Term('leaf', a, b, deep=max(1, operators), fixed=fixed)

    def product(self, a, b):
        """((sign, Term), end) of the multiplicative expression at toks[a]."""
        toks = self.toks
        e = min(_cast_expr(toks, a), b)
        sign, left = self.unary(a, e)
        while e < b and toks[e].text in ('*', '/', '%'):
            op, k = toks[e].text, e + 1
            e = min(_cast_expr(toks, k), b)
            if op == '%':                            # integers
                left = Term('leaf', a, e, deep=left.deep + 1, fixed=True)
                continue
            s, right = self.unary(k, e)
            sign *= s
            parts = [left, right]
            if op == '*':
                parts = [p for t in parts for p in (t.parts if t.kind == 'product' else [t])]
            left = Term('product' if op == '*' else 'quotient', a, e, parts, fixed=any(p.fixed for p in parts))
            left.deep = self.chain(parts) if op == '*' else 1 + max(p.deep for p in parts)
            if all(p.kind == 'constant' for p in parts):
                sign, left = 1, Term('constant', a, e)      # SHC computes it; the signs stay in its text
            else:
                sign, left = self.converted(sign, left, a, e)
        return (sign, left), e

    def converted(self, sign, t, a, b):
        """(sign, t), or a leaf when toks[a:b] is an integer expression: SHC computes it as one and converts the result."""
        return (sign, t) if self.float_at(a, b) else (1, Term('leaf', a, b, deep=t.deep + 1, fixed=t.fixed))

    @staticmethod
    def chain(parts):
        """Operations on the longest path of parts[0] op parts[1] op parts[2] ..., the deepest one first."""
        deep = None
        for d in sorted((p.deep for p in parts), reverse=True):
            deep = d if deep is None else 1 + max(deep, d)
        return deep

    def sum(self, a, b):
        """(Term, end) of the additive expression at toks[a]."""
        toks, parts, sign, first = self.toks, [], 1, a
        while a < b:
            (s, t), a = self.product(a, b)
            s *= sign
            parts += [(s * x, p) for x, p in t.parts] if t.kind == 'sum' else [(s, t)]
            if len(parts) > 1 and not self.float_at(first, a):       # integers up to here
                parts = [(1, Term('leaf', first, a, deep=self.chain([p for _s, p in parts]) + 1,
                                  fixed=any(p.fixed for _s, p in parts)))]
            if a >= b or toks[a].text not in ('+', '-'):
                break
            sign, a = 1 if toks[a].text == '+' else -1, a + 1
        if len(parts) == 1 and parts[0][0] > 0:
            return parts[0][1], a
        return Term('sum', first, a, parts, self.chain([p for _s, p in parts]), any(p.fixed for _s, p in parts)), a

    # -- SHC's order
    def arranged(self, t):
        """(the parts of a sum or product in SHC's order, its constants)"""
        get = (lambda p: p[1]) if t.kind == 'sum' else (lambda p: p)
        last = [p for p in t.parts if get(p).kind == 'constant']
        parts = [p for p in t.parts if get(p).kind != 'constant']
        if t.fixed:
            return parts, last
        parts.sort(key=lambda p: -get(p).deep)
        k = 0
        while k < len(parts):                        # neighbouring plain variables: by declaration
            e = k
            while e < len(parts) and get(parts[e]).name is not None:
                e += 1
            parts[k:e] = sorted(parts[k:e], key=lambda p: self.declared(get(p).name))
            k = e + 1
        if t.kind == 'sum' and parts and parts[0][0] < 0:
            k = next((k for k, p in enumerate(parts) if p[0] > 0), 0)
            parts.insert(0, parts.pop(k))
        return parts, last

    def write(self, t):
        """The text of a Term in SHC's order, and its products' brackets kept as SHC groups them."""
        source = lambda x: self.text[self.toks[x.start].start:self.toks[x.end - 1].end]  # noqa: E731
        if t.kind in ('leaf', 'constant'):
            return source(t)
        if t.kind == 'quotient':
            return f'{self.factor(t.parts[0], "/")} / {self.factor(t.parts[1])}'
        parts, last = self.arranged(t)
        if t.kind == 'product':
            text = [self.factor(p, '*' if k == 0 else None) for k, p in enumerate(parts)]
            constant = ' * '.join(self.factor(p, '*' if k == 0 else None) for k, p in enumerate(last))
            return ' * '.join(text + ([constant if len(last) < 2 or not parts else f'({constant})'] if last else []))

        def joined(parts):
            out = ''
            for k, (s, p) in enumerate(parts):
                body = self.write(p)
                body = f'({body})' if p.kind == 'sum' or body[0] in '-+' else body
                out += ('-' if s < 0 else '') + body if k == 0 else (' + ' if s > 0 else ' - ') + body
            return out

        if last and parts and not t.fixed and all(s < 0 for s, _p in parts):       # nothing else to start with
            return (joined(last) if len(last) < 2 else f'({joined(last)})') + ''.join(' - ' + joined([(1, p)]) for _s, p in parts)
        if len(last) > 1 and parts:
            return f'{joined(parts)} + ({joined(last)})'
        return joined(parts + last)

    def factor(self, t, before=None):
        text = self.write(t)
        single = t.kind in ('leaf', 'constant') and _cast_expr(self.toks, t.start) == t.end
        return text if single or (t.kind in ('product', 'quotient') and before in ('*', '/')) else f'({text})'

    def rewrite(self):
        """(text, number of expressions put into SHC's order)"""
        toks, edits, judged = self.toks, [], set()
        for i in range(1, len(toks)):
            if i in judged or self.function[i] is None or toks[i - 1].text not in SUM_START | {'?', '+=', '-='} or \
                    toks[i].text in SUM_START and toks[i].text != '(':
                continue
            asked = set(self.asked)
            try:
                if toks[i - 1].text == '(' and _is_type_name(toks, i, _match(toks, i - 1), None):
                    continue
                t, end = self.sum(i, len(toks))
            except (ValueError, IndexError, StopIteration):
                self.asked = asked
                continue
            if not self.several(t) or end >= len(toks) or toks[end].text not in \
                    (';', ',', ')', ']', '}', ':', '?', '<', '>', '<=', '>=', '==', '!=', '&&', '||'):
                self.asked = asked
                continue
            if not self.float_at(i, end):
                continue
            judged.update(self.brackets(t))
            if not self.changes(t):
                continue
            old = self.text[toks[i].start:toks[end - 1].end]
            new = self.write(t)
            edits.append((toks[i].start, toks[end - 1].end, new + '\n' * (old.count('\n') - new.count('\n'))))
            judged.update(range(i, end))             # what its leaves hold is for the next pass
        return prep.apply_edits(self.text, edits), len(edits)

    def brackets(self, t):
        """The tokens of a Term outside its leaves, and the first one of each leaf."""
        if t.kind in ('leaf', 'constant'):
            return {t.start}
        inside = set()
        for p in t.parts:
            p = p[1] if t.kind == 'sum' else p
            inside |= set(range(p.start, p.end)) - self.brackets(p)
        return set(range(t.start, t.end)) - inside

    def several(self, t):
        """Has it a sum or product of three terms? Two have no order."""
        return len(t.parts) > 2 and t.kind != 'quotient' or \
            any(self.several(p[1] if t.kind == 'sum' else p) for p in t.parts)

    def changes(self, t):
        """Does SHC round in another order than the text says?"""
        if t.kind in ('leaf', 'constant'):
            return False
        get = (lambda p: p[1]) if t.kind == 'sum' else (lambda p: p)
        if any(self.changes(get(p)) for p in t.parts):
            return True
        if t.kind == 'quotient' or len(t.parts) < 3:
            return False
        return ' '.join(x.text for x in merged_tokens(self.write(t))) != ' '.join(x.text for x in self.toks[t.start:t.end])


FLOAT_QUESTION = re.compile(r'static assertion failed: "dc-float (\d+)"')


def ask_float(text, ranges, compile_text):
    """The token ranges of text that gcc says are float expressions. compile_text(text) returns gcc's messages."""
    toks, edits, ranges = merged_tokens(text), [], sorted(ranges)
    for n, (a, b) in enumerate(ranges):
        x = text[toks[a].start:toks[b - 1].end]
        kinds = ' || '.join(f'__builtin_types_compatible_p(__typeof__(({x}) + 0), {k})' for k in ('float', 'double'))
        edits.append((toks[a].start, -b, f'(({{ _Static_assert(!({kinds}), "dc-float {n}"); }}), '))
        edits.append((toks[b - 1].end, b - len(toks) * 2, ')'))
    out, pos = [], 0
    for at, _order, rep in sorted(edits, key=lambda e: (e[0], e[2] != ')', e[1])):
        out += [text[pos:at], rep]
        pos = at
    return {ranges[int(n)] for n in FLOAT_QUESTION.findall(compile_text(''.join(out) + text[pos:]))}


def rewrite_sums(text, compile_text, macros=(), constants=(), globals_=frozenset()):
    """Put the float sums and products into the order SHC computes them in. (text, count)"""
    count = 0
    for _ in range(MAX_PASSES):                      # an argument or index inside a rewritten sum comes next
        ask = Sums(text, macros, constants, None, globals_)
        ask.rewrite()
        if not ask.asked:
            break
        text, n = Sums(text, macros, constants, ask_float(text, ask.asked, compile_text), globals_).rewrite()
        count += n
        if not n:
            break
    return text, count


# ----------------------------------------------------------------------------------------------------------------
# SHC -round=zero: decimal literals are cut to float, gcc rounds them to the nearest one

FLOAT_LITERAL = re.compile(r'/\*.*?\*/|//[^\n]*|"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'|'
                           r'(?<![\w.])((?:\d+\.\d*|\.\d+)(?:[eE][-+]?\d+)?|\d+[eE][-+]?\d+)([fF]?)(?![\w.])', re.S)


def cut_float(literal):
    """The hexadecimal literal of the largest float not above the decimal literal, or None when the nearest float (what
    gcc stores) is that one already."""
    value = Fraction(literal)
    bits, = struct.unpack('<I', struct.pack('<f', float(value)))
    near = lambda b: struct.unpack('<f', struct.pack('<I', b))[0]  # noqa: E731
    # float() rounds to a double first, so the float can lie up to one step off either way
    while Fraction(near(bits)) > value:
        bits -= 1
    while Fraction(near(bits + 1)) <= value:
        bits += 1
    if Fraction(literal) - Fraction(near(bits)) < Fraction(near(bits + 1)) - Fraction(literal):
        return None
    mantissa, exponent = near(bits).hex().split('p')
    return f'{mantissa.rstrip("0").rstrip(".")}p{exponent}'


def rewrite_float_literals(text):
    """(text, number of literals written as the float SHC -round=zero stores)"""
    count = 0

    def one(m):
        nonlocal count
        cut = cut_float(m.group(1)) if m.group(1) else None
        if cut is None:
            return m.group(0)
        count += 1
        return cut + m.group(2)

    return FLOAT_LITERAL.sub(one, text), count


# ----------------------------------------------------------------------------------------------------------------
# one unit

def compile_cmd(path, cflags, fpu, cc):
    return [cc, *shlex.split(fpu), *shlex.split(cflags), '-fsyntax-only', '-fdiagnostics-column-unit=byte',
            '-fno-diagnostics-show-caret', '-Wno-error', str(path)]


# ----------------------------------------------------------------------------------------------------------------
# Values C leaves undefined but the game uses. Keyed by retail address (functions.txt has the name): (text in the
# function, replacement, what the SHC code does there). END is the closing brace. Each must apply exactly once.

END = '}'
LEFT = 'the opening camera eases at the rates the last task leaves in fr4 and fr5'
BELOW = 'below the cylinder this assembly returns with r0 as it was: never 0 in what SHC made of the callers'
FIXUPS = {
    0x8C0145E0: [('float d;', 'float d = 1.0f;', 'how hard the pad shakes is not set for a hit that does no damage: fr15 holds 1'),
                 ('float e;', 'float e = 1.0f;', '')],
    0x8C01CD20: [('int id = f->side;', 'extern int player_port(int) __asm__("_input_get_player_port");\n    int id = f->side;',
                  'called without its argument: r4 holds the side'),
                 ('input_get_player_port()', 'player_port(id)', '')],
    0x8C02392C: [('fighter_start_move(f);', 'fighter_start_move(f, move);', 'called without the move: it is in r5')],
    0x8C02B8E0: [(END, '    return 1;\n}', 'nothing returned: r0 still holds a field offset, so the caller takes it as true')],
    0x8C02D900: [('int level;', 'int level = 0;', 'set in a match only: elsewhere the stack holds 0 there, and the fighters are not tinted')],
    0x8C037884: [('Date date;', 'struct { unsigned short year; unsigned char month, day, hour, minute, second, rest[5]; } date;',
                  'the SDK also stores the age of the moon, one byte past the structure: into the saved pr in a tighter frame'),
                 ('syRtcGetDate(&date);', 'syRtcGetDate((Date *)&date);', '')],
    0x8C039D60: [('unsigned int i;', 'extern int pick_style(Fighter *, int) __asm__("_fighter_pick_borrowed_style");\n'
                  '    int load = 0;\n    unsigned int i;', 'whether to load the files at once is not passed: r5 is 0'),
                 ('fighter_pick_borrowed_style(&g_fighters[0]);', 'load = pick_style(&g_fighters[0], 0);', 'at first, and'),
                 ('fighter_pick_borrowed_style(&g_fighters[1]);', 'pick_style(&g_fighters[1], load);',
                  'an address after a call that did pick a style')],
    0x8C039EE0: [      # its result starts the match; a bare return leaves r0 = 0 (the load failed) or a field offset
        ('g_fighters[0].costume, 0))\n            return;\n        if (g_system.load_error)\n            return;',
         'g_fighters[0].costume, 0))\n            return 0;\n        if (g_system.load_error)\n            return 1;', ''),
        ('g_fighters[1].costume, 0))\n            return;\n        if (g_system.load_error)\n            return;',
         'g_fighters[1].costume, 0))\n            return 0;\n        if (g_system.load_error)\n            return 1;', ''),
        ('(g_stage_id))\n            return;\n        if (g_system.load_error)\n            return;',
         '(g_stage_id))\n            return 0;\n        if (g_system.load_error)\n            return 1;', '')],
    0x8C03B700: [('float least, bx, ax, bz, az;', 'float least, bx, ax, bz = 0.0f, az = 0.0f;',
                  'without the weapon that glows only x puts it far away: any number will do')],
    0x8C03FCCA: [('end = model_emit_shine_strips(to, &image, &draw->scale);',
                  'end = model_emit_shine_strips(to, &image, &draw->scale);\n    __asm__ volatile("" : : : "r14");',
                  'this assembly changes r14 and does not save it (no other retained function does): SHC had nothing there')],
    0x8C0454C0: [('float scale, x, y, z;', 'extern float dc_pose_time;\n    float scale = dc_pose_time, x, y, z;',
                  'compared with 19 before it is set: fr14 still holds the time in the motion')],
    0x8C045B40: [('body = g_pose_frame_bones;',
                  '{\n        extern float dc_pose_time;\n        dc_pose_time = time;\n    }\n    body = g_pose_frame_bones;',
                  'for pose_unpack_weapon')],
    0x8C04B86A: [('cloth_build_weapon_links(actor)', 'cloth_build_weapon_links(actor, given)', 'r5 still holds the parameter')],
    0x8C04CC28: [('*m = 1.0f;\n    m -= 4;', 'm -= 4;\n    m[3] = 1.0f;',
                  'the last corner goes one word past the matrix: over the saved registers in a tighter frame')],
    0x8C05C520: [('Work *v, *w;', 'Work *v = WORK, *w = WORK;', 'SHC works out the element to store to first')],
    0x8C0632BE: [(END, '    DC_LEAVE(y0, x0);\n}', LEFT)],
    0x8C068680: [('math_point_in_cylinder(&joints[3].x, &t->x, rad, w->min_y[i], w->max_y[i])',
                  '(w->min_y[i] > t->y || math_point_in_cylinder(&joints[3].x, &t->x, rad, w->min_y[i], w->max_y[i]))', BELOW)],
    0x8C06B9A0: [('math_point_in_cylinder(&bones[3].x, &self->x, reach, scene->low[i], scene->high[i])',
                  '(scene->low[i] > self->y || math_point_in_cylinder(&bones[3].x, &self->x, reach, scene->low[i], scene->high[i]))', BELOW)],
    0x8C070060: [('g_task_sq_ptr = (int *)(v + 1);\n                break;',
                  'g_task_sq_ptr = (int *)(v + 1);\n                DC_LEAVE(k, 0.0f);\n                break;', LEFT)],
    0x8C0713F8: [('int depth;', 'int depth = 0x8C00F000;', 'the jump past its assignment leaves the stack pointer in it')],
    0x8C0771C6: [('math_point_in_cylinder(&bones[3].x, &t->pos.x, 0.7f, ring->bottom[i], ring->top[i])',
                  '(ring->bottom[i] > t->pos.y || math_point_in_cylinder(&bones[3].x, &t->pos.x, 0.7f, ring->bottom[i], ring->top[i]))', BELOW)],
    0x8C07AFA0: [('math_point_in_cylinder(&bones[3].x, &t->pos.x, reach, s->low[i], s->high[i])',
                  '(s->low[i] > t->pos.y || math_point_in_cylinder(&bones[3].x, &t->pos.x, reach, s->low[i], s->high[i]))', BELOW)],
    0x8C07E258: [('math_point_in_cylinder(&bones[3].x, &t->pos.x, reach, s->low[i], s->high[i])',
                  '(s->low[i] > t->pos.y || math_point_in_cylinder(&bones[3].x, &t->pos.x, reach, s->low[i], s->high[i]))', BELOW),
                 ('unsigned u, v;', 'unsigned u = 0, v = 0;', 'never set: twice the stack pointer, a constant drift')],
    0x8C082420: [('Glow *g;', 'static Glow glow;\n    Glow *g;', 'its task pointer is never set and holds the stack'),
                 ('(Glow *)(t + 1)', '&glow', 'pointer: the words land in the saved registers'),
                 ('t->pos.y -= f->base_height * 0.07f / 615.0f;', ';', 'this one too')],
    0x8C08E16C: [('fade->level -= fade->slope;',
                  'fade->level -= fade->slope;\n        fade->step = step;\n'
                  '        DC_LEAVE(level, fade->covers ? (255.0f - level) / 3.0f : 255.0f);\n        return;', LEFT)],
    0x8C0905E0: [('goto done;', '{\n        task_destroy(task, 0);\n        DC_LEAVE(scale, 1.0f);\n        return;\n    }', LEFT)],
    0x8C090C80: [('smoke->speed_z = size;', 'smoke->speed_z = wait = size;', LEFT),
                 ('work->wait = rand() & 1;\n            }\n        }',
                  'work->wait = rand() & 1;\n            }\n        }\n'
                  '        math_load_matrix_and_translate(g_view_matrix, g_vec4_origin);\n'
                  '        DC_LEAVE_FIRST(wait);\n        return;', '')],
    0x8C092500: [('int alpha;', 'int alpha = 0;', 'never set, and the colours are drawn opaque')],
    0x8C0964E0: [('int x, z, k, j, a,', 'int x, z, k, j = 0, a,', 'never set: the stack pointer, which is in no range tested')],
    0x8C0B2F60: [('&list->scale[turn]);', '&list->scale[turn]);\n        force = ((float *)&list->scale[turn])[2];',
                  'never set: the callee leaves the last scale in fr4')],
    0x8C0C36F8: [('int result, flags;', 'int result = port, flags;', 'not ready: r4 still holds what the last call had'),
                 ('return;', 'return result;', 'r0 still holds the direction')],
    0x8C0CBD60: [(END, '    DC_LEAVE(y2, x2);\n}', LEFT)],
    0x8C0CD37E: [('p->px = 0.0f;', ';', 'p is never set: SHC clears three words 0x78BC bytes above'),
                 ('p->py = 0.0f;', ';', 'the stack pointer, in code'), ('p->pz = 0.0f;', ';', '')],
    0x8C0D28A0: [('step.y = -(rand_lfsr_unit() * 0.01f) + rand_lfsr_unit() * 0.01f;',
                  'step.y = ({ float down = rand_lfsr_unit(); -(down * 0.01f) + rand_lfsr_unit() * 0.01f; });',
                  'SHC works from left to right; gcc turns it into a subtraction and draws the other number first')],
    0x8C0DA000: [('*address = (page & *address) | ((unsigned int)v & 0x3FFFFFF);',
                  '*address = (page & *address) | ((unsigned int)v & 0x3FFFFFF);\n            DC_LEAVE(scroll, 2.0f);', LEFT)],
    0x8C0E6D40: [('float iz, s, x, y;', 'float iz = 0.0f, s, x = 0.0f, y = 0.0f;', 'behind the camera nothing sets them')],
    0x8C2211FC: [('buMount(drive);', 'return buMount(drive);', 'the result of the last call is still in r0'),
                 (END, '    return result;\n}', '')],
    0x8C22B584: [('Uint8 val;', 'Uint8 val[4];', 'the read stores four bytes: they reach the saved registers in a tighter frame'),
                 ('&val);', 'val);', ''), ('*err = val;', '*err = val[0];', '')],
}


def function_names(root=ROOT):
    names = {}
    for line in (Path(root) / 'functions.txt').read_text(errors='replace').splitlines():
        p = line.split()
        if len(p) >= 4 and p[0] == 'F':
            names[int(p[1], 16)] = p[3]
    return names


def body_of(text, name):
    """(start, end) of the braces of name's definition, end being the closing one, or None."""
    toks, _directives = prep.scan(text)
    for i, t in enumerate(toks):
        if t.text != name or i + 1 >= len(toks) or toks[i + 1].text != '(':
            continue
        depth, k = 0, i + 1
        while k < len(toks):
            depth += {'(': 1, ')': -1}.get(toks[k].text, 0)
            if depth == 0:
                break
            k += 1
        if k + 1 >= len(toks) or toks[k + 1].text != '{':
            continue
        depth, j = 0, k + 1
        while j < len(toks):
            depth += {'{': 1, '}': -1}.get(toks[j].text, 0)
            if depth == 0:
                return toks[k + 1].start, toks[j].start
            j += 1
    return None


def apply_fixups(text, names, fixups=None):
    """(text, [address applied]). A definition whose text no longer has the anchor exactly once stops the build."""
    done = []
    for address, edits in sorted((FIXUPS if fixups is None else fixups).items()):
        name = names.get(address)
        if name is None:
            raise SystemExit(f'[ERROR] FIXUPS: functions.txt has no function at {address:08x}')
        if name not in text or body_of(text, name) is None:
            continue
        for old, new, _why in edits:
            s, e = body_of(text, name)
            if old == END:
                text = text[:e] + new + text[e + 1:]
                continue
            if text.count(old, s, e) != 1:
                raise SystemExit(f'[ERROR] FIXUPS: {name} ({address:08x}) has {old!r} {text.count(old, s, e)} times, not once')
            at = text.index(old, s, e)
            text = text[:at] + new + text[at + len(old):]
        done.append(f'{address:08x}')
    return text, done


def transform(unit, text, opts=(), compile_text=None):
    """The text rewrites (everything except the declaration cuts). compile_text(text) returns gcc's messages: it tells
    which sums are float; without it they stay as they are. (text, report)"""
    report = {'inline_asm': [], 'audit': [], 'fixed': [], 'modulo': 0}
    text, fixed = prep.fix_text(text)
    report['fixed'] += [{'kind': f['kind'], 'line': f['line']} for f in fixed]
    text, report['fixups'] = apply_fixups(text, function_names())
    text, recs, problems = rewrite_inline_asm(unit, text)
    report['inline_asm'] = recs
    report['audit'] = [{'function': f, 'statement': s, 'reason': r} for f, s, r in problems]
    text, report['cast_lvalues'] = rewrite_cast_lvalues(text)
    text, report['register'] = rewrite_register(text)
    text, report['hardware'] = rewrite_hardware(text)
    text, report['function_qualifiers'] = rewrite_function_qualifiers(text)
    text, va = rewrite_va_start(text)
    report['fixed'] += va
    text, n = rewrite_modulo(text)
    report['modulo'] = n
    text, polls = rewrite_polls(text, fixed_globals())
    report['polls'] = [{'line': ln, 'globals': g} for ln, g in polls]
    text, report['delays'] = rewrite_delays(text, fixed_globals())
    constants = {m.group(1) for t in (text, *header_texts()) for m in OBJECT_MACRO.finditer(t)
                 if re.match(r'\(?-?\.?\d[\w.]*\)?\s*$', m.group(2))}
    report['sums'] = 0
    if compile_text:
        names = {m.group(1) for t in (text, *header_texts()) for m in OBJECT_MACRO.finditer(t)}
        text, report['sums'] = rewrite_sums(text, compile_text, names, constants, fixed_globals())
    text, report['argument_order'] = rewrite_argument_order(text, function_macros(text, *header_texts()))
    text, report['unfused'] = rewrite_products(text, constants)
    report['cut_literals'] = 0
    if '-round=zero' in opts:
        text, report['cut_literals'] = rewrite_float_literals(text)
    return text, report


_HEADERS = None


def header_texts(root=ROOT):
    global _HEADERS
    if _HEADERS is None:
        _HEADERS = [p.read_text(errors='replace') for d in ('include', 'src') for p in (Path(root) / d).rglob('*.h')]
    return _HEADERS


def order_left(root, path, cflags, cc):
    """The calls of a finished view, macros expanded, that still depend on gcc's argument order."""
    flags = [f for f in shlex.split(cflags) if f.startswith(('-D', '-I', '-std='))]
    r = subprocess.run([cc, '-E', '-P', *flags, str(path)], cwd=root, capture_output=True, text=True, errors='replace')
    toks = merged_tokens(r.stdout)
    return [' '.join(t.text for t in toks[s:e + 1])[:160] for s, e, _args in ordered_calls(toks).values()]


def prototype_old_style(text, func, decl_line, def_line):
    """Replace `T func();` on decl_line with the prototype of func's definition on def_line (same line count),
    or None when decl_line has no such empty-parenthesis declaration."""
    starts = prep.line_starts(text)
    end_of = lambda ln: starts[ln] if ln < len(starts) else len(text)  # noqa: E731
    dl = text[starts[decl_line - 1]:end_of(decl_line)]
    m = re.search(r'\b' + re.escape(func) + r'\s*\(\s*\)\s*;', dl)
    if not m:
        return None
    dm = re.compile(r'\b' + re.escape(func) + r'\s*\(((?:[^()]|\([^()]*\))*)\)').search(text, starts[def_line - 1])
    if not dm:
        return None
    params = ' '.join(dm.group(1).split())
    a = starts[decl_line - 1] + m.start()
    b = starts[decl_line - 1] + m.end()
    return text[:a] + f'{func}({params});' + text[b:]


def prepare_unit(root, unit, rel, opts, cflags, cc):
    root = Path(root)
    path = prep.scratch_path(root, rel, SCRATCH)
    path.parent.mkdir(parents=True, exist_ok=True)
    src = (root / rel).read_bytes().decode('latin-1')
    old = path.read_bytes() if path.is_file() else None
    old_times = (path.stat().st_atime_ns, path.stat().st_mtime_ns) if old is not None else None
    fpu = unit_flags(opts)
    tmp = path.with_suffix('.prep.c')
    env = dict(os.environ, LC_ALL='C', LANG='C')

    def compile_text(text):
        tmp.write_bytes(text.encode('latin-1'))
        return subprocess.run(compile_cmd(tmp.relative_to(root), cflags, fpu, cc), cwd=root, capture_output=True, text=True,
                              env=env).stderr

    text, report = transform(unit, src, opts, compile_text)
    report.update(unit=unit, path=rel, fpu=fpu, stripped=[], refused=[])
    seen = set()
    status, diags = 1, []
    for _ in range(MAX_PASSES):
        n_before = len(report['stripped'])
        tmp.write_bytes(text.encode('latin-1'))
        r = subprocess.run(compile_cmd(tmp.relative_to(root), cflags, fpu, cc), cwd=root, capture_output=True,
                           text=True, env=env)
        status, diags = r.returncode, parse_output(r.stderr)
        tmp_rel = tmp.relative_to(root).as_posix()
        for d in diags:
            for x in [d] + d.get('notes', []):
                if x['file'] == tmp_rel:
                    x['file'] = rel
        targets = []
        for c in prep.conflicts_of(diags):
            key = (c['line'], c['col'], c['function'])
            if key in seen or c['file'] != rel:
                continue
            prev = Path(c['previous_file']).name
            # against dc_machine.h: cut the unit's declaration; against a later definition in the
            # unit itself: the earlier declaration is the one gcc points at, cut it too
            if prev == Path(MACHINE_H).name or c['previous_file'] == rel:
                seen.add(key)
                targets.append(c)
        # gcc reports a conflict at the *later* declaration; for an in-unit conflict the later one may be
        # the definition, which must stay: then cut the previous declaration instead
        cut = []
        for c in targets:
            if c['previous_file'] == rel:
                prev_note = next(n for d in diags if prep.CONFLICT_RE.match(d['message']) and d['line'] == c['line']
                                 for n in d.get('notes', []) if prep.PREVIOUS_RE.match(n['message']))
                # `T f();` before a prototyped definition with promotable parameters: give the earlier
                # declaration the definition's prototype (cutting it would only leave an implicit one)
                text2 = prototype_old_style(text, c['function'], prev_note['line'], c['line'])
                if text2 is not None:
                    text = text2
                    report['stripped'].append({'line': prev_note['line'], 'function': c['function'],
                                               'how': 'prototyped'})
                    continue
                cut.append(dict(c, line=prev_note['line'], col=1))
            else:
                cut.append(c)
        if not cut and len(report['stripped']) > n_before:
            continue
        if not cut:
            # a call with more (or fewer) arguments than the unit's own prototype: SHC passed them in
            # registers and the callee ignored the extras; drop side-effect-free extras, pass 0 for missing
            arity = {}
            for d in diags:
                m = ARITY_MSG.match(d['message']) if d['severity'] == 'error' and d['file'] == rel else None
                if m:
                    arity[m.group(1)] = int(m.group(2))
            if not arity:
                break
            text2, done, ref = prep.fix_calls(text, diags, rel, arity)
            report['fixed'] += [{'kind': 'call arity', 'line': d['line'], 'function': d['function']} for d in done]
            report['refused'] += [{'line': r['line'], 'function': r['function'], 'reason': r['reason']} for r in ref]
            if not done:
                break
            text = text2
            continue
        # locate the declarator token by name on the reported line
        for c in cut:
            if c.get('col') == 1:
                starts = prep.line_starts(text)
                line_text = text[starts[c['line'] - 1]:(starts[c['line']] if c['line'] < len(starts) else len(text))]
                m = re.search(r'\b' + re.escape(c['function']) + r'\b', line_text)
                c['col'] = (m.start() + 1) if m else 1
        text, done, refused = prep.strip_declarations(text, cut)
        report['stripped'] += [{'line': d['line'], 'function': d['function'], 'how': d['how']} for d in done]
        report['refused'] += [{'line': d['line'], 'function': d['function'], 'reason': d['reason']}
                              for d in refused]
        if not done:
            break
    tmp.unlink(missing_ok=True)
    path.write_bytes(text.encode('latin-1'))
    if old is not None and path.read_bytes() == old:
        os.utime(path, ns=old_times)
    report['order_left'] = order_left(root, path.relative_to(root), cflags, cc)
    report['exit'] = status
    report['errors'] = [d for d in diags if d['severity'] == 'error']
    return report


# ----------------------------------------------------------------------------------------------------------------

def write_units_mk(root, units, path):
    lines = ['# generated by tools/dc_gcc_prepare.py: every C unit build.sh links, as a sh-elf-gcc object', '']
    objs = [object_path(rel) for _n, rel, _o in units]
    lines.append('DC_UNIT_OBJS := \\')
    lines += [f'  {o} \\' for o in objs]
    lines.append('')
    for name, rel, opts in units:
        if unit_flags(opts) != DEFAULT_UNIT_FLAGS:
            lines.append(f'{object_path(rel)}: DC_UNIT_FLAGS := {unit_flags(opts)}')
    text = '\n'.join(lines) + '\n'
    p = Path(root) / path
    p.parent.mkdir(parents=True, exist_ok=True)
    if not p.is_file() or p.read_text() != text:
        p.write_text(text)


def main(argv=None):
    ap = argparse.ArgumentParser(description='Write the sh-elf-gcc views (build/dc/src/...) of every C unit.')
    ap.add_argument('--root', default=str(ROOT))
    ap.add_argument('--cflags', default=DEFAULT_CFLAGS)
    ap.add_argument('--cc', default=os.path.join(SH_ELF, 'bin', 'sh-elf-gcc'))
    ap.add_argument('-j', '--jobs', type=int, default=min(6, os.cpu_count() or 1))
    ap.add_argument('--unit', action='append', help='only these units (by name)')
    ap.add_argument('--json', help='write the full report here')
    ap.add_argument('--mk', default=f'{SCRATCH}/units.mk', help='object list for dc/Makefile')
    args = ap.parse_args(argv)
    units = load_units(Path(args.root))
    write_units_mk(args.root, units, args.mk)
    todo = [u for u in units if not args.unit or u[0] in args.unit]
    reports = []
    with concurrent.futures.ProcessPoolExecutor(max_workers=args.jobs) as pool:    # mostly Python work: not threads
        futs = [pool.submit(prepare_unit, args.root, n, rel, o, args.cflags, args.cc) for n, rel, o in todo]
        for f in futs:
            reports.append(f.result())
    reports.sort(key=lambda r: r['path'])
    tot = {
        'units': len(reports),
        'units_with_errors': sum(1 for r in reports if r['errors']),
        'errors': sum(len(r['errors']) for r in reports),
        'inline_asm_functions': sum(len(r['inline_asm']) for r in reports),
        'inline_asm_audit_problems': sum(len(r['audit']) for r in reports),
        'argument_order_rewrites': sum(r['argument_order'] for r in reports),
        'argument_order_left': sum(len(r['order_left']) for r in reports),
        'reordered_sums': sum(r['sums'] for r in reports),
        'unfused_products': sum(r['unfused'] for r in reports),
        'cut_float_literals': sum(r['cut_literals'] for r in reports),
        'modulo_rewrites': sum(r['modulo'] for r in reports),
        'cast_lvalues': sum(r['cast_lvalues'] for r in reports),
        'hardware_accesses': sum(r['hardware'] for r in reports),
        'function_qualifiers': sum(r['function_qualifiers'] for r in reports),
        'polling_loops': sum(len(r['polls']) for r in reports),
        'delay_loops': sum(len(r['delays']) for r in reports),
        'va_start_rewrites': sum(1 for r in reports for f in r['fixed'] if f['kind'].startswith('va_start')),
        'pp_number_fixes': sum(1 for r in reports for f in r['fixed'] if f['kind'] == 'pp-number'),
        'declarations_cut': sum(len(r['stripped']) for r in reports),
        'declarations_refused': sum(len(r['refused']) for r in reports),
        'mixed_fpu_units': sorted(r['unit'] for r in reports if FPU_MIXED in r['fpu'].split()),
    }
    applied = [a for r in reports for a in r['fixups']]
    tot['fixups'] = len(applied)
    if not args.unit and sorted(applied) != [f'{a:08x}' for a in sorted(FIXUPS)]:
        raise SystemExit(f'[ERROR] FIXUPS: applied {sorted(applied)}, not each of the {len(FIXUPS)} functions once')
    if args.json:
        p = Path(args.root) / args.json
        p.parent.mkdir(parents=True, exist_ok=True)
        p.write_text(json.dumps({'totals': tot, 'units': reports}, indent=1, sort_keys=True) + '\n')
    print(f"dc views: {tot['units']} units in {SCRATCH}/src, {tot['errors']} errors in {tot['units_with_errors']} units; "
          f"{tot['inline_asm_functions']} inline_asm -> GAS, {tot['modulo_rewrites']} %, "
          f"{tot['cut_float_literals']:,} float literals cut, "
          f"{tot['reordered_sums']} float sums and products reordered, {tot['argument_order_rewrites']} argument orders ({tot['argument_order_left']} left), "
          f"{tot['hardware_accesses']} hardware accesses, {tot['polling_loops']} polling loops, {tot['delay_loops']} delay loops, "
          f"{tot['fixups']} undefined values, "
          f"{tot['va_start_rewrites']} va_start, {tot['pp_number_fixes']} pp-numbers, "
          f"{tot['declarations_cut']} declarations cut ({tot['declarations_refused']} refused), "
          f"{len(tot['mixed_fpu_units'])} -m4-single units")
    for r in reports:
        for a in r['audit']:
            print(f"{r['path']}: inline_asm {a['function']}: {a['statement']}: {a['reason']}", file=sys.stderr)
        for call in r['order_left']:
            print(f"{r['path']}: argument order not fixed: {call}", file=sys.stderr)
        for d in r['errors']:
            print(f"{d['file']}:{d['line']}:{d['col']}: error: {d['message']}", file=sys.stderr)
    return 1 if tot['errors'] or tot['inline_asm_audit_problems'] or tot['argument_order_left'] else 0


if __name__ == '__main__':
    sys.exit(main())
