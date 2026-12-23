#!/usr/bin/env python3
"""Immutable, content-keyed fixture store for snapshot inputs that a run only reads.

Layout under the store root (default state/fixture-store, or
$DC_FIXTURE_STORE):

  objects/<aa>/<sha256>.r   file bytes, mode 0444 (a 0755 source file -> <sha256>.x, 0555)
  trees/<kk>/<key>.json     canonical tree manifest, mode 0444; key = sha256(manifest bytes)
  tmp/                      private staging; every publish is tmp + os.link (atomic, no clobber)
  quarantine/               objects found altered (never reused)

A tree manifest is {"schema": 1, "entries": [[relpath, mode, size, sha256], ...]},
mode normalized to git's 0644/0755, sorted by relpath, serialized with sort_keys and compact separators. The key is the
SHA-256 of exactly those bytes, so the key IS the manifest hash; a receipt that
records it pins the exact (relpath, mode, size, content) set.

A snapshot materializes a tree as a private directory hierarchy (normal 0755 dirs
owned by the run) whose files are hard links to read-only store objects. This
replaces snapshot_tree's "actual copies, never hardlinks" rule with the same
intent: the snapshot can never observe a later edit of the source (objects are new
inodes written by the store, never the source's inodes), and no writable inode is
shared. Writing through a link fails with EACCES (0444). Replacing or adding a file
only changes the run's private directory. The remaining hole -- a process that
chmods a store object and writes it -- is caught by check_tree() after the run
(and by full verification before reuse), which quarantines the object and fails
the run. If a link cannot be made (EXDEV, EMLINK, EPERM) the file is a private
read-only copy and the receipt says so.

Verification tradeoff (verify_object): 'fast' checks type, size and that no write
bit is set (stat only); it misses an object that was chmod'ed, rewritten with the
same size and chmod'ed back. 'full' also re-hashes the bytes, which costs one read
of the tree (~0.8 GB for tests/, about a second from page cache, several seconds
cold). Snapshots use 'full' by default; 'fast' is available for bulk tooling.
"""
import errno
import hashlib
import json
import os
from pathlib import Path
import stat
import uuid

SCHEMA = 1
DEFAULT_ROOT = Path(__file__).resolve().parents[2]/'state/fixture-store'
READ_ONLY = 0o444
READ_ONLY_EXEC = 0o555
LINK_FALLBACK = (errno.EXDEV, errno.EMLINK, errno.EPERM, errno.EACCES)


class StoreError(ValueError):
    pass


def default_root():
    return Path(os.environ.get('DC_FIXTURE_STORE') or DEFAULT_ROOT)


def sha256_bytes(data):
    return hashlib.sha256(data).hexdigest()


def sha256_file(path):
    h = hashlib.sha256()
    fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW)
    with os.fdopen(fd, 'rb') as f:
        for block in iter(lambda: f.read(1 << 20), b''):
            h.update(block)
    return h.hexdigest()


def file_mode(mode):
    """Git's two file modes: 0755 when any execute bit is set, else 0644.

    Manifest identity must not depend on the read-only bits the store itself sets,
    so a materialized tree (0444/0555 links) has the same key as its source."""
    return 0o755 if int(mode) & 0o111 else 0o644


def canonical_manifest(entries):
    rows = sorted([str(r), file_mode(m), int(s), str(h)] for r, m, s, h in entries)
    for rel, _, _, _ in rows:
        p = Path(rel)
        if p.is_absolute() or '..' in p.parts or rel in ('', '.') or p.parts[0] == '.':
            raise StoreError('unsafe manifest path: %r' % rel)
    if len({r[0] for r in rows}) != len(rows):
        raise StoreError('duplicate manifest path')
    return json.dumps(dict(schema=SCHEMA, entries=rows), sort_keys=True,
                      separators=(',', ':')).encode()


def manifest_key(entries):
    return sha256_bytes(canonical_manifest(entries))


