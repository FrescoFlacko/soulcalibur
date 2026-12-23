#!/usr/bin/env python3
"""Fresh SDK matching gates; writes only the requested evidence/scratch directory.

See docs/matching/README.md for commands and limits.
No baseline is updated unless --freeze is explicitly supplied.
"""
import argparse
from concurrent.futures import ThreadPoolExecutor
import json
import os
import re
import shutil
import subprocess
import sys
import threading
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from matching.core import (ASM_FLAGS, FLAGS, asm_model, digest, elf_loads, first_bytes,
                  first_records, identity, map_symbols, read_loads, sections, write_report, expression_value,
                  tree_input_path, local_path, recorded_path)
from matching.registry import dependencies, source_issues
import toolpath  # add the baseline tools to sys.path
import srcpaths
from units import compiler_identity, compiler_options, compiler_path, effective_shc_flags, has_duplicate_shc_overrides, require_sdk, verified_compiler
from wibo import has_sdk_diagnostic, process_output, run_wibo

ROOT = Path(__file__).resolve().parents[2]
LOADED_TOOLING = [identity(ROOT/'tools/matching'/name) for name in ('core.py', 'gates.py', 'registry.py')]
LOADED_TOOLING.extend(identity(ROOT/'tools'/path) for path in ('processes.py', 'wibo.py', '1-2-baseline/units.py'))


def command(argv, *, cwd=None, stdin=subprocess.DEVNULL, capture_output=True, text=True,
            timeout=1800, **kwargs):
    import processes
    return processes.run(list(map(str, argv)), cwd=ROOT if cwd is None else cwd, stdin=stdin,
                         capture_output=capture_output, text=text, timeout=timeout, **kwargs)


def units():
    r = command([sys.executable, ROOT/'tools/1-2-baseline/units.py', '--units'])
    if r.returncode:
        raise ValueError(r.stderr)
    from units import unit_bss, unit_patch, unit_patch_path
    sources = srcpaths.index(ROOT)       # units may sit in any folder under src/; name = stem
    out = []
    for line in r.stdout.splitlines():
        n, s, e, ds, de, fill, align, *opts = line.split()
        tag, opts = compiler_options(opts)
        src_path = sources.get(n, ROOT/('src/'+n+'.c'))
        first = src_path.read_text(errors='replace').partition('\n')[0]
        bss = unit_bss(first)
        patch = unit_patch(first, ROOT, src_path)
        out.append(dict(name=n, start=int(s, 16), end=int(e, 16),
                        data=None if ds == '-' else [int(ds, 16), int(de, 16)],
                        bss=bss,
                        patch=patch,
                        patch_file=identity(unit_patch_path(patch, ROOT, src_path)) if patch else None,
                        fill=fill, poolalign=align, options=opts,
                        flags=FLAGS+opts, source=identity(src_path)))
        if tag:
            out[-1]['compiler'] = compiler_identity(tag)
    return out


def bindings():
    out = {}
    for line in (ROOT/'functions.txt').read_text().splitlines():
        p = line.split()
        if p and p[0] in ('F', 'D'):
            out['_'+p[3]] = int(p[1], 16)
    for line in (ROOT/'symbols.txt').read_text().splitlines():
        p = line.split('#')[0].split()
        if len(p) == 2:
            a, n = int(p[0], 16), '_'+p[1]
            if n in out and out[n] != a:
                raise ValueError('conflicting symbol '+n)
            out[n] = a
    return out


def win(path):
    path = Path(path).resolve()
    # Preserve build.sh's repo-relative Windows calling convention. SHC's
    # parser rejects hyphens in -object paths, including checkout directory
    # names that an absolute path would unnecessarily expose to that parser.
    if path.is_relative_to(ROOT):
        return str(path.relative_to(ROOT)).replace('/', '\\')
    return 'Z:'+str(path).replace('/', '\\')



def _short_tmp(work):
    """SHC fails with '3321 (F) Illegal environment variable' if SHC_TMP is long.
    Use a short deterministic per-work directory under /tmp/shctmp when work path exceeds 55 chars."""
    w = Path(work).resolve()
    w.mkdir(parents=True, exist_ok=True)
    s = 'Z:' + str(w).replace('/', '\\')
    if len(s) <= 55:
        return s
    import hashlib
    h = hashlib.sha1(s.encode()).hexdigest()[:12]
    t = Path('/tmp/shctmp') / h
    t.mkdir(parents=True, exist_ok=True)
    return 'Z:' + str(t).replace('/', '\\')


