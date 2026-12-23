#!/usr/bin/env python3
"""Content stamps for build.sh's matching C units (never a byte-match gate).

plan prints only rows requiring compilation; record runs after the C stage succeeds.
No existing object is adopted without a stamp binding its inputs AND output bytes.
A unit's source is found by its name anywhere under src/ (tools/srcpaths.py); headers are
followed through the -include folders (include/, src/) and the including file's own folder.
Literal includes are followed in all conditional branches, conservatively. Macro
includes and unsupported dependency-changing options disable reuse for that unit.
The linker and original-image comparison still run on every build.
"""
import argparse
import hashlib
import json
import os
from pathlib import Path
import re
import shlex
import sys

# Loaded lazily so standalone untagged cache consumers need no SDK parser.
sys.path.insert(0, str(Path(__file__).resolve().parent/'1-2-baseline'))
sys.path.insert(0, str(Path(__file__).resolve().parent))
import srcpaths  # noqa: E402

SCHEMA = 1
IMPLEMENTATION = Path(__file__).resolve()

def digest(data):
    return hashlib.sha256(data).hexdigest()


def encoded(value):
    return json.dumps(value, sort_keys=True, separators=(',', ':')).encode()


def atomic_json(path, value):
    path = Path(path)
    path.parent.mkdir(parents=True, exist_ok=True)
    tmp = path.with_name(path.name + '.tmp')
    try:
        tmp.write_bytes(encoded(value) + b'\n')
        os.replace(tmp, path)
    finally:
        tmp.unlink(missing_ok=True)


class Uncacheable(ValueError):
    pass


class Inputs:
    """One invocation's memoization only; disk mtimes never authorize reuse."""
    def __init__(self, root):
        self.root = Path(root).resolve()
        self.files = {}

    def path(self, path):
        return (self.root / path).resolve()

    def read(self, path):
        path = self.path(path)
        if path not in self.files:
            self.files[path] = path.read_bytes()
        return self.files[path]

    def identity(self, path):
        path = self.path(path)
        data = self.read(path)
        return dict(path=str(path), size=len(data), sha256=digest(data))


def include_directories(root, flags, fallback):
    directories = []
    for option in flags:
        if option.lower().startswith('-include='):
            # SHC's -include is a comma-separated directory search list.
            for entry in option.split('=', 1)[1].split(','):
                if not entry or '\\' in entry or ':' in entry:
                    raise Uncacheable('unsupported include path: ' + option)
                directories.append((root / entry).resolve())
        elif option.lower().startswith(('-preinclude', '-subcommand', '-include')) or option.startswith('@'):
            raise Uncacheable('unsupported dependency option: ' + option)
    # Quoted includes search the including file first. SHC_INC is the SDK
    # directory set by build.sh; keep the working directory as a conservative
    # search candidate too. Every resolution is repeated on the next plan.
    return [*directories, root, *[Path(p).resolve() for p in fallback]]


def include_closure(inputs, source, directories):
    visited = set()
    def visit(path):
        path = inputs.path(path)
        if path in visited:
            return
        visited.add(path)
        # Join preprocessor continuations before stripping comments, preserving
        # literals: a path may itself contain // or /* characters.
        text = inputs.read(path).decode('latin1').replace('\\\r\n', '').replace('\\\n', '')
        text = re.sub(r'"(?:\\.|[^"\\])*"|\'(?:\\.|[^\'\\])*\'|/\*.*?\*/|//[^\n]*',
                      lambda m: ('\n' * m[0].count('\n') + ' ') if m[0].startswith(('/*', '//')) else m[0],
                      text, flags=re.S)
        # Digraph/trigraph directives are valid C but outside this parser.
        if re.search(r'(?m)^\s*(?:%:|\?\?=)', text) or '??/' in text:
            raise Uncacheable('noncanonical preprocessor directive: ' + str(path))
        for match in re.finditer(r'(?m)^\s*#\s*include\b([^\n]*)', text):
            operand = match[1].strip()
            literal = re.fullmatch(r'"([^"\\]+)"|<([^>]+)>', operand)
            if not literal:
                raise Uncacheable('nonliteral include in ' + str(path))
            name = literal[1] or literal[2]
            search = ([path.parent] if literal[1] else []) + directories
            header = next((d / name for d in search if (d / name).is_file()), None)
            if header is None:
                # Could be in a disabled conditional branch. Let SHC decide;
                # without full preprocessing it is unsafe to cache this unit.
                raise Uncacheable('unresolved include ' + name + ' in ' + str(path))
            visit(header)
    visit(source)
    return [inputs.identity(p) for p in sorted(visited)]


