#!/usr/bin/env bash
# Build jansson 2.14 (static, arm64-v8a or x86_64) into
# third_party/android-deps/<abi>. Reproducible + verified like
# build-mbedtls.sh: the tarball must match PINNED_SHA256 exactly or the
# build refuses to run.
#
# Why: libobs's obs_data JSON model links jansson (tools/libobs-android
# Findjansson). The shipped prefix carries jansson 2.14
# (include/jansson.h JANSSON_VERSION "2.14") but predates this script —
# same shape as build-ffmpeg.sh: this script is the clean rebuild path,
# parity-checked against the shipped archive (see git history/NOTICE).
# NOTE: 2.15.1 seen in a local CMakeCache is the host /usr pkg-config
# leak, NOT the shipped prefix; pin 2.14 to match what ships.
#
# Source: upstream digip.org tarball 404'd when this was authored
# (302 -> https://digip.org/jansson/releases/jansson-2.14.tar.gz, then
# 404), so the Debian pool orig tarball is the pinned source. Its
# SHA256 below cross-checks against the PGP-signed
# jansson_2.14-2.dsc Checksums-Sha256 in the same pool directory.
# JANSSON_URL overrides the URL (hash must still match, so an upstream
# tarball with a different repack will be refused — re-pin deliberately).
#
# Usage: tools/android-deps/build-jansson.sh [arm64-v8a|x86_64]
# Env:   ANDROID_SDK_ROOT or ANDROID_HOME (for the NDK), JANSSON_SRC
#        override, JANSSON_PREFIX override (like FFMPEG_PREFIX),
#        JANSSON_URL override, FORCE_REBUILD=1 for a deliberate rebuild.
set -euo pipefail

ABI="${1:-arm64-v8a}"
VERSION="2.14"
PINNED_SHA256="c739578bf6b764aa0752db9a2fdadcfe921c78f1228c7ec0bb47fa804c55d17b"
SOURCE_URL="https://deb.debian.org/debian/pool/main/j/jansson/jansson_${VERSION}.orig.tar.gz"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SDK_ROOT="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/Android/Sdk}}"
NDK="${ANDROID_NDK:-${SDK_ROOT}/ndk/27.2.12479018}"
case "${ABI}" in
    arm64-v8a|x86_64) ;;
    *) echo "only arm64-v8a and x86_64 are scripted today" >&2; exit 1 ;;
esac
SRC="${JANSSON_SRC:-$(mktemp -d)/jansson-${VERSION}}"
PREFIX="${JANSSON_PREFIX:-${ROOT}/third_party/android-deps/${ABI}}"
BUILD="$(mktemp -d)"

if [ ! -f "${SRC}/CMakeLists.txt" ]; then
    echo "downloading jansson ${VERSION}..."
    mkdir -p "$(dirname "${SRC}")"
    TARBALL="$(dirname "${SRC}")/jansson_${VERSION}.orig.tar.gz"
    curl -fL --retry 3 --retry-delay 2 -o "${TARBALL}" \
        "${JANSSON_URL:-${SOURCE_URL}}"
    echo "${PINNED_SHA256}  ${TARBALL}" | sha256sum -c -
    tar -xzf "${TARBALL}" -C "$(dirname "${SRC}")"
fi

if ! grep -q "set(JANSSON_DISPLAY_VERSION \"${VERSION}\")" "${SRC}/CMakeLists.txt"; then
    echo "ERROR: ${SRC} is not jansson ${VERSION} (CMakeLists version mismatch)" >&2
    echo "Refusing to build an unverified revision." >&2
    exit 1
fi
echo "verified jansson ${VERSION} tarball sha256 ${PINNED_SHA256:0:12}…"

if [ -f "${PREFIX}/lib/libjansson.a" ] && [ "${FORCE_REBUILD:-0}" != "1" ]; then
    echo "ERROR: ${PREFIX} already contains built libraries; refusing to overwrite." >&2
    echo "Set FORCE_REBUILD=1 only for a deliberate clean rebuild." >&2
    exit 1
fi

# Clean only jansson outputs from the shared prefix (FFmpeg/mbedTLS stay).
rm -f "${PREFIX}/lib/libjansson.a"
rm -f "${PREFIX}/include/jansson.h" "${PREFIX}/include/jansson_config.h"

echo "building jansson ${VERSION} for ${ABI} -> ${PREFIX}"
# CMAKE_POLICY_VERSION_MINIMUM: jansson 2.14 declares cmake 3.1, which
# CMake >= 4 rejects outright; harmless unused variable on older CMake.
cmake -S "${SRC}" -B "${BUILD}" \
    -DCMAKE_POLICY_VERSION_MINIMUM=3.5 \
    -DCMAKE_TOOLCHAIN_FILE="${NDK}/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI="${ABI}" \
    -DANDROID_PLATFORM=android-29 \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="${PREFIX}" \
    -DJANSSON_BUILD_SHARED_LIBS=OFF \
    -DUSE_URANDOM=ON \
    -DJANSSON_EXAMPLES=OFF \
    -DJANSSON_BUILD_DOCS=OFF \
    -DJANSSON_WITHOUT_TESTS=ON >/dev/null
cmake --build "${BUILD}" -j"$(nproc)" >/dev/null
cmake --install "${BUILD}" >/dev/null

test -f "${PREFIX}/lib/libjansson.a" || { echo "ERROR: missing libjansson.a" >&2; exit 1; }
grep -q "define JANSSON_VERSION \"${VERSION}\"" "${PREFIX}/include/jansson.h" \
    || { echo "ERROR: installed jansson.h is not ${VERSION}" >&2; exit 1; }
ls -la "${PREFIX}/lib/libjansson.a"
echo "jansson ${VERSION} static lib installed to ${PREFIX}"
