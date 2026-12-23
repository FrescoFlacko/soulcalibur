#!/usr/bin/env python3
"""Compile a candidate with the unit recipe and diagnose its first byte divergence.

This is a source-form experiment, never a Matching gate or witness promotion.
No game inputs or accepted spans are changed.
"""
import os
import argparse
from bisect import bisect_left
from contextlib import ExitStack
from functools import partial
from io import StringIO
import json
from pathlib import Path
import re
import shutil
import subprocess
import sys
from threading import Lock
from types import FunctionType, SimpleNamespace

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import relocation_claim  # noqa: E402  the relocation claim, worded once
import link
from matching import gates
import srcpaths
from matching.cost import split_cost, cost_text, POOL_ONLY
from matching.core import (ASM_FLAGS, FLAGS, asm_model, digest, elf_loads, identity, local_path,
                           map_symbols, read_loads)
from matching.registry import dependencies, source_issues
from shdis import decode, reachable

ROOT = gates.ROOT
CATALOGUE = os.environ.get('DC_MATCHING_CATALOGUE', os.path.join(os.environ.get('DC_WORK', os.path.expanduser('~/dc-work')), 'matching-techniques.md'))
IDIOMS = {
    'register_choice': ['§2: separate pointer updates can change the copy temporary.',
                        '§8: register hints/source spelling are bounded hypotheses, not fixed-register directives.'],
    'pool_order_displacement': ['§4: establish source-file closure and shared pool ownership; earlier code changes can move pools.'],
    'prologue_stack': ['Try block-scoped temporaries and evidenced if/else order; inspect lifetime/spills before tuning registers.'],
    'delay_slot': ['§1–2: explicit decrement-and-break and separate pointer updates can select DT and delayed increments.',
                   '§6: a copy at loop exit can keep a float copy before RTS.'],
    'extent_length': ['§3: typed fields can select displacement loads but do not guarantee return scheduling.',
                      '§4: check source-unit closure. Report overflow; do not enlarge the accepted unit.'],
    'branch_switch_layout': ['§1: explicit decrement-and-break can select DT.',
                            '§4: same-file closure can change indirect external calls to local branches; establish ownership first.'],
    'extension': ['§7: correctly positioned one-bit fields can remove byte zero-extension; verify bit position and the whole output.'],
    'float_copy': ['§5: float declaration order can change FMAC allocation.',
                   '§6: assign the loop result at loop exit to preserve a copy before RTS.'],
    'unclassified': ['Inspect the complete aligned diff; no catalogue cause is established by this symptom.'],
}


def delayed(word):
    op = decode(word, 0)[0].split()[0]
    return op in ('rts', 'rte', 'bra', 'bsr', 'braf', 'bsrf', 'jmp', 'jsr', 'bt/s', 'bf/s')


