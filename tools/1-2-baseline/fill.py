#!/usr/bin/env python3
"""fill.py <in.s> <out.s> <start hex> <end hex> [<out_data.s> <dstart hex> <dend hex> <unit name>]:
shc's asm output laid out exactly like the game. --fill=<hex byte or word> selects the
repeating code gap/padding byte or little-endian word (default nop).
An optional :<tail pattern> selects different trailing code padding.
The nop alias selects 0009 words and requires aligned whole-word padding.
A third :0900 component pads code .ALIGN/.POOLALIGN gaps with bytes 00 09 instead of nops
(the Access/Network objects' byte-swapped nop); gap and tail fill are unchanged.
--pool-align=<n> aligns the final literal pool with nops, independently of function alignment.

The unit is linked in place among the asm files (all ALIGN=2), so its sections are declared ALIGN=2
and every alignment is spelled out from the known start address instead:
  .ALIGN n  -> nops (0x0009, or the :0900 word) in code, the padding the original has there; zero bytes in data;
  .RES.x n  -> the selected fill pattern in code (0000 for one word in front of pool data), 00 in constant data;
  and the trailing pattern up to <end>, so the next piece starts where it did.
SH-4 instructions are all 2 bytes, so offsets are counted here, not by the assembler.

Constant data (shc's C section: initialised tables, string literals) goes to <out_data.s>, laid out
from <dstart> to <dend> (the unit's @data range): the original link put each file's C section in
the data area, far from its code. Labels one piece defines and the other uses get unit-unique names
with .EXPORT/.IMPORT, so the two pieces link as one. A unit with constant data and no @data range,
or with initialised variables (D/B sections), is refused with the reason.
"""
import os as _tp_os, sys as _tp_sys  # noqa: E401  every tools folder on the import path (tools/toolpath.py)
_tp_sys.path.insert(0, _tp_os.path.normpath(_tp_os.path.join(_tp_os.path.dirname(_tp_os.path.abspath(__file__)), '..')))
import toolpath  # noqa: E402,F401
import re
import sys

SIZES = {'B': 1, 'W': 2, 'L': 4}
LABEL = re.compile(r'^([A-Za-z_$.][\w$.]*):')
IDENT = re.compile(r'[A-Za-z_$.][\w$.]*')


def sdata_len(args):
    """Bytes in a .SDATA operand list: "text" pieces (a doubled quote is one quote) and <h'xx> codes."""
    n, i = 0, 0
    while i < len(args):
        c = args[i]
        if c == '"':
            i += 1
            while i < len(args):
                if args[i] == '"':
                    if i + 1 < len(args) and args[i + 1] == '"':
                        n += 1; i += 2; continue
                    break
                n += 1; i += 1
        elif c == '<':
            n += 1; i = args.index('>', i)
        i += 1
    return n


