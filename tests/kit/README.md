# Reusing the test kit

Copy this directory, including `vendor/`, into another project as `tests/kit/`.
The kit needs Python 3.10+, pytest 8 or 9 and a host C compiler. Its only inputs
are the suite definition and any sources staged by the project. Build files go
into pytest's temporary directories. Test programs do not load Python.

## Minimal project

Add this to the project's root `pytest.ini` (or its existing pytest settings).

```ini
[pytest]
testpaths = tests
pythonpath = tests
```

Create `tests/conftest.py`.

```python
from pathlib import Path
from kit import Suite, add_options
from kit.pytest_support import bind

HERE = Path(__file__).resolve().parent

def pytest_addoption(parser):
    add_options(parser)

def suite(config):
    return Suite((HERE / "audio.c",))

pytest_generate_tests, unity_binary = bind(suite)
```

Create `tests/test_audio.py`.

```python
def test_audio(unity_binary, unity_case):
    unity_binary.check(unity_case)
```

Create `tests/audio.c`.

```c
#include "amiga_test.h"

FAKE_VALUE_FUNC(int, start_audio, int)

TEST_GROUP(Audio);
TEST_SETUP(Audio) {
    RESET_FAKE(start_audio);
    FFF_RESET_HISTORY();
}
TEST_TEAR_DOWN(Audio) {}

TEST(Audio, SelectChannel) {
    start_audio_fake.return_val = 1;
    TEST_ASSERT_EQUAL_INT(1, start_audio(2));
    TEST_ASSERT_EQUAL_INT(2, start_audio_fake.arg0_val);
}
```

Run `python3 -m pytest -q`. This small example checks the wiring. In a real
suite call a production function which invokes the fake. Supply additional
C files and headers in `Suite(tests=..., sources=..., includes=..., flags=...)`.
Use absolute paths. For generated code pass `bind(suite, prepare)` with a
`prepare(work, config)` callback. The build directory is on the include path.

## Conventions

* Use one unconditional `TEST(Group, Name)` declaration per line, starting on
  its own line. Keep each group in one source. The runner scans these macros
  and emits the same registry for all targets. Avoid disabled or commented-out
  declarations. Missing, duplicate, ignored and unmatched cases cannot pass.
* Include `amiga_test.h` in the test sources. The generated runner owns
  `main` and `DEFINE_FFF_GLOBALS`. Do not define either in a suite.
  Reset each fake and the call history in setup. Argument histories hold
  four calls and the shared ordering history holds eight. Change these for
  the whole build with e.g. `flags=("-DFFF_ARG_HISTORY_LEN=16",)`.
* Each selected target builds once per pytest session. Every selected case
  runs in its own process with exact Unity group and test filters. pytest
  requires a zero exit status, the requested name and exactly one pass.
  A nonzero exit, timeout or missing tool fails the run.
* Keep fakes on the test side of OS interfaces. Amiga NDK macros can inline
  library calls, so replacing a symbol at link time alone may have no effect.
  The kit uses GNU C89 with a modern preprocessor and disables Unity float
  assertions on all targets for compatibility with the PPC toolchain.

## Targets

The default is `host`. Repeat `--amiga-target=...` to select targets or
use `--amiga-target=all`. These are local Linux toolchain profiles.

| Target | Requirements and execution |
| --- | --- |
| host | `cc` or `HOST_CC`. The binary runs directly. |
| 68000 | `m68k-amigaos-gcc` with clib2 and `vamos` in 68000 mode. |
| 68020 | Same compiler with `-m68020 -msoft-float`, using 68020 mode in vamos. |
| 68060 | Same compiler with `-m68060 -msoft-float`, using the available 68040 model in vamos. |
| ppc | Host GCC preprocessor, StormGCC cc1, vasmppc_std, vlink, vbcc WarpOS target files and Unicorn 2.1.4. |

The tested 68k environment used Amiga GCC 16.2 and amitools 0.11.0.
Override executable names with `M68K_CC` and `VAMOS`. Use absolute paths for
tools outside PATH. Install `unicorn==2.1.4` in the Python environment running
pytest for PPC. Set `STORM_CC1` to the [cross compiler](https://github.com/leifo/stormgcc/tree/cross-linux-warpos/cross)
and `WOS` to the target directory containing `include/` and `lib/warpup.o`.
Set `NDK` to the Amiga NDK include directory if required by your headers.
The PPC compiler receives preprocessed C and uses the PowerPC 604 profile.

The PPC runner reads the EHF executable and matching vlink map. It calls
C main directly with synthetic arguments and captures Unity's character output.
It does not boot WarpOS or implement general OS services, dynamic allocation
or a general-purpose varargs ABI bridge. Use fakes for these dependencies.
The loader handles the layout emitted by this build recipe. Only use trusted
test sources and binaries.

`--amiga-out=build-tests/bin` retains executables and the PPC map for inspection.
The map can contain local paths. Keep generated files out of source control.
For JUnit XML use `--junitxml=build-tests/results.xml`.
