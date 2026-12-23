"""Read the little-endian SH SYSROF objects used by the Katana toolchain.

Record framing is independent of the contents. Unsupported features are
reported on the parsed object so the linker can hand the original bytes to
Hitachi. Damaged framing or malformed supported records are errors, never
fallback candidates.
"""
from dataclasses import dataclass
from pathlib import Path
from struct import unpack_from
from typing import NamedTuple


SECTIONS, REFERENCES, EXPORTS = 0x08, 0x0C, 0x14
SECTION_DATA, DATA, RELOCATIONS, END = 0x1A, 0x1C, 0x20, 0x7F
LAST = 0x80
LITTLE_ENDIAN_LONG = bytes.fromhex('18 08 10 08 08 08 00 08')
LITTLE_ENDIAN_WORD = bytes.fromhex('08 08 00 08')
BYTE = bytes.fromhex('00 08')
BRANCH12 = bytes.fromhex('0c 04 00 08')
ADDRESS, NAME, CONSTANT, SIZE, START = 0, 2, 3, 4, 5
ADD, SUB, MUL, DIV, NEG, SHR, SHL = range(0x20, 0x27)
CHECK_SHIFT = 0x28
END_OF_EXPRESSION = 0xFF
_INDEXED = (ADDRESS, NAME, SIZE, START)
_UNARY = (NEG, SHR, SHL, CHECK_SHIFT)
# These ranges describe one game-sized object, not a host memory image.
_MAX_SECTION_BYTES = 64 * 1024 * 1024


class SysrofError(ValueError):
    """Malformed or corrupt SYSROF object."""


class Section(NamedTuple):
    name: str
    size: int
    alignment: int
    code: bool
    index: int


class Token(NamedTuple):
    opcode: int
    operand: int | None = None


@dataclass(frozen=True, slots=True)
class Relocation:
    section_index: int
    offset: int
    mode: int
    field: bytes
    tokens: tuple[Token, ...]
    expression: bytes
    record_offset: int

    @property
    def field_bytes(self):
        return len(self.field) // 2

    @property
    def width(self):
        return sum(self.field[1::2])


@dataclass(slots=True)
class SysrofObject:
    sections: dict[str, Section]
    references: list[str]
    exports: dict[str, tuple[str, int]]
    section_data: dict[str, bytearray]
    relocations: list[Relocation]
    data_ranges: dict[str, list[tuple[int, int]]]
    unsupported: tuple[str, ...]


def _bytes(data_or_path):
    return (bytes(data_or_path) if isinstance(data_or_path, (bytes, bytearray, memoryview))
            else Path(data_or_path).read_bytes())


def records(data_or_path):
    """Yield (file offset, record) and require exactly one final, empty END."""
    data = _bytes(data_or_path)
    at, size = 0, len(data)
    while at < size:
        if at + 2 > size:
            raise SysrofError(f'truncated record header at {at:#x}')
        stop = at + data[at + 1]
        if stop - at < 3:
            raise SysrofError(f'invalid record length at {at:#x}')
        if stop > size:
            raise SysrofError(f'truncated record at {at:#x}')
        record = data[at:stop]
        if sum(record) & 0xFF != 0xFF:
            raise SysrofError(f'bad record checksum at {at:#x}')
        if record[0] & 0x7F == END:
            if record != b'\xff\x03\xfd':
                raise SysrofError(f'invalid END record at {at:#x}')
            if stop != size:
                raise SysrofError(f'trailing bytes after END at {stop:#x}')
            yield at, record
            return
        yield at, record
        at = stop
    raise SysrofError('missing END record')


def runs(data_or_path):
    """Yield (file offset, kind, joined body) for each completed run."""
    kind, pieces, start = None, [], 0
    for at, record in records(data_or_path):
        this = record[0] & 0x7F
        if kind is None:
            start, kind = at, this
        elif kind != this:
            raise SysrofError(f'record at {at:#x} breaks run of kind {kind:#04x}')
        part = record[2:-1]
        if record[0] & LAST:
            yield start, this, b''.join((*pieces, part)) if pieces else part
            pieces.clear()
            kind = None
        else:
            pieces.append(part)


def _u32(buf, at=0):
    return unpack_from('>I', buf, at)[0]


# The field mode's upper nibble determines the number of descriptor pairs.
# An unrecognised mode is not assumed to follow that framing.
_FIELD_BYTES = {0x04: 1, 0x05: 1, 0x07: 1, 0x14: 2, 0x15: 2, 0x34: 4, 0x35: 4}
_BINARY = (ADD, SUB, MUL, DIV)


