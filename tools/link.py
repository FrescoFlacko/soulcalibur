#!/usr/bin/env python3
"""Link one SYSROF object at explicit section addresses.

Bindings use object spelling (including C's leading underscore). The fast
path needs no SDK or subprocess. Use --check-lnk to compare its output with
Hitachi on the same object, before applying the same unit tail to both.

The direct path was measured on another SHC 5.1 project (1,280 eligible units, all equal to lnk.exe).
Reproduce it on this tree with --all --check-lnk.
"""
from argparse import ArgumentParser
from collections import Counter
from concurrent.futures import ThreadPoolExecutor
from dataclasses import dataclass
from functools import lru_cache
from hashlib import sha256
import json
import os
from pathlib import Path
import re
import shlex
import shutil
from struct import pack_into, unpack_from
import subprocess
import tempfile
from time import perf_counter

if __package__:
    from . import sysrof as sr, toolpath
else:
    import sysrof as sr
    import toolpath

import processes
import srcpaths
import wibo
from matching.core import FLAGS, elf_loads
from units import compiler_options, effective_shc_flags, compiler_path, has_duplicate_shc_overrides, unit_header, verified_compiler

ROOT = Path(__file__).resolve().parents[1]


class LinkError(ValueError):
    """The object cannot be safely linked at the requested placement."""


class UnboundSymbolError(LinkError):
    def __init__(self, missing):
        self.missing = sorted(set(missing))
        super().__init__('unbound imports: ' + repr(self.missing))


class UnsupportedRelocationError(LinkError):
    """The Python linker cannot interpret a well-framed SYSROF feature."""


@dataclass(slots=True)
class LinkResult:
    sections: dict[str, bytes]
    symbols: dict[str, int]
    overflow: int
    used_fallback: bool
    raw_sizes: dict[str, int]

    @property
    def overflow_bytes(self):
        return self.overflow


def _s32(value):
    return ((value + 0x80000000) & 0xFFFFFFFF) - 0x80000000


def evaluate_expression(tokens, addresses, references, sizes):
    """Evaluate postfix SH linker arithmetic with signed 32-bit intermediates.

    '&', '|' and '^' are also accepted for callers with normalized expression
    tokens. Katana's assembler folds these on absolute operands and rejects
    them on relocatable operands. No unverified wire opcodes are assigned.
    """
    stack = []
    for op, arg in tokens:
        if op in (sr.ADDRESS, sr.START):
            value = addresses[arg]
            if value is None:
                raise LinkError(f'relocation needs a start for section index {arg}')
        elif op == sr.NAME:
            value = references[arg]
        elif op == sr.SIZE:
            value = sizes[arg]
        elif op == sr.CONSTANT:
            value = arg
        elif op in (sr.NEG, sr.SHR, sr.SHL, sr.CHECK_SHIFT):
            value = stack.pop()
            if op == sr.NEG:
                value = -value
            elif op == sr.CHECK_SHIFT:
                if value & 1:
                    raise LinkError('odd PC-relative relocation value')
            elif arg >= 32:
                raise UnsupportedRelocationError(f'shift count {arg} is not supported')
            elif op == sr.SHR:
                value >>= arg
            else:
                value <<= arg
        else:
            if op not in (sr.ADD, sr.SUB, sr.MUL, sr.DIV, '&', '|', '^'):
                raise UnsupportedRelocationError(f'unknown relocation opcode {op!r}')
            rhs, lhs = stack.pop(), stack.pop()
            if op == sr.ADD:
                value = lhs + rhs
            elif op == sr.SUB:
                value = lhs - rhs
            elif op == sr.MUL:
                value = lhs * rhs
            elif op == sr.DIV:
                if not rhs:
                    raise LinkError('division by zero in relocation')
                value = abs(lhs) // abs(rhs)
                if (lhs < 0) != (rhs < 0):
                    value = -value
            elif op == '&':
                value = lhs & rhs
            elif op == '|':
                value = lhs | rhs
            else:
                value = lhs ^ rhs
        stack.append(_s32(value))
    return stack[0]