class SDK:
    def __init__(self, work):
        sdk = os.environ.get('SDK_PATH')
        if not sdk:
            m = re.search(r'^SDK_PATH=["\']?([^"\'\n]+)', (ROOT/'.env').read_text(), re.M)
            sdk = m[1] if m else None
        if not sdk:
            raise ValueError('SDK_PATH is not configured')
        assembler = next(p for p in Path(sdk).rglob('*') if p.name.lower() == 'asmsh.exe')
        self.folder = assembler.parent
        self.tools = {p.name.lower()[:-4]: p for p in self.folder.iterdir() if p.suffix.lower() == '.exe'}
        self.env = dict(os.environ, SHC_LIB=win(self.folder), SHC_INC=win(self.folder),
                        SHC_TMP=_short_tmp(work))
        self.diagnostics = []

    def for_work(self, work):
        """Return an isolated SDK handle sharing read-only tool paths with its own SHC_TMP and diagnostics."""
        w = Path(work).resolve()
        w.mkdir(parents=True, exist_ok=True)
        clone = object.__new__(SDK)
        clone.folder = self.folder
        clone.tools = self.tools
        clone.env = dict(self.env, SHC_TMP=_short_tmp(w))
        clone.diagnostics = []
        return clone

    def evidence(self):
        out = dict(compiler_flags=FLAGS, assembler_flags=ASM_FLAGS, tools={})
        for name in ('shc', 'asmsh', 'lnk', 'elf2bin'):
            p = self.tools[name]
            r = run_wibo(p, [], env=self.env, command_fn=command)
            # Compiler's default help lacks its banner; version is embedded in EXE.
            strings = p.read_bytes().decode('latin1')
            pattern = {'shc': r'SH SERIES C/C\+\+ Compiler Ver\. [^\x00\r\n]+',
                       'asmsh': r'SH SERIES ASSEMBLER Ver\. [^\x00\r\n]+',
                       'lnk': r'H SERIES LINKAGE EDITOR Ver\. [^\x00\r\n]+',
                       'elf2bin': r'ELF2BIN: ELF -> binary converter Ver\. [^\x00\r\n]+'}[name]
            m = re.search(pattern, r.stdout+r.stderr) or re.search(pattern, strings)
            if not m:
                raise ValueError('unidentified tool version '+name)
            out['tools'][name] = dict(**identity(p), version=m[0],
                                      version_evidence='banner or embedded EXE version string')
        out['compiler_components'] = [identity(p) for p in sorted(self.folder.iterdir()) if p.is_file()]
        return out

    def run(self, name, args, log, *, tool=None, env=None, outputs=(), duplicate_options=False, allow_warnings=()):
        timeout = 180 if name == 'lnk' else 45
        args = list(args)
        outputs = tuple(map(Path, outputs))
        duplicate_options = duplicate_options or has_duplicate_shc_overrides(args)
        allowed_warnings = tuple(allow_warnings) + ((816, 817, 874, 875) if name == 'asmsh' else (
            (1300,) if name == 'shc' and duplicate_options else ()))

        def invoke(argv, **kwargs):
            for path in outputs:
                path.unlink(missing_ok=True)
            return command(argv, **kwargs)

        try:
            r = run_wibo(tool or self.tools[name], args, env=env or self.env, timeout=timeout,
                         allowed_warnings=allowed_warnings, command_fn=invoke)
        except subprocess.TimeoutExpired as exc:
            Path(log).write_text(process_output(exc))
            raise
        output = process_output(r)
        Path(log).write_text(output)
        warnings = re.findall(r':\s*(\d+)\s*\(W\)\s*([^\n]+)', output)
        # fill.py intentionally lowers section alignment to 2. These warnings
        # include section-relative longword phase and deferred boundary checks.
        # Preserve them and
        # require the linked bytes and symbol addresses; reject other warnings.
        self.diagnostics.extend(dict(tool=name, code=int(code), message=message)
                                for code, message in warnings)
        # SDK linker can return zero with undefined symbols or other warnings.
        if r.returncode or has_sdk_diagnostic(output, allowed_warnings=allowed_warnings):
            hint = ''
            if (name == 'shc' and 'Invalid command parameter' in output
                    and any(str(x).startswith('-object=') and '-' in str(x)[8:] for x in args)):
                hint = ' Use a work directory without hyphens; this SHC parser rejects hyphens in output paths.'
            raise ValueError('%s failed; see %s: %s%s' % (name, log, output[-1000:], hint))
        missing = [str(path) for path in outputs if not path.is_file()]
        if missing:
            raise ValueError('%s succeeded without producing %s; see %s' % (name, ', '.join(missing), log))


