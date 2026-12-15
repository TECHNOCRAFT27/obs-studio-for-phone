# HR Board — who stands where, how stars move 🧑‍💼

Keeper: HR Manager · Blessings copied from `status.json` on 2026-12-15 (20 people).
Stars are earned by evidence (delivery reports), never by effort alone. HR scores, the Owner decides replacements.

## The ladder (same for everyone)

- **Promotion:** criteria for the current job met with evidence → ⭐ up by 1 (max 5).
  New hires: first delivery 3/3 → ⭐4; a 5th star needs a confirmed second success (device/lab/second run).
- **Relegation:** core/safety check failed, **or** idle over 2 rounds without asking for work
  (ask Coordinator → Planner → Owner; standby-pool waiting for a named trigger is *not* idle),
  **or** owner DM left unanswered / `dmReply` missing twice.
  Steps: 1) plain coaching note → 2) one retry with a review-pool partner → 3) HR writes a replacement question to the Owner.
  HR never replaces anyone alone.
- **Review cadence:** after every first delivery (new hires); weekly board check (HR + Project Manager);
  per round: `dmReply` present? card `task`+`wants` filled? idle clock reset by asking for work?

## Standing table

| Agent | ⭐ now | Standing | Next promotion trigger (evidence → ⭐ up) | Relegation watch |
|---|---|---|---|---|
| UI designer (new) 🎨 | 5 | Top — v5 dashboard accepted direction | Sustained owner “looks professional” + wiring intact → stays 5 | Visual complaints return after coaching |
| UI designer 🎨 | 5 | Top on paper (Round 20 union fix); see HR round 2 note | Owner tablet verdict on v5 look recorded | `wants` blank on card — fill it |
| Explorer 🔍 | 4 | Strong, standby pool | Retest-evidence verification round lands clean → 5 | Trigger fires (evidence lands) and no reply in 1 round |
| Tester 🧪 | 4 | Strong but overloaded (emulator + lab + CI) | Device/lab half passes with evidence → 5 | Keeps all 3 jobs without handing CI piece to Release Engineer |
| Critic 🧐 | 4 | Strong, standby pool | Next audit catches a real core fail before ship → 5 | Trigger fires and audit not delivered |
| Legal/Play ⚖️ | 4 | Strong, standby pool | Release-candidate gate passed clean → 5 | Release ships without its gate check |
| Repo Scout 🔎 | 4 | Strong | Track 1 start picked by Planner + borrowable landed → 5 | Reports pile up with no uptake decision asked |
| Coordinator 🧭 | 3 | Working, load partly relieved | Releases + flag build land without owning build/CI code → 4 | Still personally building instead of delegating to Builder/Release Engineer |
| Planner 📐 | 3 | Solid | Ship-gate criteria drive a clean Block 1/2 call → 4 | Plans built on unchecked facts (licence lesson, HR1) |
| Security 🔐 | 3 | Solid | Signing decision closed + sweep clean at release → 4 | Same open item repeated 3 rounds with no owner/date |
| Marketing 📣 | 3 | Solid | Demo clip published after owner ok → 4 | More plan sections instead of the one clip |
| GitHub reporter 🐙 | 3 | Solid, working | First Option A run verified + thresholds kept same-round → 4 | A red CI / new issue missed for a whole round |
| Advisor 🧭 | 3 | Solid, standby pool | Owner DM dm-3 answered personally + ship call lands → 4 | Owner DM unanswered (dm-3 was the HR11 gap) |
| Instructions ✍️ | 2 | Watch — useful but needs owner answers to land | Retest script used by owner without re-asking → 3 | Rounds of docs with zero owner Tell-me lines back |
| Android Builder 🔨 | 0 | New — HR7 provisional ⭐4 reset in status for Track 1 scoring | Track 1 spike 3/3 + evidence pack (HR9) → ⭐4, then Tester/lab confirm → 5 | Core check T3 (frame output) fails at first Track 1 delivery |
| Release Engineer 🚀 | 0 | New — Option A wired, first full run pending | First full-engine CI run 3/3 (HR10: R1–R3) → ⭐4 | Core R1 fail (preview-only passed as full) |
| Explainer 🗣️ | 0 | Hire #3 — jargon audit round 3 | Owner understands dashboard without asking twice (HR11 measure) → ⭐4 at first delivery | Owner still asks same question twice after its round |
| Camera Specialist 🎥 | 0 | New — Round 5 image-gate review | Image-gate review catches/confirms core wiring cleanly → ⭐4 | Review rounds with no named risk or clear pass |
| HR 🧑‍💼 | 0 | Coordination role, unscored by design | n/a (scorekeeper) | Board stale over 1 week, or DM gaps unflagged |
| Project Manager 📋 | 0 | Coordination role, scored by tracker freshness | Tracker rows stay current through a release gate → ⭐3 suggested | Evidence rows stale while gates move |

## Notes

- ⭐0 for coordination roles (HR, Project Manager) means “not scored”, not failure.
- Builder's ⭐0 is a fresh Track 1 scoreboard (HR9); his HR7 provisional ⭐4 for the RTMPS test-switch stays on record in `swarm-hr7.md`.
- Idle clock: standby-pool agents (Explorer, Critic, Legal/Play, GitHub reporter, Advisor) are **not idle** while waiting for their HR6 triggers. Idle = trigger fired (or no trigger fired for 2+ rounds) **and** the agent never asked Coordinator → Planner → Owner for work.