def align_pool(lines, alignment, word='0009'):
    """Align the final data-only suffix, keeping its labels and PC-relative offsets together.

    SHC may start the pool with a reserved word to align the first long. Its size remains in
    the label's offsets, but it becomes nop alignment padding before the first actual datum.
    """
    first, datum, bias = len(lines), False, 0
    for i in range(len(lines) - 1, -1, -1):
        code = lines[i].split(';', 1)[0].strip()
        code = LABEL.sub('', code).strip()
        if code and not re.match(r'\.(?:DATA\.[BWL]|DATAB\.[BWL]|RES\.[BWL])\s', code, re.I):
            break
        if re.match(r'\.DATA(?:B)?\.', code, re.I):
            datum = True
        first = i
    if not datum:
        sys.exit('[ERROR] fill.py: --pool-align needs a final literal pool')
    aligned = lines[:]
    for i in range(first, len(lines)):
        line = lines[i]
        code = LABEL.sub('', line.split(';', 1)[0].strip()).strip()
        if not code:
            continue
        m = re.match(r'\.RES\.([BWL])\s+(\d+)$', code, re.I)
        if not m:
            break
        size = SIZES[m.group(1).upper()] * int(m.group(2))
        if size % 2:
            sys.exit('[ERROR] fill.py: odd reserved gap before the aligned pool')
        bias += size
        label = LABEL.match(line.strip())
        aligned[i] = (label.group(0) if label else '') + "          .DATAB.W    %d,H'%s\n" % (size // 2, word)
    return aligned[:first] + ['          .POOLALIGN %d,%d\n' % (alignment, bias)] + aligned[first:]


def apply_patch(lines, patch_path):
    """Apply an audited fail-closed SA2-style .patches file to SHC's P section.

    Format: comments (# ...), `func _<label>`, and `old <insn>` / `new <insn>` pairs.
    Each rule must match EXACTLY ONCE inside the named function; otherwise exit non-zero.
    """
    rules = []
    cur_func, pending_old = None, None
    for lineno, raw in enumerate(open(patch_path, encoding='utf-8'), 1):
        s = raw.strip()
        if not s or s.startswith('#'):
            continue
        if s.startswith('func '):
            if pending_old is not None:
                sys.exit('[ERROR] fill.py: %s:%d: dangling old without new' % (patch_path, lineno))
            cur_func = s.split(None, 1)[1].strip()
        elif s.startswith('old '):
            if cur_func is None or pending_old is not None:
                sys.exit('[ERROR] fill.py: %s:%d: unexpected old directive' % (patch_path, lineno))
            pending_old = ' '.join(s[4:].split())
        elif s.startswith('new '):
            if pending_old is None:
                sys.exit('[ERROR] fill.py: %s:%d: new without old' % (patch_path, lineno))
            rules.append((cur_func, pending_old, ' '.join(s[4:].split())))
            pending_old = None
        else:
            sys.exit('[ERROR] fill.py: %s:%d: unknown patch directive: %s' % (patch_path, lineno, s))
    if pending_old is not None or not rules:
        sys.exit('[ERROR] fill.py: %s: empty or incomplete patch file' % patch_path)
    out = lines[:]
    for fn, old_norm, new_norm in rules:
        start_idx = None
        for i, l in enumerate(out):
            m = LABEL.match(l.strip())
            if m and m.group(1) == fn:
                start_idx = i
                break
        if start_idx is None:
            sys.exit('[ERROR] fill.py: patch target function %s not found' % fn)
        end_idx = len(out)
        for i in range(start_idx + 1, len(out)):
            m = LABEL.match(out[i].strip())
            if m and m.group(1).startswith('_'):
                end_idx = i
                break
        hits = []
        for i in range(start_idx + 1, end_idx):
            code = out[i].split(';', 1)[0]
            if ' '.join(code.split()) == old_norm:
                hits.append(i)
        if len(hits) != 1:
            sys.exit('[ERROR] fill.py: patch rule %r in %s matched %d times (expected 1)' % (
                old_norm, fn, len(hits)))
        idx = hits[0]
        parts = new_norm.split(None, 1)
        op_txt = parts[0]
        arg_txt = parts[1] if len(parts) > 1 else ''
        out[idx] = '          %-11s %s\n' % (op_txt, arg_txt) if arg_txt else ('          %s\n' % op_txt)
    return out


def padding(n, fill, pos=0):
    """Repeat a byte or SH-4 little-endian word without changing its phase."""
    if not n:
        return []
    if fill.upper() == 'NOP':
        if pos % 2 or n % 2:
            sys.exit('[ERROR] fill.py: nop fill needs aligned whole words at %08X' % pos)
        fill = '0009'
    if len(fill) == 2:
        return ['          .DATAB.B    %d,H\'%s\n' % (n, fill)]
    out = []
    if n // 2:
        out.append('          .DATAB.W    %d,H\'%s\n' % (n // 2, fill))
    if n % 2:
        out.append('          .DATA.B     H\'%s\n' % fill[-2:])
    return out


def rebase_literals(lines, start):
    """Rebase literal offsets after section-origin or final-pool alignment changes.

    SHC assumes a four-aligned section: it spells pool references as label+byte_offset
    and emits a two-byte .RES only when needed at that origin. At a two-aligned link
    address the required gap reverses. Aligning a mixed word/long pool can also
    require a gap within it. Preserve each referenced byte, adjusting both the gap
    and label offsets; never change the literal values or instructions.
    """
    oldpos, pos = 0, start
    labels, placed, byte_at, out = {}, {}, {}, []
    instruction_at = {}

    def parsed(line):
        code = line.split(';', 1)[0].strip()
        m = LABEL.match(code)
        return m, code[m.end():].strip() if m else code

    for i, line in enumerate(lines):
        label, rest = parsed(line)
        if label:
            labels[label.group(1)] = oldpos
            placed[label.group(1)] = pos
        if not rest:
            out.append(line)
            continue
        op = rest.split()[0].upper()
        args = rest[len(op):].strip()
        n = 0
        if op == '.ALIGN':
            oldpos += (-oldpos) % int(args, 0)
            pos += (-pos) % int(args, 0)
        elif op == '.POOLALIGN':
            alignment, bias = map(int, args.split(','))
            pos += (-(pos + bias)) % alignment
        elif op.startswith('.RES.'):
            n = int(args, 0) * SIZES[op[-1]]
            following = next((parsed(l)[1] for l in lines[i + 1:] if parsed(l)[1]), '')
            if n == 2 and oldpos % 4 == 2 and following.upper().startswith('.DATA.L'):
                pad = (-pos) % 4
                oldpos += n
                pos += pad
                out.append("          .RES.B      %d\n" % pad)
                continue
        elif op.startswith(('.DATA.', '.DATAB.')):
            if op == '.DATA.L' and pos % 4:
                pad = (-pos) % 4
                out.append("          .RES.B      %d\n" % pad)
                pos += pad
            n = SIZES[op[-1]] * (int(args.split(',')[0], 0) if op.startswith('.DATAB.') else len(args.split(',')))
        elif op in ('.SDATA', '.SDATAZ'):
            n = sdata_len(args) + (op == '.SDATAZ')
        elif not op.startswith('.'):
            instruction_at[len(out)] = pos
            n = 2
        for j in range(n):
            byte_at[oldpos + j] = pos + j
        oldpos += n
        pos += n
        out.append(line)
    byte_at[oldpos] = pos
    refs = re.compile(r'(?<![\w$.])(' + '|'.join(map(re.escape, sorted(labels, key=len, reverse=True))) +
                      r')(?:\+(\d+))?(?![\w$.])') if labels else None
    if not refs:
        return out

    bias = 0

    def replace(m):
        label = m.group(1)
        target = labels[label] + int(m.group(2) or 0)
        if target not in byte_at:
            return m.group(0)
        offset = byte_at[target] - placed[label] + bias
        return label + ('+%d' % offset if offset > 0 else str(offset) if offset < 0 else '')

    result = []
    for i, line in enumerate(out):
        bias = 0
        if i in instruction_at and re.match(r'\s*(?:MOV\.L|MOVA)\s+[A-Za-z_$.]', line, re.I):
            # asmsh resolves a local PC load at section origin zero, too. Account
            # for the different rounding of PC to a four-byte boundary at link.
            pc = instruction_at[i]
            relative = pc - start
            bias = ((relative + 4) & ~3) - (((pc + 4) & ~3) - start)
        # A definition stays at its placed address. Only its operands are rebased.
        label, _ = parsed(line)
        cut = line.index(':') + 1 if label else 0
        code, sep, comment = line[cut:].partition(';')
        result.append(line[:cut] + refs.sub(replace, code) + sep + comment)
    return result


def layout(lines, start, end, data, what, fill='NOP'):
    fill, _, tail = fill.partition(':')
    tail, _, word = tail.partition(':')
    tail, word = tail or fill, word or '0009'
    if start % 4 or (not data and any('.POOLALIGN' in line for line in lines)):
        lines = rebase_literals(lines, start)
    pos, out = start, []
    joined = []
    for line in lines:          # SHC continues a long .DATA operand list on '+' lines
        if line.startswith('+') and joined:
            prev = joined[-1].rstrip()
            op = re.match(r'(\S+:)?\s*(\.\S+)', prev).group(2)
            joined[-1] = prev.rstrip(',') + '\n'
            joined.append('          %-11s %s\n' % (op, line[1:].strip()))
        else:
            joined.append(line)
    for idx, line in enumerate(joined):
        code = line.split(';', 1)[0].strip()
        m = re.match(r'(\S+:)?\s*(.*)', code)
        rest = m.group(2).strip()
        if not rest:
            out.append(line); continue
        op = rest.split()[0].upper()
        args = rest[len(op):].strip()
        if op == '.SECTION':
            out.append('          .SECTION    P,CODE,ALIGN=2\n'); continue
        if op in ('.ALIGN', '.POOLALIGN'):
            alignment, bias = (map(int, args.split(',')) if op == '.POOLALIGN' else (int(args, 0), 0))
            pad = (-(pos + bias)) % alignment
            if data:
                if pad: out.append('          .DATAB.B    %d,H\'00\n' % pad)
            else:
                if pad % 2:
                    sys.exit('[ERROR] fill.py: odd alignment pad at %08X' % pos)
                out.extend('          .DATA.W     H\'%s\n' % word for _ in range(pad // 2))
            pos += pad; continue
        mr = re.match(r'\.RES\.([BWL])$', op)
        if mr:
            n = int(args, 0) * SIZES[mr.group(1)]
            res_fill = fill
            if data:
                res_fill = '00'
            elif mr.group(1) == 'W' and n == 2 and fill in ('NOP', '0009'):
                for nl in joined[idx + 1:]:
                    nc = re.match(r'(\S+:)?\s*(.*)', nl.split(';', 1)[0].strip()).group(2).strip()
                    if not nc:
                        continue
                    if nc.split()[0].upper() in ('.DATA.L', '.DATA.W'):
                        res_fill = '00'
                    break
            out.extend(padding(n, res_fill, pos))
            pos += n; continue
        md = re.match(r'\.DATA\.([BWL])$', op)
        if md:
            pos += SIZES[md.group(1)] * len(args.split(',')); out.append(line); continue
        mb = re.match(r'\.DATAB\.([BWL])$', op)
        if mb:
            pos += SIZES[mb.group(1)] * int(args.split(',')[0], 0); out.append(line); continue
        if op in ('.SDATA', '.SDATAZ'):
            pos += sdata_len(args) + (op == '.SDATAZ'); out.append(line); continue
        if op.startswith('.'):
            out.append(line); continue      # .EXPORT, .IMPORT, .LINE, ... take no space
        if data:
            sys.exit('[ERROR] fill.py: instruction in the constant data: ' + rest)
        pos += 2                            # an SH-4 instruction
        if op == 'FSCA':
            mf = re.fullmatch(r'FPUL\s*,\s*DR(\d+)', args, re.I)
            if mf and int(mf.group(1)) in (0, 2, 4, 6, 8, 10, 12, 14):
                lbl = (m.group(1) + '\n') if m.group(1) else ''
                out.append("%s          .DATA.W     H'%04X ; %s\n" % (lbl, 0xF0FD | (int(mf.group(1)) << 8), rest))
                continue
        elif op == 'FSRRA':
            mf = re.fullmatch(r'FR(\d+)', args, re.I)
            if mf and 0 <= int(mf.group(1)) <= 15:
                lbl = (m.group(1) + '\n') if m.group(1) else ''
                out.append("%s          .DATA.W     H'%04X ; %s\n" % (lbl, 0xF07D | (int(mf.group(1)) << 8), rest))
                continue
        out.append(line)
    if pos > end:
        sys.exit('[ERROR] fill.py: unit %s is %d bytes, %d over its end %08X'
                 % (what, pos - start, pos - end, end))
    if end > pos:
        out.extend(padding(end - pos, '00' if data else tail, pos))
        if data:
            print('[note] fill.py: constant data is %d bytes, %d short of its @data end %08X'
                  % (pos - start, end - pos, end), file=sys.stderr)
    return out


IMAGE_START = 0x8C010000
IMAGE_END = 0x8C3924E4


def layout_bss(lines, bstart, bend):
    """Place SHC's uninitialised B section at [bstart, bend).
    Addresses outside the loaded image stay .EQU bindings; addresses inside
    [IMAGE_START, IMAGE_END) become relocatable .IMPORT _data_<addr> symbols."""
    pos, equs, renames = bstart, [], {}
    for line in lines:
        code = line.split(';', 1)[0].strip()
        m = re.match(r'(\S+:)?\s*(.*)', code)
        label, rest = m.group(1), m.group(2).strip()
        if label:
            lname = label[:-1]
            if IMAGE_START <= pos < IMAGE_END:
                sym = '_data_%08x' % pos
                equs.append("          .IMPORT     %s\n" % sym)
                renames[lname] = sym
            else:
                equs.append("%-10s.EQU        H'%08X\n" % (lname, pos))
        if not rest:
            continue
        op = rest.split()[0].upper()
        args = rest[len(op):].strip()
        if op == '.SECTION':
            al = re.search(r'ALIGN=(\d+)', args, re.I)
            if al:
                pos += (-pos) % int(al.group(1), 0)
            continue
        if op == '.ALIGN':
            pos += (-pos) % int(args, 0)
            continue
        mr = re.match(r'\.RES\.([BWL])$', op)
        if mr:
            pos += int(args, 0) * SIZES[mr.group(1)]
            continue
        if op.startswith('.'):
            sys.exit('[ERROR] fill.py: unsupported B-section directive: ' + rest)
        sys.exit('[ERROR] fill.py: unexpected instruction in B section: ' + rest)
    if pos > bend:
        sys.exit('[ERROR] fill.py: unit bss is %d bytes, %d over its @bss end %08X'
                 % (pos - bstart, pos - bend, bend))
    return equs, renames


def main():
    a = sys.argv[1:]
    fill, pool_align, bss, patch_path = 'NOP', None, None, None
    for arg in a[:]:
        if arg.startswith('--fill='):
            a.remove(arg)
            fill = arg[7:].upper()
            if not re.fullmatch(r'(?:[0-9A-F]{2}|[0-9A-F]{4}|NOP)(?::(?:[0-9A-F]{2}|[0-9A-F]{4}|NOP)(?::0900)?)?', fill):
                sys.exit('[ERROR] fill.py: --fill needs a hex byte, word or nop, optionally followed by :<tail pattern>'
                         ' and :0900 for code alignment')
        elif arg.startswith('--pool-align='):
            a.remove(arg)
            value = arg.split('=', 1)[1]
            if value != '-':
                if not value.isdigit() or int(value) < 2 or int(value) & (int(value) - 1):
                    sys.exit('[ERROR] fill.py: --pool-align needs a power of two of at least 2')
                pool_align = int(value)
        elif arg.startswith('--bss='):
            a.remove(arg)
            value = arg.split('=', 1)[1]
            if value != '-':
                mb = re.fullmatch(r'([0-9A-Fa-f]{8})-([0-9A-Fa-f]{8})', value)
                if not mb or int(mb.group(1), 16) >= int(mb.group(2), 16):
                    sys.exit('[ERROR] fill.py: --bss needs <bstart>-<bend> hex addresses')
                bss = (int(mb.group(1), 16), int(mb.group(2), 16))
        elif arg.startswith('--patch='):
            a.remove(arg)
            value = arg.split('=', 1)[1]
            if value and value != '-':
                patch_path = value
    if len(a) not in (4, 8):
        sys.exit(__doc__)
    lines = open(a[0], encoding='latin-1').readlines()
    head, parts, cur = [], {'P': [], 'C': [], 'B': []}, None
    for line in lines:
        code = line.split(';', 1)[0].strip()
        op = code.split()[0].upper() if code and not LABEL.match(code) else ''
        if op == '.SECTION':
            name = code.split()[1].split(',')[0].upper()
            if name not in parts or (name == 'B' and bss is None):
                sys.exit('[ERROR] fill.py: a %s section (initialised or zeroed variables) is not '
                         'supported yet: keep such variables in asm for now' % name)
            cur = name
        if op == '.END':
            continue
        (head if cur is None else parts[cur]).append(line)
    if bss is not None:
        if not parts['B']:
            sys.exit('[ERROR] fill.py: @bss given but the unit has no B section')
        bss_head, bss_renames = layout_bss(parts['B'], bss[0], bss[1])
        head = bss_head + head
        if bss_renames:
            pat = re.compile(r'\b(' + '|'.join(map(re.escape, bss_renames)) + r')\b')
            parts['P'] = [pat.sub(lambda m: bss_renames[m.group(1)], l) for l in parts['P']]
    if parts['C'] and len(a) == 4:
        sys.exit('[ERROR] fill.py: this unit has constant data (tables, strings): give it a range with '
                 '@data <dstart>-<dend> in its @unit line')
    if patch_path is not None:
        parts['P'] = apply_patch(parts['P'], patch_path)
    if pool_align is not None:
        parts['P'] = align_pool(parts['P'], pool_align, fill.split(':')[2] if fill.count(':') == 2 else '0009')
    if len(a) == 4:
        open(a[1], 'w', encoding='latin-1').writelines(export_markers(head + layout(parts['P'], int(a[2], 16), int(a[3], 16), False, 'code', fill), int(a[2], 16), int(a[3], 16)) + ['          .END\n'])
        return
    if not parts['C']:
        sys.exit('[ERROR] fill.py: @data given but the unit has no constant data')

    def defined(ls):
        return {m.group(1) for m in (LABEL.match(l) for l in ls) if m}

    def used(ls):
        return {t for l in ls for t in IDENT.findall(l.split(';', 1)[0].split(':')[-1])}

    exported = {l.split()[1] for l in head if l.strip().upper().startswith('.EXPORT')}
    dc, dd = defined(parts['P']), defined(parts['C'])
    cross = {(x, 'P') for x in dc & used(parts['C'])} | {(x, 'C') for x in dd & used(parts['P'])}
    rename = {x: '_U_%s_%s' % (a[7], x.lstrip('_')) for x, _ in cross if x not in exported}

    def sub(ls):
        if not rename:
            return ls
        r = re.compile(r'(?<![\w$.])(%s)(?![\w$.])' % '|'.join(map(re.escape, rename)))
        return [r.sub(lambda m: rename[m.group(1)], l) for l in ls]

    code, data = sub(parts['P']), sub(parts['C'])
    ext = {}
    for x, side in cross:
        n = rename.get(x, x)
        ext.setdefault(side, []).append(n)
    imports = [l for l in head if l.strip().upper().startswith('.IMPORT')]
    code_head = sub([l for l in head if not (l.strip().upper().startswith('.EXPORT')
                and l.split()[1] in dd)]) + ['          .EXPORT     %s\n' % n for n in ext.get('P', []) if n not in exported] \
        + ['          .IMPORT     %s\n' % n for n in ext.get('C', [])]
    data_head = imports + [l for l in head if l.strip().upper().startswith('.EXPORT')
                and l.split()[1] in dd] \
        + ['          .EXPORT     %s\n' % n for n in ext.get('C', []) if n not in exported] \
        + ['          .IMPORT     %s\n' % n for n in ext.get('P', [])]
    open(a[1], 'w', encoding='latin-1').writelines(
        export_markers(code_head + layout(code, int(a[2], 16), int(a[3], 16), False, 'code', fill), int(a[2], 16), int(a[3], 16)) + ['          .END\n'])
    open(a[4], 'w', encoding='latin-1').writelines(
        export_markers(data_head + layout(data, int(a[5], 16), int(a[6], 16), True, 'data'), int(a[5], 16), int(a[6], 16)) + ['          .END\n'])


def export_markers(lines, start, end, inventory='functions.txt'):
    """Export real D inventory symbols in filled code/data, including pool padding.
    No address defines or new boundaries: the assembler emits labels at the
    measured positions. Never split a symbolic datum (its relocation survives).
    A marker inside an instruction is refused.
    """
    from pathlib import Path
    from matching.core import asm_model
    path = Path(inventory)
    if not path.exists():
        return lines
    markers = {}
    for line in path.read_text().splitlines():
        p = line.split()
        if p and p[0] == 'D' and start <= int(p[1], 16) < end:
            markers[int(p[1], 16)] = '_'+p[3]
    if not markers:
        return lines
    model = asm_model(''.join(lines), 'marker', start)
    markers = {a:n for a,n in markers.items() if model['labels'].get(n) != a}
    out, at = [], start
    for raw in lines:
        code = LABEL.sub('', raw.split(';', 1)[0].strip()).strip()
        size = asm_model(raw, 'marker', at)['size']
        if size and at in markers:
            name = markers.pop(at)
            out += ['          .EXPORT     %s\n%s:\n' % (name, name)]
        interior = sorted(a for a in markers if at < a < at+size)
        if interior:
            m = re.fullmatch(r"\.DATAB\.([BWL])\s+(\d+),(H'[0-9A-Fa-f]+|\d+)", code, re.I)
            if not m or any((a-at) % SIZES[m[1].upper()] for a in interior):
                raise ValueError('data marker inside an instruction or unsplittable datum at %08x' % interior[0])
            unit = SIZES[m[1].upper()]
            label = LABEL.match(raw.strip())
            if label:
                out.append(label[0]+'\n')
            pos = at
            for a in interior+[at+size]:
                out.append('          .DATAB.%s    %d,%s\n' % (m[1], (a-pos)//unit, m[3]))
                pos = a
                if a in markers:
                    name = markers.pop(a)
                    out.append('          .EXPORT     %s\n%s:\n' % (name, name))
        else:
            out.append(raw)
        at += size
    if markers:
        raise ValueError('unplaced data inventory symbols: '+repr(markers))
    after = asm_model(''.join(out), 'marker', start)
    if after['size'] != model['size']:
        raise ValueError('data export changed section size')
    return out


if __name__ == '__main__':
    main()