def compile_shc(sdk, unit, raw, log):
    mode = '-code=machinecode' if '-goptimize' in unit['flags'] else '-code=asm'
    src_path = local_path(unit['source']['path'])
    src_arg = win(src_path)
    if '-' in src_arg:
        staged = raw.with_suffix('.c')
        staged.write_bytes(src_path.read_bytes())
        src_arg = win(staged)
    compiler = unit.get('compiler')
    args = [src_arg, mode, '-object='+win(raw), *effective_shc_flags(unit['flags'], compiler_tag=compiler['tag'] if compiler else None)]
    if compiler is None:
        # SHC 5.0's command parameter buffer overflows on normal unit paths; always pass via -subcommand.
        sub = raw.with_suffix('.sub')
        sub.write_text('\n'.join(subprocess.list2cmdline([arg]) for arg in args) + '\n')
        sdk.run('shc', ['-subcommand=' + win(sub)], log, outputs=(raw,),
                duplicate_options=has_duplicate_shc_overrides(args), allow_warnings=range(0, 10000))
        return
    tag = compiler['tag']
    require_sdk(ROOT, tag, unit['start'], unit['end'], unit['data'])
    if verified_compiler(tag) != compiler:
        raise ValueError('unit compiler recipe differs from the pinned compiler')
    folder = win(compiler_path(tag).parent)
    # SHC 5.0's command parameter buffer overflows with normal unit paths.
    sub = raw.with_suffix('.sub')
    sub.write_text('\n'.join(subprocess.list2cmdline([arg]) for arg in args)+'\n')
    dup = has_duplicate_shc_overrides(args)
    sdk.run('shc', ['-subcommand='+win(sub)], log, tool=compiler_path(tag),
            env=dict(sdk.env, SHC_LIB=folder, SHC_INC=folder), outputs=(raw,),
            duplicate_options=dup)


CACHE_SCHEMA = 1


def gate_toolchain_hash(toolchain):
    """Hash all compiler/tool/script identities that influence unit compilation & verification."""
    fill_id = identity(ROOT/'tools/1-2-baseline/fill.py')
    return digest(json.dumps(dict(
        schema=CACHE_SCHEMA,
        toolchain=toolchain,
        loaded_tooling=LOADED_TOOLING,
        fill=fill_id,
    ), sort_keys=True).encode())


def _unit_cache_key(u, source_dependencies, original, base, toolchain_hash):
    slices = [('P', u['start'], u['end'], digest(original[u['start']-base:u['end']-base]))]
    if u['data']:
        ds, de = u['data']
        slices.append(('C', ds, de, digest(original[ds-base:de-base])))
    payload = dict(
        schema=CACHE_SCHEMA,
        toolchain_hash=toolchain_hash,
        name=u['name'],
        start=u['start'],
        end=u['end'],
        data=u['data'],
        bss=u.get('bss'),
        patch=u.get('patch'),
        patch_file=u.get('patch_file'),
        fill=u['fill'],
        poolalign=u['poolalign'],
        flags=u['flags'],
        options=u.get('options', []),
        compiler=u.get('compiler'),
        source=u['source'],
        source_dependencies=source_dependencies,
        original_slices=slices,
    )
    return digest(json.dumps(payload, sort_keys=True).encode())


def _atomic_write_bytes(path, data):
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.parent / ('.%s.%d.%d.tmp' % (path.name, os.getpid(), threading.get_ident()))
    try:
        tmp.write_bytes(data)
        os.replace(tmp, path)
    finally:
        if tmp.exists():
            tmp.unlink(missing_ok=True)


def _check_frozen_witness(u, n, relocs, frozen):
    issues = []
    if frozen is not None:
        # Ledgered renames (docs/matching/renames.json) change symbol names, never bytes:
        # compare the frozen witness under the current names.
        sys.path.insert(0, str(ROOT/'tools'))
        import renames
        d = first_records(renames.rename_witness(frozen['relocations']), relocs, 'relocations')
        if d:
            issues.append(d)
        for key in ('flags', 'fill', 'poolalign', 'data', 'start', 'end', 'compiler'):
            if frozen.get(key) != u.get(key):
                issues.append(dict(unit=n, section='recipe', offset=0, nearest_symbol=None,
                                   expected={key: frozen.get(key)}, actual={key: u.get(key)}))
    return issues


