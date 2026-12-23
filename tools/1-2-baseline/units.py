#!/usr/bin/env python3
"""units.py <objects.txt>: the link order with C units in place of the asm files they replace.

A C unit is a .c file anywhere under src/ (src/<name>.c, src/game/actor/<name>.c; tools/srcpaths.py)
whose first line is
    /* @unit <start>-<end> [@data <dstart>-<dend>] [@fill <pattern>[:<tail-pattern>[:0900]]] [@poolalign <n>] [@shc <release>] [shc options] */
(addresses in hex). Every asm file starting inside [start, end) is dropped from the link order and
build/obj/c_<name>.obj takes the place of the first. With @data, the unit's constant data (its C
section: initialised tables, string literals) is its own piece, build/obj/c_<name>_data.obj, in
place of the asm files in [dstart, dend); both ranges must start and end on asm file boundaries
(add them to functions.txt: "F <addr> 0 FUN_<addr>" for a function start, "D <addr> 0
data_<addr>" for a data boundary). Prints one object path per line (build-relative,
backslashes for the Windows linker), then nothing else. With --units, prints instead:
    <name> <start> <end> <dstart|-> <dend|-> <fill pattern> <pool alignment|-> [@shc <tag>] <options...>
The optional fill pattern (a hex byte or little-endian word, default NOP) repeats in reserved
gaps and trailing padding; a reserved word before pool data is always 0000, as in this game.
A unit that ends its original object file is padded with zeros there: @fill NOP:00. Add :<pattern> for a different trailing fill.
The nop alias selects 0009 words and requires aligned whole-word padding.
A third :0900 component pads code .ALIGN/.POOLALIGN gaps with the byte-swapped nop
(bytes 00 09) of the Access/Network objects instead of 0009; it needs the tail spelled out.
The reviewed -fpu=mixed option omits the default -fpu=single (SHC mixed FPU
mode with FPSCR.PR switching, matching Hitachi runtime64) and is mutually
exclusive with -fpu=double. The reviewed -nosize and -speed flags are mutually
exclusive and follow the other SHC options: -nosize omits the default -size
(Hitachi default balance mode) and -speed replaces -size. The default -extra=a=800
(code and pools aligned to 32 bytes) is replaced by a unit's own -extra=a=... and
dropped by -noextra. None of these flags are SDK-only. A tagged compiler is, except
the releases in GAME_SHC, which the game's own code was built with.
A unit's name is its file stem, whatever folder it sits in: two .c files under src/ with one stem
are refused. @patch <file>.patches is looked up next to the .c file first, then in src/.
Also: --sources prints "<name> <path>" for every unit; --source <name> prints one unit's path;
--patch <file.c> prints its resolved @patch file (or -); --bss <file.c> its @bss range (or -).
"""
import os as _tp_os, sys as _tp_sys  # noqa: E401  every tools folder on the import path (tools/toolpath.py)
_tp_sys.path.insert(0, _tp_os.path.normpath(_tp_os.path.join(_tp_os.path.dirname(_tp_os.path.abspath(__file__)), '..')))
import toolpath  # noqa: E402,F401
import hashlib, os, re, sys
import srcpaths
from pathlib import Path

HEAD = re.compile(r'\s*/\*\s*@unit\s+([0-9A-Fa-f]{8})-([0-9A-Fa-f]{8})'
                  r'(?:\s+@data\s+([0-9A-Fa-f]{8})-([0-9A-Fa-f]{8}))?'
                  r'(?:\s+@bss\s+([0-9A-Fa-f]{8})-([0-9A-Fa-f]{8}))?'
                  r'(?:\s+@fill\s+((?:[0-9A-Fa-f]{2}(?:[0-9A-Fa-f]{2})?|[Nn][Oo][Pp])(?::(?:[0-9A-Fa-f]{2}(?:[0-9A-Fa-f]{2})?|[Nn][Oo][Pp])(?::0900)?)?)(?=\s|\*/))?'
                  r'(?:\s+@poolalign\s+(\d+)(?=\s|\*/))?'
                  r'(?:\s+@patch\s+([A-Za-z0-9_.-]+\.patches)(?=\s|\*/))?'
                  r'(?:\s+@shc\s+(\S+?)(?=\s|\*/))?\s*(.*?)\s*\*/')


