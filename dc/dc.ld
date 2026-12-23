/*
 * dc/dc.ld - linker script of the sh-elf-gcc Dreamcast build (make -f dc/Makefile dc-bin).
 *
 * The image is linked at the retail address 0x8C010000 (BASE), where IP.BIN loads 1ST_READ.BIN and jumps to. It is
 * as long as the retail image, so the variables inside it, the ones behind it (from 0x8C3924E4) and the heap and
 * stacks stay where the retail executable has them.
 *
 * tools/dc_gcc_link.py generates the two included files from build/dc/layout.json:
 *   build/dc/symbols.ld  PROVIDE(_name = address) for every symbols.txt global no object defines;
 *   build/dc/layout.ld   SECTIONS: each retained asm/data piece (build/dc/asm/*.S, section .dcfix.<addr>)
 *                        at its retail address, then the holes the C units leave, filled section by
 *                        section with gcc output (-ffunction-sections -fdata-sections), with an ASSERT
 *                        per hole and a catch-all for archive members in the largest one.
 * The link runs with --orphan-handling=error: no input section is placed by accident.
 */
OUTPUT_FORMAT("elf32-shl")
OUTPUT_ARCH(sh)

INCLUDE build/dc/symbols.ld
INCLUDE build/dc/layout.ld
