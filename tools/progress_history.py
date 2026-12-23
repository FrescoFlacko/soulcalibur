#!/usr/bin/env python3
"""Record the decomp's progress and render its history as an SVG and README table.

    python3 tools/progress_history.py              # measure, record changed totals, render
    python3 tools/progress_history.py --no-append  # render existing history only

Coverage counts only functions whose C unit has a byte witness in the matching registry. When the
sources or the build inputs change, current_registry() measures them again with the unit, full and
replay gates; it never edits docs/matching.
"""
import argparse
import csv
from datetime import datetime, timezone
from html import escape
import json
import os
from pathlib import Path
import shutil
import subprocess
import sys

import relocation_claim  # the relocation claim, worded once


ROOT = Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT/'tools'))
BUCKETS = ('matching_C', 'unverified_C_unit', 'excluded_source', 'retained_asm_C_reference',
           'retained_asm_no_C', 'retained_no_C_form')
SCOPES = ('all', 'game', 'SDK')
GATES = ('unit', 'full', 'replay')
FIELDS = ('date', 'commit') + tuple('%s_%s_%s' % (scope.lower(), kind, unit) for scope in SCOPES
          for kind in ('total', 'can_be_c', 'matching') for unit in ('functions', 'bytes')) + (
          'named_functions', 'matching_functions_pct', 'matching_bytes_pct', 'named_pct') + tuple(g+'_gate' for g in GATES)
SERIES = (
    ('matching_functions_pct', 'Matching C functions', 'matching'),
    ('matching_bytes_pct', 'Matching C bytes', 'matching-bytes'),
    ('named_pct', 'Named functions', 'named'),
)
TABLE_START = '<!-- progress-table:start -->'
TABLE_END = '<!-- progress-table:end -->'


def nameless(name):
    """FUN_<address>: no name yet."""
    return name.startswith('FUN_')


def percent(done, total):
    return '%.2f' % (100.0 * done / total if total else 0.0)



def prune_progress_work(work, keep_dirs=None):
    """Remove per-unit compiled scratch folders once gates.json is recorded, and cap history dirs."""
    work = Path(work)
    for label in ('unit', 'full', 'replay'):
        folder = work / label
        if not folder.is_dir():
            continue
        for child in folder.iterdir():
            if child.is_dir():
                shutil.rmtree(child, ignore_errors=True)
    if keep_dirs is None:
        raw = os.environ.get('DC_PROGRESS_KEEP', '3').strip()
        keep_dirs = int(raw) if raw.isdigit() else 3
    if keep_dirs > 0 and work.parent.is_dir():
        siblings = [p for p in work.parent.iterdir() if p.is_dir() and p.resolve() != work.resolve()]
        siblings.sort(key=lambda p: p.stat().st_mtime, reverse=True)
        for stale in siblings[max(0, keep_dirs - 1):]:
            shutil.rmtree(stale, ignore_errors=True)


