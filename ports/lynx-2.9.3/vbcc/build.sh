#!/usr/bin/env bash
# Build the offline 0.3 reader. Always stage outside the source tree.
set -euo pipefail
export LC_ALL=C TZ=UTC
here=$(cd "$(dirname "$0")" && pwd)
warp=$here/../warpos
export CPU=${1:?expected 68000 or PPC}
case $CPU in
    68000) sdk=${VBCC_M68K:?set VBCC_M68K to the m68k-amigaos target} ;;
    PPC) sdk=${WOS:?set WOS to the ppc-warpos target} ;;
    *) exit 2 ;;
esac
export PROFILE=local BUILD_COMMIT=${BUILD_COMMIT:-$(git -C "$here" rev-parse --short=7 HEAD)}
export SOURCE_DATE_EPOCH=${SOURCE_DATE_EPOCH:-$(git -C "$here" log -1 --format=%ct)}
export BUILD_BRANCH=${BUILD_BRANCH:-alynx-vbcc}
mkdir "${2:?expected new build directory}"
ln -s "$(realpath "${NDK:?set NDK to ndk-include}")" "$2/ndk"
ln -s "$(realpath "$sdk")" "$2/sdk"
cd "$2"
mkdir obj
cp -R "$warp/port" .
# vbcc supplies __offsetof as a constant expression.
sed -i "/^#define __offsetof/d" port/wos.h
if [[ $CPU == 68000 ]]; then sed -i "/^#define/d" port/wos.h; fi
cat >>port/wos.h <<'EOF'
#include <stdio.h>
int fileno(FILE *);
int stricmp(const char *, const char *);
int strnicmp(const char *, const char *, unsigned long);
int putenv(const char *);
int onbreak(int (*)(void));
void chkabort(void);
int open(const char *, int, ...);
int close(int);
int read(int, void *, unsigned long);
int write(int, const void *, unsigned long);
EOF
stage=()
if [[ $CPU == 68000 ]]; then stage+=(--integer); fi
python3 -B "$warp/stage.py" "${stage[@]}" >stage.log 2>&1 || { tail -20 stage.log; exit 1; }
cp -R base ALynxSC12
python3 -B "$warp/patch.py"
if [[ $CPU == PPC ]]; then
    export BENCH_PPC=vbcc-mix
    python3 -B "$warp/paint.py"
    vasmppc_std -quiet -m604 -Fhunk -o obj/callback.o port/callback.s
    vasmm68k_mot -quiet -m68000 -Fhunk -o obj/paint68.o port/paint68.s
fi
python3 -B "$here/prepare.py" "$CPU"
python3 -B "$here/../bench03/install.py" ALynxSC12/src ALynxSC12/ui port original "$CPU" vbcc
bash "$here/compile.sh"
