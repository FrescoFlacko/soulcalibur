#!/usr/bin/env python3
"""linkdefs.py: the identifiers a C header contributes to build.sh's linker defines. Stdlib only.

build.sh gives the linker `define _<name>(<addr>)` for every symbols.txt global that a C unit or a
header (include/, src/) names: lnk then resolves the unit objects' references to RAM and to data still
inside asm. A unit contributes every identifier in its text (grep, unchanged). A header contributes
only the identifiers of its code (directives and macro bodies included) outside comments, string and
character literals, and `extern` declarations:

  - an `extern` declaration in a header (a globals header may declare every game global) is not a
    use: the define comes from the unit that really names the global, exactly as before;
  - a macro body is still a use (a unit may reach a global only through a header macro);
  - a header type, tag, enumerator or macro that shares a symbols.txt global's name is refused
    (exit 1): it would otherwise become a define silently.

    python3 tools/linkdefs.py [--symbols symbols.txt] HEADER...
        prints the identifiers the headers contribute (sorted, one per line); exit 1 with one
        "[ERROR] <header>:<line>: ..." line per offending declaration.
"""
import argparse
import re
import sys
from pathlib import Path

IDENT = re.compile(r'[A-Za-z_][A-Za-z0-9_]*')
# Comments, literals, pp-numbers (so 0x0c3dc241 is not an identifier), identifiers, punctuation.
_LEX = re.compile(r'/\*.*?(?:\*/|\Z)|//[^\n]*|"(?:\\.|[^"\\\n])*"?|\'(?:\\.|[^\'\\\n])*\'?'
                  r'|\.?[0-9](?:[eEpP][+-]|[A-Za-z0-9_.])*|[A-Za-z_][A-Za-z0-9_]*|\\\n|\n|\S', re.S)
KEYWORDS = frozenset('''auto break case char const continue default do double else enum extern float for
goto if int long register return short signed sizeof static struct switch typedef union unsigned void
volatile while'''.split())


class Token:
    __slots__ = ('text', 'line', 'directive')

    def __init__(self, text, line, directive):
        self.text, self.line, self.directive = text, line, directive

    def __repr__(self):
        return 'Token(%r, %d, %r)' % (self.text, self.line, self.directive)


def tokens(text):
    """[Token] of a header: identifiers and punctuation, comments/literals/numbers dropped.

    directive is None for C code, else the index of the preprocessor line the token belongs to
    (a directive runs to the first newline not preceded by a backslash)."""
    out, line, at_start, directive, count = [], 1, True, None, 0
    for m in _LEX.finditer(text):
        s = m[0]
        newlines = s.count('\n')
        if s == '\n':
            line += 1
            at_start, directive = True, None
            continue
        if s == '\\\n':
            line += 1
            continue
        if s.startswith(('/*', '//')):
            line += newlines
            continue
        if s == '#' and at_start and directive is None:
            directive, count = count, count + 1
        at_start = False
        if s[0] in '"\'' or s[0].isdigit() or (s[0] == '.' and len(s) > 1):
            line += newlines
            continue
        out.append(Token(s, line, directive))
    return out


def _strip_externs(toks):
    """(kept, removed): tokens outside / inside C-code `extern` declarations (to `;` at depth 0)."""
    kept, removed, i, n = [], [], 0, len(toks)
    while i < n:
        t = toks[i]
        if t.directive is None and t.text == 'extern':
            j, depth = i, 0
            while j < n:
                u = toks[j]
                if u.directive is None:
                    if u.text in '([{':
                        depth += 1
                    elif u.text in ')]}':
                        depth -= 1
                    elif u.text == ';' and depth <= 0:
                        break
                j += 1
            if j == n:              # unterminated: keep the rest as code (conservative)
                kept.extend(toks[i:])
                break
            for u in toks[i:j + 1]:
                (kept if u.directive is not None else removed).append(u)
            i = j + 1
            continue
        kept.append(t)
        i += 1
    return kept, removed


def _split_top(toks, sep):
    parts, cur, depth = [], [], 0
    for t in toks:
        if t.text in '([{':
            depth += 1
        elif t.text in ')]}':
            depth -= 1
        if t.text == sep and depth == 0:
            parts.append(cur)
            cur = []
        else:
            cur.append(t)
    parts.append(cur)
    return parts


