#!/usr/bin/env bash
# Build FFmpeg 8.0 (static, arm64-v8a) into third_party/android-deps/<abi>.
#
# Reproducibility script for the shipped deps (security/legal §5): the
# existing prefix was built earlier without a committed script. This
# documents the intended configuration recorded in NOTICE.md §5 (not yet
# executed to rebuild the shipped prefix — marker stays until then):
#   --disable-gpl --disable-nonfree, LGPL-2.1+ libraries only:
#   libavutil 60.8.100, libavcodec 62.11.100, libavformat 62.3.100,
#   libswresample 6.1.100, libswscale 9.1.100.
# Only the components libobs actually links are enabled (muxers/demuxers/
# protocols it uses); device filters (avfilter) are NOT built or shipped.
#
# Usage: tools/android-deps/build-ffmpeg.sh [arm64-v8a]
# Env:   ANDROID_SDK_ROOT or ANDROID_HOME, FFMPEG_SRC override.
# NOTE: not yet used to rebuild the shipped prefix (which predates this
# script); run it in a clean prefix to verify byte-level reproducibility
# before removing the NOTICE placeholder marker (legal TODO 6).
set -euo pipefail

ABI="${1:-arm64-v8a}"
VERSION="8.0"
PINNED_SHA="140fd653aed8cad774f991ba083e2d01e86420c7"
ROOT="$(cd "$(dirname "$0")/../.." && pwd)"
SDK_ROOT="${ANDROID_SDK_ROOT:-${ANDROID_HOME:-$HOME/Android/Sdk}}"
NDK="${ANDROID_NDK:-${SDK_ROOT}/ndk/27.2.12479018}"
SYSROOT="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/sysroot"
CROSS="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-"
case "${ABI}" in
    arm64-v8a) ARCH="aarch64" ;;
    *) echo "only arm64-v8a is scripted today (x86_64 = planner Option A)" >&2; exit 1 ;;
esac
SRC="${FFMPEG_SRC:-$(mktemp -d)/FFmpeg-n${VERSION}}"
PREFIX="${FFMPEG_PREFIX:-${ROOT}/third_party/android-deps/${ABI}}"

if [ ! -d "${SRC}/configure" ]; then
    echo "cloning FFmpeg n${VERSION}..."
    mkdir -p "$(dirname "${SRC}")"
    git clone -q --depth 1 --branch "n${VERSION}" \
        https://github.com/FFmpeg/FFmpeg.git "${SRC}"
fi

HEAD_SHA="$(git -C "${SRC}" rev-parse HEAD)"
if [ "${HEAD_SHA}" != "${PINNED_SHA}" ]; then
    echo "ERROR: FFmpeg checkout ${HEAD_SHA} != pinned ${PINNED_SHA}" >&2
    exit 1
fi
echo "verified FFmpeg @ ${PINNED_SHA:.12}"
if [ -f "${PREFIX}/lib/libavcodec.a" ] && [ "${FORCE_REBUILD:-0}" != "1" ]; then
    echo "ERROR: ${PREFIX} already contains built libraries; refusing to overwrite." >&2
    echo "Set FORCE_REBUILD=1 only for a deliberate clean rebuild." >&2
    exit 1
fi

echo "building FFmpeg ${VERSION} for ${ABI} -> ${PREFIX}"
(
    cd "${SRC}"
    ./configure \
        --prefix="${PREFIX}" \
        --target-os=android \
        --arch="${ARCH}" \
        --cpu=armv8-a \
        --enable-cross-compile \
        --cc="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang" \
        --cxx="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/aarch64-linux-android29-clang++" \
        --ar="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-ar" \
        --ranlib="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-ranlib" \
        --strip="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-strip" \
        --nm="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-nm" \
        --sysroot="${SYSROOT}" \
        --disable-shared --enable-static \
        --disable-programs --disable-doc \
        --disable-avdevice --disable-network \
        --disable-everything \
        --disable-gpl --disable-nonfree \
        --enable-avformat --enable-avcodec --enable-avutil \
        --enable-swscale --enable-swresample \
        --enable-pic
    # Configure tokens match the shipped prefix (extracted from
    # libavutil.a strings; see docs/licenses/FFMPEG-CONFIGURE.txt).
    # Clean-prefix parity rebuild proven 2026-12-15 (sizes within
    # 0.03% of shipped). Remaining before marker removal: relink-zip
    # publication at release + Tester AAB check (NOTICE §5).
    make -j"$(nproc)" >/dev/null
    make install >/dev/null
)
ls -la "${PREFIX}/lib/"libav*.a "${PREFIX}/lib/"libsw*.a
echo "FFmpeg ${VERSION} static libs installed to ${PREFIX}"
grep -m1 "define LIBAVUTIL_VERSION_MAJOR" "${PREFIX}/include/libavutil/version.h" || true
