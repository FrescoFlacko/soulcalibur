"""The rename ledger (docs/matching/renames.json): function renames that change no bytes.

Definition of Done M9 names functions after they match. Evidence that pins the exact bytes
of functions.txt (approvals, the C-build certificates) is about addresses and sizes, not
names, so it compares functions.txt with the ledgered renames undone. Only renames in the
ledger are undone; any other change still changes the hash.
"""
import hashlib
import json
import re
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
LEDGER = ROOT/'docs/matching/renames.json'


_LEDGER_CACHE = {}
_WORD_RE = re.compile(r'\w+')


def ledger(path=None):
    """(address, old name) -> final name, chains followed."""
    path = Path(path or LEDGER).resolve()
    if not path.exists():
        return {}
    st = path.stat()
    sig = (st.st_mtime_ns, st.st_size)
    cached = _LEDGER_CACHE.get(path)
    if cached is not None and cached[0] == sig:
        return dict(cached[1])
    data = json.loads(path.read_text())
    if data.get('schema') != 1 or not isinstance(data.get('renames'), list):
        raise ValueError('invalid rename ledger')
    step = {}
    for row in data['renames']:
        if not re.fullmatch(r'[0-9a-f]{8}', row.get('address', '')) or not row.get('old') or not row.get('new'):
            raise ValueError('incomplete rename ledger entry')
        step[(int(row['address'], 16), row['old'])] = row['new']
    out = {}
    for (a, n), new in step.items():
        seen = {n}
        while (a, new) in step and new not in seen:
            seen.add(new)
            new = step[(a, new)]
        out[(a, n)] = new
    _LEDGER_CACHE[path] = (sig, out)
    return dict(out)


def unrename(text, renamed=None):
    """functions.txt text with ledgered renames reverted to the first name."""
    renamed = ledger() if renamed is None else renamed
    if not renamed:
        return text
    back = {(a, new): old for (a, old), new in renamed.items()}
    out = []
    for line in text.splitlines(keepends=True):
        p = line.split()
        if len(p) == 4 and p[0] in ('F', 'D'):
            old = back.get((int(p[1], 16), p[3]))
            if old:
                line = line.replace(' '+p[3], ' '+old, 1)
        out.append(line)
    return ''.join(out)


def inventory_sha256(path='functions.txt'):
    """sha256 of functions.txt as it was before the ledgered renames."""
    return hashlib.sha256(unrename(Path(path).read_text()).encode()).hexdigest()


def symbol_map(renamed=None):
    """linker symbol `_old` -> `_new` for every ledgered rename (chains followed)."""
    renamed = ledger() if renamed is None else renamed
    return {'_'+old: '_'+new for (_, old), new in renamed.items()}


def rename_witness(records, renamed=None):
    """Frozen relocation witnesses with ledgered symbol renames applied to their symbol
    names; offsets, widths, kinds and the expression structure are untouched."""
    table = symbol_map(renamed)
    if not table:
        return records
    # Fast O(len(text)) token substitution when all keys are plain identifier tokens (normal case).
    if all(_WORD_RE.fullmatch(k) for k in table):
        sub_fn = lambda s: _WORD_RE.sub(lambda m: table.get(m.group(0), m.group(0)), s)
    else:
        pat = re.compile(r'(?<![\w])(%s)(?![\w])' % '|'.join(map(re.escape, sorted(table, key=len, reverse=True))))
        sub_fn = lambda s: pat.sub(lambda m: table[m.group(1)], s)
    out = []
    for r in records:
        r = dict(r)
        for k in ('expression', 'nearest_symbol'):
            v = r.get(k)
            if isinstance(v, str):
                r[k] = sub_fn(v)
        out.append(r)
    return out
