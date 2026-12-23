#!/usr/bin/env python3
"""Reproducible SHC ABI evidence from reachable original SH-4 instructions.

python3 tools/matching/signatures.py [--check] [--output path]

This is an evidence table, not recovery of historical C types. Pointers and
integers share an ABI class. Unused parameters, indirect callers, aggregate ABI,
banked FPU code and computed transfers can make the interface underdetermined;
those limits are recorded, never replaced with generated C declarations.
"""
import argparse
from collections import deque
import hashlib
import json
import multiprocessing
import os
from pathlib import Path
import re
import struct
import sys

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'tools'))
import shdis

ARGS = tuple(['r%d' % i for i in range(4, 8)]+['fr%d' % i for i in range(4, 12)])
CLOBBER = {'r%d' % i for i in range(8)} | {'fr%d' % i for i in range(12)}
DELAYED = {'bra', 'bsr', 'bt/s', 'bf/s', 'jsr', 'jmp', 'rts', 'rte', 'braf', 'bsrf'}
CALLS = {'jsr', 'bsr', 'bsrf'}
DIRECT_BRANCHES = {'bt', 'bf', 'bt/s', 'bf/s', 'bra'}
REG = re.compile(r'\b(?:r\d+|fr\d+|fpul|pr|mach|macl|fpscr|sr|gbr)\b')
FPU_EXTENDED = {'frchg', 'fschg', 'fipr', 'ftrv', 'fsca'}
FPU_PAIR = re.compile(r'\b(?:dr|xd|fv)\d+\b|\bxmtrx\b')
# Relative to the active bank at SHC entry, with PR=SZ=0.
FR_SWAPPED, SZ_PAIRED = 1, 2

HELPERS = {}

SLOW_MVN_MAX = 64

SLOW_MVN_STATIC = {}

SLOW_MVN_DISJOINT = {}

# Reviewed immutable call tables. A pin covers the CFG and its literal pools.
# index_limit is the proved exclusive upper bound for a nonnegative index at
# the load. Promote a site to a complete join only if every slot in that range
# was reviewed. skips_null requires proof that a zero load bypasses the call on
# every path. Neither property is inferred from the contents of the image.
ROM_TABLE_START, ROM_TABLE_END = 0x8c010000, 0x8c3924e4
DISPATCH_TABLES = {}

CALL_JOINS = {}

GDFS_IF_PINS = ()

PDVIB_CALLBACK_PINS = ()
SYHW_INIT_PINS = ()
SYHW_FINISH_PINS = ()
KATANA_MALLOC_IF_PINS = ()
KD_HANDLER_PINS = ()
KD_ERROR_PINS = ()
KD_RECV_PINS = ()

KATANA_SJ_PINS = ()

ADXSTM_SJ_PINS = ()

SJMEM_ERROR_PINS = ()

SJRBF_ERROR_PINS = ()

SJUNI_ERROR_PINS = ()

ADXSJD_CALLBACK_PINS = ()

RFIBER_FREE_PINS = ()

FPSCR_MODE_PINS = {}

FPU_PAIR_INPUT_PINS = {}

GDFS_DCF_PINS = ()

GDFS_DCF_STATUS_PINS = ()

GDFS_READ_W_PINS = ()

VMS_WORD_PINS = ()

VMSIO_ERROR_PINS = ()

VMSFS_PRINT_PINS = ()

RNA_SOUND_PINS = ()

ADXERR_CALLBACK_PINS = ()

W172_KAMUI_BACKGROUND_WRITERS = ()

W172_KAMUI_TIMING_WRITER = ()

W172_KAMUI_DRIVER_ADD = ()

W172_INDIRECT_CALLS = {}

W191_NET_MODE_TABLE_PINS = ()
W191_NET_MODE_DISPATCH = {}

W191_INDIRECT_CALLS = {}

W249_SERIAL_SERVICE_PINS = ()

W340_ROM_TABLE_DISPATCH = {}

INDIRECT_CALLS = {}


TAIL_RESULT_ABI = {}

FORWARDED_RESULT_ABI = {}

FIXED_QUERY_INPUT_ABI = {}


PVR_CALLBACK_PINS = {}
KATANA_KD_ENTRY_PINS = {}
ENTRY_CALLBACK_ABI = {}

VARIADIC_ABI = {}


PLATFORM_TAIL_CALLS = {}

DIRECT_UNUSED_INPUT_ABI = {}

STACK_AGGREGATE_ABI = {}

HIDDEN_RESULT_ABI = {}


def slow_mvn_site(values, static_ranges=(), hidden_result=None, disjoint_count=None):
    """Conditions for applying the pinned _slow_mvn summary at one call site.

    Returns (admit_registers, transfer, reason). admit_registers is False when
    the register/stack-pointer effects are not proven (the caller then keeps the
    generic call clobber). transfer is None or dict(size, dst, src, values_proven):
    src is tagged with its provenance. dst is an entry-SP offset or a tagged
    static or hidden-result address. Only verified program object bounds go
    in static_ranges. hidden_result is supplied only for the byte-pinned ABI site.
    """
    count, dst, src, sp = values.get('r0'), values.get('r1'), values.get('r2'), values.get('r15')
    if not count or count[0] != 'const' or not 0 <= count[1] <= SLOW_MVN_MAX:
        return False, None, 'R0 is not a witnessed constant byte count in 0..%d' % SLOW_MVN_MAX
    n = count[1]
    if n == 0:
        return True, None, None
    if not sp or sp[0] != 'sp':
        return False, None, 'helper entry SP is not entry-SP relative'
    if disjoint_count is not None and n == disjoint_count:
        return True, None, None

    if (hidden_result and dst == ('hidden_result', hidden_result['stack_offset'])
            and n == hidden_result['layout']['size'] and src and src[0] == 'sp'
            and sp[1] <= src[1] and src[1]+n <= 0 and sp[1] < 0):
        # A valid caller-owned object is outside this callee's local frame
        # and the helper's save area below it. The source is in the live
        # frame and disjoint from both. No such guarantee for a general R1.
        return True, dict(size=n, dst=list(dst), src=list(src), values_proven=True), None

    def is_static(value):
        return value and value[0] == 'const' and any(
            lo <= value[1] and value[1]+n <= hi for lo, hi in static_ranges)

    dst_static = is_static(dst)
    if not dst_static and (not dst or dst[0] != 'sp'):
        return False, None, 'destination is not entry-SP relative; helper save-area alias is not provable'
    save_lo, save_hi = sp[1]-12, sp[1]
    if not dst_static and dst[1] < save_hi and save_lo < dst[1]+n:
        return False, None, 'destination overlaps the helper save area'
    if not src:
        return True, None, 'unknown source: copied byte count (wrap) is not provable'
    if src[0] == 'const':
        if not 0 <= src[1] < (1 << 32)-n:
            return True, None, 'source range wraps or is invalid: copied byte count is not provable'
        if is_static(src) and not dst_static and sp[1] <= dst[1] and dst[1]+n <= 0:
            return True, dict(size=n, dst=dst[1], src=list(src), values_proven=True), None
        return True, None, 'global source vs entry-SP stack: no alias proof, aggregate transfer not established'
    if src[0] == 'sp':
        if dst_static:
            if sp[1] <= src[1] and src[1]+n <= 0:
                return True, dict(size=n, dst=list(dst), src=list(src), values_proven=True), None
            return True, None, 'static destination: source does not lie within the witnessed local frame'
        if src[1] < dst[1] < src[1]+n:
            return True, None, 'forward overlap src < dst < src+n'
        if src[1] < save_hi and save_lo < src[1]+n:
            return True, None, 'source overlaps the helper save area (prologue writes precede the copy)'
        return True, dict(size=n, dst=dst[1], src=['sp', src[1]], values_proven=True), None
    return True, None, 'unsupported source provenance'


def helper_summaries(image, base, fns):
    """A changed body, pool, table, boundary or image cannot inherit a summary."""
    out = {}
    by_address = {f['address']: f for f in fns}
    for address, summary in HELPERS.items():
        fn = by_address.get(address)
        pin_size = summary.get('pin_size', summary['size'])
        if (fn and fn['size'] == summary['size'] and address >= base
                and hashlib.sha256(image[address-base:address-base+pin_size]).hexdigest() == summary['sha256']):
            out[address] = summary
    return out


def dispatch_tables(image, base, fns):
    """Validate both byte pins and all reviewed slots, including partial tables."""
    out = {}
    by_address = {f['address']: f for f in fns}
    for call, spec in DISPATCH_TABLES.items():
        caller, table, entries = spec['function'], spec['table'], spec['entries']
        fn, off, lo = by_address.get(caller), caller-base, table-base
        index_limit = spec.get('index_limit')
        pin_end, table_end = off+spec['pin_size'], table+4*entries
        if not (fn and fn['size'] == spec['size'] and fn['size'] <= spec['pin_size']
                and 0 <= off <= pin_end <= len(image)
                and caller <= call and call+4 <= caller+fn['size'] and call % 2 == 0
                and index_limit is not None and 0 < entries <= index_limit
                and (entries == index_limit or spec.get('limitation'))
                and table % 4 == 0 and ROM_TABLE_START <= table < table_end <= ROM_TABLE_END
                and 0 <= lo < table_end-base <= len(image)
                and hashlib.sha256(image[off:pin_end]).hexdigest() == spec['sha256']
                and hashlib.sha256(image[lo:table_end-base]).hexdigest() == spec['table_sha256']):
            continue
        opcode = struct.unpack_from('<H', image, call-base)[0] & 0xf0ff
        if opcode not in (0x400b, 0x402b):  # jsr @Rn, jmp @Rn
            continue
        targets = set(struct.unpack_from('<%dI' % entries, image, lo))
        if spec.get('skips_null'):
            targets.discard(0)
        if opcode == 0x402b and any(caller <= t < caller+fn['size'] for t in targets):
            # A jump within this routine needs CFG edges, not a tail-call join.
            continue
        if targets and targets <= by_address.keys() and 0 not in targets:
            out[call] = sorted(targets)
    return out


