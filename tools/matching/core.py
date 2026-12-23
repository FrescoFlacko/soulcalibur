"""Read-only matching evidence primitives. No simulator, build or source mutations."""
import hashlib
import ast
import json
import os
import re
import struct
from pathlib import Path


ROOT = Path(__file__).resolve().parents[2]
FLAGS = ('-cpu=sh4 -endian=little -fpu=single -division=cpu -round=nearest '
         '-pic=0 -macsave=0 -optimize=1 -extra=a=800 -size -string=const '
         '-section=p=P,c=C,d=D,b=B -include=include,src').split()   # headers: include/, then src/
ASM_FLAGS = ['-cpu=sh4', '-endian=little']


def expression_value(expression, symbols):
    """SDK additive relocation expressions, including switch-table label deltas."""
    expression = re.sub(r"H'([0-9a-fA-F]+)", lambda m: str(int(m[1], 16)), expression)
    expression = re.sub(r'[A-Za-z_.$][\w.$]*', lambda m: str(symbols[m[0]]), expression)
    def value(node):
        if isinstance(node, ast.Constant) and isinstance(node.value, int):
            return node.value
        if isinstance(node, ast.BinOp) and isinstance(node.op, (ast.Add, ast.Sub)):
            return value(node.left) + (value(node.right) if isinstance(node.op, ast.Add) else -value(node.right))
        if isinstance(node, ast.UnaryOp) and isinstance(node.op, (ast.USub, ast.UAdd)):
            return -value(node.operand) if isinstance(node.op, ast.USub) else value(node.operand)
        raise ValueError('unmodeled relocation expression '+expression)
    return value(ast.parse(expression, mode='eval').body)


def digest(data):
    return hashlib.sha256(data).hexdigest()


def recorded_path(path):
    """How an evidence file names a path: relative to the repository, else only '<external>/<file name>'.

    Evidence is committed, so it must not carry a machine's folder names. An external file is
    identified by its size and hash."""
    path = Path(os.path.abspath(path))
    for p in (path, path.resolve()):
        if p.is_relative_to(ROOT):
            return p.relative_to(ROOT).as_posix()
    return '<external>/'+path.name


def local_path(recorded):
    """The file a recorded repository path names in this tree."""
    path = Path(recorded)
    if str(path).startswith('<external>'):
        raise ValueError('external file has no recorded location: '+str(path))
    return path if path.is_absolute() else ROOT/path


def identity(path):
    path = Path(path)
    h = hashlib.sha256()
    with path.open('rb') as f:
        for b in iter(lambda: f.read(1024 * 1024), b''):
            h.update(b)
    return dict(path=recorded_path(path), size=path.stat().st_size, sha256=h.hexdigest())


def tree_input_path(record, root):
    """Resolve frozen tree inputs in the tree being checked, never a peer tree."""
    relative = Path(record['path'])
    if relative.is_absolute() or str(relative).startswith('<external>'):
        raise ValueError('frozen input outside baseline tree: '+str(relative))
    root = Path(root).resolve()
    resolved = (root/relative).resolve()
    if not resolved.is_relative_to(root):
        raise ValueError('frozen input escapes current tree: '+str(relative))
    return resolved


def write_report(stem, result):
    """Always emit both representations, including failed and unavailable gates."""
    stem = Path(stem)
    stem.parent.mkdir(parents=True, exist_ok=True)
    stem.with_suffix('.json').write_text(json.dumps(result) + '\n')
    lines = ['# Matching gate evidence', '', 'Status: **%s**' % result['status'], '']
    for gate in result.get('gates', [result]):
        lines += ['## %s: %s' % (gate.get('gate', 'result'), gate['status']), '',
                  '```json', json.dumps(gate), '```', '']
    if 'toolchain' in result:
        lines += ['## Toolchain and flags', '', '```json',
                  json.dumps(result['toolchain']), '```', '']
    stem.with_suffix('.md').write_text('\n'.join(lines))


def first_bytes(expected, actual, *, unit, section, address, symbols=()):
    """Offsets are section-relative; address and image_offset can be added by caller."""
    if expected == actual:
        return None
    i = next((i for i, (a, b) in enumerate(zip(expected, actual)) if a != b),
             min(len(expected), len(actual)))
    preceding = [(a, n) for a, n in symbols if a <= address + i]
    nearest = max(preceding, default=(None, None))
    return dict(unit=unit, section=section, offset=i, address=address + i,
                expected=expected[i:i+8].hex() or '<EOF>',
                actual=actual[i:i+8].hex() or '<EOF>',
                nearest_symbol=nearest[1],
                symbol_offset=address+i-nearest[0] if nearest[0] is not None else None)


def first_records(expected, actual, section):
    if expected == actual:
        return None
    i = next((i for i, (a, b) in enumerate(zip(expected, actual)) if a != b),
             min(len(expected), len(actual)))
    e = expected[i] if i < len(expected) else '<EOF>'
    a = actual[i] if i < len(actual) else '<EOF>'
    record = e if isinstance(e, dict) else a if isinstance(a, dict) else {}
    return dict(unit=record.get('unit'), section=section, index=i,
                offset=record.get('offset', i), nearest_symbol=record.get('nearest_symbol'),
                expected=e, actual=a)