# SHC is a driver. Bind the executable and its separate compiler phases to
# the releases pinned below. DC_SDK_ROOT (environment or .env) is the folder that holds them.
def _sdk_root():
    """DC_SDK_ROOT from the environment, else from .env, else ~/sdk."""
    if os.environ.get('DC_SDK_ROOT'):
        return os.environ['DC_SDK_ROOT']
    env = Path(__file__).resolve().parents[2]/'.env'
    m = re.search(r'^(?:export\s+)?DC_SDK_ROOT=["\']?([^"\'\n]+)', env.read_text(), re.M) if env.is_file() else None
    return os.path.expandvars(os.path.expanduser(m[1] if m else '~/sdk'))


SDK_ROOT = _sdk_root()
# tag: (version string, SHA-256 of shc.exe, SHA-256 of the phase list verified_compiler() builds).
# Each release is looked for as DC_SDK_ROOT/shc-v<tag>-dl or DC_SDK_ROOT/katana-r9-shc-v<tag>.
SDK_SHC = {
    '5.0r10': (
        'SH SERIES C Compiler Ver. 5.0(Release10)',
        'f41e67a2b477dae4591c4ebb19fc3f59381daf436ea49272e5defa32df8c4d5f',
        '6cec5435b3d95ad6093cfef8d66e689ee0d7af1f26380a70992158276bd84100',
    ),
    '5.0r26': (
        'SH SERIES C Compiler Ver. 5.0(Release26)',
        'dd59c6089bffb98e661412b98e6be1aa66905228665a6783d1b9056f15912d9f',
        '47ef1891bf31379c10d1678adbc1d8a62c50af623c4959dcd634cc564b51e3c4',
    ),
    '5.0r28': (
        'SH SERIES C Compiler Ver. 5.0(Release28)',
        'dfcc398be4b0c215e5175d87e6ed63086eddf57c42feb1ca9a871007b4caea6a',
        '9818d1b04d6769e41c1d2a908b9daac54c8ab5af7950b36ab1e4d04cfd81faba',
    ),
    '5.0r31': (
        'SH SERIES C/C++ Compiler Ver. 5.0(Release31)',
        '7113feff1bd1f34915a52553848d9df545d1792d1972977d56a2a8536a2d94ab',
        'a5ff3ffde4ea4c304ba2563dea92d2dadcf9898ef610d49c8fae74afbad07876',
    ),
    '5.0r32': (
        'SH SERIES C/C++ Compiler Ver. 5.0(Release32)',
        'ea01cdd6b64e4427abe57ac0b2e58010839720d90484ded76429131f9d585f4a',
        '44a821120a008e44e5dd519143e41b5b48ebfcaa02005c332f416d55b47dc93f',
    ),
    '5.1r01': (
        'SH SERIES C/C++ Compiler Ver. 5.1(Release01)',
        '359095440ec91da910f439339142f878b85d6d7f17d29c9acc51872d17827376',
        'ff9f8c7b38ca6ff6985d0ab63a5b3bee72846122500ca7c6c1f17b9d32bec8f1',
    ),
    '5.1r03': (
        'SH SERIES C/C++ Compiler Ver. 5.1(Release03)',
        'c8ab1018c7777d601cd3b11e5d044d2f8072751fbacd086a0fd5e3b04fd79eca',
        'f48324db31269d22af71de5a4b5c95bbba4db3719b534bfc23446d2cd7e79579',
    ),
    '5.1r04': (
        'SH SERIES C/C++ Compiler Ver. 5.1(Release04)',
        'e739388d5d1addb9a4081c4d16cb35d013989c1128b9b3988e3be76e2a384e91',
        '6705980e3bf331fbdda75149b43bf85c53b9cbc959bb7e4eb0a3057ad9d0f521',
    ),
    '5.1r08': (
        'SH SERIES C/C++ Compiler Ver. 5.1(Release08)',
        '707dd917024423deceba1028b40e547f8eebad7026489cf452ef5a11a00170cc',
        'f123b0bee70cf4581c97259888c823dff9404116a61ea2a5527343f45e3a4b6c',
    ),
    '5.1r11': (
        'SH SERIES C/C++ Compiler Ver. 5.1(Release11)',
        '10d544d829edabc0ac3b26161e311e8bd09edeba00f0bf76ad80743f3299eca6',
        '1fe82b1de92199e9b7a9f059574b843bc98a9c0ce02ffb6d9d4a9d75132f1010',
    ),
    '5.1r13': (
        'SH SERIES C/C++ Compiler Ver. 5.1(Release13)',
        '6b8db1f92c53f146be06f6faec61a58212ad15669ddc1a5a48405ceb726e3987',
        '420af055162b7acb0d8350725efb6bb189106393ba70d4fbdfd164705e47b487',
    ),
}
# The releases whose code generator the game's own code shows. Every other tag needs an sdk.txt span.
GAME_SHC = ('5.1r03', '5.1r04')
SHC_PHASES = ('shcasm', 'shcfrt', 'shcgen', 'shcmdl', 'shcpep', 'shcpp',
              'shcppfrt', 'shcprep', 'shcprm', 'shctil')