def operands(text):
    op, _, args = text.partition(' ')
    return op, [p.strip() for p in re.split(r',(?![^(]*\))', args)] if args else []


def call_joins(image, base, fns):
    by_address = {f['address']: f for f in fns}
    joins = {}
    for call, spec in CALL_JOINS.items():
        fn = by_address.get(spec['function'])
        off = spec['function'] - base
        if (fn and fn['size'] == spec['size'] and off >= 0
                and hashlib.sha256(image[off:off+spec['pin_size']]).hexdigest() == spec['sha256']
                and all(target in by_address for target in spec['targets'])):
            joins[call] = spec['targets']
    return joins


def call_targets(site):
    return site.get('joined_targets', (site['target'],))


def pinned_span(image, base, address, size, digest):
    off = address - base
    return (0 <= off < off+size <= len(image)
            and hashlib.sha256(image[off:off+size]).hexdigest() == digest)


def indirect_calls(image, base, fns):
    """Validate reviewed call-site ABIs, without asserting any target address.

    Each review covers the whole caller and its referenced literal pool. An
    optional second pin covers independent binary evidence, such as a vtable.
    Only the listed ordinary JSRs and reviewed external tail JMPs are eligible.
    If present, results lists the value-producing sites; omitted sites are
    void. Without results, retain the legacy unknown-result call model.
    A stack_args review currently admits only the pinned one-word argument
    pushed immediately before a JSR. It is outgoing setup, not an entry read.
    """
    sizes = {f['address']: f['size'] for f in fns}
    reviewed = {}
    for entry, spec in INDIRECT_CALLS.items():
        size, pin_size = spec['size'], spec['pin_size']
        if (sizes.get(entry) != size or pin_size < size
                or not pinned_span(image, base, entry, pin_size, spec['sha256'])
                or not all(pinned_span(image, base, *pin) for pin in spec.get('support', ()))):
            continue
        results = spec.get('results')
        stack_args = spec.get('stack_args', {})
        if results is not None and (not results.keys() <= spec['sites'].keys()
                or any(regs not in ((), ('r0',), ('fr0',)) for regs in results.values())):
            continue
        if not stack_args.keys() <= spec['sites'].keys():
            continue
        for pc, (op, registers) in spec['sites'].items():
            if (not entry <= pc <= entry+size-4 or pc % 2
                    or op not in ('jsr', 'jmp') or not set(registers) <= set(ARGS)
                    or len(set(registers)) != len(registers)):
                continue
            opcode, = struct.unpack_from('<H', image, pc-base)
            if opcode & 0xf0ff != (0x400b if op == 'jsr' else 0x402b):
                continue
            if pc in stack_args:
                if op != 'jsr' or pc < entry+2 or stack_args[pc] != {0: pc-2}:
                    continue
                push, slot = (struct.unpack_from('<H', image, at-base)[0] for at in (pc-2, pc+2))
                if push & 0xff0f != 0x2f06 or 'r15' in uses_defs(shdis.decode(slot, pc+2)[0])[1]:
                    continue
            reviewed[pc] = dict(function=entry, op=op, inputs_consumed=registers,
                                size=size, pin_size=pin_size, sha256=spec['sha256'],
                                **({'result_registers': results.get(pc, ())} if results is not None else {}),
                                **({'stack_args': {str(k): v for k, v in stack_args[pc].items()}}
                                   if pc in stack_args else {}),
                                **({'support': spec['support']} if 'support' in spec else {}))
    return reviewed


def pinned_interfaces(image, base, fns, specs):
    sizes = {f['address']: f['size'] for f in fns}
    return {entry: spec for entry, spec in specs.items()
            if entry in spec['pins']
            and all(sizes.get(addr) == size <= pin_size and pinned_span(image, base, addr, pin_size, digest)
                   for addr, (size, pin_size, digest) in spec['pins'].items())}


def direct_branches_to(image, base, entry):
    """All relative branch encodings that target entry, including dead bytes."""
    hits = set()
    lo = max(0, entry-base-4098)
    hi = min(len(image)-1, entry-base+4094)
    for off in range(lo, hi+1, 2):
        if off+2 > len(image):
            break
        w, = struct.unpack_from('<H', image, off)
        if w >> 12 in (0xa, 0xb):           # BRA, BSR
            disp, sign = w & 0xfff, 0x800
        elif w >> 8 in (0x89, 0x8b, 0x8d, 0x8f):   # BT/BF, with and without slot
            disp, sign = w & 0xff, 0x80
        else:
            continue
        if base+off+4+2*(disp - 2*(disp & sign)) == entry:
            hits.add(base+off)
    return hits


def reviewed_private_query(image, base, entry, spec, incoming, table, row, digest):
    """Prove the C contract of a private entry without erasing raw register reads."""
    if digest != spec.get('private_image') or table or row['limits']:
        return None
    expected = spec['sites']
    observed = {s['address']: s for s in incoming}
    if (len(incoming) != len(expected) or observed.keys() != expected.keys()
            or direct_branches_to(image, base, entry) != expected.keys()):
        return None
    # No literal pointer to the helper or its cache/privileged address aliases.
    if any(struct.pack('<I', (entry & 0x1fffffff) | segment) in image
           for segment in range(0, 1 << 32, 1 << 29)):
        return None
    for pc, (caller, selector) in expected.items():
        site = observed[pc]
        if (site['caller'] != hx(caller) or site['tail'] or 'joined_targets' in site
                or site.get('fixed_query_inputs') != dict(selector=selector, unread=['r7'])):
            return None
    if (len(row['calls']) != 1 or set(row['inputs']) != {'r4','r5','r6','r7'}
            or row['stack']):
        return None
    tail, = row['calls']
    if not tail['tail'] or tail['target'] != spec['target']:
        return None
    return dict(registers=['r4','r5','r6'], unread=['r7'], selectors=sorted(
        selector for _, selector in expected.values()), sites=sorted(expected),
        image_sha256=digest, downstream=hx(spec['target']))


def variadic_abi(image, base, fns):
    return pinned_interfaces(image, base, fns, VARIADIC_ABI)


def reviewed_tail_result(spec, row, callee, caller_uses, forwarded=None):
    # A review may list earlier ordinary calls by exact (site, constant target).
    # Every decoded call must be one of them or the single terminal tail edge.
    # A None target admits only a JSR with its own byte-pinned INDIRECT_CALLS
    # review in this function.
    prior = spec.get('prior_calls', ())
    expected = {(call, target) for call, target in prior}
    if (row['exits'] or row['limits'] or callee['limits'] or len(expected) != len(prior)
            or len(row['calls']) != 1+len(prior)):
        return None
    tails = [s for s in row['calls'] if s['tail']]
    if len(tails) != 1:
        return None
    site, = tails
    if (site['address'] != spec['call'] or site['target'] != spec['target']
            or 'joined_targets' in site or 'indirect_abi' in site):
        return None
    earlier = [s for s in row['calls'] if not s['tail']]
    if ({(s['address'], s['target']) for s in earlier} != expected
            or any('joined_targets' in s or s['address'] >= site['address']
                   or (s['target'] is None) != ('indirect_abi' in s)
                   or ('indirect_abi' in s and s['indirect_abi']['op'] != 'jsr')
                   for s in earlier)):
        return None
    reg = spec['register']
    if any(r != reg for r in caller_uses):
        return None
    if (caller_uses == {reg} or (forwarded and forwarded['register'] == reg)
            or callee['exits'] and all(reg in regs for regs in callee['exits'].values())):
        return spec
    return None


def reviewed_forwarded_result(spec, row, callee, caller_uses):
    reg = spec['register']
    other = set(spec.get('other_exits', ()))
    if (row['limits'] or callee['limits'] or caller_uses - {reg}
            or len(row['calls']) != 1 or set(row['exits']) != {spec['rts']} | other
            or any(reg not in row['exits'][at] for at in other)
            or not callee['exits'] or not all(reg in regs for regs in callee['exits'].values())):
        return None
    site, = row['calls']
    if (not site['tail'] and site['address'] == spec['call'] and site['target'] == spec['target']
            and row['forwarded'].get(spec['rts'], {}).get(reg) == site['address']):
        return spec
    return None