def current_registry(root=ROOT):
    """Refresh stale frozen witnesses with unit/full/replay gates in task scratch.

    Nothing in docs/matching is rewritten. Markers or a mixed-image build alone
    can never supply the missing unit witnesses. Unit failure aborts measurement;
    full/replay failures remain explicit and make the CLI return failure after rendering.
    """
    from matching import registry, validate
    from matching.core import digest, identity
    root = Path(root).resolve()
    baseline = json.loads((root/'docs/matching/baseline.json').read_text())
    units, order = registry.read_units(root)
    inputs = [identity(root/name) for name in (
        'orig/1ST_READ.BIN', 'BASE', 'build.sh', 'Makefile', 'functions.txt', 'symbols.txt',
        'objects.txt', 'sdk.txt', 'tools/1-2-baseline/units.py',
        'tools/1-2-baseline/fill.py', 'tools/matching/core.py',
        'tools/matching/gates.py', 'tools/matching/registry.py', 'tools/matching/validate.py')]
    inputs += [identity(root/name) for name in (
        'tools/matching/approved.py', 'docs/matching/approved-inputs.json',
        '.githooks/pre-commit', 'tools/buildcache.py', 'tools/srcpaths.py') if (root/name).is_file()]
    if (root/'tools/processes.py').is_file():
        inputs.append(identity(root/'tools/processes.py'))
    sources = [u['source'] for u in units]
    headers = [dep for u in units for dep in registry.dependencies(root, u)]
    key = digest(json.dumps([inputs, units, headers, baseline], sort_keys=True).encode())
    work = root/'state/w3/progress'/key[:12]
    candidate_path, receipt_path = work/'witness.json', work/'receipt.json'
    if receipt_path.exists() and candidate_path.exists():
        receipt = json.loads(receipt_path.read_text())
        if (receipt.get('key') == key and receipt.get('witness_sha256') == digest(candidate_path.read_bytes())
                and all(registry.same_hash(root/item['path'], item) for item in receipt['reports'])):
            result = registry.generate(root, json.loads(candidate_path.read_text()))
            if not result['input_issues'] and all(u['status'] == 'matching_C' for u in result['units']):
                result['gate_status'] = receipt['gate_status']
                (work/'registry.json').write_text(json.dumps(result, separators=(',', ':'))+'\n')
                return result
    work.mkdir(parents=True, exist_ok=True)

    def run(argv, label, required=True):
        print('Matching evidence: '+label, file=sys.stderr, flush=True)
        with (work/(label+'.log')).open('w') as log:
            proc = subprocess.run(argv, cwd=root, stdout=log, stderr=subprocess.STDOUT, timeout=1800)
        if proc.returncode and required:
            raise ValueError('Matching evidence failed: %s (see %s)' % (label, work/(label+'.log')))
        return proc.returncode

    if not os.environ.get('DC_LOCAL') and shutil.which('wibo'):
        os.environ['DC_LOCAL'] = '1'
    run(['bash', 'build.sh'], 'build')
    if 'MATCH: ' not in (work/'build.log').read_text():
        raise ValueError('build.sh did not print MATCH')
    # The existing validator audits allowed inventory additions and preserves
    # the original image, toolchain and all immutable recipe constraints.
    candidate, adaptations = validate.candidate_manifest(root, baseline, units, order)
    candidate['source_inputs'] = [identity(root/x['path']) for x in sources+headers]
    (work/'adaptations.json').write_text(json.dumps(adaptations, indent=2)+'\n')
    candidate_path.write_text(json.dumps(candidate, separators=(',', ':'))+'\n')
    reports, gate_status = [], {}
    for label, extra in (
            ('unit', [x for u in units for x in ('--unit', u['name'])]+['--freeze']),
            ('full', ['--freeze']), ('replay', [])):
        folder = work/label
        exit_code = run([sys.executable, str(root/'tools/matching/gates.py'), '--baseline', str(candidate_path),
             '--work', str(folder), *extra], label, required=label == 'unit')
        report = json.loads((folder/'gates.json').read_text())
        if label == 'unit' and report['status'] != 'PASS':
            raise ValueError('Matching '+label+' gate did not PASS')
        gate_status[label] = 'PASS' if exit_code == 0 and report['status'] == 'PASS' else 'FAIL'
        reports.append(identity(folder/'gates.json'))
    # Refuse to attach evidence to a tree edited while the gates were running.
    after_units, after_order = registry.read_units(root)
    after_inputs = [identity(root/item['path']) for item in inputs]
    after_headers = [dep for u in after_units for dep in registry.dependencies(root, u)]
    after_baseline = json.loads((root/'docs/matching/baseline.json').read_text())
    after_key = digest(json.dumps([after_inputs, after_units, after_headers, after_baseline], sort_keys=True).encode())
    if after_key != key or after_order != order:
        raise ValueError('Matching inputs changed during gates; rerun progress')
    result = registry.generate(root, json.loads(candidate_path.read_text()))
    if result['input_issues'] or any(u['status'] != 'matching_C' for u in result['units']):
        raise ValueError('fresh Matching witnesses do not cover the current units')
    result['gate_status'] = gate_status
    (work/'registry.json').write_text(json.dumps(result, separators=(',', ':'))+'\n')
    receipt_path.write_text(json.dumps(dict(key=key, witness_sha256=digest(candidate_path.read_bytes()),
                                      reports=reports, gate_status=gate_status), indent=2)+'\n')
    prune_progress_work(work)
    return result


