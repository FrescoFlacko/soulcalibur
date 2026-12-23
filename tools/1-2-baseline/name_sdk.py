#!/usr/bin/env python3
"""name_sdk.py: name the bundled SDK and runtime code of this executable. Stdlib only.

    name_sdk.py --image 1ST_READ.BIN --code lo-hi[,lo-hi...] --functions boundaries.json --ranges lo-hi[,...]
                --sdk-link DIR [--decomp LABEL=REPO[,LABEL=REPO...]] --out names.json

Compares every function in the SDK ranges with (a) the linked Katana libraries (DIR/*.elf + *.map) and
(b) our own finished decompilations (REPO/functions.txt + 1ST_READ.BIN). Each side is reduced to the
instruction sequence control flow reaches, with pc-relative displacements masked, plus its references:
bsr/jsr/jmp targets and pool pointers by position, and pool constants that are not pointers.

A short routine has many twins (a one-line getter matches dozens of others), so an instruction match alone
names nothing below MIN_ALONE instructions. References settle those: when A is matched to library function
A', the function A calls at instruction i is the function A' calls at i. Votes come from accepted matches only,
and a referenced function takes the name only if its own instructions agree. Pool pointers to data get the
library's data name the same way. One name goes to one address and one address gets one name; a tie names
nothing and is listed under "ambiguous".
"""
import collections
import difflib
import glob
import json
import os
import re
import struct
import sys
from concurrent.futures import ProcessPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
from find_functions import Finder, Image, M, trace  # noqa: E402

MIN_ALONE = 14          # instructions an unsupported exact match needs
NEAR = 0.88             # instruction ratio of a near match, only for functions of NEAR_MIN instructions
NEAR_MIN = 30
CALLED_NEAR = 0.8       # ratio at which a function named by its caller is still the same routine


def canon(im, t, isptr):
    """(normalized instructions, {index: (kind, target)}, {index: constant}) of a trace, in address order.
    A pool load is the same instruction whatever it loads: agree() compares the values."""
    ops, refs, consts = [], {}, {}
    for i, a in enumerate(sorted(x for x in t.code if x >= t.start)):
        w, n = im.h(a), im.h(a) >> 12
        if n == 0xD:
            p = (a & ~3) + 4 + (w & 255) * 4
            v = im.l(p)
            if isptr(v):
                refs[i] = ('p', v & M if v >> 24 in (0x8C, 0x0C, 0xAC) else v)
            else:
                consts[i] = v
            ops.append(w & 0xFF00)
        elif n == 9:
            ops.append((w & 0xFF00, im.h(a + 4 + (w & 255) * 2)))
        elif w >> 8 == 0xC7:
            ops.append(0xC700)
        elif n in (0xA, 0xB):
            d = w & 0xFFF
            tgt = a + 4 + 2 * (d - 4096 if d & 2048 else d)
            if n == 0xB or tgt not in t.code:
                refs[i] = ('c', tgt)
            ops.append(w & 0xF000)
        elif w == 9:
            ops.append(9)
        else:
            ops.append(w)
    return ops, refs, consts


def agree(ours, theirs, i, j, image_end):
    """Can our pool load i and the library's pool load j hold the same thing? The maps of the linked libraries leave out
    static data, so a value there that is no known symbol but lies inside the image (linked at 0) may be a pointer."""
    a, b = ours[2].get(i), theirs[5].get(j)
    if a is None:
        return b is None or 0 < b < image_end
    return a == b if b is not None else theirs[4].get(j, ('p', None))[1] == a


def similarity(ours, theirs, image_end):
    """1.0 for the same instructions and pool values, else their ratio with each wrong pool value counted as a difference."""
    x, y = ours[0], theirs[3]
    if x == y:
        pairs, same = [(i, i) for i in range(len(x))], 2 * len(x)
    else:
        blocks = difflib.SequenceMatcher(None, x, y, autojunk=False).get_matching_blocks()
        pairs = [(i + d, j + d) for i, j, n in blocks for d in range(n)]
        same = 2 * len(pairs)
    same -= 2 * sum(not agree(ours, theirs, i, j, image_end) for i, j in pairs)
    return same / (len(x) + len(y))


