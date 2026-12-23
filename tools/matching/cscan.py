"""A small top-level C scanner: function definitions and file-scope declarations with
their exact text ranges, without a preprocessor. Good enough for this repo's C
(C89, macros at the top)."""
import re

IDENT = re.compile(r'[A-Za-z_]\w*')
QUALIFIERS = {'const', 'volatile'}
SCALARS = set('char short int long signed unsigned float double void'.split())
TAGS = {'struct', 'union', 'enum'}
STORAGE = {'auto', 'extern', 'register', 'static', 'typedef'}
KEYWORDS = QUALIFIERS | SCALARS | TAGS | STORAGE | set(
    'break case continue default do else for goto if return sizeof switch while'.split())
KR_HEAD = re.compile(
    r'(?P<result>(?:[A-Za-z_]\w*\s+)*?(?:[A-Za-z_]\w*\s*(?:\*\s*(?:(?:const|volatile)\b\s*)*)+)?)'
    r'(?:\b(?P<name>[A-Za-z_]\w*)|\(\s*(?P<wrapped>[A-Za-z_]\w*)\s*\))\s*\('
    r'(?P<names>\s*[A-Za-z_]\w*(?:\s*,\s*[A-Za-z_]\w*)*\s*)\)(?=\s*[A-Za-z_{])')
POINTER = re.compile(r'\*\s*(?:(?:const|volatile)\b\s*)*')
GROUPS = {'(': ')', '[': ']', '{': '}'}
TOP_LEVEL = re.compile(r'[()\[\]{},;=]')
SPACE = re.compile(r'\s*')
TYPEDEF = re.compile(r'typedef\b')


def _group_end(code, start):
    """Exclusive end of a balanced group in blanked source, or None."""
    closer = GROUPS[code[start]]
    depth = 1
    for i in range(start + 1, len(code)):
        if code[i] == code[start]:
            depth += 1
        elif code[i] == closer:
            depth -= 1
            if not depth:
                return i + 1
    return None


def _declarator(decl):
    """Return the identifier and whether the parameter adjusts to pointer type."""
    decl = decl.strip()
    pointer = False
    while m := POINTER.match(decl):
        pointer = True
        decl = decl[m.end():]
    if decl.startswith('('):
        end = _group_end(decl, 0)
        if end is None:
            return None
        inner = _declarator(decl[1:end-1])
        if inner is None:
            return None
        name, inner_pointer = inner
        pointer |= inner_pointer
    else:
        m = IDENT.match(decl)
        if not m or m[0] in KEYWORDS:
            return None
        name, end = m[0], m.end()
    tail = decl[end:].lstrip()
    while tail.startswith(('[', '(')):
        pointer = True
        end = _group_end(tail, 0)
        if end is None:
            return None
        tail = tail[end:].lstrip()
    return (name, pointer) if not tail else None


def _parameter_declaration(decls, names=None):
    """Split a declaration's shared specifiers from its named declarators."""
    first = decls[0].strip()
    pos, has_type = 0, False
    while m := IDENT.match(first, pos):
        word = m[0]
        if word in SCALARS:
            has_type = True
        elif word not in QUALIFIERS and word != 'register':
            if has_type or word in KEYWORDS - TAGS:
                break
            has_type = True  # tag or typedef name
            if word in TAGS:
                at = SPACE.match(first, m.end()).end()
                tag = IDENT.match(first, at)
                if tag:
                    m = tag
                    at = SPACE.match(first, tag.end()).end()
                if first[at:at+1] == '{':
                    end = _group_end(first, at)
                    if end is None:
                        return None
                    pos = SPACE.match(first, end).end()
                    continue
                if not tag:
                    return None
        pos = SPACE.match(first, m.end()).end()
        # C89 allows declaration specifiers with an omitted type (e.g. register a).
        if not has_type and (rest := _declarator(first[pos:])) and names and rest[0] in names:
            break
    if not pos:
        return None
    spec = first[:pos].strip()
    if not has_type:
        spec += ' int'
    result = {}
    for decl in [first[pos:], *decls[1:]]:
        parsed = _declarator(decl)
        if parsed is None:
            return None
        name, pointer = parsed
        if name in result or (names is not None and name not in names) or (not pointer and 'void' in spec.split()):
            return None
        result[name] = (spec, decl.strip())
    return result


