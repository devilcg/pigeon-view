# Task backlog

One task = one branch = one PR. `[no-hardware]` tasks need no goggle; `[bench]` tasks
need a rooted Goggles 2 and the owner present. Claim a task by opening a PR titled with
its id. Keep the golden rules in [../AGENTS.md](../AGENTS.md).

Status: ☐ open · ◐ in progress · ☑ done.

## Stage B — fullscreen injection (external SDR unchanged)

### No hardware (trace + draft now)

- ☐ **B-T1 [no-hardware]** Trace natartos `deploy_goggles3.py` end to end (SELinux
  permissive, `/vendor` rw, push, inject, USB forward) and draft `pigeon_deploy` adapted
  for Pigeon paths. Cite the natartos lines. Do not invent paths — mark any G2 path ⚠️.
- ☐ **B-T2 [no-hardware]** Trace `eyepiece_bridge`'s OMX decode setup
  (`OMX.dji.video_decoder.avc.vc8000d`, buffer alloc, tunnel/Idle order, NV12 stride) and
  draft the decode stage of `pigeon_bridge`. Compile against stub headers only.
- ☐ **B-T3 [no-hardware]** From the G3 `test_disp` (strings/usage), pin the exact
  `scale` / `planecrop` / `pushframe` argument grammar and document it next to
  `scripts/bench_check.sh`'s manual block.
- ☐ **B-T4 [no-hardware]** Write the plane-6 wrapper in C: `aquire_plane(6)` +
  `dfb_alloc_buffer` + `plane_scale_set` (`0xc4204476`) + `plane_crop_set` (`0xc4204472`)
  + `push_frame(disp,6,buf)`. Compile-only against stubs; mark every symbol ⚠️ until B-H1
  confirms the lib.
- ☐ **B-T5 [no-hardware]** Define the H.264 transport (`[u32le len][Annex-B AU]`, Eyepiece
  EP-style) and add the sender in goggles2-android-bridge (feed the same H.264 we already
  produce).
- ☐ **B-T6 [no-hardware]** Package the public root step (GxVRX / OpenDJI `zv900_ssid_root`)
  as a documented, auditable helper or a clear "use their tool" doc. No new exploit code.

### Bench (rooted G2 + owner)

- ☐ **B-H1 [bench]** Run `scripts/bench_check.sh`; fill porting-checklist #1–#5
  (symbols, `test_disp`, dmabufs, config, fw version).
- ☐ **B-H2 [bench]** The `test_disp` plane-6 fullscreen proof (Stage B Step 2). PASS/FAIL
  + photo. **This is the make-or-break gate for the whole approach.**
- ☐ **B-H3 [bench]** First live `pigeon_bridge` frame to plane 6; then live FPV; measure
  added latency and field rate.
- ☐ **B-H4 [bench]** Verify clean teardown + power-cycle leaves the goggle stock
  (checklist safety rails).

## Stage C — fully internal (drop the external SDR) — research

- ☐ **C-T1 [no-hardware]** Trace OpenDJI `pigeon_unpack.py` + the IM*H v2 container format;
  write up exactly how keyless (content-key-only, no PRAK) `normal.img` re-encryption
  would work, and what blocks it. Feasibility note only — no flashing.
- ☐ **C-T2 [no-hardware]** Extract the exact DUSS `cmd_set`/`cmd_id` for
  `SDR_AP_CMD_SDR_DEBUG_READ/WRITE` (set 3 / id 0x06·0x07), `SET_ANALOG_MODE`, `SEARCH`,
  `SELECT`, `ac103_change_usb_debug_mode` from the Pigeon binaries.
- ☐ **C-T3 [no-hardware]** Plan the service-domain crossing (the `-1007` wall): compare
  the patched-`normal.img`-via-LK route vs `dji_amt`; document preconditions for each.
- ☐ **C-H1 [bench]** Attempt the service-domain exec; on success, read-only
  `SDR_AP_CMD_REQ_SDR_RT_STATUS` validated against `modem_info.sh` (`0xFFFC1000`).
- ☐ **C-H2 [bench]** `SET_ANALOG_MODE` → scan → dump IQ → feed `aerorush-demod` → plane-6.

> Stage C's first gate (C-H1) is unsolved for the whole ecosystem today. Treat C as
> research; do not let it block Stage B.