def _expression(expr, at, nrefs, nsecs, unsupported):
    if not expr or expr[-1] != END_OF_EXPRESSION:
        raise SysrofError(f'missing relocation expression terminator at {at:#x}')
    if len(expr) == 4 and expr[0] == NAME:
        index = expr[1] << 8 | expr[2]
        if index >= nrefs:
            raise SysrofError(f'invalid relocation index {index} at {at:#x}')
        return (Token(NAME, index),)
    limit, i, depth, tokens = len(expr) - 1, 0, 0, []
    while i < limit:
        op, operand = expr[i], None
        i += 1
        if op in _INDEXED:
            if i + 2 > limit:
                raise SysrofError(f'truncated relocation index at {at:#x}')
            operand = expr[i] << 8 | expr[i + 1]
            i += 2
            if operand >= (nrefs if op == NAME else nsecs):
                raise SysrofError(f'invalid relocation index {operand} at {at:#x}')
        elif op in (CONSTANT, SHR, SHL):
            if i >= limit or expr[i] not in (1, 2, 4) or i + 1 + expr[i] > limit:
                raise SysrofError(f'invalid relocation literal at {at:#x}')
            stop = i + 1 + expr[i]
            # Hitachi sign-extends byte constants, but zero-extends words.
            operand = int.from_bytes(expr[i + 1:stop], 'big', signed=op == CONSTANT and expr[i] != 2)
            i = stop
        elif op == END_OF_EXPRESSION:
            raise SysrofError(f'early relocation expression terminator at {at:#x}')
        elif op not in _UNARY and op not in _BINARY:
            unsupported.append(f'relocation opcode {op:#04x} at {at:#x}')
            return (*tokens, Token(op))
        if op in _BINARY:
            if depth < 2:
                raise SysrofError(f'relocation stack underflow at {at:#x}')
            depth -= 1
        elif op in _UNARY:
            if not depth:
                raise SysrofError(f'relocation stack underflow at {at:#x}')
        else:
            depth += 1
        tokens.append(Token(op, operand))
    if depth != 1:
        raise SysrofError(f'relocation expression leaves {depth} values at {at:#x}')
    return tuple(tokens)


