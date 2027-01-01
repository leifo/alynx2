#!/usr/bin/env bash
set -euo pipefail
cd "$(dirname "$0")"
unset PYTHONOPTIMIZE NO_TCP ALYNX_TEST_DECIMAL
export CHECK_DUMP=1 PROFILE=http
python3 -B emu.py
python3 -B check_paint.py
for decimal in . ,; do
    ALYNX_TEST_DECIMAL="$decimal" python3 -B dump.py TestMarkdown.md | grep "^PASS WarpOS status line"
done
for input in -version TestDisplay.html TestGuide Test.doc TestForm.html \
             TestMarkdown.md example.html buffered.txt http://example.test/ https://example.test/; do
    python3 -B dump.py "$input" | tail -1
done
NO_TCP=1 python3 -B dump.py http://example.test/ | tail -1
