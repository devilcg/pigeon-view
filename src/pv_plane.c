/* pv_plane — implementation. See pv_plane.h. Task B-T4.
 *
 * SOURCES (see ../THIRD_PARTY.md):
 *  - duss_hal_display_push_frame(void*, int plane_id, void*): signature CONFIRMED
 *    from natartos mods/overlay/mod.c (the hooked prototype + RTLD_NEXT resolve).
 *  - plane 6 / scaler / crop call forms + ioctl numbers: OpenDJI §10 / analog-cpu-re.md:
 *      duss_hal_display_aquire_plane(disp, 6, &plane)
 *      plane_scale_set  (ioctl 0xc4204476)  {enable, vsfirst, type, hsize, vsize}
 *      plane_crop_set   (ioctl 0xc4204472)  {x, y, w, h}
 *    The exact function signatures / ioctl struct layouts are NOT traced yet
 *    (the ioctl arg is large, ~1KB), so the native backend does not fabricate
 *    them — it stops at PV_ENOTIMPL and B-H1 fills them in.
 *  - test_disp grammar (KNOWN):
 *      test_disp scale    <plane> 1 0 0 <dst_w> <dst_h>
 *      test_disp planecrop <plane> 1 <dst_x> <dst_y> <dst_w> <dst_h>
 *      test_disp pushframe <file> <plane> 13 <src_w> <src_h>
 *    (the "13" is the pixel-format code from the documented example — confirm
 *     against the real source on hardware, B-H1 #4.)
 */
#include "pv_plane.h"

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdarg.h>
#include <unistd.h>
#include <fcntl.h>
#include <dlfcn.h>

/* ---- confirmed prototype (natartos) ---- */
typedef int (*push_frame_fn)(void *display_handle, int plane_id, void *frame_buf);

/* Pixel-format code passed to `test_disp pushframe` in the documented example.
 * ⚠️ verify on hardware (B-H1 #4); grammar notes in docs/test_disp-grammar.md.
 * Kept as a named constant, not a magic number. */
#define PV_TESTDISP_PUSH_FMT 13

/* Where the test_disp backend stages a frame before `pushframe`. */
#define PV_TESTDISP_STAGE "/data/local/tmp/pv_canvas.raw"

struct pv_plane {
    int           plane_id;
    pv_backend_t  backend;
    /* configured geometry (from pv_plane_set_scale_crop) */
    int cfg_dst_x, cfg_dst_y, cfg_dst_w, cfg_dst_h;
    int have_cfg;
    /* native backend state */
    void          *disp;          /* display handle (from aquire/open) */
    void          *plane;         /* plane handle   (from aquire_plane) */
    push_frame_fn  push_frame;    /* resolved duss_hal_display_push_frame */
};

/* =============================== TEST_DISP backend ======================= */
/* Complete: the arg grammar is known. Uses the goggle's own test_disp binary.
 * Changes the screen; reversible with stop/start dji_glasses. */

static int td_run(const char *fmt, ...) {
    char cmd[256];
    va_list ap;
    va_start(ap, fmt);
    vsnprintf(cmd, sizeof(cmd), fmt, ap);
    va_end(ap);
    int rc = system(cmd);
    return (rc == 0) ? PV_OK : PV_EIO;
}

static int td_set_scale_crop(pv_plane_t *p, int sw, int sh,
                             int dx, int dy, int dw, int dh) {
    (void)sw; (void)sh;
    int r = td_run("test_disp scale %d 1 0 0 %d %d", p->plane_id, dw, dh);
    if (r != PV_OK) return r;
    return td_run("test_disp planecrop %d 1 %d %d %d %d",
                  p->plane_id, dx, dy, dw, dh);
}

