#!/usr/bin/env bash
set -euo pipefail
here=$(cd "$(dirname "$0")" && pwd)
profile=${1:-GCC16-O2}
case "$profile" in
    GCC16-O2|GCC16-O2-LTO|GCC16-Os-LTO|Storm295-O1)
        exec bash "$here/../../warpos/compile.sh" "$profile" "${2:?Give a new output directory}" ;;
    *) echo "Unknown PPC benchmark profile: $profile" >&2; exit 2 ;;
esac
