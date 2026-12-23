#!/usr/bin/env python3
"""Independently snapshot and validate another worker without writing its tree.

All scratch stays under this tree's state/w3/ (legacy state/w6/ is supported).
--commit archives an immutable git commit, never another worker's live inputs.
New witness freezing is confined to a scratch candidate manifest; the baseline in
docs/ is never promoted. Full gates still compare the entire original executable.
"""
import argparse
from collections import defaultdict
from datetime import datetime, timezone
import json
import os
import re
import io
from pathlib import Path
import shutil
import subprocess
import sys
import tarfile
import time

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
from matching.core import digest, identity
import casefiles
from matching import registry
from matching import approved
from storage import budget, liveness
from storage.store import FixtureStore, ingest_live_dir

ROOT = Path(__file__).resolve().parents[2]
BASE_REF = 'HEAD'
PROTECTED = ('build.sh', 'Makefile', 'BASE', 'functions.txt', 'sdk.txt',
             'regions.txt', 'tools/1-2-baseline/units.py',
             'tools/1-2-baseline/fill.py', 'tools/matching/core.py', 'tools/matching/gates.py')
NONMATCHING_EVIDENCE = set()
# tests/ is the only snapshot folder that runs provably never write (see
# the state budget); it alone may come from the fixture store.
TESTS_MODES = ('store', 'copy')


def default_tests_mode():
    mode = os.environ.get('DC_SNAPSHOT_TESTS', 'copy')
    if mode not in TESTS_MODES:
        raise ValueError('DC_SNAPSHOT_TESTS must be one of %s' % (TESTS_MODES,))
    return mode


def git(root, *args):
    # Exports can live inside another repository. Historical paths always name
    # entries from that repository's root, not from the export's directory.
    try:
        top = subprocess.run(['git', 'rev-parse', '--show-toplevel'], cwd=root,
                             capture_output=True, check=True).stdout.decode().strip()
    except (OSError, subprocess.CalledProcessError) as exc:
        detail = exc.stderr.decode().strip() if isinstance(exc, subprocess.CalledProcessError) else str(exc)
        raise ValueError('Git repository unavailable from %s: %s' % (root, detail)) from exc
    r = subprocess.run(['git', *args], cwd=top, capture_output=True)
    if r.returncode:
        raise ValueError('Git lookup failed in %s (%s): %s' % (
            top, ' '.join(args), r.stderr.decode().strip()))
    return r.stdout


def git_blobs(root, blobs):
    """{blob id: content} read through one `git cat-file --batch`."""
    top = git(root, 'rev-parse', '--show-toplevel').decode().strip()
    r = subprocess.run(['git', 'cat-file', '--batch'], cwd=top, input=''.join(b+'\n' for b in blobs).encode(),
                       capture_output=True, check=True)
    out, at, contents = r.stdout, 0, {}
    for blob in blobs:
        end = out.index(b'\n', at)
        size = int(out[at:end].split()[2])
        contents[blob] = out[end+1:end+1+size]
        at = end+2+size
    return contents


def baseline_cases(root, ref):
    """{case-file name: [(path, git blob)]}. A compressed case file (x.json.gz) is listed as x.json with the
    blob id of its uncompressed content, so a case compares by its JSON in either form."""
    by_name = defaultdict(list)
    packed = []
    for line in git(root, 'ls-tree', '-r', ref, '--', 'tests/').decode().splitlines():
        meta, path = line.split('\t')
        if path.endswith('.json'):
            by_name[Path(path).name].append((path, meta.split()[2]))
        elif casefiles.is_compressed(path):
            packed.append((path, meta.split()[2]))
    if packed:
        contents = git_blobs(root, sorted({blob for _, blob in packed}))
        for path, blob in packed:
            path = casefiles.plain(path)
            by_name[Path(path).name].append((path, digest_git_blob(casefiles.gzip.decompress(contents[blob]))))
    return by_name


