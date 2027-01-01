#!/bin/sh
set -eu

port_dir=$(CDPATH= cd -- "$(dirname -- "$0")/.." && pwd)
build_root=${1:-build-gcc/lynx293}
build_cc=${BUILD_CC:-gcc}
jobs=${JOBS:-4}
ROOT=$(CDPATH= cd -- "$port_dir/../.." && pwd)
PORT="$port_dir"
: "${AMISSL_SDK:?Set AMISSL_SDK to the AmiSSL 6.2 Developer directory}"
AMISSL_SDK=$(CDPATH= cd -- "$AMISSL_SDK" && pwd)
export AMISSL_SDK
test -f "$AMISSL_SDK/include/proto/amissl.h"
commit=${BUILD_COMMIT:-$(git -C "$ROOT" rev-parse --short=7 HEAD)}
date=${BUILD_DATE:-$(TZ=Europe/Berlin date +%F)}
export LC_ALL=C

for tool in "$build_cc" m68k-amigaos-gcc m68k-amigaos-gcc-ar m68k-amigaos-gcc-ranlib m68k-amigaos-strip curl sha256sum make tar patch lha python3 zip; do
    command -v "$tool" >/dev/null || { echo "Missing tool: $tool" >&2; exit 1; }
done

mkdir -p "$build_root"
build_root=$(CDPATH= cd -- "$build_root" && pwd)
downloads=${DOWNLOADS:-"$build_root/downloads"}
mkdir -p "$downloads"
downloads=$(CDPATH= cd -- "$downloads" && pwd)
work=$(mktemp -d "$build_root/work.XXXXXX")
echo "Build directory: $work"

fetch() {
    filename=${1##*/}
    if [ ! -f "$downloads/$filename" ]; then
        curl --fail --location --silent --show-error "$1" -o "$work/$filename"
        (cd "$work" && echo "$2  $filename" | sha256sum -c -)
        mv "$work/$filename" "$downloads/$filename"
    fi
    (cd "$downloads" && echo "$2  $filename" | sha256sum -c -)
    case "$filename" in
        *.lha) (cd "$work" && lha xq "$downloads/$filename" 'xfd_Developer/Include/C/*') ;;
        *) tar -xf "$downloads/$filename" -C "$work" ;;
    esac
}

fetch https://invisible-island.net/archives/lynx/tarballs/lynx2.9.3.tar.bz2 \
    174b7f2866a60f3247ba75f5c7dbb10b124aede4a1359312de15f3bfebd2050f

# MD4C is statically linked. No runtime library or external viewer required.
fetch https://codeload.github.com/mity/md4c/tar.gz/refs/tags/v0.6.0 \
    4d151298125a81da3b2efa2e0eed8bdb7a9318569804e4fa4d7a2375ab83ef70

# Only the SDK headers are used. The runtime remains optional.
fetch https://aminet.net/util/pack/xfdmaster_dev.lha \
    0edea300a9d3cec6367dcb0d2db47e4756e23e88e67046d0e680ab8486dcf554

patch -d "$work/lynx2.9.3" -p1 < "$port_dir/amiga-clib2.patch"

WORK="$work"
patch -d "$WORK/lynx2.9.3" -p1 < "$PORT/amiga-amissl.patch"
cp "$PORT/amiga_tls.inc" "$WORK/lynx2.9.3/WWW/Library/Implementation/"
cd "$ROOT"
for f in HTAmigaGuide.c HTAmigaGuide.h HTAutoDoc.c; do
    cp "src_alynx/WWW/Library/lala/$f" "$WORK/lynx2.9.3/src/"
