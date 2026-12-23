#!/usr/bin/env python3
"""The assemble, compile and link steps of build.sh with native Linux tools instead of wibo (opt-in).

    USE_KODACHI=1 KODACHI_DIR=/path/to/kodachi bash build.sh      what you normally run
    python3 tools/kodachi_build.py --kodachi DIR [-j N]           the step build.sh runs for it

Kodachi (https://github.com/reshaped/kodachi) builds Hitachi's SHC, asmsh and lnk as native programs. Each
release is one folder, DIR/build/<rel>/: an untagged unit uses r04 (SHC 5.1 Release 04), an `@shc 5.0r26`
unit r26, and so on (RELEASES). asmsh and lnk come from r32, or from the first other release that has them.

It runs after build.sh wrote build/units.txt, build/unit_sources.txt and build/link.sub, and does what
build.sh's own steps do, with the same flags, the same warning policy and the same tools/1-2-baseline/fill.py:

  1. assemble every asm/*.src;
  2. compile each C unit to assembly, lay it out with fill.py, assemble it;
  3. link everything and write build/out.bin. build.sh then compares that file with 1ST_READ.BIN: the
     MATCH is the same test for both backends.

Objects and stamps live in build/kodachi/, apart from the wibo build's build/obj/, so switching between the
two never mixes their output. A file is redone only when its content, a header it includes, its options or
one of the native tools changed. Work runs in parallel (-j, default: all cores).
"""
import argparse
import concurrent.futures
import hashlib
import json
import os
from pathlib import Path
import re
import shutil
import struct
import subprocess
import sys
import threading
import time

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / 'tools'))
import toolpath  # noqa: E402,F401
import buildcache  # noqa: E402
import units as U  # noqa: E402

DEFAULT_RELEASE = '5.1r04'
RELEASES = {'5.0r10': 'r10', '5.0r26': 'r26', '5.0r28': 'r28', '5.0r31': 'r31', '5.0r32': 'r32',
            '5.1r01': 'r01', '5.1r03': 'r03', '5.1r04': 'r04', '5.1r08': 'r08', '5.1r11': 'r11', '5.1r13': 'r13'}
BINUTILS_RELEASES = ('r32', 'r31', 'r03', 'r26', 'r10')     # the releases that ship asmsh and lnk
OUT = 'build/kodachi'
# build.sh: C_FLAGS, ASM_FLAGS and ASM_WARNINGS (tools/tests/test_kodachi_build.py compares them)
C_FLAGS = ('-cpu=sh4 -endian=little -fpu=single -division=cpu -round=nearest -pic=0 -macsave=0 -optimize=1 -extra=a=800 -size '
           '-string=const -section=p=P,c=C,d=D,b=B -include=include,src').split()
ASM_FLAGS = '-cpu=sh4 -endian=little'.split()
ASM_WARNINGS = {'816', '817', '874', '875'}
BAD = re.compile(r'\([EF]\)|UNDEFINED|\*\*\s*[0-9]+|INVALID COMMAND PARAMETER')
WARNING = re.compile(r'(\d*)\s*\(W\)')


class BuildError(Exception):
    pass


def release_for(tag):
    """The Kodachi release folder of an SHC tag ('5.1r13' -> 'r13'); None is the project default."""
    try:
        return RELEASES[tag or DEFAULT_RELEASE]
    except KeyError:
        raise BuildError(f'no Kodachi release for SHC {tag}') from None


def backslashed(path):
    """asmsh and lnk read a leading or inner '/' as the start of an option; they take DOS separators."""
    return str(path).replace('/', '\\')


def diagnostic(log, allowed):
    """The first line of a tool's log that is an error or an unexpected warning, or None."""
    for line in log.splitlines():
        text = line.rstrip('\r').upper()
        if text.strip() == '*** ANALYZING SOURCE PROGRAM (F) ***':
            continue
        if BAD.search(text):
            return line
        if allowed is not None and any(m.group(1) not in allowed for m in WARNING.finditer(text)):
            return line
    return None


