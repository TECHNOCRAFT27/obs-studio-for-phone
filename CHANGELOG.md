# Changelog

All notable changes to this project are documented here. The format follows
[Keep a Changelog](https://keepachangelog.com/en/1.1.0/) and the project uses
phase-based versions described in [PROCESS.md](PROCESS.md).

## [Unreleased]

### Added

- Phase 1 work in progress: Android GLES backend, Camera2/AAudio sources, Compose shell.

## [0.2.1] — REA / Ghidra deep analysis

### Added

- `docs/rea-setup.md`: Ghidra 12.2 + JDK 25 installation and REA wiring.
- `docs/rea-findings.md`: decompiled libobs/libobs-opengl paths for video/audio output,
  encoder/output startup, displays, transitions, module loading, and the EGL/GLSL split.
- Rendered Phase 0 frame in `docs/images/phase-0-frame.png` and in `docs/phase-0.md`.

### Changed

- `docs/obs-internals.md` §9 now records verified addresses and corrects the encoder API
  note: `obs_encoder_initialize` / `obs_encoder_start` are not exported in 33.0.3.

## [0.2.0] — Phase 0 scaffold

### Added

- Top-level CMake with `OBS_MOBILE_*` options and host/Android/iOS branches.
- libobs `33.0.3` pinned as a shallow submodule (`third_party/obs-studio`).
- Qt-free `core/obs-mobile` API: startup/shutdown, video/audio configuration, static
  module registry.
- `mobile-egl-preview`: offscreen EGL/GLES3 harness that uploads the NV12 test pattern,
  runs a BT.709 YUV→RGB shader, renders, and prints a per-frame FNV-1a hash.
- `mobile_fake_camera` `obs_source_info` producing an animated NV12 test pattern with
  explicit row strides.
- Shared NV12 test-pattern generator with a golden hash host test.
- Host CI workflow and phase/release process.

### Known limitations

- Android/iOS builds are wired but not exercised in CI (no SDK/NDK on the host).
- `graphics/obs-gles` is a placeholder; Phase 0 proves EGL/GLES3 offscreen, not the full
  libobs graphics vtable.
- No device preview window yet; preview is offscreen PPM output.

## [0.1.0] — Planning

### Added

- Evidence-based study of the installed OBS Studio 33.0.3 (`docs/obs-internals.md`).
- Mobile port plan, ADRs, architecture, phases, risks and store compliance
  (`docs/phone-plan.md`).
- Desktop→mobile API mapping and code sketches (`docs/mobile-api-mapping.md`).
