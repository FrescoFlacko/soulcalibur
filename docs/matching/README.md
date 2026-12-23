# Matching a function

1. Pick a range of whole functions that share a literal pool. `python3 tools/shdis.py <start> <end>` lists the
   instructions. The range has to start and end on entries of `functions.txt`.
2. Write the C in a file under `src/`. The first line selects the range and any options:

   ```c
   /* @unit 8c010280-8c010380 */
   ```

   | Option | Meaning |
   |---|---|
   | `@data <start>-<end>` | Where the unit's constant data goes |
   | `@bss <start>-<end>` | Where its uninitialised variables are |
   | `@fill <inside>[:<after>[:0900]]` | Padding. The default is `NOP` |
   | `@shc <release>` | Another compiler release: 5.0r10, 5.0r26, 5.0r28, 5.0r31, 5.0r32, 5.1r01, 5.1r03, 5.1r04, 5.1r08, 5.1r11, 5.1r13. Only 5.1r03 and 5.1r04 are allowed in game code |
   | `-noextra`, `-extra=a=400`, `-extra=a=c00` | Drop or replace the default `-extra=a=800` |
   | `-size`, `-speed`, `-nosize` | What to optimise for. The default is `-size` |

   The full list is in `tools/1-2-baseline/units.py`. Release 5.0r10 has no SH-4 support, so it also needs `-cpu=sh3`.
3. `python3 tools/matching/diagnose.py <unit> <file.c> --work state/w3/<name>` compares a candidate with the original
   instruction by instruction, without touching the build.
4. `DC_LOCAL=1 make`, then `make check`.
5. `bash tools/matching/run_gates.sh --promote` measures every unit again and records the result here.

## What the gates prove

`MATCH` alone proves little, because everything without C is still the original bytes. A function counts as matching C
only when `gates.py` has compiled its unit from the current source and all of this holds:

- the unit, linked on its own at its address, has the original bytes;
- each symbol it exports is at the address `functions.txt` gives;
- each symbolic operand has the value the original holds;
- the whole image, linked with the fresh objects, is the original.

`inventory.py` records the inputs, `gates.py --freeze` stores the witnesses, a second `gates.py` run replays them, and
`registry.py` counts. `validate.py` does the same for another checkout, in a copy, before its work is merged. The files
here (`baseline.json`, `registry.json`, `summary.md`) are generated. They name files relative to the repository and
identify the SDK only by hash.


## Matching notes

- How the C is written decides register choice: `if ((x = f()) != 0)` or `x = f(); if (x)`, `a == b` or `b == a`, an early
  `return` or an `if` block, a value read again or the one just stored.
- A chained assignment (`a = b = c = -1;`) keeps the constant in one register and stores from right to left.
  `fighter_reset_move_queue` depends on this.
- Offsets above 60 bytes for a `long` go through `mov.w @(pc),r0`, and a nearby offset is made from the last one with `add #n,r0`. The order of those pool entries follows the order of use
  in the C, so a wrong pool order usually means a wrong statement order.
- `-extra=a=800` changes instruction order. Without it `fighter_reset_move_queue` differs from its first instruction on. Library ranges
  don't always use it, so try `-noextra` there before rewriting anything.
- If no rewording moves a difference, try the unit with another compiler release. If two releases give the same bytes, the
  C is wrong.
- A gap of zeros instead of `nop` between two game functions marks the end of an original object file. No unit in game code
  should cross one.
