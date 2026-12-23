# The executable

`1ST_READ.BIN` is one flat image linked at `8C010000`. Pointers use the cached `8C` view; library code also uses
`0C`, `AC` and the uncached mirror when it handles the cache.

| Range | Size | Contents |
|---|---:|---|
| `8C010000-8C010280` | 640 | Entry point, linker ID block, section set-up |
| `8C010280-8C0FDF40` | 973,504 | Game code |
| `8C0FDF40-8C1036E0` | 22,432 | syCbl, syRtc, syG2 and the C runtime |
| `8C1036E0-8C21AF20` | 1,144,896 | Game data |
| `8C21AF20-8C245618` | 173,816 | Shinobi, Ninja, Kamui and the sound library |
| `8C245618-8C247480` | 7,784 | Library data |
| `8C247480-8C3923C0` | 1,355,584 | Zeros: variables the linker placed inside the image |
| `8C3923C0-8C3924E4` | 292 | Hand-written lock, trap and probe stubs |

The variables after `8C3924E4` are not in the file.

## Compiler

The game code matches SHC 5.1 Release 04 with `-optimize=1 -extra=a=800 -size`. The `800` bit aligns functions and
literal pools to 32 bytes. Releases 03 and 04 cannot be told apart so far, so both are allowed in game code. The
libraries come from other releases: pick one with `@shc`, for library ranges only.

## Things that are easy to get wrong

- Padding inside an object file is nops (`0009`), and a word in front of the first long of a pool is `0000`. After
  the last function of an object file the padding is zeros. Those zeros therefore mark where source files ended. Write
  `@fill NOP:00` for a unit that ends at one.
- Parts of Ninja and Kamui are padded with `0900`, a byte-swapped nop. The third fill component handles it:
  `@fill NOP:0900:0900`.
- In functions longer than a branch can reach (about 4 KB), `mov.l` of an address and `jmp @rN` with the stack frame
  still open is a branch inside the function, not a tail call.
- Some tail calls have no instruction at all, because the callee comes next: `8C023460`, `8C038C40`, `8C0A7C48`,
  `8C0BB3E8` and `8C0C36DA` run into the function after them. A unit has to hold both.
- Library code built with `-optimize=0` has a second, unreachable epilogue. Game code has a few unreachable blocks too
  (`8C02D1C8`, `8C0431FA`, `8C095460`, `8C0EEE92`). They belong to the function around them.
- The last 292 bytes look like data but are code. The spin lock at `8C3923D0` branches back to nops before its own
  entry point.
