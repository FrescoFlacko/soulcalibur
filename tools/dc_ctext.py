"""C source text tools for the Dreamcast gcc port (tools/dc_gcc_prepare.py): a tokenizer, gcc's diagnostics, and edits
that keep every line on its line number, so gcc's messages about a scratch copy point at the real source.

  scan, line_starts, apply_edits   tokens outside comments and directives; text edits by offset
  parse_output, conflicts_of       gcc's stderr as data; its `conflicting types` errors
  strip_declarations               cut the declarations gcc named, and nothing else on their lines
  fix_text                         `0x12e-0x120` is one invalid token for gcc and two for SHC: add a space
  fix_calls                        a call with more or fewer arguments than the prototype. SHC passes arguments in
                                   registers, so the callee ignored extra ones and read leftovers for missing ones
"""
from bisect import bisect_right
from collections import namedtuple
from pathlib import Path
import re

DIAG_RE = re.compile(r'^(?P<file>[^:\n]+):(?P<line>\d+):(?P<col>\d+): (?P<sev>fatal error|error|warning|note): '
                     r'(?P<msg>.*?)(?: \[(?P<flag>-W[^\]]+)\])?$')
AKA = r"(?: \{aka '[^']*'\})?"
CONFLICT_RE = re.compile(r"^conflicting types for '([^']+)'(?:; have '(.*?)'" + AKA + ")?$")
PREVIOUS_RE = re.compile(r"^previous (?:declaration|definition|implicit declaration) of '([^']+)'"
                         r"(?: with type '(.*?)'" + AKA + ")?$")
SPECIFIER_START = {'extern', 'static', 'typedef', 'const', 'volatile', 'struct', 'union', 'enum', 'void', 'char',
                   'short', 'int', 'long', 'float', 'double', 'signed', 'unsigned', 'register', 'auto'}
C_KEYWORDS = SPECIFIER_START | {'return', 'if', 'else', 'while', 'for', 'do', 'switch', 'case', 'default', 'goto',
                                'break', 'continue', 'sizeof'}
QUALIFIERS = {'const', 'volatile'}
IDENT = re.compile(r'[A-Za-z_]\w*$')
Tok = namedtuple('Tok', 'start end line col text')
TOKEN = re.compile(r'"(?:[^"\\\n]|\\.)*"|\'(?:[^\'\\\n]|\\.)*\'|\.?\d(?:[eEpP][+-]|[\w.])*|[A-Za-z_]\w*'
                   r'|\.\.\.|\S')
HEX_SIGN = re.compile(r'0[xX][0-9a-fA-F]*[eE](?=[+-])')
TOO_MANY_RE = re.compile(r"^too many arguments to function '([^']+)'")
TOO_FEW_RE = re.compile(r"^too few arguments to function '([^']+)'")
SIDE_EFFECT = re.compile(r'\+\+|--|[^=!<>]=[^=]|^=[^=]|\w\s*\(')


def parse_output(text):
    """gcc stderr -> list of diagnostics (dicts); notes are attached to the diagnostic they follow."""
    diags = []
    for line in text.splitlines():
        m = DIAG_RE.match(line)
        if not m:
            continue
        d = {'file': m['file'], 'line': int(m['line']), 'col': int(m['col']), 'severity': m['sev'],
             'message': m['msg'], 'flag': m['flag'] or ''}
        if d['severity'] == 'note':
            if diags:
                diags[-1].setdefault('notes', []).append(
                    {'file': d['file'], 'line': d['line'], 'message': d['message']})
            continue
        if d['severity'] == 'fatal error':
            d['severity'] = 'error'
        diags.append(d)
    return diags


def conflicts_of(diags):
    """`conflicting types` errors in parsed gcc diagnostics (parse_output), with the type gcc gives
    the local declaration and the file/type of the declaration it conflicts with."""
    out = []
    for d in diags:
        m = CONFLICT_RE.match(d['message']) if d['severity'] == 'error' else None
        if not m:
            continue
        prev = next((n for n in d.get('notes', []) if PREVIOUS_RE.match(n['message'])), None)
        pm = PREVIOUS_RE.match(prev['message']) if prev else None
        out.append({'file': d['file'], 'line': d['line'], 'col': d['col'], 'function': m.group(1),
                    'local_type': m.group(2) or '', 'previous_file': prev['file'] if prev else '',
                    'previous_type': (pm.group(2) or '') if pm else '',
                    'promotion_note': any('default promotion' in n['message'] for n in d.get('notes', []))})
    return out


def line_starts(text):
    return [0] + [m.end() for m in re.finditer('\n', text)]


