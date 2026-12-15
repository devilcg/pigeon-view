/* pv_decode — implementation skeleton. See pv_decode.h. Task B-T2.
 *
 * SOURCES (../THIRD_PARTY.md):
 *  - OpenDJI display-compositor-and-ui.md §3 (the PC-display OMX tunnel):
 *      component  "OMX.dji.video_decoder.avc.vc8000d"  (Hantro vc8000d, AVC)
 *      output NV12, stride 2048 on G3 (⚠️ confirm G2, porting-checklist #4)
 *      16 decoder-input + 7 sink-sub buffers, allocated before SetupTunnel/Idle
 *  - eyepiece_bridge (natartos PR #5) is the reference receiver that drives this
 *    decoder from the TCP stream; its exact OMX IL call order is in that binary.
 *
 * The OMX Integration Layer prototypes (OMX_Init, OMX_GetHandle, the component's
 * vtable OMX_SendCommand / OMX_EmptyThisBuffer / OMX_FillThisBuffer) live in the
 * on-device OMX headers we do not have here, so this file resolves the OMX core
 * entry points by name via dlsym and stops at PV_DEC_ENOTIMPL where the real
 * buffer wiring goes. Do NOT fabricate the IL struct layouts — B-H1 fills them in
 * from the device headers. This compiles on a host with no OMX dependency.
 */
#include "pv_decode.h"

#include <stdlib.h>
#include <string.h>
#include <dlfcn.h>

/* Traced constants (OpenDJI §3). */
#define PV_DEC_COMPONENT   "OMX.dji.video_decoder.avc.vc8000d"
#define PV_DEC_IN_PORT     1            /* decoder input port */
#define PV_DEC_IN_BUFFERS  16           /* decoder-input buffers (upstream figure) */

/* OMX core entry points we need (resolved from the OMX IL .so at runtime).
 * Prototypes are opaque here; the real signatures come from the device headers. */
typedef int  (*omx_init_fn)(void);
typedef int  (*omx_gethandle_fn)(void **h, const char *name, void *appdata, void *cb);
typedef int  (*omx_freehandle_fn)(void *h);
typedef int  (*omx_deinit_fn)(void);

struct pv_decoder {
    void            *omx_lib;
    omx_init_fn      omx_init;
    omx_gethandle_fn omx_get_handle;
    omx_freehandle_fn omx_free_handle;
    omx_deinit_fn    omx_deinit;
    void            *comp;        /* OMX component handle */
    pv_frame_cb      cb;
    void            *user;
    int              wired;       /* 1 once ports/buffers are set up (B-H1)   */
};

static void *resolve(void *lib, const char *sym) {
    void *p = lib ? dlsym(lib, sym) : NULL;
    return p ? p : dlsym(RTLD_DEFAULT, sym);
}

pv_decoder_t *pv_decode_open(pv_frame_cb cb, void *user) {
    if (!cb) return NULL;
    pv_decoder_t *d = calloc(1, sizeof(*d));
    if (!d) return NULL;
    d->cb = cb; d->user = user;

    /* The OMX IL core on DJI builds; name ⚠️ (B-H1 #2). libOMX_Core / libomxil. */
    d->omx_lib = dlopen("libOMX_Core.so", RTLD_NOW | RTLD_GLOBAL);
    d->omx_init        = (omx_init_fn)      resolve(d->omx_lib, "OMX_Init");
    d->omx_get_handle  = (omx_gethandle_fn) resolve(d->omx_lib, "OMX_GetHandle");
    d->omx_free_handle = (omx_freehandle_fn)resolve(d->omx_lib, "OMX_FreeHandle");
    d->omx_deinit      = (omx_deinit_fn)    resolve(d->omx_lib, "OMX_Deinit");

    if (!d->omx_init || !d->omx_get_handle) {
        /* Not on a goggle (host build) or OMX core absent: keep the handle so
         * callers see a clear PV_DEC_ERESOLVE on feed, not a crash. */
        return d;
    }
    /* TODO(B-H1): d->omx_init();
     *             d->omx_get_handle(&d->comp, PV_DEC_COMPONENT, d, &callbacks);
     *             set input port (PV_DEC_IN_PORT) to AVC, output to NV12;
     *             allocate PV_DEC_IN_BUFFERS input buffers + output buffers
     *             BEFORE OMX_SendCommand(StateIdle); then StateExecuting.
     * The EmptyThisBuffer/FillThisBuffer loop + the struct layouts come from the
     * device OMX headers — do not invent them here. */
    return d;
}

int pv_decode_feed(pv_decoder_t *d, const void *au, size_t len) {
    if (!d || !au || len == 0) return PV_DEC_EINVAL;
    if (!d->omx_init || !d->omx_get_handle) return PV_DEC_ERESOLVE;
    if (!d->wired) return PV_DEC_ENOTIMPL;   /* OMX port/buffer wiring: B-H1 */
    /* TODO(B-H1): copy `au` into a free input buffer, OMX_EmptyThisBuffer;
     * on FillBufferDone, call d->cb(d->user, nv12, w, h, stride). */
    return PV_DEC_ENOTIMPL;
}

void pv_decode_close(pv_decoder_t *d) {
    if (!d) return;
    /* TODO(B-H1): StateIdle -> StateLoaded, free buffers, FreeHandle, Deinit. */
    if (d->comp && d->omx_free_handle) d->omx_free_handle(d->comp);
    if (d->omx_deinit) d->omx_deinit();
    if (d->omx_lib) dlclose(d->omx_lib);
    free(d);
}
