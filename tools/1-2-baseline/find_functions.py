#!/usr/bin/env python3
"""find_functions.py: function boundaries of a Hitachi SHC executable, from control flow. Stdlib only.

    find_functions.py <image> <base hex> <lo-hi[,lo-hi...]> <out.json> [--truth functions.txt] [--overrides FILE]

SHC lays functions out back to back: code, then the literal pool a run of functions shares, then
alignment padding. So a partition of the code ranges is fixed by the start addresses alone, and
every halfword must end up as code reached from its own function's start, pool, jump table or
padding. Starts come from, strongest first:
  call   target of bsr/bsrf, or of jsr through a tracked constant
  ptr    a pool constant that points into code and is not a jump of the function that loads it
  push   target of a bra taken with no frame open, where a prologue starts
  tail   target of a jmp taken with no frame open
  leaf   target only ever reached by such a bra, without a prologue
  gap    first halfword no earlier function explains (never referenced, or only through data)
Registers (constants, mova tables) and the stack depth are tracked along each path. A `jmp @rN` taken
while the frame is still open is a far branch inside the function, not a call: SHC writes those in
functions larger than a bra can span. A gap block that pops what it never pushed, or that branches
into the middle of the function before it, is unreachable code of that function, not a start.

out.json: functions [{start, end, why, flags, ...}] (end excludes trailing padding), data (the "data"
overrides), refs (addresses outside the code that literal pools hold), dead, tables, pools. --overrides lines: "start A", "nostart A", "data LO HI" (hex, # comments).
"""
import bisect
import json
import struct
import sys

M = 0x1FFFFFFF
s8 = lambda x: x - 256 if x & 128 else x
s12 = lambda x: x - 4096 if x & 2048 else x
s16 = lambda x: x - 65536 if x & 32768 else x


def valid(w):
    n, lo, b = w >> 12, w & 15, w & 0xFF
    if n == 0:
        return (lo in (4, 5, 6, 7, 12, 13, 14, 15) or w in (9, 0xB, 0x2B, 0x3B, 8, 0x18, 0x28, 0x19, 0x1B, 0x48, 0x58, 0x38)
                or b in (2, 0x12, 0x22, 0x32, 0x42, 3, 0x23, 0x83, 0x93, 0xA3, 0xB3, 0xC3, 0x29, 0x0A, 0x1A, 0x2A,
                         0x5A, 0x6A, 0x3A, 0xFA) or (w & 0x8F) == 0x82)
    if n == 2:
        return lo != 3
    if n == 3:
        return lo not in (1, 9)
    if n == 4:
        return (lo in (12, 13, 15) or b in (
            0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 14, 0x10, 0x11, 0x12, 0x13, 0x15, 0x16, 0x17, 0x18, 0x19, 0x1A,
            0x1B, 0x1E, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x26, 0x27, 0x28, 0x29, 0x2A, 0x2B, 0x2E, 0x32, 0x33,
            0x36, 0x37, 0x3A, 0x3E, 0x43, 0x47, 0x4E, 0x52, 0x56, 0x5A, 0x62, 0x66, 0x6A, 0xF2, 0xF6, 0xFA)
            or (w & 0x8F) in (0x83, 0x87, 0x8E))
    if n == 8:
        return (w >> 8 & 15) in (0, 1, 4, 5, 8, 9, 11, 13, 15)
    if n == 15:
        return (lo <= 12 or lo == 14 or b in (0xD, 0x1D, 0x2D, 0x3D, 0x4D, 0x5D, 0x6D, 0x7D, 0x8D, 0x9D, 0xED)
                or (w & 0x1FF) in (0xBD, 0xAD, 0xFD) or w in (0xFBFD, 0xF3FD) or (w & 0x3FF) == 0x1FD)
    return True