def audit_cases(source, snapshot, ref):
    """Verify all existing case bytes, including moves, against immutable git blobs. Both sides compare the
    uncompressed JSON under the plain name: compressing a case file (x.json -> x.json.gz) is not a change."""
    baseline = baseline_cases(source, ref)
    current = defaultdict(list)
    for path in sorted([*(snapshot/'tests').rglob('*.json'), *(snapshot/'tests').rglob('*.json.gz')]):
        current[casefiles.plain(path).name].append(path)
    moved, changed, added = [], [], []
    for name, old_rows in baseline.items():
        if len(current.get(name, [])) != len(old_rows):
            changed.append(dict(original_name=name, reason='case multiplicity changed',
                                before=len(old_rows), after=len(current.get(name, []))))
        for old, blob in old_rows:
            # git hash-object is the exact content identity used by ls-tree;
            # SHA-256 is independently recorded for the retained case bytes.
            matches = []
            for path in current.get(name, []):
                data = casefiles.read_raw(path)
                git_blob = digest_git_blob(data)
                if git_blob == blob:
                    matches.append((str(casefiles.plain(path).relative_to(snapshot)), digest(data)))
            if not matches:
                changed.append(dict(original=old, git_blob=blob, reason='missing or byte-changed'))
            elif not any(p == old for p, _ in matches):
                if len(matches) != 1:
                    changed.append(dict(original=old, reason='ambiguous move', matches=matches))
                else:
                    moved.append(dict(original=old, destination=matches[0][0], sha256=matches[0][1]))
    for name, paths in current.items():
        if name not in baseline:
            added.extend(str(p.relative_to(snapshot)) for p in paths)
    return dict(status='FAIL' if changed else 'PASS', checked_original_files=sum(map(len, baseline.values())),
                byte_identical_moves=moved, changed_or_missing=changed, added_case_names=added)


def digest_git_blob(data):
    import hashlib
    return hashlib.sha1(b'blob '+str(len(data)).encode()+b'\0'+data).hexdigest()


sys.path.insert(0, str(ROOT/'tools'))
import renames as _renames  # noqa: E402

RENAME_LEDGER = _renames.LEDGER


def rename_ledger(path=None):
    return _renames.ledger(path or RENAME_LEDGER)


def unrename(text, renamed):
    return _renames.unrename(text, renamed)


def apply_inventory_renames(text, renamed):
    """Apply only ledgered renames to the historical inventory, preserving its bytes otherwise."""
    out = []
    for line in text.splitlines(keepends=True):
        p = line.split()
        if len(p) == 4 and p[0] in ('F', 'D'):
            name = renamed.get((int(p[1], 16), p[3]))
            if name:
                line = line.replace(' '+p[3], ' '+name, 1)
        out.append(line)
    return ''.join(out)


def inventory_additions(before, after, base, image_size, approvals=None, before_sha256=None):
    """Allow additions; boundary/size corrections require an exact ledger pair.

    functions.txt is the source of truth. Additions create MORE symbol and byte
    obligations in the gates; they cannot move code or enlarge the image.
    """
    def records(text):
        out = []
        for line in text.splitlines():
            p = line.split('#', 1)[0].split()
            if not p:
                continue
            if len(p) != 4 or p[0] not in ('F', 'D'):
                raise ValueError('invalid function inventory record: '+line)
            kind, address, size, name = p
            out.append((kind, int(address, 16), int(size), name))
        return out
    old, current = records(before), records(after)
    # Renames recorded in the rename ledger (Definition of Done M9) keep their address,
    # kind and size; only the name changes. Everything else stays exactly as strict.
    renamed = rename_ledger()
    old = [(k, a, sz, renamed.get((a, n), n)) for k, a, sz, n in old]
    at = {r[1]: r for r in current}
    if len(at) != len(current) or len({r[3] for r in current}) != len(current):
        raise ValueError('duplicate function inventory address/name')
    by_name = {r[3]: r for r in current}
    old_by_name = {r[3]: r for r in old}
    def is_subsumed_split_merge(r):
        # Only a true byte-conserving split-row merge is structurally valid: an existing
        # surviving F row at an earlier start address strictly subsumes [r_addr, r_addr + r_size).
        if r[0] != 'F':
            return False
        for c in current:
            if c[0] == 'F' and c[3] in old_by_name and old_by_name[c[3]][1] == c[1]:
                if c[1] < r[1] and c[1] + c[2] >= r[1] + r[2]:
                    return True
        return False
    unmerged_removed = any(
        (r[3] not in by_name and not is_subsumed_split_merge(r))
        or (r[3] in by_name and by_name[r[3]][0] != r[0])
        for r in old
    )
    if unmerged_removed:
        raise ValueError('existing function inventory name/kind removed or changed')
    if any(r[3] not in by_name or at.get(r[1]) != r for r in old):
        # An approval pins exact functions.txt bytes; ledgered renames since then are
        # undone before comparing, so they do not void an approved boundary/split-merge change.
        undone = unrename(after, renamed)
        if not any(approved.allows_hashes(approvals or {'changes': []}, 'functions.txt',
                   before_sha256 or digest(before.encode()), digest(x.encode())) for x in (after, undone)):
            raise ValueError('existing function inventory name/boundary/size changed')
    fs = sorted((a, a+size, name) for kind, a, size, name in current if kind == 'F')
    for i, (lo, hi, name) in enumerate(fs):
        if not base <= lo < hi <= base+image_size or (i and fs[i-1][1] > lo):
            raise ValueError('invalid/overlapping function inventory: '+name)
    old_names = {r[3] for r in old}
    added = [r for r in current if r[3] not in old_names]
    for kind, a, size, name in current:
        if not base <= a < base+image_size or (kind == 'D' and size < 0):
            raise ValueError('invalid added inventory entry: '+name)
        if kind == 'F' and (a % 2 or size % 2):
            raise ValueError('unaligned added SH-4 function: '+name)
    return [dict(kind=k, address=a, size=s, name=n) for k, a, s, n in added]