def _load_cached_unit(cache_dir, cache_key, u, source_dependencies, folder, bound, frozen):
    entry = Path(cache_dir) / cache_key[:2] / cache_key
    meta_path = entry / 'meta.json'
    if not meta_path.is_file():
        return None
    try:
        meta = json.loads(meta_path.read_text())
    except (OSError, ValueError):
        return None
    if meta.get('schema') != CACHE_SCHEMA or meta.get('key') != cache_key:
        return None
    used_bindings = meta.get('used_bindings')
    if not isinstance(used_bindings, dict):
        return None
    # Every imported or exported symbol touched by this unit must still bind identically.
    for sym, expected_addr in used_bindings.items():
        if bound.get(sym) != expected_addr:
            return None
    pieces_meta = meta.get('pieces')
    if not isinstance(pieces_meta, list) or not pieces_meta:
        return None
    folder.mkdir(parents=True, exist_ok=True)
    pieces = []
    obj_identities = []
    for pm in pieces_meta:
        cached_obj = entry / pm['obj_name']
        if not cached_obj.is_file():
            return None
        obj_bytes = cached_obj.read_bytes()
        if digest(obj_bytes) != pm['obj_sha256']:
            return None
        dst_obj = folder / pm['obj_name']
        dst_obj.write_bytes(obj_bytes)
        dst_src = folder / pm['src_name']
        pieces.append((pm['section'], pm['lo'], pm['hi'], dst_src, dst_obj))
        obj_identities.append(dict(path=str(dst_obj), size=len(obj_bytes), sha256=pm['obj_sha256']))
    n = u['name']
    relocs = meta['relocations']
    issues = _check_frozen_witness(u, n, relocs, frozen)
    result = dict(gate='unit:'+n, status='FAIL' if issues else 'PASS',
                  first_divergence=issues[0] if issues else None, issues=issues,
                  flags=u['flags'], assembler_flags=ASM_FLAGS, source=u['source'],
                  source_dependencies=source_dependencies,
                  sections=meta['sections'], relocations=relocs,
                  outputs=obj_identities,
                  exports=meta['exports'])
    if 'compiler' in u:
        result['compiler'] = u['compiler']
    result['assembler_deferred_diagnostics'] = meta['assembler_deferred_diagnostics']
    return result, pieces


def _store_cached_unit(cache_dir, cache_key, pieces, byte_sections, relocs, exports_map,
                       used_bindings, diagnostics):
    entry = Path(cache_dir) / cache_key[:2] / cache_key
    pieces_meta = []
    for sec, lo, hi, src, obj in pieces:
        obj_bytes = obj.read_bytes()
        obj_sha = digest(obj_bytes)
        _atomic_write_bytes(entry / obj.name, obj_bytes)
        pieces_meta.append(dict(section=sec, lo=lo, hi=hi, src_name=src.name,
                                obj_name=obj.name, obj_sha256=obj_sha))
    meta = dict(
        schema=CACHE_SCHEMA,
        key=cache_key,
        used_bindings=used_bindings,
        sections=byte_sections,
        relocations=relocs,
        exports=exports_map,
        assembler_deferred_diagnostics=diagnostics,
        pieces=pieces_meta,
    )
    _atomic_write_bytes(entry / 'meta.json', (json.dumps(meta, separators=(',', ':')) + '\n').encode())


