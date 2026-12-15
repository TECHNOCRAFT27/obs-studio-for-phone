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
        --target-os=linux \
        --arch="${ARCH}" \
        --sysroot="${SYSROOT}" \
        --cross-prefix="${CROSS}" \
        --cc="${CROSS}clang" \
        --cxx="${CROSS}clang++" \
        --nm="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-nm" \
        --ar="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-ar" \
        --ranlib="${NDK}/toolchains/llvm/prebuilt/linux-x86_64/bin/llvm-ranlib" \
        --enable-static --disable-shared \
        --disable-gpl --disable-nonfree --disable-version3 \
        --disable-programs --disable-doc --disable-debug \
        --disable-avdevice --disable-filters --disable-network \
        --disable-everything \
        --enable-avutil --enable-avcodec --enable-avformat \
        --enable-swresample --enable-swscale \
        --enable-pic \
        --enable-protocol=file,pipe \
        --enable-muxer=mp4,mov,flv,matroska,null,image2,mpegts,hls \
        --enable-demuxer=mov,matroska,flv,mp3,wav,mp4,h264,aac,mpegts,image2 \
        --enable-decoder=h264,aac,mp3,pcm_s16le,flac \
        --disable-encoders --enable-encoder=aac \
        --extra-cflags="-Os"
    # NOTE: the component lists above are the reconstruction target from
    # NOTICE §5 evidence; adjust after the first clean rebuild and record
    # the final configure line in NOTICE.md before removing the marker.
    make -j"$(nproc)" >/dev/null
    make install >/dev/null
)
ls -la "${PREFIX}/lib/"libav*.a "${PREFIX}/lib/"libsw*.a
echo "FFmpeg ${VERSION} static libs installed to ${PREFIX}"
grep -m1 "define LIBAVUTIL_VERSION_MAJOR" "${PREFIX}/include/libavutil/version.h" || true
