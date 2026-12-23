"""The modern Dreamcast build: sh-elf-gcc 16.2.0 + binutils 2.47 + SH4ZAM (make -f dc/Makefile, docs/dc-gcc-port.md).

  translator   tools/dc_asm2gas.py turns asmsh syntax into GAS line by line (literals, directives, comments);
  pieces       every retained asm/data piece, translated and assembled with sh-elf-as at its retail address, is
               byte-identical to 1ST_READ.BIN (needs 1ST_READ.BIN and the toolchain);
  prepare      tools/dc_gcc_prepare.py's rewrites: `%` (SHC's x % 0 == 0), polling loops, va_start, inline_asm -> GAS functions
               (chained pieces fused, register audit), conflicting declarations; each keeps the line count;
  semantics    what SHC does by itself: right-to-left arguments, hardware accesses that all happen, calls that
               return, the values it leaves in variables the C never sets; every source correction still applies;
  plain C      src/ and include/ have no line for gcc or the port: what gcc needs is only in the scratch copy;
  link         the check for waits that gcc turned into endless loops;
  inline_asm   the GAS translation of every #pragma inline_asm body without a literal pool assembles to exactly
               the bytes SHC expanded at its call site in 1ST_READ.BIN;
  headers      dc/dc_machine.h and dc/dc_sh4zam_glue.c (+ SH4ZAM) compile; the intrinsics emit the SH-4
               instructions SHC emits; dc/dc_runtime.c forwards division to SHC's _divls/_divlu;
  image        build/dc/1ST_READ.BIN (when built): retail size, retail boot stub, every fixed piece identical
               but for its relocated pointers, which hold the gcc functions' addresses.
Skips (never fails) what needs the toolchain, 1ST_READ.BIN or a built image when they are missing.
"""
import json
import os
import re
from pathlib import Path
import shutil
import struct
import subprocess
import sys
import tempfile
import unittest

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import dc_asm2gas as A  # noqa: E402
import dc_check  # noqa: E402
import dc_gcc_link as K  # noqa: E402
import dc_gcc_prepare as P  # noqa: E402

SH_ELF = Path(A.SH_ELF)
SH4ZAM = Path(os.environ.get('SH4ZAM') or next(
    (p for p in (os.path.expanduser('~/dc-tools/sh4zam'),) if os.path.isdir(p)), str(ROOT / 'tools' / 'sh4zam')))
GCC = SH_ELF / 'bin' / 'sh-elf-gcc'
HAVE_TC = GCC.is_file()
HAVE_ROM = (ROOT / 'orig/1ST_READ.BIN').is_file() and (ROOT / 'objects.txt').is_file()
GAME_CFLAGS = P.DEFAULT_CFLAGS.split()


def tool(name):
    return str(SH_ELF / 'bin' / ('sh-elf-' + name))


def gcc_c(source, extra=(), fpu='-m4-single-only', name='t.c'):
    """Compile C text with the game flags; return (object path, temp dir)."""
    td = tempfile.mkdtemp()
    src = Path(td) / name
    src.write_text(source)
    obj = Path(td) / 't.o'
    subprocess.run([str(GCC), fpu, *GAME_CFLAGS, *extra, '-c', str(src), '-o', str(obj)], cwd=ROOT, check=True,
                   capture_output=True, text=True)
    return obj, td


def disasm(obj):
    return subprocess.run([tool('objdump'), '-d', str(obj)], capture_output=True, text=True, check=True).stdout


