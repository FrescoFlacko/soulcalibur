#!/usr/bin/env bash
# Rebuild orig/1ST_READ.BIN from asm/ and the matching C units in src/, and check it against the original.
# Runs the SDK's Hitachi tools (asmsh, lnk, elf2bin) under wibo, in a Linux container by default.
#   bash build.sh            (SDK_PATH from .env, or set it in the environment; see .env.example)
# SDK_PATH can be any SDK layout: the tools are found by name (asmsh.exe) anywhere under it.
# Docker is the default (any OS). DC_LOCAL=1 is opt-in for Linux x86_64 without Docker: it runs
# wibo from your PATH (wibo does not run on macOS or Windows).
# USE_KODACHI=1 (or KODACHI_DIR=/path/to/kodachi) is opt-in for native Linux builds of the same Hitachi tools:
# no SDK, wibo or Docker (tools/kodachi_build.py). USE_KODACHI=0 turns it off.
set -euo pipefail
cd "$(dirname "$0")"
KODACHI=
if [ "${USE_KODACHI:-}" = 1 ] || { [ -n "${KODACHI_DIR:-}" ] && [ "${USE_KODACHI:-1}" != 0 ]; }; then
  KODACHI="${KODACHI_DIR:-$HOME/kodachi}"
  [ -d "$KODACHI/build" ] || { echo "[ERROR] no Kodachi build at $KODACHI/build: set KODACHI_DIR=/path/to/kodachi"; exit 1; }
fi
if [ -z "$KODACHI" ]; then
# shellcheck disable=SC1091
[ -z "${SDK_PATH:-}" ] && [ -f .env ] && . ./.env
[ -n "${SDK_PATH:-}" ] || { echo "[ERROR] no SDK_PATH: put SDK_PATH=\"/path/to/your Katana SDK\" in $PWD/.env (or export it)"; exit 1; }
SDK_PATH="$(cd "$SDK_PATH" && pwd)"
ASMSH="$(find "$SDK_PATH" -iname asmsh.exe -print -quit)"
[ -n "$ASMSH" ] || { echo "[ERROR] no asmsh.exe under $SDK_PATH: not a Katana SDK with the Hitachi tools"; exit 1; }
TOOLS_REL="${ASMSH#"$SDK_PATH"/}"; TOOLS_REL="${TOOLS_REL%/*}"
for t in lnk elf2bin shc; do
  [ -n "$(find "$SDK_PATH/$TOOLS_REL" -maxdepth 1 -iname "$t.exe" -print -quit)" ] || { echo "[ERROR] $t.exe missing next to asmsh.exe in $SDK_PATH/$TOOLS_REL"; exit 1; }
done
fi
BASE="$(cat BASE)"
mkdir -p build/obj
# C units (src/**/*.c, any folder under src/, starting with /* @unit <start>-<end> [@data <dstart>-<dend>] [@fill <pattern>[:<tail-pattern>]] [@poolalign <n>] [@shc <release>] [shc options] */)
# replace the asm files in their range(s); a unit is named by its file stem (two .c files with
# one stem anywhere under src/ stop the build). build/unit_sources.txt: "<name> <path>" per unit.
# Names functions.txt already exports from asm/ are left out: a second definition would override them.
# symbols.txt gives the linker the addresses of globals they (or the headers in include/ and src/) use that no file defines.
# A unit counts every identifier in it; a header only its code outside comments and extern declarations
# (tools/linkdefs.py), and a header type,
# tag, enumerator or macro named like a symbols.txt global stops the build.
python3 tools/1-2-baseline/units.py --sources > build/unit_sources.txt
{
  printf '%s\n' elf "start P($BASE)" "output build\\out.elf"
  python3 tools/1-2-baseline/units.py objects.txt | while read -r o; do printf 'input %s\n' "$o"; done
  { find include src -name '*.h' -type f 2>/dev/null || true; } > build/c_header_files.txt
  { cut -d' ' -f2- build/unit_sources.txt; cat build/c_header_files.txt; } > build/c_ident_files.txt
  if [ -s build/c_ident_files.txt ]; then
    { cut -d' ' -f2- build/unit_sources.txt | tr '\n' '\0' | xargs -0 grep -hoE '[A-Za-z_][A-Za-z0-9_]*' /dev/null || true
      tr '\n' '\0' < build/c_header_files.txt | xargs -0 python3 tools/linkdefs.py --symbols symbols.txt
    } | sort -u > build/c_idents.txt
    [ -f symbols.txt ] && awk 'FILENAME==ARGV[1]{u[$1]=1; next} FILENAME==ARGV[2]{x[$4]=1; next} !/^#/ && NF==2 && ($2 in u) && !($2 in x) {printf "define _%s(%s)\n", $2, $1}' build/c_idents.txt functions.txt symbols.txt
  fi
  printf '%s\n' exit
} > build/link.sub
python3 tools/1-2-baseline/units.py --units > build/units.txt