def compile_unit(sdk, u, work, original, base, frozen=None, bound=None, *,
                 cache_dir=None, toolchain_hash=None):
    n = u['name']
    source_dependencies = dependencies(ROOT, u)
    for source in [local_path(u['source']['path']), *[ROOT/x['path'] for x in source_dependencies]]:
        problems = source_issues(source.read_text())
        if problems:
            raise ValueError('unit %s source audit failed (%s): %s' % (n, source, ', '.join(problems)))
    if bound is None:
        bound = bindings()
    folder = work/n
    cache_key = None
    if cache_dir is not None and toolchain_hash is not None:
        # Live compiler verification before accepting any cached object.
        if u.get('compiler') is not None:
            tag = u['compiler']['tag']
            require_sdk(ROOT, tag, u['start'], u['end'], u['data'])
            if verified_compiler(tag) != u['compiler']:
                raise ValueError('unit compiler recipe differs from the pinned compiler')
        cache_key = _unit_cache_key(u, source_dependencies, original, base, toolchain_hash)
        hit = _load_cached_unit(cache_dir, cache_key, u, source_dependencies, folder, bound, frozen)
        if hit is not None:
            return hit
    diagnostic_start = len(sdk.diagnostics)
    folder.mkdir(parents=True, exist_ok=True)
    direct_mc = '-goptimize' in u['flags']
    models, labels, relocs = {}, {}, []
    direct_piece_syms = {}
    if direct_mc:
        if u['data'] or u.get('bss') or u.get('patch'):
            raise ValueError('-goptimize direct machinecode unit does not support @data/@bss/@patch: '+n)
        obj = folder/('c_'+n+'.obj')
        raw = obj
        compile_shc(sdk, u, obj, folder/'compiler.log')
        import sysrof
        parsed = sysrof.parse(obj.read_bytes())
        p_sec = sysrof.sections(parsed).get('P')
        if p_sec is None or p_sec.size != u['end'] - u['start']:
            raise ValueError('direct machinecode P section extent mismatch %s (%s != %d)' % (
                n, None if p_sec is None else p_sec.size, u['end'] - u['start']))
        pieces = [('P', u['start'], u['end'], obj, obj)]
        p_exp = sysrof.exports(parsed)
        for sym, (sec_name, off) in p_exp.items():
            if sec_name == 'P':
                labels[sym] = u['start'] + off
        piece_exports = set(p_exp.keys())
        piece_imports = set(sysrof.reference_names(parsed)) - piece_exports
        direct_piece_syms['P'] = (piece_exports, piece_imports)
    else:
        raw, filled = folder/'compiler.s', folder/('c_'+n+'_f.s')
        compile_shc(sdk, u, raw, folder/'compiler.log')
        fill = [sys.executable, ROOT/'tools/1-2-baseline/fill.py', raw, filled,
                '%08X'%u['start'], '%08X'%u['end']]
        pieces = [('P', u['start'], u['end'], filled, folder/('c_'+n+'.obj'))]
        if u['data']:
            ds, de = u['data']
            fill += [folder/('c_'+n+'_data.s'), '%08X'%ds, '%08X'%de, n]
            pieces.append(('C', ds, de, folder/('c_'+n+'_data.s'), folder/('c_'+n+'_data.obj')))
        fill += ['--fill='+u['fill'], '--pool-align='+u['poolalign']]
        if u.get('bss'):
            fill += ['--bss=%08X-%08X' % tuple(u['bss'])]
        if u.get('patch'):
            fill += ['--patch=' + (str(local_path(u['patch_file']['path'])) if u.get('patch_file')
                                   else str(srcpaths.patch_path(u['patch'], local_path(u['source']['path']), ROOT)))]
        r = command(fill)
        (folder/'fill.log').write_text(r.stdout+r.stderr)
        if r.returncode:
            raise ValueError('fill failed: '+r.stdout+r.stderr)
        for sec, lo, hi, src, obj in pieces:
            model = asm_model(src.read_text(), n, lo)
            if model['size'] != hi-lo:
                raise ValueError('section model extent mismatch '+n)
            models[sec] = model
            labels.update(model['labels'])
            relocs.extend(dict(rec, section=sec) for rec in model['relocations'])
            sdk.run('asmsh', [win(src), '-object='+win(obj), *ASM_FLAGS], folder/(sec+'.asm.log'), outputs=(obj,))
    exports, all_imports, loads, syms, link_outputs = set(), set(), [], {}, []
    # fill.py intentionally emits BOTH code and @data objects as P sections;
    # build.sh places them at separate positions in its single P link stream.
    # Link the pieces independently here, binding cross-piece exports by their
    # measured assembly labels. Never pretend that fill.py emitted a C section.
    for sec, lo, hi, src, obj in pieces:
        if direct_mc:
            piece_exports, imports = direct_piece_syms[sec]
        else:
            piece_exports = set(re.findall(r'^\s*\.EXPORT\s+([\w.$]+)', src.read_text(), re.M))
            imports = set(re.findall(r'^\s*\.IMPORT\s+([\w.$]+)', src.read_text(), re.M))-piece_exports
        all_imports.update(imports)
        resolved = {**bound, **labels}
        missing = imports-resolved.keys()
        if missing:
            raise ValueError('unbound imports '+repr(sorted(missing)))
        stem = 'unit' if sec == 'P' else 'data'
        elf, mp = folder/(stem+'.elf'), folder/(stem+'.map')
        sub = folder/('link.sub' if sec == 'P' else 'data_link.sub')
        recipe = ['elf', 'start P(%08X)'%lo, 'output '+win(elf), 'print '+win(mp), 'input '+win(obj)]
        recipe += ['define %s(0%08X)'%(x, resolved[x]) for x in sorted(imports)] + ['exit']
        sub.write_text('\n'.join(recipe)+'\n')
        sdk.run('lnk', ['-subcommand='+win(sub)], folder/(stem+'.link.log'), outputs=(elf, mp))
        loads.extend(elf_loads(elf.read_bytes()))
        syms.update(map_symbols(mp.read_text()))
        exports.update(piece_exports)
        link_outputs.extend([elf, mp, sub])
    loads.sort(key=lambda s: s['address'])
    if any(a['address']+a['memory_size'] > b['address'] for a, b in zip(loads, loads[1:])):
        raise ValueError('unit code/data load overlap')
    issues, byte_sections = [], []
    for sec, lo, hi, src, obj in pieces:
        actual = read_loads(loads, lo, hi-lo)
        expected = original[lo-base:hi-base]
        d = first_bytes(expected, actual, unit=n, section=sec, address=lo,
                        symbols=[(a, s) for s, a in bound.items()])
        if d:
            issues.append(d)
        byte_sections.append(dict(section=sec, address=lo, size=hi-lo,
                                  original_sha256=digest(expected), output_sha256=digest(actual)))
    for symbol in sorted(exports):
        expected = bound.get(symbol, labels.get(symbol))
        if syms.get(symbol) != expected:
            issues.append(dict(unit=n, section='symbols', offset=0, nearest_symbol=symbol,
                               expected=expected, actual=syms.get(symbol)))
    # Symbolic data operands are independently checked against original encoded values.
    resolved = {**bound, **labels}
    for rec in relocs:
        if rec['kind'] != 'data':
            continue
        value = expression_value(rec['expression'], resolved)
        origin = next(lo for sec, lo, _, _, _ in pieces if sec == rec['section'])
        at, width = origin+rec['offset'], rec['width']
        expected = original[at-base:at-base+width]
        encoded = (value % (1 << (8*width))).to_bytes(width, 'little')
        if expected != encoded:
            issues.append(dict(**rec, expected=expected.hex(), actual=encoded.hex()))
    exports_map = {x: syms.get(x) for x in sorted(exports)}
    unit_diagnostics = sdk.diagnostics[diagnostic_start:]
    if cache_dir is not None and cache_key is not None and not issues:
        used_bindings = {sym: bound.get(sym) for sym in sorted(all_imports | exports)}
        _store_cached_unit(cache_dir, cache_key, pieces, byte_sections, relocs,
                           exports_map, used_bindings, unit_diagnostics)
    issues.extend(_check_frozen_witness(u, n, relocs, frozen))
    result = dict(gate='unit:'+n, status='FAIL' if issues else 'PASS',
                  first_divergence=issues[0] if issues else None, issues=issues,
                  flags=u['flags'], assembler_flags=ASM_FLAGS, source=u['source'],
                  source_dependencies=source_dependencies,
                  sections=byte_sections, relocations=relocs,
                  outputs=[identity(p) for p in (raw, *[src for _, _, _, src, _ in pieces], *link_outputs)] +
                          [identity(obj) for _, _, _, _, obj in pieces],
                  exports=exports_map)
    if 'compiler' in u:
        result['compiler'] = u['compiler']
    result['assembler_deferred_diagnostics'] = unit_diagnostics
    return result, pieces