def registry_metrics(result):
    """The history columns of a registry. "Can be C" leaves out the functions with no C form."""
    out = {}
    for scope in SCOPES:
        row = result['scopes'][scope]
        for unit, key in (('functions', 'functions'), ('bytes', 'original_function_bytes')):
            total = row['total'][key]
            out['%s_total_%s' % (scope.lower(), unit)] = total
            out['%s_can_be_c_%s' % (scope.lower(), unit)] = total-row['no_C_form'][key]
            out['%s_matching_%s' % (scope.lower(), unit)] = row['matching_C'][key]
    out['named_functions'] = sum(not nameless(r[2]) for r in result['functions'])
    for unit in ('functions', 'bytes'):
        out['matching_%s_pct' % unit] = percent(out['all_matching_'+unit], out['all_can_be_c_'+unit])
    out['named_pct'] = percent(out['named_functions'], out['all_total_functions'])
    for gate in GATES:
        out[gate+'_gate'] = result.get('gate_status', {}).get(gate, 'UNMEASURED')
    return {k: str(v) for k, v in out.items()}


def snapshot():
    row = dict(date=datetime.now(timezone.utc).date().isoformat(), commit=measured_commit())
    row.update(registry_metrics(current_registry()))
    return row


def measured_commit():
    # An immutable export has no .git of its own. Never inherit its parent's HEAD.
    stamp = ROOT/'state/w3/progress-export.json'
    if stamp.exists():
        metadata = json.loads(stamp.read_text())
        return metadata['revision']
    try:
        return subprocess.run(['git', 'rev-parse', 'HEAD'], cwd=ROOT,
                              capture_output=True, text=True, check=True).stdout.strip()
    except (OSError, subprocess.CalledProcessError):
        return 'uncommitted'


def read_history(path):
    if not path.exists():
        return []
    with path.open(newline='', encoding='utf-8') as stream:
        reader = csv.DictReader(stream)
        if tuple(reader.fieldnames or ()) != FIELDS:
            raise ValueError('%s: unexpected CSV header' % path)
        return list(reader)


def append_snapshot(path, rows, row):
    if rows and all(rows[-1][k] == row[k] for k in FIELDS[2:]):
        return False
    rows.append(row)
    path.parent.mkdir(parents=True, exist_ok=True)
    with path.open('w', newline='', encoding='utf-8') as stream:
        writer = csv.DictWriter(stream, fieldnames=FIELDS, lineterminator='\n')
        writer.writeheader()
        writer.writerows(rows)
    return True


def daily_snapshots(rows):
    """Keep the last recorded observation per UTC date, in calendar order."""
    by_date = {row['date']: row for row in rows}
    return [by_date[date] for date in sorted(by_date)]


