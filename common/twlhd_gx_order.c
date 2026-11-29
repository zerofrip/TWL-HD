/* SPDX-License-Identifier: Apache-2.0 */
#include "twlhd_gx_order.h"

int twlhd_gx_texture_has_alpha(uint32_t teximage_param) {
    uint32_t fmt = (teximage_param >> 26) & 7u;
    return fmt == 1u || fmt == 6u;
}

static int triangle_is_translucent(const TwlhdGxVertex *v, const TwlhdGxTexVertex *t, uint32_t tri) {
    uint32_t i = tri * 3u;
    if (v[i].rgba[3] > 0.0f && v[i].rgba[3] < 1.0f) {   /* alpha 0 = wireframe on the DS, not translucent */
        return 1;
    }
    return t != 0 && twlhd_gx_texture_has_alpha(t[i].teximage_param);
}

uint32_t twlhd_gx_order_translucent(TwlhdGxVertex *v, TwlhdGxTexVertex *t, uint32_t count, uint16_t *scratch,
                                    uint32_t scratch_cap) {
    return twlhd_gx_order_translucent_meta(v, t, 0, count, scratch, scratch_cap);
}

uint32_t twlhd_gx_order_translucent_meta(TwlhdGxVertex *v, TwlhdGxTexVertex *t, TwlhdGxPolyMeta *m, uint32_t count,
                                         uint16_t *scratch, uint32_t scratch_cap) {
    uint32_t tris = count / 3u;
    uint32_t opaque = 0u;
    uint32_t i, o, tr;

    if (v == 0 || scratch == 0 || tris > scratch_cap || tris > TWLHD_GX_ORDER_MAX_TRIANGLES) {
        return count - (count % 3u);
    }
    for (i = 0u; i < tris; i++) {
        if (!triangle_is_translucent(v, t, i)) {
            opaque++;
        }
    }
    if (opaque == tris || opaque == 0u) {
        return opaque * 3u;             /* all in one group: nothing to move */
    }
    /* scratch[d] = the triangle that goes to place d (stable partition) */
    o = 0u;
    tr = opaque;
    for (i = 0u; i < tris; i++) {
        if (!triangle_is_translucent(v, t, i)) {
            scratch[o++] = (uint16_t)i;
        } else {
            scratch[tr++] = (uint16_t)i;
        }
    }
    /* apply the permutation in place, one cycle at a time; bit 15 of scratch marks a place that is done */
    for (i = 0u; i < tris; i++) {
        uint32_t src, j;
        TwlhdGxVertex hold_v[3];
        TwlhdGxTexVertex hold_t[3];
        TwlhdGxPolyMeta hold_m = {0u, 0u};
        uint32_t k;

        if ((scratch[i] & 0x8000u) != 0u || (uint32_t)scratch[i] == i) {
            scratch[i] |= 0x8000u;
            continue;
        }
        for (k = 0u; k < 3u; k++) {
            hold_v[k] = v[i * 3u + k];
            if (t) {
                hold_t[k] = t[i * 3u + k];
            }
        }
        if (m) {
            hold_m = m[i];
        }
        j = i;
        for (;;) {
            src = scratch[j] & 0x7FFFu;
            scratch[j] |= 0x8000u;
            if (src == i) {
                if (m) {
                    m[j] = hold_m;
                }
                for (k = 0u; k < 3u; k++) {
                    v[j * 3u + k] = hold_v[k];
                    if (t) {
                        t[j * 3u + k] = hold_t[k];
                    }
                }
                break;
            }
            if (m) {
                m[j] = m[src];
            }
            for (k = 0u; k < 3u; k++) {
                v[j * 3u + k] = v[src * 3u + k];
                if (t) {
                    t[j * 3u + k] = t[src * 3u + k];
                }
            }
            j = src;
        }
    }
    return opaque * 3u;
}
