#!/bin/bash
#
# Oracle behaviour test for the patched Darling Network path / interface /
# error C API.
#
# Builds the patched libnetwork units for this host (the units the test
# covers, plus every BybyLang object the libnetwork build produces), builds the
# probe, and compares the probe's observations against the system macOS
# Network.framework.
#
# Usage:  bash src/external/libnetwork/tests/nw-oracle-test.sh [--build-only]
#
# Environment:
#   NW_ORACLE_BUILD_DIR   keep the build products here (default: a temp dir)
#   NIM                   host Nim 2.0+ used for the BybyLang sources
#
# The Darling units are compiled, not linked against a Darling runtime: the
# test loads the result with dlopen() in a process of its own, so the patched
# sources are the implementation under test.  See nw-oracle-README.md.
set -euo pipefail

HERE="$(cd "$(dirname "$0")" && pwd)"
ROOT="$(cd "$HERE/../../../.." && pwd)"
NETWORK="$ROOT/src/external/libnetwork"
BYBYLANG_ROOT="$ROOT/src/external/bybylang"
BUILD_ONLY=0
[ "${1:-}" = "--build-only" ] && BUILD_ONLY=1

SDK="$(xcrun --show-sdk-path)"
CC="$(xcrun -f clang)"
# The BybyLang compiler drives clang itself and does not add an SDK, so it
# needs the xcrun shim, which finds the SDK on its own (HARNESS.md section 2).
if [ -x /usr/bin/clang ]; then
	BYBYLANG_CC=/usr/bin/clang
else
	BYBYLANG_CC="$CC"
fi
ARCH="$(uname -m)"
TARGET="$ARCH-apple-macosx15.0"

if [ -n "${NW_ORACLE_BUILD_DIR:-}" ]; then
	BUILD="$NW_ORACLE_BUILD_DIR"
	mkdir -p "$BUILD"
else
	BUILD="$(mktemp -d "${TMPDIR:-/tmp}/nw-oracle-test.XXXXXX")"
fi
# Absolute: the BybyLang compiler is invoked from its own source directory, so
# a relative --out would land next to the compiler instead of the build tree.
BUILD="$(cd "$BUILD" && pwd)"
echo "build directory: $BUILD"
echo "sdk:             $SDK"
echo "host:            $(sw_vers -productVersion) $ARCH"

# ---------------------------------------------------------------------------
# A private stand-in for <os/object_private.h>.  The Darwin SDK ships
# <os/object.h> but not the private header nw/base.h includes; the Darling
# units only need the public object declarations from it.  This is not a copy
# of Apple's header, just the include that makes the units build here.
# ---------------------------------------------------------------------------
mkdir -p "$BUILD/compat/os"
cat > "$BUILD/compat/os/object_private.h" <<'EOF'
#ifndef NW_ORACLE_COMPAT_OS_OBJECT_PRIVATE_H
#define NW_ORACLE_COMPAT_OS_OBJECT_PRIVATE_H
#include <os/object.h>
#endif
EOF

# ---------------------------------------------------------------------------
# The patched libnetwork units this test covers.  nw.m and stubs.m are the
# object retain/release and stub helpers the units call into; including the
# real ones keeps the build honest.
# ---------------------------------------------------------------------------
UNITS="src/nw/interface.m src/nw/path.m src/nw/error.m src/nw/nw.m src/nw/stubs.m"
CFLAGS=(-c -fblocks -target "$TARGET" -isysroot "$SDK"
	-I "$NETWORK/include" -I "$NETWORK/src/nw" -I "$BUILD/compat"
	-DDARLING -DPRIVATE -Wno-nullability-completeness)

OBJECTS=()
for unit in $UNITS; do
	obj="$BUILD/$(basename "$unit" .m).o"
	echo "compiling $unit"
	"$CC" "${CFLAGS[@]}" -o "$obj" "$NETWORK/$unit"
	OBJECTS+=("$obj")
done

# ---------------------------------------------------------------------------
# BybyLang objects: compile every .bybylang source the libnetwork build
# produces, so the object under test is what the build links.  The toolchain is
# the vendored compiler (HARNESS.md section 1-2).
# ---------------------------------------------------------------------------
BYBYLANG_SOURCES=("$NETWORK"/src/frameworks/Network/*.bybylang)
if [ -e "${BYBYLANG_SOURCES[0]}" ]; then
	NIM="${NIM:-}"
	if [ -z "$NIM" ]; then
		if command -v nim >/dev/null 2>&1; then
			NIM="$(command -v nim)"
		elif [ -x "$HOME/.nimble/bin/nim" ]; then
			NIM="$HOME/.nimble/bin/nim"
		else
			echo "error: no host Nim (2.0+) found for the BybyLang sources; set NIM=/path/to/nim" >&2
			exit 1
		fi
	fi
	echo "nim:             $NIM"
	COMPILER="$BUILD/bybylang-tool/bybylang"
	mkdir -p "$BUILD/bybylang-tool"
	if [ ! -x "$COMPILER" ]; then
		echo "building the BybyLang compiler"
		(cd "$BYBYLANG_ROOT" && "$NIM" c -d:release --hints:off --colors:off \
			"--nimcache:$BUILD/bybylang-tool/nimcache" \
			"--out:$COMPILER" bybylang.nim >/dev/null)
	fi
	BYBYLANG_FLAGS="--path:'$BYBYLANG_ROOT' --os:macosx --cpu:$ARCH --cc:clang --clang.exe:'$BYBYLANG_CC' --clang.linker.exe:'$BYBYLANG_CC' --passC:'-arch $ARCH'"
	for src in "${BYBYLANG_SOURCES[@]}"; do
		name="$(basename "$src" .bybylang)"
		obj="$BUILD/bybylang-$name.o"
		echo "compiling $src"
		BYBYLANG_NIM_FLAGS="$BYBYLANG_FLAGS" \
		BYBYLANG_NIMCACHE="$BUILD/bybylang-cache-$name" \
			"$COMPILER" "$src" --no-bybylang-runtime --obj="$obj" --quiet
		OBJECTS+=("$obj")
	done
fi

echo "linking the Darling implementation under test"
"$CC" -dynamiclib -target "$TARGET" -isysroot "$SDK" \
	-o "$BUILD/libdarlingnetwork.dylib" "${OBJECTS[@]}" -framework Foundation

echo "building the probe"
"$CC" -fblocks -target "$TARGET" -isysroot "$SDK" \
	-o "$BUILD/nw-oracle-probe" "$HERE/nw-oracle-probe.c"

shasum -a 256 "$BUILD/libdarlingnetwork.dylib" | awk '{print "darling dylib sha256: " $1}'

if [ "$BUILD_ONLY" = 1 ]; then
	echo "build only; library: $BUILD/libdarlingnetwork.dylib"
	exit 0
fi

# The oracle is the framework the host resolves at runtime, not the SDK's stub.
ORACLE_FRAMEWORK="/System/Library/Frameworks/Network.framework/Versions/A/Network"
if [ ! -e "$ORACLE_FRAMEWORK" ]; then
	ORACLE_FRAMEWORK="/System/Library/Frameworks/Network.framework/Network"
fi

exec python3 "$HERE/nw-oracle-compare.py" \
	--probe "$BUILD/nw-oracle-probe" \
	--darling "$BUILD/libdarlingnetwork.dylib" \
	--oracle "$ORACLE_FRAMEWORK" \
	--build-dir "$BUILD"
