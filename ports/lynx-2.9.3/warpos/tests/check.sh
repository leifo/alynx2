#!/bin/bash
set -eu
export CHECK_DUMP=1
for PROFILE in local http; do
    export PROFILE
    python3 emu.py
    for test in -version TestDisplay.html TestGuide Test.doc TestForm.html TestMarkdown.md example.html buffered.txt; do
        python3 dump.py "$test"
    done
done
python3 dump.py http://example.test/
NO_TCP=1 python3 dump.py http://example.test/
python3 dump.py https://example.test/
