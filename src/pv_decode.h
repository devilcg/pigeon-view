/* pv_decode — H.264 (Annex-B) -> NV12 on the goggle's hardware decoder (Stage B).
 *
 * Task B-T2. Feeds the decoded NV12 frames to pv_plane (plane 6). This is the
 * decode half of pigeon_bridge; pv_plane is the display half.
 *
 * Decoder (traced, OpenDJI display-compositor-and-ui.md §3, the PC-display tunnel):
 *   OMX.dji.video_decoder.avc.vc8000d   (Hantro vc8000d AVC HW decoder, in port 1)
 *   output: NV12 (stride 2048 on G3 — ⚠️ confirm on G2, porting-checklist #4)
 *   buffers: 16 decoder-input allocated before OMX_SetupTunnel/Idle (upstream figure)
 *
 * We do NOT tunnel to iv_renderer here (that is DJI's PC-display path); we pull NV12
 * out and hand it to pv_plane, so the goggle's own compositor is not required.
 *
 * Only the component name + buffer counts are traced; the exact OMX IL call wiring
 * needs the on-device OMX headers (B-H1). This header compiles with no OMX deps.
 */
#ifndef PV_DECODE_H
#define PV_DECODE_H

#include <stddef.h>

enum {
    PV_DEC_OK       =  0,
    PV_DEC_EINVAL   = -1,
    PV_DEC_ENOTIMPL = -2,   /* OMX wiring pending on-device headers (B-H1)   */
    PV_DEC_ERESOLVE = -3,   /* OMX core / component not found at runtime     */
    PV_DEC_EAGAIN   = -4     /* no output frame ready yet                     */
};

typedef struct pv_decoder pv_decoder_t;

/* Callback invoked for each decoded NV12 frame (buffer owned by the decoder for
 * the duration of the call). w/h are the coded size; stride is the luma stride. */
typedef void (*pv_frame_cb)(void *user, const void *nv12, int w, int h, int stride);

pv_decoder_t *pv_decode_open(pv_frame_cb cb, void *user);

/* Feed one Annex-B access unit (one NAL or a full AU). */
int pv_decode_feed(pv_decoder_t *d, const void *annexb_au, size_t len);

void pv_decode_close(pv_decoder_t *d);

#endif /* PV_DECODE_H */
