#!/usr/bin/env python3
"""Regenerate Matching-C coverage; markers and mixed-image MATCH are never proof.

Reads schema-1 baseline witnesses plus optional fresh gates.json reports. Does not
compile, simulate, promote witnesses, update README, or modify game inputs.
"""
import argparse
from bisect import bisect_left, bisect_right
import json
from pathlib import Path
import re
import subprocess
import sys

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from matching.core import FLAGS, digest, tree_input_path
from matching import approved
import toolpath
import srcpaths
import relocation_claim  # noqa: E402  the relocation claim, worded once
from units import compiler_identity, compiler_options

ROOT = Path(__file__).resolve().parents[2]
DEF = re.compile(r'^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{]*\)\s*\{', re.M)
RECIPE = ('flags', 'fill', 'poolalign', 'data', 'start', 'end')


def clean_c(text):
    return re.sub(r'/\*.*?\*/|//[^\n]*', ' ', text, flags=re.S)


# Inline assembly is permitted only for instructions SHC cannot emit from C: the FPU bank and
# matrix instructions. Each `#pragma inline_asm(name)` helper body must contain one and stay
# short; everything else in the unit is C. Units using it are flagged (`inline_asm`) and
# reported separately from pure Matching C (definition-of-done.md, M5).
SHC_ONLY = re.compile(r'^\s*(?:FRCHG|FSCHG|FTRV|FIPR)\b|^\s*FMOV(?:\.[SD])?\s+[^;\n]*\b(?:DR|XD)\d+\b|^\s*\.DATA\.W\s+H\'F[2468ACE]FD\b', re.I | re.M)
INLINE_PRAGMA = re.compile(r'^\s*#\s*pragma\s+inline_asm\s*\(([^)]*)\)', re.M)
INLINE_FN_PRAGMA = re.compile(r'^\s*#\s*pragma\s+inline\s*\(\s*[A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*\s*\)\s*$', re.M)
MAX_INLINE_INSNS = 30


def inline_asm_bodies(text):
    """{helper name: body text} for every `#pragma inline_asm(...)` function in the source."""
    text = clean_c(text)
    out = {}
    for m in INLINE_PRAGMA.finditer(text):
        for name in [n.strip() for n in m[1].split(',') if n.strip()]:
            d = re.search(r'\b%s\s*\([^;{]*\)\s*\{' % re.escape(name), text[m.end():])
            if not d:
                out[name] = None
                continue
            i = m.end()+d.end()
            j = text.find('}', i)
            out[name] = text[i:j if j >= 0 else len(text)]
    return out


def uses_inline_asm(text):
    return bool(INLINE_PRAGMA.search(clean_c(text)))


def inline_asm_issues(text, strict_pragma=False, allow_inline_pragma=False):
    """Why the source's inline assembly is not permitted (empty when it is). strict_pragma: also
    reject every other #pragma (the Definition of Done does; the registry audit never did).
    allow_inline_pragma: permit SHC's `#pragma inline(fn[, ...])` strictly for verified SDK units."""
    issues = []
    bodies = inline_asm_bodies(text)
    for name, body in bodies.items():
        if body is None:
            issues.append('inline_asm helper %s has no body' % name)
            continue
        insns = [l for l in body.splitlines() if l.strip() and not l.strip().startswith(';') and not l.strip().endswith(':') and not l.strip().upper().startswith('.DATA.L')]
        if not SHC_ONLY.search(body):
            issues.append('inline assembly without an instruction SHC cannot emit (%s)' % name)
        if len(insns) > MAX_INLINE_INSNS:
            issues.append('inline_asm helper %s has %d instructions (at most %d)' % (name, len(insns), MAX_INLINE_INSNS))
    rest = clean_c(text)
    for name, body in bodies.items():
        if body:
            rest = rest.replace(body, ' ')
    rest = INLINE_PRAGMA.sub(' ', rest)
    if re.search(r'\b(?:inline_asm|__asm__|__asm|asm)\b', rest):
        issues.append('inline assembly')
    if allow_inline_pragma:
        rest = INLINE_FN_PRAGMA.sub(' ', rest)
    if strict_pragma and re.search(r'^\s*#\s*pragma\b', rest, re.M):
        issues.append('#pragma other than inline_asm')
    return issues


