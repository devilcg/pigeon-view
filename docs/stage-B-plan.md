# Stage B — build plan (external SDR + fullscreen injection)

Goal: our existing analog receive chain unchanged, output stage changed from DJI's
windowed Virtual Flight to a **fullscreen push onto the goggle's display plane**.

Our principle: trace the source, don't invent; build in small steps; **verify each step
on hardware before the next.**

---

## Step 0 — confirm the goggle is rootable

- Read the G2 firmware version (DUML `00/01`, or the goggle's About screen). The public
  root vector needs **V01.05** (`10.00.70.96`). V01.14 is patched (unless root was
  carried from V01.05 via OpenG2).
- **Verify:** identity DUML version sweep over `2ca3:0020` → expect `zv900 gl Ver.05`.

## Step 1 — root (reuse public tools, do not re-derive)

- Run GxVRX (browser) or OpenDJI's `zv900_ssid_root.py`: read SSID → inject
  `'\ntouch /data/enable_uvc\n'` → sync → restore SSID → power-cycle.
- **Verify:** after reboot, diag PID `2ca3:0021` enumerates; `adb shell id` → `uid=0`.

## Step 2 — zero-code fullscreen proof with `test_disp`  ← do this before writing any code

The goggle ships `test_disp`. Prove the plane-6 + scaler path with **no custom code**:

```sh
# push a raw frame to plane 6, scale it up, see if it fills the lenses
test_disp scale 6 1 0 0 1280 720
test_disp planecrop 6 1 320 180 1280 720
test_disp pushframe /data/local/tmp/canvas.raw 6 13 640 360
```

- **Verify:** the raw frame appears **fullscreen** (scaled), not in a corner.
- **This is the make-or-break test for Stage B.** If plane-6 + the VOP scaler behave on
  the Pigeon the way they do on Sparrow2, fullscreen is proven here, cheaply. If
  `test_disp` is absent or the plane behaves differently, that is the real first finding
  — record it in the porting checklist and stop before writing the pipeline.

## Step 3 — the injection scaffold (port natartos pattern)

Only after Step 2 passes:

1. `natartos_loader.so`-style `LD_PRELOAD` into `dji_glasses`; load our overlay mod via
   `natartos_mod_init(dlsym)`; wire `natartos_health_signal` to a watchdog.
2. Resolve and **GOT-patch `duss_hal_display_push_frame`** in the Pigeon's display lib
   (G3 uses `libdisp_eng.so` — **verify the G2 library name and that the symbol is
   there**, porting checklist #1).
3. Acquire plane 6 with a real buffer: `dfb_alloc_buffer` + `duss_hal_display_aquire_plane`
   (the scanned dmabufs have no `duss_hal_mem` handle, so allocate our own).

## Step 4 — the frame pipeline

1. Our side already produces **H.264** (goggles2-android-bridge / fpvDROID
   goggles2-output). Deliver it to the goggle (TCP, the Eyepiece-style path).
2. Decode on the goggle's `vc8000d` → NV12.
3. `plane_scale_set` (ioctl `0xc4204476`) + `plane_crop_set` (ioctl `0xc4204472`) +
   `push_frame` at video rate.
- **Verify:** live FPV appears fullscreen; measure added latency vs the windowed path;
  confirm a smooth field rate (not the low-duty choppiness Stage C fights).

## Step 5 — clean teardown

- On stop: remove `fb_override`/`fb_shared`, restore SELinux to enforcing, end the
  injected process. On power-off everything is gone. Watchdog restores on cable-pull.
- **Verify:** after stop and after a power-cycle, the goggle is byte-for-byte its own
  stock state; nothing in `/system`.

---

## What is reused vs new

- **Reused (do not reinvent):** root (GxVRX/OpenG2), the loader/overlay/eyepiece pattern
  (natartos), our H.264 chain, our `aerorush-demod`.
- **New (the actual work):** the plane-6 buffer allocation + `push_frame` pipeline, and
  the G2 port of the GOT-patch target.

## Deploy UX — Try / Keep / Remove (target)

Mirror the ephemeral-install UX that Shramko Goggles Link shipped for G3 analog in
**v1.7.1** (one button, reversible), since our deploy is the same inject-then-restore
pattern. `scripts/pigeon_deploy.sh` already has `deploy` + `stop`; the end state:

- **Try** — install + run until the goggle is powered off (nothing persistent). This is
  `pigeon_deploy deploy`; power-off clears it.
- **Keep** — stage the files + make it start on boot, until the user presses **Remove**.
  Remove restores the pre-install start-up from a copy taken before the install; after a
  power-cycle the goggle is stock. (Adds a persist + a saved-stock-copy step to deploy.)
- **Remove / Clean up** — `pigeon_deploy stop` plus deleting the staged `/vendor/natartos`
  files and restoring any changed start-up.

Rules carried from v1.7.1: while our output runs or is kept, do not also start DJI's
Virtual Flight over it; read the goggle's state at start and refuse to stack. Everything
stays off `/system`; Keep is reversible by design. This is UX layered on the verified
Stage-B pipeline — it is **not** a reason to persist anything before B-H2 passes.

## Open unknowns → [porting-checklist.md](porting-checklist.md)