def _typedef_names(stmt):
    """Declarator names of one `typedef ... ;` statement (tokens without the `typedef` and `;`)."""
    flat, depth = [], 0
    for t in stmt:                       # aggregate bodies become one `{}`: members are not typedef names
        if t.text == '{':
            if depth == 0:
                flat.append(Token('{}', t.line, None))
            depth += 1
        elif t.text == '}':
            depth -= 1
        elif depth == 0:
            flat.append(t)
    names = []
    for k, part in enumerate(_split_top(flat, ',')):
        rest = list(part)
        if k == 0:
            i = 0
            while i < len(rest) and (rest[i].text in KEYWORDS or rest[i].text == '{}'):
                i += 2 if rest[i].text in ('struct', 'union', 'enum') and i + 1 < len(rest) \
                    and IDENT.fullmatch(rest[i + 1].text) else 1
            rest = rest[i:]
            idents = [t for t in rest if IDENT.fullmatch(t.text) and t.text not in KEYWORDS]
            if len(idents) > 1 and rest and rest[0] is idents[0]:
                rest = rest[1:]          # a typedef name as the base type: `typedef Vec3 Pos, *PosPtr;`
        name = next((t for t in rest if IDENT.fullmatch(t.text) and t.text not in KEYWORDS), None)
        if name is not None:
            names.append(name)
    return names


def declared_names(toks):
    """[(kind, Token)] for the type, tag, enumerator and macro names a header's tokens declare."""
    out = []
    code = [t for t in toks if t.directive is None]
    by_directive = {}
    for t in toks:
        if t.directive is not None:
            by_directive.setdefault(t.directive, []).append(t)
    for line in by_directive.values():
        if len(line) >= 3 and line[1].text == 'define' and IDENT.fullmatch(line[2].text):
            out.append(('macro', line[2]))
    i, n = 0, len(code)
    while i < n:
        t = code[i]
        if t.text in ('struct', 'union', 'enum'):
            j = i + 1
            if j < n and IDENT.fullmatch(code[j].text) and code[j].text not in KEYWORDS:
                out.append(('tag', code[j]))
                j += 1
            if t.text == 'enum' and j < n and code[j].text == '{':
                k, depth = j + 1, 1
                while k < n and depth:
                    if code[k].text in '({[':
                        depth += 1
                    elif code[k].text in ')}]':
                        depth -= 1
                    k += 1
                for part in _split_top(code[j + 1:k - 1], ','):
                    if part and IDENT.fullmatch(part[0].text):
                        out.append(('enumerator', part[0]))
        elif t.text == 'typedef':
            j, depth = i + 1, 0
            while j < n and not (code[j].text == ';' and depth == 0):
                if code[j].text in '({[':
                    depth += 1
                elif code[j].text in ')}]':
                    depth -= 1
                j += 1
            out.extend(('typedef', name) for name in _typedef_names(code[i + 1:j]))
        i += 1
    return out


def header_scan(text):
    """(identifiers the header contributes, [(kind, Token)] declared names)."""
    kept, _ = _strip_externs(tokens(text))
    contributed = {t.text for t in kept if IDENT.fullmatch(t.text)}
    return contributed, declared_names(kept)


def symbol_names(path):
    """Names bound in symbols.txt (`<addr> <name>` lines, `#` comments ignored); empty if missing."""
    path = Path(path)
    if not path.is_file():
        return set()
    names = set()
    for line in path.read_text(encoding='latin-1').splitlines():
        if line.startswith('#'):
            continue
        p = line.split()
        if len(p) == 2:
            names.add(p[1])
    return names


def scan(paths, symbols=frozenset()):
    """(sorted identifiers contributed by the headers, [error lines])."""
    idents, errors = set(), []
    for path in paths:
        contributed, declared = header_scan(Path(path).read_text(encoding='latin-1'))
        idents |= contributed
        for kind, tok in declared:
            if tok.text in symbols:
                errors.append('[ERROR] %s:%d: %s name %r is a symbols.txt global; rename it (build.sh would '
                              'give the linker a define for it)' % (path, tok.line, kind, tok.text))
    return sorted(idents), errors


def main(argv=None):
    parser = argparse.ArgumentParser(description=__doc__.split('\n\n', 1)[0])
    parser.add_argument('--symbols', help='symbols.txt: refuse header type/tag/enumerator/macro names bound there')
    parser.add_argument('headers', nargs='*')
    args = parser.parse_args(argv)
    idents, errors = scan(args.headers, symbol_names(args.symbols) if args.symbols else frozenset())
    if errors:
        print('\n'.join(errors), file=sys.stderr)
        return 1
    if idents:
        sys.stdout.write('\n'.join(idents) + '\n')
    return 0


if __name__ == '__main__':
    sys.exit(main())