done
patch -d "$WORK/lynx2.9.3" -p1 < "$PORT/intuition.patch"
patch -d "$WORK/lynx2.9.3" -p1 < "$PORT/network.patch"
patch -d "$WORK/lynx2.9.3" -p1 < "$PORT/xfd.patch"
patch -d "$WORK/lynx2.9.3" -p1 < "$PORT/guide-charset.patch"
patch -d "$WORK/lynx2.9.3" -p1 < "$PORT/markdown.patch"
patch -d "$WORK/lynx2.9.3" -p1 < "$PORT/cpu.patch"
patch -d "$WORK/lynx2.9.3" -p1 < "$PORT/usability.patch"
patch --batch --fuzz=0 -d "$WORK/lynx2.9.3" -p1 < "$PORT/local-reader.patch"
case "${ALYNX_INTEGER:-1}" in
    1) patch --batch --fuzz=0 -d "$WORK/lynx2.9.3" -p1 < "$PORT/integer.patch"
       python3 "$ROOT/tests/alynx/check_integer.py" "$WORK/lynx2.9.3" "$build_cc"
       mathlib=; arithmetic=integer ;;
    0) mathlib=-lm; arithmetic=float ;;
    *) echo "ALYNX_INTEGER must be 0 or 1" >&2; exit 1 ;;
esac
cp "$PORT/HTMarkdown.c" "$WORK/lynx2.9.3/src/"
mkdir "$WORK/lynx" "$WORK/include"
cp "$WORK/md4c-0.6.0/src/"*.h "$WORK/include/"
cp gcc/alynx_version.h "$PORT/include/curses.h" src_alynx/src/LYWebSearch.h "$WORK/include/"
# Keep the front end, document readers, Lynx and linked runtime on one CPU baseline.
cpu=${ALYNX_CPU:-68000}
case "$cpu" in
    68000) flags="-mcrt=clib2 -m68000 -msoft-float" ;;
    68020) flags="-mcrt=clib2 -m68020 -mtune=68020 -msoft-float" ;;
    68060) flags="-mcrt=clib2 -m68060 -mtune=68060 -msoft-float" ;;
    *) echo "ALYNX_CPU must be 68000, 68020 or 68060" >&2; exit 1 ;;
esac
ui=src_curses
bench_cpp=
if [ "${ALYNX_BENCH:-0}" = 1 ]; then
    ui="$WORK/bench-ui"
    bench_cpp="-I$WORK/include"
    cp -R src_curses "$ui"
    BENCH_ARITHMETIC=$arithmetic python3 "$PORT/bench03/install.py" "$WORK/lynx2.9.3/src" "$ui" "$WORK/include" "$WORK/original" "$cpu"
fi
# Keep Intuition/Curses, the Amiga version tag and the network exit hook
# out of LTO. See optimization.md for the failures and measurements.
make -j"$jobs" -f Makefile.gcc -f - CPU="$cpu" C="$ui" BUILD="$WORK/ui" \
    BUILD_COMMIT="$commit" BUILD_DATE="$date" \
    BUILD_BRANCH="$(git -C "$ROOT" branch --show-current 2>/dev/null || echo unknown)" \
    CPPFLAGS="-DALYNX_68K_RELEASE -DALYNX_DOC_STYLES $bench_cpp -I$PORT -I$ROOT/src_curses -I$ROOT/gcc -I$ROOT/src_alynx/src -I$WORK/ui/include -include $PORT/native_compat.h" \
    CFLAGS="$flags -std=gnu89 -fcommon -Os -fno-strict-aliasing -Werror=implicit-function-declaration -Werror=int-conversion -Werror=incompatible-pointer-types" \
    "$WORK/ui/libcurses-alynx.a" "$WORK/ui/amms-disabled.o" "$WORK/ui/browser/LYWebSearch.o" <<'EOF'
$(BUILD)/amms-disabled.o $(BUILD)/browser/LYWebSearch.o: private override CFLAGS += -flto
EOF
m68k-amigaos-gcc $flags -Os -I"$WORK/ui/include" -Igcc -DALYNX_68K_RELEASE -c "$PORT/native_io.c" -o "$WORK/ui/native_io.o"
m68k-amigaos-gcc $flags -Os -Wall -c "$PORT/native_network.c" -o "$WORK/ui/native_network.o"
m68k-amigaos-gcc $flags -Os -flto -Wall -I"$WORK/xfd_Developer/Include/C" -c "$PORT/native_xfd.c" -o "$WORK/ui/native_xfd.o"
for unit in md4c md4c-html entity; do
    m68k-amigaos-gcc $flags -Os -flto -std=gnu99 -fno-strict-aliasing \
        -c "$WORK/md4c-0.6.0/src/$unit.c" -o "$WORK/ui/$unit.o"
