# Local ALynx unit tests

The default run needs Python 3.10+, pytest, Git and a native C compiler
on Linux or WSL. Unity Fixture 2.7.0 and fff are included with their licenses.
No Amiga SDK, browser build or network access is needed once pytest is installed.

From the repository root, run

```sh
python3 -m venv .venv
. .venv/bin/activate
python3 -m pip install -r tests/requirements.txt
python3 -m pytest -q
```

List cases with `python3 -m pytest --collect-only -q`. Run a single case with
`python3 -m pytest -v -k FileCRRewindsLookahead`.

## Same C tests on four targets

| Target | Runs on |
| --- | --- |
| `host` | Development machine |
| `68000` | Amiga GCC / clib2 binary under vamos, 68000 mode |
| `68060` | Amiga GCC / clib2 binary compiled for 68060, executed in vamos 68040 mode |
| `ppc` | StormGCC WarpOS test binary under Unicorn, PPC 604e model |

See the [toolchain and reuse instructions](kit/README.md) for the cross-build
environment. The default is host only. An explicitly requested target fails
if its tools are missing. No test uploads or CI jobs are part of this suite.

```sh
python3 -m pytest -q --amiga-target=68000 --amiga-target=68060
python3 -m pytest -q --amiga-target=ppc -k Guide
python3 -m pytest -q --amiga-target=all --amiga-out=build-tests/bin \
    --junitxml=build-tests/results.xml
```

Each C test has its own pytest ID, process, exit status and JUnit test case.
A missing selection cannot count as a pass. The exported test executables
also accept Unity Fixture options such as `-v`, `-G Guide` and `-N MixedLineEndings`.
The emulators check isolated logic and do not measure an A4000's performance.

## What runs

* **NativeIO** compiles the port's actual `native_io.c` with test declarations
  in `alynx/stubs/`. fff replaces the OS calls. Six tests cover path translation,
  requester restoration, lock cleanup, invalid names and delay rounding.
* **Guide** runs nine tests on the reader used in the Lynx 2.9.3 build.
  The fixture stages the original source in a temporary directory, applies
  the same four relevant patches as the port and selects the reader up to
  the tokenizer. This checks EOF, non-ASCII bytes, seek bounds, CR lookahead,
  mixed line endings, header detection, filename suffixes, failed seeks and
  zero calls to ftell on the file path. The tests
  provide a bounded chunk and ASCII comparison helper. File calls use fff.
* **Stream** adds seven optional checks against the local ALynx Bench 0.2
  reader. They use synthetic reads matching the four document lengths,
  check the 4, 16 and 32 KiB request sizes and 293, 78 and 42 calls including
  EOF, short reads and open, read and close failures.

The default is 13 tests per target, or 52 for all four. For 20 per target
(80 total), point to the trusted **Source** directory of the unpacked local
benchmark. Use the equals sign for paths outside the checkout.

```sh
python3 -m pytest -q --amiga-target=all \
    --bench-source=/path/to/ALynx-Bench/Source \
    --junitxml=build-tests/with-stream.xml
```

Only `bench.h` and the reader from `bench_io.inc` are required. No test documents,
CSV files or binaries are imported. The sources are compiled as code. The tests
reject missing or ambiguous reader boundaries. If the port's patch order or
function layout changes, update `conftest.py` alongside it.

## 68k integer tests

Each integer build runs 36 assertions on the decimal, rate and KiB
helpers in the fully patched sources. To rerun them separately, use

    python3 tests/alynx/check_integer.py /path/to/work.X/lynx2.9.3

The packaged browser tests use the CPU and arithmetic recorded in BUILD.txt.
They include a round trip through HTTP Accept quality values, exponent
notation in a delay, a fractional suffix weight, actual DOS read sizes and
a CR-only Guide spanning multiple refills. See the [smoke test instructions](../ports/lynx-2.9.3/README.md).
The external AmiSSL runtime requires its own system math libraries.

## Extending the suite

Add a `TEST(Group, Name)` to an existing C file in `alynx/`, or register a
new file in `suite()` in `conftest.py`. The [kit](kit/README.md) discovers the
test and generates its C runner. For end-to-end coverage run the [smoke tests](../ports/lynx-2.9.3/smoke.py) on a built package.