def uses_defs(text):
    """Explicit uses/defs (including implicit r0/fr0, auto-index and mul results).
    Prologue saves are not semantic inputs. Unknown instructions are flagged by
    the analyzer and cannot support a high-confidence negative conclusion.
    """
    op, args = operands(text)
    reads, writes = set(REG.findall(text)), set()
    if not args:
        return reads, writes
    pure = op.startswith(('mov', 'extu.', 'exts.', 'swap.', 'sts', 'stc', 'fmov')) or op in {
        'neg', 'negc', 'not', 'fldi0', 'fldi1', 'float', 'fsts', 'fcnvsd', 'fcnvds'}
    modifies = op in {'add', 'addc', 'addv', 'sub', 'subc', 'subv', 'and', 'or', 'xor', 'xtrct',
        'shad', 'shld', 'dt', 'shll', 'shlr', 'shal', 'shar', 'shll2', 'shlr2', 'shll8', 'shlr8',
        'shll16', 'shlr16', 'rotl', 'rotr', 'rotcl', 'rotcr', 'div1', 'fadd', 'fsub', 'fmul',
        'fdiv', 'fneg', 'fabs', 'fsqrt', 'fsrra', 'fmac'}
    if (pure or modifies) and re.fullmatch(r'(?:r\d+|fr\d+|fpul|pr|mach|macl|fpscr|sr|gbr)', args[-1]):
        dest = args[-1]
        writes.add(dest)
        if pure:
            reads = set(REG.findall(','.join(args[:-1])))
    if op in ('lds', 'ldc', 'lds.l', 'ldc.l') and args:
        writes.add(args[-1])
        reads.discard(args[-1])
    if op in ('xor', 'sub') and len(args) == 2 and args[0] == args[1]:
        reads.discard(args[0])
    for a in args:
        for reg in re.findall(r'@-(r\d+)|@(r\d+)\+', a):
            writes.add(reg[0] or reg[1])
    if args[-1] == '@-r15' and not any(r in ARGS for r in REG.findall(','.join(args[:-1]))):
        # Save to private frame, including fr4-fr11 in assembly prologues.
        reads = {'r15'}
    if op == 'mova':
        reads.discard('r0')
        writes.add('r0')
    if op in ('mul.l', 'mulu.w', 'muls.w'):
        writes.add('macl')
    if op in ('dmulu.l', 'dmuls.l'):
        writes |= {'macl', 'mach'}
    if op == 'fmac':
        reads.add('fr0')
    if op == 'ftrc':
        writes.add('fpul')
        reads.discard('fpul')
    if op == 'flds':
        writes.add('fpul')
        reads.discard('fpul')
    return reads, writes


def fpu_uses_defs(text, mode):
    """Decode register effects under PR=0, including SZ-dependent FMOV.

    shdis spells FMOV operands as single registers regardless of SZ. Under
    SZ=1, bit zero of each encoded FPR selects the opposite bank, and the
    remaining bits select the even member of the pair in that bank.
    """
    op, args = operands(text)
    reads, writes = uses_defs(text)
    width = 4
    if op in ('fipr', 'ftrv'):
        dst = int(args[-1][2:])
        vector = {'fr%d' % i for i in range(dst, dst+4)}
        if op == 'fipr':
            src = int(args[0][2:])
            reads = vector | {'fr%d' % i for i in range(src, src+4)}
            writes = {'fr%d' % (dst+3)}
        else:
            reads = vector | {'xf%d' % i for i in range(16)}
            writes = vector
    elif op == 'fsca':
        dst = int(args[-1][2:])
        reads, writes = {'fpul'}, {'fr%d' % dst, 'fr%d' % (dst+1)}
    elif op.startswith('fmov'):
        # uses_defs omits scalar nonargument prologue saves. Only the entry
        # active FR12..FR15 have that callee-save convention.
        if args[-1] == '@-r15' and (mode or int(args[0][2:]) < 12):
            reads.add(args[0])
    if op.startswith('fmov') and mode & SZ_PAIRED:
        width = 8

        def pairs(regs):
            expanded = set()
            for r in regs:
                if r.startswith('fr'):
                    n = int(r[2:])
                    bank = 'xf' if n & 1 else 'fr'
                    expanded.update((bank+str(n & ~1), bank+str(n | 1)))
                else:
                    expanded.add(r)
            return expanded

        reads, writes = pairs(reads), pairs(writes)
    if mode & FR_SWAPPED:
        def swap(regs):
            return {('xf'+r[2:] if r.startswith('fr') else
                     'fr'+r[2:] if r.startswith('xf') else r) for r in regs}

        reads, writes = swap(reads), swap(writes)
    return reads, writes, width


def hx(a):
    return '%08x' % a


def inventory(root):
    return [dict(address=int(p[1], 16), size=int(p[2]), name=p[3])
            for line in (root/'functions.txt').read_text().splitlines()
            if (p := line.split()) and p[0] == 'F']


def inventory_hash(root):
    import renames
    text = renames.unrename((root/'functions.txt').read_text(), renames.ledger(root/'docs/matching/renames.json'))
    return hashlib.sha256(text.encode()).hexdigest()


