/* SPDX-License-Identifier: Apache-2.0 */
/*
 * Draw order of the DS 3D engine: opaque polygons first, translucent ones after them. APPROXIMATION (UNVERIFIED): the translucent group keeps submission order (manual-sort); the DS auto-sort by Y (SWAP_BUFFERS bit 0 = 0) is not implemented.
 * A translucent polygon does not write depth unless its POLYGON_ATTR bit 11 is set, so what is behind it still shows.
 *
 * The interpreter emits triangles in the order of the command stream. twlhd_gx_order_translucent() moves the triangles
 * of translucent polygons behind the others, keeping the order inside both groups, and tells where the second group
 * starts, so that the renderer can draw it without writing depth.
 *
 * A triangle counts as translucent when its polygon alpha is below 1 (POLYGON_ATTR alpha 1..30), or when its texture has
 * a format with per-texel alpha (A3I5 is format 1, A5I3 is format 6). Whether a texel of such a texture is fully
 * opaque (alpha 31) is not looked at: those texels would write depth on the DS; this is an approximation.
 * The depth-update bit 11 is not honoured either (UNVERIFIED which polygons of retail software set it).
 */
#ifndef TWLHD_GX_ORDER_H
#define TWLHD_GX_ORDER_H

#include <stdint.h>

#include "twlhd_gx_interp.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Largest number of triangles the scratch array must hold; larger inputs are left in place. */
#define TWLHD_GX_ORDER_MAX_TRIANGLES 0x7FFFu

/* 1 when the texture parameter (TEXIMAGE_PARAM) names a format with per-texel alpha (A3I5 or A5I3). */
int twlhd_gx_texture_has_alpha(uint32_t teximage_param);

/*
 * v/t: the interpreter's output and its parallel texture array (t may be NULL); count: vertices (a multiple of 3; a
 * remainder is left where it is). scratch: scratch_cap entries of uint16_t.
 * Returns the number of vertices of the first (opaque) group; the rest are the translucent ones. When the scratch is too
 * small nothing is moved and count is returned.
 */
uint32_t twlhd_gx_order_translucent(TwlhdGxVertex *v, TwlhdGxTexVertex *t, uint32_t count, uint16_t *scratch,
                                    uint32_t scratch_cap);

/* Same, and the per-triangle polygon meta array m (count / 3 entries, may be NULL) is permuted the same way. */
uint32_t twlhd_gx_order_translucent_meta(TwlhdGxVertex *v, TwlhdGxTexVertex *t, TwlhdGxPolyMeta *m, uint32_t count,
                                         uint16_t *scratch, uint32_t scratch_cap);

#ifdef __cplusplus
}
#endif

#endif
