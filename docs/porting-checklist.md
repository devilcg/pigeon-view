# G2 porting checklist — the known unknowns

The display-injection method is proven on Goggles 3 (Sparrow2). These are the things
that must be **verified on a rooted Goggles 2 (Pigeon)** before Stage B is real. Each is
a yes/no bench check, not a claim. Fill in the result + date as we test.

## Blocking for Stage B

| # | Unknown | How to check | Result |
|---|---|---|---|
| 1 | Does G2 have the display lib with `duss_hal_display_push_frame`? (G3 = `libdisp_eng.so`) | `grep` the symbol in the goggle's `/system/lib*`; confirm the library name on Pigeon | ⬜ |
| 2 | Are the `1920×1080` dmabufs visible in `dji_glasses`' `/proc/self/maps`? | after inject, dump maps, look for `8294400`-byte regions | ⬜ |
| 3 | Does `dji_glasses` accept `LD_PRELOAD` on the Pigeon host? | `stop dji_glasses` + restart with the loader; check it stays up | ⬜ |
| 4 | Is `test_disp` present and does plane 6 + scaler fill the screen? | the Step-2 zero-code test in [stage-B-plan.md](stage-B-plan.md) | ⬜ |
| 5 | Is the goggle firmware **V01.05** (rootable)? | DUML `00/01` identity sweep → `zv900 gl Ver.05` | ⬜ |
| 5b | SELinux permissive on the G2 host: does `setenforce 0` work, or is a devmem write to `selinux_state` needed (as on G3)? | `scripts/pigeon_deploy.sh` [1/6]; `getenforce` after | ⬜ |

## Blocking for Stage C (research)

| # | Unknown | How to check | Result |
|---|---|---|---|
| 6 | Can we cross the service-domain boundary (beat `-1007`)? | patched `normal.img` via LK (fail-open gate) or `dji_amt` auth path | ⬜ |
| 7 | Does the Pigeon LK accept a re-encrypted `normal.img` **without** `modem-pub_key`? | rebuild IM*H v2 (keyless checksums + content key), `brload` + `fastboot flash modem-normal`, do NOT flash pubkey | ⬜ |
| 8 | Exact DUSS `cmd_set`/`cmd_id` for `SDR_DEBUG_READ/WRITE`, `SET_ANALOG_MODE`, `SEARCH`, `SELECT` | extract from Pigeon `dji_sys`/`dji_hdvt_gnd` binaries | ✅ C-T2: [extracted](c-t2-sdr-cmd-reference.md) from OpenDJI (2026-12-15) |
| 9 | Can the Pigeon AP sustain the ~1000 records/s the G3 path needs? | once SDR read is live, measure records/s + time-coverage | ⬜ |

## Hard safety rails (never cross)

- Bench only, never in flight.
- Back up `/vendor/modem_firmware/pigeon/*` and `/cali/sdr/*` before any Pigeon flash.
- **Never** flash `modem-pub_key`, or write OTP / efuse / RPMB.
- **Never** write TX / PA registers (receive-only RF).
- **Never** write `/system`. Keep everything volatile / ephemeral.
- Do **not** update firmware on a rooted goggle.
