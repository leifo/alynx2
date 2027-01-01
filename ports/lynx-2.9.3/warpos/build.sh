#!/usr/bin/env bash
# Package the regular WarpOS browser, without benchmark instrumentation.
set -euo pipefail
export LC_ALL=C TZ=UTC
here=$(cd "$(dirname "$0")" && pwd)
root=$(cd "$here/../../.." && pwd)
BUILD_COMMIT=${BUILD_COMMIT:-$(git -C "$root" rev-parse --short=7 HEAD 2>/dev/null || echo unknown)}
SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$root" log -1 --format=%ct 2>/dev/null || date +%s)}
export BUILD_COMMIT SOURCE_DATE_EPOCH
out=${1:-"$root/build-warpos"}
mkdir -p "$out"
out=$(realpath "$out")
work=$(mktemp -d "$out/work.XXXXXX")
echo "Build directory: $work"
tools=$(realpath "${STORM:?}/warpos16")
bash "$here/compile.sh" browser "$work/browser"
cd "$work/browser"
cp "$here"/tests/{check.sh,check_paint.py,check_locale.py,emu.py,dump.py,nettest.py,startup.py} .
cp "$tools/alynx/load.py" "$tools/tests/ehf.py" .
pkg=ALynx-WOS
mkdir -p "$pkg/Notices"
cp ALynxPPC "$here"/{CheckPPC,ReadMe} \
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
cat >"$pkg/BUILD.txt" <<EOF
Build $BUILD_COMMIT ($(date -u -d "@$SOURCE_DATE_EPOCH" +%F))
https://github.com/leifo/alynx2/tree/$BUILD_COMMIT
ALynxPPC, WarpOS GCC 16.2.0 -mcpu=604 -O2 without LTO
Batched 68k renderer, 32 KiB file reads, HTTP/IPv4 only
EOF
(cd "$pkg" && sha256sum ALynxPPC >SHA256SUMS)
archive="ALynx-2-WarpOS-PPC-$BUILD_COMMIT.zip"
zip -qr "$work/$archive" "$pkg"
cp "$work/$archive" "$out/"
printf 'Distro: %s\nZIP: %s\n' "$PWD/$pkg" "$out/$archive"