# Release 11 ships without the C++ phases (shcpp, shcppfrt); C units never run them.
RELEASE_PHASES = {
    '5.0r10': tuple(p for p in SHC_PHASES if p not in ('shcpp', 'shcppfrt', 'shcprep')),
    '5.1r11': tuple(p for p in SHC_PHASES if p not in ('shcpp', 'shcppfrt')),
}
# Reviewed unit options, in header order. One -extra=a= value at most: SHC keeps
# only the last -extra (warning 1300), so a=400 and a=800 together are a=c00.
# -fpu=double and -speed override the project's -fpu=single and -size (warning 1300).
# -fpu=mixed omits -fpu=single (SHC's default mixed FPU mode with FPSCR.PR switching)
# and -nosize omits -size (SHC's default balance mode); neither is passed to shc.exe.
UNIT_OPTIONS = ('-align16', '-noextra', '-extra=a=400', '-extra=a=800', '-extra=a=c00',
                '-macsave=0', '-macsave=1', '-round=zero', '-round=nearest', '-noloop', '-fpu=double', '-fpu=mixed', '-nosize', '-size', '-speed', '-goptimize', '-cpu=sh3', '-pic=1', '-optimize=0')


def effective_shc_flags(base_flags, unit_options=(), compiler_tag=None):
    """Resolve project base SHC flags + unit options into the argv passed to shc.exe.

    Works on either (base_flags, unit_options) or a single pre-combined flag list. build.sh asks for the
    same list through `units.py --flags`, so the build and the gates cannot disagree.
    -fpu=mixed omits -fpu=single (and itself); -nosize omits -size (and itself); -speed replaces -size;
    a unit's -extra=a=... replaces the project's -extra=a=800, and -noextra drops it.
    SHC 5.0r10 rejects -round=nearest, so drop it when compiler_tag == '5.0r10'.
    """
    combined = [*base_flags, *unit_options]
    extras = [f for f in combined if f.startswith('-extra=')]
    out = []
    for flag in combined:
        if '-cpu=sh3' in combined and flag in ('-cpu=sh4', '-fpu=single', '-division=cpu', '-round=nearest'):
            continue
        if compiler_tag == '5.0r10' and flag == '-round=nearest':
            continue
        if '-fpu=mixed' in combined and flag in ('-fpu=single', '-fpu=mixed'):
            continue
        if '-nosize' in combined and flag in ('-size', '-nosize'):
            continue
        if '-speed' in combined and flag == '-size':
            continue
        if '-round=zero' in combined and flag == '-round=nearest':
            continue
        if flag == '-noextra' or flag.startswith('-extra=') and ('-noextra' in combined or flag != extras[-1]):
            continue
        if flag in out:
            continue
        out.append(flag)
    return out


def shc_option_key(flag):
    """SHC uses one optimization-goal parameter for the two bare switches."""
    return '-size' if flag == '-speed' else str(flag).split('=', 1)[0]


def has_duplicate_shc_overrides(args):
    """The override families that matching permits to emit warning 1300."""
    keys = [shc_option_key(arg) for arg in args
            if arg in ('-size', '-speed') or str(arg).startswith(('-cpu=', '-macsave=', '-fpu=', '-pic=', '-optimize='))]
    return len(keys) != len(set(keys))


def compiler_identity(tag):
    """The pinned record of a release. It holds no path: evidence files are committed."""
    if tag not in SDK_SHC:
        raise ValueError('unsupported @shc '+str(tag))
    version, sha256, phases_sha256 = SDK_SHC[tag]
    return dict(tag=tag, version=version, sha256=sha256, phases_sha256=phases_sha256)


