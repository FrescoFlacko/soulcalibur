"""srcpaths.py: where the C sources and headers live. Stdlib only.

C files may sit in any folder under src/ (src/game/actor/foo.c, src/sdk/kamui2/bar.c). A file is
still known by its stem alone: build/obj/c_<stem>.obj, tests/<stem>/, the unit keys of
docs/matching/baseline.json. So two .c files under src/ with one stem are an error, wherever they
sit (fail closed: DuplicateStem). Headers live in include/ or anywhere under src/; SHC searches
both (-include=include,src) and a quoted #include also searches the including file's folder.

    c_files(root)          every .c under src/, sorted by file name (the flat src/*.c order)
    c_file_paths(root)     the same as strings, for code that used glob.glob('src/*.c')
    index(root)            {stem: path}
    source(stem, root)     the path of one stem's .c, or None
    source_rel(stem, root) the same as a root-relative string, 'src/<stem>.c' when there is none
    unit_files(root)       the .c files whose first line is an @unit header
    header_files(root)     every .h under include/ and src/
    patch_path(name, source, root)   an @patch file: next to its .c first, then src/
    in_src(path, root)     whether a path lies under src/
"""
from pathlib import Path
import re

SRC = 'src'
INCLUDE = 'include'
# Header search folders, in SHC's -include order (build.sh, matching gates/core).
INCLUDE_DIRS = (INCLUDE, SRC)
INCLUDE_FLAG = '-include=' + ','.join(INCLUDE_DIRS)
# SHC rejects some characters (hyphens) in a source path; keep nested folders to C-identifier
# characters so `src\game\actor\foo.c` reaches shc.exe unchanged.
FOLDER_NAME = re.compile(r'[A-Za-z0-9_]+')


class DuplicateStem(ValueError):
    pass


def _skip(rel):
    """Hidden folders (editor/VCS state) are never sources."""
    return any(part.startswith('.') for part in rel.parts[:-1])


def c_files(root='.', check=True):
    """Every .c file under <root>/src, recursively, as <root>/src/... paths sorted by file name
    (then path), which is the order sorted(Path('src').glob('*.c')) gave for a flat src/."""
    base = Path(root) / SRC
    if not base.is_dir():
        return []
    files = [p for p in base.rglob('*.c') if p.is_file() and not _skip(p.relative_to(base))]
    files.sort(key=lambda p: (p.name, str(p)))
    if check:
        index(root, files=files)
    return files


def c_file_paths(root='.'):
    """c_files() as strings ('src/game/actor/foo.c'): a drop-in for glob.glob('src/*.c')."""
    return [str(p) for p in c_files(root)]


def index(root='.', files=None):
    """{stem: path} for every .c under src/; raises DuplicateStem when two share a stem."""
    out = {}
    for p in (c_files(root, check=False) if files is None else files):
        if p.stem in out:
            raise DuplicateStem('two C files under %s/ share the stem %r: %s and %s (a stem names '
                                'build/obj/c_<stem>.obj and tests/<stem>/: rename one)'
                                % (SRC, p.stem, out[p.stem], p))
        out[p.stem] = p
    return out


def source(stem, root='.'):
    """The .c file named <stem> anywhere under src/, or None."""
    return index(root).get(stem)


def source_rel(stem, root='.'):
    """source() as a root-relative POSIX string ('src/game/actor/foo.c'); 'src/<stem>.c' when absent."""
    p = source(stem, root)
    return (p.relative_to(root).as_posix() if p is not None else '%s/%s.c' % (SRC, stem))


def is_unit(path):
    try:
        with open(path, errors='replace') as f:
            return '@unit' in f.readline()
    except OSError:
        return False


def unit_files(root='.'):
    return [p for p in c_files(root) if is_unit(p)]


def header_files(root='.'):
    out = []
    for folder in INCLUDE_DIRS:
        base = Path(root) / folder
        if base.is_dir():
            out += sorted(p for p in base.rglob('*.h') if p.is_file() and not _skip(p.relative_to(base)))
    return out


def in_src(path, root='.'):
    """Whether path lies anywhere under <root>/src (a unit or Equivalent C file, not a candidate)."""
    try:
        Path(path).resolve().relative_to((Path(root) / SRC).resolve())
        return True
    except ValueError:
        return False


def check_folders(path, root='.'):
    """Raise ValueError when a nested source folder name is not plain identifier characters."""
    rel = Path(path).resolve().relative_to((Path(root) / SRC).resolve())
    for part in rel.parts[:-1]:
        if not FOLDER_NAME.fullmatch(part):
            raise ValueError('source folder %r in %s: use letters, digits and _ only (SHC)' % (part, path))


def patch_path(name, source_file=None, root='.'):
    """Resolve an @patch file name: next to its .c file first, then src/. Two different files
    by that name in both places is ambiguous (ValueError). None when neither exists."""
    base = Path(root) / SRC
    candidates = []
    if source_file is not None:
        candidates.append(Path(source_file).parent / name)
    candidates.append(base / name)
    found = []
    for c in candidates:
        if c.is_file() and all(c.resolve() != f.resolve() for f in found):
            found.append(c)
    if len(found) > 1:
        raise ValueError('@patch %s is ambiguous: %s and %s' % (name, found[0], found[1]))
    return found[0] if found else None
