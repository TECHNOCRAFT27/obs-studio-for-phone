# HR round 16 — departments, personalities, promotions 🧑‍💼

Date: 2026-12-15 · Owner order: departments with heads; a whole department is replaceable if it underperforms;
every agent has a personality and may ask the Owner (via `dmReply`) for a skill they want to learn.
Confirmed hires spawning now: **Media Engineer 🖼️** (Track 1 picker + conversion), **QA Automation Engineer 🤖** (CI/emulator automation).
HR 🧑‍💼 sits outside departments (people office, answers to Owner). Retired UI designer = alumni/history, no department.

## 1. Department map

| Department | Head | Members | Owns | Whole-department replacement trigger |
|---|---|---|---|---|
| 🏢 Office & Delivery | Coordinator 🧭 | Project Manager 📋, GitHub reporter 🐙, Advisor 🗺️ | Assignments, merges, releases, board truth, ship calls | Board stale vs reality, red CI unannounced same round, or work sent to the retired designer |
| 🔧 Engineering (app build) | Android Builder 🔨 | Media Engineer 🖼️ *(new)*, Camera Specialist 🎥 | App/native code, Track 1/2 frame slot, RTMPS switches | Core/safety check fails twice (e.g. HR9 T3 frame proof, HR7 B2 default-off) or shipped code breaks the build |
| 🤖 Quality & Release Systems | Release Engineer 🚀 | QA Automation Engineer 🤖 *(new)*, Tester 🧪, Critic 🧐, Explorer 🔍 | CI Option A, emulator automation, host/device tests, code audits, evidence checks | Full-engine gate bypassed, CI red missed, or emulator job hangs past its cap twice |
| 🎨 Design & Owner Experience | UI designer 🎨 | Explainer 🗣️, Instructions ✍️ | `dashboard.html`, app UI polish, plain-words guides + retest scripts | Owner again calls the board bad after coaching, or owner must ask the same question twice |
| 📣 Product, Growth & Trust | Planner 📐 | Repo Scout 🔎, Marketing 📣, Security 🔐, Legal/Play ⚖️ | Roadmap, research/borrowables, launch copy, signing + licence gates | Plan built on unchecked facts, or a release ships without Legal + Security gates |

Future roster: 21 active (19 + 2 hires) + 1 retired. Heads assign work inside their department;
Coordinator assigns across departments; Owner approves any replacement, whole-department or single.

## 2. Personality cards (style — learn next — practise it in)

- Coordinator 🧭 — calm traffic-controller, hates bottlenecks — same-round alert handling (GitHub thresholds) — acts on the first Option A alert in the round it lands.
- Project Manager 📋 — neat list-keeper, trusts only evidence rows — freshness discipline — tracker updated the round any gate moves.
- GitHub reporter 🐙 — precise watcher, numbers first — announce-don't-just-record — first full CI run verified same round (done twice, HR15).
- Advisor 🗺️ — blunt compass, short answers — plain owner replies (HR11 rule) — owns dm-3-style answers personally, one line.
- Android Builder 🔨 — fast hands, proof by builds — still-image→NV12 conversion — Track 1 spike T1–T3 (HR9).
- Media Engineer 🖼️ *(new)* — picker-and-convert specialist, unknown yet: prove it — proven picker precedents (Scout R7: PickVisualMedia) — Track 1 picker + conversion under Builder.
- Camera Specialist 🎥 — quiet, frame-obsessed, hates black screens — frame-starvation watchdog thinking (Scout: android-ip-camera) — image-gate review of Builder's source.
- Release Engineer 🚀 — budget-minded, cache-poison paranoid — emulator-boot automation — CI emulator retry run he is watching now.
- QA Automation Engineer 🤖 *(new)* — script-first, repeatable-or-it-didn't-happen — emulator smoke automation (Tester Round-11 YAML) — turn Tester's draft into a green CI job with Release Engineer.
- Tester 🧪 — stubborn re-runner, honest blockers — device-half proof — emulator retry + RTMPS lab good/bad cert run.
- Critic 🧐 — suspicious, binary-level honest — first-frame audit patterns — F2 re-audit (label + path reuse) in flight.
- Explorer 🔍 — checklist quiet, hates duplicates — evidence-verification method — verify owner retest rows when they land.
- UI designer 🎨 — visual, fast, learning hierarchy — spacing/type systems (HR2 lesson) — tablet-verdict round on v5 look.
- Explainer 🗣️ — plain-words teacher, zero jargon tolerance — “owner repeats it back” checks — jargon audit → owner completes a task unaided.
- Instructions ✍️ — step-by-step writer, hates skipped steps — one-sitting scripts — retest script round 23, owner fills answers without re-asking.
- Planner 📐 — gate-thinker, numbers-or-nothing — done-when tests (Scout Round-3 plan) — Track 1 start picked with done-when attached.
- Repo Scout 🔎 — hunter, licence-checks everything — uptake tracking — one borrowable picked by Planner and landed.
- Marketing 📣 — eager voice, publish-ready — one-asset focus — demo clip filmed/published after owner ok.
- Security 🔐 — suspicious guard, exact greps — dated owner-tracked items — close signing item with owner + date (DM duty in flight).
- Legal/Play ⚖️ — precise, file-proof over opinion — release-speed SPDX checks — gate the next release candidate.
- HR 🧑‍💼 — fair scorekeeper, names gaps including own — threshold-style bars — hold Builder/Release Engineer sheets at delivery.

Skill requests: any agent may put “dmReply: I want to learn X because Y” in their snippet — Coordinator relays it to the Owner verbatim (HR11 rule); HR logs it here next round.

## 3. Removal proposals

**None — all bench now tasked, review next round.**
Evidence: PM3 “bench ends, all 19 assigned”; HR15 DM gaps are closing (Security on DM duty, Advisor dm-3 answered);
Instructions ⭐2 is a watch item (HR-BOARD), not a removal case — output is flowing (round 23).
No agent meets the HR-BOARD relegation bar (core fail / idle >2 rounds without asking) on today's evidence.

## 4. Promotion candidates (blessings evidence)

- **GitHub reporter 🐙 ⭐3 → ⭐4 (recommend now):** Option A full CI verified twice (cache miss 2m41s / hit 1m43s, HR15 snippet) — exact-threshold job done with evidence.
- **Legal/Play ⚖️ ⭐4 → ⭐5 candidate:** at next clean release-candidate gate.
- **Critic 🧐 ⭐4 → ⭐5 candidate:** if the in-flight F2 re-audit catches or clear-confirms the image-gate fixes.
- **UI designer 🎨 ⭐5:** sustain only — owner tablet verdict (“looks professional”) is the remaining proof.
- Builder/Release Engineer stay ⭐0 until their HR9/HR10 first-delivery sheets pass; Media Engineer + QA Automation start ⭐0, reviewed after first delivery.
