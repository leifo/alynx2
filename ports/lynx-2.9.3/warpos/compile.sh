#!/usr/bin/env bash
# Share the CPU, ABI bridges and renderer between the browser and Bench 0.3.
set -euo pipefail
export LC_ALL=C TZ=UTC
port=$(cd "$(dirname "$0")" && pwd)
BUILD_COMMIT=${BUILD_COMMIT:-$(git -C "$port" rev-parse --short=7 HEAD)}
SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$port" log -1 --format=%ct)}
BUILD_BRANCH=$(git -C "$port" branch --show-current 2>/dev/null || true)
export BUILD_BRANCH=${BUILD_BRANCH:-unknown}
case "${1:-}" in
    browser)
        export PROFILE=http
        list="$port/files"
        ;;
    GCC16-O2|GCC16-O2-LTO|GCC16-Os-LTO|Storm295-O1)
        export PROFILE=local BENCH_PPC="$1"
        list="$port/localfiles"
        ;;
    *) echo "Invalid WarpOS target" >&2; exit 2 ;;
esac
ndk=$(realpath "${NDK:?Set NDK to ndk-include}")
wos=$(realpath "${WOS:?Set WOS to the vbcc targets/ppc-warpos directory}")
test -f "$ndk/exec/types.h" && test -f "$wos/lib/warpup.o" || {
    echo "Missing Amiga NDK or WarpOS runtime" >&2; exit 1
}
if [[ $1 != Storm295-O1 ]]; then
    tools=$(realpath "${STORM:?Set STORM to the StormGCC checkout}/warpos16")
    WARP_CC=$(realpath "${WARP_CC:-$STORM/build-warpos16/install/bin/powerpc-unknown-warpos-gcc}")
    export WARP_CC
    test "$("$WARP_CC" -dumpmachine)" = powerpc-unknown-warpos
    test "$("$WARP_CC" -dumpfullversion)" = 16.2.0
    test -f "$tools/alynx/compile.sh"
fi
mkdir -- "${2:?Give a new output directory}"
OUT=$(realpath "$2")
export BUILD_COMMIT SOURCE_DATE_EPOCH OUT
cd "$OUT"
ln -s "$ndk" ndk
ln -s "$wos" wos
mkdir obj include
cp -R "$port/port" .
python3 -B "$port/stage.py" >stage.log 2>&1 || { tail -20 stage.log; exit 1; }
cp -R base ALynxSC12
python3 -B "$port/patch.py"
if [[ $PROFILE == http ]]; then
    python3 -B "$port/http.py"
fi
python3 -B "$port/paint.py"
if [[ $PROFILE == local ]]; then
    python3 -B "$port/../bench03/install.py" ALynxSC12/src ALynxSC12/ui port original PPC
fi
python3 -B "$port/abi.py" >obj/abi.s
vasmppc_std -quiet -m604 -Fhunk -o obj/abi.o obj/abi.s
vasmm68k_mot -quiet -m68000 -Fhunk -o obj/paint68.o port/paint68.s
if [[ $1 == Storm295-O1 ]]; then
    : "${STORM_CC1:?Set STORM_CC1 for the old StormGCC control}"
    cp "$port/abi.py" .
    cat port/fp.s port/callback.s >obj/fp.s
    vasmppc_std -quiet -m604 -Fhunk -o obj/fp.o obj/fp.s
    xargs -P"${JOBS:-4}" -n1 bash "$port/build" <"$list"
    bash "$port/link"
    exit
fi
export WARP_LTO=0 WARP_OPT=-O2
case "$1" in
    browser|GCC16-O2) ;;
    GCC16-O2-LTO) WARP_LTO=1 ;;
    GCC16-Os-LTO) WARP_LTO=1; WARP_OPT=-Os ;;
    *) exit 2 ;;
esac
sed -i 's/StormGCC 2.95.2/GCC 16.2/' ALynxSC12/ui/native_ui.c
cp "$("$WARP_CC" -print-file-name=include)/stdarg.h" include/
vasmppc_std -quiet -m604 -Fhunk -o obj/callback.o port/callback.s
awk '$1 == ".globl" && $2 ~ /^wos_/ {print "_" substr($2,5), $2}' obj/abi.s >bridge.syms
grep -qx '_sprintf wos_sprintf' bridge.syms
if [[ $WARP_LTO == 1 ]]; then mkdir ir; fi
xargs -P"${JOBS:-4}" -n1 bash "$tools/alynx/compile.sh" <"$list"
if [[ $WARP_LTO == 1 ]]; then
    # The benchmark adds ReadEClock, whose stub addresses TimerBase via r2.
    sed 's/\.bss.AslBase)/.bss.AslBase .bss.TimerBase)/' "$tools/alynx/warpos-rel.ld" >bench.ld
    grep -q 'bss.TimerBase' bench.ld
    inputs=(ir/*.o)
    test "${#inputs[@]}" -eq 168
    # GNU ld hosts GCC's LTO plugin. vlink only sees native PPC code.
    "$WARP_CC" -v -specs="$tools/rel.specs" -flto="${JOBS:-5}" -fuse-linker-plugin \
        -r -flinker-output=nolto-rel -nostdlib -Wl,-x,-T,bench.ld \
        -save-temps=obj "$WARP_OPT" -mcpu=604 -ffreestanding -fno-builtin \
        -fno-ident -fno-strict-aliasing -fno-jump-tables -fno-unwind-tables \
        -fno-asynchronous-unwind-tables -fdata-sections "${inputs[@]}" \
        -o merged.o >lto.log 2>&1 || { tail -20 lto.log >&2; exit 1; }
    grep -q -- '-fwpa' lto.log
    grep -q -- '-fltrans' lto.log
    powerpc-linux-gnu-readelf -SW merged.o >merged.sections
    if grep -q '\.gnu\.lto_' merged.sections; then
        echo "Unexpected LTO sections in merged.o" >&2
        exit 1
    fi
    powerpc-linux-gnu-objcopy --redefine-syms=bridge.syms merged.o obj/browser.o
    objects=(obj/abi.o obj/paint68.o obj/callback.o obj/browser.o)
else
    objects=(obj/*.o)
    # One object per C unit plus ABI, callback and 68k drawing stubs.
    test "${#objects[@]}" -eq "$(( $(wc -l < "$list") + 3 ))"
fi
vlink -bamigaehf -s -Rstd -Bstatic -Cvbcc -mrel -nostdlib -Mlocal.map \
    wos/lib/warpup.o "${objects[@]}" -Lwos/lib -lamiga -lm -lvc wos/lib/x.o \
    -o ALynxPPC >link.log 2>&1 || { head -20 link.log >&2; exit 1; }
