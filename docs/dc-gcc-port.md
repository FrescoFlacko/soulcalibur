# The Dreamcast build with sh-elf-gcc and SH4ZAM

SoulCalibur (USA, `T-1401N`) rebuilt for the Dreamcast from the decompiled C with open-source tools only: gcc 16.2.0, binutils 2.47 and [SH4ZAM](https://github.com/gyrovorbis/sh4zam). No Hitachi program and no wibo runs in it. The matching build (`build.sh`, `make match`) is separate and unchanged.

```text
src/**/*.c (927 units)  -> tools/dc_gcc_prepare.py -> build/dc/src/ -> sh-elf-gcc -> build/dc/obj/ --.
dc/dc_runtime.c, dc/dc_sh4zam_glue.c, SH4ZAM ----------------------> sh-elf-gcc ------------------|
asm/*.src (retained pieces) -> tools/dc_asm2gas.py -> build/dc/asm/ -> sh-elf-as -----------------|
                                       tools/dc_gcc_link.py: pack, dc/dc.ld, sh-elf-ld, check <----'
                                          -> build/dc/1ST_READ.BIN (3,679,460 bytes, the retail size)
```

`src/` and `asm/` are only read. Everything is written under `build/dc/`.

## Use

```sh
make dc-toolchain                     # once: fetches (SHA-256 checked) and builds gcc, binutils and SH4ZAM in tools/
make dc JOBS=6                        # build/dc/1ST_READ.BIN; needs orig/1ST_READ.BIN and `make split`
make dc-disc GDI="your disc.gdi"      # the same on a copy of your disc: build/dc/disc/
FLYCAST_EXE=/path/to/flycast make dc-verify GDI="your disc.gdi"
make dc-check                         # compiles and links the whole port without a disc
make -f dc/Makefile check             # the unit tests
```

A toolchain that is already installed is used with `SH_ELF=/path/to/sh-elf SH4ZAM=/path/to/sh4zam`. The build stops if gcc, binutils or the SH4ZAM commit isn't the pinned one.

`dc-check` replaces the retail executable with a generated placeholder: `functions.txt` gives every address and size. It needs no file from the disc, so it can run in CI. It proves that everything compiles, links and fits, not that the game runs.

## Layout

The executable is 3,679,460 bytes at `0x8C010000`. Everything that has no C form keeps its retail address:

| Part | Pieces | Bytes |
|---|---:|---:|
| C units, compiled by gcc into the ranges SHC's code leaves (53 holes) | 927 | 1,139,726 available, 961,322 used |
| Hand-written assembly | 154 | 32,106 |
| Data (tables, textures, the sound driver) and ROM bytes behind C data | 28 | 2,507,628 |

Keeping these pieces in place keeps every absolute address in them right, including those of the BSS, the heap and the stacks.

- **Packing.** Units are compiled with `-ffunction-sections -fdata-sections`. `tools/dc_gcc_link.py` packs the 3,883 sections into the holes, largest first, and names each one in the linker script.
- **Pointers.** `tools/dc_asm2gas.py` turns the 595 words of retained data that point to a C function into relocations. All other words must stay byte-identical to the retail executable, and the link step checks that on the finished image.
- **Entry stubs.** Five C functions are reached by a `BSR` from a retained piece. A stub at the retail address jumps on to gcc's code with all registers intact.
- **Translation.** The unit tests assemble every retained piece on its own and compare it with the disc: 182 of 182 are identical.

## Compiling SHC's C with gcc

`dc/Makefile` explains each flag. `-mrenesas -mnomacsave -m4-single-only` is SHC's calling convention and its 4-byte `double`. The five units of the 64-bit floating-point runtime use `-m4-single` instead. The code is built with `-O2`: it is still smaller than SHC's, and with `-Os` a battle misses more frames.

gcc reads some of the C differently from SHC. `tools/dc_gcc_prepare.py` writes a scratch copy of each unit with those places rewritten, and `build/dc/prepare.json` counts them:

| Rewrite | Count | Why |
|---|---:|---|
| Decimal literals in `-round=zero` units | 2,011 | SHC cuts them to a float, gcc takes the nearest one |
| Products (see [below](#floating-point)) | 498 | SHC fuses additions only |
| Calls whose arguments depend on each other's order | 284 | SHC evaluates arguments right to left, gcc left to right |
| Hardware registers behind plain pointers become `volatile` | 223 | gcc would merge or drop the accesses |
| Float sums and products in SHC's order | 146 | Another order gives another last bit |
| `a % b` becomes `a % ((b) ?: 1)` | 73 | SHC's runtime gives 0 for `x % 0` |
| Polling loops read their variable as `volatile` | 36 | gcc would keep it in a register and wait forever |
| Functions with a fix of their own (see [below](#values-the-c-does-not-define)) | 38 | The C leaves a value undefined |
| `#pragma inline_asm` bodies become assembly functions | 25 | gcc has no such pragma |
| `volatile` on a function type | 16 | To gcc it means "never returns" |
| Assignments to a cast | 8 | Not valid in gcc |
| `va_start` | 5 | The game's macro relies on SHC's stack frame |
| Empty delay loops | 4 | gcc removes them |

Division goes to the game's own Hitachi routine (`dc/dc_runtime.c`), so `x / 0` is 0 as on the disc. `-fno-inline -fno-ipa-pure-const -fno-ipa-modref` keep gcc from assuming what a called function leaves alone, because SHC assumes nothing.

### Floating point

The SH-4's `FMAC` computes `a * b + c` with one rounding instead of two. Whether the compiler uses it decides the last bit of the result, and a last bit in a fighter's position grows into a different match.

- **Fusing.** SHC 5.0 uses `FMAC` for a product that is added within one expression, and never for a subtraction. `a * b - 1.5f` counts as an addition of `-1.5f`. gcc's `-ffp-contract=on` also fuses subtractions, and it misses `x += f() * y` because it stores the right side first. The prepare step wraps the products that must stay apart in `__dc_unfused()` and gives the other case two temporaries.
- **Order.** SHC reorders a float sum or product of three or more terms: `a - b + c * d` becomes `c * d + a - b`. The prepare step writes these in SHC's order. gcc itself decides which expressions are float.

### Values the C does not define

The retail code sometimes uses a register that nothing set: a function without a `return`, an argument the caller left out, a variable that is never initialised. SHC's code has a certain value there, and gcc's has another. `FIXUPS` in `tools/dc_gcc_prepare.py` lists each case with its reason. If the source of one of them changes, the build stops instead of guessing. The less obvious ones:

- **Assembly that breaks the calling convention.** `model_emit_shine_strips` changes `r14` without saving it, which crashed the opening. It is the only one of the 154 retained functions that loses a register gcc relies on.
- **Assembly without a result.** `math_point_in_cylinder` returns `r0` as it was when the point is below the cylinder. In retail that is never 0, so petals, leaves, snow, rain and smoke below a fighter count as touching the fighter.
- **Writes past a local variable.** `enbu_load` gives the SDK an 8-byte date and the SDK stores a ninth byte, the age of the moon. SHC's stack frame has room behind the date; in gcc's it was the return address, and the exhibition crashed.
- **Variables that are never set.** `fighter_draw_all` sets the fighters' tint only in a match. Elsewhere SHC's stack happens to hold 0 there; gcc's did not, and the demo fight showed translucent blue fighters. `pose_unpack_weapon` compares a weapon's scale with 19 before setting it. On the retail disc the register still holds the time in the motion, so the port passes that on. gcc's `-Wmaybe-uninitialized` names 78 variables in the 927 units; each was read, and the ones that can matter are in `FIXUPS`.
- **Missing arguments.** Four functions are called without one that matters. A unit test lists every other short call and fails when a new one appears.
- **The opening's camera.** `opening_update` calls `camera_apply_smoothed` without its two rates, so the last task that ran decides how fast the camera eases. `DC_LEAVE` in `dc/dc_machine.h` makes the functions that usually run last leave SHC's values.

## Runtime and SH4ZAM

- `dc/dc_machine.h` defines SHC's intrinsics. `fipr` and the status-register ones are single instructions; `ftrv`, `ld_ext` and `st_ext` go through `dc/dc_sh4zam_glue.c` to SH4ZAM.
- gcc never allocates the second float bank, so C, inline assembly and the retained renderer share the one matrix in it, as on the retail disc.

## Verification

`make dc-verify` boots the disc in Flycast 2.7 with a Lua script (`dc/dc_verify.lua`) that presses the buttons and reads the game's memory. The last two scenarios run on your own disc too and compare:

| Scenario | What it does | Result |
|---|---|---|
| `battle` | Title, main menu, character select, 60 seconds of an arcade match | 14 of 14 checks |
| `menus` | Enters and leaves the art gallery, practice, options and mission battle | 10 of 10 checks |
| `attract` | No input: logos, opening, title, exhibition | 9 of 9 checks |
| `opening` | The opening, frame by frame | 4,185 of 4,185 states and 20 of 20 pictures identical to retail |
| `lockstep` | A match from fixed random numbers | 4,645 of 4,645 states and 32 of 32 pictures identical to retail |

A state is the random number generators plus, in a match, both fighters' position and life bits and the round. For the two comparisons the script pins a hardware timer that the random numbers use to a constant, because its value depends on how fast the code runs.

Known differences:

- **The opening's camera.** The functions without a `DC_LEAVE` still leave other rates than SHC's. The view matrix differs in 60 of the 4,185 frames, 44 of them in a row where the Mitsurugi scene ends and most others at a scene change. The compared pictures and states are not affected.
- **Speed.** No difference was measured: both builds draw 60 frames a second in `battle` and `lockstep`. Flycast doesn't model the SH-4's timing exactly, so this says little about real hardware.
- **Not tested.** Real hardware, the other fighters, stages and modes, and saving to a memory card.

## Finding a runtime difference

`make dc RETAIL_UNITS=file` keeps the units named in `file` as their retail bytes. Halving the list finds the unit whose gcc code behaves differently.

`make dc-verify GDI="your disc.gdi" VERIFY_FLAGS="--runs lockstep"` says at which game tick a match first differs from your disc. `--record` logs any eight words of memory at every tick of `opening` or `lockstep`, on both discs.