def compiler_path(tag):
    """This machine's shc.exe of a release."""
    compiler_identity(tag)
    folders = [os.path.join(SDK_ROOT, n % tag) for n in ('shc-v%s-dl', 'katana-r9-shc-v%s')]
    for folder in folders:
        for sub in ('bin', 'utils/compiler/Shc/bin', ''):
            for name in ('shc.exe', 'SHC.EXE'):
                path = Path(folder, sub, name)
                if path.is_file():
                    return path
    raise ValueError('@shc %s is not installed: no shc.exe in %s' % (tag, ' or '.join(folders)))


def phases_digest(path, tag):
    """SHA-256 of the "<phase>.exe <sha256>" list of the compiler passes next to shc.exe."""
    rows = []
    for name in RELEASE_PHASES.get(tag, SHC_PHASES):
        p = path.with_name(name + '.exe')
        p = p if p.exists() else path.with_name(name.upper() + '.EXE')
        rows.append('%s.exe %s\n' % (name, hashlib.sha256(p.read_bytes()).hexdigest()))
    return hashlib.sha256(''.join(rows).encode()).hexdigest()


def verified_compiler(tag):
    record, path = compiler_identity(tag), compiler_path(tag)
    if hashlib.sha256(path.read_bytes()).hexdigest() != record['sha256']:
        raise ValueError('@shc '+tag+' compiler SHA-256 mismatch: '+str(path))
    if phases_digest(path, tag) != record['phases_sha256']:
        raise ValueError('@shc '+tag+' compiler phases SHA-256 mismatch: '+str(path.parent))
    return record


def require_sdk(root, tag, start, end, data=None):
    """Refuse a release the game was not built with, outside the library spans of sdk.txt."""
    compiler_identity(tag)
    if tag in GAME_SHC:
        return
    ranges, entries = [], set()
    for line in (root/'sdk.txt').read_text().splitlines():
        fields = line.split()
        if fields and fields[0] == 'range':
            ranges.append(tuple(int(x, 16) for x in fields[1:3]))
        elif fields and fields[0] == 'func':
            entries.add(int(fields[1], 16))
    code_ranges = list(ranges)
    if not any(lo <= start < end <= hi for lo, hi in ranges) and entries:
        for line in (root/'functions.txt').read_text().splitlines():
            fields = line.split()
            if fields and fields[0] == 'F':
                addr = int(fields[1], 16)
                if addr in entries:
                    code_ranges.append((addr, addr+int(fields[2])))
    # A single SDK signature authorizes the bytes of that function. It
    # cannot authorize intervening game code or a separate data span.
    cursor = start
    for lo, hi in sorted(code_ranges):
        if lo <= cursor < hi:
            cursor = hi
    if (start >= end or end > cursor
            or data and not any(lo <= data[0] < data[1] <= hi for lo, hi in ranges)):
        raise ValueError('@shc '+tag+' requires SDK-only unit spans in sdk.txt')


def is_sdk_functions_span(root, start, end):
    """Return True iff [start, end) is inside an sdk.txt range, OR contains >=1
    function in functions.txt and EVERY such function is covered by sdk.txt
    (range or `func <addr>`). Used to scope the narrow M5 #pragma inline exception."""
    if start >= end or not (root/'sdk.txt').is_file():
        return False
    ranges, entries = [], set()
    for line in (root/'sdk.txt').read_text().splitlines():
        fields = line.split()
        if fields and fields[0] == 'range':
            ranges.append(tuple(int(x, 16) for x in fields[1:3]))
        elif fields and fields[0] == 'func':
            entries.add(int(fields[1], 16))
    if any(lo <= start < end <= hi for lo, hi in ranges):
        return True
    if not (root/'functions.txt').is_file():
        return False
    found = 0
    for line in (root/'functions.txt').read_text().splitlines():
        fields = line.split()
        if fields and fields[0] == 'F':
            addr = int(fields[1], 16)
            if start <= addr < end:
                found += 1
                if addr not in entries and not any(lo <= addr < hi for lo, hi in ranges):
                    return False
    return found > 0


def unit_bss(first):
    """Return [bstart, bend] from an optional @bss <bstart>-<bend> clause, or None."""
    m = HEAD.match(first)
    if not m or not m.group(5):
        return None
    bs, be = int(m.group(5), 16), int(m.group(6), 16)
    if bs >= be:
        raise ValueError('@bss range must be non-empty')
    return [bs, be]