def source_issues(text):
    """Conservative audit: numeric data pointers are allowed, numeric calls are not.

    This is a source screening diagnostic, not a complete C semantic verifier.
    Alias/macro indirection still requires independent review.
    """
    issues = inline_asm_issues(text)
    for body in inline_asm_bodies(text).values():
        if body:
            text = clean_c(text).replace(body, ' ')
    text = clean_c(text)
    number = r'(?:0[xX][0-9a-fA-F]+|[0-9]+)[uUlL]*'
    function_cast = r'\([^;{}]*?\(\s*\*\s*(?:\w+\s*)?\)\s*\([^;{}]*?\)\s*\)'
    if re.search(function_cast+r'\s*\(*\s*'+number, text):
        issues.append('literal-address call')
    # Also catch a literal cast to a declared function-pointer typedef.
    if re.search(r'\(\s*\(\s*\w+\s*\)\s*\(*\s*'+number+r'\s*\)*\s*\)\s*\(', text):
        issues.append('literal-address call')
    for typedef in re.findall(r'\btypedef\s+[^;]*?\(\s*\*\s*(\w+)\s*\)\s*\([^;]*?\)\s*;', text):
        if re.search(r'\(\s*'+re.escape(typedef)+r'\s*\)\s*\(*\s*'+number, text):
            issues.append('literal-address call')
    return sorted(set(issues))


def read_units(root):
    # Use the build's parser AND its boundary/overlap/link-order validation.
    tool = root/'tools/1-2-baseline/units.py'
    def run(*args):
        r = subprocess.run([sys.executable, str(tool), *args], cwd=root,
                           capture_output=True, text=True, timeout=60)
        if r.returncode:
            raise ValueError(r.stderr or r.stdout)
        return r.stdout.splitlines()
    order = run('objects.txt')
    # Units may sit in any folder under src/; a unit is named by its stem (units.py refuses duplicates).
    sources = {name: Path(path) for name, path in (line.split(' ', 1) for line in run('--sources'))}
    units = []
    for line in run('--units'):
        n, s, e, ds, de, fill, align, *opts = line.split()
        tag, opts = compiler_options(opts)
        rel = sources.get(n, Path('src')/f'{n}.c')
        source = root/rel
        from units import unit_patch, unit_patch_path
        first_line = source.read_text(errors='replace').partition('\n')[0]
        patch = unit_patch(first_line, root, source)
        u_rec = dict(name=n, start=int(s, 16), end=int(e, 16),
                     data=None if ds == '-' else [int(ds, 16), int(de, 16)],
                     fill=fill, poolalign=align, options=opts, flags=FLAGS+opts,
                     source=dict(path=rel.as_posix(), sha256=digest(source.read_bytes()),
                                 size=source.stat().st_size))
        if patch:
            pp = unit_patch_path(patch, root, source)
            u_rec['patch'] = patch
            u_rec['patch_file'] = dict(path=pp.resolve().relative_to(root.resolve()).as_posix(),
                                       sha256=digest(pp.read_bytes()), size=pp.stat().st_size)
        units.append(u_rec)
        if tag:
            units[-1]['compiler'] = compiler_identity(tag)
    parsed = {u['name'] for u in units}
    for source in srcpaths.c_files(root):
        with source.open() as stream:
            first = stream.readline()
        if '@unit' in first and source.stem not in parsed:
            raise ValueError('unparsed first-line @unit marker: '+str(source))
    return units, order


def same_hash(path, record):
    return path.is_file() and digest(path.read_bytes()) == record.get('sha256')


def dependencies(root, unit):
    """Quoted project headers affect compilation just as much as the C file."""
    root = Path(root).resolve()
    found, pending = {}, [root/unit['source']['path']]
    seen = set()
    while pending:
        path = pending.pop()
        if path in seen:
            continue
        seen.add(path)
        text = clean_c(path.read_text())
        for name in re.findall(r'^\s*#\s*include\s*"([^"\n]+)"', text, re.M):
            # SHC's quoted-include order: the including file's folder, then -include (include/, src/).
            candidates = [path.parent/name, *(root/folder/name for folder in srcpaths.INCLUDE_DIRS)]
            target = next((x.resolve() for x in candidates if x.is_file()), None)
            if target is None or not target.is_relative_to(root):
                raise ValueError('unresolved/outside project header: '+name)
            rel = str(target.relative_to(root))
            found[rel] = dict(path=rel, sha256=digest(target.read_bytes()))
            pending.append(target)
    return [found[k] for k in sorted(found)]