def corpus(job):
    """label, [(label, name, address, ops, refs, consts)], {address: symbol name}, end of an image linked at 0 (else 0)"""
    label, kind, path = job
    out, end = [], 0
    if kind == 'elf':
        f = open(path, 'rb').read()
        ph, = struct.unpack_from('<I', f, 28)
        pe, pn = struct.unpack_from('<HH', f, 42)
        seg = [struct.unpack_from('<8I', f, ph + i * pe) for i in range(pn)]
        end = max(s[2] + s[4] for s in seg)
        img = bytearray(end + 16)
        for _, off, va, _, fs, *_ in seg:
            img[va:va + fs] = f[off:off + fs]
        syms = {}
        for line in open(path[:-3] + 'map', errors='replace'):
            m = re.match(r"\s*(\S+)\s+H'([0-9A-F]{8})\s+(ENT|DAT)", line)
            if m:
                syms.setdefault(int(m[2], 16), m[1])
        # Ninja and Shinobi keep most of their code in the second segment. A segment is code when it has an rts per KB.
        code = []
        for _, _, va, _, fs, *_ in seg:
            words = struct.unpack_from('<%dH' % (fs // 2), img, va)
            if words.count(0x000B) * 1024 > fs:
                code.append((va, va + fs))
        in_code = lambda v: any(lo <= v < hi for lo, hi in code)
        im = Image(bytes(img), 0, code)
        im.ptr = lambda v: v if v > 0 and in_code(v) and not v & 1 and v in syms else 0
        isptr = lambda v: v in syms and v > 255
        ents = [a for a in syms if in_code(a) and not a & 1 and im.h(a) not in (0,)]
        fd = Finder(im, [('start', a) for a in ents])
        fd.run()
        starts = fd.why
    else:
        data = open(path + '/1ST_READ.BIN', 'rb').read()
        syms, code = {}, []
        for line in open(path + '/functions.txt'):
            p = line.split()
            if p and p[0] in 'FD' and len(p) > 3:
                syms[int(p[1], 16) & M] = p[3]
                if p[0] == 'F':
                    code.append((int(p[1], 16) & M, int(p[2])))
        for extra in ('symbols.txt', 'globals.txt'):
            if os.path.exists(path + '/' + extra):
                for line in open(path + '/' + extra):
                    p = line.split()
                    if len(p) >= 2 and re.fullmatch(r'[0-9A-Fa-f]{8,9}', p[0]):
                        syms.setdefault(int(p[0], 16) & M, p[1])
        code.sort()
        rng, lo, hi = [], code[0][0], code[0][0]
        for a, s in code:
            if a - hi > 1024:
                rng.append((lo, hi + 4 & ~3))
                lo = a
            hi = max(hi, a + s)
        rng.append((lo, hi + 4 & ~3))
        im = Image(data, 0x0C010000, rng)
        starts = {a: 'truth' for a, _ in code}
        isptr = lambda v: v >> 24 in (0x0C, 0x8C, 0xAC) and v & M >= 0x0C010000
    for a in sorted(starts):
        t = trace(im, a, starts)
        if t.code:
            out.append((label, syms.get(a), a, *canon(im, t, isptr)))
    return label, out, syms, end


def clean(label, name):
    """The C name of a corpus symbol, or None for a placeholder."""
    if not name:
        return None
    if name.startswith('_') and label.startswith('R9:'):
        name = name[1:]
    if re.match(r'(FUN|data|DAT|LAB|blob|thunk|m|sub)_[0-9A-Fa-f]{6,}|.*[0-9a-f]{8}$', name) or not re.fullmatch(r'[A-Za-z_]\w*', name):
        return None
    return name


def main():
    a = dict(zip(sys.argv[1::2], sys.argv[2::2]))
    J = json.load(open(a['--functions']))
    ranges = [tuple(int(x, 16) & M for x in r.split('-')) for r in a['--ranges'].split(',')]
    data = open(a['--image'], 'rb').read()
    base = int(a.get('--base', '8C010000'), 16)
    end = (base & M) + len(data)
    im = Image(data, base, [tuple(int(x, 16) for x in r.split('-')) for r in a['--code'].split(',')])
    starts = {x['start'] & M: x['why'] for x in J['functions']}
    isptr = lambda v: v >> 24 in (0x8C, 0x0C, 0xAC) and v & M >= base & M
    mine = {}
    for s in starts:
        if any(lo <= s < hi for lo, hi in ranges):
            mine[s] = canon(im, trace(im, s, starts), isptr)
    jobs = [('R9:' + os.path.basename(e)[:-4], 'elf', e) for e in sorted(glob.glob(a['--sdk-link'] + '/*.elf'))]
    jobs += [(d.split('=')[0], 'decomp', d.split('=')[1]) for d in a.get('--decomp', '').split(',') if d]
    with ProcessPoolExecutor(min(10, len(jobs))) as ex:
        results = list(ex.map(corpus, jobs))
    lib, symbols, ends = {}, {}, {}
    exact, rough = collections.defaultdict(list), collections.defaultdict(list)
    for label, funcs, syms, image_end in results:
        symbols[label], ends[label] = syms, image_end
        for f in funcs:
            lib[label, f[2]] = f
            exact[repr(f[3])].append((label, f[2]))
            if len(f[3]) >= NEAR_MIN:
                rough[label].append(f)
    prio = lambda label: 0 if label.startswith('R9:') else 1 if label == 'PS2' else 2
    # 1. candidates
    cand = collections.defaultdict(dict)                        # address -> {(label, address): ratio}
    for s, (ops, refs, _) in mine.items():
        for k in exact.get(repr(ops), ()):
            if similarity(mine[s], lib[k], ends[k[0]]) == 1:
                cand[s][k] = 1.0
        if not cand[s] and len(ops) >= NEAR_MIN:
            hist = collections.Counter(map(repr, ops))
            for label, fs in rough.items():
                for f in fs:
                    if abs(len(f[3]) - len(ops)) > 0.14 * len(ops):
                        continue
                    h2 = collections.Counter(map(repr, f[3]))
                    if 2 * sum((hist & h2).values()) < NEAR * (len(ops) + len(f[3])):
                        continue
                    r = similarity(mine[s], f, ends[label])
                    if r >= NEAR:
                        cand[s][label, f[2]] = r
    # 2. accept long ones, then spread along references
    names = collections.defaultdict(collections.Counter)       # address -> name votes by weight
    how, accepted, queue = {}, set(), []
    def accept(s, k, why):
        if (s, k) in accepted:
            return
        accepted.add((s, k))
        how.setdefault(s, set()).add(why)
        queue.append((s, k))
    for s, c in cand.items():
        n = len(mine[s][0])
        named = {clean(k[0], lib[k][1]) for k in c} - {None}
        if n >= MIN_ALONE and len({x for x in named}) <= 3:
            for k, r in c.items():
                accept(s, k, 'exact' if r == 1 else 'near')
    dnames = collections.defaultdict(collections.Counter)
    while queue:
        s, k = queue.pop()
        ops, refs, _ = mine[s]
        f = lib[k]
        if cand[s].get(k) == 1.0:
            pairs = [(refs[i], f[4][i]) for i in refs if i in f[4]]
        else:
            pairs = []
            for x, y, n in difflib.SequenceMatcher(None, ops, f[3], autojunk=False).get_matching_blocks():
                pairs += [(refs[x + d], f[4][y + d]) for d in range(n) if x + d in refs and y + d in f[4]]
        for (_, ta), (_, tb) in pairs:
            if ta in mine:
                g = lib.get((k[0], tb))
                if not g:
                    continue
                r = similarity(mine[ta], g, ends[k[0]])
                if r == 1:
                    cand[ta][k[0], tb] = 1.0
                    accept(ta, (k[0], tb), 'called')
                elif len(mine[ta][0]) >= 8 and r >= CALLED_NEAR:
                    cand[ta].setdefault((k[0], tb), r)
                    accept(ta, (k[0], tb), 'called-near')
            elif ta not in starts:
                nm = clean(k[0], symbols[k[0]].get(tb))
                if nm:
                    dnames[ta][nm] += 4 if prio(k[0]) == 0 else 1
    # 3. one name per address, one address per name
    W = {0: 100, 1: 10, 2: 1}
    for s, k in accepted:
        nm = clean(k[0], lib[k][1])
        if nm:
            called = any(x.startswith('called') for x in how[s])
            names[s][nm] += W[prio(k[0])] * cand[s][k] * (2 if called else 1)
    def settle(votes):
        final, amb = {}, {}
        pick = {}
        for s, c in votes.items():
            top = c.most_common(2)
            if len(top) > 1 and top[0][1] == top[1][1]:
                amb[s] = [x for x, _ in c.most_common(6)]
            else:
                pick[s] = top[0]
        by = collections.defaultdict(list)
        for s, (n, v) in pick.items():
            by[n].append((v, s))
        for n, l in by.items():
            l.sort(reverse=True)
            if len(l) > 1 and l[0][0] == l[1][0]:
                for _, s in l:
                    amb[s] = [n]
            else:
                final[l[0][1]] = n
                for _, s in l[1:]:
                    amb[s] = [n]
        return final, amb
    fn, famb = settle(names)
    dn, damb = settle(dnames)
    used = set(fn.values())
    dn = {k: v for k, v in dn.items() if v not in used}
    src = {}
    for s, n in fn.items():
        ks = sorted({k[0] for x, k in accepted if x == s and clean(k[0], lib[k][1]) == n}, key=prio)
        src[s] = ks
    seg = base & ~M
    json.dump(dict(functions={'%08x' % (s | seg): [n, ','.join(src[s]), '+'.join(sorted(how[s])), len(mine[s][0]),
                                                  max(cand[s].values())] for s, n in sorted(fn.items())},
                   data={'%08x' % (s | seg): n for s, n in sorted(dn.items())},
                   ambiguous={'%08x' % (s | seg): v for s, v in sorted({**famb, **damb}.items())},
                   matched_unnamed=['%08x' % (s | seg) for s in sorted({s for s, _ in accepted} - set(fn))],
                   transfer={'%08x' % (s | seg): sorted({'%s:%08x' % (k[0], k[1]) for x, k in accepted if x == s and not k[0].startswith('R9')})
                             for s in sorted({s for s, _ in accepted})}),
              open(a['--out'], 'w'), indent=0)
    sz = {x['start'] & M: x['end'] - x['start'] for x in J['functions']}
    m = {s for s, _ in accepted}
    print('SDK functions %d (%d bytes); matched %d (%d bytes); named %d; data names %d; ambiguous %d' % (
        len(mine), sum(sz[s] for s in mine), len(m), sum(sz[s] for s in m), len(fn), len(dn), len(famb) + len(damb)))


if __name__ == '__main__':
    main()