def scan(text):
    """(tokens, directives): code tokens outside comments and preprocessor directives, and the (start, end)
    offsets of every directive (with its backslash continuations)."""
    starts = line_starts(text)
    toks, directives = [], []
    i, n = 0, len(text)
    while i < n:
        c = text[i]
        if c.isspace():
            i += 1
            continue
        if text.startswith('\\\n', i) or text.startswith('\\\r\n', i):
            i = text.index('\n', i) + 1
            continue
        if text.startswith('/*', i):
            j = text.find('*/', i + 2)
            i = n if j < 0 else j + 2
            continue
        if text.startswith('//', i):
            j = text.find('\n', i)
            i = n if j < 0 else j
            continue
        line = bisect_right(starts, i)
        if c == '#' and not text[starts[line - 1]:i].strip():
            j = i
            while True:
                k = text.find('\n', j)
                if k < 0:
                    k = n
                    break
                if text[j:k].rstrip('\r').endswith('\\'):
                    j = k + 1
                    continue
                break
            directives.append((i, k))
            i = k
            continue
        m = TOKEN.match(text, i)
        toks.append(Tok(i, m.end(), line, i - starts[line - 1] + 1, m.group()))
        i = m.end()
    return toks, directives


def find_token(toks, starts, line, col, name):
    """Index of the token `name` gcc located at line:col (byte column; any `name` on that line as a fallback)."""
    if 1 <= line <= len(starts):
        off = starts[line - 1] + col - 1
        k = bisect_right([t.start for t in toks], off) - 1
        if 0 <= k < len(toks) and toks[k].start == off and toks[k].text == name:
            return k
    hits = [k for k, t in enumerate(toks) if t.line == line and t.text == name]
    return hits[0] if len(hits) == 1 else None


def statement_bounds(toks, k):
    """(first, last) token indices of the declaration statement holding token k (last = its ';'), or a reason."""
    st = k
    while st > 0 and toks[st - 1].text not in (';', '{', '}'):
        st -= 1
    en, depth = st, 0
    while en < len(toks):
        tk = toks[en].text
        if tk in ('{', '}'):
            return None, 'part of a definition or an initialiser'
        if tk == ';' and depth == 0:
            break
        depth += tk in '(['
        depth -= tk in ')]'
        if depth < 0:
            return None, 'not a declaration'
        en += 1
    if en >= len(toks) or en < k:
        return None, 'not a declaration'
    first, second = toks[st].text, (toks[st + 1].text if st + 1 < en else '')
    if first not in SPECIFIER_START and not (IDENT.match(first) and first not in C_KEYWORDS
                                             and (second == '*' or IDENT.match(second))):
        return None, 'not a declaration'
    return (st, en), None


def declarators(toks, st, en):
    """Split the statement's tokens st..en-1 at top-level commas: [(first, last)] index ranges and the commas."""
    parts, commas, depth, cur = [], [], 0, st
    for k in range(st, en):
        tk = toks[k].text
        if tk == ',' and depth == 0:
            parts.append((cur, k - 1))
            commas.append(k)
            cur = k + 1
            continue
        depth += tk in '(['
        depth -= tk in ')]'
    parts.append((cur, en - 1))
    return parts, commas


def function_declarator(toks, part, k):
    """Start index of the function declarator for name token k inside the declarator range `part`, or None when
    k is not the name of a function declarator (a function pointer, a K&R definition's parameter list, ...)."""
    a, b = part
    if not (a <= k < b) or toks[k + 1].text != '(':
        return None
    depth, q = 0, k + 1
    while q <= b:
        depth += toks[q].text in '(['
        depth -= toks[q].text in ')]'
        if depth == 0:
            break
        q += 1
    if q > b:
        return None
    depth = 0
    for t in toks[q + 1:b + 1]:
        depth += t.text in '(['
        depth -= t.text in ')]'
        if depth <= 0 and t.text not in ('(', ')', '[', ']'):
            return None
    s = k
    while s > a and (toks[s - 1].text in ('*', '(')
                     or (toks[s - 1].text in QUALIFIERS and s - 2 >= a and toks[s - 2].text == '*')):
        s -= 1
    return s


def blank(text, start, end, note=''):
    """Replacement for text[start:end]: `note`, then the newlines it held (spaces if there is no note)."""
    nl = text.count('\n', start, end)
    if note:
        return note + '\n' * nl
    return ''.join(ch if ch == '\n' else ' ' for ch in text[start:end])