def analyze(image, base, fn, callee_inputs=None, summaries=None, joins=None,
            indirect=None, proven_setup=None, fixed_query_inputs=None):
    """Must-definition and constant propagation over a delay-slot-aware CFG.
    Join by intersection, so a definition on another branch cannot hide an input.
    Calls kill caller-save values AFTER their delay slots. Stack aliases are
    relative to entry SP; loads above that frame are stack-input witnesses.
    """
    start, end = fn['address'], fn['address']+fn['size']
    code = shdis.reachable(image, base, start, end)
    decoded = {pc: shdis.decode(struct.unpack_from('<H', image, pc-base)[0], pc) for pc in code}
    summaries = summaries or {}
    joins = joins or {}
    indirect = indirect or {}
    proven_setup = proven_setup or {}
    fixed_query_inputs = fixed_query_inputs or {}
    opcodes = {pc: t.split(' ', 1)[0] for pc, (t, _, _, _) in decoded.items()}
    ops = set(opcodes.values())
    # A call may pass private FPU state (or leave a different bank selected).
    # Review such functions separately, as well as explicit writes to FPSCR,
    # opaque transfers and double-precision conversions.
    track_fpu = bool(ops & FPU_EXTENDED) and start not in HELPERS and not (
        ops & (CALLS | {'jmp', 'braf', 'rte', 'trapa', 'fcnvds', 'fcnvsd'})
        or any((op in DIRECT_BRANCHES and decoded[pc][3] not in code)
               or (op in DELAYED and pc+2 not in code) for pc, op in opcodes.items())
        or any('fpscr' in t for t, _, _, _ in decoded.values()))
    entry = {'r15': ('sp', 0)}
    if track_fpu:
        entry['fpscr_mode'] = 0
    states, queue = {}, deque([(start, (frozenset(), entry, {}, {}), frozenset())])
    inputs, stack, sites, limits, exits, forwarded, hidden_fpu = {}, {}, {}, set(), {}, {}, {}
    # may[pc]: R0/FR0 produced locally and unconsumed on at least one path (union join).
    # An exit where that holds on some but not all paths is not negative evidence.
    may, partial = {}, {}
    static_ranges = ()
    hidden_result = HIDDEN_RESULT_ABI.get(start)
    if not (hidden_result and fn['size'] == hidden_result['size']
            and pinned_span(image, base, start, hidden_result['pin_size'], hidden_result['sha256'])
            and summaries.get(hidden_result['target']) == HELPERS[hidden_result['target']]):
        hidden_result = None
    static = SLOW_MVN_STATIC.get(start)
    if (static and static['size'] == fn['size'] <= static['pin_size']
            and pinned_span(image, base, start, static['pin_size'], static['sha256'])
            and all(pinned_span(image, base, *pin) for pin in static.get('support', ()))):
        static_ranges = (static['bounds'],)
    disjoint_sites = {}
    disjoint = SLOW_MVN_DISJOINT.get(start)
    if (disjoint and disjoint['size'] == fn['size'] <= disjoint['pin_size']
            and pinned_span(image, base, start, disjoint['pin_size'], disjoint['sha256'])
            and all(pinned_span(image, base, *pin) for pin in disjoint.get('support', ()))):
        disjoint_sites = disjoint['sites']

    def jump_table(pc):
        """SHC's bounded word-offset table, using shdis's reachable targets.
        Refuse unknown computed jumps; do not fall through their data.
        """
        for prev in range(pc-2, max(start-2, pc-128), -2):
            if prev not in decoded:
                continue
            t, _, _, tab = decoded[prev]
            if t.startswith('mova ') and tab is not None:
                targets = []
                for i in range(256):
                    pos = tab+2*i
                    if not base <= pos < base+len(image)-1:
                        break
                    dest = pc+4+struct.unpack_from('<h', image, pos-base)[0]
                    if dest not in code:
                        break
                    targets.append(dest)
                return sorted(set(targets))
            if t.split()[0] in CALLS | {'rts', 'bra', 'braf'}:
                break
        return []

    def readmem(a, n):
        return int.from_bytes(image[a-base:a-base+n], 'little') if base <= a <= a+n <= base+len(image) else None

    def effects(pc, state):
        text = decoded[pc][0]
        mode = state[1].get('fpscr_mode')
        if track_fpu and mode is not None:
            return fpu_uses_defs(text, mode)
        return (*uses_defs(text), 4)

    def step(pc, state, reads, writes, fmov_width):
        defined, values, setup, results = state
        defined, values, setup, results = set(defined), dict(values), dict(setup), dict(results)
        text, pool, width, target = decoded[pc]
        op, args = operands(text)
        mode = values.get('fpscr_mode')
        if text.startswith('.word') or op == 'rte' or 'fpscr' in text or (
                (op in FPU_EXTENDED or FPU_PAIR.search(text)) and mode is None):
            limits.add(hx(pc)+': '+text)
        if mode is not None and op in ('frchg', 'fschg'):
            values['fpscr_mode'] = mode ^ (FR_SWAPPED if op == 'frchg' else SZ_PAIRED)
        for r in reads:
            if r in ARGS and r not in defined:
                inputs.setdefault(r, set()).add(pc)
            if track_fpu and r not in defined:
                if r.startswith('xf'):
                    hidden_fpu.setdefault(r, set()).add(pc)
                elif r == 'fpul' or r.startswith('fr') and r not in ARGS:
                    limits.add(hx(pc)+': private entry FPU input '+r)
            if r in ('r0', 'fr0') and r in results:
                site, reg = results[r]
                sites[site]['result_uses'].setdefault(reg, set()).add(pc)
            if r in results:
                results.pop(r, None)  # consumed scratch is not a return witness
        # Stack memory loads through r15 or a copied frame pointer.
        if args and op.startswith(('mov.', 'fmov')) and args[0].startswith('@'):
            m = re.fullmatch(r'@\((\d+|r0),(r\d+)\)', args[0])
            n = re.fullmatch(r'@(r\d+)\+?', args[0])
            reg = m[2] if m else n[1] if n else None
            off = 0
            if m and m[1] == 'r0':
                index = values.get('r0')
                off = None
                if index and index[0] == 'const':
                    # Effective addresses wrap at 32 bits. A negative offset
                    # in a long literal has the same meaning as a signed immediate.
                    off = ((index[1] + 0x80000000) & 0xffffffff) - 0x80000000
            elif m:
                off = int(m[1])
            v = values.get(reg)
            if v and v[0] == 'sp' and off is not None:
                for i in range(0, fmov_width, 4):
                    if v[1]+off+i >= 0:
                        stack.setdefault(v[1]+off+i, set()).add(pc)
        if len(args) == 2 and args[-1].startswith('@') and op.startswith(('mov.', 'fmov')):
            m = re.fullmatch(r'@\((\d+),(r\d+)\)', args[-1])
            n = re.fullmatch(r'@(r\d+)', args[-1])
            reg, off = (m[2], int(m[1])) if m else (n[1], 0) if n else (None, 0)
            v = values.get(reg)
            if v and v[0] == 'sp':
                for i in range(0, fmov_width, 4):
                    setup['stack:%d' % (v[1]+off+i)] = pc
        before = dict(values)
        for r in writes:
            defined.add(r)
            values.pop(r, None)
            setup[r] = pc
            if r in ('r0', 'fr0'):
                results[r] = (None, r)  # unconsumed local result
        if len(args) == 2 and args[1] in writes:
            dest = args[1]
            if op == 'mov' and args[0] in before:
                values[dest] = before[args[0]]
            elif op == 'mov' and args[0].startswith('#'):
                values[dest] = ('const', int(args[0][1:]))
            elif (hidden_result and pc == hidden_result['load']
                  and op == 'mov.l' and dest == 'r1'
                  and before.get('r15') == ('sp', -12)
                  and args[0] == '@(12,r15)'):
                values[dest] = ('hidden_result', hidden_result['stack_offset'])
            elif pool is not None:
                val = readmem(pool, width)
                if val is not None:
                    if width == 2 and val & 0x8000:
                        val -= 0x10000
                    values[dest] = ('const', val)
            elif op == 'add' and args[0].startswith('#') and dest in before:
                kind, val = before[dest]
                values[dest] = (kind, val+int(args[0][1:]))
            elif op == 'add' and dest in before and args[0] in before:
                a, b = before[dest], before[args[0]]
                if a[0] == 'const' or b[0] == 'const':
                    values[dest] = ('sp' if 'sp' in (a[0], b[0]) else 'const', a[1]+b[1])
            elif op == 'sub' and dest in before and args[0] in before and before[args[0]][0] == 'const':
                # SHC allocates an outgoing aggregate block with sub rN,r15.
                kind, val = before[dest]
                values[dest] = (kind, val-before[args[0]][1])
        for a in args:
            m = re.fullmatch(r'@-(r\d+)|@(r\d+)\+', a)
            if m:
                r = m[1] or m[2]
                # Integer loads into their own postincrement base overwrite it.
                if m[2] and op.startswith('mov.') and args[-1] == r:
                    continue
                if r in before:
                    kind, val = before[r]
                    size = (fmov_width if op.startswith('fmov') else
                            1 if op.endswith('.b') else 2 if op.endswith('.w') else 4)
                    values[r] = (kind, val+(-size if m[1] else size))
        if op == 'mova':
            values['r0'] = ('const', target)
        return frozenset(defined), values, setup, results

    while queue:
        pc, incoming, maybe = queue.popleft()
        if pc not in decoded:
            continue
        if pc in states:
            old = states[pc]
            incoming = (old[0] & incoming[0], *[
                {k: v for k, v in old[i].items() if incoming[i].get(k) == v} for i in range(1, 4)])
            maybe = may[pc] | maybe
            if old == incoming and maybe == may[pc]:
                continue
        states[pc], may[pc] = incoming, maybe
        text, _, _, target = decoded[pc]
        op, args = operands(text)
        # Resolve the jump target BEFORE executing its delay slot.
        dest = incoming[1].get(args[0].lstrip('@')) if args else None
        if op in ('jsr', 'jmp', 'bsrf', 'braf'):
            target = dest[1] if dest and dest[0] == 'const' else None
            if target is not None and op in ('bsrf', 'braf'):
                target = (target+pc+4) & 0xffffffff
        # A local result is not a call result; avoid indexing a missing site.
        state = (incoming[0], incoming[1], incoming[2], {r:v for r,v in incoming[3].items() if v[0] is not None})
        local_results = {r:v for r,v in incoming[3].items() if v[0] is None}
        reads, writes, width = effects(pc, state)
        local_results = {r:v for r,v in local_results.items() if r not in reads | writes}
        state = step(pc, state, reads, writes, width)
        state = (*state[:3], {**local_results, **state[3]})
        maybe = maybe - reads - writes
        if op in DELAYED and pc+2 in decoded:
            # step() distinguishes locally produced and call-produced values.
            loc = {r:v for r,v in state[3].items() if v[0] is None}
            rr, ww, width = effects(pc+2, state)
            state = step(pc+2, (*state[:3], {r:v for r,v in state[3].items() if v[0] is not None}),
                         rr, ww, width)
            state = (*state[:3], {**{r:v for r,v in loc.items() if r not in rr | ww}, **state[3]})
            maybe = maybe - rr - ww
        tail = op in ('bra', 'jmp') and (target is None or not start <= target < end)
        if track_fpu and (op == 'rts' or tail) and state[1].get('fpscr_mode') != 0:
            limits.add(hx(pc)+': FPSCR.FR/SZ not restored on all paths')
        if op in CALLS or tail:
            joined = joins.get(pc, {})
            if joined:
                target = None
            site = sites.setdefault(pc, dict(address=pc, target=target, tail=tail, setup={}, stack_setup={}, result_uses={}))
            if joined:
                site['joined_targets'] = sorted(joined)
                if pc in proven_setup:
                    site['literal_join_setup'] = {hx(t): sorted(regs) for t, regs in sorted(proven_setup[pc].items())}
            if site['target'] != target:
                site['target'] = None
                limits.add(hx(pc)+': path-dependent call target')
            for reg in ARGS:
                if reg in state[2]:
                    site['setup'].setdefault(reg, set()).add(state[2][reg])
            sp = state[1].get('r15')
            if sp and sp[0] == 'sp':
                for key, at in state[2].items():
                    if key.startswith('stack:'):
                        offset = int(key[6:])-sp[1]
                        if offset >= 0:
                            site['stack_setup'].setdefault(str(offset), set()).add(at)
            fixed = fixed_query_inputs.get(pc)
            ignored = None
            if fixed and not joined and not tail:
                caller, query, request = fixed
                if start == caller and target == query and state[1].get('r5') == ('const', request):
                    ignored = 'r7'
                    site['fixed_query_inputs'] = dict(selector=request, unread=['r7'])
                else:
                    # Retain requirements when a must-join loses the selector.
                    site.pop('fixed_query_inputs', None)
            for callee in joined or (target,):
                for reg in (callee_inputs or {}).get(callee, ()):
                    if (reg != ignored and reg not in state[0] and reg not in joined.get(callee, {})
                        and reg not in proven_setup.get(pc, {}).get(callee, ())):
                        inputs.setdefault(reg, set()).add(pc)
            if target is None and not joined:
                review = indirect.get(pc)
                if review and review['function'] == start and review['op'] == op:
                    site['indirect_abi'] = review
                    for reg in review['inputs_consumed']:
                        if reg not in state[0]:  # includes writes in the delay slot
                            inputs.setdefault(reg, set()).add(pc)
                else:
                    limits.add(hx(pc)+': unresolved indirect call')
            summary = summaries.get(target)
            if summary and summary['kind'] in ('quick_odd_copy', 'quick_evn_copy', 'quick_mvn_copy'):
                size = state[1].get('r0')
                if summary['kind'] == 'quick_mvn_copy':
                    ok_sz = size is not None and size[0] == 'const' and size[1] >= 4 and size[1] % 4 == 0
                else:
                    sizes = range(4, 64, 8) if summary['kind'] == 'quick_odd_copy' else range(8, 72, 8)
                    ok_sz = size is not None and size[0] == 'const' and size[1] in sizes
                if not ok_sz:
                    limits.add(hx(pc)+': '+summary['kind']+' preservation requires witnessed supported R0 size')
                    summary = None
                else:
                    site['summary_size'] = size[1]
            # A pinned block copy is SHC's by-value aggregate transfer. A source
            # above the entry SP reads incoming stack argument words; a stack
            # destination is outgoing setup for the next call (not cleared by
            # this private-ABI copy). Only the witnessed R0 size is recorded.
            carried = {}
            if summary and summary['kind'] == 'slow_mvn':
                result = (hidden_result if hidden_result and pc == hidden_result['call']
                          and not tail and target == hidden_result['target'] else None)
                d_count = disjoint_sites.get(pc) if not tail else None
                admit, transfer, reason = slow_mvn_site(state[1], static_ranges, result, d_count)
                site['slow_mvn'] = dict(admitted=admit, transfer=transfer, reason=reason)
                if reason:
                    limits.add(hx(pc)+': slow_mvn: '+reason)
                if not admit:
                    summary = None   # generic clobber; no copy evidence
                elif transfer and transfer['src'][0] == 'sp' and isinstance(transfer['dst'], int):
                    # Existing SP-to-SP setup evidence. A source above entry
                    # SP reads incoming argument bytes.
                    carried = {'stack:%d' % (transfer['dst']+i): pc for i in range(transfer['size'])}
                    for i in range(transfer['size']):
                        if transfer['src'][1]+i >= 0:
                            stack.setdefault(transfer['src'][1]+i, set()).add(pc)
                # Static-object copies are recorded at the helper call only.
                # There is no memory model to establish the copied values
                # still reach a later call after intervening stores.
            if summary and summary['kind'] in ('quick_odd_copy', 'quick_evn_copy', 'quick_mvn_copy'):
                src, dst = state[1].get('r2'), state[1].get('r1')
                if src and src[0] == 'sp' and src[1] >= 0 and src[1] % 4 == 0:
                    for i in range(0, site['summary_size'], 4):
                        stack.setdefault(src[1]+i, set()).add(pc)
                if dst and dst[0] == 'sp' and dst[1] % 4 == 0:
                    carried = {'stack:%d' % (dst[1]+i): pc for i in range(0, site['summary_size'], 4)}
            killed = set(summary['clobber']) if summary else CLOBBER
            result_regs = (summary['results'] if summary else
                           site.get('indirect_abi', {}).get('result_registers', ('r0', 'fr0')))
            maybe = maybe - killed - set(result_regs)
            if summary:
                site['reviewed_summary'] = hx(target)
            state = (state[0] | killed, {r:v for r,v in state[1].items() if r not in killed}, carried,
                     {**{r:v for r,v in state[3].items() if r not in killed},
                      **{r:(pc,r) for r in result_regs}})
        maybe = frozenset(maybe | {r for r,v in state[3].items() if v[0] is None})
        if op == 'rts':
            # Calls clobber both result registers. A register left by a call
            # without any local definition is not evidence of a C result.
            exits[pc] = sorted(r for r,v in state[3].items() if v[0] is None)
            forwarded[pc] = {r:v[0] for r,v in state[3].items() if v[0] is not None}
            partial[pc] = sorted(maybe-set(exits[pc]))
        if op == 'braf':
            targets = jump_table(pc)
            if targets:
                for dest in targets:
                    queue.append((dest, state, maybe))
            else:
                limits.add(hx(pc)+': unresolved computed branch')
        if op in DIRECT_BRANCHES or op == 'jmp' and target in code:
            if target in code:
                queue.append((target, state, maybe))
        if op not in ('rts', 'rte', 'bra', 'jmp', 'braf'):
            queue.append((pc+(4 if op in DELAYED else 2), state, maybe))
    # Only CFG blocks actually visited contribute; an unresolved computed jump
    # cannot manufacture evidence from a linear decode of its table.
    summary = summaries.get(start)
    reviewed = {}
    if track_fpu:
        reviewed['fpu_evidence'] = dict(entry='SHC FPSCR.PR=0, FPSCR.SZ=0; XF is the entry-inactive bank',
                                        hidden_inputs={r: sorted(pcs) for r, pcs in sorted(hidden_fpu.items())})
    if summary:
        # A raw single-bank decode of matrix stores reads the wrong physical
        # registers. Keep that decode's limitations as reviewed evidence, and
        # replace only with the exact witnessed interface of the pinned body.
        reviewed = dict(reviewed_summary=summary, reviewed_limitations=sorted(limits))
        inputs = {r:set(v) for r,v in summary['inputs'].items()}
        limits = set(summary['limitations']) if summary['kind'] in ('quick_odd_copy', 'quick_evn_copy', 'quick_mvn_copy', 'slow_mvn', 'context_switch') else set()
        partial = {}
        if 'exits' in summary:
            exits = {at:list(regs) for at, regs in summary['exits'].items()}
        elif summary['kind'] == 'matrix_push':
            exits = summary['exits']
        elif summary['kind'] == 'matrix_store':
            exits = summary['exits']
        elif summary['kind'] == 'matrix_load':
            exits = summary['exits']   # alternate-bank loads are not FR0 results
    fpscr = FPSCR_MODE_PINS.get(start)
    if (fpscr and not summary and not track_fpu and fn['size'] == fpscr['size'] <= fpscr['pin_size']
            and pinned_span(image, base, start, fpscr['pin_size'], fpscr['sha256'])
            and limits == {hx(pc)+': '+text for pc, text in fpscr['sites'].items()}):
        # The byte-pinned save/set/restore sites are the only limitations.
        reviewed['reviewed_limitations'] = sorted(limits)
        reviewed['fpscr_mode_review'] = dict(mode=fpscr['mode'], sites=sorted(fpscr['sites']))
        limits = set()
    paired = FPU_PAIR_INPUT_PINS.get(start)
    if (paired and not summary and not track_fpu and fn['size'] == paired['size'] <= paired['pin_size']
            and pinned_span(image, base, start, paired['pin_size'], paired['sha256'])
            and all(inputs.get(r) == set(pcs) for r, pcs in paired['inputs'].items())):
        # Only the exact byte-pinned paired-load sites are dropped.
        reviewed['fpu_pair_review'] = {r: sorted(pcs) for r, pcs in sorted(paired['inputs'].items())}
        inputs = {r:v for r,v in inputs.items() if r not in paired['inputs']}
    if hidden_result and not limits and not inputs and set(exits) == {hidden_result['rts']} and len(sites) == 1:
        slot = hidden_result['stack_offset']
        transfer = sites.get(hidden_result['call'], {}).get('slow_mvn', {}).get('transfer')
        if (transfer and transfer['dst'] == ['hidden_result', slot]
                and stack == {slot: {hidden_result['load']}}
                and not any(exits.values()) and not any(forwarded.values()) and not any(partial.values())):
            del stack[slot]  # Hidden address slot, not a C parameter.
            reviewed['hidden_result_abi'] = hidden_result
    return dict(inputs={r:sorted(v) for r,v in sorted(inputs.items())},
                stack={str(k):sorted(v) for k,v in sorted(stack.items())},
                calls=[dict(s, setup={r:sorted(v) for r,v in sorted(s['setup'].items())},
                            stack_setup={r:sorted(v) for r,v in sorted(s['stack_setup'].items())},
                            result_uses={r:sorted(v) for r,v in sorted(s['result_uses'].items())})
                       for _,s in sorted(sites.items())], limits=sorted(limits), exits=exits, forwarded=forwarded,
                partial={at:regs for at, regs in sorted(partial.items()) if regs}, **reviewed)


