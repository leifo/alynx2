#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
if [[ $# == 0 ]]; then
    xargs -P"${JOBS:-4}" -n1 bash "$here/compile.sh" < "$here/../warpos/localfiles"
    flags=(-s -Rstd -Bstatic -Cvbcc -nostdlib -Mlocal.map)
    if [[ $CPU == PPC ]]; then
        vlink -bamigaehf -mrel "${flags[@]}" sdk/lib/warpup.o obj/*.o -Lsdk/lib -lamiga -lm -lvc sdk/lib/x.o -o VBPPC
    else
        vlink -bamigahunk "${flags[@]}" sdk/lib/startup.o obj/*.o -Lsdk/lib -lamiga -lmsoft -lvc -o VB000
    fi
    exit
fi
unit=obj/$(basename "$1" .c)
exec 3>&2 >"$unit.log" 2>&1
trap 'echo "Failed building $1, see $unit.log" >&3; tail -12 "$unit.log" >&3' ERR
# The 4,400-line HTML_start_element() makes global optimisation very
# expensive. Keep local optimisations there, including register allocation.
opt=1023
if [[ $unit == obj/HTML ]]; then opt=991; fi
if [[ $CPU == PPC ]]; then
    cc=(vbccppc -poweropen -sc -amiga-align -no-multiple-ccs -madd)
    as=(vasmppc_std -sdreg=2 -opt-branch -nowarn=62)
else
    cc=(vbccm68k -cpu=68000 -D_NO_INLINE)
    as=(vasmm68k_mot -m68000)
fi
printf '#include "wos.h"\n#include "%s"\n' "$1" > "$unit.c"
"${cc[@]}" -quiet -c99 -O="$opt" -D__NOINLINE__ -D__amigaos__ -DAMIGA -DHAVE_CONFIG_H \
    -DALYNX_LOCAL -DALYNX_293 -DALYNX_DOC_STYLES -DNO_AMIGA_REXX -DNOSIGHUP -DNOUSERS \
    -I. -Iport -IALynxSC12/{inc,src,src/chrtrans,www,ui,md4c} -Isdk/include -Indk \
    "$unit.c" -o="$unit.s"
# vbcc warns and proceeds on negative-size arrays. Enforce the ABI checks.
if grep -q "warning 61 " "$unit.log"; then cat "$unit.log" >&3; exit 1; fi
if [[ $CPU == PPC ]]; then python3 "$here/trim_toc.py" "$unit.s"; fi
"${as[@]}" -quiet -Fhunk "$unit.s" -o "$unit.o"
