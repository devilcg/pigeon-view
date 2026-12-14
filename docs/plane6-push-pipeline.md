# Stage B — the display-push pipeline (design)

How our frame actually reaches the lenses. Everything marked ✅ is traced from a real
source; ⚠️ is an inference to confirm on G2; nothing here is run yet.

Sources: `natartos` `mods/overlay/mod.c` (the hook), OpenDJI §10 (plane-6 recipe) and
`analog-cpu-re.md` (`duss_hal_display_push_frame`). See [../THIRD_PARTY.md](../THIRD_PARTY.md).

---

## 1. The one function everything goes through (✅ traced)

```c
int duss_hal_display_push_frame(void *display_handle, int plane_id, void *frame_buf);
```

It **already takes `plane_id`.** That is the whole key: pushing to a plane is a first-class
operation, and `test_disp` drives it from a standalone process. Returns 0 on success.

## 2. Two strategies seen in the wild

### 2a. natartos — hook + full-res dmabuf paint (✅ traced, G3)

`natartos_mod_init` resolves the real `push_frame` via `dlsym(RTLD_NEXT, ...)`, then
`install_hook()` writes a **single atomic 4-byte `B` detour** over its first instruction
(a leaf dispatcher, position-independent), with a trampoline to call the original. The
hook body:

```c
int duss_hal_display_push_frame(void *h, int plane_id, void *fb) {
    natartos_health_signal++;              // watchdog
    if (g_inject_active) return 0;         // we paint the scanout dmabufs directly;
                                           // swallow the compositor's submit (no flicker)
    return g_real_push_frame(h, plane_id, fb);
}
```

An inject thread scans `/proc/self/maps` for the `1920×1080×4` dmabufs and `pread64`s
each frame from `/data/local/tmp/fb_shared` straight into them. **Source must already be
full 1080p** — no scaler. Control via `fb_override`/`fb_shared` flags; teardown restores.

### 2b. OpenDJI — dedicated plane 6 + VOP scaler (✅ API traced, G3)

Acquire a **separate overlay plane (6 / GRAPH1)** and let the VOP hardware scaler upscale
a **smaller** source to 1920×1080 — no CPU upscale, no fight with the UI's GRAP0 plane:

```
duss_hal_display_aquire_plane(disp, 6, &plane)
plane_scale_set (ioctl 0xc4204476)   {enable, vsfirst, type, hsize, vsize}
plane_crop_set  (ioctl 0xc4204472)   {x, y, w, h}
push_frame(disp, 6, buf)
```

Caveat (✅): the scanned blit dmabufs have no `duss_hal_mem` handle, so a plane buffer
must be allocated with `dfb_alloc_buffer` + `aquire_plane` — not reuse 2a's buffers.

## 3. Our choice for G2 — plane 6 (2b), with 2a as fallback

Why plane-6 first:
- Our analog source is small (NTSC ~720×480 / the demod canvas), so the **VOP scaler
  doing the upscale is free** — we never move 1080p frames on the CPU.
- A dedicated plane coexists with the stock compositor (OpenDJI: a 20 Hz plane push is
  "not a compositor client submission", no 1080p recomposite). Less to fight.
- **`test_disp` proves this exact path with zero code** (Stage B Step 2) before we build.

Fall back to 2a (hook + full-res paint) only if, on G2, plane 6 cannot be independently
owned while `dji_glasses` holds the display (⚠️ the ownership question — see §5).

## 4. The pipeline (standalone receiver, eyepiece_bridge-shaped)

```
[phone/PC]  H.264 (we already produce this)
     │  TCP  [u32le len][Annex-B AU]        ← eyepiece EP-style framing
     ▼
[goggle] pigeon_bridge (our binary, runs rooted on the goggle)
     │  1. open display, duss_hal_display_aquire_plane(disp, 6, &plane)   ✅ API
     │  2. dfb_alloc_buffer(...) → NV12 plane buffer (w×h = source size)  ✅ API
     │  3. OMX decode: OMX.dji.video_decoder.avc.vc8000d → NV12 into buf  ✅ (eyepiece path)
     │  4. plane_scale_set + plane_crop_set  (scale source → 1920×1080)   ✅ ioctls
     │  5. push_frame(disp, 6, buf)  per decoded frame                    ✅ signature
     ▼
[lenses] fullscreen
```

Reused: the loader (`natartos_loader.so`) to land in a rooted context and resolve the
display symbols via `dlsym`; the OMX decode chain from `eyepiece_bridge`; our H.264
producer; our `aerorush-demod` (Stage C).

New code = steps 1,2,4,5 wired as a loop at video rate + the TCP receiver. Small.

## 5. Open questions to settle on hardware (⚠️)

1. **Display ownership.** Can `pigeon_bridge` acquire plane 6 as a standalone process
   while `dji_glasses` runs (like `test_disp`), or must we `LD_PRELOAD`-inject into
   `dji_glasses` (2a path) / use an `ODJI_PC_DISPLAY_RELEASE`-style release of the stock
   display owner? `test_disp` from a shell answers this first.
2. **Symbol/lib names on G2.** `duss_hal_display_push_frame`, `duss_hal_display_aquire_plane`,
   `dfb_alloc_buffer` — confirm present and the library they live in (G3: `libdisp_eng.so`).
3. **Plane 6 exists on the Pigeon VOP** and its scaler accepts the same `0xc4204476` /
   `0xc4204472` ioctls.
4. **NV12 stride / format** the plane expects (G3 PC-display used NV12 stride 2048).

All four are answered by the Step-2 `test_disp` session + a `grep` of the goggle's libs —
before any pipeline code is committed. We do not write the loop until §5.1 and §5.2 are
confirmed. (Trace the source; verify on hardware; then build.)
