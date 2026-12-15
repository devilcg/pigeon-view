# Rooting the Goggles 2 for pigeon-view (Task B-T6)

pigeon-view needs root ADB on the **Goggles 2 host** so it can push the loader, inject
into `dji_glasses`, and drive the display plane (Stage B). This project **does not ship
its own root exploit** — rooting is a solved, public step, so we point you to the
existing open-source tools and you run them yourself.

> You root your own goggle. We never ask for your passwords or keys, and we don't
> automate the exploit here.

## Use one of the public tools

| Tool | What it is | Notes |
|---|---|---|
| **[Twotoz/GxVRX](https://github.com/Twotoz/GxVRX)** | Browser (WebUSB) root-ADB tool for Goggles 2 | Easiest; runs in a browser. |
| **[unRealityWorks/OpenG2](https://github.com/unRealityWorks/OpenG2)** | ZV900 root project | Can carry root from V01.05 across the official update to V01.14. |
| **OpenDJI** `zv900_ssid_root` | The same public vector, bench-verified | Research tooling. |

All three use the **same publicly documented vector** (an SSID-field shell injection in
the wireless module that plants a persistent root-ADB marker). We reference it, we do
not reproduce the payload — follow the tool's own README.

## Firmware gate (check first)

- Rootable: **Goggles 2 firmware V01.05** (build `10.00.70.96`).
- Patched: **V01.14** (`10.00.81.97`) — not directly rootable; OpenG2 carries root from
  V01.05 across the official update.
- Check your version: `scripts/bench_check.sh` step 0, or the goggle's About screen, or
  a DUML `00/01` identity sweep (expect `zv900 gl Ver.05`). See porting-checklist #5.

## After root

A rooted G2 enumerates a diagnostic ADB device (PID `2ca3:0021`). Confirm:

```sh
adb shell id        # expect uid=0
```

Then `scripts/pigeon_deploy.sh` (Task B-T1) takes over: SELinux permissive, push,
inject, start the bridge.

## Safety (read before rooting)

- **Bench only, never in flight.**
- **Do not update firmware on a rooted goggle** — updates from a rooted unit are
  unverified and risk a brick.
- pigeon-view writes nothing to `/system`; the root marker and injected process are
  the tool's / this project's, and the injection is volatile (gone on power-off).
- Rooting carries real brick risk and is your decision on your own hardware.
