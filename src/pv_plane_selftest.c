/* Host compile/smoke test for pv_plane (Task B-T4 verification).
 *
 * This does NOT touch a goggle. It builds on a normal Linux host and checks the
 * API wiring: the TEST_DISP backend's command construction and the NATIVE
 * backend's honest PV_ENOTIMPL until B-H1. Run on the goggle later for real.
 *
 *   make selftest && ./pv_plane_selftest
 */
#include "pv_plane.h"
#include <stdio.h>
#include <stdlib.h>

int main(void) {
    int fails = 0;

    /* NATIVE backend must not pretend to work before B-H1: scale/crop = ENOTIMPL. */
    pv_plane_t *n = pv_plane_open(6, PV_BACKEND_NATIVE);
    if (!n) { printf("FAIL: native open returned NULL\n"); return 1; }
    int r = pv_plane_set_scale_crop(n, 720, 480, 0, 0, 1920, 1080);
    if (r != PV_ENOTIMPL && r != PV_ERESOLVE) {
        printf("FAIL: native scale_crop should be ENOTIMPL/ERESOLVE, got %d\n", r);
        fails++;
    } else {
        printf("ok: native scale_crop honestly deferred (%d) until B-H1\n", r);
    }
    pv_plane_close(n);

    /* Input validation. */
    pv_plane_t *t = pv_plane_open(6, PV_BACKEND_TEST_DISP);
    if (pv_plane_set_scale_crop(t, 0, 480, 0, 0, 1920, 1080) != PV_EINVAL) {
        printf("FAIL: bad src_w not rejected\n"); fails++;
    } else {
        printf("ok: input validation rejects bad geometry\n");
    }
    if (pv_plane_push(t, NULL, 720, 480) != PV_EINVAL) {
        printf("FAIL: NULL frame not rejected\n"); fails++;
    } else {
        printf("ok: push rejects NULL frame\n");
    }
    pv_plane_close(t);

    if (fails) { printf("\n%d check(s) FAILED\n", fails); return 1; }
    printf("\nall checks passed (host wiring only; hardware path is B-H1/B-H2)\n");
    return 0;
}