def listing(blob, origin, names=None, reader=None, data_offsets=(), entries=None, guard=None):
    """One row per aligned word; pool words are data, never register evidence.

    Pool discovery follows reachable instructions from known function entries.
    Compiler directive offsets additionally identify tables/padding in candidates.
    References outside the available image are explicit, never zero-filled.
    """
    names = names or {}
    pools, code = {}, set()
    for entry in [origin] if entries is None else entries:
        if origin <= entry < origin+(len(blob)//2)*2:
            code.update(reachable(blob, origin, entry, origin+(len(blob)//2)*2))
    decoded = {} if guard else None
    for pc in code:
        if pc+2 > origin+len(blob):
            continue
        text, pool, size, target = decode(int.from_bytes(blob[pc-origin:pc-origin+2], 'little'), pc)
        if guard:
            decoded[pc] = text, pool, size, target
        if pool is not None:
            for offset in range(size):
                pools[pool+offset] = pool
    if guard:
        guard(blob, origin, entries, decoded)
    data_offsets = set(data_offsets)
    def read(at, size):
        if reader:
            return reader(at, size)
        if origin <= at and at+size <= origin+len(blob):
            return blob[at-origin:at-origin+size]
        raise ValueError('outside candidate image')
    rows = []
    for off in range(0, len(blob), 2):
        pc, raw = origin+off, blob[off:off+2]
        word = int.from_bytes(raw, 'little')
        is_data = off in data_offsets or pc in pools
        text, pool, size, target = decode(word, pc) if len(raw) == 2 else ('.byte', None, 0, None)
        if is_data:
            text, pool, size, target = '.word 0x%04x'%word, None, 0, None
        row = dict(offset=off, address=pc, bytes=raw.hex(), word=word, text=text,
                   kind='data' if is_data or pc not in code else 'instruction', pool_data=pc in pools,
                   padding=pc not in code and not is_data)
        if pool is not None:
            info = dict(address=pool, width=size)
            try:
                value = int.from_bytes(read(pool, size), 'little')
                info.update(value=value, symbol=names.get(value))
                row['text'] += ' ; pool[0x%08x] = 0x%0*x%s' % (
                    pool, size*2, value, ' '+names[value] if value in names else '')
            except (ValueError, IndexError):
                info['unresolved'] = True
                row['text'] += ' ; pool[0x%08x] UNRESOLVED'%pool
            row['pool'] = info
        if target is not None:
            row['target'] = target
            row['text'] += ' ; target 0x%08x%s'%(target, ' '+names[target] if target in names else '')
        rows.append(row)
    return rows


def classify(left, right, index):
    a = left[index] if index < len(left) else None
    b = right[index] if index < len(right) else None
    if a is None or b is None or len(a['bytes']) != len(b['bytes']):
        return 'extent_length'
    if a['kind'] == 'data' or b['kind'] == 'data':
        return 'pool_order_displacement' if a.get('pool_data') or b.get('pool_data') else 'unclassified'
    ta, tb = (r['text'].split(' ;')[0] for r in (a, b))
    if ta.startswith('.word') or tb.startswith('.word'):
        return 'unclassified'
    if index and any(index-1 < len(rows) and rows[index-1]['kind'] == 'instruction'
                     and delayed(rows[index-1]['word']) for rows in (left, right)):
        return 'delay_slot'
    if any(re.search(r'\br15\b|\b(?:sts|lds)\.l\s+.*\bpr\b', t) for t in (ta, tb)):
        return 'prologue_stack'
    if any(t.startswith(('extu.', 'exts.')) for t in (ta, tb)):
        return 'extension'
    if any(re.fullmatch(r'fmov fr\d+,fr\d+', t) for t in (ta, tb)):
        return 'float_copy'
    if a.get('pool') and b.get('pool'):
        # Different PC-load registers are register choice, even with different displacements.
        if ta.rsplit(',', 1)[-1] != tb.rsplit(',', 1)[-1]:
            return 'register_choice'
        return 'pool_order_displacement'
    branch = r'^(?:b(?:ra|sr|raf|srf|t|f)(?:/s)?|jmp|jsr)\b'
    if any(re.match(branch, t) for t in (ta, tb)):
        return 'branch_switch_layout'
    norm = lambda t: re.sub(r'\b(?:r|fr|dr)\d+\b', 'REG', t)
    if ta != tb and norm(ta) == norm(tb):
        return 'register_choice'
    return 'unclassified'


def compare(original, candidate, origin, **kwargs):
    left = listing(original, origin, kwargs.get('names'), kwargs.get('original_reader'),
                   kwargs.get('original_data', ()), kwargs.get('original_entries'))
    right = listing(candidate, origin, kwargs.get('names'), kwargs.get('candidate_reader'),
                    kwargs.get('candidate_data', ()), kwargs.get('candidate_entries'), kwargs.get('candidate_guard'))
    first = next((i for i, (a, b) in enumerate(zip(original, candidate)) if a != b),
                 min(len(original), len(candidate))) if original != candidate else None
    divergence = None
    if first is not None:
        index = first//2
        category = classify(left, right, index)
        divergence = dict(byte_offset=first, aligned_offset=index*2, address=origin+index*2,
                          category=category, suggestions=IDIOMS[category],
                          original=left[index] if index < len(left) else None,
                          candidate=right[index] if index < len(right) else None)
    return dict(status='IDENTICAL' if first is None else 'DIFFERS',
                original_size=len(original), candidate_size=len(candidate),
                extent_delta=len(candidate)-len(original), first_divergence=divergence,
                original=left, candidate=right)


def inventory():
    for line in (ROOT/'functions.txt').read_text().splitlines():
        if line.startswith(('F ', 'D ')):
            kind, address, _, name, *_ = line.split()
            yield kind, int(address, 16), name


def candidate_unit(name, candidate, *, session=None):
    """Parse with the build's exact recipe and preserve established units."""
    from units import compiler_identity, unit_bss, unit_header, unit_patch
    first_line = candidate.read_text().partition('\n')[0]
    current = (session.units.get(name) if session else
               next((u for u in gates.units() if u['name'] == name), None))
    # An @patch file sits next to the established unit's source (any folder under src/), or in src/.
    known = (current or {}).get('source', {}).get('path')
    home = local_path(known) if known else (srcpaths.source(name, ROOT) or candidate)
    match = unit_header(first_line, ROOT, home)
    bss = unit_bss(first_line)
    patch = unit_patch(first_line, ROOT, home)
    if match:
        start, end, data, fill, align, tag, opts = match
        recipe = dict(name=name, start=start, end=end, data=data, bss=bss, patch=patch, fill=fill,
                      poolalign=align, flags=FLAGS+opts, options=opts)
        if tag:
            recipe['compiler'] = compiler_identity(tag)
        keys = ('start', 'end', 'data', 'bss', 'patch', 'fill', 'poolalign', 'flags', 'compiler')
        if current and any(recipe.get(k) != current.get(k) for k in keys):
            raise ValueError('candidate metadata changes the established unit recipe')
    elif current:
        recipe = current.copy()
    else:
        raise ValueError('unknown unit: candidate needs a first-line @unit recipe')
    if not re.fullmatch(r'[A-Za-z_][\w]*', name):
        raise ValueError('unit name must be a C identifier')
    boundaries = session.boundaries if session else {addr for _, addr, _ in inventory()}
    for lo, hi in [(recipe['start'], recipe['end'])]+([recipe['data']] if recipe['data'] else []):
        if lo >= hi or lo % 2 or hi % 2 or lo not in boundaries or hi not in boundaries:
            raise ValueError('unit span must use existing aligned inventory boundaries')
    align = recipe['poolalign']
    if align != '-' and (int(align) < 2 or int(align) & (int(align)-1)):
        raise ValueError('pool alignment must be a power of two >= 2')
    if any(x.startswith(('-object', '-include', '-code')) for x in recipe['options']):
        raise ValueError('unit options override compiler paths/mode')
    recipe['source'] = identity(candidate)
    return recipe


def directive_data(text, origin):
    """Use the same filled-assembly size model to mark directive bytes as data."""
    offset, offsets = 0, set()
    for line in text.splitlines():
        stripped = re.sub(r'^[\w.$]+:', '', line.split(';', 1)[0].strip()).strip()
        if not stripped:
            continue
        model = asm_model(stripped, 'diagnostic', origin+offset)
        if stripped.upper().startswith(('.DATA', '.SDATA')):
            offsets.update(range(offset, offset+model['size']))
        offset += model['size']
    return offsets


def data_bindings(imports, bound, lo, hi):
    """Infer only canonical data_<8 hex> imports inside the executable image.
    Never override a conflicting tracked binding or a candidate's own label.
    """
    extra = {}
    for name in imports:
        m = re.fullmatch(r'_data_([0-9a-fA-F]{8})', name)
        if not m:
            continue
        addr = int(m[1], 16)
        if name in bound:
            if bound[name] != addr:
                raise ValueError('conflicting data binding: '+name)
            continue                   # tracked RAM symbols remain valid too
        if not lo <= addr < hi:
            raise ValueError('data symbol outside image: '+name)
        extra[name] = addr
    return extra


def fill_inprocess(args):
    """Run the build's fill.py entry point without changing sys.argv, cwd or stderr."""
    import fill

    output = StringIO()
    # fill.main reads argv and prints a note for short @data. Its helpers only
    # use sys.exit, which we catch here. Give this call its own globals instead
    # of patching any shared module attributes during concurrent evaluations.
    with ExitStack() as files:
        cli = FunctionType(fill.main.__code__, dict(vars(fill),
                           open=lambda *a, **kw: files.enter_context(open(*a, **kw)),
                           sys=SimpleNamespace(argv=list(map(str, args)), stderr=output, exit=sys.exit),
                           export_markers=partial(fill.export_markers, inventory=ROOT/'functions.txt')))
        try:
            cli()
        except SystemExit as exc:
            return subprocess.CompletedProcess(args, 1, '', output.getvalue()+str(exc)+'\n')
    return subprocess.CompletedProcess(args, 0, '', output.getvalue())


def compile_candidate(sdk, unit, work, *, session=None):
    """Exact flags/fill, independent link. Overflow is retained for diagnosis only.

    An overflow retry gives fill.py enough *scratch output extent* to encode the
    rejected candidate. It changes no accepted recipe, layout or expected bytes,
    does not shrink/truncate C, and can never produce an acceptance witness.
    """
    if '-goptimize' in unit['flags']:
        obj, elf, mp, sub = [work/('P'+ext) for ext in ('.obj', '.elf', '.map', '.sub')]
        gates.compile_shc(sdk, unit, obj, work/'compiler.log')
        import sysrof
        parsed = sysrof.parse(obj.read_bytes())
        p_sec = sysrof.sections(parsed).get('P')
        p_len = 0 if p_sec is None else p_sec.size
        lo, hi = unit['start'], unit['end']
        overflows = ([dict(section='P', over_by=p_len - (hi - lo), candidate_extent=p_len)]
                     if p_len > hi - lo else [])
        exports = set(sysrof.exports(parsed).keys())
        imports = set(sysrof.reference_names(parsed)) - exports
        bindings = dict(session.bindings if session else gates.bindings())
        image_base = session.base if session else int((ROOT/'BASE').read_text(), 16)
        image_end = session.image_end if session else image_base+(ROOT/'orig/1ST_READ.BIN').stat().st_size
        bindings.update(data_bindings(imports, bindings, image_base, image_end))
        if imports - bindings.keys():
            raise ValueError('unbound imports: ' + repr(sorted(imports - bindings.keys())))
        sub.write_text('\n'.join(['elf', 'start P(%08X)'%lo, 'output '+gates.win(elf),
            'print '+gates.win(mp), 'input '+gates.win(obj),
            *['define %s(0%08X)'%(n, bindings[n]) for n in sorted(imports)], 'exit'])+'\n')
        sdk.run('lnk', ['-subcommand='+gates.win(sub)], work/'P_link.log', outputs=(elf, mp))
        return [('P', lo, hi, None)], elf_loads(elf.read_bytes()), map_symbols(mp.read_text()), overflows
    raw = work/'compiler.s'
    gates.compile_shc(sdk, unit, raw, work/'compiler.log')
    pieces = [('P', unit['start'], unit['end'], work/'code.s')]
    if unit['data']:
        pieces.append(('C', *unit['data'], work/'data.s'))
    limits = {sec: hi for sec, lo, hi, path in pieces}
    overflows = []
    for attempt in range(3):
        args = [sys.executable, ROOT/'tools/1-2-baseline/fill.py', raw, work/'code.s',
                '%08X'%unit['start'], '%08X'%limits['P']]
        if unit['data']:
            args += [work/'data.s', '%08X'%unit['data'][0], '%08X'%limits['C'], unit['name']]
        args += ['--fill='+unit['fill'], '--pool-align='+unit['poolalign']]
        if unit.get('bss'):
            args += ['--bss=%08X-%08X' % tuple(unit['bss'])]
        if unit.get('patch'):
            args += ['--patch=' + (str(local_path(unit['patch_file']['path'])) if unit.get('patch_file') else
                                   str(srcpaths.patch_path(unit['patch'], unit.get('source', {}).get('path'), ROOT)))]
        result = fill_inprocess(args[1:]) if session else gates.command(args)
        log = result.stdout+result.stderr
        (work/('fill%d.log'%attempt)).write_text(log)
        if not result.returncode:
            break
        match = re.search(r'unit (code|constant data) is (\d+) bytes, (\d+) over its end', log)
        if not match:
            raise ValueError('fill failed: '+log)
        sec = 'P' if match[1] == 'code' else 'C'
        delta = int(match[3])
        limits[sec] += delta
        overflows.append(dict(section=sec, over_by=delta, candidate_extent=int(match[2])))
    else:
        raise ValueError('could not encode diagnostic candidate extent')
    models = {sec: asm_model(src.read_text(), unit['name'], lo) for sec, lo, hi, src in pieces}
    labels = {n: a for model in models.values() for n, a in model['labels'].items()}
    bindings = {**(session.bindings if session else gates.bindings()), **labels}
    loads, symbols = [], {}
    # Canonical image-data names are temporary linker bindings during a try.
    # Acceptance still needs real symbols.txt entries and frozen gate witnesses.
    image_base = session.base if session else int((ROOT/'BASE').read_text(), 16)
    image_end = session.image_end if session else image_base+(ROOT/'orig/1ST_READ.BIN').stat().st_size
    for sec, lo, hi, src in pieces:
        obj, elf, mp, sub = [work/(sec+ext) for ext in ('.obj', '.elf', '.map', '.sub')]
        sdk.run('asmsh', [gates.win(src), '-object='+gates.win(obj), *ASM_FLAGS], work/(sec+'_asm.log'),
                outputs=(obj,))
        text = src.read_text()
        exports = set(re.findall(r'^\s*\.EXPORT\s+([\w.$]+)', text, re.M))
        imports = set(re.findall(r'^\s*\.IMPORT\s+([\w.$]+)', text, re.M))-exports
        bindings.update(data_bindings(imports, bindings, image_base, image_end))
        if imports-bindings.keys():
            raise ValueError('unbound imports: '+repr(sorted(imports-bindings.keys())))
        sub.write_text('\n'.join(['elf', 'start P(%08X)'%lo, 'output '+gates.win(elf),
            'print '+gates.win(mp), 'input '+gates.win(obj),
            *['define %s(0%08X)'%(n, bindings[n]) for n in sorted(imports)], 'exit'])+'\n')
        sdk.run('lnk', ['-subcommand='+gates.win(sub)], work/(sec+'_link.log'), outputs=(elf, mp))
        loads.extend(elf_loads(elf.read_bytes()))
        symbols.update(map_symbols(mp.read_text()))
    return pieces, loads, symbols, overflows


def render(report):
    lines = ['# Matching candidate divergence diagnosis', '', 'Status: **%s**'%report['status'], '',
             'Symptom classification only; suggestions are hypotheses. No Matching acceptance or runtime claim.', '']
    lines += ['Cost: '+cost_text(report), '']
    if report.get('body_cost') == 0 and report.get('pool_cost'):
        lines += [POOL_ONLY, '']
    if report.get('error'):
        lines += [report['error'], '']
    for section in report.get('sections', []):
        lines += ['## '+section['section'], '', '```json',
                  json.dumps({k: v for k, v in section.items() if k not in ('original', 'candidate')}, indent=2),
                  '```', '', '```text', ' offset   original bytes / disassembly                         | candidate bytes / disassembly']
        a, b = section['original'], section['candidate']
        for i in range(max(len(a), len(b))):
            left, right = a[i] if i < len(a) else None, b[i] if i < len(b) else None
            fmt = lambda r: '%08x %s %-45s'%(r['address'], r['bytes'], r['text']) if r else '<EOF>'
            mark = ' ' if left and right and left['bytes'] == right['bytes'] else '!'
            lines.append('%s +%04x  %s | %s'%(mark, i*2, fmt(left), fmt(right)))
        lines += ['```', '']
    lines += [relocation_claim.SENTENCE, '']
    return '\n'.join(lines)


def tooling_identities():
    return [identity(Path(__file__)), identity(ROOT/'tools/shdis.py'), *gates.LOADED_TOOLING]


class FastDiagSession:
    """Read-only repository snapshot for candidate evaluations in one search run."""

    def __init__(self, *, env=None):
        image_path = ROOT/'orig/1ST_READ.BIN'
        self.image = image_path.read_bytes()
        self.base = int((ROOT/'BASE').read_text(), 16)
        self.image_end = self.base + len(self.image)
        self.bindings = gates.bindings()
        self.names = {addr: name for name, addr in self.bindings.items()}
        rows = sorted(inventory(), key=lambda row: row[1])
        self.boundaries = frozenset(addr for _, addr, _ in rows)
        self.entries_by_range = tuple(addr for kind, addr, _ in rows if kind == 'F')
        self.function_symbols = frozenset('_'+name for kind, _, name in rows if kind == 'F')
        self.data_entries = tuple(addr for kind, addr, _ in rows if kind == 'D')
        self.units = {u['name']: u for u in gates.units()}
        self.original_image_identity = dict(path=str(image_path), size=len(self.image), sha256=digest(self.image))
        self.tooling_identities = tooling_identities()
        self.catalogue_identity = identity(CATALOGUE) if Path(CATALOGUE).is_file() else None
        self.sdk = make_sdk(ROOT/'state/w3', env)
        self.env = env
        self._toolchain = None
        self._evidence_lock = Lock()

    def toolchain(self, sdk):
        with self._evidence_lock:
            if self._toolchain is None:
                self._toolchain = sdk.evidence()
            return self._toolchain


def make_sdk(work, env=None):
    sdk = gates.SDK(work)
    if env is not None:
        sdk.env = dict(env, **{k: sdk.env[k] for k in ('SHC_LIB', 'SHC_INC', 'SHC_TMP')})
    return sdk


def fresh_work(work):
    work = Path(work).resolve()
    if not work.is_relative_to(ROOT/'state/w3'):
        raise ValueError('--work must be under state/w3/')
    if '-' in gates.win(work/'compiler.s'):
        raise ValueError('SHC -object paths must contain no hyphens')
    if work.exists():
        raise ValueError('use a fresh --work directory to avoid stale output')
    work.mkdir(parents=True)
    return work


def report_for(unit):
    return dict(status='ERROR', unit=unit, sections=[], catalogue=CATALOGUE,
                qualification='First-divergence symptoms, not root-cause proof or Matching gate evidence.')


def audited_recipe(unit, candidate, report, session):
    recipe = candidate_unit(unit, candidate, session=session)
    deps = dependencies(ROOT, recipe)
    for path in [candidate, *[ROOT/d['path'] for d in deps]]:
        issues = source_issues(path.read_text())
        if issues:
            raise ValueError('source audit failed: '+', '.join(issues))
    report.update(recipe=recipe, source_dependencies=deps)
    report['original_image'] = session.original_image_identity if session else identity(ROOT/'orig/1ST_READ.BIN')
    report['tooling'] = session.tooling_identities if session else tooling_identities()
    catalogue = session.catalogue_identity if session else (identity(CATALOGUE) if Path(CATALOGUE).is_file() else None)
    if catalogue:
        report['catalogue_identity'] = catalogue
    return recipe


_TAIL_EPILOGUE = re.compile(
    r'(?:nop|mov(?:\.l)? (?:r\d+|@r15\+),(r\d+)|add #-?\d+,(r\d+)'
    r'|fmov\.s @r15\+,fr\d+|lds\.l @r15\+,pr)')


def direct_guard(blob, origin, entries, decoded, *, direct_size):
    """Prove that reachable code does not need assembly directive offsets."""
    end = origin + direct_size
    # A branch into the epilogue can bypass the load proving a JMP target.
    starts = set(entries or (origin,))
    starts.update(target for text, _, _, target in decoded.values()
                  if target is not None and text.startswith(('bt', 'bf', 'bra', 'bsr')))

    def tail_jump(pc, reg):
        if reg == 'r15':
            return False
        while pc not in starts:
            pc -= 2
            prev = decoded.get(pc)
            if prev is None:
                return False
            text, pool, size, _ = prev
            if pool is not None and size == 4 and text.endswith(','+reg):
                if not origin <= pool <= end-4:
                    return False
                target = int.from_bytes(blob[pool-origin:pool-origin+4], 'little')
                return not origin <= (target & ~1) < origin+len(blob) or target in starts
            epilogue = _TAIL_EPILOGUE.fullmatch(text)
            if not epilogue or reg in epilogue.groups():
                return False
        return False

    for pc, (text, _, _, target) in decoded.items():
        if (pc >= end or text.startswith(('braf ', '.word'))
                or (text.startswith('jmp @') and not tail_jump(pc, text[5:]))
                or (text.startswith('mova ') and
                    (not origin <= target <= end-4 or target in decoded or target+2 in decoded))):
            raise ValueError('direct candidate data/code layout is ambiguous')
    # MOVA supplies an address, not a load width. Leave its unreachable data
    # out of the body without guessing a float/double/aggregate pool extent.


def compare_sections(report, pieces, loads, symbols, overflows, *, session, direct_size=None):
    """Compare both compiler routes using the same entry points, readers and scoring."""
    if session:
        image, base, names = session.image, session.base, session.names
        addresses = session.entries_by_range
        function_symbols = session.function_symbols
    else:
        image = (ROOT/'orig/1ST_READ.BIN').read_bytes()
        base = int((ROOT/'BASE').read_text(), 16)
        names = {a: n for n, a in gates.bindings().items()}
        rows = sorted((addr, '_'+name) for kind, addr, name in inventory() if kind == 'F')
        addresses = tuple(addr for addr, _ in rows)
        function_symbols = {name for _, name in rows}
    def original_read(at, size):
        if not base <= at <= at+size <= base+len(image):
            raise ValueError('outside original image')
        return image[at-base:at-base+size]

    sections = []
    for sec, lo, hi, src in pieces:
        load = next(s for s in loads if s['address'] == lo)
        blob = read_loads([load], lo, load['file_size'])
        entries = addresses[bisect_left(addresses, lo):bisect_left(addresses, hi)] if sec == 'P' else ()
        exported = sorted(address for name, address in symbols.items() if name in function_symbols) if sec == 'P' else ()
        data = directive_data(src.read_text(), lo) if src is not None else ()
        original = original_read(lo, hi-lo)
        comp = compare(original, blob, lo, names=names,
            original_reader=original_read, candidate_reader=lambda at, size: read_loads(loads, at, size),
            original_entries=entries, candidate_entries=exported,
            original_data=range(hi-lo) if sec == 'C' else (), candidate_data=data,
            candidate_guard=partial(direct_guard, direct_size=direct_size)
                            if direct_size is not None and original != blob else None)
        sections.append(dict(section=sec, **comp))
    report.update(sections=sections, overflow=overflows)
    report['status'] = 'DIFFERS' if overflows or any(s['status'] == 'DIFFERS' for s in sections) else 'IDENTICAL'
    report['first_divergence'] = next((dict(section=s['section'], **s['first_divergence'])
                                      for s in report['sections'] if s['first_divergence']), None)


def finish_report(report, work, write_report_files):
    report.update(split_cost(report) if report['sections'] else dict(cost=None, body_cost=None, pool_cost=None))
    if write_report_files:
        (work/'diagnosis.json').write_text(json.dumps(report, indent=2)+'\n')
        (work/'diagnosis.md').write_text(render(report))
    return report


_DIAG_ERRORS = (OSError, ValueError, IndexError, StopIteration, subprocess.SubprocessError)


def canonical(report, recipe, work, *, session=None, env=None, write_report_files=True):
    sdk = session.sdk.for_work(work/'shc_tmp') if session else make_sdk(work, env)
    report['toolchain'] = session.toolchain(sdk) if session else sdk.evidence()
    compare_sections(report, *compile_candidate(sdk, recipe, work, session=session), session=session)
    report['assembler_diagnostics'] = sdk.diagnostics
    if write_report_files:
        report['outputs'] = [identity(p) for p in sorted(work.iterdir()) if p.is_file()]


def diagnose(unit, candidate, work, *, env=None):
    """Authoritative assembly-mode diagnosis, including a fresh audit and workspace."""
    work = fresh_work(work)
    report = report_for(unit)
    try:
        recipe = audited_recipe(unit, Path(candidate).resolve(), report, None)
        canonical(report, recipe, work, env=env)
    except _DIAG_ERRORS as exc:
        report['error'] = str(exc)
        report['status'] = 'ERROR'
    return finish_report(report, work, True)


def diagnose_inprocess(unit, candidate, work, *, session=None, allow_direct=True, write_report_files=True):
    """Score a source variant without starting a new diagnosis process per evaluation.

    A machinecode score is only a search hint. Zero always goes through the
    full canonical entry point before a caller can see it.
    """
    work = fresh_work(work)
    candidate = Path(candidate).resolve()
    report = report_for(unit)
    confirmation = False
    try:
        session = session if session is not None else FastDiagSession()
        recipe = audited_recipe(unit, candidate, report, session)
        direct = work/'direct'
        if allow_direct:
            trial = dict(report, sections=[])
            try:
                lo, hi = recipe['start'], recipe['end']
                eligible, reason = link.can_use_direct_machinecode(recipe, candidate.read_text())
                if not eligible:
                    raise link.LinkError(reason)
                marker = bisect_left(session.data_entries, lo)
                if marker < bisect_left(session.data_entries, hi):
                    raise link.LinkError('unit needs fill.py data export markers')
                # fill.py expands .ALIGN to .DATA.W NOPs, which the object
                # cannot distinguish from deliberately emitted NOPs.
                if '-align16' in recipe['options']:
                    raise link.LinkError('explicit instruction alignment needs directive offsets')
                sdk = session.sdk.for_work(direct)
                result, _ = link.compile_and_link_direct(
                    sdk, recipe, candidate, direct, session.bindings, use_fallback=False,
                    infer_bindings=lambda imports, bound: data_bindings(imports, bound, session.base, session.image_end))
                blob = result.sections['P']
                if marker < bisect_left(session.data_entries, lo+len(blob)):
                    raise link.LinkError('overflow reaches a fill.py data export marker')
                loads = [dict(address=lo, file_size=len(blob), data=blob)]
                overflows = ([dict(section='P', over_by=result.overflow, candidate_extent=len(blob))]
                             if result.overflow else [])
                compare_sections(trial, [('P', lo, hi, None)], loads, result.symbols, overflows,
                                 session=session, direct_size=result.raw_sizes['P'])
                confirmation = trial['status'] == 'IDENTICAL'
                if not confirmation:
                    trial['fast_path'] = True
                    if write_report_files:
                        trial['toolchain'] = session.toolchain(sdk)
                        trial['outputs'] = [identity(p) for p in sorted(direct.iterdir()) if p.is_file()]
            except link.UnboundSymbolError as exc:
                # Image-data imports were already inferred from the object.
                report['error'] = str(exc)
                return finish_report(report, work, write_report_files)
            except Exception as exc:
                # An unsupported/malformed object or direct-only tool failure
                # gets a fresh assembly-mode attempt. Its diagnosis is the verdict.
                if write_report_files:
                    (direct/'fallback.log').parent.mkdir(exist_ok=True)
                    (direct/'fallback.log').write_text(str(exc)+'\n')
            else:
                if not confirmation:
                    return finish_report(trial, work, write_report_files)
        if not confirmation:
            canonical(report, recipe, work, session=session, write_report_files=write_report_files)
    except _DIAG_ERRORS as exc:
        report['error'] = str(exc)
        report['status'] = 'ERROR'
    if confirmation:
        shutil.rmtree(direct)
        work.rmdir()
        # No direct artifacts in the canonical output inventory, even when the
        # caller didn't request reports for ordinary search evaluations.
        return diagnose(unit, candidate, work, **({'env': session.env} if session.env is not None else {}))
    return finish_report(report, work, write_report_files)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('unit')
    p.add_argument('candidate', type=Path)
    p.add_argument('--work', type=Path, required=True)
    a = p.parse_args()
    try:
        report = diagnose(a.unit, a.candidate, a.work)
    except ValueError as exc:
        p.error(str(exc))
    print(json.dumps({k: report.get(k) for k in ('status', 'cost', 'body_cost', 'pool_cost', 'first_divergence', 'overflow', 'error')}, indent=2))
    return 2 if report['status'] == 'ERROR' else int(report['status'] == 'DIFFERS')


if __name__ == '__main__':
    sys.exit(main())