def elf_to_bin(elf, base):
    """The loadable bytes of a little-endian ELF32 image from `base` on (what elf2bin -s <base> writes)."""
    if elf[:6] != b'\x7fELF\x01\x01':
        raise BuildError('the linker output is not a little-endian ELF32 file')
    phoff, = struct.unpack_from('<I', elf, 28)
    phentsize, phnum = struct.unpack_from('<HH', elf, 42)
    loads = []
    for i in range(phnum):
        kind, offset, vaddr, _paddr, filesz = struct.unpack_from('<5I', elf, phoff + i * phentsize)
        if kind == 1 and filesz:
            loads.append((vaddr, elf[offset:offset + filesz]))
    if not loads or min(a for a, _ in loads) != base:
        raise BuildError(f'the linked image does not start at {base:08X}')
    out = bytearray(max(a + len(d) for a, d in loads) - base)
    for a, d in loads:
        out[a - base:a - base + len(d)] = d
    return bytes(out)


class Native:
    """The Kodachi tools: paths, a content hash per release, and running one."""

    def __init__(self, directory, root):
        self.root = root
        self.build = Path(directory).expanduser().resolve() / 'build'
        self.inputs = buildcache.Inputs(root)       # each source and header is read once per run
        self.helpers = [sha((root / p).read_bytes()) for p in
                        ('tools/1-2-baseline/fill.py', 'tools/1-2-baseline/units.py', 'tools/kodachi_build.py')]
        self.hashes, self.local = {}, threading.local()
        self.binutils = next((r for r in BINUTILS_RELEASES
                              if all(self._executable(r, t) for t in ('asmsh', 'lnk'))), None)
        if self.binutils is None:
            raise BuildError(f'no native asmsh and lnk under {self.build} (one of {", ".join(BINUTILS_RELEASES)}): '
                             'build them with `make RELEASE=r32` in the Kodachi checkout')

    def _executable(self, release, name):
        return os.access(self.build / release / name, os.X_OK)

    def tool(self, release, name):
        if not self._executable(release, name):
            raise BuildError(f'no {name} at {self.build / release}: build it with `make RELEASE={release}` '
                             'in the Kodachi checkout')
        return self.build / release / name

    def identity(self, release):
        """SHA-256 over the release's programs and message files (SHC is a driver: its phases count)."""
        if release not in self.hashes:
            h = hashlib.sha256()
            for p in sorted(self.build.joinpath(release).iterdir()):
                if p.is_file() and not p.name.startswith('.'):
                    h.update(p.name.encode() + b'\0' + hashlib.sha256(p.read_bytes()).digest())
            self.hashes[release] = h.hexdigest()
        return self.hashes[release]

    def scratch(self):
        """A temporary folder of this thread's own: SHC's phases pass their files through SHC_TMP."""
        if not hasattr(self.local, 'path'):
            self.local.path = self.root / OUT / 'tmp' / str(threading.get_ident())
            self.local.path.mkdir(parents=True, exist_ok=True)
        return self.local.path

    def run(self, release, name, args, output, allowed=(), what=''):
        output = self.root / output
        output.unlink(missing_ok=True)
        env = dict(os.environ)
        if name == 'shc':
            folder = str(self.build / release)
            env.update(SHC_LIB=folder, SHC_INC=folder, SHC_TMP=str(self.scratch()))
        r = subprocess.run([str(self.tool(release, name)), *args], cwd=self.root, env=env, stdin=subprocess.DEVNULL,
                           stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        log = r.stdout.decode('latin-1')
        problem = diagnostic(log, None if allowed is None else set(allowed))
        if r.returncode or problem or not output.is_file():
            output.unlink(missing_ok=True)
            raise BuildError(f'{name} ({release}) failed on {what or output.name}, status {r.returncode}\n'
                             + '\n'.join(log.splitlines()[-25:]))
        return log


def sha(data):
    return hashlib.sha256(data).hexdigest()


def fresh(stamp, key, outputs):
    try:
        old = json.loads(stamp.read_text())
        return old['key'] == key and old['outputs'] == [sha(o.read_bytes()) for o in outputs]
    except (OSError, ValueError, KeyError, TypeError):
        return False


def write_stamp(stamp, key, outputs):
    stamp.write_text(json.dumps({'key': key, 'outputs': [sha(o.read_bytes()) for o in outputs]}) + '\n')


class Piece:
    """One asm/*.src file -> build/kodachi/obj/<name>.obj."""

    def __init__(self, name):
        self.source = Path('asm') / name
        self.obj = Path(OUT) / 'obj' / (Path(name).stem + '.obj')
        self.stamp = self.obj.with_suffix('.stamp')

    def outputs(self):
        return [self.obj]

    def key(self, native):
        return sha((sha((native.root / self.source).read_bytes()) + native.identity(native.binutils)).encode())

    def build(self, native):
        native.run(native.binutils, 'asmsh', [backslashed(self.source), '-object=' + backslashed(self.obj), *ASM_FLAGS],
                   self.obj, ASM_WARNINGS, str(self.source))


class Unit:
    """One row of build/units.txt."""

    def __init__(self, row, source):
        self.row = ' '.join(row.split())
        self.name, self.start, self.end, self.dstart, self.dend, self.fill, self.align, *opts = row.split()
        self.source = source
        self.tag, self.options = U.compiler_options(opts) if opts[:1] == ['@shc'] else (None, opts)
        self.release = release_for(self.tag)
        self.obj = Path(OUT) / 'obj' / f'c_{self.name}.obj'
        self.data_obj = Path(OUT) / 'obj' / f'c_{self.name}_data.obj' if self.dstart != '-' else None

        self.stamp = Path(OUT) / 'obj' / f'c_{self.name}.stamp'

    def flags(self):
        return U.effective_shc_flags(C_FLAGS, self.options)

    def outputs(self):
        return [self.obj] + ([self.data_obj] if self.data_obj else [])

    def key(self, native):
        """Everything the objects depend on: row, flags, source, headers, patch, compiler, assembler, helpers.
        None when the includes cannot be followed: such a unit is compiled every time."""
        directories = buildcache.include_directories(native.root, self.flags(), [])
        try:
            closure = buildcache.include_closure(native.inputs, self.source, directories)
        except buildcache.Uncacheable:
            return None
        dependencies = [(str(Path(d['path']).relative_to(native.root)), d['sha256']) for d in closure]
        path = native.root / self.source
        patch = U.unit_patch(native.inputs.read(self.source).decode(errors='replace').partition('\n')[0],
                             native.root, path)
        if patch:
            dependencies.append(('@patch', sha(Path(U.unit_patch_path(patch, native.root, path)).read_bytes())))
        return sha(json.dumps([self.row, self.flags(), dependencies, native.identity(self.release),
                               native.identity(native.binutils), native.helpers]).encode())

    def shc(self, native, options, output, allowed):
        args = [self.source, *options]
        if self.tag:        # as in build.sh: SHC 5.0 has a smaller command parameter buffer than Release08
            sub = f'{OUT}/obj/c_{self.name}.sub'
            (native.root / sub).write_text('\n'.join(args) + '\n')
            args = [f'-subcommand={sub}']
        native.run(self.release, 'shc', args, output, allowed, self.source)

    def build(self, native):
        flags = self.flags()
        allowed = None
        obj = f'{OUT}/obj/c_{self.name}'
        if '-goptimize' in flags:   # SHC drops -goptimize under -code=asm: this unit goes straight to an object
            self.shc(native, ['-code=machinecode', f'-object={obj}.obj', *flags], self.obj, allowed)
            return
        self.shc(native, ['-code=asm', f'-object={obj}.s', *flags], f'{obj}.s', allowed)
        bss = script(native.root, 'tools/1-2-baseline/units.py', '--bss', self.source)
        patch = script(native.root, 'tools/1-2-baseline/units.py', '--patch', self.source)
        data = [f'{obj}_data.s', self.dstart, self.dend, self.name] if self.data_obj else []
        script(native.root, 'tools/1-2-baseline/fill.py', f'{obj}.s', f'{obj}_f.s', self.start, self.end, *data,
               f'--fill={self.fill}', f'--pool-align={self.align}', f'--bss={bss}', f'--patch={patch}')
        for text, out in [(f'{obj}_f.s', self.obj)] + ([(f'{obj}_data.s', self.data_obj)] if data else []):
            native.run(native.binutils, 'asmsh', [backslashed(text), '-object=' + backslashed(out), *ASM_FLAGS], out,
                       ASM_WARNINGS, text)


def script(root, *args):
    r = subprocess.run([sys.executable, *args], cwd=root, capture_output=True, text=True)
    if r.returncode:
        raise BuildError((r.stdout + r.stderr).strip()[-2000:])
    return r.stdout.strip()


def update(native, items, jobs):
    """Build the items whose stamp or objects are not current; returns how many. The checks hash files under
    the interpreter lock, so they run in one thread; only the tools run in parallel."""
    stale = []
    for item in items:
        key = item.key(native)
        if key is None or not fresh(native.root / item.stamp, key, [native.root / o for o in item.outputs()]):
            stale.append((item, key))

    def build(item, key):
        stamp = native.root / item.stamp
        stamp.unlink(missing_ok=True)
        item.build(native)
        if key is not None:
            write_stamp(stamp, key, [native.root / o for o in item.outputs()])

    with concurrent.futures.ThreadPoolExecutor(jobs) as pool:
        futures = [pool.submit(build, item, key) for item, key in stale]
        try:
            for f in concurrent.futures.as_completed(futures):
                f.result()
        except BaseException:           # stop at the first failure
            for f in futures:
                f.cancel()
            raise
    return len(stale)


def main(argv=None):
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument('--kodachi', required=True, help='a Kodachi checkout with build/<release>/ built')
    ap.add_argument('-j', '--jobs', type=int, default=int(os.environ.get('DC_JOBS') or os.cpu_count() or 4))
    args = ap.parse_args(argv)
    started = time.time()
    (ROOT / 'build/out.bin').unlink(missing_ok=True)     # a failed run must not leave an older image to compare
    try:
        native = Native(args.kodachi, ROOT)
        (ROOT / OUT / 'obj').mkdir(parents=True, exist_ok=True)
        shutil.rmtree(ROOT / OUT / 'tmp', ignore_errors=True)
        sources = dict(l.split(' ', 1) for l in (ROOT / 'build/unit_sources.txt').read_text().splitlines() if l)
        rows = [l for l in (ROOT / 'build/units.txt').read_text().splitlines() if l.strip()]
        unit_list = [Unit(row, sources[row.split()[0]]) for row in rows]
        for release in sorted({u.release for u in unit_list}):
            native.tool(release, 'shc')
        pieces = [Piece(name) for name in (ROOT / 'objects.txt').read_text().split()]
        n = update(native, pieces, args.jobs)
        print(f'assembled {n} of {len(pieces)} files (native asmsh, {native.binutils})', flush=True)
        n = update(native, unit_list, args.jobs)
        print(f'compiled {n} of {len(unit_list)} C units (native shc: '
              f'{", ".join(sorted({u.release for u in unit_list}))})', flush=True)
        print('linking', flush=True)
        script_text = (ROOT / 'build/link.sub').read_text()
        folder = backslashed(OUT) + '\\'
        script_text = script_text.replace('input build\\obj\\', f'input {folder}obj\\') \
            .replace('output build\\out.elf', f'output {folder}out.elf')
        (ROOT / OUT / 'link.sub').write_text(script_text)
        native.run(native.binutils, 'lnk', [f'-subcommand={folder}link.sub'], f'{OUT}/out.elf', what='link.sub')
        base = int((ROOT / 'BASE').read_text().strip(), 16)
        (ROOT / 'build/out.bin').write_bytes(elf_to_bin((ROOT / OUT / 'out.elf').read_bytes(), base))
    except (BuildError, OSError, ValueError, KeyError) as exc:
        print(f'[ERROR] kodachi: {exc}', file=sys.stderr)
        return 1
    finally:
        shutil.rmtree(ROOT / OUT / 'tmp', ignore_errors=True)
    print(f'native build steps: {time.time() - started:.1f} s with {args.jobs} jobs')
    return 0


if __name__ == '__main__':
    sys.exit(main())
