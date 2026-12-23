#!/usr/bin/env python3
"""Case files: tests/<file>/<function>.json, stored plain or gzip-compressed as <function>.json.gz. Stdlib only.

Every tool names a case file by its plain path (tests/<file>/<function>.json) and reads it through here,
so both forms work everywhere:
  find(path)        the file on disk: the .json when there is one (hand-written cases), else the .json.gz; None
  load(path)        its JSON;  read_bytes / read_text: its uncompressed content (a proof key hashes these
                    bytes, so a case file keeps its key when it is compressed or decompressed)
  glob(pattern)     a glob written for *.json that also finds *.json.gz, one path per case file (.json first)
  write(path, obj)  writes in the form the file already has; a new file is compressed unless compress=False.
                    The other form, when present, is removed so no stale copy stays behind
  remove / move / copy   both forms, keeping the form on disk

Compression is deterministic (level 9, mtime 0, no file name): the same JSON always gives the same bytes.

    python3 tools/casefiles.py compress [dir ...]     plain .json under tests/ (or the dirs) -> .json.gz
    python3 tools/casefiles.py decompress FILE ...    .json.gz -> .json, to edit a case file by hand
"""
import glob as _glob
import gzip
import json
import os
import sys

GZ = '.gz'
PLAIN = '.json'
COMPRESSED = PLAIN + GZ
LEVEL = 9


def plain(path):
    """The plain name of a case file: x.json for x.json or x.json.gz (same type as given: str or Path)."""
    s = os.fspath(path)
    if s.endswith(COMPRESSED):
        s = s[:-len(GZ)]
    return type(path)(s) if not isinstance(path, str) else s


def is_case(path):
    return os.fspath(path).endswith((PLAIN, COMPRESSED))


def is_compressed(path):
    return os.fspath(path).endswith(COMPRESSED)


def name(path):
    """The function a case file is for: its base name without .json or .json.gz."""
    base = os.path.basename(plain(os.fspath(path)))
    return base[:-len(PLAIN)] if base.endswith(PLAIN) else base


def forms(path):
    """(plain, compressed) paths of a case file, same type as given."""
    p = plain(path)
    s = os.fspath(p)
    return p, (type(p)(s + GZ) if not isinstance(p, str) else s + GZ)


def find(path):
    """The case file on disk for x.json or x.json.gz: x.json when it exists, else x.json.gz, else None."""
    for p in forms(path):
        if os.path.isfile(p):
            return p
    return None


def exists(path):
    return find(path) is not None


def compress(raw):
    return gzip.compress(raw, compresslevel=LEVEL, mtime=0)


def read_raw(real):
    """The uncompressed bytes of the given file exactly (no lookup of the other form)."""
    with open(real, 'rb') as f:
        data = f.read()
    return gzip.decompress(data) if is_compressed(real) else data


def read_bytes(path):
    real = find(path)
    if real is None:
        raise FileNotFoundError(2, 'No such case file', os.fspath(plain(path)))
    return read_raw(real)


def read_text(path):
    return read_bytes(path).decode('utf-8')


def load(path):
    return json.loads(read_bytes(path))


def put_raw(real, raw):
    """Writes uncompressed bytes to exactly this file, compressing for a .json.gz name (atomic replace)."""
    real = os.fspath(real)
    data = compress(raw) if is_compressed(real) else raw
    tmp = '%s.tmp%d' % (real, os.getpid())
    with open(tmp, 'wb') as f:
        f.write(data)
    os.replace(tmp, real)


def target(path, compress=None):
    """Where a write of the case file goes: the form already on disk, else compressed unless compress=False.
    An explicit compress=True/False picks the form whatever is on disk."""
    p, z = forms(path)
    if compress is None:
        if os.path.isfile(p):
            return p
        return z
    return z if compress else p


def write_bytes(path, raw, compress=None):
    real = target(path, compress)
    put_raw(real, raw)
    for other in forms(path):
        if os.fspath(other) != os.fspath(real) and os.path.isfile(other):
            os.remove(other)
    return real


