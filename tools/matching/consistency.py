#!/usr/bin/env python3
"""consistency.py: src/ and functions.txt agree about the C. Run from the repo root; exit 1 when they do not.

  defined twice    a listed function has C in more than one file
  outside unit     a unit defines a listed function whose address is not in its @unit range
  missing in unit  a unit covers a listed function but has no C for it
  unknown address  a unit defines FUN_<address> or data_<address> under an address functions.txt does not list
  no unit header   a .c file under src/ whose first line is not an @unit header: the build ignores it
"""
import os
import re
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[1]))
import toolpath  # noqa: E402,F401
import srcpaths  # noqa: E402

ROOT = Path(__file__).resolve().parents[2]
DEF = re.compile(r'^(?!(?:extern|typedef|struct|union|enum)\b)[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{]*\)\s*\{', re.M)


def code(path):
    return re.sub(r'/\*.*?\*/', lambda m: re.sub(r'[^\n]', ' ', m[0]), path.read_text(errors='replace'), flags=re.S)


def definitions(root=ROOT):
    """{function: [file stem, ...]} of the C under src/."""
    out = {}
    for path in srcpaths.c_files(root):
        for name in dict.fromkeys(DEF.findall(code(path))):
            out.setdefault(name, []).append(path.stem)
    return out


def survey(root=ROOT):
    listed = {}
    for line in (root/'functions.txt').read_text().splitlines():
        p = line.split()
        if p and p[0] == 'F':
            listed[p[3]] = int(p[1], 16)
    found = {k: [] for k in ('defined twice', 'outside unit', 'missing in unit', 'unknown address', 'no unit header')}
    defs = definitions(root)
    for name, stems in sorted(defs.items()):
        if name in listed and len(stems) > 1:
            found['defined twice'].append('%s (%s)' % (name, ', '.join(stems)))
        if name not in listed and re.fullmatch(r'(FUN|data)_[0-9a-f]{8}', name):
            found['unknown address'].append('%s (%s)' % (name, ', '.join(stems)))
    for path in srcpaths.c_files(root):
        with path.open(errors='replace') as f:
            head = re.match(r'/\*\s*@unit\s+([0-9a-fA-F]{8})-([0-9a-fA-F]{8})', f.readline())
        if not head:
            found['no unit header'].append(path.relative_to(root).as_posix())
            continue
        lo, hi = int(head[1], 16), int(head[2], 16)
        mine = {n for n, stems in defs.items() if path.stem in stems}
        found['outside unit'] += ['%s (%s)' % (n, path.stem) for n in sorted(mine) if n in listed and not lo <= listed[n] < hi]
        found['missing in unit'] += ['%s (%s)' % (n, path.stem) for n, a in listed.items() if lo <= a < hi and n not in mine]
    return found


def main():
    found = survey()
    for kind, rows in found.items():
        print('%-16s %4d  %s' % (kind, len(rows), ', '.join(rows[:6])))
    total = sum(map(len, found.values()))
    print('consistent' if not total else '%d out of step' % total)
    return 1 if total else 0


if __name__ == '__main__':
    os.chdir(ROOT)
    sys.exit(main())