def integrated(sdk, work, manifest, replacement, original, base):
    r = command([sys.executable, ROOT/'tools/1-2-baseline/units.py', 'objects.txt'])
    if r.returncode:
        raise ValueError(r.stderr)
    order = r.stdout.splitlines()
    d = first_records(manifest['link_order'], order, 'link-order')
    if d:
        return dict(gate='integrated-sections-symbols-bytes', status='FAIL', first_divergence=d)
    folder = work/'integrated'
    folder.mkdir(exist_ok=True)
    elf, mp, sub, binary = [folder/x for x in ('out.elf', 'out.map', 'link.sub', 'out.bin')]
    source = (ROOT/'build/link.sub').read_text().splitlines()
    # Preserve every directive/define and exact order, replacing only paths and adding map output.
    emitted = []
    seen = []
    inputs = []
    for line in source:
        if line.startswith('output '):
            emitted += ['output '+win(elf), 'print '+win(mp)]
        elif line.startswith('input '):
            key = line[6:]
            seen.append(key)
            path = replacement.get(key, ROOT/key.replace('\\', '/'))
            inputs.append(identity(path))
            emitted.append('input '+win(path))
        else:
            emitted.append(line)
    d = first_records(order, seen, 'link-order')
    if d:
        return dict(gate='integrated-sections-symbols-bytes', status='FAIL', first_divergence=d)
    # The recipe itself must be frozen, independently of its byte result.
    if digest((ROOT/'build/link.sub').read_bytes()) != manifest['recipe']['link_sub']['sha256']:
        return dict(gate='integrated-sections-symbols-bytes', status='FAIL',
                    first_divergence=dict(unit=None, section='link-recipe', offset=0,
                                          expected=manifest['recipe']['link_sub']['sha256'],
                                          actual=digest((ROOT/'build/link.sub').read_bytes()), nearest_symbol=None))
    sub.write_text('\n'.join(emitted)+'\n')
    sdk.run('lnk', ['-subcommand='+win(sub)], folder/'link.log', outputs=(elf, mp))
    sdk.run('elf2bin', ['-s', '%08X'%base, win(elf), win(binary)], folder/'elf2bin.log', outputs=(binary,))
    loads, syms, issues = elf_loads(elf.read_bytes()), map_symbols(mp.read_text()), []
    d = first_records(manifest['sections'], sections(loads), 'load-sections')
    if d:
        issues.append(d)
    bound = bindings()
    for line in (ROOT/'functions.txt').read_text().splitlines():
        p = line.split()
        if p and p[0] in ('F', 'D'):
            n, a = '_'+p[3], int(p[1], 16)
            if syms.get(n) != a:
                issues.append(dict(unit=next((u['name'] for u in manifest['units'] if u['start'] <= a < u['end']), None),
                                   section='symbols', offset=a-base, nearest_symbol=n,
                                   expected=a, actual=syms.get(n)))
    linked = read_loads(loads, base, len(original))
    d = first_bytes(original, linked, unit=None, section='P', address=base,
                    symbols=[(a, n) for n, a in bound.items()])
    if d:
        d['unit'] = next((u['name'] for u in manifest['units'] if u['start'] <= d['address'] < u['end']), 'retained-asm')
        issues.append(d)
    return dict(gate='integrated-sections-symbols-bytes', status='FAIL' if issues else 'PASS',
                first_divergence=issues[0] if issues else None, issues=issues,
                symbol_count=len(syms), expected_symbol_count=len([x for x in (ROOT/'functions.txt').read_text().splitlines() if x.startswith(('F ', 'D '))]),
                sections=sections(loads), inputs=inputs,
                outputs=[identity(p) for p in (elf, mp, sub, binary)],
                executable=executable(original, binary, base, bound))