def frozen_inputs(root, baseline):
    """Frozen paths are rebased by their original root, never read in another tree."""
    issues, bound = [], set()
    for item in baseline['inputs']:
        try:
            path = tree_input_path(item, root)
        except ValueError as exc:
            issues.append(str(exc))
            continue
        bound.add(str(path.relative_to(root)))
        if not same_hash(path, item):
            issues.append('frozen input differs: '+str(path.relative_to(root)))
    # A ledger approval authorizes fresh measurement, not reuse of an older
    # witness that did not bind the hook/cache. Candidate manifests bind these
    # explicitly; legacy manifests must still agree with their frozen revision.
    for rel in approved.RECIPE_INPUTS:
        if rel in bound:
            continue
        revision = baseline.get('revision')
        if not revision:
            if (root/rel).is_file():
                issues.append('missing frozen recipe origin: '+rel)
            continue
        listing = subprocess.run(['git', 'ls-tree', '--full-tree', revision, '--', rel], cwd=root,
                                 capture_output=True, timeout=60)
        if listing.returncode:
            issues.append('unavailable frozen recipe origin: %s (revision %s from %s): %s' % (
                rel, revision, root, listing.stderr.decode().strip()))
            continue
        if not listing.stdout.strip():
            if (root/rel).exists():
                issues.append('unbound recipe input differs: '+rel)
            continue
        old = subprocess.run(['git', 'show', revision+':'+rel], cwd=root,
                             capture_output=True, timeout=60)
        if old.returncode or not (root/rel).is_file() or old.stdout != (root/rel).read_bytes():
            issues.append('unbound recipe input differs: '+rel)
    if not same_hash(root/'orig/1ST_READ.BIN', baseline['artifact']):
        issues.append('original executable differs')
    if baseline['toolchain']['compiler_flags'] != FLAGS:
        issues.append('common compiler flags differ')
    return issues


def sections_match(unit, witness, original, base):
    expected = [('P', unit['start'], unit['end'])]
    if unit['data']:
        expected.append(('C', *unit['data']))
    rows = witness.get('sections', [])
    if len(rows) != len(expected):
        return False
    for row, (section, lo, hi) in zip(rows, expected):
        if not base <= lo < hi <= base+len(original):
            return False
        h = digest(original[lo-base:hi-base])
        if any(row.get(k) != v for k, v in dict(section=section, address=lo, size=hi-lo,
                 original_sha256=h, output_sha256=h).items()):
            return False
    return True


def _build_proof_cache(baseline, reports, original):
    baseline_units = {u['name']: u for u in baseline.get('units', [])}
    source_inputs = {x['path']: x
                     for x in baseline.get('source_inputs', [])}
    orig_sha = digest(original)
    canon = lambda rows: sorted((Path(x['path']).name, x['sha256']) for x in rows)
    base_canon = canon(baseline['inputs'])
    valid_reports = []
    for label, report in reports:
        if (report.get('status') != 'PASS'
                or report.get('original', {}).get('sha256') != orig_sha
                or report.get('toolchain') != baseline['toolchain']):
            continue
        if canon(report.get('recipe_inputs', [])) != base_canon:
            continue
        by_gate = {}
        for gate in report.get('gates', []):
            gname = gate.get('gate')
            if gname:
                by_gate.setdefault(gname, []).append(gate)
        valid_reports.append((label, by_gate))
    return dict(baseline_units=baseline_units, source_inputs=source_inputs,
                valid_reports=valid_reports)


