#!/usr/bin/env bash
# Run the WarpOS status-line and GadTools regressions on the vbcc executable.
set -euo pipefail
unset PYTHONOPTIMIZE NO_TCP
here=$(cd "$(dirname "$0")" && pwd)
build=$(realpath "${1:?pass the vbcc PPC build directory}")
tools=$(realpath "${STORM:?set STORM to the StormGCC checkout}/warpos16")
work=$(mktemp -d)
trap 'rm -rf "$work"' EXIT
cd "$work"
ln -s "$build"/{local.map,ALynxSC12} .
ln -s "$build/VBPPC" ALynxPPC
cp "$here"/../warpos/tests/{check_locale,emu,dump,nettest,startup}.py .
cp "$tools/alynx/load.py" "$tools/tests/ehf.py" .
cp "$here/check_tags.py" .
PROFILE=http python3 -B check_tags.py
for decimal in . ,; do
    CHECK_DUMP=1 PROFILE=http ALYNX_TEST_DECIMAL="$decimal" \
        python3 -B dump.py TestMarkdown.md | grep '^PASS WarpOS status line'
done
