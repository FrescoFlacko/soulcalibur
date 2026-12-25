# SoulCalibur (USA, Dreamcast)

A byte-matching decompilation of *SoulCalibur* for the Sega Dreamcast (`T-1401N`, V1.000, 1999-07-30): C code that the original compiler turns back into the original program.

**New to the code? Start with [ENGINE.md](ENGINE.md)**, a guide to how the game is put together, and then see [Reading the code](#reading-the-code).

**99.21% of all can-be-C functions (`3,774 / 3,804`) and 98.40% of all can-be-C bytes (`1,119,120 / 1,137,338 B`) rebuild `1ST_READ.BIN` byte for byte with Hitachi SHC 5.1r04 — including 99.01% of game functions (`2,404 / 2,428`) and 99.56% of SDK functions (`1,370 / 1,376`).**

| | Binaries | Code bytes | C | Assembly |
|---|---:|---:|---:|---:|
| Main executable (`1ST_READ.BIN`) | 1 | 1,151,094 | 97.2% | 2.8% |

| | Count | Bytes | Share |
|---|---:|---:|---:|
| Functions compiled from C | 3,774 of 3,928 | 1,119,120 | 97.22% of function bytes |
| Functions kept as assembly (`no-C-form` / `retained`) | 154 of 3,928 | 31,974 | 2.78% of function bytes |
| Executable built from C units | 927 units | 1,140,150 | 30.99% of the file |
| Executable read from your disc (retained asm + data) | | 2,539,310 | 69.01% of the file |

Every byte of `1ST_READ.BIN`, by build input:

| Source | Bytes | Share |
|---|---:|---:|
| Compiled from C: function code (3,774 functions, 927 units) | 1,118,438 | 30.40% |
| C units: `#pragma inline_asm` FPU/matrix helpers (12 units) | 682 | 0.02% |
| C units: instructions patched after compiling | 0 | 0.00% |
| C units: literal pools, alignment, fill & constant data | 21,030 | 0.57% |
| From your disc: 124 hand-written / no-C-form asm functions | 13,756 | 0.37% |
| From your disc: 30 retained asm functions (pool-chained / GBR / P2-cache) | 18,218 | 0.50% |
| From your disc: data (`.rodata`, `.data`, tables, assets) | 2,507,336 | 68.14% |
| **`1ST_READ.BIN`** (`0x8C010000`) | **3,679,460** | **100.00%** |

- **100% named & organized:** **`3,928 / 3,928` (`100.00%`)** functions named (`0` `FUN_8c*`), **`0`** `data_8c*` globals in `src/`, all 927 C files organized into 13 game subsystems (`src/game/`) and 10 Katana SDK modules (`src/sdk/`), and all 24 shared game headers in `include/game/`.
- **Shift-relocatable & runtime verified:** `make shift` shifts `47,520` pointer words cleanly at `+0x20` and `+0x40` with `0` bad deltas ([docs/shift-relocatability.md](docs/shift-relocatability.md)); rebuilt disc verified across boot, menus, and full multi-round combat in Flycast v2.7 HLE ([docs/runtime-verification.md](docs/runtime-verification.md)).
- **Modern open-source Dreamcast port:** All **927** C units compile and link cleanly with `sh-elf-gcc 16.2.0` + `binutils 2.47` + [SH4ZAM](https://github.com/gyrovorbis/sh4zam) (zero Hitachi tools), verified pixel-identical to retail across opening (`4,185/4,185` states, `20/20` frames) and seeded gameplay (`4,645/4,645` states, `32/32` frames) ([docs/dc-gcc-port.md](docs/dc-gcc-port.md)).
- **No game code, data, or SDK files are included.** Supply your own USA disc (`1ST_READ.BIN` + `IP.BIN` / `.gdi`); `.gitignore` keeps all disc-derived pieces out of git.

## Gameplay Showcase

Recorded from the rebuilt byte-identical `1ST_READ.BIN` running in Flycast v2.7 HLE:

| Boot → Main Menu → Character Select → Fight | Live Combat → Soul Charge → K.O. |
| :---: | :---: |
| ![Title to fight](docs/images/showcase/title_to_fight.gif) | ![Gameplay action](docs/images/showcase/gameplay_action.gif) |

<details>
<summary><b>More live gameplay screenshots (Kilik, Astaroth, Mitsurugi, Nightmare, Sophitia, Taki)</b></summary>

| | |
| :---: | :---: |
| ![Title and Mode Select](docs/images/showcase/01_title_mode_select.png)<br>*Title & Mode Select* | ![Character Select](docs/images/showcase/02_character_select_kilik.png)<br>*Character Select — Kilik* |
| ![Mitsurugi vs Nightmare](docs/images/showcase/03_mitsurugi_vs_nightmare.png)<br>*Mitsurugi vs. Nightmare* | ![Kilik vs Astaroth](docs/images/showcase/04_kilik_strikes_astaroth.png)<br>*Kilik vs. Astaroth — Palgaea Shrine* |
| ![Mitsurugi Nightmare Clash](docs/images/showcase/05_mitsurugi_nightmare_clash.png)<br>*Takamatsu Castle Clash* | ![Mitsurugi Launcher](docs/images/showcase/06_mitsurugi_launcher.png)<br>*Mitsurugi Launcher* |
| ![Kilik Soul Charge](docs/images/showcase/07_kilik_soul_charge.png)<br>*Kilik Soul Charge* | ![Nightmare Counterhit](docs/images/showcase/08_nightmare_counterhit.png)<br>*Nightmare Counterhit* |
| ![KO at Takamatsu Castle](docs/images/showcase/09_ko_takamatsu_castle.png)<br>*K.O. Finish* | ![Sophitia vs Taki](docs/images/showcase/10_sophitia_vs_taki_clash.png)<br>*Sophitia vs. Taki — Hoko Temple* |

</details>

## Build

You need your own copy of *SoulCalibur (USA, `T-1401N`)* (`1ST_READ.BIN` & `IP.BIN` in `orig/`, or a `.gdi` with tracks), Python 3.10+, and either Docker (any OS), Linux x86-64 with [wibo](https://github.com/decompals/wibo) + Katana SHC 5.1r04 (`DC_LOCAL=1`), or a native Linux [Kodachi](https://github.com/reshaped/kodachi) build (`USE_KODACHI=1`).

```sh
cp .env.example .env                             # point SDK_PATH at your Katana SHC 5.1r04 tools
make split                                       # verify orig/ SHA-256 and split asm/ + objects.txt
DC_LOCAL=1 make                                  # rebuild 1ST_READ.BIN and verify MATCH (omit DC_LOCAL for Docker)
USE_KODACHI=1 DC_LOCAL=1 make                    # optional native Linux fast rebuild (~15 s clean)
make check                                       # inventory, consistency, and return-register checks
DC_LOCAL=1 make shift                            # prove uniform relocatability (+0x20 and +0x40)
make disc GDI="path/to/Soulcalibur (USA).gdi"    # patch rebuilt 1ST_READ.BIN onto a copy of your disc
```

`make` ends with `MATCH: build/out.bin is byte-identical to orig/1ST_READ.BIN`.

| File | SHA-256 |
|---|---|
| `1ST_READ.BIN` (3,679,460 bytes, loads at `0x8C010000`) | `646fd82c5a8c65f2ae91f4a049984f8509387b0b2da5f6f511d1ac876781fa7f` |

## Dreamcast GCC Port

The modern Dreamcast port builds all **927** C units with `sh-elf-gcc 16.2.0`, `binutils 2.47`, and [SH4ZAM](https://github.com/gyrovorbis/sh4zam) — zero Hitachi tools and zero `wibo` required:

```sh
make dc-toolchain                                # once: build sh-elf-gcc + binutils + fetch SH4ZAM
make dc JOBS=6                                   # build build/dc/1ST_READ.BIN (3,679,460 bytes)
make dc-disc GDI="path/to/Soulcalibur (USA).gdi" # patch GCC-built binary onto a copy of your disc
make dc-verify GDI="path/to/Soulcalibur (USA).gdi" # verify boot, menus, attract & combat in Flycast 2.7
make dc-check                                    # disc-free compile & link check (runs in CI)
```

See [docs/dc-gcc-port.md](docs/dc-gcc-port.md) for packing, relocation, and verification details.

## Reading the code

- **Names for numbers** that several files share are in two headers. `include/game/sc_gameplay_defs.h` has everything
  about the match: modes, rules, scenes, characters, stages, cameras, throws and hits. `include/game/sc_ui_defs.h`
  includes it and adds the buttons, menus, windows, rankings, sounds and polygon lists. A few graphics and screen
  values have a name in both; `sc_ui_defs.h` says which.
- **Numbers that only one file needs** (sizes, speeds, colours, timings) are `#define`s in that `.c` file, at the top or
  just above the function that uses them. Two files can use the same local name for different values.
- **Long functions** start with a comment that says what they do, and have a short comment at each main step.
- **`/* SHC regalloc barrier */`** marks lines that are not game logic (mostly `if (0) ...`). They produce no code: they
  only steer the register choices of the original SHC 5.1 compiler, so that the output matches byte for byte. Skip
  them when reading, and keep them when editing. The macros `SHC_KEEP` and `KEEP` are the same thing, as are locals
  that are used only in such lines.
- **`unk_...`** is a field whose meaning is not known; the number is its offset. Many files declare only the part of a
  structure that they need, so the same structure (`Fighter` above all) appears in several shorter versions.

## Layout

| Path | Description |
|---|---|
| `src/game/` | 588 game C units organized across 13 subsystems (`camera`, `combat`, `debug`, `effect`, `fighter`, `mode`, `opening`, `render`, `sound`, `stage`, `system`, `ui`, `weapon`) |
| `src/sdk/` | 339 Katana SDK & C runtime C units across 10 modules (`bu`, `fm`, `gdfs`, `kamui1`, `kd`, `libc`, `ninja`, `pd`, `sd`, `shinobi`) |
| `include/` | Platform headers (`machine.h`, `game_object.h`) and 24 shared game headers (`include/game/`); `sc_gameplay_defs.h` and `sc_ui_defs.h` name the numbers |
| `functions.txt`, `symbols.txt` | Complete 3,928-function inventory and 7,142-symbol map covering the full binary |
| `regions.txt`, `sdk.txt`, `boundaries.txt` | Memory map, SDK ranges, and hand-verified function boundaries |
| `tools/` | Build pipeline, splitter, shift-relocatability verifier, disc patcher, and matching gates |
| `dc/` | Modern open-source Dreamcast port (`sh-elf-gcc 16.2.0` + `binutils 2.47` + `SH4ZAM`, `dc_verify.py`) |
| `docs/` | [Matching methodology](docs/matching/README.md), [Dreamcast GCC port](docs/dc-gcc-port.md), [image notes](docs/image.md), [shift relocatability](docs/shift-relocatability.md), and [runtime verification](docs/runtime-verification.md) |

## Credits and acknowledgements

- **[consolesplayingconsoles](https://github.com/consolesplayingconsoles)** (Francesc Montserrat) — [dc-decomp-kickoff](https://github.com/consolesplayingconsoles/dc-decomp-kickoff), whose baseline splitting, SH-4 equivalence harness, matching gates, progress dashboard, and build pipeline architecture (adapted from our Power Stone 1 & Power Stone 2 decompilations) power this repository.
- **[reshaped](https://github.com/reshaped)** — [sonic-adventure](https://github.com/reshaped/sonic-adventure) and [sonic-adventure-2](https://github.com/reshaped/sonic-adventure-2): direct inspiration and reference for the `src/` layout, `.clang-format` style, developer docs (`ENGINE.md`), SHC matching patterns, readability standards, and the `sh-elf-gcc` + SH4ZAM Dreamcast port.
- **[decompals](https://github.com/decompals)** — [wibo](https://github.com/decompals/wibo), which runs Hitachi's Windows SHC toolchain natively on Linux and makes the matching build possible.
- **[Kodachi](https://github.com/reshaped/kodachi)** (reshaped) — native Linux builds of SHC, `asmsh`, and `lnk`, the optional fast backend of `build.sh` (`USE_KODACHI=1`).
- **[decomp.me](https://decomp.me)** — [decompme/compilers](https://github.com/decompme/compilers), which maintains the compiler archive hosting the Hitachi SHC 5.x releases used by this build.
- **Falco Girgis and contributors** — [SH4ZAM](https://github.com/gyrovorbis/sh4zam), supplying the SH-4 SIMD/matrix/math routines used by the modern `sh-elf-gcc` Dreamcast port (`dc/`).
- **[Flycast](https://github.com/flyinghead/flycast)** (flyinghead and contributors) — Dreamcast emulator used to test and verify both the matching build and the modern GCC + SH4ZAM port.
- **[GNU GCC](https://gcc.gnu.org/)** and **[GNU Binutils](https://www.gnu.org/software/binutils/)** — the open-source `sh-elf` cross-toolchain powering `make dc-disc`.
- **[Ghidra](https://github.com/NationalSecurityAgency/ghidra)** (NSA) — used for initial binary analysis and symbol recovery.

## License

The tools, scripts, and documentation are under the MIT license. `src/` and `include/` are not licensed. See [LICENSE](LICENSE). This project is not affiliated with or endorsed by Bandai Namco or SEGA.