def _field(dest, reloc, value):
    """Hitachi adds the expression to the existing field, preserving opcode bits."""
    at, field, mode = reloc.offset, reloc.field, reloc.mode
    if field == sr.LITTLE_ENDIAN_LONG:
        pack_into('<I', dest, at, (unpack_from('<I', dest, at)[0] + value) & 0xFFFFFFFF)
        return
    if field == sr.LITTLE_ENDIAN_WORD:
        width, old = 16, unpack_from('<H', dest, at)[0]
    elif field == sr.BRANCH12:
        width, old = 12, unpack_from('<H', dest, at)[0]
    elif field == sr.BYTE:
        width, old = 8, dest[at]
    else:
        raise UnsupportedRelocationError(f'unsupported relocation field {field.hex(" ")}')
    sign, limit = 1 << (width - 1), 1 << width
    addend = old & (limit - 1)
    # Normal fields take a signed addend. MOV.W/L and MOVA are unsigned.
    if mode != 0x07 and addend & sign:
        addend -= limit
    value = _s32(value) + addend
    low = 0 if mode == 0x07 else -sign
    high = sign if mode in (0x04, 0x14) else limit
    if not low <= value < high:
        raise LinkError(f'relocation value {value} does not fit {width} bits')
    value = (old & -limit) | (value & (limit - 1))
    if width == 8:
        dest[at] = value
    else:
        pack_into('<H', dest, at, value)


def _placement(obj, section_starts, bindings):
    unknown = section_starts.keys() - obj.sections.keys()
    if unknown:
        raise LinkError('placement for absent sections: ' + ', '.join(sorted(unknown)))
    missing = {s.name for s in obj.sections.values() if s.size and s.name not in section_starts}
    if missing:
        raise LinkError('non-empty sections without placement: ' + ', '.join(sorted(missing)))
    spans = []
    for name, start in section_starts.items():
        sec = obj.sections[name]
        if not 0 <= start < 2**32 or start + sec.size > 2**32 or start % sec.alignment:
            raise LinkError(f'invalid placement for {name} at {start:#x} (alignment {sec.alignment})')
        if sec.size:
            spans.append((start, start + sec.size, name))
    spans.sort()
    for a, b in zip(spans, spans[1:]):
        if a[1] > b[0]:
            raise LinkError(f'sections {a[2]} and {b[2]} overlap')
    unplaced_exports = {name for name, (sec, _) in obj.exports.items() if sec not in section_starts}
    if unplaced_exports:
        raise LinkError('exports without a placed section: ' + ', '.join(sorted(unplaced_exports)))
    missing = [name for name in obj.references if name not in bindings]
    if missing:
        raise UnboundSymbolError(missing)
    for name in obj.references:
        value = bindings[name]
        if not isinstance(value, int) or not 0 <= value < 2**32:
            raise LinkError(f'invalid external binding {name} = {value!r}')
    return spans


def _pattern(text):
    if not re.fullmatch(r'(?:[A-Fa-f0-9]{2}(?:[A-Fa-f0-9]{2})?|NOP)', text, re.I):
        raise LinkError(f'invalid fill pattern {text!r}')
    return b'\x09\x00' if text.upper() == 'NOP' else bytes.fromhex(text)[::-1]