def ordinary_call_abi(entry, evidence, nonstandard):
    # A constant not in the inventory is discovered as a limitation when
    # generating rows. Apply the same test here, before granting preservation.
    return (entry in evidence and entry not in nonstandard and not evidence[entry]['limits']
            and all(t in evidence for site in evidence[entry]['calls']
                    for t in call_targets(site) if t is not None))


def literal_call_joins(image, base, fn, evidence, callee_evidence, reviewed, nonstandard=()):
    """Prove a finite set of literal-loaded JSR targets and each target's setup.

    The normal must-join is deliberately lossy. This secondary pass partitions
    states by the one target register's reaching literal, and intersects actual
    ABI setup within each partition. It does not infer contracts for callbacks
    from register writes or discard an unknown predecessor. Only ordinary JSRs
    in a fully decoded direct-control-flow body are eligible.
    """
    candidates = {int(limit.split(':', 1)[0], 16) for limit in evidence['limits']
                  if limit.endswith(': path-dependent call target')}
    if not candidates:
        return {}
    start, end = fn['address'], fn['address']+fn['size']
    decoded = {}
    successors = {}
    forbidden = {'braf', 'jmp', 'rte', 'trapa', 'sleep', 'ldtlb', 'frchg', 'fschg'}

    def supported(text, op, args):
        # Neither GPR bank changes nor an unmodeled FP register bank can
        # certify that a setup write reached the call in the ABI register.
        return (op not in forbidden and op != '.word' and 'sr' not in args
                and 'fpscr' not in args and not FPU_PAIR.search(text))
    # Enumerate all edges directly. Do not use shdis's heuristic table targets.
    work = [start]
    while work:
        pc = work.pop()
        if pc in successors:
            continue
        if pc & 1 or not start <= pc < end or not base <= pc <= base+len(image)-2:
            return {}
        text, pool, width, target = shdis.decode(struct.unpack_from('<H', image, pc-base)[0], pc)
        op, args = operands(text)
        if not supported(text, op, args):
            return {}
        decoded[pc] = op, args, pool, width, uses_defs(text)[1]
        size = 2
        if op in DELAYED:
            if pc+4 > end or pc+4 > base+len(image):
                return {}
            t, p, w, _ = shdis.decode(struct.unpack_from('<H', image, pc+2-base)[0], pc+2)
            sop, sa = operands(t)
            if sop in DELAYED | DIRECT_BRANCHES or not supported(t, sop, sa):
                return {}
            decoded[pc+2] = sop, sa, p, w, uses_defs(t)[1]
            size = 4
        if op in DIRECT_BRANCHES and not start <= target < end:
            return {}  # an unmodeled tail (or bad in-function boundary)
        if op in DIRECT_BRANCHES:
            successors[pc] = (target,) if op == 'bra' else (target, pc+size)
        else:
            successors[pc] = () if op == 'rts' else (pc+size,)
        work.extend(successors[pc])
    slots = {pc+2 for pc in successors if decoded[pc][0] in DELAYED}
    if slots & successors.keys():  # a second entry into a delay slot is not modeled
        return {}

    candidate_regs = {pc: decoded[pc][1][0][1:] for pc in candidates & successors.keys()
                      if decoded[pc][0] == 'jsr' and pc not in reviewed}
    arg_regs = set(ARGS)
    known = {site['address']: tuple(t for t in call_targets(site) if t is not None)
             for site in evidence['calls']}

    def transfer(pc, reg, value, setup):
        op, args, pool, width, writes = decoded[pc]
        if reg in writes:
            # No memory dereferences beyond the actual PC-relative long
            # load, and no guessed pointer from runtime memory or C.
            value = None
            if (op == 'mov.l' and args[-1] == reg and width == 4 and pool is not None
                    and base <= pool <= base+len(image)-4
                    and pool not in decoded and pool+2 not in decoded):
                candidate, = struct.unpack_from('<I', image, pool-base)
                if candidate in callee_evidence:
                    value = candidate
        setup |= writes & arg_regs
        return value, setup

    result = {}
    for reg in sorted(set(candidate_regs.values())):
        initial = (start, None)
        facts = {initial: frozenset()}
        queue = deque([initial])
        refused = False
        while queue:
            pc, value = key = queue.popleft()
            op, args, _, _, _ = decoded[pc]
            if op == 'jsr' and args == ['@'+reg]:
                targets = (value,) if value is not None else ()
            else:
                targets = known.get(pc, ())
            current, setup = transfer(pc, reg, value, facts[key])
            if op in DELAYED:
                current, setup = transfer(pc+2, reg, current, setup)
            if op in CALLS:
                # Use the same SHC call-preservation model as analyze, but
                # never retain a literal through an opaque call.
                if (reg in CLOBBER or not targets
                        or any(not ordinary_call_abi(t, callee_evidence, nonstandard) for t in targets)):
                    current = None
                setup = frozenset()
            for dest in successors[pc]:
                next_key = dest, current
                previous = facts.get(next_key)
                new = setup if previous is None else previous & setup
                if previous != new:
                    facts[next_key] = new
                    queue.append(next_key)
            if len(facts) > 8192:
                refused = True
                break
        if refused:
            continue
        for pc, register in candidate_regs.items():
            if register != reg:
                continue
            alternatives = [(value, setup) for (at, value), setup in facts.items() if at == pc]
            if not 2 <= len(alternatives) <= 8 or any(value is None for value, _ in alternatives):
                continue
            accepted = {}
            for target, setup in alternatives:
                _, setup = transfer(pc+2, reg, target, setup)
                callee = callee_evidence[target]
                if (not ordinary_call_abi(target, callee_evidence, nonstandard)
                        or callee['stack'] or not callee['inputs'].keys() <= setup):
                    break
                accepted[target] = frozenset(setup)
            else:
                result[pc] = accepted
    return result