def executable(original, path, base, bound):
    d = first_bytes(original, Path(path).read_bytes(), unit=None, section='executable',
                    address=base, symbols=[(a, n) for n, a in bound.items()])
    return dict(gate='executable-byte-identity', status='FAIL' if d else 'PASS',
                first_divergence=d, expected_sha256=digest(original), actual=identity(path))


def packaging(gdi, expected=None):
    """Hash all tracks, including audio; read 1ST_READ through the existing ISO reader."""
    import shlex
    sys.path.insert(0, str(ROOT/'tools'))
    from gdi_read import Disc
    gdi = Path(gdi).resolve()
    if not gdi.is_file():
        return dict(gate='whole-image-packaging-identity', status='NOT AVAILABLE',
                    gdi=recorded_path(gdi), missing=[gdi.name])
    paths = [gdi]
    lines = gdi.read_text().splitlines()
    if int(lines[0]) != len(lines)-1:
        raise ValueError('GDI track count mismatch')
    for line in lines[1:]:
        p = shlex.split(line)
        if len(p) != 6 or int(p[5]) != 0:
            raise ValueError('unsupported GDI record/track offset')
        paths.append(gdi.parent/p[4])
    missing = [p.name for p in paths if not p.is_file()]
    if missing:
        return dict(gate='whole-image-packaging-identity', status='NOT AVAILABLE', gdi=recorded_path(gdi), missing=missing)
    files = [identity(p) for p in paths]
    disc = Disc(str(gdi))
    try:
        hits = [(a, z, n) for a, z, n in disc.files() if n.rsplit('/', 1)[-1].upper() == '1ST_READ.BIN']
        if len(hits) != 1:
            raise ValueError('ambiguous/missing disc executable')
        a, z, name = hits[0]
        data = disc.read(a, z)
    finally:
        for track in disc.tracks:
            track['fh'].close()
    exe = (ROOT/'orig/1ST_READ.BIN').read_bytes()
    d = first_bytes(exe, data, unit=None, section='disc:'+name, address=0)
    if expected:
        canonical = lambda rows: [dict(name=Path(x['path']).name, size=x['size'], sha256=x['sha256']) for x in rows]
        d = first_records(canonical(expected['files']), canonical(files), 'disc-tracks') or d
    return dict(gate='whole-image-packaging-identity', status='FAIL' if d else 'PASS',
                gdi=recorded_path(gdi), first_divergence=d, files=files, disc_executable=dict(lba=a, size=z, path=name, sha256=digest(data)),
                qualification='Package component identity only; no repackaging or runtime result. Audio tracks included.')


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--baseline', type=Path, default=ROOT/'docs/matching/baseline.json')
    p.add_argument('--work', type=Path, required=True)
    p.add_argument('--unit', action='append')
    p.add_argument('--freeze', action='store_true', help='freeze original-byte-verified relocation expression witnesses')
    p.add_argument('--gdi', action='append', default=[])
    default_jobs = max(1, int(os.environ.get('DC_GATE_JOBS', min(22, os.cpu_count() or 4))))
    p.add_argument('--jobs', type=int, default=default_jobs, help='parallel unit compile workers (default DC_GATE_JOBS or min(22, cpus))')
    p.add_argument('--no-cache', action='store_true', help='disable content-addressed per-unit compilation cache')
    a = p.parse_args()
    os.chdir(ROOT)
    a.work = a.work.resolve()
    # All compiler scratch is required to stay in the task-authorized scratch tree.
    if not any(a.work.is_relative_to(ROOT/'state'/owner) for owner in ('w3', 'w6')):
        p.error('--work must be under state/w3/ or state/w6/')
    a.work.mkdir(parents=True, exist_ok=True)
    manifest = json.loads(a.baseline.read_text())
    sdk, gates, frozen = SDK(a.work), [], {}
    toolchain = sdk.evidence()
    current = units()
    chosen = [u for u in current if not a.unit or u['name'] in a.unit]
    if a.unit and set(a.unit)-{u['name'] for u in chosen}:
        p.error('unknown unit')
    replacement = {}
    original, base = (ROOT/'orig/1ST_READ.BIN').read_bytes(), int((ROOT/'BASE').read_text(), 16)
    try:
        if identity(ROOT/'orig/1ST_READ.BIN')['sha256'] != manifest['artifact']['sha256']:
            raise ValueError('original artifact hash differs from frozen baseline')
        # A changed compiler is never silently accepted as the frozen toolchain.
        if toolchain != manifest['toolchain']:
            raise ValueError('compiler/toolchain/flags differ from frozen baseline')
        for item in manifest['inputs']:
            # Marker files and original layout/recipe are evidence inputs. C may
            # change to seek a match; these fixed inputs may not silently drift.
            frozen_path = tree_input_path(item, ROOT)
            if identity(frozen_path)['sha256'] != item['sha256']:
                raise ValueError('frozen inventory/recipe input changed: '+item['path'])
        work_items = []
        for u in chosen:
            old = manifest.get('unit_witnesses', {}).get(u['name'])
            if old is None and not a.freeze:
                raise ValueError('missing frozen unit witness '+u['name'])
            work_items.append((u, old))
        shared_bound = bindings()
        if str(ROOT/'tools') not in sys.path:
            sys.path.insert(0, str(ROOT/'tools'))
        import renames as _renames  # noqa: F401 - warm import before worker threads
        jobs = max(1, int(a.jobs or 1))
        use_cache = (not a.no_cache) and (os.environ.get('DC_GATE_CACHE', '1') != '0')
        cache_dir = (ROOT / 'state/w3/gate_cache') if use_cache else None
        tc_hash = gate_toolchain_hash(toolchain) if use_cache else None
        def _run_unit(item):
            u_item, old_item = item
            unit_sdk = sdk.for_work(a.work/u_item['name'])
            return compile_unit(unit_sdk, u_item, a.work, original, base, old_item,
                                bound=shared_bound, cache_dir=cache_dir, toolchain_hash=tc_hash)
        if jobs == 1 or len(work_items) <= 1:
            compiled = [_run_unit(item) for item in work_items]
        else:
            with ThreadPoolExecutor(max_workers=min(jobs, len(work_items))) as pool:
                compiled = list(pool.map(_run_unit, work_items))
        for (u, _), (result, pieces) in zip(work_items, compiled):
            gates.append(result)
            write_report(a.work/u['name']/'result', dict(result, toolchain=toolchain))
            if result['status'] == 'PASS':
                frozen[u['name']] = {k: u[k] for k in ('flags', 'fill', 'poolalign', 'data', 'start', 'end')}
                if 'compiler' in u:
                    frozen[u['name']]['compiler'] = u['compiler']
                frozen[u['name']].update(relocations=result['relocations'],
                                        sections=result['sections'], exports=result['exports'])
            for sec, lo, hi, src, obj in pieces:
                key = 'build\\obj\\c_'+u['name']+('_data' if sec == 'C' else '')+'.obj'
                replacement[key] = obj
            print('%s %s' % (result['status'], u['name']), flush=True)
        if not a.unit:
            integrated_gate = integrated(sdk, a.work, manifest, replacement, original, base)
            gates.append(integrated_gate)
            if 'executable' in integrated_gate:
                gates.append(integrated_gate['executable'])
            gates.append(executable(original, ROOT/'build/out.bin', base, bindings()))
        packages = a.gdi or [str(ROOT/'orig/soulcalibur.gdi')] * bool(manifest.get('packages'))
        for gdi in packages:
            old = next((x for x in manifest.get('packages', []) if x.get('files') and x['files'][0]['sha256'] == identity(gdi)['sha256']), None)
            gates.append(packaging(gdi, old))
        if not packages:
            gates.append(dict(gate='whole-image-packaging-identity', status='NOT AVAILABLE',
                              reason='No GDI/track inputs supplied or frozen.'))
    except (OSError, ValueError, subprocess.TimeoutExpired) as e:
        gates.append(dict(gate='gate-execution', status='FAIL', error=str(e)))
    status = 'FAIL' if any(g['status'] == 'FAIL' for g in gates) else 'PASS'
    report = dict(status=status, toolchain=toolchain, baseline=identity(a.baseline), gates=gates,
                  loaded_tooling=LOADED_TOOLING, original=identity(ROOT/'orig/1ST_READ.BIN'),
                  recipe_inputs=manifest['inputs'],
                  limitation='Original executable has no relocation metadata. Frozen expression witnesses plus original linked bytes prove the encoded result, not historical object relocation-table identity.')
    write_report(a.work/'gates', report)
    if a.freeze and status == 'PASS':
        manifest.setdefault('unit_witnesses', {}).update(frozen)
        manifest['gate_evidence'] = identity(a.work/'gates.json')
        a.baseline.write_text(json.dumps(manifest, separators=(',', ':'))+'\n')
    print('matching gates:', status)
    return status == 'FAIL'


if __name__ == '__main__':
    sys.exit(main())
