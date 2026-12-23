# SoulCalibur (USA) decompilation. See README.md.
#
#   make split      write asm/ and objects.txt from orig/1ST_READ.BIN (once, and after functions.txt changes)
#   make            rebuild the executable and compare it with the original
#   make check      the quick source checks
#   make gates      measure and check every C unit
#   make shift      prove relocatability: link the image at +0x20 and +0x40 and check every word (docs/shift-relocatability.md)
#   make disc GDI="disc.gdi"         a copy of your disc with the rebuilt executable (build/disc/)
#   make shift-disc GDI="disc.gdi"   a copy of your disc with the +0x20 executable (build/disc-shifted/)
#   make progress   where the decomp stands
#
# The Dreamcast gcc port (docs/dc-gcc-port.md); dc/Makefile has the recipes, JOBS=N sets the parallel jobs (default 4):
#   make dc                          build/dc/1ST_READ.BIN
#   make dc-disc GDI="disc.gdi"      the same on a copy of your disc (build/dc/disc/)
#   make dc-verify GDI="disc.gdi"    boot it in Flycast 2.7, check it and compare it with your disc (FLYCAST_EXE=...)
#   make dc-check                    compile and link the whole port around placeholder data; needs no disc
#   make dc-toolchain                fetch and build sh-elf-gcc and SH4ZAM into tools/
#   make dc-clean                    remove build/dc/ and build/dc-check/

BASE := $(shell cat BASE)

.PHONY: match verify split check gates shift need-gdi disc shift-disc progress hooks \
        dc dc-disc dc-check dc-verify dc-toolchain dc-clean
# No built-in suffix rules.
.SUFFIXES:

match:
	bash build.sh

verify:
	sha256sum -c SHA256SUMS

split: verify
	python3 tools/1-2-baseline/split_asm.py orig/1ST_READ.BIN $(BASE) functions.txt .

check:
	@if [ -f orig/1ST_READ.BIN ]; then \
	  python3 tools/1-2-baseline/make_inventory.py orig/1ST_READ.BIN $(BASE) --check; \
	fi
	python3 tools/matching/consistency.py
	@if [ -f orig/1ST_READ.BIN ]; then \
	  python3 tools/matching/retcheck.py; \
	fi
	python3 -m unittest tools/tests/test_dc_gcc_port.py

gates: match
	bash tools/matching/run_gates.sh

SHIFT_KEPT := tools/8-build/shift_kept.txt

shift: match
	python3 tools/8-build/symbolize_asm_ptrs.py --out build/shift --kept $(SHIFT_KEPT)
	python3 tools/8-build/shift_verify.py --out build/shift --asm-override build/shift/obj --kept $(SHIFT_KEPT) --strict

# The disc targets only read GDI; they write a full copy of the disc under build/.
need-gdi:
	@test -f "$(GDI)" || { echo 'usage: make disc|shift-disc GDI="your disc.gdi"'; exit 1; }

disc: need-gdi match
	rm -rf build/disc
	python3 tools/8-build/disc_patch.py "$(GDI)" build/disc 1ST_READ.BIN=build/out.bin

shift-disc: need-gdi shift
	rm -rf build/disc-shifted
	python3 tools/8-build/build_shifted_boot.py --shift 0x20 --out build/shift --gdi "$(GDI)" --disc-out build/disc-shifted

progress:
	python3 tools/progress.py

hooks:
	git config core.hooksPath .githooks

# dc/Makefile takes GDI, SH_ELF, SH4ZAM, JOBS, RETAIL_UNITS and VERIFY_FLAGS from the command line as they are.
JOBS ?= 4
DC_MAKE = $(MAKE) -f dc/Makefile --no-print-directory $(if $(filter -j%,$(MAKEFLAGS)),,-j$(JOBS))

dc:
	$(DC_MAKE) dc-bin

dc-disc:
	@test -f "$(GDI)" || { echo 'usage: make dc-disc GDI="your disc.gdi"'; exit 1; }
	$(DC_MAKE) $@

dc-check dc-verify:
	$(DC_MAKE) $@

dc-toolchain:
	$(DC_MAKE) toolchain

dc-clean:
	$(DC_MAKE) clean