def proof_for(unit, baseline, reports, original, base, input_issues, _cache=None):
    if input_issues:
        return None
    if _cache is None:
        _cache = _build_proof_cache(baseline, reports, original)
    name = unit['name']
    old = _cache['baseline_units'].get(name)
    witness = baseline.get('unit_witnesses', {}).get(name)
    def exports_match(record):
        return all(record.get('exports', {}).get(symbol) == address
                   for symbol, address in unit.get('expected_exports', {}).items())
    source_inputs = _cache['source_inputs']
    headers_unchanged = all(source_inputs.get(x['path'], {}).get('sha256') == x['sha256']
                            for x in unit.get('dependencies', []))
    if (old and witness and old['source']['sha256'] == unit['source']['sha256']
            and headers_unchanged
            and exports_match(witness)
            and all(witness.get(k) == unit.get(k) for k in (*RECIPE, 'compiler'))
            and old.get('compiler') == unit.get('compiler')
            and sections_match(unit, witness, original, base)):
        return 'baseline witness'
    gkey = 'unit:' + name
    for label, by_gate in _cache['valid_reports']:
        for gate in by_gate.get(gkey, ()):
            if (gate.get('status') == 'PASS'
                    and not gate.get('issues') and not gate.get('first_divergence')
                    and gate.get('source', {}).get('sha256') == unit['source']['sha256']
                    and gate.get('source_dependencies', []) == unit.get('dependencies', [])
                    and gate.get('flags') == unit['flags']
                    and gate.get('compiler') == unit.get('compiler')
                    and exports_match(gate)
                    and sections_match(unit, gate, original, base)):
                return label
    return None


def counts(rows):
    return dict(functions=len(rows), original_function_bytes=sum(r[1] for r in rows))


