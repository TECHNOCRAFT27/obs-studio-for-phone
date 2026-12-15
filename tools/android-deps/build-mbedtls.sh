#!/usr/bin/env bash
# Build mbedTLS 3.6.8 (static, arm64-v8a) into third_party/android-deps/<abi>.
#
# Why: RTMPS needs TLS in vendored librtmp (CRYPTO + USE_MBEDTLS). mbedTLS is
# dual Apache-2.0 OR GPL-2.0-or-later; we elect GPL-2.0-or-later to match the
# app (see NOTICE.md §7, legal gate 2026-12-15).
#
# Usage: tools/android-deps/build-mbedtls.sh [arm64-v8a]
# Env:   ANDROID_NDK (default ~/Android/Sdk/ndk/27.2.12479018)
set -euo pipefail

ABI="${1:-arm64-v8a}"
VERSION="3.6.8"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
NDK="${ANDROID_NDK:-$HOME/Android/Sdk/ndk/27.2.12479018}"
SRC="${MBEDTLS_SRC:-/tmp/opencode/mbedtls-${VERSION}}"
PREFIX="${ROOT}/third_party/android-deps/${ABI}"
BUILD="$(mktemp -d /tmp/opencode/mbedtls-build.XXXXXX)"

if [ ! -d "${SRC}" ]; then
    echo "cloning mbedTLS ${VERSION}..."
    git clone -q --depth 1 --branch "v${VERSION}" \
        https://github.com/Mbed-TLS/mbedtls.git "${SRC}"
fi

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

ls -la "${PREFIX}/lib/"libmbed*.a
echo "mbedTLS ${VERSION} static libs installed to ${PREFIX}"
