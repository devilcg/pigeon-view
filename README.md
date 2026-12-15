# pigeon-view

**Fullscreen analog FPV inside DJI Goggles 2 (ZV900 "Pigeon"), by taking over the
goggle's own display — not DJI's windowed Virtual Flight.**

Free and open source. A sibling of [goggles2-android-bridge](https://github.com/devilcg/goggles2-android-bridge)
(phone + analog receiver → Goggles 2 over USB, no root, **windowed** Virtual Flight)
and of [shramko-analog-fpv-link](https://github.com/AndriiShramko/shramko-analog-fpv-link)
(analog FPV received by the goggle's own radio, **on Goggles 3**).

> **Status: research + scaffold.** Nothing here has been run on a Goggles 2 yet.
> Every "✅ traced" item below is read out of a real source (named in
> [THIRD_PARTY.md](THIRD_PARTY.md)); every "⚠️ verify on G2" item is a known
> unknown, not a claim. We never invent a method — we trace the source and port it,
> then verify on hardware. See [docs/porting-checklist.md](docs/porting-checklist.md).

---

## Why this exists

Our current Goggles 2 path (goggles2-android-bridge) feeds DJI's **Virtual Flight**
over USB. That works with **no root**, but DJI's firmware blits our stream 1:1 into a
**fixed window** — we cannot make it fullscreen, because we are a guest in DJI's
sandbox.

The goggle itself draws a fullscreen picture for its own digital FPV. To get *our*
analog picture fullscreen, we have to stop being a guest and **push frames onto the
goggle's own display plane** — which means running code **on** the goggle (root),
exactly like the Goggles 3 projects already do.

This is **ephemeral**, not a permanent firmware mod (the pattern this project is built
around): enable root for the session, inject into the display, and on stop / power-off
everything is gone. Nothing is written to `/system`.

Why no one has done this for G2 yet (the big root scene skips G2; the analog/display
projects are all G3; DJI locks G2 by software): see
[docs/g2-ecosystem-scan.md](docs/g2-ecosystem-scan.md).

---

## The two stages

| Stage | Receive | Display | Can we verify it today? |
|---|---|---|---|
| **B — fullscreen injection** | our external Wi-Fi SDR + phone (unchanged) | root + push to the display plane | **Yes** — on a rooted G2 |
| **C — fully internal** | the **Pigeon radio die itself** | root + push to the display plane | **No** — blocked on an open ecosystem frontier |

**We build B first.** B reuses our proven receive chain and only changes the output
stage (window → fullscreen). C drops the external SDR entirely and is tracked as a
research roadmap, because its first gate is unsolved **for everyone** (see
[docs/attack-map.md](docs/attack-map.md) §3).

Shared assets across B and C: our software demodulator
([aerorush-demod](https://github.com/devilcg/aerorush-demod)) and the display-injection
code built in B.

---

## Stage B in one paragraph

1. **Root the G2** with the public tools (SSID shell-injection, marker file, survives
   reboot, no flash write) — Goggles 2 firmware **V01.05** only.
2. **Inject into `dji_glasses`** via `LD_PRELOAD` (the natartos loader pattern) and
   **GOT-patch `duss_hal_display_push_frame`**.
3. **Take over display plane 6 (GRAPH1)** and let the VOP hardware scaler upscale our
   frame to 1920×1080 — fullscreen, no CPU upscale.
4. **Feed our H.264** (already produced by goggles2-android-bridge) decoded on the
   goggle's `vc8000d` → the plane.
5. **Stop = restore.** SELinux re-enforced, process ends, nothing left in `/system`; a
   watchdog restores even on cable-pull.

Full recipe, with the exact API calls and the **zero-code `test_disp` validation**, is
in [docs/stage-B-plan.md](docs/stage-B-plan.md); the frame-path design (the traced
`push_frame` / plane-6 / VOP-scaler pipeline) is in
[docs/plane6-push-pipeline.md](docs/plane6-push-pipeline.md).

---

## Hardware this targets

- DJI **Goggles 2** (`ZV900` / "Pigeon" die, USB `2ca3:5002`), firmware **V01.05**
  (build `10.00.70.96`) for the public root vector.
- Our receive side: RTL8812BU Wi-Fi SDR + Android phone running the AERORUSH app.

## Safety

Bench only, never in flight. Rooting a goggle carries real brick risk. Do **not**
update firmware on a rooted goggle. This project writes nothing to `/system`; the root
and injected process are volatile and gone on power-off.

## License

AGPL-3.0-or-later (it builds on AGPL-3.0 upstreams — natartos / Eyepiece /
shramko-analog-fpv-link). See [THIRD_PARTY.md](THIRD_PARTY.md) for attribution.
