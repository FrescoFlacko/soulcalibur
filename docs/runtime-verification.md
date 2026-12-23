# Runtime Verification — SoulCalibur (USA, Dreamcast)

Recorded from the rebuilt byte-identical `1ST_READ.BIN` patched onto a retail SoulCalibur (USA, `T-1401N`, V1.000) GDI disc and run in **Flycast v2.7** (HLE BIOS, VGA 640×480).

## Build and Disc

| Item | Value |
|---|---|
| `build/out.bin` | `MATCH` — SHA-256 `646fd82c5a8c65f2ae91f4a049984f8509387b0b2da5f6f511d1ac876781fa7f` |
| `orig/1ST_READ.BIN` | Identical SHA-256 (`3,679,460` bytes) |
| Disc patcher | `tools/8-build/disc_patch.py` (all 3 tracks verified byte-identical to retail after readback) |
| Emulator | Flycast `v2.7` (HLE BIOS, VGA 640×480) |

## Verified Scenarios

Four scripted playthroughs were captured via pad-only Lua input (no RAM pokes) covering boot, menus, and full multi-round combat across three matchups and stages:

| Capture | V-blanks | Frames | Dropped | Lua Errors | Content |
|---|---|---:|---:|---:|---|
| Boot to Title / Menu | 200–420, 1200–5450 | 4,472 | 0 | 0 | Namco logo, opening movie, title / main menu |
| Arcade Match (Palgaea Shrine) | 1480–5720 | 4,241 | 0 | 0 | Kilik vs. CPU Astaroth — 2 rounds, PERFECT and K.O. |
| Versus Match 1 (Takamatsu Castle) | 1700–4392 | 2,693 | 0 | 0 | Mitsurugi vs. Nightmare — full round, K.O., replay |
| Versus Match 2 (Hoko Temple) | 1700–4758 | 3,059 | 0 | 0 | Sophitia vs. Taki — full match combat, clashes, K.O. |

- **Audio & A/V sync:** Emulated AICA stereo audio recorded deterministically against identical pad event logs; audio/video durations agree within 56 ms across all captures.
- **Visual checks:** Zero decode errors and zero graphical glitches observed across contact sheets, screenshots (`docs/images/showcase/`), and GIF previews.
