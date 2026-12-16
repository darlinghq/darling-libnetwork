# Network path / interface / error oracle test

`nw-oracle-test.sh` compiles the libnetwork units the test covers (and every
BybyLang object the libnetwork build produces) for this host, links them into a
small dylib, and runs `nw-oracle-probe` against both that dylib and the system
`Network.framework`. `nw-oracle-compare.py` drives the probe, one process per
case, and prints the observed value from each side.

    bash src/external/libnetwork/tests/nw-oracle-test.sh

Environment:

- `NW_ORACLE_BUILD_DIR` — keep the build products here instead of a temp dir.
- `NIM` — host Nim 2.0+ used to build the vendored BybyLang compiler.

## What it is, and what it is not

The units are **compiled for this macOS host**, not built and linked inside a
Darling guest: they are loaded with `dlopen()` so the patched sources are the
implementation under test. That checks the public C contract and the observable
behaviour, and it is why some cases differ for reasons that have nothing to do
with the patch — most visibly that Darling decides whether an interface is Wi-Fi
from the guest's `/sys/class/net/<name>/wireless`, which does not exist on
macOS. Linking the units against a Darling runtime (libobjc, libdispatch,
libsystem) is **not** covered here.

The oracle is the framework the host loads at run time, not the SDK's stub, so
it is the behaviour of the installed macOS rather than the header.

## Result categories

Each differing case has to name a reason in `EXPECTED_DIFFERENCES` in
`nw-oracle-compare.py`; a difference with no stated reason fails the run.

| Category | Meaning |
| --- | --- |
| platform | Darling does not model what the system models (routes, the interfaces the stack selected) |
| harness | an artifact of building the units for this macOS host |
| quirk | the system's observed behaviour differs from what its own header documents |
| undefined | a NULL argument where the SDK header marks the parameter nonnull |
| gap | a Darling-side implementation gap, to be fixed rather than excused |
| oracle | the installed framework does not export the API the SDK declares |

The run ends with `ALL PASSED` when every case either matches or has a stated
reason, and lists any `gap` separately: a gap is a defect, not an allowed
difference.