class Translator(unittest.TestCase):
    def t(self, line, sec=None):
        return A.translate_line(line, sec)

    def test_literals(self):
        self.assertEqual(A.convert_numbers("H'1F+D'10-B'101+O'17"), '0x1F+10-0b101+017')
        self.assertEqual(A.convert_numbers('"H\'1F"'), '"H\'1F"')       # not inside strings

    def test_data_directives(self):
        self.assertEqual(self.t("          .DATA.W     H'2FE6"), '\t.short 0x2FE6')
        self.assertEqual(self.t("  .DATA.L _foo+H'10"), '\t.long _foo+0x10')
        self.assertEqual(self.t("  .DATA.B H'00,H'FF"), '\t.byte 0x00,0xFF')
        self.assertEqual(self.t('  .SDATA "AB""C"'), '\t.byte 65, 66, 34, 67')
        self.assertEqual(self.t("  .RES.L 3"), '\t.skip 4*(3)')
        self.assertEqual(self.t("  .RES.B H'10"), '\t.skip 0x10')
        self.assertEqual(self.t("  .ALIGN 4"), '\t.balign 4')

    def test_symbols_and_sections(self):
        self.assertEqual(self.t('          .EXPORT     _gdrom_read'), '\t.global _gdrom_read')
        self.assertEqual(self.t('  .IMPORT _a'), '\t.global _a')
        self.assertEqual(self.t('_gdrom_read:'), '_gdrom_read:')
        self.assertEqual(self.t("FOO: .EQU H'20"), '\t.set FOO, 0x20')
        self.assertIn('.section .asmsh.P,"ax",@progbits', self.t('  .SECTION P, CODE, ALIGN=4'))
        self.assertEqual(self.t('  .SECTION P, CODE, ALIGN=2', '.dcfix.0c010080:code'),
                         '\t.section .dcfix.0c010080,"ax",@progbits\n\t.balign 2')
        self.assertTrue(self.t('  .SECTION P, CODE, ALIGN=2', '.dcfix.0c2fe504:data').startswith(
            '\t.section .dcfix.0c2fe504,"aw",@progbits'))
        self.assertEqual(self.t('  .END'), '')
        self.assertEqual(self.t('  .CPU SH4'), '')

    def test_instructions_and_comments(self):
        self.assertEqual(self.t('  MOV.L R14,@-R15 ; save'), '\tMOV.L R14,@-R15\t/* save */')
        self.assertEqual(self.t("  MOV #H'7F,R0"), '\tMOV #0x7F,R0')
        self.assertEqual(self.t('  FMOV.S FR7,FR0'), '\tFMOV FR7,FR0')        # GAS has no register FMOV.S
        self.assertEqual(self.t('  FMOV.S @R4+,FR4'), '\tFMOV.S @R4+,FR4')
        self.assertEqual(self.t('; 0c0100a2-0c010220 x'), '/* 0c0100a2-0c010220 x */')

    def test_rejects_unknown_directive(self):
        with self.assertRaises(ValueError):
            self.t('  .MACRO X')

    @unittest.skipUnless(HAVE_TC, 'sh-elf toolchain not installed')
    def test_translated_instructions_assemble_like_asmsh(self):
        # opcodes fixed by the SH-4 manual
        src = '\n'.join(A.translate_line(l) for l in (
            "  .SECTION P, CODE, ALIGN=2", "  MOV.L R14,@-R15", "  STS.L PR,@-R15", "  FMOV.S FR7,FR0",
            "  FTRV XMTRX,FV4", "  MOV #H'7F,R0", "  RTS", "  NOP"))
        with tempfile.TemporaryDirectory() as td:
            Path(td, 'a.s').write_text(src + '\n')
            subprocess.run([tool('as'), '-little', '-o', f'{td}/a.o', f'{td}/a.s'], check=True)
            subprocess.run([tool('objcopy'), '-O', 'binary', '-j', '.asmsh.P', f'{td}/a.o', f'{td}/a.bin'], check=True)
            data = Path(td, 'a.bin').read_bytes()
            words = struct.unpack(f'<{len(data) // 2}H', data)
        self.assertEqual(words[0], 0x2FE6)      # mov.l r14,@-r15
        self.assertEqual(words[1], 0x4F22)      # sts.l pr,@-r15
        self.assertEqual(words[2], 0xF07C)      # fmov fr7,fr0
        self.assertEqual(words[3], 0xF5FD)      # ftrv xmtrx,fv4
        self.assertEqual(words[4], 0xE07F)      # mov #127,r0
        self.assertEqual(words[5:7], (0x000B, 0x0009))