# The steps, run with $T = the tools folder and the repo as the working directory.
STEPS='
  set -e
  tool() { find "$T" -maxdepth 1 -iname "$1.exe" -print -quit; }
  run_wibo() {
    local log=$1 allowed=$2 output=$3 status=0
    shift 3
    if [ -f tools/retry_wibo.sh ]; then
      WIBO_RETRY_OUTPUTS="$output" sh tools/retry_wibo.sh "$log" "$allowed" wibo "$@" || status=$?
    else
      # Minimal build-cache fixtures do not copy the retry helper.
      rm -f -- "$output" || return
      wibo "$@" >"$log" 2>&1 || status=$?
      if [ "$status" -ne 0 ]; then rm -f -- "$output" || return; fi
    fi
    if [ "$status" -ne 0 ]; then return "$status"; fi
    if [ ! -f "$output" ]; then
      echo "wibo succeeded without producing $output" >>"$log"
      return 1
    fi
  }
  ASM_WARNINGS="816|817|874|875"
  assemble() {
    local o="build/obj/${1%.src}.obj"
    run_wibo "$o.log" "$ASM_WARNINGS" "$o" "$ASMSH_EXE" "asm\\$1" -object="build\\obj\\${1%.src}.obj" -cpu=sh4 -endian=little \
      || { cat "$o.log"; return 1; }
    rm -f "$o.log"
  }
  export -f run_wibo assemble
  export ASM_WARNINGS
  ASMSH_EXE="$(tool asmsh)"; export ASMSH_EXE
  while read -r f; do
    o="build/obj/${f%.src}.obj"
    if [ ! -f "$o" ] || [ "asm/$f" -nt "$o" ]; then printf "%s\n" "$f"; fi
  done < objects.txt > build/asm-todo.txt
  echo "assembling $(wc -l < build/asm-todo.txt | tr -d " ") of $(wc -l < objects.txt | tr -d " ") asm files"
  xargs -r -P "${DC_JOBS:-8}" -n 1 bash -c "assemble \"\$0\"" < build/asm-todo.txt || exit 1
  # C units: one content-hash plan, then compile only invalidated rows. The
  # flags below feed BOTH the compiler/assembler and their cache fingerprints.
  C_MODE="-code=asm"
  # Headers: include/ first, then src/ (one comma-separated -include: SHC keeps only the last of two).
  C_FLAGS="-cpu=sh4 -endian=little -fpu=single -division=cpu -round=nearest -pic=0 -macsave=0 -optimize=1 -extra=a=800 -size -string=const -section=p=P,c=C,d=D,b=B -include=include,src"
  ASM_FLAGS="-cpu=sh4 -endian=little"
  SHC="$(tool shc)"; C_ASMSH="$(tool asmsh)"
  python3 tools/buildcache.py plan --units build/units.txt --plan build/c-plan.json \
    --compiler "$SHC" --assembler "$C_ASMSH" --include-dir "$T" \
    --flags="$C_MODE $C_FLAGS" --asm-flags="$ASM_FLAGS" > build/c-todo.txt
  mkdir -p build/tmp
  declare -A unit_src=()
  while read -r name path; do unit_src[$name]=$path; done < build/unit_sources.txt
  while read -r name start end dstart dend fill poolalign opts; do
    [ -n "$name" ] || continue
    src_c="${unit_src[$name]:-}"
    [ -n "$src_c" ] || { echo "[ERROR] C unit $name: no source in build/unit_sources.txt"; exit 1; }
    win_c="${src_c//\//\\}"
    o="build/obj/c_$name.obj"
    # A successful tool exit without a fresh output must not bless an older
    # assembly/object with the new input stamp.
    rm -f "$o" "build/obj/c_$name.s" "build/obj/c_${name}_f.s"
    if [ "$dstart" != - ]; then
      rm -f "build/obj/c_${name}_data.s" "build/obj/c_${name}_data.obj"
    fi
    unit_shc="$SHC"; unit_tw="$TW"
    tag=
    case "$opts" in
      "@shc "*)
        read -r marker tag opts <<< "$opts"
        unit_shc="$(python3 tools/1-2-baseline/units.py --compiler "$tag")"
        unit_tw="Z:$(printf "%s" "${unit_shc%/*}" | tr / "\134")"
        ;;
    esac
    has_goptimize=0
    case " $opts " in *" -goptimize "*) has_goptimize=1 ;; esac
    # units.py resolves defaults against the unit options; the gates use the same function.
    mapfile -t eff_flags < <(python3 tools/1-2-baseline/units.py --flags "${tag:--}" $C_FLAGS $opts)
    [ "${#eff_flags[@]}" -gt 0 ] || { echo "[ERROR] C unit $name: no compiler flags"; exit 1; }
    shc_warnings=
    if [ "$has_goptimize" = 1 ]; then
      # SHCPRM silently clears -goptimize whenever -code=asm is active; emit machinecode .obj directly.
      shc_args=("$win_c" "-code=machinecode" "-object=build\\obj\\c_$name.obj" "${eff_flags[@]}")
      if [ -n "$tag" ]; then
        printf "%s\n" "${shc_args[@]}" > build/c_shc.sub
        shc_args=("-subcommand=build\\c_shc.sub")
      fi
      SHC_LIB="$unit_tw" SHC_INC="$unit_tw" SHC_TMP="$TMPW" \
        run_wibo build/shc.log "$shc_warnings" "$o" "$unit_shc" "${shc_args[@]}" \
        || { cat build/shc.log; exit 1; }
    else
      shc_args=("$win_c" "$C_MODE" "-object=build\\obj\\c_$name.s" "${eff_flags[@]}")
      if [ -n "$tag" ]; then
        # SHC 5.0 has a smaller command parameter buffer than Release08.
        printf "%s\n" "${shc_args[@]}" > build/c_shc.sub
        shc_args=("-subcommand=build\\c_shc.sub")
      fi
      SHC_LIB="$unit_tw" SHC_INC="$unit_tw" SHC_TMP="$TMPW" \
        run_wibo build/shc.log "$shc_warnings" "build/obj/c_$name.s" "$unit_shc" "${shc_args[@]}" \
        || { cat build/shc.log; exit 1; }
      # code at <start>-<end>; with @data, the constant data (C section) as its own piece at <dstart>-<dend>
      bss="$(python3 tools/1-2-baseline/units.py --bss "$src_c")"
      patch="$(python3 tools/1-2-baseline/units.py --patch "$src_c")"
      if [ "$dstart" = - ]; then
        python3 tools/1-2-baseline/fill.py "build/obj/c_$name.s" "build/obj/c_${name}_f.s" "$start" "$end" "--fill=$fill" "--pool-align=$poolalign" "--bss=$bss" "--patch=$patch" || exit 1
      else
        python3 tools/1-2-baseline/fill.py "build/obj/c_$name.s" "build/obj/c_${name}_f.s" "$start" "$end" \
          "build/obj/c_${name}_data.s" "$dstart" "$dend" "$name" "--fill=$fill" "--pool-align=$poolalign" "--bss=$bss" "--patch=$patch" || exit 1
        run_wibo build/asm.log "$ASM_WARNINGS" "build/obj/c_${name}_data.obj" "$C_ASMSH" "build\\obj\\c_${name}_data.s" -object="build\\obj\\c_${name}_data.obj" $ASM_FLAGS \
          || { cat build/asm.log; exit 1; }
      fi
      run_wibo build/asm.log "$ASM_WARNINGS" "$o" "$C_ASMSH" "build\\obj\\c_${name}_f.s" -object="build\\obj\\c_$name.obj" $ASM_FLAGS \
        || { cat build/asm.log; exit 1; }
    fi
    echo "  compiled C unit $name"
  done < build/c-todo.txt
  # No failed compile/fill/assembly may publish a stamp. Recheck inputs before
  # binding the completed objects to their plan; keep linking/comparison fresh.
  python3 tools/buildcache.py record --plan build/c-plan.json
  echo "linking"
  run_wibo build/link.log "" build/out.elf "$(tool lnk)" -subcommand=build\\link.sub || { tr -d "\r" < build/link.log | grep -v "^: input" | tail -20; exit 1; }
  # lnk exits 0 with an unresolved symbol (it is only a warning): the call would go to address 0.
  if grep -qi "UNDEFINED" build/link.log; then tr -d "\r" < build/link.log | grep -i "UNDEFINED"; exit 1; fi
  run_wibo build/elf2bin.log "" build/out.bin "$(tool elf2bin)" -s "$B" build\\out.elf || { cat build/elf2bin.log; exit 1; }
'
if [ -n "$KODACHI" ]; then
  python3 tools/kodachi_build.py --kodachi "$KODACHI"
elif [ "${DC_LOCAL:-0}" = 1 ]; then
  command -v wibo >/dev/null || { echo "[ERROR] DC_LOCAL=1 needs wibo on PATH (github.com/decompals/wibo, Linux x86_64)"; exit 1; }
  TW="Z:$(printf '%s' "$SDK_PATH/$TOOLS_REL" | tr / '\\')"     # wibo maps Z:\ to /
  TMPW="Z:$(printf '%s' "$PWD/build/tmp" | tr / '\\')"
  T="$SDK_PATH/$TOOLS_REL" TW="$TW" TMPW="$TMPW" B="$BASE" bash -c "$STEPS" </dev/null
else
  . tools/docker_check.sh
  docker_ready tools/tools-image || exit 1      # builds the dc-tools image (wibo) on first use
  IMAGE="${DC_TOOLS_IMAGE:-dc-tools}"
  TW="Z:$(printf '%s' "/sdk/$TOOLS_REL" | tr / '\\')"
  compiler_mounts=()
  for tag in $(awk '$8 == "@shc" {print $9}' build/units.txt | sort -u); do
    compiler="$(python3 tools/1-2-baseline/units.py --compiler "$tag")"
    folder="${compiler%/*}"
    compiler_mounts+=(-v "$folder:$folder:ro")
  done
  DC_SDK_ROOT_HOST="${DC_SDK_ROOT:-$HOME/sdk}"
  docker run --rm "${compiler_mounts[@]}" -v "$SDK_PATH":/sdk:ro -v "$PWD":/app -w /app -e T="/sdk/$TOOLS_REL" -e TW="$TW" -e 'TMPW=Z:\app\build\tmp' -e B="$BASE" \
    -e "DC_SDK_ROOT=$DC_SDK_ROOT_HOST" -e "DC_JOBS=${DC_JOBS:-}" \
    -e "HUNG=${HUNG:-}" -e "GRACE=${GRACE:-}" -e "RETRIES=${RETRIES:-}" \
    -e "WIBO_HUNG=${WIBO_HUNG:-}" -e "WIBO_GRACE=${WIBO_GRACE:-}" -e "WIBO_RETRIES=${WIBO_RETRIES:-}" \
    "$IMAGE" bash -c "$STEPS" </dev/null
fi
if cmp -s build/out.bin orig/1ST_READ.BIN; then
  echo "MATCH: build/out.bin is byte-identical to orig/1ST_READ.BIN"
else
  echo "DIFFERS: build/out.bin vs orig/1ST_READ.BIN (expected if you changed the game; a failure if you did not)"
  cmp build/out.bin orig/1ST_READ.BIN | head -1 || true
  [ "${DC_EXPECT_CHANGES:-0}" = 1 ] || exit 1
fi