_work = None


def _run(function):
    return function['address'], _work(function)


def parallel(work, fns):
    """{address: work(function)} in list order. Forked workers inherit the arguments, so only results are copied."""
    global _work
    _work = work
    with multiprocessing.get_context('fork').Pool(min(8, os.cpu_count() or 1)) as pool:
        return dict(pool.map(_run, fns, chunksize=32))


def generate(root=ROOT):
    image = (root/'orig/1ST_READ.BIN').read_bytes()
    base = int((root/'BASE').read_text(), 16)
    fns = inventory(root)
    summaries = helper_summaries(image, base, fns)
    tables = dispatch_tables(image, base, fns)
    joins = call_joins(image, base, fns)
    for call, targets in tables.items():
        spec = DISPATCH_TABLES[call]
        if spec['entries'] == spec['index_limit'] and not spec.get('limitation'):
            joins[call] = {target: {} for target in targets}
    variadics = variadic_abi(image, base, fns)
    entry_callbacks = pinned_interfaces(image, base, fns, ENTRY_CALLBACK_ABI)
    direct_unused = pinned_interfaces(image, base, fns, DIRECT_UNUSED_INPUT_ABI)
    stack_aggregates = pinned_interfaces(image, base, fns, STACK_AGGREGATE_ABI)
    tail_results = pinned_interfaces(image, base, fns, TAIL_RESULT_ABI)
    forwarded_results = pinned_interfaces(image, base, fns, FORWARDED_RESULT_ABI)
    fixed_queries = pinned_interfaces(image, base, fns, FIXED_QUERY_INPUT_ABI)
    image_sha = hashlib.sha256(image).hexdigest()
    fixed_query_inputs = {site: (caller, query, selector)
                          for query, spec in fixed_queries.items()
                          for site, (caller, selector) in spec['sites'].items()
                          if caller in spec['pins'] and spec['target'] in spec['pins']}
    indirect = indirect_calls(image, base, fns)
    pinned_functions = {review['function'] for review in indirect.values()}
    by_address = {f['address']:f for f in fns}

    def solve_inputs(active_joins, proven_setup=None):
        evidence = parallel(lambda f: analyze(image, base, f, summaries=summaries, joins=active_joins, indirect=indirect,
                                              proven_setup=proven_setup, fixed_query_inputs=fixed_query_inputs), fns)
        # Wrappers may pass untouched incoming registers. Solve these dependencies,
        # monotonically, without importing any C declaration into the evidence.
        inputs = {a:set(e['inputs']) for a,e in evidence.items()}
        reverse = {}
        for address, e in evidence.items():
            for site in e['calls']:
                for target in call_targets(site):
                    reverse.setdefault(target, set()).add(address)
        pending = deque(sorted({a for v in reverse.values() for a in v}))
        queued = set(pending)
        while pending:
            address = pending.popleft()
            queued.remove(address)
            new = analyze(image, base, by_address[address], inputs, summaries, active_joins,
                          indirect, proven_setup, fixed_query_inputs)
            evidence[address] = new
            if set(new['inputs']) != inputs[address]:
                inputs[address] = set(new['inputs'])
                for caller in sorted(reverse.get(address, set())-queued):
                    queued.add(caller)
                    pending.append(caller)
        return evidence

    evidence = solve_inputs(joins)
    proposed = {}
    nonstandard = summaries.keys() | variadics.keys() | entry_callbacks.keys() | {
        a for a, e in evidence.items() if 'hidden_result_abi' in e}
    for address, e in evidence.items():
        proposed.update(literal_call_joins(image, base, by_address[address], e, evidence,
                                         joins.keys() | indirect.keys(), nonstandard))
    # New edges may give a callee more requirements. Repeat after dropping any
    # proof whose premises no longer hold. Never use it to infer ambiguous inputs.
    while proposed:
        active_joins = {**joins, **{pc: {target: {} for target in targets}
                                   for pc, targets in proposed.items()}}
        candidate = solve_inputs(active_joins, proposed)
        valid = {pc: targets for pc, targets in proposed.items() if all(
            ordinary_call_abi(t, candidate, nonstandard) and not candidate[t]['stack']
            and candidate[t]['inputs'].keys() <= setup for t, setup in targets.items())}
        if valid == proposed:
            evidence, joins = candidate, active_joins
            break
        proposed = valid
    # Demand for returned registers propagates through tail calls/wrappers.
    demand = {a:set() for a in evidence}
    for e in evidence.values():
        for site in e['calls']:
            for target in call_targets(site):
                if target in demand:
                    demand[target].update(site['result_uses'])
    # A partial table contributes positive result-use evidence for its reviewed prefix.
    table_callers = {}
    for address, e in evidence.items():
        for site in e['calls']:
            if site['target'] is None and site['address'] in tables and site['address'] not in joins:
                spec = DISPATCH_TABLES[site['address']]
                for target in tables[site['address']]:
                    demand[target].update(site['result_uses'])
                    table_callers.setdefault(target, []).append(dict(
                        caller=hx(address), call=hx(site['address']), table=hx(spec['table']),
                        result_uses=site['result_uses'], limitation=spec['limitation']))
    while True:
        changed = False
        for address, e in evidence.items():
            by_site = {s['address']:s for s in e['calls']}
            for reg in sorted(demand[address]):
                sources = {f[reg] for f in e['forwarded'].values() if reg in f}
                sources |= {s['address'] for s in e['calls'] if s['tail']}
                for source in sources:
                    site = by_site.get(source)
                    if site:
                        new_targets = [target for target in call_targets(site)
                                       if target in demand and reg not in demand[target]]
                        if new_targets:
                            for target in new_targets:
                                demand[target].add(reg)
                            # The rts is the evidence address for forwarded use.
                            site['result_uses'].setdefault(reg, []).extend(sorted(e['forwarded']))
                            changed = True
        if not changed:
            break
    callers = {f['address']:[] for f in fns}
    for f in fns:
        for site in evidence[f['address']]['calls']:
            for target in call_targets(site):
                if target in callers:
                    setup = {**site['setup'], **{reg: [pc] for reg, pc in
                             joins.get(site['address'], {}).get(target, {}).items()}}
                    callers[target].append(dict(site, caller=hx(f['address']), target=target, setup=setup))
    verified_forwarded = {
        address: reviewed_forwarded_result(spec, evidence[address], evidence[spec['target']], demand[address])
        for address, spec in forwarded_results.items()
    }
    rows = {}
    for f in fns:
        e, incoming = evidence[f['address']], callers[f['address']]
        # A constant target is not necessarily a listed function entry (there
        # are secondary entries and platform calls). Its ABI cannot be supplied
        # by an unrelated declaration or by the enclosing function's entry ABI.
        e['limits'] = sorted(set(e['limits']) | {
            hx(site['address'])+': unlisted call target '+hx(site['target'])
            for site in e['calls'] if site['target'] is not None and site['target'] not in by_address
            and not (site['tail'] and f['address'] in pinned_functions
                     and PLATFORM_TAIL_CALLS.get(site['address']) == (f['address'], site['target']))})
        used = sorted(demand[f['address']])
        returned = sorted({r for rs in e['exits'].values() for r in rs})
        # A local R0/FR0 that reaches an exit on some path only is not negative evidence.
        maybe = sorted({r for rs in e['partial'].values() for r in rs})
        kind = used[0] if len(used) == 1 else 'ambiguous' if used else \
            'unknown' if returned or maybe or e['limits'] or not e['exits'] else 'void'
        tail_result = tail_results.get(f['address'])
        if tail_result:
            target = tail_result['target']
            tail_result = reviewed_tail_result(tail_result, e, evidence[target], demand[target],
                                               verified_forwarded.get(target))
            if tail_result and (not used or used == [tail_result['register']]):
                kind = tail_result['register']
            else:
                tail_result = None
        # The single reviewed indirect tail is the only exit. Earlier ordinary
        # calls to listed constant targets cannot supply the result.
        tails = [s for s in e['calls'] if s['tail']]
        earlier = [s for s in e['calls'] if not s['tail']]
        if (not e['limits'] and not e['exits'] and len(tails) == 1
                and all(s['target'] in by_address and 'joined_targets' not in s
                        and s['address'] < tails[0]['address'] for s in earlier)):
            site, = tails
            review = site.get('indirect_abi', {})
            if 'result_registers' in review:
                result = next(iter(review['result_registers']), 'void')
                if not used or used == [result]:
                    kind = result
                    tail_result = dict(call=site['address'], register=result, indirect=True)
        forwarded_result = verified_forwarded.get(f['address'])
        if forwarded_result and not e['limits']:
            kind = forwarded_result['register']
        else:
            forwarded_result = None
        aggregate_result = e.get('hidden_result_abi')
        if aggregate_result:
            if used or e['limits']:
                e['limits'] = sorted(set(e['limits']) | {'hidden aggregate result conflicts with other ABI evidence'})
            else:
                kind = 'aggregate'
        exceptions = []
        for site in incoming:
            extra = sorted(set(site['setup'])-set(e['inputs']))
            if extra:
                exceptions.append(dict(caller=site['caller'], call=hx(site['address']),
                    extra_setup=extra, reason='Caller sets these ABI registers, but the callee never consumes their entry values. '
                    'Keep the historical call shape; register setup alone does not prove a C parameter.'))
        query_spec = fixed_queries.get(f['address'])
        private_query = reviewed_private_query(
            image, base, f['address'], query_spec, incoming,
            table_callers.get(f['address']), e, image_sha) if query_spec else None
        rows[hx(f['address'])] = dict(name=f['name'], size=f['size'],
            arguments=e['inputs'], stack_arguments=e['stack'],
            **({'private_query_abi': private_query} if private_query else {}),
            return_evidence=dict(kind=kind, caller_uses=used, unconsumed_at_exits=e['exits'],
                                 forwarded_at_exits=e['forwarded'],
                                 **({'tail_result_abi': tail_result} if tail_result else {}),
                                 **({'forwarded_result_abi': forwarded_result} if forwarded_result else {}),
                                 **({'hidden_result_abi': aggregate_result} if aggregate_result else {}),
                                 **({'path_unconsumed_at_exits': e['partial']} if e['partial'] else {})),
            callers=incoming, calls=e['calls'], exceptions=exceptions,
            **({'table_callers': table_callers[f['address']]} if f['address'] in table_callers else {}),
            **({'variadic_abi': variadics[f['address']]} if f['address'] in variadics else {}),
            **({'entry_callback_abi': entry_callbacks[f['address']]} if f['address'] in entry_callbacks else {}),
            **({'direct_unused_input_abi': dict(registers=list(direct_unused[f['address']]['registers']),
                callers=['%08x' % c for c in direct_unused[f['address']]['callers']])} if f['address'] in direct_unused else {}),
            **({'stack_aggregate_abi': dict(stack_bytes=stack_aggregates[f['address']]['stack_bytes'],
                **({'parameters': list(stack_aggregates[f['address']]['parameters'])}
                   if 'parameters' in stack_aggregates[f['address']] else {}),
                callers=['%08x' % c for c in stack_aggregates[f['address']]['callers']])} if f['address'] in stack_aggregates else {}),
            confidence='partial' if e['limits'] else 'reachable_cfg', limitations=e['limits'],
            **{k:e[k] for k in ('reviewed_summary', 'reviewed_limitations', 'fpu_evidence', 'fpscr_mode_review', 'fpu_pair_review')
               if k in e})
    return dict(schema=1, image_sha256=image_sha,
        inventory_sha256=inventory_hash(root),
        analyzer_sha256=hashlib.sha256(Path(__file__).read_bytes()).hexdigest(),
        disassembler_sha256=hashlib.sha256((root/'tools/shdis.py').read_bytes()).hexdigest(),
        method='SHC single-precision ABI; must-definition CFG; byte-pinned helper summaries and reviewed ROM call tables; '
        'explicit reads plus transitive resolved-call inputs and byte-pinned indirect-call ABI inputs; '
        'setup since preceding call; pointers and integers are one ABI kind; unknowns are not negative evidence',
        functions=rows)