class Image:
    def __init__(self, data, base, ranges):
        self.b, self.base, self.ranges = data, base & M, [(lo & M, hi & M) for lo, hi in ranges]
        self.w = struct.unpack('<%dH' % (len(data) // 2), data[:len(data) // 2 * 2])
        self.end = self.base + len(data)

    def h(self, a):
        return self.w[(a - self.base) >> 1]

    def l(self, a):
        return self.h(a) | self.h(a + 2) << 16

    def incode(self, a):
        return any(lo <= a < hi for lo, hi in self.ranges)

    def ptr(self, v):
        """The masked address when v is an even pointer into the code ranges, else 0."""
        if v >> 24 not in (0x8C, 0x0C, 0xAC) or v & 1:
            return 0
        return v & M if self.incode(v & M) else 0


class Trace:
    """What one start reaches. calls/ptrs/tails feed the start set; the rest is evidence."""
    __slots__ = ('start', 'code', 'pool', 'tables', 'calls', 'ptrs', 'tails', 'local', 'flags', 'mindepth', 'far',
                 'badret', 'bra0', 'cond', 'nofall')

    def __init__(self, start):
        self.start, self.code, self.pool, self.tables = start, set(), {}, []
        self.calls, self.ptrs, self.tails, self.local = set(), {}, {}, set()
        self.flags, self.mindepth, self.far, self.badret = [], 0, set(), 0
        self.bra0, self.cond, self.nofall = {}, set(), set()   # bra targets taken with no frame; bcc/table targets; ends of paths


def trace(im, start, starts, stop=None):
    """Follow control flow from start. `starts`: known starts; a fall-through into one ends the path."""
    t = Trace(start)
    code, pool = t.code, t.pool
    depth_at = {}
    work = [(start, {}, 0, None)]
    while work:
        a, reg, depth, cmp_ = work.pop()
        reg = dict(reg)
        while True:
            if a in code:
                if depth is not None and depth_at.get(a) not in (None, depth):
                    t.flags.append(('depth', a))
                break
            if not im.incode(a) or a + 2 > im.end:
                t.flags.append(('off', a))
                break
            if a != start and a in starts:
                t.flags.append(('fall', a))
                break
            w = im.h(a)
            if w == 0 or not valid(w) or a in pool:
                t.flags.append(('invalid', a))
                break
            code.add(a)
            depth_at[a] = depth
            n, r, m = w >> 12, w >> 8 & 15, w >> 4 & 15
            branch = None                     # (kind, target or symbolic value)
            if n == 0xA:
                branch = ('bra', a + 4 + 2 * s12(w & 0xFFF))
            elif n == 0xB:
                t.calls.add(a + 4 + 2 * s12(w & 0xFFF))
                branch = ('call', None)
            elif n == 8 and r in (9, 11, 13, 15):
                branch = ('bcc' if r < 12 else 'bccs', a + 4 + 2 * s8(w & 0xFF))
            elif (w & 0xF0FF) == 0x400B:
                branch = ('call', None)
                v = reg.get(r)
                if v and v[0] == 'c' and im.ptr(v[1]):
                    t.calls.add(im.ptr(v[1]))
            elif (w & 0xF0FF) == 0x0003:
                branch = ('call', None)
                v = reg.get(r)
                if v and v[0] == 'c' and im.incode((a + 4 + v[1]) & M):
                    t.calls.add((a + 4 + v[1]) & M)
            elif (w & 0xF0FF) == 0x402B:
                branch = ('jmp', reg.get(r))
            elif (w & 0xF0FF) == 0x0023:
                branch = ('braf', reg.get(r))
            elif w in (0x000B, 0x002B):
                branch = ('rts', None)

            def where(v):
                """The masked code-range address a register holds (mova, or a constant pointing into code)."""
                if v and v[0] == 'a':
                    return v[1]
                return im.ptr(v[1]) if v and v[0] == 'c' and not v[1] & 3 else 0

            def step(x, w):
                """Effect of a non-branch instruction on (reg, depth, compare)."""
                nonlocal depth, cmp_
                n, r, m, lo = w >> 12, w >> 8 & 15, w >> 4 & 15, w & 15
                if n == 0xD:
                    p = (x & ~3) + 4 + (w & 255) * 4
                    if p + 4 <= im.end:
                        pool[p] = 4
                        v = im.l(p)
                        reg[r] = ('c', v)
                        if im.ptr(v):
                            t.ptrs.setdefault(im.ptr(v), set()).add(p)
                elif n == 9:
                    p = x + 4 + (w & 255) * 2
                    if p + 2 <= im.end:
                        pool[p] = 2
                        reg[r] = ('c', s16(im.h(p)) & 0xFFFFFFFF)
                elif n == 0xE:
                    reg[r] = ('c', s8(w & 255) & 0xFFFFFFFF)
                elif n == 0xC and r == 7:
                    p = (x & ~3) + 4 + (w & 255) * 4
                    reg[0] = ('a', p)
                elif n == 0xF:
                    if lo in (8, 9) and m != 15:
                        p = where(reg.get(m))                  # mova/mov.l; fmov.s @r0[+],frN: float constants
                        if p:
                            pool[p] = 4
                        if lo == 9 and p:
                            reg[m] = (reg[m][0], reg[m][1] + 4)
                        elif lo == 9:
                            reg.pop(m, None)
                    elif lo == 9 and depth is not None:
                        depth -= 4
                    elif lo == 11:
                        if r == 15 and depth is not None:
                            depth += 4
                        else:
                            reg.pop(r, None)
                elif r == 15 and n in (2, 4, 7) or (n in (3, 6) and (r == 15 or m == 15 and n == 6)):
                    # the stack pointer
                    if n == 2 and lo in (4, 5, 6):
                        depth = depth + (1 << lo - 4) if depth is not None else None
                    elif n == 4 and lo in (2, 3) and lo == (w & 0xF):
                        depth = depth + 4 if depth is not None else None
                    elif n == 4 and lo in (6, 7):
                        depth = depth - 4 if depth is not None else None
                    elif n == 7:
                        depth = depth - s8(w & 255) if depth is not None else None
                    elif n == 6 and m == 15 and lo in (4, 5, 6) and r != 15:
                        depth = depth - (1 << lo - 4) if depth is not None else None
                        reg.pop(r, None)
                    elif n == 6 and m == 15 and lo == 3 and r != 15:
                        reg[r] = ('s', depth)
                    elif n == 6 and r == 15 and lo == 3:
                        v = reg.get(m)
                        depth = v[1] if v and v[0] == 's' else None
                    elif n == 3 and r == 15 and lo in (8, 12):
                        v = reg.get(m)
                        if v and v[0] == 'c' and depth is not None:
                            k = v[1] - (1 << 32) if v[1] >> 31 else v[1]
                            depth = depth + k if lo == 8 else depth - k
                        else:
                            depth = None
                    elif n == 6:
                        reg.pop(r, None)
                elif n == 6 and lo == 3:
                    if m in reg:
                        reg[r] = reg[m]
                    else:
                        reg.pop(r, None)
                elif n == 6 and lo in (12, 13, 14, 15):        # extu/exts of a table entry
                    v = reg.get(m)
                    if v and v[0] == 't':
                        reg[r] = ('t', v[1], v[2], lo in (12, 13), v[4])
                    else:
                        reg.pop(r, None)
                elif n == 0 and lo in (12, 13, 14):            # mov.x @(r0,rm),rn
                    v = where(reg.get(0)) or where(reg.get(m))
                    if v:
                        reg[r] = ('t', v, 1 << lo - 12, False, None)
                    else:
                        reg.pop(r, None)
                elif n == 6 and lo in (0, 1, 2):
                    v = reg.get(m)
                    if v and v[0] == 'a+':
                        reg[r] = ('t', v[1], 1 << lo, False, None)
                    elif where(v):
                        pool[where(v)] = max(pool.get(where(v), 0), 1 << lo)
                        reg.pop(r, None)
                    else:
                        reg.pop(r, None)
                elif n == 3 and lo == 12:
                    v, u = reg.get(r), reg.get(m)
                    if v and u and {v[0], u[0]} == {'t', 'a'}:
                        tb, ad = (v, u) if v[0] == 't' else (u, v)
                        reg[r] = ('t', tb[1], tb[2], tb[3], ad[1])
                    elif v and v[0] == 'a' or u and u[0] == 'a':
                        reg[r] = ('a+', (v if v and v[0] == 'a' else u)[1])
                    elif v and u and v[0] == u[0] == 'c':
                        reg[r] = ('c', (v[1] + u[1]) & 0xFFFFFFFF)
                    else:
                        reg.pop(r, None)
                elif n == 7:
                    v = reg.get(r)
                    if v and v[0] == 'c':
                        reg[r] = ('c', (v[1] + s8(w & 255)) & 0xFFFFFFFF)
                    elif v and v[0] == 's' and v[1] is not None:
                        reg[r] = ('s', v[1] - s8(w & 255))
                    else:
                        reg.pop(r, None)
                elif n == 4 and lo in (8,) and m in (0, 1, 2):  # shll2/8/16
                    v = reg.get(r)
                    if v and v[0] == 'c':
                        reg[r] = ('c', v[1] << (2, 8, 16)[m] & 0xFFFFFFFF)
                    else:
                        reg.pop(r, None)
                elif n == 4 and w & 0xFF in (0x00, 0x20):
                    v = reg.get(r)
                    if v and v[0] == 'c':
                        reg[r] = ('c', v[1] << 1 & 0xFFFFFFFF)
                    else:
                        reg.pop(r, None)
                elif n == 3 and lo in (2, 3, 6, 7):            # cmp/hs ge hi gt rm,rn: limit in rm
                    v = reg.get(m)
                    cmp_ = (v[1] + (lo in (6, 7)), r) if v and v[0] == 'c' and v[1] < 2048 else None
                elif n == 3 and lo in (0, 4, 5, 13):
                    pass
                elif n == 2 and lo in (0, 1, 2) and reg.get(r, ('',))[0] == 'a':
                    pool[reg[r][1]] = 1 << lo                  # a variable kept in the code section
                elif n == 2 and lo in (0, 1, 2, 7, 8, 12, 14, 15):
                    pass
                elif n == 2 and lo == 11 and {reg.get(r, ('',))[0], reg.get(m, ('',))[0]} == {'a', 'c'}:
                    v, u = (reg[r], reg[m]) if reg[r][0] == 'a' else (reg[m], reg[r])
                    if u[1] == 0xA0000000:                     # mova; or P2: run this code uncached
                        reg[r] = ('c', v[1] | 0xA0000000)
                    else:
                        reg.pop(r, None)
                elif n == 2 and lo in (4, 5, 6):
                    reg.pop(r, None)
                elif n == 2 or n == 3 or n in (5, 6):
                    reg.pop(r, None)
                elif n == 0 and (w & 0xFF in (2, 0x12, 0x22, 0x0A, 0x1A, 0x2A, 0x5A, 0x6A, 0x29)):
                    reg.pop(r, None)
                elif n == 4 and lo not in (10, 14, 3) and w & 0xFF not in (0x11, 0x15):
                    reg.pop(r, None)
                elif n == 8 and r in (4, 5) or n == 0xC and r in (4, 5, 6, 9, 10, 11):
                    reg.pop(0, None)

            if branch is None:
                step(a, w)
                if depth is not None:
                    t.mindepth = min(t.mindepth, depth)
                a += 2
                continue
            kind, tgt = branch
            if kind == 'bcc':
                work.append((tgt, reg, depth, cmp_))
                t.local.add((a, tgt))
                t.cond.add(tgt)
                a += 2
                continue
            # everything else has a delay slot
            d = a + 2
            if im.incode(d) and valid(im.h(d)) and im.h(d) and d not in pool:
                code.add(d)
                depth_at[d] = depth
                step(d, im.h(d))
                if depth is not None:
                    t.mindepth = min(t.mindepth, depth)
            else:
                t.flags.append(('invalid', d))
            if kind == 'bccs':
                work.append((tgt, reg, depth, cmp_))
                t.local.add((a, tgt))
                t.cond.add(tgt)
                a += 4
                continue
            if kind == 'call':
                for q in range(8):
                    reg.pop(q, None)
                a += 4
                continue
            t.nofall.add(a + 4)
            if kind == 'rts':
                if depth:
                    t.badret += 1
                break
            if kind == 'bra':
                if tgt in starts and tgt != start:
                    t.tails[tgt] = 'known'
                elif not im.incode(tgt):
                    t.flags.append(('off', tgt))
                else:
                    if depth == 0:
                        t.bra0.setdefault(tgt, []).append(a)
                    t.local.add((a, tgt))
                    work.append((tgt, reg, depth, cmp_))
                break
            if tgt is None:                                   # jmp/braf through an unknown value
                t.flags.append(('indirect' if depth == 0 else 'unresolved', a))
                break
            if tgt[0] == 'c':
                v = (a + 4 + tgt[1]) & M if kind == 'braf' else im.ptr(tgt[1])
                if not v or not im.incode(v):
                    if depth:
                        t.flags.append(('unresolved', a))
                    break
                if v in starts and v != start and not depth:
                    t.tails[v] = 'known'
                elif depth or (depth is None):
                    t.far.add((a, v))
                    t.local.add((a, v))
                    work.append((v, reg, depth, cmp_))
                elif v == start or v in code:
                    t.far.add((a, v))
                    work.append((v, reg, depth, cmp_))
                else:
                    t.tails.setdefault(v, 'jmp')
                    if kind == 'braf':
                        t.tails[v] = 'braf'
                break
            if tgt[0] == 't':
                _, tab, size, unsigned, rel = tgt
                lim = cmp_[0] if cmp_ else None
                base = rel if kind == 'jmp' and rel is not None else (a + 4 if kind == 'braf' else None)
                out, k, low = [], 0, None
                while k < (lim if lim is not None else 1024):
                    p = tab + k * size
                    if p + size > im.end or lim is None and (low is not None and p >= low or p in code):
                        break
                    v = im.l(p) if size == 4 else im.h(p) if size == 2 else im.b[p - im.base]
                    if base is None:
                        q = im.ptr(v)
                    else:
                        if not unsigned:
                            v = v - (1 << 8 * size) if v >> 8 * size - 1 else v
                        q = (base + v) & M
                    if not q or q & 1 or not im.incode(q) or abs(q - a) > 0x10000:
                        if lim is not None:
                            t.flags.append(('table', a))
                        break
                    if q > tab and (low is None or q < low):
                        low = q
                    out.append(q)
                    k += 1
                t.tables.append((tab, tab + k * size, a, len(out), lim))
                for q in sorted(set(out)):
                    t.local.add((a, q))
                    t.cond.add(q)
                    work.append((q, reg, depth, None))
                if not out:
                    t.flags.append(('unresolved', a))
                break
            t.flags.append(('unresolved' if depth else 'indirect', a))
            break
    return t


def pushes(im, a):
    """Whether the straight run at a saves a callee-saved register or pr: a function prologue. SHC
    schedules a few body instructions between the pushes but never defers the frame to a later block."""
    for _ in range(14):
        if not im.incode(a):
            return False
        w = im.h(a)
        if (w & 0xFF0F) == 0x2F06 and (w >> 4 & 15) >= 8 or w in (0x4F22, 0x4F12, 0x4F02) or (w & 0xFFCF) == 0xFFCB:
            return True
        if w == 0 or not valid(w) or w >> 12 in (0xA, 0xB) or w >> 8 in (0x89, 0x8B, 0x8D, 0x8F) or w in (0xB, 0x2B) \
                or (w & 0xF0DF) in (0x400B,) or (w & 0xF0DF) == 0x0003:
            return False
        a += 2
    return False


def leaf_label(im, t, tgt):
    """A frameless bra target that looks like a block of the same function rather than a leaf it tail-calls."""
    if LEAF == 'none':
        return True
    k = tgt
    while k < tgt + 2 * SHORT and im.incode(k):
        if im.h(k) == 0x000B:
            return True                                        # the shared exit of a dispatcher
        k += 2
    return False


LEAF, SHORT = 'on', 1


def tail_targets(im, t):
    """The bra targets of a trace that are functions of their own: reached only by bra with no frame open,
    never by falling into them or by a conditional branch or table of this function."""
    out = set()
    for tgt in t.bra0:
        if tgt == t.start or tgt in t.cond:
            continue
        if tgt - 2 in t.code and tgt not in t.nofall:
            continue                                           # the block before runs into it: a join
        if pushes(im, tgt):
            out.add((tgt, 'push'))
        elif not leaf_label(im, t, tgt):
            out.add((tgt, 'leaf'))
    return out


class Finder:
    def __init__(self, im, overrides=()):
        self.im = im
        self.why = {}                                          # start -> evidence
        self.banned, self.data_over = set(), []
        for kind, *args in overrides:
            if kind == 'start':
                self.why[args[0]] = 'override'
            elif kind == 'nostart':
                self.banned.add(args[0])
            elif kind == 'data':
                self.data_over.append(tuple(args))
        self.dead = {}                                         # start of an unreachable block -> reason
        self.traces = {}

    def isdata(self, a):
        return any(lo <= a < hi for lo, hi in self.data_over)

    RANK = {'override': 9, 'entry': 8, 'call': 7, 'ptr': 6, 'push': 5, 'tail': 3, 'leaf': 2, 'gap': 1}

    def add(self, a, why, new):
        if a in self.banned or self.isdata(a) or not self.im.incode(a):
            return
        if self.RANK[why] > self.RANK.get(self.why.get(a), 0):
            if a not in self.why:
                new.append(a)
            self.why[a] = why

    def absorb(self, t, new):
        far = {v for _, v in t.far} | {x[0] for x in t.tables} | t.pool.keys()
        for c in t.calls:
            self.add(c, 'call', new)
        for p in t.ptrs:
            if p not in far and p not in t.tails and p not in t.code:
                self.add(p, 'ptr', new)
        for v, k in t.tails.items():
            if k != 'known':
                self.add(v, 'tail', new)

    def drain(self, new):
        while new:
            a = new.pop()
            if a in self.traces or a not in self.why:
                continue
            while True:
                t = trace(self.im, a, self.why)
                n = len(self.why)
                for tgt, kind in sorted(tail_targets(self.im, t)):
                    self.add(tgt, kind, new)
                if len(self.why) == n:
                    break
            self.traces[a] = t
            self.absorb(t, new)

    def retrace(self):
        self.traces = {}
        self.drain(list(self.why))

    def partition(self):
        """Walk the ranges in address order; every unexplained halfword becomes a gap start or dead code."""
        im, changed = self.im, False
        starts = sorted(self.why)
        for lo, hi in im.ranges:
            cover = bytearray((hi - lo) // 2)
            def mark(t):
                for a in t.code:
                    if lo <= a < hi:
                        cover[(a - lo) >> 1] = 1
                for p, z in t.pool.items():
                    for k in range(0, z, 2):
                        if lo <= p + k < hi:
                            cover[(p + k - lo) >> 1] = 1
                for x, y, *_ in t.tables:
                    for p in range(x & ~1, y, 2):
                        if lo <= p < hi:
                            cover[(p - lo) >> 1] = 1
            for t in self.traces.values():
                mark(t)
            for t in self.dead.values():
                mark(t[1])
            for x, y in self.data_over:
                for p in range(max(x, lo), min(y, hi), 2):
                    cover[(p - lo) >> 1] = 1
            a = lo
            while a < hi:
                if cover[(a - lo) >> 1] or im.h(a) in (0, 9, 0x900):
                    a += 2
                    continue
                t = trace(im, a, self.why)
                bad = self.fragment(t)
                if bad or a in self.banned:
                    self.dead[a] = (bad or 'override', t)
                    if not t.code:
                        t.pool[a] = 2                            # unexplained data word
                    mark(t)
                    cover[(a - lo) >> 1] = 1
                    changed = True
                    continue
                new = []
                self.add(a, 'gap', new)
                before = set(self.traces)
                self.drain(new)
                for b in set(self.traces) - before:
                    mark(self.traces[b])
                changed = True
                a += 2
        return changed

    def owner(self, a, starts):
        i = bisect.bisect_right(starts, a) - 1
        return starts[i] if i >= 0 else None

    def fragment(self, t):
        """Why the block at t.start is not a function of its own, or None."""
        if not t.code or any(k == 'invalid' for k, _ in t.flags):
            return 'invalid'
        if t.mindepth < 0:
            return 'unbalanced'
        lo = min(t.code)
        if lo < t.start and any(b < t.start and b not in self.why for _, b in t.local):
            return 'joins-previous'
        return None

    def crossings(self):
        """Weak starts that lie inside a function: some local branch of the function before crosses them."""
        starts = sorted(self.why)
        drop = set()
        for s, t in self.traces.items():
            i = bisect.bisect_right(starts, s)
            nxt = starts[i] if i < len(starts) else 1 << 32
            for a, b in t.local:
                lo, hi = min(b, s), max(a, b)
                j = bisect.bisect_right(starts, lo)
                if any(self.RANK[self.why[x]] > 3 for x in starts[j:bisect.bisect_right(starts, hi)] if x != s):
                    continue                                   # lands in another function (shared tail in assembly)
                while j < len(starts) and starts[j] <= hi:
                    x = starts[j]
                    if x != s and self.RANK[self.why[x]] <= 3:
                        drop.add(x)
                    j += 1
            for k, x in t.flags:                               # an unforced start another block runs into: a join
                if k == 'fall' and self.why.get(x) in ('leaf', 'gap'):
                    drop.add(x)
        known = set()
        for t in self.traces.values():
            known |= t.pool.keys() | {x[0] for x in t.tables}
        return drop | {x for x in starts if x in known and self.why[x] != 'override'}

    def run(self):
        im = self.im
        new = []
        if im.incode(im.base):
            self.add(im.base, 'entry', new)
        self.drain(list(self.why))
        for _ in range(40):
            while self.partition():
                pass
            n = len(self.why)
            self.retrace()
            drop = self.crossings()
            for x in drop:
                self.banned.add(x)
                self.why.pop(x, None)
            if drop:
                self.dead = {}
                self.why = {a: y for a, y in self.why.items() if y not in ('gap', 'tail', 'leaf')}
                self.retrace()
                continue
            if len(self.why) == n and not self.partition():
                break
        return self.result()

    def result(self):
        im, out = self.im, []
        starts = sorted(self.why)
        pools, code, tabs = {}, set(), []
        for t in list(self.traces.values()) + [d[1] for d in self.dead.values()]:
            code |= t.code
            for p, z in t.pool.items():
                pools[p] = max(z, pools.get(p, 0))
            tabs += t.tables
        used = set(code)
        for p, z in pools.items():
            used.update(range(p, p + z, 2))
        for x, y, *_ in tabs:
            used.update(range(x & ~1, y, 2))
        for i, s in enumerate(starts):
            rng = next(hi for lo, hi in im.ranges if lo <= s < hi)
            lim = min([rng] + starts[i + 1:i + 2] + [x for x, _ in self.data_over if x > s])
            e = lim
            while e > s + 2 and e - 2 not in used:
                e -= 2
            t = self.traces[s]
            flags = sorted({k for k, _ in t.flags if k not in ('indirect',)})
            if any(not s <= b < lim for _, b in t.local):
                flags.append('escape')
            if t.badret:
                flags.append('badret')
            if t.mindepth < 0:
                flags.append('negdepth')
            out.append(dict(start=s, end=e, why=self.why[s], flags=flags, insns=len([a for a in t.code if s <= a < lim]),
                            tables=len(t.tables), far=len(t.far)))
        return out, code, pools, tabs


def main():
    argv, truth, over = sys.argv[1:], None, []
    for opt in ('--truth', '--overrides'):
        if opt in argv:
            i = argv.index(opt)
            v = argv[i + 1]
            del argv[i:i + 2]
            if opt == '--truth':
                truth = v
            else:
                for line in open(v):
                    p = line.split('#')[0].split()
                    if p:
                        over.append((p[0], *(int(x, 16) & M for x in p[1:])))
    if len(argv) != 4:
        sys.exit(__doc__)
    data, base = open(argv[0], 'rb').read(), int(argv[1], 16)
    ranges = [tuple(int(x, 16) for x in r.split('-')) for r in argv[2].split(',')]
    im = Image(data, base, ranges)
    f = Finder(im, over)
    funcs, code, pools, tabs = f.run()
    seg = base & ~M
    why, flags = {}, {}
    for x in funcs:
        why[x['why']] = why.get(x['why'], 0) + 1
        for k in x['flags']:
            flags[k] = flags.get(k, 0) + 1
    json.dump(dict(functions=[dict(x, start=x['start'] | seg, end=x['end'] | seg) for x in funcs],
                   dead=[[a | seg, d[0], max(d[1].code or [a]) + 2 | seg] for a, d in sorted(f.dead.items())],
                   tables=[[x | seg, y | seg, a | seg, n, lim] for x, y, a, n, lim in sorted(set(tabs))],
                   pools=[[p | seg, z] for p, z in sorted(pools.items())],
                   data=[[lo | seg, hi - lo] for lo, hi in f.data_over],
                   refs=sorted({v & M | seg for v in (im.l(p) for p, z in pools.items() if z == 4)
                                if v >> 24 in (0x8C, 0x0C, 0xAC) and im.base <= v & M < 0x0D000000
                                and not im.incode(v & M)}),
                   code_halfwords=len(code)), open(argv[3], 'w'))
    print('functions %d, by evidence %s' % (len(funcs), why))
    print('flags %s; dead blocks %d; jump tables %d' % (flags, len(f.dead), len(set(tabs))))
    if truth:
        T = {int(p[1], 16) & M for p in map(str.split, open(truth)) if p and p[0] == 'F'}
        T = {a for a in T if im.incode(a)}
        S = {x['start'] for x in funcs}
        print('truth %d  recall %.4f  precision %.4f' % (len(T), len(T & S) / len(T), len(T & S) / len(S)))
        json.dump(dict(missed=['%08x' % a for a in sorted(T - S)], extra=['%08x' % a for a in sorted(S - T)]),
                  open(argv[3] + '.truth', 'w'))


if __name__ == '__main__':
    main()