def snapshot_tree(source, destination, tests_store=None, verify='full'):
    """Never a link to a source inode. Record moving inputs instead of hiding races.

    Every file is an actual copy, except that with tests_store (a FixtureStore)
    tests/ files are read once from the source into the immutable store and the
    snapshot gets private directories of read-only hard links to those store
    objects (never to the source's inodes; see tools/storage/store.py). The
    receipt's tests_store records the store key and manifest hash.
    """
    if destination.exists():
        raise ValueError('snapshot already exists: '+str(destination))
    destination.mkdir(parents=True)
    changed = []
    copied = []
    stored = None
    # Only inputs/artifacts needed by the matching build and case audit.
    # src/ is copied recursively (units may sit in nested folders); include/ holds shared headers.
    for name in ('src', 'include', 'tests', 'tools', 'docs', 'asm'):
        if not (source/name).is_dir():
            continue
        if name == 'tests' and tests_store is not None:
            entries, counts, moved = ingest_live_dir(tests_store, source/name, destination/name, verify=verify)
            changed.extend(str(p.relative_to(source)) for p in moved)
            stored = tests_store.receipt(entries, counts, verify)
            continue
        for path in sorted((source/name).rglob('*')):
            if '__pycache__' in path.parts or not path.is_file():
                continue
            if path.is_symlink():
                raise ValueError('snapshot refuses symlink: '+str(path))
            rel = path.relative_to(source)
            target = destination/rel
            target.parent.mkdir(parents=True, exist_ok=True)
            before = path.stat()
            shutil.copy2(path, target)
            after = path.stat()
            if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns):
                changed.append(str(rel))
            if name in ('src', 'include', 'tools'):
                copied.append(dict(path=str(rel), sha256=digest(target.read_bytes())))
    for name in ('orig/1ST_READ.BIN', '.env', 'BASE', 'build.sh', 'Makefile', 'functions.txt',
                 'sdk.txt', 'symbols.txt', 'objects.txt', 'regions.txt', 'README.md'):
        (destination/name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(source/name, destination/name)
    # No peer objects: timestamps cannot bind an object to its exact inputs.
    out = dict(changed_during_copy=changed, source_and_tool_inputs=copied)
    if stored is not None:
        out['tests_store'] = stored
    return out


def snapshot_commit(source, destination, revision, tests_store=None, verify='full'):
    """Export tracked blobs at an already resolved commit; add local SDK inputs.

    No checkout, merge, index write, peer build cache or live source copy. The
    ignored original image and SDK configuration come from the validator tree;
    the caller checks the image against the frozen baseline before any build.
    With tests_store, tracked tests/ blobs go through the immutable fixture store
    (read-only hard links; receipt records the store key + manifest hash).
    """
    if destination.exists():
        raise ValueError('snapshot already exists: '+str(destination))
    archive = git(source, 'archive', '--format=tar', revision)
    destination.mkdir(parents=True)
    copied = []
    stored_items = []
    with tarfile.open(fileobj=io.BytesIO(archive)) as tar:
        for member in tar:
            rel = Path(member.name)
            if rel.is_absolute() or '..' in rel.parts or not (member.isdir() or member.isfile()):
                raise ValueError('unsafe/nonregular git archive member: '+member.name)
            if rel.parts[:2] == ('build', 'obj'):
                raise ValueError('tracked object cache forbidden: '+member.name)
            target = destination/rel
            if member.isdir():
                target.mkdir(parents=True, exist_ok=True)
                continue
            data = tar.extractfile(member).read()
            if tests_store is not None and rel.parts[0] == 'tests':
                stored_items.append((Path(*rel.parts[1:]), member.mode & 0o777, data))
                continue
            target.parent.mkdir(parents=True, exist_ok=True)
            target.write_bytes(data)
            target.chmod(member.mode & 0o777)
            if rel.parts[0] in ('src', 'include', 'tools'):
                copied.append(dict(path=str(rel), sha256=digest(data)))
    for name in ('orig/1ST_READ.BIN', '.env'):
        (destination/name).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT/name, destination/name)
    (destination/'asm').mkdir(exist_ok=True)
    out = dict(mode='committed', revision=revision, archive_sha256=digest(archive),
               changed_during_copy=[], source_and_tool_inputs=copied,
               local_untracked_inputs=[identity(ROOT/n) for n in ('orig/1ST_READ.BIN', '.env')])
    if tests_store is not None:
        entries, counts = tests_store.add_files(stored_items, destination/'tests', verify)
        out['tests_store'] = tests_store.receipt(entries, counts, verify)
    return out


