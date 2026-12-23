# Relocatability (`make shift`)

SoulCalibur USA (`1ST_READ.BIN`, 3,679,460 bytes, `8C010000`-`8C3924E4`) links correctly at `+0x20` and `+0x40`.

Scope: this is a **uniform shift** of the matching link, checked statically. Every function, table and variable moves
by the same amount and keeps its distance to every other. Running the moved image is **untested**. A non-uniform relink,
where functions move relative to each other, is **unproven**: no tool here attempts it.

## The proof

```sh
DC_LOCAL=1 make shift       # builds first; USE_KODACHI=1 works too
```

1. `tools/8-build/symbolize_asm_ptrs.py` reads the pieces of `asm/` that are still linked, skips the audited
   non-pointers in `tools/8-build/shift_kept.txt`, rewrites every other word that points into the image as a relocatable
   `.DATA.L` expression, and assembles the changed pieces into `build/shift/obj/`: **28,964** pointers in 73 pieces
   (631 to function entries, 10,819 within the same piece, 17,514 to other pieces). C units need none of this: their
   pointers are symbols already.
2. `tools/8-build/shift_verify.py --strict` links all 1,125 objects at `+0x00`, `+0x20` and `+0x40`, and compares the
   three images word by word.

| Check | Result |
|---|---:|
| `+0x00` link | byte-identical to `1ST_READ.BIN` |
| Length at `+0x00`, `+0x20`, `+0x40` | 3,679,460 bytes each |
| Aligned 32-bit words | 919,865 |
| Moved by exactly `+0x20` and `+0x40` | **47,520** |
| Fixed, not an address in the image | 872,053 |
| Moved by any other amount (bad deltas) | **0** |
| Fixed, but reads as an address in the image (through `0C`, `8C` or `AC`) | 292 |
| ... of which audited in `shift_kept.txt` | 292 kept, **0** unkept, **0** stale rows |

SHA-256 of the images in `build/shift/`:

| Image | SHA-256 |
|---|---|
| `base.bin` (= `1ST_READ.BIN`) | `646fd82c5a8c65f2ae91f4a049984f8509387b0b2da5f6f511d1ac876781fa7f` |
| `shift1.bin` (`+0x20`) | `53ed33797b84be8fbedc288c6c7c79b7ecc57c3cc6d04bc909e886b842ea127b` |
| `shift2.bin` (`+0x40`) | `259a00484efec5a714610f6ccf50830440b63e1c878b81fdecbe7143e2a32bb9` |

## What stays fixed

**Words that are no addresses.** Each of the 292 has its own row and reason in `shift_kept.txt`: 116 pairs of SH-4
instructions, 2 pairs of 16-bit literals, 109 words of two packed data blocks, and 65 byte, halfword, pixel, colour and
GUID words. Two facts tell them apart from pointers. `8Cxx` is not an SH-4 instruction, so an aligned `8C` word in code
is always a literal. And in the data, real pointers use the `8C` view, are 4-byte aligned and sit in tables or records.

The link test cannot see a data word that was wrongly taken for a pointer: it would move cleanly. So every
candidate in the data without a regular table or record around it, seen through `0C` or `AC`, or aimed inside a function
was looked at with its neighbours; the 28,964 pointers were not each read by eye. Running the shifted disc is the
remaining check.

**Memory outside the image.** The code loads these addresses, and they must not move:

| Address | Use |
|---|---|
| `8C000070`-`8C00007E`, `8C0000B0`-`8C0000E0` | BIOS: system settings and call vectors |
| `8C0080F0`, `8C008300` | left in RAM by `IP.BIN` |
| `8C00C000`-`8C00F400` | the stack |
| `8C00FC00`-`8C00FFF4` | the library table, below the image |

`0C000000`, `0C91A0C0`, `8C800000` and similar literals are render control words. The heap follows the image by itself:
it starts at the end of the B section, a pointer that moves, and ends at `8D000000`, so a shifted image has a slightly
smaller one.

## Literal addresses in C

Four literals in three C files named addresses in the image. They are symbols now, and the bytes did not change:

| File | Was | Now |
|---|---|---|
| `src/game/ui/text_format_hex.c`, `src/game/ui/text_format_number.c` | `0x8c0100e0` | `g_gbr_fmt_buf`, new in `symbols.txt` |
| `src/game/camera/camera_update_demo_track.c` | `0x8c335060` | `g_camera_shot_used_mask` |

A new one fails `make shift` as an `UNKEPT` word. Give it a symbol; `shift_kept.txt` is for words that are no addresses.

## Discs

```sh
make disc GDI="/path/to/disc.gdi"          # the rebuilt executable, in build/disc/
make shift-disc GDI="/path/to/disc.gdi"    # the +0x20 executable, in build/disc-shifted/
```

The console jumps to `8C010000`. `build_shifted_boot.py` puts 32 bytes of nops there and the unchanged `shift1.bin`
behind them, so the console runs through the nops into the moved entry point. `build/shift/shifted_boot.bin` is
3,679,492 bytes, SHA-256 `bfa081fa5d73615afbcb7fcedf2bdbb73de4c987c8ae03296862f601cd1a3fd7`. `disc_patch.py` writes it
into a copy of the disc, updates the directory entry and recomputes the EDC and ECC of the changed sectors. The original
disc is only read.