def unit_patch(first, root=None, source=None):
    """Return the patch filename from an optional @patch <file>.patches clause, or None.
    With root, the file must exist next to source (the unit's .c) or in src/ (unit_patch_path)."""
    m = HEAD.match(first)
    if not m or not m.group(9):
        return None
    name = m.group(9)
    if '/' in name or '\\' in name or '..' in name:
        raise ValueError('@patch must be a plain filename next to its .c file or in src/')
    if root is not None:
        unit_patch_path(name, root, source)
    return name


def unit_patch_path(name, root, source=None):
    """The @patch file <name> of the unit source: next to it first, then src/ (fail closed)."""
    path = srcpaths.patch_path(name, source, root)
    if path is None:
        where = Path(source).parent if source is not None else Path(root) / 'src'
        raise ValueError('@patch file missing: ' + str(where / name))
    return path


def unit_header(first, root, source=None):
    """Parse the first line and validate metadata shared by build and matching."""
    m = HEAD.match(first)
    if not m:
        if re.match(r'\s*/\*\s*@unit\b', first):
            raise ValueError('malformed @unit header')
        return None
    s, e, ds, de, bs, be, fill, align, patch_name, tag, flags = m.groups()
    if patch_name:
        unit_patch(first, root, source)
    start, end = int(s, 16), int(e, 16)
    data = [int(ds, 16), int(de, 16)] if ds else None
    if bs and int(bs, 16) >= int(be, 16):
        raise ValueError('@bss range must be non-empty')
    if align and (int(align) < 2 or int(align) & (int(align)-1)):
        raise ValueError('@poolalign needs a power of two of at least 2')
    if '@' in flags:
        raise ValueError('invalid unit metadata')
    options = flags.split()
    compiler_options(['@shc', tag, *options] if tag else options)
    if tag:
        require_sdk(root, tag, start, end, data)
    return start, end, data, (fill or 'NOP').upper(), align or '-', tag, options


def compiler_options(options):
    """Split opt-in compiler metadata from a --units row's SHC flag list."""
    if options and options[0] == '@shc':
        if len(options) < 2:
            raise ValueError('missing @shc tag')
        tag, flags = options[1], options[2:]
        compiler_identity(tag)
        if (flags != [flag for flag in UNIT_OPTIONS if flag in flags]
                or ('-macsave=0' in flags and '-macsave=1' in flags)
                or ('-fpu=double' in flags and '-fpu=mixed' in flags)
                or ('-nosize' in flags and '-speed' in flags)
                or ('-round=zero' in flags and '-round=nearest' in flags)
                or sum(flag.startswith('-extra=') for flag in flags) > 1):
            raise ValueError('unsupported options for @shc '+tag)
        return tag, flags
    unknown = [f for f in options if f not in UNIT_OPTIONS]
    if unknown:
        raise ValueError('unsupported unit options: '+' '.join(unknown))
    if sum(f.startswith('-extra=') or f == '-noextra' for f in options) > 1:
        raise ValueError('expected at most one of -extra=a=... and -noextra')
    # Keep -fpu=mixed, -nosize, and -speed canonical.
    fpu_mixed = [f for f in options if f.lower() == '-fpu=mixed']
    if fpu_mixed and (fpu_mixed != ['-fpu=mixed'] or any(f.lower() == '-fpu=double' for f in options)):
        raise ValueError('expected a single -fpu=mixed without -fpu=double')
    speed = [f for f in options if f.lower().split('=', 1)[0] == '-speed']
    if speed and (speed != ['-speed'] or options[-1] != '-speed' or '-size' in options or '-nosize' in options):
        raise ValueError('expected a single bare -speed after the other unit options')
    nosize = [f for f in options if f.lower().split('=', 1)[0] == '-nosize']
    if nosize and (nosize != ['-nosize'] or options[-1] != '-nosize' or '-size' in options or '-speed' in options):
        raise ValueError('expected a single bare -nosize after the other unit options')
    return None, options


