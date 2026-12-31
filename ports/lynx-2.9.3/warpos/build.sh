#!/usr/bin/env bash
# Build the archived Test 1 profiles under a new directory.
set -euo pipefail
export LC_ALL=C TZ=UTC
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
: "${STORM_CC1:?Set STORM_CC1 to the path to the powerpc-unknown-storm cc1}"
: "${WOS:?Set WOS to the vbcc targets/ppc-warpos directory}"
: "${NDK:?Set NDK to the ndk-include directory}"
export STORM_CC1=$(realpath "$STORM_CC1")
test -x "$STORM_CC1"
test -f "$WOS/lib/warpup.o"
test -f "$NDK/exec/types.h"
for tool in gcc vasmppc_std vlink python3 patch tar zip curl; do
    command -v "$tool" >/dev/null || { echo "Missing tool: $tool" >&2; exit 1; }
done
out=${1:-"$root/build-warpos"}
mkdir -- "$out"
ln -s "$(realpath "$WOS")" "$out/wos"
ln -s "$(realpath "$NDK")" "$out/ndk"
cp -R "$here"/{port,abi.py,patch.py,http.py,build,link,files,localfiles,SHA256SUMS} "$out/"
cp "$here"/tests/*.{py,sh,c} "$out/"
cd "$out"
trap 'echo "Build failed in $PWD. See stage.log, obj/*.log and link.log." >&2' ERR
python3 -B "$here/stage.py" >stage.log 2>&1
cp -R base ALynxSC12
python3 patch.py
chmod +x build
for PROFILE in local http; do
    export PROFILE
    # Match the two original LYMain.c build timestamps for the Test 1 hashes.
    if [ "$PROFILE" = http ]; then
        python3 http.py
        list=files
        export SOURCE_DATE_EPOCH=1798708759
    else
        list=localfiles
        export SOURCE_DATE_EPOCH=1798708751
    fi
    mkdir obj
    python3 abi.py >obj/abi.s
    vasmppc_std -quiet -m604 -Fhunk -o obj/abi.o obj/abi.s
    vasmppc_std -quiet -m604 -Fhunk -o obj/fp.o port/fp.s
    xargs -P"${JOBS:-4}" -n1 ./build <"$list"
    bash link
    if [ "$PROFILE" = local ]; then
        mv obj obj-local
        mv ALynxPPC ALynxLocalPPC
        mv local.map offline.map
    fi
done
pkg=ALynx-WOS
mkdir -p "$pkg/Notices"
cp ALynxPPC ALynxLocalPPC SHA256SUMS "$here"/{CheckPPC,ReadMe} \
    base/{lynx.cfg,Test*,example.html} "$root/version.md" "$pkg/"
mkdir -p "$pkg/lynx_help"
cp -R lynx2.9.3/lynx_help/*.html lynx2.9.3/lynx_help/keystrokes "$pkg/lynx_help/"
sed 's/Lynx 2.5 User Guide/Lynx 2.9.3 User Guide/' \
    "$root/src_alynx/distr/ALynx/lynx_help/alynx_help.html" >"$pkg/lynx_help/alynx_help.html"
cp "$root"/{COPYING,LICENSE-CURSES.md,LICENSES.md} "$pkg/Notices/"
cp "$root/src_alynx/WWW/Copyright.txt" "$pkg/Notices/WWW-Copyright.txt"
cp md4c-0.6.0/LICENSE.md "$pkg/Notices/MD4C-LICENSE.txt"
cp lynx2.9.3/COPYING "$pkg/Notices/Lynx-COPYING"
cp lynx2.9.3/COPYHEADER "$pkg/Notices/Lynx-COPYHEADER"
if ! sha256sum -c SHA256SUMS; then
    echo 'Build differs from Test 1. Recording actual checksums in the package.' >&2
    sha256sum ALynxPPC ALynxLocalPPC >"$pkg/SHA256SUMS"
fi
zip -qr ALynx-2-WarpOS-Test1.zip "$pkg"
echo "$PWD/ALynx-2-WarpOS-Test1.zip"
