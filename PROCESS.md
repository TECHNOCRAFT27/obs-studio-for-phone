# Process — phases, branches, releases

Every phase is a shippable checkpoint and **ends with a GitHub release**. No phase is
"done" while it only exists on someone's laptop.

## 1. Versioning

`v0.<phase+1>.0` for the phase gate, `v0.<phase+1>.<n>` for fixes inside a phase.

| Tag | Meaning |
|---|---|
| `v0.1.0` | Planning: study + code plan |
| `v0.2.0` | Phase 0: scaffold, host EGL preview, fake camera |
| `v0.3.0` | Phase 1: Android core |
| ... | ... |

Pre-release tags use `-rc.N` (for example `v0.3.0-rc.1`) and are marked as pre-releases.

## 2. Branch model

- `main` is always buildable. CI must be green.
- Work happens on `phase/<n>-<slug>` (for example `phase/1-android-core`).
- Large phases may use short-lived topic branches: `phase/1-camera`, `phase/1-audio`.
- Squash-merge topic branches into the phase branch; merge the phase branch into `main`
  with a merge commit at the gate.
- Tag `main` after the gate, never a side branch.

## 3. Phase gate checklist

A phase may be tagged only when all of these are true:

1. `cmake --build` succeeds on Linux host and on the phase's target platform.
2. `ctest` is green, including golden render hashes.
3. The phase demo runs on a physical target device (or the documented host equivalent
   in Phase 0).
4. `CHANGELOG.md` has an entry under the new version.
5. `README.md` status, phase table and badges are updated.
6. `docs/phase-<n>.md` records: goal, what shipped, what was cut, measurements, and the
   next phase's entry criteria.
7. No secrets, stream keys, signing material, or generated binaries are committed.
8. License headers and third-party notices are current.

## 4. Release procedure

```sh
# 1. Update CHANGELOG.md and README.md status
# 2. Verify
cmake -S . -B build -G Ninja -DOBS_MOBILE_TESTS=ON
cmake --build build
ctest --test-dir build --output-on-failure

# 3. Commit and tag
git add -A
git commit -m "release: v0.2.0 — phase 0 scaffold"
git tag -a v0.2.0 -m "Phase 0: host EGL preview + fake camera source"
git push origin main --tags

# 4. Publish the release with generated notes
gh release create v0.2.0 --title "v0.2.0 — Phase 0 scaffold" --generate-notes
```

Attach phase artifacts when they exist (host preview binary, Android APK/AAB later).
Never attach signing keys.

## 5. Commit style

Conventional Commits, scoped by area:

```
build: pin libobs 33.0.3 submodule
core: add mobile context and static module registry
graphics: add offscreen EGL/GLES3 preview harness
platform: add NV12 fake camera source
docs: record phase 0 gate results
ci: build host preview and run golden hashes
```

## 6. CI

`.github/workflows/ci.yml` runs on every push and pull request:

- configure + build on Ubuntu with Mesa EGL/GLES
- `ctest` including the golden pattern hash
- offscreen EGL preview smoke test
- `clang-format` check on C sources (advisory until Phase 1)

Device farms (Android emulator, physical devices, macOS/iOS) are added per phase.

## 7. Definition of done for a task

- Code merged to the phase branch.
- Test or a runnable check added.
- Docs updated if behavior or setup changed.
- No new warnings in the project's own sources.
