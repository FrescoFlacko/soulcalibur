"""Word-distance diagnostics. Byte identity remains the acceptance criterion."""
import difflib

POOL_ONLY = ('Pool-only difference: the instruction body agrees after PC-relative displacement '
             'normalization; inspect body length elsewhere, flush boundaries, and entry order. '
             'This does not establish equivalent behaviour or byte identity.')


def distance(a, b):
    return max(len(a), len(b))-sum(x.size for x in difflib.SequenceMatcher(None, a, b, autojunk=False).get_matching_blocks())


def body_word(row):
    word = row.get('word', int.from_bytes(bytes.fromhex(row['bytes']), 'little'))
    # SH-4 MOV.W/MOV.L @(disp,PC),Rn and MOVA. Preserve the destination register.
    if word >> 12 in (9, 13) or word & 0xff00 == 0xc700:
        return word & 0xff00
    # Branch displacement fields are PC-relative too; preserve opcode/polarity.
    if word >> 12 in (10, 11):
        return word & 0xf000
    if word & 0xff00 in (0x8900, 0x8b00, 0x8d00, 0x8f00):
        return word & 0xff00
    return word


def split_cost(report):
    """Keep the historical raw-word total; partition it using normalized body distance.

    Data/directive/padding rows do not enter the body sequence. Normalized body
    distance is capped by raw distance: accidental raw matches across code/data can
    otherwise make the independent alignment larger than the compatibility total.
    This is a search diagnostic, never a semantic or matching gate.
    """
    total = body = 0
    for section in report.get('sections', []):
        sides = [section[k] for k in ('original', 'candidate')]
        raw = []
        for rows in sides:
            blob = ''.join(r['bytes'] for r in rows)
            raw.append([blob[i:i+4] for i in range(0, len(blob), 4)])
        cost = distance(*raw)
        normalized = [[body_word(r) for r in rows if r.get('kind', 'instruction') == 'instruction' and not r.get('padding')]
                      for rows in sides]
        total += cost
        body += min(cost, distance(*normalized))
    return dict(cost=total, body_cost=body, pool_cost=total-body)


def score_key(result):
    """Rank eligible raw-word totals; body/pool splits are diagnostics, not improvements.

    Equal totals keep the existing best and search epoch. The permuter appends its
    bounded decision-distance tie-breaker separately. Old rows without a split use
    exactly the same ordering, and missing/invalid scores sort after valid totals.
    """
    cost = result.get('cost')
    return (cost is None, cost if cost is not None else float('inf'))


def cost_text(result):
    return '%s (body %s, pool %s)' % (result.get('cost'), result.get('body_cost', 'unknown'),
                                     result.get('pool_cost', 'unknown'))
