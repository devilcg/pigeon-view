# AGENTS.md — for AI-assistant contributors

This project is built to be advanced **one small task at a time**, by people each
working with an AI assistant — the model proven by
[shramko-analog-fpv-link](https://github.com/AndriiShramko/shramko-analog-fpv-link).
Most tasks need **no goggle**: they are tracing a source, drafting code, or writing a
test. Hardware tasks are marked and need the owner's bench.

## The golden rules (do not break these)

1. **Never invent logic.** Every method here is ported from a real source named in
   [THIRD_PARTY.md](THIRD_PARTY.md). When you add or change behaviour, trace the actual
   upstream source (file + line / commit) and cite it. If you cannot find the source,
   say so — do not fill the gap with a guess.
2. **Verify what you build.** Mark every claim ✅ traced / ⚠️ verify-on-hardware /
   ❌ blocked. Compile-test code you write. Do not mark something "works" that has only
   been reasoned about — mark it ⚠️ and add it to the porting checklist.
3. **Bench only, never in flight.** Never flash `modem-pub_key`, OTP, efuse, or RPMB.
   Never write TX/PA registers (receive-only RF). Never write `/system`. Keep everything
   volatile/ephemeral (gone on power-off).
4. **Never ask the owner for passwords or keys**, and never run anything on a live
   goggle or drone without the owner present and watching. Root/flash steps are the
   owner's to run.
5. **Small, reversible PRs.** One task, one branch, one PR. Update
   [docs/porting-checklist.md](docs/porting-checklist.md) / [docs/attack-map.md](docs/attack-map.md)
   with what you traced or verified.

## How to pick up a task

1. Open [docs/tasks.md](docs/tasks.md). Pick an **unclaimed** task — prefer a
   `[no-hardware]` one unless you have a rooted G2 on the bench.
2. Read the sources it names (THIRD_PARTY.md tells you which repo/commit).
3. Do it in a branch; cite sources in the commit; open a PR.
4. Record findings in the checklist/attack-map. Leave the next person a clear state.

## Repo map

- `README.md` — mission + the B/C stages.
- `docs/attack-map.md` — the full traced attack map (root → inject → fullscreen → internal SDR).
- `docs/stage-B-plan.md` — Stage B build steps, each with a verify gate.
- `docs/plane6-push-pipeline.md` — the traced `push_frame` / plane-6 / VOP-scaler frame path.
- `docs/porting-checklist.md` — the hardware unknowns (fill results here).
- `docs/tasks.md` — the task backlog (this is where you start).
- `scripts/bench_check.sh` — read-only probes that answer the Stage-B unknowns on a rooted G2.
- `THIRD_PARTY.md` — every upstream source and license.

## What this project is NOT

Not a Virtual-Flight bridge (that is [goggles2-android-bridge](https://github.com/devilcg/goggles2-android-bridge),
and it already works, windowed). Not a permanent firmware mod. Not an external-VRX box.