def _declaration_parts(code, start, end=None):
    """Split a declaration on top-level commas and its terminating semicolon."""
    parts, pos = [], start
    while token := TOP_LEVEL.search(code, pos, len(code) if end is None else end):
        char = token[0]
        if char in GROUPS:
            pos = _group_end(code, token.start())
            if pos is None:
                return None
            continue
        if char not in ',;':
            return None
        parts.append(code[start:token.start()])
        pos = start = token.end()
        if char == ';':
            return parts, pos
    return None


def _kr_definition(code, core, typedefs):
    """Recognize an identifier list followed by declarations and a body."""
    head = KR_HEAD.match(code, core)
    if not head:
        return None
    name = head['name'] or head['wrapped']
    result = head['result'].strip()
    if name in KEYWORDS or 'typedef' in result.split():
        return None
    if set(result.split()) <= STORAGE | QUALIFIERS:
        result = (result + ' int').strip()
    names = IDENT.findall(head['names'])
    if KEYWORDS.intersection(names) or typedefs.intersection(names) or len(names) != len(set(names)):
        return None
    params = {}
    start = head.end()
    while True:
        start = SPACE.match(code, start).end()
        if code[start:start+1] == '{':
            # Undeclared identifiers default to int in a C89 identifier list.
            ordered = tuple((n, *params.get(n, ('int', n))) for n in names)
            return name, start, (result, ordered)
        if code[start:start+1] in ('', ';') or not IDENT.match(code, start):
            return None
        declaration = _declaration_parts(code, start)
        if not declaration:
            return None
        decls, start = declaration
        declared = _parameter_declaration(decls, names)
        if not declared or params.keys() & declared.keys():
            return None
        params.update(declared)


def kr_abi_parameters(item):
    """Named parameter declarations for the repo's SHC -fpu=single ABI checks."""
    for name, spec, decl in item['kr'][1]:
        # Parameter arrays and functions adjust to pointers. All pointer types
        # occupy an integer slot, including pointers to inline aggregate types.
        if _declarator(decl)[1]:
            yield name, 'void *' + name
            continue
        spec = re.sub(r'\b(?:register|const|volatile)\b', '', spec).strip()
        if '{' in spec:
            # Pass a tag to the existing aggregate layout reader, or keep an
            # anonymous by-value aggregate unresolved instead of guessing.
            spec = spec.split('{', 1)[0].strip()
        if spec in ('float', 'double'):
            # Default float promotion takes the same single FP slot with SHC
            # -fpu=single, which also represents double as single precision.
            spec = 'float'
        yield name, ' '.join((spec, name))


def kr_return_type(item):
    return re.sub(r'\b(?:extern|static|register|const|volatile)\b', '', item['kr'][0]).strip()


def signature_header(item):
    """Typed ABI view of a K&R header. The source header stays lossless."""
    if 'kr' not in item:
        return item['header']
    params = ', '.join(decl for _, decl in kr_abi_parameters(item))
    return '%s %s(%s)' % (kr_return_type(item), item['name'], params)


def kr_definitions(text):
    """Find just the old-style definitions for callers retaining an ANSI scanner."""
    return [item for item in items(text) if 'kr' in item]


def _skip(text, i):
    """Index after a comment/string/char literal starting at i, or None."""
    if text.startswith('/*', i):
        j = text.find('*/', i+2)
        return len(text) if j < 0 else j+2
    if text.startswith('//', i):
        j = text.find('\n', i)
        return len(text) if j < 0 else j
    if text[i] in '"\'':
        q, j = text[i], i+1
        while j < len(text) and text[j] != q and text[j] != '\n':
            j += 2 if text[j] == '\\' else 1
        return min(j+1, len(text))
    return None