def retained_cache(snapshot):
    """Disabled: old objects have no source/assembler provenance receipts.

    Both live and committed snapshots start without any cached C/asm objects.
    """
    return []


# These are explicit compiler tuning options, not check-disabling flags.
# The game's code uses -extra=a=800 (code and pools aligned to 32 bytes), the project default.
# -extra=a=400 is SHC's SH-4 workaround (a NOP after MOV Rm,R0); a=c00 is both bits; -noextra is
# for library code built without either. SHC keeps only the last -extra, so one is allowed. -fpu=double overrides -fpu=single,
# -fpu=mixed omits -fpu=single (SHC mixed FPU mode), -nosize omits -size (SHC
# default balance mode), and -speed overrides -size. Do not combine FPU modes or
# optimization goals in unit options.
REVIEWED_OPTIONS = {'-align16', '-cpu=sh3', '-cpu=sh4', '-nosize', '-speed', '-size', '-extra=a=400', '-extra=a=800',
                    '-extra=a=c00', '-noextra', '-macsave=0', '-macsave=1', '-noloop', '-fpu=double', '-fpu=mixed', '-goptimize', '-pic=1', '-optimize=0'}


def unreviewed_options(options):
    return bool(set(options)-REVIEWED_OPTIONS
                or ('-macsave=0' in options and '-macsave=1' in options)
                or ('-fpu=double' in options and '-fpu=mixed' in options)
                or ('-speed' in options and ('-size' in options or '-nosize' in options or options.count('-speed') > 1))
                or ('-nosize' in options and ('-size' in options or '-speed' in options or options.count('-nosize') > 1))
                or sum(str(x).startswith('-extra=') for x in options) > 1)


