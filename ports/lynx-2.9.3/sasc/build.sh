#!/usr/bin/env bash
# Generate the Workbench project. The final compiler and linker run on AmigaOS.
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
out=${1:-"$here/../../../build-gcc/release/SASC"}
mkdir -p "$out"
out=$(realpath "$out")
export BUILD_COMMIT=${BUILD_COMMIT:-$(git -C "$here" rev-parse --short=7 HEAD)}
export DOWNLOADS=${DOWNLOADS:-"$out/downloads"}
# Use an isolated staging build. The project needs the IEEE source tree,
# generated headers and object list, never the INT1 distribution executable.
stage=$(mktemp -d "$out/stage.XXXXXX")
ALYNX_BENCH=0 ALYNX_CPU=68000 ALYNX_INTEGER=0 sh "$here/../68k/build.sh" "$stage"
python3 "$here/prepare.py" "$stage"/work.* "$stage/ALynx-SASC"
archive="$out/ALynx-SASC-$BUILD_COMMIT.zip"
mv "$stage/ALynx-SASC.zip" "$archive"
printf 'SAS/C project: %s\nZIP: %s\n' "$stage/ALynx-SASC" "$archive"
