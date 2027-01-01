#!/usr/bin/env bash
# Two browsers and the SAS/C Workbench project. Comparison builds use bench03/ directly.
set -euo pipefail
port=$(cd "$(dirname "$0")" && pwd)
target=${1:-all}
out=${2:-"$port/../../build-gcc/release"}
case "$target" in
    68k) target=ALynx ;;
    ppc) target=ALynxPPC ;;
    sasc) target=SASC ;;
    ALynx|ALynxPPC|SASC|all) ;;
    *) echo "Usage: $0 [68k|ppc|sasc|all] [output-directory]" >&2; exit 2 ;;
esac
BUILD_COMMIT=${BUILD_COMMIT:-$(git -C "$port" rev-parse --short=7 HEAD 2>/dev/null || echo unknown)}
SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$port" log -1 --format=%ct 2>/dev/null || date +%s)}
export BUILD_COMMIT SOURCE_DATE_EPOCH
export BUILD_DATE=${BUILD_DATE:-$(date -u -d "@$SOURCE_DATE_EPOCH" +%F)}
mkdir -p "$out"
out=$(realpath "$out")
# Do not inherit settings from a previous benchmark session.
export ALYNX_BENCH=0 ALYNX_CPU=68000 ALYNX_INTEGER=1
if [[ $target != ALynxPPC ]]; then
    if [[ $(m68k-amigaos-gcc -dumpfullversion) != 16.2.1b ]]; then
        echo "For the ALynx profile use m68k-amigaos-gcc 16.2.1b (rc28)" >&2
        exit 1
    fi
fi
if [[ $target == ALynx || $target == all ]]; then
    sh "$port/68k/build.sh" "$out/ALynx"
fi
if [[ $target == all && -z ${DOWNLOADS:-} ]]; then
    export DOWNLOADS="$out/ALynx/downloads"
fi
if [[ $target == ALynxPPC || $target == all ]]; then
    bash "$port/warpos/build.sh" "$out/ALynxPPC"
fi
if [[ $target == SASC || $target == all ]]; then
    bash "$port/sasc/build.sh" "$out/SASC"
fi