def generate(root, baseline, reports=()):
    root = Path(root).resolve()
    if baseline.get('schema') != 1:
        raise ValueError('unsupported baseline schema')
    units, order = read_units(root)
    original = (root/'orig/1ST_READ.BIN').read_bytes()
    base = int((root/'BASE').read_text(), 16)
    functions = []
    for line in (root/'functions.txt').read_text().splitlines():
        p = line.split()
        if p and p[0] == 'F':
            functions.append((int(p[1], 16), int(p[2]), p[3]))
    functions.sort()
    # Clamp tail-shared / multi-entry function spans to the next listed start (matches split_asm.py)
    clamped = []
    for i, (a, size, name) in enumerate(functions):
        if i + 1 < len(functions) and a + size > functions[i + 1][0]:
            size = functions[i + 1][0] - a
        if size <= 0 or not base <= a < a+size <= base+len(original):
            raise ValueError('invalid function bounds: '+name)
        clamped.append((a, size, name))
    functions = clamped
    sdk_ranges, sdk_at = [], set()
    for line in (root/'sdk.txt').read_text().splitlines():
        p = line.split()
        if p and p[0] == 'range':
            sdk_ranges.append((int(p[1], 16), int(p[2], 16)))
        elif p and p[0] == 'func':
            sdk_at.add(int(p[1], 16))
    try:
        from matchpipe import cscan
    except ImportError:
        # tools/matchpipe on sys.path makes `matchpipe`
        # resolve to tools/matchpipe/matchpipe.py instead of the package folder.
        import cscan
    definitions = {}
    for path in srcpaths.c_files(root):
        if path.stem.startswith(('zz_', 'gen_tmp')):
            continue
        raw = path.read_text()
        names = list(DEF.findall(clean_c(raw)))
        seen = set(names)
        for item in cscan.kr_definitions(raw):
            if item['name'] and item['name'] not in seen:
                names.append(item['name'])
                seen.add(item['name'])
        for name in names:
            definitions.setdefault(name, []).append(str(path.relative_to(root)))
    input_issues = frozen_inputs(root, baseline)
    proof_cache = _build_proof_cache(baseline, reports, original) if not input_issues else None
    fn_addrs = [f[0] for f in functions]
    dep_issues_cache = {}
    for unit in units:
        text = (root/unit['source']['path']).read_text()
        unit['source_issues'] = source_issues(text)
        unit['inline_asm'] = uses_inline_asm(text)
        unit['patched_asm'] = bool(unit.get('patch'))
        try:
            unit['dependencies'] = dependencies(root, unit)
        except ValueError as exc:
            unit['dependencies'] = []
            unit['source_issues'].append(str(exc))
        for dep in unit['dependencies']:
            dp = dep['path']
            if dp not in dep_issues_cache:
                dep_issues_cache[dp] = source_issues((root/dp).read_text())
            unit['source_issues'].extend(dep_issues_cache[dp])
        lo_idx = bisect_left(fn_addrs, unit['start'])
        hi_idx = bisect_left(fn_addrs, unit['end'])
        unit['expected_exports'] = {'_'+fn_name: fn_a for fn_a, _, fn_name in functions[lo_idx:hi_idx]}
        unit['proof'] = proof_for(unit, baseline, reports, original, base, input_issues, _cache=proof_cache)
        unit['status'] = ('excluded_source' if unit['source_issues'] else
                          'matching_C' if unit['proof'] else 'unverified_C_unit')
    rows = []
    inline_units = set()
    patched_units = set()
    reasons = dict(baseline.get('no_C_form_reasons', {}))
    hw_path = root/'docs/matching/hand-written-asm.json'
    if hw_path.is_file():
        hw_doc = json.loads(hw_path.read_text())
        fn_by_name = {n: (a, s) for a, s, n in functions}
        for entry in hw_doc.get('functions', []):
            ename = entry['name']
            if ename not in fn_by_name:
                raise ValueError('hand-written-asm.json unknown function: '+ename)
            ea, es = fn_by_name[ename]
            if ea != int(entry['address'], 16) or es != entry['size']:
                raise ValueError('hand-written-asm.json bounds mismatch: '+ename)
            if digest(original[ea-base:ea-base+es]) != entry['sha256']:
                raise ValueError('hand-written-asm.json sha256 mismatch: '+ename)
            reasons.setdefault(ename, [entry['kind']+': '+entry['proof']])
    units_by_start = sorted(units, key=lambda u: u['start'])
    unit_starts = [u['start'] for u in units_by_start]
    for a, size, name in functions:
        idx = bisect_right(unit_starts, a) - 1
        unit = units_by_start[idx] if idx >= 0 and units_by_start[idx]['start'] <= a < units_by_start[idx]['end'] else None
        if unit and a+size > unit['end']:
            raise ValueError('unit cuts function: '+name)
        scope = 'SDK' if a in sdk_at or any(lo <= a < hi for lo, hi in sdk_ranges) else 'game'
        files = definitions.get(name, [])
        if unit:
            category = unit['status']
            # A filled span without a C definition/export is not C-generated.
            if unit['source']['path'] not in files:
                category = 'unverified_C_unit'
        else:
            category = 'retained_no_C_form' if name in reasons else (
                'retained_asm_C_reference' if files else 'retained_asm_no_C')
        rows.append([a, size, name, category, scope, files, unit['name'] if unit else None])
        if unit and unit.get('inline_asm'):
            inline_units.add(unit['name'])
        if unit and unit.get('patched_asm'):
            patched_units.add(unit['name'])
    categories = {k: counts([r for r in rows if r[3] == k]) for k in (
        'matching_C', 'unverified_C_unit', 'excluded_source', 'retained_asm_C_reference',
        'retained_asm_no_C', 'retained_no_C_form')}
    scopes = {}
    for scope in ('all', 'game', 'SDK'):
        selected = [r for r in rows if scope == 'all' or r[4] == scope]
        scopes[scope] = dict(total=counts(selected),
            matching_C=counts([r for r in selected if r[3] == 'matching_C']),
            # the part of matching_C whose unit uses permitted inline assembly (M5)
            matching_C_inline_asm=counts([r for r in selected if r[3] == 'matching_C' and r[6] in inline_units]),
            matching_C_patched_asm=counts([r for r in selected if r[3] == 'matching_C' and r[6] in patched_units]),
            retained_asm=counts([r for r in selected if r[6] is None]),
            no_C_form=counts([r for r in selected if r[3] == 'retained_no_C_form']),
            no_C_definition=counts([r for r in selected if not r[5]]))
    spans = sorted((lo, hi) for u in units for lo, hi in
                   [(u['start'], u['end'])]+([u['data']] if u['data'] else []))
    for i, (lo, hi) in enumerate(spans):
        if not base <= lo < hi <= base+len(original) or (i and spans[i-1][1] > lo):
            raise ValueError('invalid or overlapping C spans')
    span_bytes = sum(hi-lo for lo, hi in spans)
    return dict(schema=1, baseline_sha256=digest(json.dumps(baseline, sort_keys=True).encode()),
        original=dict(size=len(original), sha256=digest(original)), input_issues=input_issues,
        function_columns=['address', 'original_function_bytes', 'name', 'provenance', 'scope', 'C_files', 'unit'],
        functions=rows, units=units, categories=categories, scopes=scopes,
        denominators=dict(all_functions=len(rows), original_function_bytes=sum(r[1] for r in rows),
            executable_bytes=len(original), C_pipeline_span_bytes=span_bytes,
            retained_image_bytes=len(original)-span_bytes,
            nonfunction_bytes=len(original)-sum(r[1] for r in rows)),
        link_order_sha256=digest(('\n'.join(order)+'\n').encode()),
        qualifications=['Mixed C/asm MATCH is not C-generated coverage.',
            'Function bytes include original literal pools; C pipeline spans also include fill/padding.',
            'No-C-form reasons combine the frozen baseline classification with byte-pinned hand-written SH-4 assembly audits in docs/matching/hand-written-asm.json.',
            'Baseline witnesses are historical measured evidence bound to unchanged source/recipe hashes.',
            'Fresh gate reports are evidence inputs, not cryptographic attestations or a runtime result.',
            relocation_claim.SENTENCE])


