#!/usr/bin/env bash
# Local Linux build. The host SDK and all staged source edits are disposable.
set -euo pipefail
export LC_ALL=C PYTHONDONTWRITEBYTECODE=1
here=$(cd "$(dirname "$0")" && pwd)
: "${DICE_LHA:?Set DICE_LHA to the DICE-nx-3.20.0.lha release}"
: "${NDK:?Set NDK to the extracted NDK 3.2 R4 root}"
lha_file=$(realpath "$DICE_LHA")
ndk=$(realpath "$NDK")
test -f "$ndk/Include_H/proto/dos.h"
test -f "$ndk/lib/amiga.lib"
echo "dbd5ab015522b3d17577d7815128b14e99d2c09109754115ff05b6fd03bb0dc4  $lha_file" | sha256sum -c -
out=$(realpath -m "${1:-build-gcc/dice}")
mkdir -p "$out"
build=$(mktemp -d "$out/build.XXXXXX")
echo "DICE build directory $build"
if [[ -n ${STAGE:-} ]]; then
    stage=$(realpath "$STAGE")
else
    bash "$here/../sasc/build.sh" "$build/input"
    stages=("$build"/input/stage.*/ALynx-SASC)
    stage=${stages[0]}
fi
test -f "$stage/SMakefile"
# Keep paths short for the original DICE host tools.
tmp=$(mktemp -d /tmp/alxd.XXXXXX)
trap 'rm -rf "$tmp"' EXIT
cd "$tmp"
lha xq2 "$lha_file"
mv DICE-nx-3.20.0 sdk
cd sdk
patch -p1 < "$here/ieee.patch"
cp -R "$ndk/Include_H" include/amiga32
cp "$ndk/lib/amiga.lib" dlib/amiga32l.lib
mkdir -p "$tmp/obj"
make -j1 stage1a DTMP="$tmp/obj" > "$build/bootstrap.log" 2>&1 || {
    tail -30 "$build/bootstrap.log" >&2
    exit 1
}
export PATH="$PWD/bin1-bootstrap:$PATH"
export DINCLUDE="$PWD/include/" DLIB="$PWD/dlib/" DTMP="$tmp/obj/" DCCOPTS="-3.2 -//"
# The archive has an old generated ulib.def with absolute paths.
# Generate the missing large-model auto library from this release.
(
    cd lib
    sed -E -e "s_dtmp:_${DTMP}_" -e "s_dlib:_${DLIB}_" \
        -e "s_dinclude:_${DINCLUDE}_" lib.def > local.def
    lbmake -d local.def auto l nofp >> "$build/bootstrap.log" 2>&1
    test -s "$DLIB/autol.lib"
)
cp LICENSE "$build/DICE-nx.txt"
cd "$build"
python3 "$here/build.py" "$stage"
python3 "$here/verify.py" ALynxDICE --write
(cd ALynxDICE && sha256sum -c "$here/reference.sha256")
cp "$here/ReadMe" ALynxDICE/ReadMe
(cd ALynxDICE && find . -type f ! -name SHA256SUMS -print0 | sort -z | xargs -0 sha256sum > SHA256SUMS)
zip -qr ALynxLocal-DICE-nx-68000.zip ALynxDICE
unzip -tq ALynxLocal-DICE-nx-68000.zip
printf 'WinUAE kit  %s/ALynxLocal-DICE-nx-68000.zip\n' "$build"