def blank(text):
    """Same-length copy with comments, strings and preprocessor lines replaced by spaces,
    so that braces and semicolons can be found by position."""
    out, i, n = list(text), 0, len(text)
    line_start = True
    while i < n:
        c = text[i]
        if line_start and c == '#':
            j = i
            while j < n:
                k = text.find('\n', j)
                k = n if k < 0 else k
                if k > 0 and text[k-1] == '\\':
                    j = k+1
                    continue
                break
            for x in range(i, k):
                out[x] = ' ' if text[x] != '\n' else '\n'
            i = k
            continue
        j = _skip(text, i)
        if j is not None:
            for x in range(i, j):
                if text[x] != '\n':
                    out[x] = ' '
            i = j
            continue
        line_start = c == '\n' or (line_start and c in ' \t')
        i += 1
    return ''.join(out)


def blank_comments(text):
    """Same-length copy with only comments and string/char literals blanked."""
    out, i, n = list(text), 0, len(text)
    while i < n:
        j = _skip(text, i)
        if j is None:
            i += 1
            continue
        for x in range(i, j):
            if text[x] != '\n':
                out[x] = ' '
        i = j
    return ''.join(out)


def items(text):
    """Top-level items: dict(kind='func'|'decl', name, start, end, header).
    'start' is just after the previous top-level item (comments before an item belong to it)."""
    b = blank(text)
    res, depth, start, i, n = [], 0, 0, 0, len(b)
    paren = 0
    typedefs = set()
    while i < n:
        c = b[i]
        if c in '{;' and depth == 0 and paren == 0:
            core = SPACE.match(b, start).end()
            kr = _kr_definition(b, core, typedefs)
            if kr:
                name, body, signature = kr
                end = _group_end(b, body)
                if end is not None:
                    res.append(dict(kind='func', name=name, start=start, core=core,
                                    body=body, end=end, header=text[core:body], kr=signature))
                    start = i = end
                    continue
        if c == '(':
            paren += 1
        elif c == ')':
            paren -= 1
        elif c == '{':
            if depth == 0 and paren == 0:
                header = b[start:i]
                is_func = ('(' in header and '=' not in header and
                           not re.match(r'\s*(typedef|struct|union|enum)\b', header))
                # find matching brace
                d, j = 0, i
                while j < n:
                    if b[j] == '{':
                        d += 1
                    elif b[j] == '}':
                        d -= 1
                        if d == 0:
                            break
                    j += 1
                if is_func:
                    name = _func_name(header)
                    core = start+len(header)-len(header.lstrip())
                    res.append(dict(kind='func', name=name, start=start, core=core, body=i, end=j+1,
                                    header=text[core:i]))
                    start, i = j+1, j+1
                    continue
                i = j+1      # struct/initializer braces: continue to the ';'
                continue
        elif c == ';' and depth == 0 and paren == 0:
            header = b[start:i]
            core = start+len(header)-len(header.lstrip())
            if TYPEDEF.match(b, core):
                declaration = _declaration_parts(b, core+len('typedef'), i+1)
                if declaration:
                    typedefs.update(_parameter_declaration(declaration[0]) or ())
            res.append(dict(kind='decl', name=_decl_name(header), start=start, core=core, end=i+1,
                            header=text[core:i+1]))
            start = i+1
        i += 1
    return res


def _func_name(header):
    k = header.find('(')
    m = list(IDENT.finditer(header[:k]))
    return m[-1].group() if m else None


def _decl_name(header):
    h = re.sub(r'\{[^{}]*\}', ' ', header)
    h = h.split('=')[0]
    k = h.find('(')
    if k >= 0 and re.search(r'\(\s*\*', h):   # function pointer variable
        m = IDENT.search(h, h.find('*', k))
        return m.group() if m else None
    if k >= 0:
        h = h[:k]
    h = re.sub(r'\[[^\]]*\]', ' ', h)
    m = list(IDENT.finditer(h))
    return m[-1].group() if m else None


def strip_comments_lead(s):
    """The text of an item without leading whitespace/comments."""
    return re.sub(r'^(\s|/\*.*?\*/|//[^\n]*\n)*', '', s, flags=re.S)