def summary(registry):
    lines = ['<!-- matching-registry:start -->']
    if registry.get('measured_revision'):
        lines += ['Measured integration commit: `%s` (immutable export).'%registry['measured_revision'], '']
    lines += [
             '| Scope | Matching C functions / can-be-C | Matching C function bytes / can-be-C |',
             '|---|---:|---:|']
    for scope, row in registry['scopes'].items():
        c, t, nc = row['matching_C'], row['total'], row['no_C_form']
        df = t['functions'] - nc['functions']
        db = t['original_function_bytes'] - nc['original_function_bytes']
        lines.append('| %s | %s / %s (%.2f%%) | %s / %s (%.2f%%) |' % (
            scope, f"{c['functions']:,}", f"{df:,}",
            100*c['functions']/df if df else 0,
            f"{c['original_function_bytes']:,}", f"{db:,}",
            100*c['original_function_bytes']/db if db else 0))
    ia = registry['scopes']['all'].get('matching_C_inline_asm')
    if ia and ia['functions']:
        lines += ['', 'Of the Matching C functions, %s (%s bytes) are in units that use `#pragma inline_asm` '
                  'helpers for instructions SHC cannot emit from C (FPU bank/matrix).' % (
                      f"{ia['functions']:,}", f"{ia['original_function_bytes']:,}")]
    pa = registry['scopes']['all'].get('matching_C_patched_asm')
    if pa and pa['functions']:
        lines += ['', 'Of the Matching C functions, %s (%s bytes) are in units that use an audited '
                  'SA2-style `@patch` `.patches` file for a binary-proven SHC codegen gap.' % (
                      f"{pa['functions']:,}", f"{pa['original_function_bytes']:,}")]
    lines += ['', '| Exclusive provenance | Functions | Original function bytes |', '|---|---:|---:|']
    lines += ['| %s | %s | %s |' % (k, f"{v['functions']:,}", f"{v['original_function_bytes']:,}")
              for k, v in registry['categories'].items()]
    lines += ['', 'Only C units with source-bound byte witnesses count. Mixed C/asm MATCH is not full-C coverage. Original function sizes include literal pools. '
              'Pipeline bytes outside listed function ranges receive no function-byte credit; '
              'this is not an instruction-only byte count.',
              '', relocation_claim.SENTENCE,
              '<!-- matching-registry:end -->', '']
    return '\n'.join(lines)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--root', type=Path, default=ROOT)
    p.add_argument('--baseline', type=Path)
    p.add_argument('--evidence', type=Path, action='append', default=[])
    p.add_argument('--out', type=Path, default=ROOT/'docs/matching/registry.json')
    p.add_argument('--summary', type=Path, default=ROOT/'docs/matching/summary.md')
    a = p.parse_args()
    baseline = a.baseline or a.root/'docs/matching/baseline.json'
    result = generate(a.root, json.loads(baseline.read_text()),
                      [(str(x), json.loads(x.read_text())) for x in a.evidence])
    for path, text in [(a.out, json.dumps(result, separators=(',', ':'))+'\n'),
                       (a.summary, summary(result))]:
        path.parent.mkdir(parents=True, exist_ok=True)
        path.write_text(text)
    print(summary(result))
    if result['input_issues']:
        print('\n'.join(result['input_issues']), file=sys.stderr)
        return 1
    return 0


if __name__ == '__main__':
    sys.exit(main())
