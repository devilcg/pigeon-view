# `test_disp` argument grammar (Task B-T3)

`test_disp` is the goggle's own display-test binary. pigeon-view's TEST_DISP backend
(`src/pv_plane.c`) drives a display plane through it, and it is the zero-code Stage-B
Step-2 fullscreen proof (`docs/stage-B-plan.md`).

## What is traced (from OpenDJI §10 examples)

The only confirmed invocations are the ones in OpenDJI's plane-6 recipe:

```
test_disp scale     6 1 0   0   1280 720
test_disp planecrop 6 1 320 180 1280 720
test_disp pushframe /data/local/tmp/canvas.raw 6 13 640 360
```

Reading those against the plane-6 API (`duss_hal_display_aquire_plane`,
`plane_scale_set` ioctl `0xc4204476` `{enable, vsfirst, type, hsize, vsize}`,
`plane_crop_set` ioctl `0xc4204472` `{x, y, w, h}`, `push_frame(disp, plane, buf)`):

| Subcommand | Observed form | Best-fit meaning (⚠️ = confirm on device) |
|---|---|---|
| `scale`     | `scale <plane> <enable> <?> <?> <hsize> <vsize>` | plane id; enable=1; two fields (⚠️ likely `vsfirst`,`type`); output size `hsize x vsize` |
| `planecrop` | `planecrop <plane> <enable> <x> <y> <w> <h>` | plane id; enable=1; crop/placement rect on the 1920×1080 canvas |
| `pushframe` | `pushframe <file> <plane> <fmt> <w> <h>` | raw frame file; plane id; **`13` = pixel-format code (⚠️)**; source `w x h` |

In the example a 640×360 source (`pushframe ... 640 360`) is scaled to 1280×720
(`scale ... 1280 720`) and placed at (320,180) — i.e. the VOP scaler does the upscale.

## What is NOT confirmed (do on hardware — B-H1)

1. The two middle `scale` fields (`1 0` → enable + ?): run `test_disp` (or `test_disp scale`)
   with no/bad args to print its usage string, and read the real field names.
2. The `pushframe` format code `13` — which pixel format (NV12? RGB?). The usage
   string, or trying a known-format raw frame, settles it. This drives
   `PV_TESTDISP_PUSH_FMT` in `src/pv_plane.c`.
3. Whether `test_disp` exists at `/system/bin` or `/vendor/bin` on the Pigeon host
   (porting-checklist #2,#4).

## How to capture the real grammar

On a rooted G2 (B-H1):

```sh
adb shell test_disp            # usage
adb shell test_disp scale      # subcommand usage, if any
adb shell 'test_disp 2>&1 | head -40'
```

Paste the output here and replace the ⚠️ rows above with the exact field names. Until
then, `scripts/bench_check.sh` and `src/pv_plane.c` use the observed forms verbatim.
