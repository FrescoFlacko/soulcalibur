#!/usr/bin/env python3
"""make_inventory.py: write functions.txt, symbols.txt and sdk.txt from the boundary analysis. Stdlib only.

    make_inventory.py <image> <base hex> <boundaries.json> <names.json> <regions.txt> [--out DIR] [--check]

boundaries.json comes from find_functions.py and names.json from name_sdk.py. regions.txt lists the memory
map, one "<lo> <hi> <kind> <text>" per line, kind being startup, game, sdk, data, libdata, zero or tail.

functions.txt  "F <addr> <size> <name>": a function with its literal pools, without the padding after it;
               "D <addr> <size> <name>": everything that is not a function.
symbols.txt    "0<addr> <name>": every function, D entry and data address a literal pool refers to.
sdk.txt        "range <lo> <hi>" of the startup and library code and the library data.

This makes the day-one inventory. After that functions.txt and symbols.txt are edited by hand (renames, new
data boundaries), and --check is the part to keep running: it reads the committed files and fails unless
  - entries are sorted, inside the image, and do not overlap;
  - every byte outside an entry is padding (0009, 0900 or zero, fewer than 32 bytes);
  - each address has one name and each name one address, in and across the two files.
"""
import collections
import json
import os
import re
import sys

M = 0x1FFFFFFF


def regions(path):
    out = []
    for line in open(path):
        p = line.split('#')[0].split(None, 3)
        if p:
            out.append((int(p[0], 16), int(p[1], 16), p[2]))
    for a, b in zip(out, out[1:]):
        if a[1] != b[0]:
            sys.exit('regions: gap or overlap at %08x' % a[1])
    return out


def check(image, base, root):
    data = open(image, 'rb').read()
    end, at, errors = base + len(data), base, []
    by_name, by_addr = {}, {}
    count, size = collections.Counter(), collections.Counter()

    def bind(addr, name, where):
        for table, k, v in ((by_name, name, addr), (by_addr, addr, name)):
            if table.setdefault(k, v) != v:
                errors.append('%s: %08x %s conflicts with %s' % (
                    where, addr, name, table[k] if isinstance(table[k], str) else '%08x' % table[k]))
    for n, line in enumerate(open(os.path.join(root, 'functions.txt')), 1):
        p = line.split()
        if len(p) != 4 or p[0] not in 'FD':
            errors.append('functions.txt:%d: malformed' % n)
            continue
        a, s = int(p[1], 16), int(p[2])
        if a < at or a + s > end:
            errors.append('functions.txt:%d: %08x overlaps the entry before it or leaves the image' % (n, a))
        gap = data[at - base:a - base]
        if len(gap) >= 32 or len(gap) % 2 or any(gap[i:i + 2] not in (b'\t\0', b'\0\t', b'\0\0') for i in range(0, len(gap), 2)):
            errors.append('functions.txt:%d: %d bytes before %08x are not padding' % (n, len(gap), a))
        size['pad'] += len(gap)
        count[p[0]] += 1
        size[p[0]] += s
        at = a + s
        bind(a, p[3], 'functions.txt')
    if at != end:
        errors.append('functions.txt ends at %08x, the image at %08x' % (at, end))
    seen = set()
    for n, line in enumerate(open(os.path.join(root, 'symbols.txt')), 1):
        p = line.split()
        if not p or p[0].startswith('#'):
            continue
        a = int(p[0], 16)
        if a in seen:
            errors.append('symbols.txt:%d: %08x listed twice' % (n, a))
        seen.add(a)
        bind(a, p[1], 'symbols.txt:%d' % n)
    for e in errors[:40]:
        print('[ERROR] ' + e)
    print('%d functions (%d bytes), %d data entries (%d bytes), %d bytes of padding: %d of %d bytes covered; '
          '%d symbols; %d errors' % (count['F'], size['F'], count['D'], size['D'], size['pad'],
                                    size['F'] + size['D'] + size['pad'], len(data), len(seen), len(errors)))
    return not errors


def main():
    args = sys.argv[1:]
    out = '.'
    if '--out' in args:
        i = args.index('--out')
        out = args[i + 1]
        del args[i:i + 2]
    if '--check' in args:
        args.remove('--check')
        sys.exit(0 if check(args[0], int(args[1], 16), out) else 1)
    image, base, boundaries, names, regfile = args
    base = int(base, 16)
    J, N, R = json.load(open(boundaries)), json.load(open(names)), regions(regfile)
    funcs = [(x['start'], x['end']) for x in J['functions']]
    entries = [(a, b - a, 'F') for a, b in funcs]
    code = [(lo, hi) for lo, hi, k in R if k in ('startup', 'game', 'sdk')]
    for lo, hi, k in R:
        if k in ('data', 'libdata', 'zero', 'tail'):
            entries.append((lo, hi - lo, 'D'))
    entries += [(a, n, 'D') for a, n in J.get('data', [])]
    entries.sort()
    name = {}
    used = set()
    for a, n in sorted((int(a, 16), v[0]) for a, v in N['functions'].items()):
        name[a] = n
        used.add(n)
    for a, s, k in entries:
        name.setdefault(a, ('FUN_%08x' if k == 'F' else 'data_%08x') % a)
    with open(os.path.join(out, 'functions.txt'), 'w') as f:
        for a, s, k in entries:
            f.write('%s %08x %d %s\n' % (k, a, s, name[a]))
    # data: named by the library match, else data_<addr>; addresses are the cached view
    inside = lambda a: any(lo <= a < hi for lo, hi in code)
    for v in J['refs']:
        a = v & M | base & ~M
        if a not in name and not inside(a) and a >= base:
            name[a] = 'data_%08x' % a
    for a, n in N['data'].items():
        a = int(a, 16)
        if n not in used and not inside(a) and not any(a == e[0] for e in entries):
            name[a] = n
            used.add(n)
    with open(os.path.join(out, 'symbols.txt'), 'w') as f:
        for a in sorted(name):
            f.write('0%08x %s\n' % (a, name[a]))
    with open(os.path.join(out, 'sdk.txt'), 'w') as f:
        f.write('# Startup code, SDK libraries and C runtime; everything else is game code or game data.\n')
        for lo, hi, k in R:
            if k in ('startup', 'sdk', 'libdata'):
                f.write('range %08x %08x\n' % (lo, hi))
    sys.exit(0 if check(image, base, out) else 1)


if __name__ == '__main__':
    main()
