#!/bin/sh
# Preserve the original entry point for CI, benchmarks and local builds.
set -eu
port=$(CDPATH= cd -- "$(dirname -- "$0")" && pwd)
exec sh "$port/68k/build.sh" "$@"