SCALAR_LAYOUT = (
    (re.compile(r'\bchar\b'), 1),
    (re.compile(r'\bshort\b'), 2),
    (re.compile(r'\b(?:int|long|unsigned|signed|float|enum\s+\w+)\b'), 4),
)


def _scalar_layout(spec):
    """Size/alignment of a non-pointer scalar declaration specifier, else None.
    double and long long are refused: SHC -fpu=single layout is not proven here."""
    if re.search(r'\b(?:double|long\s+long|void|union)\b', spec):
        return None
    for pattern, size in SCALAR_LAYOUT:
        if pattern.search(spec):
            return size
    return None


def aggregate_sizes(text):
    """Layouts of plain struct types defined in a C source, by type name.

    Conservative: members must be char/short/int/long/float/enum scalars,
    pointers, fixed integer-literal arrays or structs already resolved here.
    Bitfields, unions, double, long long, anonymous nested structs and
    non-literal array bounds leave the type unresolved (absent from the map).
    Natural SH-4 alignment; size padded to the largest member alignment.
    """
    body = re.sub(r'/\*.*?\*/|//[^\n]*', ' ', text, flags=re.S)
    body = re.sub(r'^\s*#.*$', ' ', body, flags=re.M)
    out = {}
    pat = re.compile(r'\b(typedef\s+)?struct\s*(\w+)?\s*\{([^{}]*)\}\s*(\w+)?\s*;'
                     r'|\btypedef\s+struct\s+(\w+)\s+(\w+)\s*;')
    for m in pat.finditer(body):
        alias_tag, alias = m.group(5), m.group(6)
        if alias:
            layout = out.get('struct '+alias_tag)
            if layout is not None:
                out[alias] = layout
            continue
        typedef, tag, members, name = m.group(1), m.group(2), m.group(3), m.group(4)
        layout = _struct_layout(members, out)
        if layout is None:
            continue
        if tag:
            out['struct '+tag] = layout
        if typedef and name:
            out[name] = layout
    return {k: v for k, v in out.items()}