def strip_declarations(text, targets):
    """Cut the declarators named by `targets` ([{'line', 'col', 'function', ...}], gcc's locations) from `text`.

    Returns (new text, done, refused): done/refused are the targets with 'how' ('statement' or 'declarator') or
    'reason' added. The new text has the same number of lines, and every untouched line is unchanged."""
    toks, directives = scan(text)
    starts = line_starts(text)
    by_statement, done, refused = {}, [], []
    for t in targets:
        k = find_token(toks, starts, t['line'], t['col'], t['function'])
        if k is None:
            refused.append(dict(t, reason=f"'{t['function']}' not found at line {t['line']}"))
            continue
        bounds, why = statement_bounds(toks, k)
        if bounds is None:
            refused.append(dict(t, reason=why))
            continue
        by_statement.setdefault(bounds, []).append((k, t))

    edits = []
    for (st, en), hits in sorted(by_statement.items()):
        parts, commas = declarators(toks, st, en)
        cut = {}
        for k, t in hits:
            p = next(i for i, (a, b) in enumerate(parts) if a <= k <= b)
            s = function_declarator(toks, parts[p], k)
            if s is None:
                refused.append(dict(t, reason='not a function declarator'))
                continue
            cut.setdefault(p, (s if p == 0 else parts[p][0], []))[1].append(t)
        if not cut:
            continue
        if len(cut) == len(parts):
            ranges = [(toks[st].start, toks[en].end, '/* dc: declaration cut */')]
            how = 'statement'
        else:
            ranges = [(toks[cut[p][0]].start, toks[parts[p][1]].end,
                       f"/* dc: {cut[p][1][0]['function']} cut */") for p in sorted(cut)]
            kept = [i for i in range(len(parts)) if i not in cut]
            keep_commas = {commas[i - 1] for i in kept[1:]}
            ranges += [(toks[c].start, toks[c].end, '') for c in commas if c not in keep_commas]
            how = 'declarator'
        lo, hi = toks[st].start, toks[en].end
        if any(lo <= d0 < hi for d0, _ in directives):
            refused += [dict(t, reason='a preprocessor directive runs through the declaration')
                        for p in cut for t in cut[p][1]]
            continue
        edits += ranges
        done += [dict(t, how=how) for p in sorted(cut) for t in cut[p][1]]

    out, pos = [], 0
    for start, end, note in sorted(edits):
        out += [text[pos:start], blank(text, start, end, note)]
        pos = end
    out.append(text[pos:])
    return ''.join(out), done, refused


def fix_text(text):
    """Rewrites needed before gcc can tokenize the unit: `0x12e-0x120` -> `0x12e -0x120`. (new text, fixes)"""
    toks, _ = scan(text)
    edits, fixed = [], []
    for t in toks:
        m = HEX_SIGN.match(t.text)
        if m and m.end() < len(t.text):
            edits.append((t.start + m.end(), t.start + m.end(), ' '))
            fixed.append({'line': t.line, 'col': t.col, 'kind': 'pp-number', 'function': t.text})
    return apply_edits(text, edits), fixed


def apply_edits(text, edits):
    out, pos = [], 0
    for start, end, rep in sorted(edits):
        out += [text[pos:start], rep]
        pos = end
    out.append(text[pos:])
    return ''.join(out)


def call_at(toks, k):
    """For name token k followed by '(': (index of '(', index of ')', [(first, last) of each argument])."""
    if k + 1 >= len(toks) or toks[k + 1].text != '(':
        return None
    depth, q, cur, args = 0, k + 1, k + 2, []
    while q < len(toks):
        tk = toks[q].text
        if tk in '([{':
            depth += 1
        elif tk in ')]}':
            depth -= 1
            if depth == 0:
                if cur <= q - 1:
                    args.append((cur, q - 1))
                return k + 1, q, args
        elif tk == ',' and depth == 1:
            args.append((cur, q - 1))
            cur = q + 1
        q += 1
    return None


def fix_calls(text, diags, rel, arity):
    """Rewrite the calls gcc reported with a wrong argument count; arity = {function: parameters}.
    Extra arguments are dropped (refused when one has a side effect), missing ones become 0.
    Returns (new text, fixed, refused); nested calls are left for the next pass."""
    toks, _ = scan(text)
    starts = line_starts(text)
    edits, spans, fixed, refused = [], [], [], []
    for d in diags:
        m = TOO_MANY_RE.match(d['message']) or TOO_FEW_RE.match(d['message'])
        if d['severity'] != 'error' or d['file'] != rel or not m or m.group(1) not in arity:
            continue
        name, count = m.group(1), arity[m.group(1)]
        where = {'line': d['line'], 'function': name}
        k = find_token(toks, starts, d['line'], d['col'], name)
        call = call_at(toks, k) if k is not None else None
        if call is None:
            refused.append(dict(where, reason='call not found'))
            continue
        lp, rp, args = call
        lo, hi = toks[k].start, toks[rp].end
        if any(a < hi and lo < b for a, b in spans):
            continue
        end = toks[rp].start
        if len(args) > count:
            dropped = text[toks[args[count][0]].start:end]
            if SIDE_EFFECT.search(dropped):
                refused.append(dict(where, reason=f'dropped argument has a side effect: {dropped.strip()}'))
                continue
            a = toks[args[count - 1][1]].end if count else toks[lp].end
            edits.append((a, end, blank(text, a, end, '/* dc: extra argument(s) dropped */')))
        elif len(args) < count:
            edits.append((end, end, (', ' if args else '') + ', '.join(['0'] * (count - len(args)))
                          + ' /* dc: missing argument(s) */'))
        else:
            refused.append(dict(where, reason='argument count unclear (macro?)'))
            continue
        spans.append((lo, hi))
        fixed.append(where)
    return apply_edits(text, edits), fixed, refused


def scratch_path(root, rel, scratch):
    """<root>/<scratch>/<rel>; never a path under src/."""
    root = Path(root).resolve()
    path = (root / scratch / rel).resolve()
    if (root / 'src') in path.parents:
        raise ValueError(f'scratch copy {path} would be written under src/')
    return path