def render_chart(rows):
    """Show the last observation per UTC day on an actual calendar axis."""
    rows = daily_snapshots(rows)
    latest = rows[-1]
    left, right, top, bottom = 52, 548, 130, 328
    days = [datetime.strptime(row['date'], '%Y-%m-%d').date().toordinal() for row in rows]

    def x(index):
        return left + (right - left) * (days[index] - days[0]) / (days[-1] - days[0]) if days[-1] > days[0] else right

    def y(value):
        return bottom - (bottom - top) * float(value) / 100

    title = 'SoulCalibur (USA) decompilation progress'
    subtitle = 'Latest: %s UTC · commit %s' % (latest['date'], latest['commit'][:12])
    description = '; '.join('%s: %s' % (name, latest.get(key, '')+'%' if latest.get(key, '') else 'unmeasured') for key, name, _ in SERIES)
    svg = [
        '<svg xmlns="http://www.w3.org/2000/svg" width="860" height="400" '
        'viewBox="0 0 860 400" role="img" aria-labelledby="chart-title chart-desc">',
        '<title id="chart-title">%s</title>' % escape(title),
        '<desc id="chart-desc">%s. %s. Last recorded snapshot per UTC day; calendar-spaced dates. '
        'All series use the same 0–100 percent scale. Matching C counts against the functions that can be C; '
        'function bytes include literal pools.</desc>'
        % (escape(subtitle), escape(description)),
        '<style>\n'
        '  svg { --bg: #fcfcfb; --text: #0b0b0b; --secondary: #52514e; --grid: #e8e7e3;\n'
        '        --matching: #eb6834; --named: #1baf7a; }\n'
        '  @media (prefers-color-scheme: dark) {\n'
        '    svg { --bg: #1a1a19; --text: #f0efec; --secondary: #c3c2b7; --grid: #383835;\n'
        '          --matching: #d95926; --named: #199e70; }\n'
        '  }\n'
        '  text { fill: var(--text); font-family: sans-serif; font-size: 12px; }\n'
        '  .secondary { fill: var(--secondary); }\n'
        '  .grid { stroke: var(--grid); stroke-width: 1; }\n'
        '  .series { fill: none; stroke-width: 2; stroke-linejoin: round; stroke-linecap: round; }\n'
        '  .matching { stroke: var(--matching); }\n'
        '  .named { stroke: var(--named); }\n'
        '  .matching-bytes { stroke: #9671d4; stroke-dasharray: 5 4; }\n'
        '  .point { stroke: var(--bg); stroke-width: 2; }\n'
        '  .point.matching { fill: var(--matching); }\n'
        '  .point.named { fill: var(--named); }\n'
        '  .point.matching-bytes { fill: #9671d4; }\n'
        '  .leader { fill: none; stroke: var(--secondary); stroke-width: 1; opacity: .45; }\n'
        '</style>',
        '<rect width="860" height="400" rx="8" fill="var(--bg)"/>',
        '<text x="24" y="29" style="font-size: 20px; font-weight: 600">%s</text>' % title,
        '<text class="secondary" x="24" y="50">%s</text>' % escape(subtitle),
    ]
    for index, (_, name, color) in enumerate(SERIES):
        lx = 24 + (index % 3) * 265
        ly = 77 + (index // 3) * 22
        svg.append('<path class="series %s" d="M %d %d h 20"/>' % (color, lx, ly))
        svg.append('<text x="%d" y="%d">%s</text>' % (lx + 28, ly + 4, name))
    for value in (0, 25, 50, 75, 100):
        py = y(value)
        svg.append('<path class="grid" d="M %d %.2f H %d"/>' % (left, py, right))
        svg.append('<text class="secondary" x="42" y="%.2f" text-anchor="end">%d%%</text>'
                   % (py + 4, value))
    ticks = sorted({round(i * (len(rows) - 1) / 4) for i in range(5)})
    for index in ticks:
        svg.append('<text class="secondary" x="%.2f" y="351" text-anchor="middle">%s</text>'
                   % (x(index), escape(rows[index]['date'])))
    svg.append('<text class="secondary" x="300" y="372" text-anchor="middle">Daily progress (UTC dates)</text>')

    # Separate end labels even when two or three series have identical values.
    labels = sorted((y(latest[key]), key, name, color) for key, name, color in SERIES if latest.get(key, '') != '')
    positions = []
    for py, *_ in labels:
        positions.append(max(top + 8, py, positions[-1] + 24 if positions else top + 8))
    if positions:
        positions[-1] = min(positions[-1], bottom - 6)
    for index in range(len(positions) - 2, -1, -1):
        positions[index] = min(positions[index], positions[index + 1] - 24)
    for key, name, color in SERIES:
        # Blanks are unknown evidence, not zero or an interpolated proof.
        segments, segment = [], []
        for i, row in enumerate(rows):
            if row.get(key, '') == '':
                if segment:
                    segments.append(segment)
                    segment = []
            else:
                segment.append('%.2f,%.2f' % (x(i), y(row[key])))
        if segment:
            segments.append(segment)
        for segment in segments:
            svg.append('<polyline class="series %s" points="%s"/>' % (color, ' '.join(segment)))
        if latest.get(key, '') != '':
            svg.append('<circle class="point %s" cx="%.2f" cy="%.2f" r="4.5"/>'
                       % (color, x(len(rows) - 1), y(latest[key])))
    for (py, key, name, color), ly in zip(labels, positions):
        svg.append('<path class="leader" d="M %d %.2f L %d %.2f"/>'
                   % (right + 8, py, right + 20, ly))
        svg.append('<path class="series %s" d="M %d %.2f h 14"/>' % (color, right + 24, ly))
        svg.append('<text x="%d" y="%.2f">%s %s%%</text>'
                   % (right + 44, ly + 4, name, latest[key]))
    gate_note = '; '.join('%s %s' % (stage, latest[stage+'_gate']) for stage in GATES)
    svg.append('<text class="secondary" x="24" y="393">Matching gates: %s.</text>' % escape(gate_note))
    svg.append('</svg>\n')
    return '\n'.join(svg)


def render_badge(row):
    """Pluto/dc-decomp-kickoff style summary badge (badges/progress.svg) with a function bar
    and a 100-column byte-map stripe showing where matched C sits across 1ST_READ.BIN."""
    reg_path = ROOT / 'docs/matching/registry.json'
    base_path = ROOT / 'docs/matching/baseline.json'
    fpct = float(row['matching_functions_pct'])
    bpct = float(row['matching_bytes_pct'])
    gpct = percent(int(row['game_matching_functions']), int(row['game_can_be_c_functions']))
    spct = percent(int(row['sdk_matching_functions']), int(row['sdk_can_be_c_functions']))
    gates = 'PASS' if all(row[g + '_gate'] == 'PASS' for g in GATES) else 'FAIL'
    bar = 100
    wd = int(round(bar * min(fpct, 100.0) / 100.0))
    if fpct > 0 and wd < 2:
        wd = 2

    # Build the 100-column byte-map stripe directly from functions.txt + units.py
    units_spans = []
    if reg_path.exists():
        reg = json.loads(reg_path.read_text(encoding='utf-8'))
        for u in reg.get('units', []):
            if u.get('status') == 'matching_C':
                units_spans.append((int(u['start'], 16) if isinstance(u['start'], str) else int(u['start']),
                                    int(u['end'], 16) if isinstance(u['end'], str) else int(u['end'])))
    no_c = set()
    if reg_path.exists():
        reg2 = json.loads(reg_path.read_text(encoding='utf-8'))
        for f in reg2.get('functions', []):
            if isinstance(f, dict) and (f.get('provenance') == 'retained_no_C_form' or f.get('category') == 'retained_no_C_form'):
                no_c.add(f.get('name', ''))

    funcs = []
    for line in (ROOT / 'functions.txt').read_text(encoding='utf-8').splitlines():
        p = line.split()
        if p and p[0] == 'F' and p[3] not in no_c:
            funcs.append((int(p[1], 16), int(p[2]), p[3]))
    funcs.sort()
    code_total = sum(sz for _, sz, _ in funcs) or 1
    dark = [0] * bar
    pos = 0
    for fa, fsz, _ in funcs:
        matched = any(s <= fa < e for s, e in units_spans)
        if matched:
            for b in range(pos, pos + fsz):
                dark[min(bar - 1, b * bar // code_total)] += 1
        pos += fsz

    X = 150
    per = float(code_total) / bar
    runs, c = [], 0
    while c < bar:
        on = dark[c] * 2 > per
        e = c
        while e < bar and (dark[e] * 2 > per) == on:
            e += 1
        if on:
            runs.append('<rect x="%d" y="46" width="%d" height="8" fill="#c87053"/>' % (X + c, e - c))
        c = e
    strip = '<rect x="%d" y="46" width="%d" height="8" fill="#ecc9b9"/>%s' % (X, bar, ''.join(runs))
    extra = [
        ('GAME MATCHING C', gpct + '%'),
        ('SDK MATCHING C', spct + '%'),
        ('NAMED FUNCTIONS', row['named_pct'] + '%'),
        ('GATES / RUNTIME', gates + ' / UNTESTED'),
    ]
    H = 60 + 20 * len(extra)
    ftext = '%.1f%%' % fpct
    btext = '%.1f%%' % bpct
    title = 'SoulCalibur decomp: %s of can-be-C functions, %s of code bytes matching C' % (ftext, btext)
    lines = ''.join(
        '<text x="71" y="%d">%s</text>' % (74 + 20 * k, escape(t))
        + ('<text x="278" y="%d">%s</text>' % (74 + 20 * k, escape(v)) if len(v) <= 9 else
           '<text x="298" y="%d" text-anchor="end">%s</text>' % (74 + 20 * k, escape(v)))
        for k, (t, v) in enumerate(extra)
    )
    return (
        '<svg xmlns="http://www.w3.org/2000/svg" width="304" height="%d" role="img" aria-label="%s">'
        '<title>%s</title><clipPath id="r"><rect width="304" height="%d" rx="3"/></clipPath>'
        '<g clip-path="url(#r)"><rect width="304" height="%d" fill="#1a2233"/>'
        '<rect x="%d" y="26" width="%d" height="8" rx="2" fill="#ecc9b9"/>'
        '<rect x="%d" y="26" width="%d" height="8" rx="2" fill="#c87053"/>%s'
        '</g>'
        '<g fill="#fff" font-family="Verdana,DejaVu Sans,sans-serif" font-size="11" text-anchor="middle">'
        '<text x="152" y="14">SOULCALIBUR (USA) MATCHING C</text>'
        '<text x="71" y="34">MATCHING FUNCTIONS</text><text x="71" y="54">MATCHING BYTES</text>'
        '<text x="278" y="34">%s</text><text x="278" y="54">%s</text>%s</g></svg>\n'
    ) % (H, escape(title), escape(title), H, H, X, bar, X, wd, strip, ftext, btext, lines)


def progress_table(row, rows=None):
    all_tot_f, all_tot_b = int(row['all_total_functions']), int(row['all_total_bytes'])
    all_c_f, all_c_b = int(row['all_can_be_c_functions']), int(row['all_can_be_c_bytes'])
    all_m_f, all_m_b = int(row['all_matching_functions']), int(row['all_matching_bytes'])
    g_c_f, g_c_b = int(row['game_can_be_c_functions']), int(row['game_can_be_c_bytes'])
    g_m_f, g_m_b = int(row['game_matching_functions']), int(row['game_matching_bytes'])
    s_c_f, s_c_b = int(row['sdk_can_be_c_functions']), int(row['sdk_can_be_c_bytes'])
    s_m_f, s_m_b = int(row['sdk_matching_functions']), int(row['sdk_matching_bytes'])
    noc_f, noc_b = all_tot_f - all_c_f, all_tot_b - all_c_b
    ret_g_f, ret_g_b = g_c_f - g_m_f, g_c_b - g_m_b
    ret_s_f, ret_s_b = s_c_f - s_m_f, s_c_b - s_m_b
    named_f = int(row['named_functions'])
    gates = ' / '.join(row[g + '_gate'] for g in GATES)

    table = [
        '| Metric | Latest |',
        '|---|---:|',
        '| Date (UTC) | %s |' % row['date'],
        '| Measured commit | `%s` |' % row['commit'],
        '| Total functions / original function bytes | %s / %s |' % (f'{all_tot_f:,}', f'{all_tot_b:,}'),
        '| Functions that can be C | %s |' % f'{all_c_f:,}',
        '| C-generated Matching (all, can-be-C) | %s / %s functions (%s%%); %s / %s bytes (%s%%) |' % (
            f'{all_m_f:,}', f'{all_c_f:,}', percent(all_m_f, all_c_f), f'{all_m_b:,}', f'{all_c_b:,}', percent(all_m_b, all_c_b)),
        '| C-generated Matching (game, can-be-C) | %s / %s functions (%s%%); %s / %s bytes (%s%%) |' % (
            f'{g_m_f:,}', f'{g_c_f:,}', percent(g_m_f, g_c_f), f'{g_m_b:,}', f'{g_c_b:,}', percent(g_m_b, g_c_b)),
        '| C-generated Matching (SDK, can-be-C) | %s / %s functions (%s%%); %s / %s bytes (%s%%) |' % (
            f'{s_m_f:,}', f'{s_c_f:,}', percent(s_m_f, s_c_f), f'{s_m_b:,}', f'{s_c_b:,}', percent(s_m_b, s_c_b)),
        '| Retained game asm | %s / %s functions (%s%%); %s / %s bytes (%s%%) |' % (
            f'{ret_g_f:,}', f'{g_c_f:,}', percent(ret_g_f, g_c_f), f'{ret_g_b:,}', f'{g_c_b:,}', percent(ret_g_b, g_c_b)),
        '| Retained SDK asm | %s / %s functions (%s%%); %s / %s bytes (%s%%) |' % (
            f'{ret_s_f:,}', f'{s_c_f:,}', percent(ret_s_f, s_c_f), f'{ret_s_b:,}', f'{s_c_b:,}', percent(ret_s_b, s_c_b)),
        '| Retained no-C-form (excluded from can-be-C) | %s / %s functions (%s%%); %s / %s bytes (%s%%) |' % (
            f'{noc_f:,}', f'{all_tot_f:,}', percent(noc_f, all_tot_f), f'{noc_b:,}', f'{all_tot_b:,}', percent(noc_b, all_tot_b)),
        '| Named functions | %s / %s (%s%%) |' % (f'{named_f:,}', f'{all_tot_f:,}', percent(named_f, all_tot_f)),
        '| Matching unit / full / replay gates | %s |' % gates,
        '| Relocation | %s (`make shift`, docs/shift-relocatability.md) |' % relocation_claim.STATUS,
        '| Runtime / playability | UNTESTED |',
        '',
        'Only functions compiled from C whose bytes the gates checked count as matching. The other functions are '
        'still assembled from the original bytes, so a matching image alone says nothing about C coverage. '
        'Function bytes include literal pools.',
    ]
    if rows:
        daily = list({r['date']: r for r in rows}.values())
        table += [
            '',
            '### Daily progress',
            '',
            '| Date (UTC) | Matching C functions | Matching C bytes | Game C | SDK C | Source commit |',
            '|---|---:|---:|---:|---:|---|',
        ]
        for r in daily:
            table.append('| %s | %s (%s%%) | %s (%s%%) | %s (%s%%) | %s (%s%%) | `%s` |' % (
                r['date'],
                f"{int(r['all_matching_functions']):,}", r['matching_functions_pct'],
                f"{int(r['all_matching_bytes']):,}", r['matching_bytes_pct'],
                f"{int(r['game_matching_functions']):,}", percent(int(r['game_matching_functions']), int(r['game_can_be_c_functions'])),
                f"{int(r['sdk_matching_functions']):,}", percent(int(r['sdk_matching_functions']), int(r['sdk_can_be_c_functions'])),
                r['commit'][:12],
            ))
    return '\n'.join(table)


def update_readme(path, row, rows=None):
    readme = path.read_text(encoding='utf-8')
    if readme.count(TABLE_START) != 1 or readme.count(TABLE_END) != 1:
        raise ValueError('README.md needs one pair of progress-table markers')
    start = readme.index(TABLE_START) + len(TABLE_START)
    end = readme.index(TABLE_END)
    if end < start:
        raise ValueError('README.md progress-table markers are out of order')
    content = progress_table(row, rows)
    path.write_text(readme[:start] + '\n\n' + content + '\n\n' + readme[end:], encoding='utf-8')


def main():
    parser = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    parser.add_argument('--no-append', action='store_true', help='render existing history without collecting progress')
    args = parser.parse_args()
    os.chdir(ROOT)
    history = ROOT / 'progress/history.csv'
    rows = read_history(history)
    if not args.no_append:
        added = append_snapshot(history, rows, snapshot())
        print('History: %s' % ('appended snapshot' if added else 'unchanged (same commit and numbers)'))
    if not rows:
        parser.error('no progress history; run without --no-append to record the first snapshot')
    chart = ROOT / 'badges/progress-chart.svg'
    chart.parent.mkdir(parents=True, exist_ok=True)
    chart.write_text(render_chart(rows), encoding='utf-8')
    badge = ROOT / 'badges/progress.svg'
    badge.write_text(render_badge(rows[-1]), encoding='utf-8')
    update_readme(ROOT / 'README.md', rows[-1], rows)
    print('Rendered badges/progress.svg, badges/progress-chart.svg, and README.md table (%d snapshots)' % len(rows))
    print(progress_table(rows[-1], rows))
    if not args.no_append and any(rows[-1][stage+'_gate'] != 'PASS' for stage in GATES):
        raise SystemExit('Matching gates failed; artifacts record measured unit coverage and the failure, not full acceptance.')


if __name__ == '__main__':
    main()
