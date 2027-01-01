#!/usr/bin/env bash
set -euo pipefail
mkdir -p "$RUNNER_TEMP/warpos-sdk"
cd "$RUNNER_TEMP/warpos-sdk"
curl -fsSL --retry 3 -o wos.lha https://aminet.net/dev/c/vbcc_target_ppc-warpos.lha
curl -fsSL --retry 3 -o amiga.tar.xz \
  https://github.com/AmigaPorts/m68k-amigaos-gcc/releases/download/v16.2-rc29/m68k-amigaos-gcc-16.2-rc29-x86_64-linux.tar.xz
sha256sum --check <<'SUMS'
3c51b7b85fffcd81726dfeb3aa928a3f87aea4e09346143c32acac8879664183  wos.lha
8dfc9510f01e52cc020a5a86a86a52090ff94fe2484f70113f8b813819d78bc9  amiga.tar.xz
SUMS
tar -xJf amiga.tar.xz
./m68k-amigaos-gcc-16.2/bin/lha xq wos.lha
WOS="$PWD/vbcc_target_ppc-warpos/targets/ppc-warpos"
NDK="$PWD/m68k-amigaos-gcc-16.2/m68k-amigaos/ndk-include"
test -f "$WOS/lib/warpup.o"
test -f "$NDK/exec/types.h"
printf 'WOS=%s\nNDK=%s\n' "$WOS" "$NDK" >> "$GITHUB_ENV"
