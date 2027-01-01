#!/usr/bin/env bash
# WarpOS offline, batched Test 2 renderer. No writes in either checkout.
set -euo pipefail
export LC_ALL=C TZ=UTC PROFILE=local
here=$(cd "$(dirname "$0")" && pwd)
port=$(realpath "$here/../../warpos")
BUILD_COMMIT=${BUILD_COMMIT:-$(git -C "$here" rev-parse --short=7 HEAD)}
SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$here" log -1 --format=%ct)}
export BENCH_PPC=${1:-GCC16-O2}
mkdir -- "${2:?Give a new output directory}"
OUT=$(realpath "$2")
export BUILD_COMMIT SOURCE_DATE_EPOCH OUT
cd "$OUT"
ln -s "$(realpath "${NDK:?}")" ndk
ln -s "$(realpath "${WOS:?}")" wos
mkdir obj include
cp -R "$port/port" .
cp "$here"/paint{.h,.inc,68.s} port/
python3 -B "$port/stage.py" >stage.log 2>&1 || { tail -20 stage.log; exit 1; }
cp -R base ALynxSC12
python3 -B "$port/patch.py"
python3 -B "$here/paint.py"
python3 -B "$here/../install.py" ALynxSC12/src ALynxSC12/ui port original PPC
python3 -B "$port/abi.py" >obj/abi.s
vasmppc_std -quiet -m604 -Fhunk -o obj/abi.o obj/abi.s
vasmm68k_mot -quiet -m68000 -Fhunk -o obj/paint68.o port/paint68.s
if [[ $BENCH_PPC == Storm295-O1 ]]; then
    : "${STORM_CC1:?Set STORM_CC1 for the old StormGCC control}"
    cp "$port/abi.py" .
    cat port/fp.s "$here/callback.s" >obj/fp.s
    vasmppc_std -quiet -m604 -Fhunk -o obj/fp.o obj/fp.s
    xargs -P"${JOBS:-4}" -n1 bash "$port/build" <"$port/localfiles"
    bash "$port/link"
    exit
fi
tools=$(realpath "${STORM:?}/warpos16")
export WARP_CC=${WARP_CC:-$STORM/build-warpos16/install/bin/powerpc-unknown-warpos-gcc}
test "$("$WARP_CC" -dumpmachine)" = powerpc-unknown-warpos
test "$("$WARP_CC" -dumpfullversion)" = 16.2.0
export WARP_LTO=0 WARP_OPT=-O2
case "$BENCH_PPC" in
    GCC16-O2) ;;
    GCC16-O2-LTO) WARP_LTO=1 ;;
    GCC16-Os-LTO) WARP_LTO=1; WARP_OPT=-Os ;;
    *) exit 2 ;;
esac
sed -i 's/StormGCC 2.95.2/GCC 16.2/' ALynxSC12/ui/native_ui.c
cp "$("$WARP_CC" -print-file-name=include)/stdarg.h" include/
vasmppc_std -quiet -m604 -Fhunk -o obj/callback.o "$here/callback.s"
awk '$1 == ".globl" && $2 ~ /^wos_/ {print "_" substr($2,5), $2}' obj/abi.s >bridge.syms
grep -qx '_sprintf wos_sprintf' bridge.syms
mkdir ir
xargs -P"${JOBS:-4}" -n1 bash "$tools/alynx/compile.sh" <"$port/localfiles"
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
    test "${#objects[@]}" -eq 171
fi
vlink -bamigaehf -s -Rstd -Bstatic -Cvbcc -mrel -nostdlib -Mlocal.map \
    wos/lib/warpup.o "${objects[@]}" -Lwos/lib -lamiga -lm -lvc wos/lib/x.o \
    -o ALynxPPC >link.log 2>&1 || { head -20 link.log >&2; exit 1; }