class Cache:
    def __init__(self, root, config):
        self.root = Path(root).resolve()
        self.config = config
        self.inputs = Inputs(root)
        self.shared = dict(schema=SCHEMA, config=config,
                           implementation=self.inputs.identity(IMPLEMENTATION),
                           helpers=[self.inputs.identity('tools/1-2-baseline/' + n)
                                    for n in ('fill.py', 'units.py')])
        # SHC is a driver: hash its preprocessors/code generators too, not just
        # SHC.EXE. Also bind the assembler used for the filled code/data pieces.
        toolpaths = {Path(config['compiler']).resolve(), Path(config['assembler']).resolve()}
        toolpaths.update(p.resolve() for p in Path(config['compiler']).parent.iterdir() if p.is_file())
        self.shared['toolchain'] = [self.inputs.identity(p) for p in sorted(toolpaths)]
        self.sdk_compilers = {}
        self.sources = None

    def source(self, name):
        """The unit's source, root-relative; src/<name>.c when no file has that stem."""
        if self.sources is None:
            self.sources = {stem: path.relative_to(self.root).as_posix()
                            for stem, path in srcpaths.index(self.root).items()}
        return self.sources.get(name, 'src/' + name + '.c')

    def snapshot(self, row):
        fields = row.split()
        if len(fields) < 7 or not re.fullmatch(r'[A-Za-z0-9_]+', fields[0]):
            raise ValueError('invalid units row: ' + row)
        name, start, end, ds, de, fill, align, *options = fields
        for value in (start, end, *([] if ds == '-' else [ds, de])):
            int(value, 16)
        outputs = ['build/obj/c_' + name + '.obj']
        if ds != '-':
            outputs.append('build/obj/c_' + name + '_data.obj')
        source = self.source(name)
        # Match the shell's whitespace splitting of @unit options, not shell
        # quote interpretation (build.sh deliberately does not eval metadata).
        shared, fallback = self.shared, self.config['include_dirs']
        tag = None
        if options[:1] == ['@shc']:
            from units import compiler_options, compiler_path, require_sdk, verified_compiler
            tag, options = compiler_options(options)
            require_sdk(self.root, tag, int(start, 16), int(end, 16),
                        [int(ds, 16), int(de, 16)] if ds != '-' else None)
            if tag not in self.sdk_compilers:
                compiler = verified_compiler(tag)
                folder = compiler_path(tag).parent
                components = [self.inputs.identity(p) for p in sorted(folder.iterdir()) if p.is_file()]
                self.sdk_compilers[tag] = compiler, folder, components
            compiler, folder, components = self.sdk_compilers[tag]
            shared = dict(shared, sdk_compiler=compiler, sdk_components=components)
            fallback = [folder]
        flags = self.config['flags'] + options
        reason = None
        try:
            dirs = include_directories(self.root, flags, fallback)
            dependencies = include_closure(self.inputs, source, dirs)
        except Uncacheable as exc:
            dependencies = [self.inputs.identity(source)]
            reason = str(exc)
        from units import unit_patch, unit_patch_path
        first_line = (self.root / source).read_text(errors='replace').partition('\n')[0]
        patch_name = unit_patch(first_line, self.root, self.root / source)
        if patch_name:
            dependencies.append(self.inputs.identity(unit_patch_path(patch_name, self.root, self.root / source)))
        key = digest(encoded(dict(shared=shared, row=row, dependencies=dependencies)))
        return dict(name=name, row=row, key=key, dependencies=dependencies,
                    outputs=outputs, uncacheable=reason)

    def stamp_path(self, unit):
        return self.root / ('build/obj/c_' + unit['name'] + '.stamp.json')

    def outputs(self, unit):
        # Use fresh reads: output integrity is independent of the input memo.
        return [dict(path=p, size=(self.root/p).stat().st_size,
                     sha256=digest((self.root/p).read_bytes())) for p in unit['outputs']]

    def reusable(self, unit):
        if unit['uncacheable']:
            return False
        try:
            stamp = json.loads(self.stamp_path(unit).read_text())
            return (stamp['schema'] == SCHEMA and stamp['key'] == unit['key']
                    and stamp['outputs'] == self.outputs(unit))
        except (OSError, ValueError, KeyError, TypeError):
            return False