def unit_sources(root='.'):
    """[(name, path)] of every C unit under src/, recursively; exits on a duplicate stem."""
    try:
        files = srcpaths.c_files(root)
    except srcpaths.DuplicateStem as exc:
        sys.exit('[ERROR] ' + str(exc))
    out = []
    for c in files:
        if srcpaths.is_unit(c):
            try:
                srcpaths.check_folders(c, root)
            except ValueError as exc:
                sys.exit('[ERROR] C unit %s: %s' % (c, exc))
            out.append((c.stem, c))
    return out


def units():
    out = []
    for name, c in unit_sources():
        try:
            with c.open(errors='replace') as source:
                header = unit_header(source.readline(), Path.cwd(), c)
        except (OSError, ValueError) as exc:
            sys.exit('[ERROR] C unit %s: %s' % (c, exc))
        if header:
            out.append((name, *header))
    return out


def main():
    if len(sys.argv) >= 3 and sys.argv[1] == '--flags':
        # --flags <@shc tag or -> <base flags and unit options...>: the argv for shc.exe, one per line
        tag = None if sys.argv[2] == '-' else sys.argv[2]
        print('\n'.join(effective_shc_flags(sys.argv[3:], compiler_tag=tag)))
        return
    if len(sys.argv) == 3 and sys.argv[1] == '--compiler':
        try:
            verified_compiler(sys.argv[2])
            print(compiler_path(sys.argv[2]))
        except (OSError, ValueError) as exc:
            sys.exit('[ERROR] '+str(exc))
        return
    if len(sys.argv) == 3 and sys.argv[1] == '--bss':
        try:
            with open(sys.argv[2], errors='replace') as source:
                bss = unit_bss(source.readline())
            print(('%08X-%08X' % (bss[0], bss[1])) if bss else '-')
        except (OSError, ValueError) as exc:
            sys.exit('[ERROR] '+str(exc))
        return
    if len(sys.argv) == 3 and sys.argv[1] == '--patch':
        try:
            with open(sys.argv[2], errors='replace') as source:
                patch_name = unit_patch(source.readline())
            print(Path(_tp_os.path.relpath(unit_patch_path(patch_name, '.', Path(sys.argv[2])))).as_posix()
                  if patch_name else '-')
        except (OSError, ValueError) as exc:
            sys.exit('[ERROR] '+str(exc))
        return
    if len(sys.argv) == 2 and sys.argv[1] == '--sources':
        for name, path in unit_sources():
            print(name, path.as_posix())
        return
    if len(sys.argv) == 3 and sys.argv[1] == '--source':
        path = dict(unit_sources()).get(sys.argv[2])
        if path is None:
            sys.exit('[ERROR] no C unit named ' + sys.argv[2])
        print(path.as_posix())
        return
    us = units()
    if '--units' in sys.argv:
        for n, s, e, d, fill, align, tag, opts in us:
            print(n, '%08X' % s, '%08X' % e, *(('%08X' % d[0], '%08X' % d[1]) if d else ('-', '-')),
                  fill, align, *(['@shc', tag] if tag else []), *opts)
        return
    files = open(sys.argv[1]).read().split()
    starts = {int(f[:8], 16) for f in files}
    ranges = []                                  # (start, end, object, unit name, what)
    for n, s, e, d, _, _, _, _ in us:
        ranges.append((s, e, 'c_%s' % n, n, 'code'))
        if d:
            ranges.append((d[0], d[1], 'c_%s_data' % n, n, 'data'))
    for s, e, _, n, what in ranges:
        if s not in starts or e not in starts:
            sys.exit('[ERROR] C unit %s: %s %08X-%08X must start and end on asm file boundaries (add the '
                     'missing address to functions.txt: F for a function start, D for a data boundary)'
                     % (n, what, s, e))
    for i, a in enumerate(ranges):
        for b in ranges[i + 1:]:
            if a[0] < b[1] and b[0] < a[1]:
                sys.exit('[ERROR] C units overlap: %s %s and %s %s' % (a[3], a[4], b[3], b[4]))
    placed = set()
    for f in files:
        a = int(f[:8], 16)
        r = next((r for r in ranges if r[0] <= a < r[1]), None)
        if r is None:
            print('build\\obj\\%s.obj' % f[:-4])
        elif r[2] not in placed:
            placed.add(r[2])
            print('build\\obj\\%s.obj' % r[2])
    missing = [r[2] for r in ranges if r[2] not in placed]
    if missing:
        sys.exit('[ERROR] C unit pieces with no asm file in their range: %s' % ' '.join(missing))

if __name__ == '__main__':
    main()