def audit_inputs(source, snapshot, ref, units, approvals=None):
    approvals = approved.load() if approvals is None else approvals
    failures, changes, nonmatching = [], [], []
    tool_paths = [line.split('\t')[1] for line in
                  git(source, 'ls-tree', '-r', ref, '--', 'tools/').decode().splitlines()]
    current_tools = [str(p.relative_to(snapshot)) for p in (snapshot/'tools').rglob('*')
                     if p.is_file() and '__pycache__' not in p.parts]
    accepted = []
    for name in sorted(set(PROTECTED) | set(tool_paths) | set(current_tools)):
        expected = git(source, 'show', ref+':'+name) if name in tool_paths or name in PROTECTED else None
        actual = (snapshot/name).read_bytes() if (snapshot/name).is_file() else None
        if name == 'functions.txt':
            continue
        if name in NONMATCHING_EVIDENCE:
            if actual != expected:
                nonmatching.append(dict(path=name, before_sha256=digest(expected),
                                        after_sha256=None if actual is None else digest(actual),
                                        qualification='Not consumed by matching build/gates; no relocation certification.'))
            continue
        if actual != expected:
            if approved.allows(approvals, name, expected, actual):
                accepted.append(dict(path=name, before_sha256=None if expected is None else digest(expected),
                                     after_sha256=digest(actual)))
            else:
                failures.append('protected input changed: '+name)
    additions = []
    try:
        before = git(source, 'show', ref+':functions.txt')
        after = (snapshot/'functions.txt').read_bytes()
        additions = inventory_additions(before.decode(), after.decode(),
            int((snapshot/'BASE').read_text(), 16), (snapshot/'orig/1ST_READ.BIN').stat().st_size, approvals)
        if before != after and approved.allows(approvals, 'functions.txt', before, after):
            accepted.append(dict(path='functions.txt', before_sha256=digest(before), after_sha256=digest(after)))
    except ValueError as exc:
        failures.append(str(exc))
    old_symbols = git(source, 'show', ref+':symbols.txt').decode().splitlines()
    symbols = (snapshot/'symbols.txt').read_text().splitlines()
    old_bindings = {n: a for a, n in (line.split() for line in old_symbols if line.strip() and not line.startswith('#'))}
    new_bindings = {}
    for line in symbols:
        p = line.split('#', 1)[0].split()
        if not p:
            continue
        if len(p) != 2:
            failures.append('invalid symbol binding: '+line)
            continue
        a, n = p
        if n in new_bindings and int(new_bindings[n], 16) != int(a, 16):
            failures.append('conflicting symbol binding: '+n)
        new_bindings[n] = a
    if any(new_bindings.get(n) != a for n, a in old_bindings.items()):
        failures.append('existing symbol binding changed')
    changes = [x for x in symbols if x not in old_symbols]
    for unit in units:
        issues = registry.source_issues((snapshot/unit['source']['path']).read_text())
        if issues:
            failures.append(unit['name']+': '+', '.join(issues))
        if unreviewed_options(unit['options']):
            failures.append(unit['name']+': unreviewed compiler options '+repr(unit['options']))
    return dict(status='FAIL' if failures else 'PASS', failures=failures,
                approved_input_changes=accepted,
                symbol_additions=changes,
                inventory_additions=additions,
                nonmatching_metadata_changes=nonmatching,
                note='Additions are disclosed; inventory corrections and recipe changes require exact ledger approval. Original gates, flags, layout, bindings and cases remain fixed.')


def run(snapshot, argv, log):
    with log.open('w') as out:
        start = time.monotonic()
        env = {**os.environ, 'DC_OBJ_CACHE': '0'}
        r = subprocess.run(argv, cwd=snapshot, stdin=subprocess.DEVNULL,
                           stdout=out, stderr=subprocess.STDOUT, timeout=14400, env=env)
    return dict(exit=r.returncode, seconds=round(time.monotonic()-start, 2), log=str(log))


