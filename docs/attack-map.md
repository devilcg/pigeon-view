# Attack map — how fullscreen analog gets onto Goggles 2

Everything here is traced from a real source (see [../THIRD_PARTY.md](../THIRD_PARTY.md)).
Markers: ✅ traced/verified in a source · ⚠️ verify on G2 hardware · ❌ blocked today.

---

## 1. Why Virtual Flight can't be fullscreen

DJI's display config `zv90x_gui_disp.json` is `1920×1080` ARGB8, `GRAP0` plane, `lcdc`
composer (the `zv90x` family **includes ZV900 / Goggles 2**). In Virtual Flight our USB
stream is blitted 1:1 into a fixed window by DJI's firmware. We are a guest; the
firmware owns the layout. ✅

The only way to a bigger picture is to **push frames onto the display plane ourselves**,
which requires running on the goggle (root). ✅

## 2. Stage B — fullscreen via display-plane injection

### 2.1 Root (✅ public, G2 fw V01.05)

- Vector: SSID set command interpolates the name **unescaped into a shell command** in
  the wireless-module handler. Module `0x1b`, write SSID `07/08`, payload
  `'`\n`touch /data/enable_uvc`\n`'`. The marker `/data/enable_uvc` keeps root ADB
  enabled across reboots. No flash write; SSID restored byte-exact.
- Tools: `Twotoz/GxVRX` (browser), `unRealityWorks/OpenG2`, OpenDJI's
  `zv900_ssid_root.py` (bench-verified 2026-12-10). Rooted G2 enumerates diag PID
  `2ca3:0021`.
- Gate: fw **V01.05** (`10.00.70.96`) works; **V01.14 patched** (OpenG2 carries root
  from V01.05 across the official update).

### 2.2 Inject (✅ traced from natartos, ⚠️ verify on G2)

- `natartos_loader.so` is the only `.so` in `dji_glasses`' `LD_PRELOAD`. It `dlopen`s
  each mod and calls `natartos_mod_init(dlsym)`; `natartos_health_signal` feeds a
  watchdog. ✅
- `hook_overlay.so` **GOT-patches `duss_hal_display_push_frame` in `libdisp_eng.so`**
  (install_hook keeps the original via a trampoline), finds the `1920×1080` dmabufs by
  scanning `/proc/self/maps`, and when `/data/local/tmp/fb_override` is set it writes
  the frame from `/data/local/tmp/fb_shared` into the dmabufs. ✅
- `deploy_goggles3.py`: SELinux permissive, `/vendor` rw, push, inject, USB forward —
  ephemeral, never `/system`. ✅

### 2.3 Fullscreen (✅ API traced from OpenDJI, ⚠️ verify on G2)

Push to **display plane 6 (GRAPH1)** and let the VOP hardware scaler upscale — no CPU
upscale. Exact sequence:

```
duss_hal_display_aquire_plane(disp, 6, &plane)
plane_scale_set   (ioctl 0xc4204476)   # {enable, vsfirst, type, hsize, vsize}
plane_crop_set    (ioctl 0xc4204472)   # x, y, w, h on the 1920×1080 canvas
push_frame
```

Caveat: the current blit dmabufs have no `duss_hal_mem` handle, so the plane path needs
a proper buffer via `dfb_alloc_buffer` + `aquire_plane`. ✅ (documented, not yet run)

### 2.4 The source-channel nuance (✅ resolved)

G2's DJI liveview source is `zv900_liveview_pigeon_chn` (G3 uses the `lcdc` channel).
This does **not** affect us: we push our **own** frames to the plane, bypassing DJI's
liveview source entirely. The plane/VOP output is governed by the shared `zv90x` display
config. ✅

## 3. Stage C — fully internal (drop the external SDR)

### 3.1 It already works on Goggles 3 (✅)

`shramko-analog-fpv-link` v0.3.0-alpha: the **goggle's own radio** receives analog,
demodulated and displayed entirely on the goggle, ~90% live time-coverage, radio core
~1012 records/s (target 1000). Runs on the AP with the dump engine + mute-lock (kills
the stock ~0.5 s idle scan), **not** on the DSP. ✅

(Full-rate on-die demod via the DSP stays ❌ "out of reach": custom ISA, no toolchain.
The ~90% AP path is the one that works.)

### 3.2 The Pigeon SDR surface is fully mapped (✅ offline)

`dji_hdvt_gnd` exposes:
- `SDR_AP_CMD_SET_ANALOG_MODE` (set 1 / id 0x2E), `SDR_AP_CMD_SEARCH_REQ` (set 1 / id 0x3F) /
  `SDR_AP_CMD_SELECT_UAV_REQ` (set 3 / id 0x40), `SDR_AP_CMD_REQ_SDR_RT_STATUS`, etc.
- Low-level debug read/write: **set 3 / id `0x06` (read), id `0x07` (write)** —
  core-agnostic (AP0/AP1/DSP0–2/RTA7/M0), address + value.
- Complete reference: see [C-T2 extraction table](c-t2-sdr-cmd-reference.md).

### 3.3 The one blocker (❌ unsolved for the whole ecosystem)

The route to the Pigeon SDR service (`vt_gnd 0x0e`) **exists**, but sending from a root
shell (`u:r:su:s0`) returns `-1007` ("can't find route table vector"): the route table
and its shm belong to the running `dji_sdrs_agent` / `dji_sys` **service domain**, not
to the root shell. Same LSM boundary the G3 track hit. A **service-domain exec** is the
prerequisite — OpenDJI has not crossed it live on the Pigeon yet.

Service-domain routes and their status on ZV900 `10.00.81.84`:
- `sys_perf` hook — ❌ dead · `dji_blackbox 19/31` — ❌ template absent ·
  `0x54/0x30` md-upgrade — ❌ absent on ZV900 · `dji_amt popen(cmdstr)` — ⚠️ real root
  exec but needs ENG/factory or `secure_debug=1` + auth blob.
- **Patched `normal.img` via LK** — ⭐ most reliable: the LK partition gate is
  **fail-open** without `modem-pub_key`, so a re-encrypted (keyless, content-key only)
  radio ramdisk that opens ADB/shell can be flashed. Radio-flash, reversible, doesn't
  touch `/system`.

### 3.4 Stage C roadmap (OpenDJI open-items order)

1. Cross the service-domain boundary (patched `normal.img` via LK is the lead route).
2. ✅ **C-T2 (done):** Extract exact cmd_set/id for `SDR_DEBUG_READ/WRITE`, `SET_ANALOG_MODE`, `SEARCH`,
   `SELECT` → see [cmd reference table](c-t2-sdr-cmd-reference.md).
3. Open a Pigeon shell → enable ADB (`sys.usb.config`+adb, RNDIS `192.168.100.2:5555`).
4. Map live SDR registers (read-only first; **no TX/PA/OTP writes**).
5. `SET_ANALOG_MODE` → scan → dump IQ → **aerorush-demod** → plane-6 display.