done
cd "$WORK/lynx"
export LC_ALL=C
cf_cv_have_utmp=no ac_cv_func_initscr=yes ac_cv_func_cbreak=yes ac_cv_func_napms=yes \
AR=m68k-amigaos-gcc-ar RANLIB=m68k-amigaos-gcc-ranlib \
CC=m68k-amigaos-gcc CPPFLAGS="-I$WORK/include -I$ROOT/src_curses" CFLAGS="$flags -Os -DNOSIGHUP -DNOUSERS -DNO_GROUPS -fno-strict-aliasing" LDFLAGS="$flags" LIBS='-lunix -lnet -lm' \
 ../lynx2.9.3/configure --build="$("$build_cc" -dumpmachine)" --host=m68k-amigaos --with-build-cc="$build_cc" \
 --with-screen=curses --disable-color-style --disable-nls \
 --with-cfg-file=/PROGDIR/lynx.cfg --disable-scrollbar --disable-prettysrc \
 --without-ssl --without-gnutls --disable-ipv6 --without-zlib --without-bzlib \
 --without-brotli --disable-sessions --disable-dired --disable-news >configure.out 2>&1 || { tail -30 configure.out; exit 1; }
sed -i "/^CPPFLAGS[[:space:]]*=/s|$| -I$AMISSL_SDK/include -DALYNX_68K_RELEASE -DALYNX_AMISSL -DUSE_OPENSSL_INCL -DUSE_SSL -I$PORT|" makefile

# Cross configure discovers executables on the build host. Never treat
# them as Amiga volumes or advertise external decompressors over HTTP.
sed -i -e '/^#define [A-Z0-9_]*_PATH[[:space:]].*"\/usr\//d' \
       -e '/^#define MIME_LIBDIR /d' lynx_cfg.h
cat >> lynx_cfg.h <<'EOF'
#define LYNX_CFG_PATH "/PROGDIR"
#define MIME_LIBDIR "/PROGDIR/"
#undef HAVE_TTYNAME
#define HAVE_CBREAK 1
#define HAVE_KEYPAD 1
#define FANCY_CURSES 1
#define HAVE_NAPMS 1
#define ALYNX_293 1
EOF
sed -i "/^LIBS[[:space:]]*=/c\\LIBS = $WORK/ui/native_network.o $WORK/ui/native_xfd.o $WORK/ui/native_io.o $WORK/ui/browser/LYWebSearch.o $WORK/ui/libcurses-alynx.a $WORK/ui/amms-disabled.o $WORK/ui/md4c-html.o $WORK/ui/md4c.o $WORK/ui/entity.o -lunix -lnet $mathlib" makefile
# Apply LTO only to target code after configure has run its feature tests.
# Lynx passes CFLAGS and LY_CFLAGS on recursive make command lines.
cat >> makefile <<EOF
CFLAGS += -flto
LDFLAGS += -Os -flto=$jobs
EOF
cat >> src/makefile <<'EOF'
HTML.o GridText.o UCAux.o: private override CFLAGS := $(filter-out -Os -flto,$(CFLAGS)) -O2
# Link the fixed Amiga libraries once. Upstream plink.sh probes them by relinking.
LINK = $(CC) $(CFLAGS)
EOF
cat >> WWW/Library/Implementation/makefile <<'EOF'
SGML.o HTChunk.o: private override LY_CFLAGS := $(filter-out -Os -flto,$(LY_CFLAGS)) -O2
EOF
make -j"$jobs"

