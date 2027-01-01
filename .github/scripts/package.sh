#!/usr/bin/env bash
# Run from the repository root in a clean checkout, once per CI job.
set -euo pipefail
target=${1:?Expected 68k, PPC or Source}
port=ports/lynx-2.9.3
export BUILD_COMMIT="$(git rev-parse --short=7 HEAD)"
export SOURCE_DATE_EPOCH="$(git log -1 --format=%ct)"
export JOBS="${JOBS:-$(nproc)}"
output="ALynx-$target-$BUILD_COMMIT.zip"
work=$(mktemp -d "${RUNNER_TEMP:-/tmp}/alynx-$target.XXXXXX")
case "$target" in
    68k)
        bash "$port/release.sh" 68k "$work"
        cp "$work"/ALynx/*.zip "$output"
        unzip -q "$output" -d "$work/check"
        python3 "$port/smoke.py" "$work/check"
        ;;
    PPC)
        bash "$port/release.sh" ppc "$work"
        cp "$work"/ALynxPPC/*.zip "$output"
        unzip -q "$output" -d "$work/check"
        (cd "$work/check/ALynx-WOS" && sha256sum -c SHA256SUMS)
        cmp "$work/check/ALynx-WOS/ALynxPPC" "$work"/ALynxPPC/work.*/browser/ALynxPPC
        bash "$work"/ALynxPPC/work.*/browser/check.sh
        ;;
    Source)
        git archive --format=zip --prefix="ALynx-Source-$BUILD_COMMIT/" -o "$output" HEAD
        ;;
    *) echo "Invalid target: $target" >&2; exit 2 ;;
esac
unzip -tq "$output"
echo "zip=$output" >> "${GITHUB_OUTPUT:?}"