def candidate_manifest(snapshot, baseline, units, order, ref=BASE_REF, approvals=None):
    """Explicitly adapt *expected inputs*, never original bytes or byte checks.

    New C object names necessarily replace retained object names in link order.
    The build-generated recipe is independently tied to that order by gates.py.
    Original symbols, toolchain, load sections and all old unit witnesses stay.
    """
    approvals = approved.load() if approvals is None else approvals
    ref = git(ROOT, 'rev-parse', '--verify', ref+'^{commit}').decode().strip()
    manifest = json.loads(json.dumps(baseline))
    artifact = identity(snapshot/'orig/1ST_READ.BIN')
    if artifact['sha256'] != baseline['artifact']['sha256']:
        raise ValueError('original executable differs from frozen baseline')
    adaptations = []
    for item in manifest['inputs']:
        rel = Path(item['path'])
        current = identity(snapshot/rel)
        if current['sha256'] != item['sha256']:
            if str(rel) == 'functions.txt':
                # audit_inputs already verified this against the immutable git
                # catalog. Keep that explicit obligation in standalone calls.
                integration = git(ROOT, 'show', ref+':functions.txt').decode()
                inventory_additions(integration, (snapshot/'functions.txt').read_text(),
                    int((snapshot/'BASE').read_text(), 16), artifact['size'], approvals)
                # A promoted baseline may know additional functions beyond ref.
                known = '\n'.join('F %08x %d %s' % tuple(row[:3])
                                  for row in baseline.get('functions', []))
                # Validate the two transitions separately: a reviewed boundary
                # correction to the integration inventory, then pure additions
                # (and ledgered renames) to that inventory.  Hashing the final
                # inventory directly cannot match the exact approved postimage
                # once any new entry has been added.
                inventory_additions(known, apply_inventory_renames(integration, rename_ledger()),
                                    int((snapshot/'BASE').read_text(), 16), artifact['size'],
                                    approvals, before_sha256=item['sha256'])
            elif str(rel) not in ('symbols.txt', 'objects.txt'):
                # Only exact integration bytes or an exact ledger transition
                # may change the expected recipe. Original bytes, sections,
                # toolchain and byte gates remain frozen and are rerun.
                integration = git(ROOT, 'show', ref+':'+str(rel))
                actual = (snapshot/rel).read_bytes()
                allowed = approved.allows_hashes(approvals, rel, item['sha256'], current['sha256'])
                if not allowed and (str(rel) in approved.RECIPE_INPUTS or actual != integration):
                    raise ValueError('unapproved frozen input change: '+str(rel))
            adaptations.append(dict(input=str(rel), before=item['sha256'], after=current['sha256']))
        item.update(size=current['size'], sha256=current['sha256'])
    # Older manifests predate the hook/cache input inventory. Bind them to
    # exact blobs at the frozen revision, never implicitly to integration HEAD.
    bound = {x['path'] for x in manifest['inputs']}
    for rel in approved.RECIPE_INPUTS:
        if rel in bound:
            continue
        if 'revision' not in baseline:
            if not (snapshot/rel).is_file():
                continue
            raise ValueError('missing frozen recipe origin: '+rel)
        origin = baseline['revision']
        before = (git(ROOT, 'show', origin+':'+rel)
                  if git(ROOT, 'ls-tree', origin, '--', rel).strip() else None)
        if not (snapshot/rel).is_file():
            if before is not None:
                raise ValueError('missing frozen recipe input: '+rel)
            continue
        actual = (snapshot/rel).read_bytes()
        if actual != before and not approved.allows(approvals, rel, before, actual):
            raise ValueError('unapproved frozen input change: '+rel)
        current = identity(snapshot/rel)
        manifest['inputs'].append(dict(current, path=rel))
        adaptations.append(dict(input=rel, before=None if before is None else digest(before),
                                after=current['sha256']))
    manifest['units'] = units
    manifest['artifact'] = dict(baseline['artifact'])
    manifest['link_order'] = order
    adaptations.append(dict(input='link_order', before_sha256=digest(json.dumps(baseline['link_order']).encode()),
                            after_sha256=digest(json.dumps(order).encode())))
    manifest['recipe']['link_sub'] = identity(snapshot/'build/link.sub')
    adaptations.append(dict(input='build/link.sub', before=baseline['recipe']['link_sub']['sha256'],
                            after=manifest['recipe']['link_sub']['sha256']))
    return manifest, adaptations


def preflight_snapshot(source, work, commit_revision, tests_mode, min_free=None, state_budget=None):
    """Refuse the snapshot before allocating it (tools/storage/budget.py)."""
    top = ('orig/1ST_READ.BIN', '.env', 'BASE', 'build.sh', 'Makefile', 'functions.txt',
           'sdk.txt', 'symbols.txt', 'objects.txt', 'regions.txt', 'README.md')
    if commit_revision:
        need = budget.estimate_commit_bytes(source, commit_revision,
                                            ('tests/',) if tests_mode == 'store' else ())
        need += budget.estimate_tree_bytes([ROOT/'orig/1ST_READ.BIN', ROOT/'.env'])
    else:
        folders = ('src', 'tools', 'docs', 'asm') + (('include',) if (source/'include').is_dir() else ()) \
            + (('tests',) if tests_mode == 'copy' else ())
        need = budget.estimate_tree_bytes([source/n for n in folders + top if (source/n).exists()])
    return budget.preflight(work, need, state_root=ROOT/'state', min_free=min_free, budget=state_budget)


