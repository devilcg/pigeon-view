/* pv_plane — push a frame onto a DJI goggle display plane (Stage B).
 *
 * Task B-T4. Two backends:
 *   PV_BACKEND_TEST_DISP — shells out to the goggle's own `test_disp` binary.
 *     The arg grammar is KNOWN (OpenDJI §10 / test_disp usage), so this backend
 *     is complete and is also exactly the Stage-B Step-2 fullscreen proof.
 *   PV_BACKEND_NATIVE — resolves the display functions via dlsym and calls them
 *     directly (lower latency). Only `duss_hal_display_push_frame`'s signature is
 *     confirmed (from natartos mods/overlay/mod.c). The plane acquire / scale /
 *     crop signatures are NOT yet traced — the native backend is a skeleton that
 *     compiles and reports PV_ENOTIMPL until task B-H1 reads them off the G2
 *     libdisp_eng.so. Never invent those signatures; fill them from hardware.
 *
 * Nothing here has run on a goggle. Verification for B-T4 = clean compile only.
 */
#ifndef PV_PLANE_H
#define PV_PLANE_H

typedef enum {
    PV_BACKEND_TEST_DISP = 0,
    PV_BACKEND_NATIVE    = 1
} pv_backend_t;

enum {
    PV_OK        =  0,
    PV_EINVAL    = -1,
    PV_ENOTIMPL  = -2,   /* native path pending B-H1 (traced signatures)        */
    PV_ERESOLVE  = -3,   /* a required symbol / binary was not found at runtime  */
    PV_EIO       = -4
};

typedef struct pv_plane pv_plane_t;

/* Open a handle for display plane `plane_id` (Stage B uses plane 6 / GRAPH1). */
pv_plane_t *pv_plane_open(int plane_id, pv_backend_t backend);

/* Configure the VOP scaler + crop so a src_w x src_h source is shown at
 * (dst_x,dst_y) sized dst_w x dst_h on the 1920x1080 canvas (dst_w/h = screen
 * for fullscreen). Call once after open, or whenever the source size changes. */
int pv_plane_set_scale_crop(pv_plane_t *p,
                            int src_w, int src_h,
                            int dst_x, int dst_y, int dst_w, int dst_h);

/* Push one decoded frame (NV12 unless the hardware says otherwise — B-H1 #4). */
int pv_plane_push(pv_plane_t *p, void *frame_buf, int src_w, int src_h);

void pv_plane_close(pv_plane_t *p);

#endif /* PV_PLANE_H */