class FixtureStore:
    def __init__(self, root=None):
        self.root = Path(root) if root is not None else default_root()

    # -- layout -------------------------------------------------------------
    def _dirs(self):
        for name in ('objects', 'trees', 'tmp', 'quarantine'):
            (self.root/name).mkdir(parents=True, exist_ok=True)

    def object_path(self, sha, executable=False):
        if len(sha) != 64 or any(c not in '0123456789abcdef' for c in sha):
            raise StoreError('bad object id: %r' % sha)
        return self.root/'objects'/sha[:2]/('%s.%s' % (sha, 'x' if executable else 'r'))

    def manifest_path(self, key):
        if len(key) != 64 or any(c not in '0123456789abcdef' for c in key):
            raise StoreError('bad tree key: %r' % key)
        return self.root/'trees'/key[:2]/(key+'.json')

    def _publish(self, data, final, mode):
        """Write data to tmp, make it read-only, link it into place without clobbering."""
        self._dirs()
        final.parent.mkdir(parents=True, exist_ok=True)
        tmp = self.root/'tmp'/uuid.uuid4().hex
        fd = os.open(tmp, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600)
        try:
            with os.fdopen(fd, 'wb') as f:
                f.write(data)
                f.flush()
                os.fsync(f.fileno())
                os.fchmod(f.fileno(), mode)
            try:
                os.link(tmp, final)
                return True
            except FileExistsError:
                return False
        finally:
            try:
                os.unlink(tmp)
            except FileNotFoundError:
                pass

    # -- objects ------------------------------------------------------------
    def verify_object(self, path, sha, size, full=True):
        try:
            st = os.lstat(path)
        except FileNotFoundError:
            raise StoreError('store object missing: '+str(path)) from None
        if not stat.S_ISREG(st.st_mode):
            raise StoreError('store object is not a regular file: '+str(path))
        if st.st_mode & 0o222:
            raise StoreError('store object is writable (altered?): '+str(path))
        if st.st_size != size:
            raise StoreError('store object size changed: '+str(path))
        if full and sha256_file(path) != sha:
            raise StoreError('store object content changed: '+str(path))
        return st

    def put_bytes(self, data, executable=False, verify='full'):
        """Return (object path, created). Existing objects are verified, not trusted."""
        sha = sha256_bytes(data)
        final = self.object_path(sha, executable)
        if final.exists() or final.is_symlink():
            try:
                self.verify_object(final, sha, len(data), full=(verify == 'full'))
                return final, False
            except StoreError:
                self.quarantine(final, 'failed verification on reuse')
        created = self._publish(data, final, READ_ONLY_EXEC if executable else READ_ONLY)
        if not created:  # a concurrent writer published it first
            self.verify_object(final, sha, len(data), full=True)
        return final, created

    def quarantine(self, path, reason):
        self._dirs()
        target = self.root/'quarantine'/('%s.%s' % (Path(path).name, uuid.uuid4().hex))
        try:
            os.rename(path, target)
        except FileNotFoundError:
            return None
        with open(str(target)+'.reason', 'w') as f:
            f.write(reason+'\n')
        return target

    # -- manifests ----------------------------------------------------------
    def put_manifest(self, entries):
        data = canonical_manifest(entries)
        key = sha256_bytes(data)
        path = self.manifest_path(key)
        if not path.exists():
            self._publish(data, path, READ_ONLY)
        self.load_manifest(key)
        return key, path

    def load_manifest(self, key):
        path = self.manifest_path(key)
        fd = os.open(path, os.O_RDONLY | os.O_NOFOLLOW)
        with os.fdopen(fd, 'rb') as f:
            data = f.read()
        if sha256_bytes(data) != key:
            raise StoreError('tree manifest does not hash to its key: '+key)
        doc = json.loads(data)
        if doc.get('schema') != SCHEMA:
            raise StoreError('unknown tree manifest schema')
        return [tuple(e) for e in doc['entries']]

    def has_tree(self, key):
        try:
            self.load_manifest(key)
            return True
        except (OSError, StoreError, ValueError):
            return False

    # -- materialization ----------------------------------------------------
    def _place(self, obj, target, data_if_copy=None):
        """Hard-link an object into a private snapshot directory; private copy on failure."""
        target.parent.mkdir(parents=True, exist_ok=True)
        try:
            os.link(obj, target, follow_symlinks=False)
            return 'link'
        except OSError as exc:
            if exc.errno not in LINK_FALLBACK:
                raise
        data = data_if_copy if data_if_copy is not None else Path(obj).read_bytes()
        fd = os.open(target, os.O_WRONLY | os.O_CREAT | os.O_EXCL | os.O_NOFOLLOW, 0o600)
        with os.fdopen(fd, 'wb') as f:
            f.write(data)
            os.fchmod(f.fileno(), os.stat(obj).st_mode & 0o777)
        return 'copy'

    def add_files(self, items, destination, verify='full'):
        """items: iterable of (relpath, mode, data). Store each, place it under destination.

        Returns (manifest entries, counters). The destination must not contain the paths.
        """
        destination = Path(destination)
        entries, counts = [], dict(files=0, bytes=0, objects_created=0, linked=0, copied=0)
        for rel, mode, data in items:
            executable = bool(mode & 0o111)
            obj, created = self.put_bytes(data, executable, verify)
            how = self._place(obj, destination/rel, data)
            entries.append((str(rel), mode & 0o777, len(data), sha256_bytes(data)))
            counts['files'] += 1
            counts['bytes'] += len(data)
            counts['objects_created'] += created
            counts['linked' if how == 'link' else 'copied'] += 1
        return entries, counts

    def receipt(self, entries, counts, verify):
        key, path = self.put_manifest(entries)
        return dict(mode='fixture-store', store=str(self.root), key=key, manifest_sha256=key,
                    manifest_path=str(path), verify=verify,
                    materialized='read-only hard links to store objects (private copies on link failure)',
                    **counts)

    def materialize(self, key, destination, verify='full'):
        """Rebuild a stored tree under destination (which must not exist)."""
        destination = Path(destination)
        if destination.exists() or destination.is_symlink():
            raise StoreError('materialize destination exists: '+str(destination))
        destination.mkdir(parents=True)
        counts = dict(files=0, bytes=0, objects_created=0, linked=0, copied=0)
        for rel, mode, size, sha in self.load_manifest(key):
            obj = self.object_path(sha, bool(mode & 0o111))
            self.verify_object(obj, sha, size, full=(verify == 'full'))
            how = self._place(obj, destination/rel)
            counts['files'] += 1
            counts['bytes'] += size
            counts['linked' if how == 'link' else 'copied'] += 1
        return dict(mode='fixture-store', store=str(self.root), key=key, manifest_sha256=key,
                    manifest_path=str(self.manifest_path(key)), verify=verify, **counts)

    def check_tree(self, destination, key, full=True):
        """Post-run mutation guard for a materialized tree.

        UNCHANGED       every manifest path is still the store object (or an intact private copy)
        PRIVATE_CHANGES the run added/removed/replaced directory entries in its own tree;
                        store objects are intact (equivalent to a per-run copy being edited)
        STORE_MUTATED   a shared store object changed (mode/size/content); it is quarantined
        """
        destination = Path(destination)
        entries = self.load_manifest(key)
        expected = {rel: (mode, size, sha) for rel, mode, size, sha in entries}
        present = {}
        for dirpath, dirs, files in os.walk(destination):
            for n in files + [d for d in dirs if os.path.islink(os.path.join(dirpath, d))]:
                p = Path(dirpath)/n
                present[str(p.relative_to(destination))] = p
        added = sorted(set(present)-set(expected))
        missing = sorted(set(expected)-set(present))
        replaced, mutated = [], []
        for rel in sorted(set(expected) & set(present)):
            mode, size, sha = expected[rel]
            obj = self.object_path(sha, bool(mode & 0o111))
            st = os.lstat(present[rel])
            try:
                ost = os.lstat(obj)
            except FileNotFoundError:
                ost = None
            if ost is not None and (st.st_dev, st.st_ino) == (ost.st_dev, ost.st_ino):
                try:
                    self.verify_object(obj, sha, size, full=full)
                except StoreError as exc:
                    mutated.append(dict(path=rel, object=str(obj), error=str(exc)))
            elif not stat.S_ISREG(st.st_mode) or st.st_size != size or (
                    full and sha256_file(present[rel]) != sha):
                replaced.append(rel)
        for m in mutated:
            self.quarantine(m['object'], 'altered during a run: '+str(destination/m['path']))
        status = 'STORE_MUTATED' if mutated else (
            'PRIVATE_CHANGES' if added or missing or replaced else 'UNCHANGED')
        return dict(status=status, key=key, full=full, added=added[:100], missing=missing[:100],
                    replaced=replaced[:100], store_mutated=mutated[:100],
                    counts=dict(added=len(added), missing=len(missing), replaced=len(replaced),
                                store_mutated=len(mutated)))


def ingest_live_dir(store, source, destination, skip=lambda p: '__pycache__' in p.parts, verify='full'):
    """snapshot_tree semantics for one folder, through the store.

    Same file selection and symlink refusal as validate.snapshot_tree; each source
    file is read once, and a size/mtime change during the read is reported.
    """
    source, destination = Path(source), Path(destination)
    changed = []

    def items():
        for path in sorted(source.rglob('*')):
            if skip(path) or not path.is_file():
                continue
            if path.is_symlink():
                raise ValueError('snapshot refuses symlink: '+str(path))
            before = path.stat()
            data = path.read_bytes()
            after = path.stat()
            if (before.st_size, before.st_mtime_ns) != (after.st_size, after.st_mtime_ns) or len(data) != after.st_size:
                changed.append(path)
            yield path.relative_to(source), after.st_mode & 0o777, data

    entries, counts = store.add_files(items(), destination, verify)
    return entries, counts, changed