static int td_push(pv_plane_t *p, void *buf, int sw, int sh) {
    /* Stage the raw frame, then pushframe it. Size must match the format the
     * plane expects; here the caller owns the byte count via (sw,sh) + format. */
    int fd = open(PV_TESTDISP_STAGE, O_WRONLY | O_CREAT | O_TRUNC, 0644);
    if (fd < 0) return PV_EIO;
    /* NV12 = w*h + 2*(w/2 * h/2) = w*h*3/2. ⚠️ confirm plane format (B-H1 #4). */
    long bytes = (long)sw * sh * 3 / 2;
    long off = 0;
    while (off < bytes) {
        long w = write(fd, (char *)buf + off, (size_t)(bytes - off));
        if (w <= 0) { close(fd); return PV_EIO; }
        off += w;
    }
    close(fd);
    return td_run("test_disp pushframe %s %d %d %d %d",
                  PV_TESTDISP_STAGE, p->plane_id, PV_TESTDISP_PUSH_FMT, sw, sh);
}

/* =============================== NATIVE backend ========================= */
/* Skeleton. push_frame's signature is known; acquire/scale/crop are not yet
 * traced, so those stop at PV_ENOTIMPL. B-H1 reads the real signatures off the
 * G2 libdisp_eng.so and replaces the stubs below — do NOT invent them here. */

static int nv_open(pv_plane_t *p) {
    /* Resolve the one confirmed symbol. The rest wait for B-H1. */
    void *h = dlopen("libdisp_eng.so", RTLD_NOW | RTLD_GLOBAL);  /* ⚠️ G2 lib name: B-H1 #2 */
    void *sym = dlsym(h ? h : RTLD_DEFAULT, "duss_hal_display_push_frame");
    p->push_frame = (push_frame_fn)sym;
    return p->push_frame ? PV_OK : PV_ERESOLVE;
}

static int nv_set_scale_crop(pv_plane_t *p, int sw, int sh,
                             int dx, int dy, int dw, int dh) {
    (void)p; (void)sw; (void)sh; (void)dx; (void)dy; (void)dw; (void)dh;
    /* TODO(B-H1): duss_hal_display_aquire_plane(disp, plane_id, &plane);
     *             plane_scale_set(...) ioctl 0xc4204476 {enable,vsfirst,type,hsize,vsize};
     *             plane_crop_set(...)  ioctl 0xc4204472 {x,y,w,h}.
     * Signatures + the ~1KB ioctl struct layout are not traced yet — do not guess. */
    return PV_ENOTIMPL;
}

static int nv_push(pv_plane_t *p, void *buf, int sw, int sh) {
    (void)sw; (void)sh;
    if (!p->push_frame) return PV_ERESOLVE;
    if (!p->plane)      return PV_ENOTIMPL;   /* plane not acquired (B-H1) */
    return p->push_frame(p->disp, p->plane_id, buf);
}

/* =============================== public API ============================= */

pv_plane_t *pv_plane_open(int plane_id, pv_backend_t backend) {
    if (plane_id < 0) return NULL;
    pv_plane_t *p = calloc(1, sizeof(*p));
    if (!p) return NULL;
    p->plane_id = plane_id;
    p->backend  = backend;
    if (backend == PV_BACKEND_NATIVE && nv_open(p) != PV_OK) {
        /* keep the handle; caller sees PV_ERESOLVE on first push */
    }
    return p;
}

int pv_plane_set_scale_crop(pv_plane_t *p, int sw, int sh,
                            int dx, int dy, int dw, int dh) {
    if (!p || sw <= 0 || sh <= 0 || dw <= 0 || dh <= 0) return PV_EINVAL;
    p->cfg_dst_x = dx; p->cfg_dst_y = dy; p->cfg_dst_w = dw; p->cfg_dst_h = dh;
    p->have_cfg = 1;
    return (p->backend == PV_BACKEND_TEST_DISP)
         ? td_set_scale_crop(p, sw, sh, dx, dy, dw, dh)
         : nv_set_scale_crop(p, sw, sh, dx, dy, dw, dh);
}

int pv_plane_push(pv_plane_t *p, void *buf, int sw, int sh) {
    if (!p || !buf || sw <= 0 || sh <= 0) return PV_EINVAL;
    return (p->backend == PV_BACKEND_TEST_DISP)
         ? td_push(p, buf, sw, sh)
         : nv_push(p, buf, sw, sh);
}

void pv_plane_close(pv_plane_t *p) {
    if (!p) return;
    /* native: TODO(B-H1) release the plane via the real teardown call. */
    free(p);
}