def validate(source, work, baseline, ref=BASE_REF, commit=None, tests_mode=None, verify='full',
             retain=False, min_free=None, state_budget=None, store=None):
    """tests_mode 'store' (default; $DC_SNAPSHOT_TESTS) shares tests/ through the
    read-only fixture store, 'copy' keeps the per-run copy. retain=True removes only
    the regenerable tree copies after the verdict is written (tools/storage/retention.py)."""
    source, work = Path(source).resolve(), Path(work).resolve()
    if not any(work.is_relative_to(ROOT/'state'/owner) for owner in ('w3', 'w6')) or work == source:
        raise ValueError('validation work must be isolated under this tree state/w3/ or state/w6/')
    # A repository can contain the scratch export, but a live source cannot:
    # snapshot_tree would otherwise copy its own output recursively.
    if commit is None and work.is_relative_to(source):
        raise ValueError('live snapshot work must be outside its source tree')
    revision = git(source, 'rev-parse', '--verify', (commit or 'HEAD')+'^{commit}').decode().strip()
    requested_ref = ref
    ref = git(source, 'rev-parse', '--verify', ref+'^{commit}').decode().strip()
    approvals = approved.load()
    result = dict(worker=source.name, time_utc=datetime.now(timezone.utc).isoformat(),
                  source=str(source), source_revision=revision, snapshot_mode='committed' if commit else 'live',
                  comparison_ref=ref, requested_ref=requested_ref,
                  approved_inputs_sha256=digest(json.dumps(approvals, sort_keys=True).encode()),
                  cache_policy='disabled; fresh C and retained assembly', status='FAIL', stages={})
    tests_mode = tests_mode or default_tests_mode()
    if tests_mode not in TESTS_MODES:
        raise ValueError('tests_mode must be one of %s' % (TESTS_MODES,))
    store = (store or FixtureStore()) if tests_mode == 'store' else None
    result['tests_mode'] = tests_mode
    snapshot = work/'tree'
    work.mkdir(parents=True, exist_ok=True)
    lease = liveness.RunLease(work)
    lease.__enter__()
    try:
        return _validate_leased(source, work, baseline, ref, commit, revision, approvals, result,
                                snapshot, store, verify, retain, min_free, state_budget)
    finally:
        lease.__exit__(None, None, None)


def _validate_leased(source, work, baseline, ref, commit, revision, approvals, result,
                     snapshot, store, verify, retain, min_free, state_budget):
    try:
        result['preflight'] = preflight_snapshot(source, work, revision if commit else None,
                                                 result['tests_mode'], min_free, state_budget)
        result['snapshot'] = (snapshot_commit(source, snapshot, revision, store, verify) if commit
                              else snapshot_tree(source, snapshot, store, verify))
        if not registry.same_hash(snapshot/'orig/1ST_READ.BIN', baseline['artifact']):
            raise ValueError('original executable differs from frozen baseline')
        # Recreate generated asm boundaries from functions.txt; stale ignored
        # artifacts in a worker are never promoted to source changes.
        original_functions = (snapshot/'functions.txt').read_bytes()
        derived = snapshot/'state/w6/derived'
        derived.mkdir(parents=True)
        stage = run(snapshot, [sys.executable, 'tools/1-2-baseline/split_asm.py',
                    'orig/1ST_READ.BIN', (snapshot/'BASE').read_text().strip(), 'functions.txt', str(derived)], work/'split.log')
        result['stages']['split'] = stage
        if stage['exit'] or original_functions != (snapshot/'functions.txt').read_bytes():
            raise ValueError('derived assembly generation failed or changed function metadata')
        for path in [derived/'objects.txt', *(derived/'asm').glob('*.src')]:
            target = snapshot/path.relative_to(derived)
            if not target.is_file() or target.read_bytes() != path.read_bytes():
                shutil.copy2(path, target)
        if commit:
            result['retained_cache_inputs'] = retained_cache(snapshot)
        current, order = registry.read_units(snapshot)
        old = {u['name']: u for u in baseline['units']}
        new = [u for u in current if u['name'] not in old or u['source']['sha256'] != old[u['name']]['source']['sha256']]
        result['units'] = [u['name'] for u in new]
        result['inputs_audit'] = audit_inputs(source, snapshot, ref, new, approvals)
        result['cases_audit'] = audit_cases(source, snapshot, ref)
        if result['snapshot']['changed_during_copy']:
            raise ValueError('inputs changed during snapshot; retry in a new snapshot')
        if result['inputs_audit']['status'] != 'PASS' or result['cases_audit']['status'] != 'PASS':
            raise ValueError('input/case audit failed; see detailed audit')
        if not new:
            result['status'] = 'NO NEW UNITS'
            return result
        stage = run(snapshot, ['bash', 'build.sh'], work/'build.log')
        result['stages']['build'] = stage
        build_matches = not stage['exit'] and 'MATCH: ' in (work/'build.log').read_text()
        manifest, adaptations = candidate_manifest(snapshot, baseline, current, order, ref, approvals)
        result['manifest_adaptations'] = adaptations
        manifest_path = snapshot/'state/w6/candidate.json'
        manifest_path.parent.mkdir(parents=True, exist_ok=True)
        manifest_path.write_text(json.dumps(manifest, separators=(',', ':'))+'\n')
        command = [sys.executable, 'tools/matching/gates.py', '--baseline', str(manifest_path)]
        unit_args = [x for u in new for x in ('--unit', u['name'])]
        for name, extra in [('unit', [*unit_args, '--freeze']), ('full', ['--freeze']), ('replay', [])]:
            if name == 'full' and not build_matches:
                raise ValueError('snapshot build did not print MATCH; fresh per-unit results retained')
            report_dir = snapshot/'state/w6'/name
            stage = run(snapshot, [*command, '--work', str(report_dir), *extra], work/(name+'.log'))
            result['stages'][name] = stage
            report = json.loads((report_dir/'gates.json').read_text())
            stage['report'] = identity(report_dir/'gates.json')
            result.setdefault('per_unit', {})[name] = {
                g['gate'][5:]: g['status'] for g in report['gates'] if g['gate'].startswith('unit:')}
            if stage['exit'] or report['status'] != 'PASS':
                if name == 'unit':
                    # A batch stops at its first compile failure. Measure every
                    # candidate separately so one in-progress unit cannot hide
                    # another unit's result. Keep the failed batch report too.
                    for index, unit in enumerate(new):
                        folder = snapshot/'state/w6'/('u%d' % index)
                        item = run(snapshot, [*command, '--work', str(folder), '--unit', unit['name'], '--freeze'],
                                   work/('unit_'+unit['name']+'.log'))
                        individual = json.loads((folder/'gates.json').read_text())
                        result.setdefault('individual_unit_reports', {})[unit['name']] = dict(
                            **item, report=identity(folder/'gates.json'))
                        result['per_unit']['unit'][unit['name']] = (
                            'PASS' if not item['exit'] and individual['status'] == 'PASS' else 'FAIL')
                raise ValueError(name+' gate failed')
        result['status'] = 'PASS'
        result['registry'] = registry.generate(snapshot, json.loads(manifest_path.read_text()))['categories']
    except (OSError, ValueError, subprocess.SubprocessError, budget.BudgetError) as exc:
        result['error'] = str(exc)
    finally:
        stored = result.get('snapshot', {}).get('tests_store')
        if stored:
            # Mutation guard: the run must not have changed a shared store object.
            try:
                check = store.check_tree(snapshot/'tests', stored['key'], full=True)
            except (OSError, ValueError) as exc:
                check = dict(status='CHECK_FAILED', error=str(exc))
            result['tests_store_check'] = check
            if check['status'] in ('STORE_MUTATED', 'CHECK_FAILED'):
                result['status'] = 'FAIL'
                result['error'] = '; '.join(filter(None, [result.get('error'),
                    'fixture store object altered during the run (quarantined): '+json.dumps(check)[:2000]]))
        (work/'validation.json').write_text(json.dumps(result, indent=2)+'\n')
    if retain:
        from storage import retention
        try:
            result['retention'] = retention.retain(work, store, holder_check=False, locked=True)
        except (OSError, ValueError) as exc:
            result['retention'] = dict(status='SKIPPED', error=str(exc))
    return result