@unittest.skipUnless(HAVE_ROM, 'needs 1ST_READ.BIN and objects.txt (make split)')
class Layout(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.L = A.Layout(ROOT)

    def test_fixed_pieces_are_exactly_the_non_c_link_order(self):
        L = self.L
        asm = [f for f in L.piece_order if L.kinds[f] == 'asm']
        self.assertEqual(sum(1 for f in asm if L.pieces[f][0] in L.funcs), 154)   # retained functions
        for f in asm:
            self.assertIsNone(L.c_owner(L.pieces[f][0]), f)
        # no overlap, and fixed + holes cover the image exactly
        spans = sorted([L.pieces[f] for f in L.piece_order] + [(a, b) for a, b, _ in L.holes])
        self.assertEqual(spans[0][0], L.base)
        for (a, b), (c, d) in zip(spans, spans[1:]):
            self.assertEqual(b, c, f'{b:08x} vs {c:08x}')
        self.assertEqual(spans[-1][1], L.end)

    def test_pointer_relocations_target_c_function_entries(self):
        L = self.L
        self.assertGreater(L.pointer_stats['to_c_function'], 500)
        for f, rel in L.relocs.items():
            for a, (sym, top) in rel.items():
                v = L.word(a)
                c = L.canon(v)
                self.assertEqual('_' + L.funcs[c], sym)
                self.assertEqual((v - c) & 0xFFFFFFFF, top)
                self.assertIn(top, (0, 0x80000000, 0x20000000))      # the P1, P0 and P2 views of the RAM

    def test_entry_stubs_are_the_functions_called_by_bsr(self):
        self.assertEqual(sorted(self.L.stubs), sorted(dc_check.BSR_TARGETS))

    def test_symbols_inside_c_ranges(self):
        L = self.L
        for name, function in L.aliases.items():                     # symbols.txt also names the C functions
            self.assertEqual(L.funcs[L.symbols[name]], function)
        self.assertEqual([p[0] for p in L.rom_pins], [0x8C245F40, 0x8C137778, 0x8C1378FC])

    @unittest.skipUnless(HAVE_TC, 'sh-elf toolchain not installed')
    def test_every_piece_assembles_byte_identical_to_retail(self):
        with tempfile.TemporaryDirectory() as td:
            A.write_pieces(self.L, td)
            bad = A.check(self.L, td, os.cpu_count() or 4)
        self.assertEqual(bad, [])


class PrepareRewrites(unittest.TestCase):
    def test_modulo(self):
        cases = {
            'x = rand() % n;': 'x = rand() % ((n) ?: 1);',
            'x = a % 8;': 'x = a % 8;',
            'x = a % (unsigned short)*p++ + 1;': 'x = a % (((unsigned short)*p++) ?: 1) + 1;',
            'x = a % b->c[i] * 2;': 'x = a % ((b->c[i]) ?: 1) * 2;',
            'i %= count - 1, j++;': 'i %= ((count - 1) ?: 1), j++;',
            'x = a % (n);': 'x = a % (((n)) ?: 1);',
            'x = a % f(y, z);': 'x = a % ((f(y, z)) ?: 1);',
            'x = a % 0;': 'x = a % ((0) ?: 1);',
        }
        for src, want in cases.items():
            self.assertEqual(P.rewrite_modulo(src)[0], want, src)
        text = 'printf("%d %%", a % b);\n#define M(x) ((x) % n)\n'
        self.assertEqual(P.rewrite_modulo(text)[0], 'printf("%d %%", a % ((b) ?: 1));\n#define M(x) ((x) % n)\n')

    def test_polling_loops(self):
        G = {'vbl', 'flag', 'table'}
        V = lambda g: f'(*(volatile __typeof__({g}) *)&({g}))'   # noqa: E731
        cases = {
            # the GD-ROM loader's vblank wait: only a call on a rare path, so gcc kept vbl in a register
            'while (tick == vbl) { n++; if (n > 9) set_imask(0); }':
                f'while (tick == {V("vbl")}) {{ n++; if (n > 9) set_imask(0); }}',
            'do { x++; } while (!flag);': f'do {{ x++; }} while (!{V("flag")});',
            'for (;;) { if (flag & 2) break; x++; }': f'for (;;) {{ if ({V("flag")} & 2) break; x++; }}',
            'for (i = 0; i < table[0]; i++) s += i;': 'for (i = 0; i < table[0]; i++) s += i;',   # i changes
            'while (vbl) { vbl = step(vbl); }': 'while (vbl) { vbl = step(vbl); }',              # body writes vbl
            'while (p->n == flag) p = p->next;': 'while (p->n == flag) p = p->next;',            # p changes
            'while (local == 3) { }': 'while (local == 3) { }',                                  # no fixed global
        }
        for src, want in cases.items():
            self.assertEqual(P.rewrite_polls(src, G)[0], want, src)

    def test_va_start(self):
        src = ('typedef char *va_list;\n#define va_start(ap,param) (void)((ap)=(int)\\\n'
               '((char *) &(param)+sizeof(param))%4u?\\\n(char *) &(param)+sizeof(param):0)\nint x;\n'
               'void f(const char *format, ...)\n{\n    va_list args;\n'
               '    ((void)((args) = ((int)(((char *)&(format)) + (sizeof(format))) % 4U ? '
               '((char *)&(format)) + (sizeof(format)) + (4U - ((sizeof(format)) % 4U)) : '
               '((char *)&(format)) + (sizeof(format)))));\n}\n')
        out, fixes = P.rewrite_va_start(src)
        self.assertEqual(out.count('\n'), src.count('\n'))
        self.assertIn('#define va_start(ap, last) __dc_va_start(ap, last)\n\n\nint x;', out)
        self.assertIn('    __dc_va_start(args, format);\n', out)
        self.assertEqual(sorted(f['kind'] for f in fixes), ['va_start expanded', 'va_start macro'])

    def test_inline_asm_function(self):
        src = ('/* @unit x */\n#ifndef TARGET_PC\n#pragma inline_asm(load_bank)\n'
               'static void load_bank(const float (*m)[4])\n{\n    .IMPORT _matrix_stacks\n    TST R4,R4\n'
               '    BF L1\n    MOV.L L2,R4\nL1:  BRA L3\n    NOP\nL2:  .DATA.L _matrix_stacks\nL3:\n'
               "    FMOV.S FR7,FR0\n    .DATA.W H'F3FD\n}\n#else\nstatic void load_bank(const float (*m)[4]) {}\n"
               '#endif\nvoid g(void) { load_bank(0); }\n')
        out, recs, problems = P.rewrite_inline_asm('u', src)
        self.assertEqual(out.count('\n'), src.count('\n'))
        self.assertEqual(problems, [])
        self.assertEqual(recs[0]['symbol'], 'dcasm_u_load_bank')
        self.assertIn('extern void load_bank(const float (*m)[4]) __asm__("dcasm_u_load_bank");', out)
        for frag in ('BF .Ldcasm_u_load_bank_L1', '.balign 4\\n"".Ldcasm_u_load_bank_L2:', '.long _matrix_stacks',
                     'FMOV FR7,FR0', '.short 0xF3FD', 'rts\\n""\tnop', '.section .text.dcasm.u.load_bank'):
            self.assertIn(frag, out.replace('\n', ''))

    def test_inline_asm_chain(self):
        src = ('#pragma inline_asm(begin)\nstatic void begin(const float *m)\n{\n    FRCHG\n    FMOV.S @R4+,FR0\n}\n'
               '#pragma inline_asm(finish)\nstatic void finish(void)\n{\n    FMOV.S @R4+,FR1\n    FRCHG\n}\n'
               'void f(const float *m) { begin(m); finish(); }\n')
        out, recs, _ = P.rewrite_inline_asm('u', src)
        self.assertEqual([r['chain'] for r in recs], [['begin', 'finish'], ['begin', 'finish']])
        head = out[:out.index('dcasm_u_finish')]
        self.assertIn('FMOV.S @R4+,FR0', head)
        self.assertIn('FMOV.S @R4+,FR1', head)                      # fused into the first piece
        with self.assertRaises(ValueError):                          # not back to back: refused
            P.rewrite_inline_asm('u', src.replace('begin(m); finish();', 'begin(m); g(); finish();'))

    def test_audit_flags_callee_saved_writes(self):
        stmts = [('insn', 'MOV R4,R8'), ('insn', 'FMOV.S @R4+,FR12'), ('insn', 'FMOV.S FR13,@-R15')]
        reasons = [r for _s, r in P.audit_body(stmts)]
        self.assertIn('writes R8', reasons)
        self.assertTrue(any('FR12' in r for r in reasons))
        self.assertTrue(any('R15 not restored' in r for r in reasons))
        ok = [('insn', 'FMOV.S FR12,@-R15'), ('insn', 'FRCHG'), ('insn', 'FMOV.S @R4+,FR12'), ('insn', 'FRCHG'),
              ('insn', 'FMOV.S @R15+,FR12')]
        self.assertEqual(P.audit_body(ok), [])

    def test_old_style_declaration_gets_the_prototype(self):
        src = 'int f();\nint g(void) { return f(1, 2); }\nint f(unsigned char a, short b)\n{ return a + b; }\n'
        out = P.prototype_old_style(src, 'f', 1, 3)
        self.assertEqual(out.splitlines()[0], 'int f(unsigned char a, short b);')
        self.assertEqual(out.count('\n'), src.count('\n'))


class Semantics(unittest.TestCase):
    def test_argument_order(self):
        order = lambda s: P.rewrite_argument_order(s, depth=0)    # noqa: E731
        plain = 'void f(int a) { g(a, 1); h(a, b); }\n'
        self.assertEqual(order(plain), (plain, 0))                 # nothing depends on the order
        out, n = order('void f(int *p) { g(*p++, *p++); }\n')
        self.assertEqual(n, 1)
        self.assertLess(out.index('__dc1_2 ='), out.index('__dc1_1 ='))     # the right argument first
        self.assertIn('g(__dc1_1, __dc1_2);', out)
        self.assertEqual(order(out)[1], 0)                         # settled

    def test_products(self):
        U = lambda x: f'__dc_unfused({x})'   # noqa: E731
        cases = {
            'x = a * b + c;': None,
            'x = c + a * b - d;': None,
            'x = a * b - 1.5f;': None,                       # a sum with -1.5f
            'x = a * b - c;': f'x = {U("a * b")} - c;',
            'x = c - a * b;': f'x = c - {U("a * b")};',
            'x = c - (a * b);': f'x = c - {U("(a * b)")};',
            'x = c + -(a * b);': f'x = c + {U("-(a * b)")};',
            'x = c + a * -0.7f;': f'x = c + {U("a * -0.7f")};',
            'x = c - a * -0.7f;': None,                      # a sum again
            'x = a * b - c * d;': f'x = {U("a * b")} - {U("c * d")};',
            'x = c - a * 2.0f;': None,                       # exact either way
            'x = c - a / b;': None,
            'v->y -= p->s * t;': f'v->y -= {U("p->s * t")};',
            'v->y -= a * b + c;': None,
            'v->y += a * b;': None,
            '*p += f(a) * g(b, c) * d;':
                '({ __auto_type __dcf1 = (f(a) * g(b, c)); __auto_type __dcg1 = (d); *p += __dcf1 * __dcg1; });',
        }
        for src, want in cases.items():
            src, want = ('void h(void) { %s }' % s for s in (src, want or src))
            self.assertEqual(P.rewrite_products(src)[0], want, src)

    @unittest.skipUnless(HAVE_TC, 'no sh-elf-gcc')
    def test_products_use_shc_s_operations(self):
        """The rounding steps SHC 5.0r32 emits for each expression (compiled with it once and written down here)."""
        shc = {
            'a * b + c': 'fmac', 'a * b + c * d': 'fmac fmul', 'a * b - c': 'fmul fsub', 'c - a * b': 'fmul fsub',
            'a * b - c * d': 'fmul fmul fsub', 'a * b * c + d': 'fmac fmul', 'a * 0.7f - 3.3f': 'fmac',
            '3.3f - a * 0.7f': 'fmul fsub', 'a / b * c + d': 'fdiv fmac', 'a * b / c + d': 'fadd fdiv fmul',
            'a + (b + c * d)': 'fadd fmac', 'a * b + c * d + a * d': 'fmac fmac fmul', 'a - b * c + d': 'fadd fmul fsub',
            '(a - b) * (a - b) + (c - d) * (c - d)': 'fmac fmul fsub fsub', '(float)(a * b) + c': 'fmac',
        }
        text = ''.join(f'float f{n}(float a, float b, float c, float d) {{ return {e}; }}\n' for n, e in enumerate(shc))
        text += 'float s(int); void g(float *p, float a) { *p += s(1) * a; }\n'
        obj, td = gcc_c(P.rewrite_products(text)[0], ['-fno-ipa-icf'])     # else two equal functions become one
        self.addCleanup(shutil.rmtree, td)
        asm = disasm(obj)
        got = {}
        for part in asm.split('\n\n'):
            m = re.search(r'<_(\w+)>:', part)
            if m:
                got[m[1]] = ' '.join(sorted(re.findall(r'\t(fmac|fmul|fadd|fsub|fdiv)\b', part)))
        self.assertEqual({e: got[f'f{n}'] for n, e in enumerate(shc)}, shc)
        self.assertEqual(got['g'], 'fmac')

    @unittest.skipUnless(HAVE_TC, 'no sh-elf-gcc')
    def test_sums(self):
        """SHC's order of the terms: each order rounds differently."""
        def ask(text):
            with tempfile.TemporaryDirectory() as td:
                (Path(td) / 't.c').write_text(text)
                return subprocess.run([str(GCC), '-m4-single-only', *GAME_CFLAGS, '-fsyntax-only', f'{td}/t.c'], cwd=ROOT,
                                      capture_output=True, text=True).stderr
        for src, want in {
            'x = a - b + c * d;': 'x = c * d + a - b;',
            'x = a + b;': None,
            'x = i * 4 * 0.1f;': None,                       # an integer product first
            'n = i + 3 + j * k;': None,                      # integers: any order is the same
        }.items():
            src, want = (f'float x, a, b, c, d; int n, i, j, k;\nvoid f(void) {{ {t} }}\n' for t in (src, want or src))
            out, n = P.rewrite_sums(src, ask)
            self.assertEqual((out, n), (want, int(src != want)))
            self.assertEqual(P.rewrite_sums(out, ask), (out, 0))     # settled

    # Calls with fewer arguments than the function takes where the missing one is harmless: the caller's own parameter is
    # still in its register, or the callee never reads it.
    SHORT_CALLS = {
        '_in_atan2s', '_in_ldexps', '_in_pows', 'buAnalyzeBackupFileImage', 'kmAdjustDisplayCenter',
        'kmSetCheapShadowMode', 'kmySetCullingValue', 'menu_window_close', 'menu_window_get', 'save_has_extra_costume',
        'hud_draw_info_text', 'opening_ivy_camera_step', 'vmsfs_c_setcompletecallback', 'vmsfs_c_setprogresscallback',
        'vmsfs_c_setcallbackparam',
        'camera_apply_smoothed',                             # DC_LEAVE in dc/dc_machine.h
    }

    def test_short_calls_are_fixed_or_known(self):
        """SHC compiles a call that leaves an argument out; what the callee then gets is an accident of its registers."""
        names, trees, takes = P.function_names(), {}, {}
        for _name, rel, _opts in P.load_units():
            text = P.apply_fixups((ROOT / rel).read_text(encoding='latin-1'), names)[0]
            calls, depth, toks, own = [], 0, P.prep.scan(text)[0], {}
            for i, t in enumerate(toks[:-1]):
                depth += {'{': 1, '}': -1}.get(t.text, 0)
                if toks[i + 1].text != '(' or not re.match(r'[A-Za-z_]\w*$', t.text):
                    continue
                level, commas, k = 0, 0, i + 1
                while k < len(toks):
                    level += (toks[k].text in '([{') - (toks[k].text in ')]}')
                    if not level:
                        break
                    commas += level == 1 and toks[k].text == ','
                    k += 1
                inside = [x.text for x in toks[i + 2:k]]
                count = 0 if inside in ([], ['void']) else commas + 1
                if depth == 0 and k + 1 < len(toks) and toks[k + 1].text == '{' and '...' not in inside:
                    static = re.search(r'\bstatic\b[^\n]*$', text[:t.start])
                    (own if static else takes)[t.text] = count
                elif depth and (toks[i - 1].text in ('return', 'else') or not re.match(r'\w', toks[i - 1].text)):
                    calls.append((t.text, count))
            trees[rel] = calls, own
        short = {n for calls, own in trees.values() for n, count in calls if count < own.get(n, takes.get(n, 0))}
        self.assertEqual(short, self.SHORT_CALLS)

    def test_hardware_accesses(self):
        for src, want in {
            'void f(void) { while (*(int *)0xa080005c == 0) ; }':
                'void f(void) { while (*(volatile int *)0xa080005c == 0) ; }',
            '#define REG(a) (*(unsigned int *)(a))\nvoid f(void) { while (REG(0xa080005c) == 0) ; }':
                '#define REG(a) (*(volatile unsigned int *)(a))\nvoid f(void) { while (REG(0xa080005c) == 0) ; }',
            'void f(void) { int *p = (int *)0xff000038; *p = 1; }':
                'void f(void) { volatile int *p = (volatile int *)0xff000038; *p = 1; }',
            'int f(void) { return *(int *)0x8c010000; }': 'int f(void) { return *(int *)0x8c010000; }',     # plain RAM
            'int f(void) { return *(volatile int *)0xff000038; }':
                'int f(void) { return *(volatile int *)0xff000038; }',
        }.items():
            self.assertEqual(P.rewrite_hardware(src)[0], want, src)

    def test_volatile_function_returns(self):
        src = 'typedef void Fn(int);\nextern volatile Fn draw;\nextern volatile int flag;\n'
        out, n = P.rewrite_function_qualifiers(src)
        self.assertEqual((out, n), ('typedef void Fn(int);\nextern Fn draw;\nextern volatile int flag;\n', 1))

    def test_fixups(self):
        names = {0x10: 'f'}
        done = P.apply_fixups('int f(void)\n{\n    int v;\n    g();\n}\n', names,
                              {0x10: [('int v;', 'int v = 3;', ''), (P.END, 'return v; }', '')]})
        self.assertEqual(done, ('int f(void)\n{\n    int v = 3;\n    g();\nreturn v; }\n', ['00000010']))
        with self.assertRaises(SystemExit):                         # the source moved on: stop, never guess
            P.apply_fixups('int f(void)\n{\n    int w;\n}\n', names, {0x10: [('int v;', 'int v = 3;', '')]})

    def test_every_fixup_applies_to_the_tree(self):
        names, applied = P.function_names(), []
        for _name, rel, _opts in P.load_units():
            applied += P.apply_fixups((ROOT / rel).read_text(encoding='latin-1'), names)[1]
        self.assertEqual(sorted(applied), sorted(f'{a:08x}' for a in P.FIXUPS))

    def test_flags_are_the_makefile_s(self):
        text = (ROOT / 'dc/Makefile').read_text().replace('\\\n', ' ')
        flags = next(l for l in text.splitlines() if l.startswith('GAME_CFLAGS :=')).split(':=')[1].split()
        self.assertEqual(flags, GAME_CFLAGS)


class PlainSource(unittest.TestCase):
    def test_the_c_has_no_line_for_gcc_or_the_port(self):
        """SoulCalibur's port has no hooks: src/ and include/ are the C that SHC compiles, and nothing else."""
        checked = 0
        for top in ('src', 'include'):
            for path in sorted((ROOT / top).rglob('*.[ch]')):
                text = path.read_text(encoding='latin-1')
                for word in ('TARGET_DC_GCC', 'DREAMCAST', '__GNUC__', '__attribute__', '__dc_', 'dc_machine.h', 'dc_port'):
                    self.assertNotIn(word, text, path.name)
                checked += 1
        self.assertGreater(checked, 900)


class EndlessLoops(unittest.TestCase):
    def loops(self, *halfwords):
        code = struct.pack(f'<{len(halfwords)}H', *halfwords)
        return K.endless_loops(code, 0x1000, [(0x1000, len(code), 'f')])

    def test_wait_on_a_value_read_once(self):
        # mov.l @r4,r1; tst r1,r1; bt back; rts; nop
        self.assertEqual(self.loops(0x6142, 0x2118, 0x89FC, 0x000B, 0x0009), {})        # reads again: may end
        # mov.l @r4,r1; tst r1,r1; bf +4 (to rts); bra self; nop; rts; nop
        self.assertEqual(self.loops(0x6142, 0x2118, 0x8B01, 0xAFFE, 0x0009, 0x000B, 0x0009), {'f': 0x1006})


@unittest.skipUnless(HAVE_TC, 'sh-elf toolchain not installed')
class Headers(unittest.TestCase):
    def test_intrinsics(self):
        obj, td = gcc_c('int a(void){return _builtin_get_imask();}\nvoid b(int m){_builtin_set_imask(m);}\n'
                        'void *c(void){return _builtin_get_vbr();}\nint d(char *p){return _builtin_tas(p);}\n'
                        'void e(void *p){_builtin_prefetch(p);}\nfloat f(float x){return _builtin_sqrtf(x);}\n'
                        'float g(float x){return _builtin_fsrra(x);}\nvoid h(void){_builtin_trapa(48);}\n'
                        'float i(float *a,float *b){return _builtin_fipr(a,b);}\n'
                        'void j(float (*m)[4]){_builtin_ld_ext(m);_builtin_st_ext(m);}\n'
                        'void k(float *v){_builtin_ftrv(v,v);}\n'
                        'extern int _builtin_get_imask(void);\n')     # a unit's own declaration is fine
        d = disasm(obj)
        syms = subprocess.run([tool('nm'), str(obj)], capture_output=True, text=True).stdout
        shutil.rmtree(td)
        for insn in ('stc\tsr', 'ldc\tr', 'stc\tvbr', 'tas.b', 'pref\t@', 'fsqrt', 'fsrra', 'trapa\t#48',
                     'fipr\tfv4,fv8'):
            self.assertIn(insn, d, insn)
        for call in ('_dc_shz_ld_ext', '_dc_shz_st_ext', '_dc_shz_ftrv'):
            self.assertIn('U ' + call, syms)

    @unittest.skipUnless((SH4ZAM / 'include' / 'sh4zam' / 'shz_sh4zam.h').is_file(), 'SH4ZAM not installed')
    def test_sh4zam_glue(self):
        with tempfile.TemporaryDirectory() as td:
            obj = Path(td) / 'g.o'
            subprocess.run([str(GCC), '-m4-single-only', '-ml', '-O2', '-std=gnu11', '-ffreestanding',
                            '-DSHZ_BACKEND=SHZ_SH4', '-DSHZ_TLS_MODEL=SHZ_TLS_DISABLED', '-Idc/include',
                            f'-I{SH4ZAM}/include', '-c', 'dc/dc_sh4zam_glue.c', '-o', str(obj)], cwd=ROOT, check=True)
            d = disasm(obj)
            syms = subprocess.run([tool('nm'), str(obj)], capture_output=True, text=True).stdout
        self.assertIn('ftrv\txmtrx,fv8', d)
        self.assertIn('fschg', d)                                   # paired XMTRX loads for 8-aligned matrices
        self.assertIn('frchg', d)                                   # and the bank-swap path for the rest
        for s in ('_dc_shz_ftrv', '_dc_shz_ld_ext', '_dc_shz_st_ext'):
            self.assertIn(' T ' + s, syms)
        self.assertNotIn(' U ', syms)

    def test_runtime_division_goes_to_shc(self):
        obj, td = gcc_c(Path(ROOT / 'dc' / 'dc_runtime.c').read_text())
        syms = subprocess.run([tool('nm'), str(obj)], capture_output=True, text=True).stdout
        user, tdu = gcc_c('int q(int a,int b){return a/b;}\nunsigned u(unsigned a,unsigned b){return a/b;}\n')
        calls = subprocess.run([tool('nm'), str(user)], capture_output=True, text=True).stdout
        shutil.rmtree(td)
        shutil.rmtree(tdu)
        for s in ('___sdivsi3_i4i', '___udivsi3_i4i', '___sdivsi3_i4', '___udivsi3_i4'):
            self.assertIn(' T ' + s, syms)
        self.assertIn(' U __divls', syms)
        self.assertIn(' U __divlu', syms)
        self.assertIn('U ___sdivsi3_i4i', calls)                   # what gcc calls is what we define
        self.assertIn('U ___udivsi3_i4i', calls)

    def test_renesas_abi(self):
        # SHC's convention (retail debug_text_printf reads even its named `format` from @(4,r15) after
        # pushing PR): every argument of a variadic call is on the stack; callees extend char/short arguments
        obj, td = gcc_c('extern int ext(int, ...);\nint f(int a){return ext(1, a, a);}\n'
                        'int g(signed char c){return c + 1;}\n')
        d = disasm(obj)
        shutil.rmtree(td)
        f = d[d.index('<_f>:'):d.index('<_g>:')]
        self.assertIn('mov.l\tr1,@r15', f)          # the named 1 on the stack, not in R4
        self.assertIn('@(4,r15)', f)
        self.assertIn('@(8,r15)', f)
        self.assertRegex(d[d.index('<_g>:'):], r'exts\.b\tr4,')


@unittest.skipUnless(HAVE_TC and HAVE_ROM, 'needs the toolchain and 1ST_READ.BIN')
class InlineAsmBytes(unittest.TestCase):
    def test_bodies_match_shc_expansions(self):
        L = A.Layout(ROOT)
        rom = L.rom
        checked = 0
        for name, s, e, _d, rel in L.units:
            text = (ROOT / rel).read_text(encoding='latin-1')
            if '#pragma inline_asm' not in text:
                continue
            out, recs, problems = P.rewrite_inline_asm(name, text)
            self.assertEqual(problems, [], name)
            obj, td = gcc_c(out, name=f'{name}.c')
            for r in recs:
                if r['chain'] and r['chain'][0] != r['function']:
                    continue
                b = Path(td) / 'sec.bin'
                subprocess.run([tool('objcopy'), '-O', 'binary', '-j', f'.text.dcasm.{name}.{r["function"]}',
                                str(obj), str(b)], check=True)
                code = b.read_bytes()
                while code.endswith(b'\x09\x00'):
                    code = code[:-2]
                if code.endswith(b'\x0b\x00'):
                    code = code[:-2]
                region = rom[s - L.base:e - L.base]
                body = out[out.index(r['symbol'] + ':'):]
                body = body[:body.index('.size')]
                if '.long' in body:            # PC-relative pool: SHC put the literal elsewhere; compare up to it
                    code = code[:code.index(b'\x09\x00') + 2] if b'\x09\x00' in code else code[:4]
                self.assertIn(code, region, f'{name}.{r["function"]}')
                checked += 1
            shutil.rmtree(td)
        self.assertEqual(checked, 25)


IMAGE = ROOT / 'build' / 'dc' / '1ST_READ.BIN'


@unittest.skipUnless(IMAGE.is_file() and HAVE_ROM and (ROOT / 'build/dc/layout.json').is_file(),
                     'build/dc/1ST_READ.BIN not built (make -f dc/Makefile dc-bin)')
class Image(unittest.TestCase):
    @classmethod
    def setUpClass(cls):
        cls.img = IMAGE.read_bytes()
        cls.rom = (ROOT / 'orig/1ST_READ.BIN').read_bytes()
        cls.layout = json.loads((ROOT / 'build/dc/layout.json').read_text())
        cls.report = json.loads((ROOT / 'build/dc/link_report.json').read_text())
        cls.base = int(cls.layout['summary']['base'], 16)

    def test_size_and_report(self):
        self.assertEqual(len(self.img), len(self.rom))
        self.assertEqual(self.report['problems'], [])
        self.assertEqual(self.report['gcc_objects'], len(P.load_units()) + 2)   # the runtime and the SH4ZAM glue

    def test_boot_stub(self):
        # IP.BIN jumps to 0x8C010000: the boot stub, retained assembly in this game
        self.assertIsNone(self.layout['entry'])
        self.assertIn(self.base, [p['start'] for p in self.layout['pieces']])
        self.assertEqual(self.img[:0x20], self.rom[:0x20])

    def test_fixed_pieces(self):
        for p in self.layout['pieces']:
            s, e = p['start'] - self.base, p['end'] - self.base
            got, want = bytearray(self.img[s:e]), bytearray(self.rom[s:e])
            for a in p['relocs']:
                o = int(a, 16) - p['start']
                got[o:o + 4] = want[o:o + 4]
            self.assertEqual(bytes(got), bytes(want), p['file'])

    def test_no_shc_toolchain_output(self):
        # nothing in build/dc comes from Hitachi tools: no .obj, no SHC listing, no asmsh output
        self.assertEqual(list((ROOT / 'build' / 'dc').rglob('*.obj')), [])


if __name__ == '__main__':
    unittest.main()
