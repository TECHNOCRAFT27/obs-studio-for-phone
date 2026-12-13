# Phase 5 — v1.1 (post-launch)

Status: **one of eight planned items shipped (HEVC).** The rest are listed
with their concrete blockers so they can be picked up deliberately rather
than half-started.

| Item | State | Notes |
|---|---|---|
| HEVC | **done (Android)** | `mobile_mediacodec_hevc` encoder (settings `codec=hevc`), MP4 via obs-outputs HEVC muxing, FLV/RTMP HEVC carriage (`ENABLE_HEVC`, rtmp-hevc). Falls back to H.264 when the device has no HEVC encoder. UI toggle persists. iOS: `ios_videotoolbox_hevc` written, unverified (phase-3.md). |
| Adaptive bitrate | not done | Encoder bitrate is user-set (live-adjustable). True ABR needs a bandwidth estimator feeding `mobile_engine_set_bitrates` — the plumbing exists, the estimator doesn't. |
| SRT | blocked | Needs libsrt built for Android and added to deps; not currently vendored. |
| WHIP | blocked | Needs the WebRTC stack (obs-webrtc plugin + libdatachannel); not vendored. |
| AV1 | blocked | Needs an AV1 hardware encoder path per-SoC (MediaCodec `video/av01` where present) plus the AV1 muxing already in obs-outputs; encoder side not written. |
| Replay buffer | not done | Needs ring-buffer segment management over the MP4 output (segment rotation + concatenation policy). `_start_recording` stop/start per segment is possible with today's API but segment joining needs a muxer pass; designed but not implemented. |
| obs-websocket remote | not done | The plugin is large (Qt-free core exists upstream but pulls networking deps); a minimal in-house alternative (HTTP control on localhost) was considered and deferred with it. |
| Vertical templates | partially | Preview/canvas already follow the display orientation (camera rotation + screen-share resize); named templates (9:16-safe canvas presets) are UI work only. |
| Media-file source | blocked | Needs FFmpeg decode support; the Android deps FFmpeg is built demux-only (no decode path for `obs-ffmpeg` media source). |
| Captions | not done | No caption source exists in the mobile module set. |

## Exit gate (from the plan)

Post-launch phase; no gate date. HEVC on Android is the only item claimed
done, and even it is build-verified only (device report pending, like the
rest of Phase 2).