def parse(data_or_path) -> SysrofObject:
    """Parse the record stream once. Unwritten bytes in sections read as zero.

    `data_ranges` records the half-open initialized extents (section-relative)
    separately, so a caller can distinguish an explicit zero from a reserve.
    """
    sections, refs, exports, data, relocs, extents = {}, [], {}, {}, [], {}
    sec_list, unsupported, selected, allocated = [], [], None, 0
    for at, kind, body in runs(data_or_path):
        i, length = 0, len(body)
        if kind in (0x00, 0x04, 0x06, END):
            # Tool signature, timestamp and module bookkeeping, not load bytes.
            continue
        if kind == SECTIONS:
            while i < length:
                if i + 17 > length or (stop := i + 17 + body[i + 16]) > length:
                    raise SysrofError(f'truncated section table at {at:#x}')
                name = body[i + 17:stop].decode('latin-1')
                size, alignment = unpack_from('>II', body, i + 5)
                if not name or name in sections or not alignment or alignment & (alignment - 1):
                    raise SysrofError(f'invalid section {name!r} or alignment {alignment} at {at:#x}')
                if body[i:i + 5] != b'\x40\0\0\0\0' or body[i + 13:i + 16] not in (
                        b'\0\xff\xc0', b'\x10\xff\xc0'):
                    unsupported.append(f'section attributes for {name} at {at:#x}')
                allocated += size
                if allocated > _MAX_SECTION_BYTES:
                    raise SysrofError(f'object sections exceed {_MAX_SECTION_BYTES:#x} bytes')
                sec = Section(name, size, alignment, not body[i + 13] & 0x10, len(sec_list))
                sec_list.append(sec)
                sections[name], data[name], extents[name] = sec, bytearray(size), []
                i = stop
        elif kind == REFERENCES:
            while i < length:
                if i + 2 > length or (stop := i + 2 + body[i + 1]) > length or stop == i + 2:
                    raise SysrofError(f'invalid external reference at {at:#x}')
                if body[i] != 0xC0:
                    unsupported.append(f'external reference attributes at {at:#x}')
                refs.append(body[i + 2:stop].decode('latin-1'))
                i = stop
        elif kind == EXPORTS:
            while i < length:
                if i + 8 > length or (stop := i + 8 + body[i + 7]) > length or stop == i + 8:
                    raise SysrofError(f'invalid export at {at:#x}')
                index, flags, offset = unpack_from('>HBI', body, i)
                name = body[i + 8:stop].decode('latin-1')
                if index >= len(sec_list) or offset > sec_list[index].size:
                    if flags in (0, 0x20):
                        raise SysrofError(f'export {name} outside its section at {at:#x}')
                    unsupported.append(f'export attributes for {name} at {at:#x}')
                else:
                    if flags not in (0, 0x20):
                        unsupported.append(f'export attributes for {name} at {at:#x}')
                    place = (sec_list[index].name, offset)
                    if exports.setdefault(name, place) != place:
                        raise SysrofError(f'conflicting export {name} at {at:#x}')
                i = stop
        elif kind == SECTION_DATA:
            if length != 4 or (index := _u32(body)) >= len(sec_list):
                raise SysrofError(f'invalid section selection at {at:#x}')
            selected = sec_list[index]
        elif kind == DATA:
            if selected is None:
                raise SysrofError(f'data without a section selection at {at:#x}')
            dest, ranges = data[selected.name], extents[selected.name]
            while i < length:
                mode = body[i]
                if mode not in (0x80, 0xC0):
                    unsupported.append(f'data mode {mode:#04x} at {at:#x}')
                    break
                # 80: offset:u32 length:u8 literal[length].
                # c0: offset:u32 repeat:u32 width:u8 pattern[width].
                head = 6 if mode == 0x80 else 10
                if i + head > length:
                    raise SysrofError(f'truncated data descriptor at {at:#x}')
                offset, width = _u32(body, i + 1), body[i + head - 1]
                count = 1 if mode == 0x80 else _u32(body, i + 5)
                stop, end = i + head + width, offset + count * width
                if not width or not count or stop > length or end > len(dest):
                    raise SysrofError(f'data extent outside record or section at {at:#x}')
                if ranges and offset < ranges[-1][1]:
                    raise SysrofError(f'overlapping or unordered data extents at {at:#x}')
                ranges.append((offset, end))
                dest[offset:end] = body[i + head:stop] * count
                i = stop
        elif kind == RELOCATIONS:
            if selected is None:
                raise SysrofError(f'relocations without a section selection at {at:#x}')
            while i < length:
                mode = body[i]
                n = _FIELD_BYTES.get(mode)
                if n is None:
                    unsupported.append(f'relocation mode {mode:#04x} at {at:#x}')
                    break
                head = i + 5 + 2 * n
                if head >= length or (stop := head + 1 + body[head]) > length:
                    raise SysrofError(f'truncated relocation at {at:#x}')
                offset = _u32(body, i + 1)
                if offset + n > selected.size:
                    raise SysrofError(f'relocation outside {selected.name} at {at:#x}')
                field, expr = body[i + 5:head], body[head + 1:stop]
                tokens = _expression(expr, at, len(refs), len(sec_list), unsupported)
                relocs.append(Relocation(selected.index, offset, mode, field, tokens, expr, at))
                i = stop
        else:
            unsupported.append(f'unknown record kind {kind:#04x} at {at:#x}')
    return SysrofObject(sections, refs, exports, data, relocs, extents, tuple(unsupported))


def _parsed(data_or_path):
    return data_or_path if isinstance(data_or_path, SysrofObject) else parse(data_or_path)


def sections(data_or_path):
    return _parsed(data_or_path).sections


def exports(data_or_path):
    return _parsed(data_or_path).exports


def references(data_or_path):
    return set(_parsed(data_or_path).references)


def reference_names(data_or_path):
    return list(_parsed(data_or_path).references)


def relocations(data_or_path):
    return _parsed(data_or_path).relocations


def bounded(data_or_path):
    """Section names used by STARTOF or SIZEOF, in section table order."""
    obj = _parsed(data_or_path)
    for reason in obj.unsupported:
        if reason.startswith('relocation '):
            raise SysrofError(reason)
    indices = {token.operand for reloc in obj.relocations for token in reloc.tokens
               if token.opcode in (SIZE, START)}
    return [sec.name for sec in obj.sections.values() if sec.index in indices]


def c_name(name):
    return name.removeprefix('_')