def _struct_layout(members, known):
    offset, align = 0, 1
    for decl in members.split(';'):
        decl = decl.strip()
        if not decl:
            continue
        if ':' in decl:
            return None
        m = re.match(r'((?:(?:const|volatile|signed|unsigned|struct|enum)\s+)*\w+(?:\s+(?:int|char|long))?)\s+(.*)$', decl)
        if not m:
            return None
        spec, declarators = m.group(1), m.group(2)
        for d in declarators.split(','):
            d = d.strip()
            dm = re.fullmatch(r'(\**)\s*\w+\s*((?:\[\s*\d+\s*\])*)', d)
            if not dm:
                return None
            count = 1
            for n in re.findall(r'\d+', dm.group(2)):
                count *= int(n)
            if dm.group(1):
                size = a = 4
            else:
                key = spec.strip()
                if key in known:
                    size, a = known[key]['size'], known[key]['align']
                else:
                    size = _scalar_layout(spec)
                    if size is None:
                        return None
                    a = size
            offset = (offset + a - 1) // a * a + size * count
            align = max(align, a)
    if offset == 0:
        return None
    return dict(size=(offset + align - 1) // align * align, align=align)


def c_signature(header, aggregates=None, variadic_stack_last=False):
    """ABI classes of a declarator. Pointer returns (including void *) use r0.
    Unknown aggregate/typedef parameters remain unknown; M6 refuses to invent
    their ABI. Function pointer parameters are integer-class pointers.
    A by-value struct is resolved only from its source layout in
    `aggregates` (see aggregate_sizes): SHC passes it on the stack, in
    parameter order, occupying its size rounded up to 4, without consuming an
    integer or float argument register (pinned by the ABI probe regression).
    Mixing it with scalar stack overflow is not proven and stays unresolved.
    Aggregate returns require separate, pinned result-buffer evidence.
    """
    aggregates = aggregates or {}
    h = re.sub(r'\s+', ' ', header).strip().rstrip(';')
    m = re.search(r'\b([A-Za-z_]\w*)\s*\(', h)
    if not m:
        return None
    ret = re.sub(r'\b(?:extern|static|register)\b', '', h[:m.start()]).strip()
    params = h[m.end():h.rfind(')')].strip()
    variadic = '...' in params if not variadic_stack_last else False
    out, depth, at, unresolved, blocks = [], 0, 0, [], []
    for i,c in enumerate(params+','):
        depth += c == '('
        depth -= c == ')'
        if c == ',' and depth == 0:
            p = params[at:i].strip()
            at = i+1
            if p == '...' and variadic_stack_last:
                variadic = True
            elif p and p != 'void':
                if '*' not in p and '[' not in p and (not re.search(r'\b(?:char|short|int|long|float|double|signed|unsigned|enum)\b', p)
                        or re.search(r'\blong\s+long\b', p)):
                    tm = re.fullmatch(r'(?:const\s+)?((?:struct\s+)?\w+)\s+\w+', p)
                    layout = aggregates.get(tm.group(1)) if tm else None
                    if layout:
                        out.append('aggregate')
                        blocks.append((len(out)-1, (layout['size']+3)//4*4))
                        continue
                    unresolved.append(p)
                out.append('float' if re.search(r'\bfloat\b', p) and '*' not in p and '[' not in p else
                           'double' if re.search(r'\bdouble\b', p) and '*' not in p and '[' not in p else 'integer')
    ni = nf = stack = 0
    regs = []
    for i, p in enumerate(out):
        if p == 'aggregate':
            continue
        if p in ('float', 'double'):
            if p == 'double' and nf % 2:
                nf += 1
            n = 2 if p == 'double' else 1
            regs += ['fr%d' % (4+k) for k in range(nf, min(8, nf+n))]
            stack += min(n, max(0, nf+n-8))*4
            nf += n
        elif variadic and variadic_stack_last and i == len(out)-1:
            stack += 4
        elif ni < 4:
            regs.append('r%d' % (4+ni))
            ni += 1
        else:
            stack += 4
    if blocks and stack:
        unresolved.append('by-value aggregate mixed with scalar stack arguments (order not proven)')
    stack += sum(n for _, n in blocks)
    ret_type = re.sub(r'\b(?:const|volatile)\s+', '', ret)
    ret_layout = aggregates.get(ret_type)
    is_aggregate = '*' not in ret and (ret_layout is not None or ret_type.startswith(('struct ', 'union ')))
    if is_aggregate and ret_layout is None:
        unresolved.append(ret)
    return dict(return_kind='aggregate' if is_aggregate else 'void' if ret == 'void'
                else 'fr0' if ret in ('float', 'double') else 'r0',
                parameters=out, registers=regs, stack_bytes=stack, variadic=variadic, unresolved=unresolved,
                **({'return_layout': ret_layout} if is_aggregate else {}))


def definition_issues(header, row, aggregates=None):
    abi = row.get('variadic_abi')
    sig = c_signature(header, aggregates, variadic_stack_last=bool(abi))
    if not sig:
        return ['cannot read function declarator']
    required, actual = set(row['arguments']), set(sig['registers'])
    private_query = row.get('private_query_abi')
    if private_query and sig['registers'] == private_query['registers']:
        # Preserve raw dataflow in the row. Only the exact alternative C
        # interface is admitted on the reviewed, non-address-taken call domain.
        required.difference_update(private_query['unread'])
    if callback := row.get('entry_callback_abi'):
        # An unused callback payload need not be read by the body. Its
        # registration and actual dispatch pin the external C interface.
        required.update(callback['registers'])
    if direct := row.get('direct_unused_input_abi'):
        # A byte-pinned direct call shape fixes the prototype of an unread input.
        required.update(direct['registers'])
    issues = []
    if sig['unresolved']:
        issues.append('unresolved C ABI types: '+', '.join(sig['unresolved']))
    if sig['variadic'] and not abi:
        issues.append('variadic ABI needs explicit stack evidence; not inferred from register arity')
    if abi and (not sig['variadic'] or sig['registers'] != abi['registers']
                or sig['stack_bytes'] != abi['fixed_stack_bytes']
                or sig['parameters'] != ['integer'] * (len(abi['registers']) + abi['fixed_stack_bytes'] // 4)):
        issues.append('definition does not match the byte-pinned variadic ABI')
    # An observed r6 input witnesses three integer ABI slots even if r4/r5
    # are unused. These leading holes are needed to place the observed input;
    # an unused trailing register has no such witness. A witnessed stack
    # argument can similarly require exhausting its class's registers.
    occupied = set()
    for prefix in ('r', 'fr'):
        used = [int(r[len(prefix):]) for r in required if re.fullmatch(prefix+r'\d+', r)]
        if used:
            occupied.update(prefix+str(i) for i in range(4, max(used)+1))
    stack = max((int(k)+4 for k in row['stack_arguments']), default=0)
    if stack_agg := row.get('stack_aggregate_abi'):
        # A byte-pinned by-value stack struct (or pair of byte-read structs) can
        # have unread trailing fields or byte reads at the top of the slot; every
        # caller pins the pushed stack byte size.
        expected_params = stack_agg.get('parameters', ['aggregate'])
        max_byte = max((int(k)+1 for k in row['stack_arguments']), default=0)
        if (sig['parameters'] == expected_params
                and sig['stack_bytes'] == stack_agg['stack_bytes']
                and max_byte <= stack_agg['stack_bytes']):
            stack = stack_agg['stack_bytes']
    if stack and sig['stack_bytes'] == stack:
        if sig['parameters'].count('integer') > 4:
            occupied.update('r%d' % i for i in range(4,8))
        if sum(2 if p == 'double' else p == 'float' for p in sig['parameters']) > 8:
            occupied.update('fr%d' % i for i in range(4,12))
    missing, extra = required-actual, actual-occupied
    if missing:
        issues.append('missing binary inputs '+', '.join(sorted(missing)))
    if extra and row['confidence'] == 'reachable_cfg':
        issues.append('parameters have no binary input witness: '+', '.join(sorted(extra)))
    if stack != sig['stack_bytes'] and row['confidence'] == 'reachable_cfg':
        issues.append('stack ABI: definition %d bytes, binary reads %d' % (sig['stack_bytes'], stack))
    ret = row['return_evidence']['kind']
    if ret in ('r0', 'fr0', 'void', 'aggregate') and sig['return_kind'] != ret:
        issues.append('return ABI: definition %s, binary evidence %s' % (sig['return_kind'], ret))
    if sig['return_kind'] == 'aggregate' and ret not in ('r0', 'fr0', 'void'):
        result = row['return_evidence'].get('hidden_result_abi')
        if ret != 'aggregate' or not result:
            issues.append('aggregate return has no byte-pinned hidden result witness')
        elif sig['return_layout'] != result['layout']:
            issues.append('aggregate return layout does not match the byte-pinned result object')
    if ret == 'unknown' and sig['return_kind'] != 'void':
        possible = set(row['return_evidence'].get('caller_uses', [])) | {
            r for key in ('unconsumed_at_exits', 'path_unconsumed_at_exits')
            for regs in row['return_evidence'].get(key, {}).values() for r in regs}
        if sig['return_kind'] not in possible:
            issues.append('value return has no binary result witness')
    if row['confidence'] != 'reachable_cfg':
        issues.append('signature unresolved by binary analysis; further reviewed evidence is required')
    return issues


def load(root=ROOT):
    table = json.loads((root/'state/signatures.json').read_text())
    pins = {'image_sha256': root/'orig/1ST_READ.BIN',
            'analyzer_sha256': Path(__file__), 'disassembler_sha256': root/'tools/shdis.py'}
    for key,path in pins.items():
        if table.get(key) != hashlib.sha256(path.read_bytes()).hexdigest():
            raise ValueError('signature evidence is stale: '+key+'; run python3 tools/matching/signatures.py')
    if table.get('inventory_sha256') != inventory_hash(root):
        raise ValueError('signature evidence is stale: function boundaries changed')
    for fn in inventory(root):
        table['functions'][hx(fn['address'])]['name'] = fn['name']
    return table


def placeholder_conflicts(root, table):
    import renames
    rows = {r['name']:r for r in table['functions'].values()}
    aliases = {old:new for (_,old),new in renames.ledger(root/'docs/matching/renames.json').items()}
    total, conflicts, unresolved = 0, [], 0
    pat = re.compile(r'\bint\s+(\w+)\s*\(\s*int a4,\s*int a5,\s*int a6,\s*int a7\s*\)\s*;')
    for path in sorted((root/'src').rglob('*.c')):
        for m in pat.finditer(path.read_text()):
            total += 1
            name = aliases.get(m[1], m[1])
            row = rows.get(name)
            if not row or row['confidence'] != 'reachable_cfg':
                unresolved += 1
            if row:
                issues = [s for s in definition_issues(m[0], row) if not s.startswith('signature unresolved')]
                if issues:
                    conflicts.append(dict(file=str(path.relative_to(root)), name=name, issues=issues))
    return dict(total=total, conflicting=len(conflicts), unresolved=unresolved, conflicts=conflicts)


def serialize(data):
    """One function per line: deterministic, bounded review diffs after M9."""
    header = json.dumps({k:v for k,v in data.items() if k != 'functions'}, sort_keys=True, indent=1)
    rows = [json.dumps(a)+':'+json.dumps(r, sort_keys=True, separators=(',', ':'))
            for a,r in sorted(data['functions'].items())]
    return header[:-2]+',\n "functions": {\n '+',\n '.join(rows)+'\n }\n}\n'


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--output', type=Path, default=ROOT/'state/signatures.json')
    p.add_argument('--check', action='store_true')
    p.add_argument('--placeholders', action='store_true')
    p.add_argument('--function', help='print evidence for one current name or eight-digit hex address')
    args = p.parse_args()
    if args.function:
        data = load()
        address = args.function.lower().removeprefix('0x')
        row = data['functions'].get(address) or next((r for r in data['functions'].values() if r['name'] == args.function), None)
        if row is None:
            p.error('function not in signature evidence: '+args.function)
        print(json.dumps(row, indent=1))
        return
    if args.placeholders:
        print(json.dumps(placeholder_conflicts(ROOT, load()), indent=1))
        return
    data = generate()
    text = serialize(data)
    if args.check:
        if args.output.read_text() != text:
            raise SystemExit('signature table differs; regenerate')
    else:
        args.output.parent.mkdir(parents=True, exist_ok=True)
        args.output.write_text(text)
    print('signature evidence: %d functions' % len(data['functions']))


if __name__ == '__main__':
    main()