def add_storage_arguments(p):
    p.add_argument('--tests-mode', choices=TESTS_MODES,
                   help='tests/ via the read-only fixture store (default, or $DC_SNAPSHOT_TESTS) or a per-run copy')
    p.add_argument('--verify', choices=('full', 'fast'), default='full',
                   help='store object verification on reuse: full re-hash (default) or size/mode only')
    p.add_argument('--retain-after-verdict', action='store_true',
                   help='after validation.json is written, drop tree/tests and tree/asm (default: keep everything)')
    p.add_argument('--min-free', help='free bytes that must remain (default 32G or $DC_SCRATCH_MIN_FREE)')
    p.add_argument('--state-budget', help='max allocated bytes under state/ (default 160G or $DC_STATE_BUDGET; 0 = off)')


def storage_options(a):
    return dict(tests_mode=a.tests_mode, verify=a.verify, retain=a.retain_after_verdict,
                min_free=a.min_free, state_budget=a.state_budget)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('source', type=Path)
    p.add_argument('--work', type=Path, required=True)
    p.add_argument('--baseline', type=Path, default=ROOT/'docs/matching/baseline.json')
    p.add_argument('--ref', default=BASE_REF)
    p.add_argument('--commit', help='validate only tracked files at this immutable commit/ref')
    add_storage_arguments(p)
    a = p.parse_args()
    result = validate(a.source, a.work, json.loads(a.baseline.read_text()), a.ref, a.commit,
                      **storage_options(a))
    print(json.dumps({k: result.get(k) for k in ('worker', 'time_utc', 'units', 'status', 'error')}, indent=2))
    return result['status'] == 'FAIL'


if __name__ == '__main__':
    sys.exit(main())