pkg="$work/ALynx"
docs="$pkg/Docs"
licenses="$pkg/Licenses"
mkdir -p "$docs/lynx_help" "$licenses" "$pkg/Tests"
cp "$PORT/Docs/Compilers.md" "$PORT/START-HERE.txt" "$ROOT/version.md" "$docs/"
m68k-amigaos-strip lynx -o "$pkg/ALynx"
cp "$PORT/lynx_bookmarks.html" "$PORT/lynx.cfg" "$PORT/ALynx.guide" "$pkg/"
cp "$PORT/tests/"* "$pkg/Tests/"
sed -i 's|(version.md)|(../Docs/version.md)|g' "$pkg/Tests/TestMarkdown.md"
python3 "$PORT/68k/guide_html.py" "$pkg/ALynx.guide" "$docs/ALynx-Guide.html"
cp "$ROOT/COPYING" "$ROOT/LICENSE-CURSES.md" "$licenses/"
sed -e 's|src_alynx/distr/ALynx/about_lynx/COPYHEADER|Lynx-COPYHEADER|' \
    -e 's|src_alynx/WWW/Copyright.txt|WWW-Copyright.txt|' "$ROOT/LICENSES.md" > "$licenses/LICENSES.md"
cp "$WORK/md4c-0.6.0/LICENSE.md" "$licenses/MD4C-LICENSE.txt"
sed -E "s|\]\(([[:alnum:]/._-]+\.md(#[[:alnum:]_-]+)?)\)|](https://github.com/leifo/alynx2/blob/$commit/ports/lynx-2.9.3/\1)|g" \
    "$PORT/README.md" > "$docs/Lynx-2.9.3.md"
cp "$ROOT/src_alynx/WWW/Copyright.txt" "$licenses/WWW-Copyright.txt"
cp "$WORK/lynx2.9.3/COPYING" "$licenses/Lynx-COPYING"
cp "$WORK/lynx2.9.3/COPYHEADER" "$licenses/Lynx-COPYHEADER"
cp -R "$WORK/lynx2.9.3/lynx_help/"*.html "$WORK/lynx2.9.3/lynx_help/keystrokes" "$docs/lynx_help/"
# Point the upstream About page at the two packaged Lynx notices.
sed -i -e 's|href="COPYHEADER"|href="../../Licenses/Lynx-COPYHEADER"|g' \
    -e 's|href="COPYING"|href="../../Licenses/Lynx-COPYING"|g' "$docs/lynx_help/about_lynx.html"
sed -e 's/Lynx 2.5 User Guide/Lynx 2.9.3 User Guide/' \
    -e "/^<h1>/r $PORT/68k/help.html" \
    "$ROOT/src_alynx/distr/ALynx/lynx_help/alynx_help.html" > "$docs/lynx_help/alynx_help.html"
printf 'Build %s (%s)\nhttps://github.com/leifo/alynx2/tree/%s\n' "$commit" "$date" "$commit" > "$docs/BUILD.txt"

printf 'ALynx 2.0 RC1, Lynx 2.9.3\nCPU %s, %s, 16 KiB file reads\n' "$cpu" "$arithmetic" >> "$docs/BUILD.txt"
printf '%s\n' "$(m68k-amigaos-gcc --version | head -1)" \
    "$flags -Os, selective LTO" \
    "HTML GridText UCAux SGML HTChunk: -O2 without LTO" >> "$docs/BUILD.txt"
archive="ALynx-2.0-RC1-68k-$commit.zip"
if [ "${ALYNX_BENCH:-0}" = 1 ]; then
    echo "ALynx Bench 0.3 (requires separate Docs)" >> "$docs/BUILD.txt"
    archive="ALynx-Bench-0.3-$cpu-$arithmetic-$commit.zip"
elif [ "$cpu" != 68000 ] || [ "$arithmetic" != integer ]; then
    archive="ALynx-2-Lynx-2.9.3-Intuition-WinUAE-$cpu-$arithmetic-$commit.zip"
fi
(cd "$pkg" && zip -q -r "$work/$archive" .)
cp "$work/$archive" "$build_root/"
printf 'Distro: %s\nZIP: %s\n' "$pkg" "$build_root/$archive"
