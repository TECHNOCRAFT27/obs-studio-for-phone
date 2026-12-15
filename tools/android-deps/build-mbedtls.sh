#!/usr/bin/env bash
# Build mbedTLS 3.6.8 (pinned commit, static, arm64-v8a) into
# third_party/android-deps/<abi>. Reproducible + verified (critic round 3):
# the checkout must match PINNED_SHA exactly or the build refuses to run.
#
# Why: RTMPS needs TLS in vendored librtmp (CRYPTO + USE_MBEDTLS). mbedTLS is
# dual Apache-2.0 OR GPL-2.0-or-later; we elect GPL-2.0-or-later to match the
# app (see NOTICE.md §7, legal gate 2026-12-15).
#
# Usage: tools/android-deps/build-mbedtls.sh [arm64-v8a]
# Env:   ANDROID_SDK_ROOT or ANDROID_HOME (for the NDK), MBEDTLS_SRC override.
set -euo pipefail

ABI="${1:-arm64-v8a}"
VERSION="3.6.8"
PINNED_SHA="82e69999f91126589a28b70dd75b69fbcabe2711"
FRAMEWORK_SHA="ced31491c5ec907a6be533512f19dc1779230ac1"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SDK_ROOT="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/Android/Sdk}}"
NDK="${ANDROID_NDK:-${SDK_ROOT}/ndk/27.2.12479018}"
SRC="${MBEDTLS_SRC:-$(mktemp -d)/mbedtls-${VERSION}}"
PREFIX="${ROOT}/third_party/android-deps/${ABI}"
BUILD="$(mktemp -d)"

if [ ! -d "${SRC}/.git" ]; then
    echo "cloning mbedTLS ${VERSION}..."
    git clone -q --depth 1 --branch "v${VERSION}" \
        https://github.com/Mbed-TLS/mbedtls.git "${SRC}"
fi

HEAD_SHA="$(git -C "${SRC}" rev-parse HEAD)"
if [ "${HEAD_SHA}" != "${PINNED_SHA}" ]; then
    echo "ERROR: mbedTLS checkout ${HEAD_SHA} != pinned ${PINNED_SHA}" >&2
    echo "Refusing to build an unverified revision." >&2
    exit 1
fi
git -C "${SRC}" submodule update --init --depth 1 >/dev/null 2>&1 || true
if [ -n "$(git -C "${SRC}" status --porcelain)" ]; then
    echo "ERROR: mbedTLS checkout has uncommitted changes — refusing to build unverified code." >&2
    echo "Use a clean clone (unset MBEDTLS_SRC or reset the tree)." >&2
    exit 1
fi
FW_SHA="$(git -C "${SRC}/framework" rev-parse HEAD 2>/dev/null || echo none)"
if [ "${FW_SHA}" != "${FRAMEWORK_SHA}" ]; then
    echo "ERROR: framework submodule ${FW_SHA} != pinned ${FRAMEWORK_SHA}" >&2
    exit 1
fi
echo "verified mbedTLS @ ${PINNED_SHA:0:12} framework @ ${FW_SHA:0:12}"

# Clean only mbedTLS outputs from the shared prefix (FFmpeg/jansson stay).
rm -f "${PREFIX}/lib/libmbed"*.a
rm -rf "${PREFIX}/include/mbedtls"

echo "building mbedTLS ${VERSION} for ${ABI} -> ${PREFIX}"
cmake -S "${SRC}" -B "${BUILD}" \
    -DCMAKE_TOOLCHAIN_FILE="${NDK}/build/cmake/android.toolchain.cmake" \
    -DANDROID_ABI="${ABI}" \
    -DANDROID_PLATFORM=android-29 \
    -DCMAKE_BUILD_TYPE=Release \
    -DCMAKE_INSTALL_PREFIX="${PREFIX}" \
    -DENABLE_TESTING=OFF \
    -DENABLE_PROGRAMS=OFF \
    -DUSE_SHARED_MBEDTLS_LIBRARY=OFF \
    -DUSE_STATIC_MBEDTLS_LIBRARY=ON \
    -DMBEDTLS_FATAL_WARNINGS=OFF >/dev/null
cmake --build "${BUILD}" -j"$(nproc)" >/dev/null
cmake --install "${BUILD}" >/dev/null

for f in libmbedtls.a libmbedx509.a libmbedcrypto.a; do
    test -f "${PREFIX}/lib/${f}" || { echo "ERROR: missing ${f}" >&2; exit 1; }
done
ls -la "${PREFIX}/lib/"libmbed*.a
echo "mbedTLS ${VERSION} static libs installed to ${PREFIX}"