def write_text(path, text, compress=None):
    return write_bytes(path, text.encode('utf-8'), compress)


def write(path, obj, indent=1, compress=None):
    """json.dump(obj, ..., indent=indent) into the case file (see target())."""
    return write_text(path, json.dumps(obj, indent=indent), compress)


def remove(path):
    """Removes both forms; True when one was there."""
    gone = False
    for p in forms(path):
        if os.path.isfile(p):
            os.remove(p)
            gone = True
    return gone


def move(src, dst):
    """Renames the case file at src (either form) to dst's name in the same form; returns the new path."""
    real = find(src)
    if real is None:
        raise FileNotFoundError(2, 'No such case file', os.fspath(plain(src)))
    p, z = forms(dst)
    new = z if is_compressed(real) else p
    os.rename(real, new)
    return new


def copy(src, dst):
    """Copies the case file at src (either form) to dst's name in the same form; returns the new path."""
    import shutil
    real = find(src)
    if real is None:
        raise FileNotFoundError(2, 'No such case file', os.fspath(plain(src)))
    p, z = forms(dst)
    new = z if is_compressed(real) else p
    shutil.copyfile(real, new)
    return new


def glob(pattern, recursive=False):
    """glob.glob for a pattern ending in .json, also matching .json.gz; one path per case file, the plain
    form first when both exist; sorted."""
    pattern = os.fspath(pattern)
    if not pattern.endswith(PLAIN):
        raise ValueError('case-file pattern must end in .json: %s' % pattern)
    found = {}
    for p in _glob.glob(pattern + GZ, recursive=recursive) + _glob.glob(pattern, recursive=recursive):
        found[plain(p)] = p                       # the plain form, globbed last, wins
    return sorted(found.values())


def path_glob(folder, pattern):
    """Path.glob(pattern) in folder for a pattern ending in .json, also matching .json.gz (see glob())."""
    from pathlib import Path
    folder = Path(folder)
    if not pattern.endswith(PLAIN):
        raise ValueError('case-file pattern must end in .json: %s' % pattern)
    found = {}
    for p in list(folder.glob(pattern + GZ)) + list(folder.glob(pattern)):
        found[plain(str(p))] = p
    return sorted(found.values())


def compress_tree(dirs, verbose=False):
    """Every plain .json case file below dirs -> .json.gz (deterministic); a .json.gz already there is
    replaced by the plain file's content (the plain form is the one tools read). Returns (files, raw, packed)."""
    n = raw_total = packed_total = 0
    for d in dirs:
        for real in sorted(_glob.glob(os.path.join(d, '**', '*' + PLAIN), recursive=True)):
            if not os.path.isfile(real):
                continue
            with open(real, 'rb') as f:
                raw = f.read()
            json.loads(raw)                             # only valid JSON is compressed: a broken file stays visible
            z = real + GZ
            put_raw(z, raw)
            if read_raw(z) != raw:
                raise RuntimeError('round trip failed: %s' % z)
            os.remove(real)
            n += 1
            raw_total += len(raw)
            packed_total += os.path.getsize(z)
            if verbose:
                print(z)
    return n, raw_total, packed_total


def main(argv):
    if len(argv) < 2 or argv[1] not in ('compress', 'decompress'):
        sys.exit(__doc__)
    if argv[1] == 'compress':
        dirs = argv[2:] or ['tests']
        n, raw, packed = compress_tree(dirs, '-v' in argv)
        print('%d case files compressed: %.1f MB -> %.1f MB' % (n, raw / 1e6, packed / 1e6))
        return
    for f in argv[2:]:
        if not is_compressed(f):
            sys.exit('not a .json.gz case file: %s' % f)
        raw = read_raw(f)
        put_raw(plain(f), raw)
        os.remove(f)
        print(plain(f))


if __name__ == '__main__':
    main(sys.argv)