def elf_loads(data):
    """Strict ELF32 LE load reader. Never fill missing/ambiguous bytes with zero."""
    if len(data) < 52 or data[:6] != b'\x7fELF\x01\x01':
        raise ValueError('expected ELF32 little endian')
    if struct.unpack_from('<H', data, 18)[0] != 42:
        raise ValueError('expected SH machine')
    ph = struct.unpack_from('<I', data, 28)[0]
    es, count = struct.unpack_from('<HH', data, 42)
    if es < 32 or ph + es * count > len(data):
        raise ValueError('invalid program header table')
    out = []
    for i in range(count):
        typ, off, va, pa, fs, ms, flags, align = struct.unpack_from('<8I', data, ph+i*es)
        if typ != 1 or not ms:
            continue
        if fs > ms or off + fs > len(data):
            raise ValueError('truncated or invalid load')
        out.append(dict(address=va, physical=pa, file_size=fs, memory_size=ms,
                        flags=flags, align=align, data=data[off:off+fs]))
    out.sort(key=lambda s: s['address'])
    for a, b in zip(out, out[1:]):
        if a['address'] + a['memory_size'] > b['address']:
            raise ValueError('overlapping loads')
    return out


def read_loads(loads, address, size):
    out = bytearray()
    while len(out) < size:
        at = address + len(out)
        hits = [s for s in loads if s['address'] <= at < s['address']+s['file_size']]
        if len(hits) != 1:
            raise ValueError('missing or ambiguous file bytes at %08X' % at)
        s = hits[0]
        offset = at-s['address']
        out.extend(s['data'][offset:offset+size-len(out)])
    return bytes(out)


def sections(loads):
    return [{k: v for k, v in s.items() if k != 'data'} for s in loads]


def map_symbols(text):
    return {m[1]: int(m[2], 16) for m in re.finditer(
        r"^(_[\w.$]+)\s+H'([0-9A-Fa-f]{8})\s+(?:ENT|DAT|ABS)\b", text, re.M)}


def asm_model(text, unit, origin):
    """Relocation *expressions*, not a decoder of Hitachi's proprietary object format.

    Record every symbolic data operand and symbolic instruction operand, including
    local PC branches/pools. Unknown directives fail closed. The original executable
    has no relocation table; this model must be frozen only after an original-byte
    match. Linking independently checks the assembler's encoded relocations.
    """
    at, labels, records, section = origin, {}, [], 'P'
    for raw in text.splitlines():
        line = raw.split(';', 1)[0].strip()
        if not line:
            continue
        equ = re.match(r"^([\w.$]+)\s+\.EQU\s+H'([0-9a-fA-F]+)$", line, re.I)
        if equ:
            labels[equ[1]] = int(equ[2], 16)
            continue
        label = re.match(r'^([\w.$]+):', line)
        if label:
            labels[label[1]] = at
            line = line[label.end():].strip()
            if not line:
                continue
        op, _, args = line.partition(' ')
        op, args = op.upper(), args.strip()
        if op in ('.IMPORT', '.EXPORT', '.END', '.CPU', '.ENDIAN'):
            continue
        if op == '.SECTION':
            section = args.split(',')[0]
            continue
        width = {'.DATA.B': 1, '.DATA.W': 2, '.DATA.L': 4}.get(op)
        if width:
            operands = args.split(',')
            for j, expr in enumerate(operands):
                expr = expr.strip()
                if not re.fullmatch(r"(?:H'[0-9a-fA-F]+|[-+]?\d+)", expr):
                    records.append(dict(unit=unit, section=section, offset=at-origin+j*width,
                                        width=width, kind='data', expression=expr))
            n = width * len(operands)
        elif op.startswith('.DATAB.'):
            n = int(args.split(',')[0]) * {'B': 1, 'W': 2, 'L': 4}[op[-1]]
        elif op.startswith('.RES.'):
            raise ValueError('unfilled reserve in gate input')
        elif op in ('.SDATA', '.SDATAZ'):
            parts = re.findall(r'"(?:""|[^"])*"|<[^>]*>', args)
            n = sum(len(p[1:-1].replace('""', '"')) if p.startswith('"') else 1 for p in parts)
            n += op == '.SDATAZ'
        elif op.startswith('.'):
            raise ValueError('unmodeled directive %s' % op)
        else:
            n = 2
            # Assembler label names are local L<number>, or C exports/imports _name.
            if re.search(r'(?<![\w])(?:L\d+|_[\w.$]+)(?![\w])', args):
                records.append(dict(unit=unit, section=section, offset=at-origin,
                                    width=2, kind='instruction', expression=op+' '+args))
        at += n
    for r in records:
        preceding = [(a, n) for n, a in labels.items() if n.startswith('_') and a <= origin+r['offset']]
        r['nearest_symbol'] = max(preceding, default=(None, None))[1]
    return dict(size=at-origin, labels=labels, relocations=records)