def rows(path):
    return [' '.join(line.split()) for line in Path(path).read_text().splitlines() if line.strip()]


def plan(root, units_path, plan_path, config):
    cache = Cache(root, config)
    pending, hits = [], []
    for row in rows(units_path):
        unit = cache.snapshot(row)
        if cache.reusable(unit):
            hits.append(unit['name'])
        else:
            pending.append(unit)
    atomic_json(plan_path, dict(schema=SCHEMA, root=str(cache.root), config=config,
                               units_path=str(Path(units_path).resolve()), pending=pending, hits=hits))
    return pending, hits


def record(plan_path):
    data = json.loads(Path(plan_path).read_text())
    if data['schema'] != SCHEMA:
        raise ValueError('unsupported build plan')
    cache = Cache(data['root'], data['config'])
    current_rows = set(rows(data['units_path']))
    ready = []
    for old in data['pending']:
        if old['row'] not in current_rows or cache.snapshot(old['row']) != old:
            raise ValueError('inputs changed during compilation: ' + old['name'] + '; retry build')
        ready.append((old, cache.outputs(old)))
    # Validate everything before publishing any stamps. A failed compile never
    # reaches record; a stale earlier stamp cannot validate changed output bytes.
    for unit, outputs in ready:
        atomic_json(cache.stamp_path(unit), dict(schema=SCHEMA, key=unit['key'], outputs=outputs))


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    sub = parser.add_subparsers(dest='command', required=True)
    p = sub.add_parser('plan')
    p.add_argument('--units', required=True, type=Path)
    p.add_argument('--plan', required=True, type=Path)
    p.add_argument('--compiler', required=True)
    p.add_argument('--assembler', required=True)
    p.add_argument('--flags', required=True)
    p.add_argument('--asm-flags', required=True)
    p.add_argument('--include-dir', action='append', default=[])
    p = sub.add_parser('record')
    p.add_argument('--plan', required=True, type=Path)
    args = parser.parse_args()
    try:
        if args.command == 'record':
            record(args.plan)
        else:
            config = dict(compiler=str(Path(args.compiler).resolve()), assembler=str(Path(args.assembler).resolve()),
                          flags=shlex.split(args.flags), asm_flags=shlex.split(args.asm_flags),
                          include_dirs=[str(Path(p).resolve()) for p in args.include_dir])
            pending, hits = plan(Path.cwd(), args.units, args.plan, config)
            for unit in pending:
                print(unit['row'])
                if unit['uncacheable']:
                    print('[buildcache] ' + unit['name'] + ': ' + unit['uncacheable'], file=sys.stderr)
            print('[buildcache] %d C units reused, %d to compile' % (len(hits), len(pending)), file=sys.stderr)
    except (OSError, ValueError, KeyError) as exc:
        parser.exit(1, '[buildcache] ' + str(exc) + '\n')


if __name__ == '__main__':
    main()