def padding(size, pattern, address):
    """Use fill.py's little-endian word phase, including a possible odd byte."""
    if size < 0:
        raise LinkError('negative padding size')
    word = _pattern(pattern)
    if size and pattern.upper() == 'NOP' and (address % 2 or size % 2):
        raise LinkError(f'NOP fill needs aligned whole words at {address:#x}')
    return (word * (size // len(word))) + word[:size % len(word)]


def _finish(sections, symbols, starts, fill, end, used_fallback):
    raw_sizes = {name: len(data) for name, data in sections.items()}
    overflow = 0
    if end is not None:
        if 'P' not in starts or not starts['P'] <= end <= 2**32:
            raise LinkError('tail end requires a valid P range')
        stop = starts['P'] + raw_sizes['P']
        if stop > end:
            overflow = stop - end
        elif stop < end:
            spec = fill or 'NOP'
            interior, sep, tail = spec.partition(':')
            tail = tail.partition(':')[0]       # a third :0900 selects code alignment, not tail fill
            _pattern(interior)
            sections['P'] += padding(end - stop, tail if sep else interior, stop)
    return LinkResult(sections, symbols, overflow, used_fallback, raw_sizes)


def _python_link(obj, starts, bindings):
    if obj.unsupported:
        raise UnsupportedRelocationError('; '.join(dict.fromkeys(obj.unsupported)))
    addresses = [starts.get(s) for s in obj.sections]
    sizes = [s.size for s in obj.sections.values()]
    refs = [bindings[ref] for ref in obj.references]
    dest = [obj.section_data[s] for s in obj.sections]
    for r in obj.relocations:
        # Fast path for the compiler's most common expression and field.
        if len(r.tokens) == 1 and r.tokens[0].opcode == sr.NAME:
            value = refs[r.tokens[0].operand]
        else:
            value = evaluate_expression(r.tokens, addresses, refs, sizes)
        _field(dest[r.section_index], r, value)
    symbols = _exports_at(obj, starts)
    return {s: bytes(obj.section_data[s]) for s in starts}, symbols


def _exports_at(obj, starts):
    return {name: starts[sec] + offset for name, (sec, offset) in obj.exports.items() if sec in starts}


def _read_object(data_or_path):
    if isinstance(data_or_path, (bytes, bytearray, memoryview)):
        return bytes(data_or_path)
    return Path(data_or_path).read_bytes()


def link_object(obj_data_or_path, section_starts, bindings, *, fill=None, end=None, fallback_lnk=None):
    """Parse and link once. False disables fallback, True/None finds local lnk.

    An SDK with a run() method can also be passed as fallback_lnk. Layout
    errors, corrupt objects and missing bindings are not fallback candidates.
    Only P receives optional tail fill. Overflow never truncates linked bytes.
    """
    data = _read_object(obj_data_or_path)
    obj = sr.parse(data)
    spans = _placement(obj, section_starts, bindings)
    fallback = False
    try:
        sections, symbols = _python_link(obj, section_starts, bindings)
    except UnsupportedRelocationError:
        if fallback_lnk is False:
            raise
        sdk = None if fallback_lnk is True or fallback_lnk is None else fallback_lnk
        sections, symbols = _hitachi_link(data, obj, spans, section_starts, bindings, sdk)
        fallback = True
    return _finish(sections, symbols, section_starts, fill, end, fallback)


def _win(path, *, relative=False):
    path = Path(path).resolve()
    if relative and path.is_relative_to(ROOT):
        return str(path.relative_to(ROOT)).replace('/', '\\')
    return 'Z:' + str(path).replace('/', '\\')


class LocalSDK:
    """Local wibo runner, compatible with matching.gates.SDK's run protocol."""
    def __init__(self):
        sdk = os.environ.get('SDK_PATH')
        if not sdk and (ROOT / '.env').is_file():
            match = re.search(r'^\s*(?:export\s+)?SDK_PATH\s*=([^\n]+)', (ROOT / '.env').read_text(), re.M)
            if match:
                sdk, = shlex.split(match[1], comments=True)
        if not sdk or not shutil.which('wibo'):
            raise LinkError('set SDK_PATH and put wibo on PATH (e.g. ~/dc-tools/bin) for local SDK tools')
        sdk = Path(sdk).expanduser()
        sdk = sdk if sdk.is_absolute() else ROOT / sdk
        asm = next((p for p in sdk.rglob('*') if p.name.lower() == 'asmsh.exe'), None)
        if asm is None:
            raise LinkError(f'asmsh.exe not found under {sdk}')
        self.folder = asm.parent
        self.tools = {p.stem.lower(): p for p in asm.parent.iterdir() if p.suffix.lower() == '.exe'}
        self.env = dict(os.environ, SHC_LIB=_win(self.folder), SHC_INC=_win(self.folder))

    def run(self, name, args, log, *, tool=None, env=None, outputs=(), duplicate_options=False):
        executable = tool or self.tools.get(name)
        if executable is None:
            raise LinkError(f'{name}.exe not found under {self.folder}')
        args = list(args)
        outputs = tuple(map(Path, outputs))
        duplicate_opt = duplicate_options or has_duplicate_shc_overrides(args)
        allowed = (816, 817, 874, 875) if name == 'asmsh' else (
            (1300,) if name == 'shc' and duplicate_opt else ())

        def invoke(argv, **kwargs):
            for path in outputs:
                path.unlink(missing_ok=True)
            try:
                outcome = processes.run(argv, errors='replace', **kwargs)
            except subprocess.TimeoutExpired as exc:
                outcome = exc
            output = wibo.process_output(outcome)
            # Not all LNK releases give this error a numeric diagnostic code.
            if re.search(r'^\*\*\s+.*CANNOT DEFINED', output, re.I | re.M):
                Path(log).write_text(output)
                raise LinkError(f'{name} failed: {output[-1800:].strip()}')
            if isinstance(outcome, subprocess.TimeoutExpired):
                raise outcome
            return outcome

        try:
            result = wibo.run_wibo(executable, args, cwd=ROOT, env=env or self.env,
                                   timeout=180 if name == 'lnk' else 45,
                                   allowed_warnings=allowed, command_fn=invoke)
        except subprocess.TimeoutExpired as exc:
            Path(log).write_text(wibo.process_output(exc))
            raise LinkError(f'{name} timed out') from exc
        output = wibo.process_output(result)
        Path(log).write_text(output)
        if (result.returncode or wibo.has_sdk_diagnostic(output, allowed_warnings=allowed)
                or re.search(r'\bABORT\b', output, re.I)):
            raise LinkError(f'{name} failed: {output[-1800:].strip()}')


def _lnk_hex(value):
    word = f'{value:08X}'
    return word if word[0].isdigit() else '0' + word


def _hitachi_link(data, obj, spans, starts, bindings, sdk):
    sdk = sdk if sdk is not None else LocalSDK()
    def safe_name(name):
        if not re.fullmatch(r'[\w.$@]+', name, re.ASCII):
            raise LinkError(f'invalid Hitachi symbol or section name {name!r}')
        return name
    with tempfile.TemporaryDirectory(prefix='sclnk_') as work:
        work = Path(work)
        source, elf, symbols_map = (work / n for n in ('in.obj', 'out.elf', 'out.map'))
        source.write_bytes(data)
        commands = ['elf', 'output ' + _win(elf), 'print ' + _win(symbols_map)]
        # Explicit addresses also prevent lnk from silently laying out an unplaced
        # section beside another section.
        if starts:
            commands.append('start ' + ','.join(f'{safe_name(n)}({_lnk_hex(a)})' for n, a in starts.items()))
        commands += ['input ' + _win(source)]
        for n in sorted(set(obj.references)):
            value = bindings[n]
            commands.append(f'define {safe_name(n)}({_lnk_hex(value)})')
        sub = work / 'link.sub'
        sub.write_text('\n'.join([*commands, 'exit', '']))
        outputs = dict(outputs=(elf, symbols_map)) if isinstance(sdk, LocalSDK) else {}
        sdk.run('lnk', ['-subcommand=' + _win(sub)], work / 'link.log', **outputs)
        loads = elf_loads(elf.read_bytes())
        # PT_LOAD may cover several adjacent sections; split at the declared
        # boundaries. Require coverage of every byte and reject extra loads.
        buffers = {n: bytearray(obj.sections[n].size) for n in starts}
        covered = 0
        for load in loads:
            low = load['address']
            high = low + load['memory_size']
            remaining = high - low
            for begin, end, name in spans:
                left, right = max(low, begin), min(high, end)
                if left >= right:
                    continue
                remaining -= right - left
                file_end = min(right, low + load['file_size'])
                if left < file_end:
                    buffers[name][left - begin:file_end - begin] = load['data'][left - low:file_end - low]
                if file_end < right and name != 'B':
                    raise LinkError(f'Hitachi did not write file-backed bytes for {name}')
                covered += right - left
            if remaining:
                raise LinkError(f'Hitachi wrote outside declared section ranges at {low:#x}')
        if covered != sum(obj.sections[n].size for n in starts):
            raise LinkError('Hitachi did not cover the declared section ranges')
        symbols = _exports_at(obj, starts)
        found = {m[1]: int(m[2], 16) for m in re.finditer(
            r"^\s*(\S+)\s+H'([0-9A-Fa-f]{8})\s+(?:ENT|DAT|ABS)\b",
            symbols_map.read_text(errors='replace'), re.M)}
        for n, address in symbols.items():
            if n in found and found[n] != address:
                raise LinkError(f'Hitachi placed {n} at {found[n]:#x}, expected {address:#x}')
        symbols.update({n: a for n, a in found.items() if n not in obj.references})
        return {n: bytes(v) for n, v in buffers.items()}, symbols


def link_with_hitachi(obj_data_or_path, section_starts, bindings, *, fill=None, end=None, sdk=None):
    """Independently link the same object with Katana lnk.exe for parity checks."""
    data = _read_object(obj_data_or_path)
    obj = sr.parse(data)
    spans = _placement(obj, section_starts, bindings)
    sections, symbols = _hitachi_link(data, obj, spans, section_starts, bindings, sdk)
    return _finish(sections, symbols, section_starts, fill, end, True)


# Strip comments without treating a delimiter inside a quoted token as a comment.
_LEX = re.compile(r'//[^\n]*|/\*.*?\*/|"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'', re.S)
_DIRECTIVE = re.compile(r'^\s*(?:#|%:)\s*(pragma|include|include_next|import)\b([^\n]*)', re.M)


def _source_safety(source_text, path, seen):
    text = source_text.replace('??=', '#').replace('??/', '\\')
    text = re.sub(r'\\\r?\n', '', text)
    text = _LEX.sub(lambda m: (' ' + '\n' * m[0].count('\n')) if m[0].startswith('/') else m[0], text)
    if re.search(r'\b_Pragma\s*\(', text):
        return 'unverified _Pragma directive'
    for m in _DIRECTIVE.finditer(text):
        command, arg = m[1], m[2].strip()
        if command == 'pragma':
            if re.search(r'\binline_asm\b', arg, re.I):
                return '#pragma inline_asm'
            if not re.match(r'(?:once|pack)\b', arg):
                return f'unverified #pragma {arg}'
            continue
        match = re.fullmatch(r'"([^"\n]+)"', arg)
        if command != 'include' or not match or '\\' in match[1] or Path(match[1]).is_absolute():
            return f'unverified #{command} {arg}'
        header = next(((parent / match[1]).resolve()
                       for parent in (path.parent, *(ROOT / d for d in srcpaths.INCLUDE_DIRS))
                       if (parent / match[1]).is_file()), None)
        if header is None:
            return f'unresolved include {arg}'
        if header not in seen:
            seen.add(header)
            reason = _source_safety(header.read_text(encoding='latin-1'), header, seen)
            if reason:
                return f'{reason} in {match[1]}'
    return ''


def _recipe_options(recipe):
    full = recipe.get('flags')
    options = recipe.get('options')
    if options is None:
        options = list(full or ())
        if options[:len(FLAGS)] == FLAGS:
            options = options[len(FLAGS):]
    elif full is not None and list(full) not in (list(options), [*FLAGS, *options], effective_shc_flags(FLAGS, options), effective_shc_flags(FLAGS, options, compiler_tag=compiler_options(list(options))[0])):
        raise LinkError('compiler flags differ from the unit options')
    tag, opts = compiler_options(list(options))
    if compiler := recipe.get('compiler'):
        actual = compiler['tag'] if isinstance(compiler, dict) else compiler
        if tag and tag != actual:
            raise LinkError('conflicting compiler tags in unit recipe')
        tag = actual
    if tag:
        compiler_options(['@shc', tag, *opts])
    return tag, opts


def can_use_direct_machinecode(unit_recipe, source_text) -> tuple[bool, str]:
    """Conservative preflight for this repo's matching-unit recipes.

    The compiled object must still pass placement (only P may be nonempty).
    Nonzero interior fill is refused even when a particular source happens
    not to emit a reserve. Source text alone cannot establish reserve layout.
    """
    if unit_recipe['data'] is not None:
        return False, '@data split'
    if unit_recipe.get('bss') is not None or '@bss' in source_text.partition('\n')[0].lower():
        return False, '@bss section'
    if unit_recipe.get('patch') is not None or '@patch' in source_text.partition('\n')[0].lower():
        return False, '@patch asm fix'
    if unit_recipe['start'] % 4:
        return False, 'start is not four-aligned (literal pool rebasing)'
    if unit_recipe['poolalign'] != '-':
        return False, '@poolalign'
    fill = unit_recipe.get('fill') or 'NOP'
    interior, sep, tail = fill.partition(':')
    tail, _, align = tail.partition(':')
    if sep and not tail:
        return False, 'missing tail fill pattern'
    if align:
        return False, 'code alignment fill (direct SHC pads .ALIGN with 0009)'
    try:
        has_interior_fill = any(_pattern(interior))
        has_tail_fill = any(_pattern(tail or interior))
        _, flags = _recipe_options(unit_recipe)
    except ValueError as exc:
        return False, str(exc)
    if has_interior_fill:
        return False, 'nonzero interior @fill (direct SHC reserves are zero)'
    # -extra=a=800/c00 stays on the assembly path: native 32-byte alignment
    # can give direct SHC objects an implicit tail past the assembly extent.
    if (set(flags) - {'-align16', '-extra=a=400', '-cpu=sh3', '-macsave=0', '-macsave=1',
                      '-noloop', '-fpu=double', '-fpu=mixed', '-nosize', '-speed'}
            or ('-macsave=0' in flags and '-macsave=1' in flags)
            or ('-fpu=double' in flags and '-fpu=mixed' in flags)
            or ('-nosize' in flags and '-speed' in flags)):
        return False, 'unverified compiler options'
    if '-align16' in flags and (unit_recipe['start'] % 16 or unit_recipe.get('end', 0) % 16
                                or has_tail_fill):
        return False, '-align16 section alignment or nonzero tail fill'
    source = unit_recipe.get('source')
    source = source.get('path') if isinstance(source, dict) else source
    path = Path(source or srcpaths.source(unit_recipe.get('name', 'unit'), ROOT)
                or ROOT / 'src' / (unit_recipe.get('name', 'unit') + '.c'))
    reason = _source_safety(source_text, path, {path.resolve()})
    return (False, reason) if reason else (True, '')


@lru_cache(maxsize=2)
def _compiler(tag):
    return verified_compiler(tag)


def _compile(sdk, recipe, source, work, mode):
    tag, opts = _recipe_options(recipe)
    obj = work / ('unit.obj' if mode == 'machinecode' else 'unit.s')
    log = work / 'compiler.log'
    obj.unlink(missing_ok=True)
    output = _win(obj, relative=True)
    src = _win(source, relative=True)
    args = [src, '-code=' + mode, '-object=' + output, *effective_shc_flags(FLAGS, opts, compiler_tag=tag)]
    env = dict(sdk.env, SHC_TMP=_win(work))
    tool, extra = None, {}
    # The duplicate is visible only before the arguments move to a subcommand file.
    if has_duplicate_shc_overrides(args):
        extra = dict(duplicate_options=True)
    if tag:
        record = _compiler(tag)
        if isinstance(recipe.get('compiler'), dict) and recipe['compiler'] != record:
            raise LinkError('unit compiler recipe differs from the pinned compiler')
        tool = compiler_path(tag)
        folder = _win(Path(tool).parent)
        env.update(SHC_LIB=folder, SHC_INC=folder)
        sub = work / 'compiler.sub'
        sub.write_text('\n'.join(subprocess.list2cmdline([arg]) for arg in args) + '\n')
        args = ['-subcommand=' + _win(sub, relative=True)]
    sdk.run('shc', args, log, tool=tool, env=env, outputs=(obj,), **extra)
    if not obj.is_file():
        raise LinkError(f'SHC reported success but did not create {obj.name}')
    return obj, log.read_text(errors='replace')


def compile_and_link_direct(sdk, unit_recipe, source_path, work_dir, bindings, *, use_fallback=True,
                            infer_bindings=None):
    """Compile using pinned build flags and return (LinkResult, compiler log)."""
    source = Path(source_path).resolve()
    eligible, reason = can_use_direct_machinecode(dict(unit_recipe, source=source),
                                                  source.read_text(encoding='latin-1'))
    if not eligible:
        raise LinkError('direct machinecode ineligible: ' + reason)
    work = Path(work_dir).resolve()
    work.mkdir(parents=True, exist_ok=True)
    sdk = sdk if sdk is not None else LocalSDK()
    obj = work / 'unit.obj'
    obj.unlink(missing_ok=True)
    if '-' in _win(work, relative=True):
        # SHC parses -object independently of shell quoting. Keep the result
        # and log in the caller's directory, but compile in a safe one.
        with tempfile.TemporaryDirectory(prefix='scshc_', dir='/tmp') as safe:
            path, log = _compile(sdk, unit_recipe, source, Path(safe), 'machinecode')
            shutil.copyfile(path, obj)
            (work / 'compiler.log').write_text(log)
    else:
        obj, log = _compile(sdk, unit_recipe, source, work, 'machinecode')
    if infer_bindings is not None:
        extra = infer_bindings(sr.references(obj), bindings)
        if extra:
            bindings = {**bindings, **extra}
    return (link_object(obj, {'P': unit_recipe['start']}, bindings, fill=unit_recipe.get('fill'),
                        end=unit_recipe['end'], fallback_lnk=sdk if use_fallback else False), log)


def iter_units(root=ROOT):
    for path in srcpaths.c_files(root):
        text = path.read_text(encoding='latin-1')
        header = unit_header(text.split('\n', 1)[0], Path(root), path)
        if header:
            start, end, data, fill, align, tag, flags = header
            yield dict(name=path.stem, start=start, end=end, data=data, fill=fill, poolalign=align,
                       options=flags, compiler=tag, source=path), text


def read_bindings(root=ROOT):
    root = Path(root)
    result = {}
    def bind(name, address):
        if result.setdefault('_' + name, address) != address:
            raise LinkError(f'conflicting symbol {name}')
    for line in (root / 'functions.txt').read_text().splitlines():
        p = line.split()
        if p and p[0] in ('F', 'D'):
            bind(p[3], int(p[1], 16))
    for line in (root / 'symbols.txt').read_text().splitlines():
        p = line.split('#', 1)[0].split()
        if len(p) == 2:
            bind(p[1], int(p[0], 16))
    return result


def main(argv=None):
    parser = ArgumentParser(description=__doc__.split('\n\n', 1)[0])
    mode = parser.add_mutually_exclusive_group(required=True)
    mode.add_argument('--unit', help='unit name (file stem anywhere under src/), with or without .c')
    mode.add_argument('--all', action='store_true')
    parser.add_argument('--jobs', type=int, default=min(4, os.cpu_count() or 1))
    parser.add_argument('--out-dir', type=Path, default=ROOT / 'build/links')
    parser.add_argument('--check-lnk', action='store_true')
    args = parser.parse_args(argv)
    if args.jobs < 1:
        parser.error('--jobs must be at least 1')
    return _main(args, parser)


def _main(args, parser):
    units = [(u, t) for u, t in iter_units() if args.all or u['name'] == Path(args.unit).stem]
    if not units:
        parser.error(f'no @unit source named {args.unit}')
    base = int((ROOT / 'BASE').read_text(), 16)
    original = (ROOT / 'orig/1ST_READ.BIN').read_bytes()
    bindings, sdk = read_bindings(), None
    eligible, rejected = [], Counter()
    for u, source_text in units:
        target = args.out_dir / (u['name'] + '.bin')
        target.unlink(missing_ok=True)
        target.with_suffix('.json').unlink(missing_ok=True)
        use, reason = can_use_direct_machinecode(u, source_text)
        if use:
            eligible.append(u)
        else:
            rejected[reason] += 1
            if not args.all:
                print(f"{u['name']}: ineligible ({reason})")
    args.out_dir.mkdir(parents=True, exist_ok=True)
    if eligible:
        sdk = LocalSDK()

    total_start = perf_counter()
    with tempfile.TemporaryDirectory(prefix='scunits_') as scratch:
        def check(u):
            n, start, end = u['name'], u['start'], u['end']
            work = Path(scratch) / n
            if not base <= start < end <= base + len(original):
                return n, 'unit outside image', 0, False
            try:
                result, _ = compile_and_link_direct(sdk, u, u['source'], work, bindings,
                                                    use_fallback=not args.check_lnk)
                raw = (work / 'unit.obj').read_bytes()
                before = perf_counter()
                if not result.used_fallback:
                    link_object(raw, {'P': start}, bindings, fill=u['fill'], end=end, fallback_lnk=False)
                elapsed = perf_counter() - before
                if args.check_lnk:
                    witness = link_with_hitachi(raw, {'P': start}, bindings, fill=u['fill'], end=end, sdk=sdk)
                    if result.sections != witness.sections or result.symbols != witness.symbols:
                        return n, 'DIFFERS from Hitachi lnk', elapsed, False
                if result.overflow or result.sections['P'] != original[start - base:end - base]:
                    return n, f'DIFFERS from orig/1ST_READ.BIN (overflow {result.overflow})', elapsed, False
                blob = result.sections['P']
                (args.out_dir / (n + '.bin')).write_bytes(blob)
                (args.out_dir / (n + '.json')).write_text(json.dumps(
                    dict(start=start, end=end, raw_size=result.raw_sizes['P'],
                         sha256=sha256(blob).hexdigest()), sort_keys=True) + '\n')
                return n, '', elapsed, result.used_fallback
            except (OSError, ValueError) as exc:
                return n, str(exc), 0, False

        matched, fallback, cpu_time = 0, 0, 0.0
        with ThreadPoolExecutor(max_workers=args.jobs) as pool:
            for name, error, elapsed, used_fallback in pool.map(check, eligible):
                if error:
                    print(f'{name}: {error}', flush=True)
                else:
                    matched += 1
                    cpu_time += elapsed
                    fallback += used_fallback
                    if not args.all:
                        print(f'{name}: MATCH')
    wall = perf_counter() - total_start
    print(f'{matched}/{len(eligible)} eligible MATCH, {len(units) - len(eligible)} ineligible'
          f', {fallback} SDK fallbacks, {wall:.2f} s')
    for reason, count in sorted(rejected.items()):
        print(f'  {count:4d}  {reason}')
    if matched > fallback:
        print(f'Mean Python link from memory {cpu_time * 1000 / (matched - fallback):.3f} ms/unit'
              + (' (Hitachi parity verified)' if args.check_lnk else ''))
    return int(matched != len(eligible) or (not args.all and not eligible))


if __name__ == '__main__':
    try:
        raise SystemExit(main())
    except (OSError, ValueError) as exc:
        raise SystemExit(f'ERROR: {exc}') from None
