# ALynx Bench 0.3 with vbcc

Experimental offline readers for a paired A4000 test. The browser builds,
SAS/C kit and CI matrix keep their existing targets. This kit uses the
[frozen 0.3 workload](../bench03/README.md) with the unified UI. It needs
no network. The GCC 68k control includes network code, so binary sizes
reflect differences in features and runtimes as well as code generation.

| Program | CPU | CSV build | Runtime and arithmetic |
|---|---|---|---|
| GCC000 | 68000 | GCC16-INT | clib2, integer, selective LTO |
| VB000 | 68000 | vbcc-mix-INT | vc.lib, same integer patch, no FPU |
| GCCPPC | PPC | GCC16-O2 | WarpOS, vc.lib via GCC ABI adapters |
| VBPPC | PPC | vbcc-mix | WarpOS, vc.lib, native StormC ABI |

Both vbcc backends use C99 and the compiler mask `-O=1023`. The huge
HTML.c switch makes global optimisation slow, so that one file uses
`-O=991` on both targets. No separate instruction scheduler or LTO.
The PPC version uses the same batched 68k drawing callback as GCC.
The PPC compiler needs `-amiga-align` for OS structures. A negative
array bound in the port's layout checks is a fatal build failure here.
The two-byte packing applies to this whole PPC build. Each program is
linked from its own objects.

WarpOS uses signed 16-bit offsets from r2. The compiler emits many unused
local TOC pointers for static character and entity tables. trim_toc.py
removes only a private pointer definition that has no other reference.
The table data, exported labels and all referenced pointers stay in place.

## Reproduce

On Linux use Bash, Python 3.11+, host GCC, patch, tar, curl and git.
Use vbcc 0.9i pre (AmigaPorts/vbcc 37301d1, m68k 1.15 and PPC 0.7),
vasmm68k_mot, vasmppc_std and vlink on PATH. Set NDK to ndk-include,
VBCC_M68K to the m68k-amigaos vbcc target containing include/ and lib/,
and WOS to the corresponding ppc-warpos target. Both SDKs are external.
DOWNLOADS can point to an absolute, populated archive cache. Use empty
output directories and supply an existing local 0.3 kit for the fixtures.

```sh
P=ports/lynx-2.9.3
B="$PWD/build-vbcc"
mkdir -p "$B"
bash "$P/vbcc/build.sh" 68000 "$B/vb000"
bash "$P/vbcc/build.sh" PPC "$B/vbppc"

# Controls require the normal 68k and WarpOS toolchains.
ALYNX_BENCH=1 ALYNX_INTEGER=1 ALYNX_CPU=68000 sh "$P/build.sh" "$B/gcc000"
bash "$P/warpos/compile.sh" GCC16-O2 "$B/gccppc"
python3 -B "$P/vbcc/kit.py" "$B" "$FIXTURES" "$B/ALynx-VBCC"
```

[ReadMe.amiga](ReadMe.amiga) describes the shell commands. Run QuickAll
for a smoke test, then RunAll for five rounds. Scripts request explicit
paths under results/ and stop before overwriting a previous run. A direct
benchmark launch still defaults to RAM:. Save SHA256SUMS with the results.
From the unpacked drawer, run `python3 Source/CheckCSV.py results/Run-*.csv`
on the host. Compare trimmed means by CPU, document, buffer and metric.
The 68k pair compares toolchains including their different C libraries.

## Verification on the unified base e005eb6

All four quick runs passed the 51-group CSV checker including the
cross-build line and action counts. The 68k programs ran under FS-UAE
with an AROS ROM. The PPC checks emulated PPC and 68k code with OS calls
and the EClock simulated. Only measurements from real hardware should be
used to choose the faster profile. The kit is private. Keep the fixture
files and the SDKs out of this repository.

## WarpOS locale regression

With STORM set as for the GCC control and the WarpOS test dependencies
installed, run `bash "$P/vbcc/check_locale.sh" "$B/vbppc"`. It uses
VBPPC and its own link map. The regular PPC CI job runs the same check
on the GCC browser. See [the test](../warpos/tests/check_locale.py).

## VBPPC retest after the A4000 RunAll failure

Build VBPPC as above, then package just that reader with the frozen inputs.

```sh
python3 -B "$P/vbcc/kit.py" --vbppc-only "$B" "$FIXTURES" "$B/ALynx-VBPPC"
```

From the new ALynx-VBPPC drawer, use `Execute RunVBPPC` for five rounds.
The unchanged 0.3 checker must report 51 groups (306 data rows). A quick
run never writes a trimmed mean and cannot exercise this regression.
Use `Execute TestUI` separately to open Warp3D.doc interactively.

On the A4000 the last status update showed AutoDocs at 98%. All timed
work had finished. At the first mean row, the vbcc PPC code generated
for a conditional argument skipped the earlier sprintf argument stores.
The formatter read a string at 0x35. Compute the sample or mean first.
With the five original HTML 4K samples the first 1,204 bytes must match
and the following row must contain 823727 us. This changes neither the
measurement loop nor the CSV format.

With -sc the WarpOS amiga.lib stubs expect the first tag in a register.
The NDK declares some GadTools and ASL first tags as anonymous arguments,
which vbcc puts on the stack. The stub then overwrites that slot.
prepare.py gives these functions a named first tag in private build
headers. The SDK and other targets are unaffected.

The check_locale.sh command above also runs check_tags.py on the linked
VBPPC. It opens a simulated PAL display and checks the tag lists after
the real PPC stubs, including the seven buttons, arrow bevels, menus,
Next state and ASL file requester. Check actual drawing and menu
selection on WarpOS.
