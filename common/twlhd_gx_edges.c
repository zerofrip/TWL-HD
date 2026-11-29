/* SPDX-License-Identifier: Apache-2.0 */
#include "twlhd_gx_edges.h"

#include <math.h>
#include <stdlib.h>

#define QUANT 1000.0f

static int32_t quant(float v) {
    return (int32_t)floorf(v * QUANT + 0.5f);
}

static int key_less(const int32_t *a, const int32_t *b) {
    uint32_t i;
    for (i = 0; i < 4u; i++) {
        if (a[i] != b[i]) return a[i] < b[i];
    }
    return 0;
}

static int cmp_key(const void *pa, const void *pb) {
    const TwlhdGxEdgeWork *a = (const TwlhdGxEdgeWork *)pa;
    const TwlhdGxEdgeWork *b = (const TwlhdGxEdgeWork *)pb;
    if (key_less(a->key, b->key)) return -1;
    if (key_less(b->key, a->key)) return 1;
    if (a->order != b->order) return a->order < b->order ? -1 : 1;
    return 0;
}

static int cmp_order(const void *pa, const void *pb) {
    const TwlhdGxEdgeWork *a = (const TwlhdGxEdgeWork *)pa;
    const TwlhdGxEdgeWork *b = (const TwlhdGxEdgeWork *)pb;
    if (a->order != b->order) return a->order < b->order ? -1 : 1;
    return 0;
}

static int same_key(const TwlhdGxEdgeWork *a, const TwlhdGxEdgeWork *b) {
    return a->key[0] == b->key[0] && a->key[1] == b->key[1] && a->key[2] == b->key[2] && a->key[3] == b->key[3];
}

uint32_t twlhd_gx_edge_segments(const TwlhdGxVertex *v, const TwlhdGxPolyMeta *meta, uint32_t triangle_count,
                                TwlhdGxEdgeSeg *seg, uint32_t seg_cap,
                                TwlhdGxEdgeWork *work, uint32_t work_cap, int *truncated) {
    return twlhd_gx_edge_segments_ex(v, meta, triangle_count, seg, seg_cap, work, work_cap, truncated,
                                     TWLHD_GX_EDGE_KEEP_SHARED_DIFF | TWLHD_GX_EDGE_KEEP_UNSHARED);
}

uint32_t twlhd_gx_edge_segments_ex(const TwlhdGxVertex *v, const TwlhdGxPolyMeta *meta, uint32_t triangle_count,
                                   TwlhdGxEdgeSeg *seg, uint32_t seg_cap,
                                   TwlhdGxEdgeWork *work, uint32_t work_cap, int *truncated, uint32_t keep_flags) {
    uint32_t n = 0, i, k, written = 0;

    if (truncated) *truncated = 0;
    if (!v || !meta || !seg || !work || triangle_count == 0u) return 0u;
    if (work_cap < triangle_count * 3u) {
        if (truncated) *truncated = 1;
        return 0u;
    }
    /* 1. every edge of every drawable triangle, endpoints ordered so that a shared edge has one key */
    for (i = 0; i < triangle_count; i++) {
        const TwlhdGxVertex *t = &v[i * 3u];
        int ok = t[0].clip[3] > 0.0f && t[1].clip[3] > 0.0f && t[2].clip[3] > 0.0f;
        if (!ok) continue;
        for (k = 0; k < 3u; k++) {
            const TwlhdGxVertex *a = &t[k];
            const TwlhdGxVertex *b = &t[(k + 1u) % 3u];
            int32_t qa[2], qb[2];
            TwlhdGxEdgeWork *w = &work[n++];
            qa[0] = quant(a->clip[0] / a->clip[3]);
            qa[1] = quant(a->clip[1] / a->clip[3]);
            qb[0] = quant(b->clip[0] / b->clip[3]);
            qb[1] = quant(b->clip[1] / b->clip[3]);
            if (qa[0] > qb[0] || (qa[0] == qb[0] && qa[1] > qb[1])) {
                w->key[0] = qb[0]; w->key[1] = qb[1]; w->key[2] = qa[0]; w->key[3] = qa[1];
            } else {
                w->key[0] = qa[0]; w->key[1] = qa[1]; w->key[2] = qb[0]; w->key[3] = qb[1];
            }
            w->order = i * 3u + k;
            w->seq = meta[i].poly_seq;
            w->poly_id = meta[i].poly_id;
            w->keep = 1u;
        }
    }
    /* 2. group equal keys */
    qsort(work, n, sizeof work[0], cmp_key);
    for (i = 0; i < n;) {
        uint32_t j = i + 1u, a, b;
        while (j < n && same_key(&work[i], &work[j])) j++;
        /* the diagonal of a split quad: two entries of one polygon with the same edge */
        for (a = i; a < j; a++) {
            for (b = a + 1u; b < j; b++) {
                if (work[a].keep && work[b].keep && work[a].seq == work[b].seq) {
                    work[a].keep = 0u;
                    work[b].keep = 0u;
                }
            }
        }
        /* an edge shared with another polygon of the same id is not a boundary */
        for (a = i; a < j; a++) {
            if (!work[a].keep) continue;
            for (b = i; b < j; b++) {
                if (b != a && work[b].keep && work[b].seq != work[a].seq && work[b].poly_id == work[a].poly_id) {
                    work[a].keep = 2u; /* mark for removal after the pass (order independent) */
                    break;
                }
            }
        }
        for (a = i; a < j; a++) {
            if (work[a].keep == 2u) work[a].keep = 0u;
        }
        /* what is left: an edge with other (different-id) polygons on it, or an edge nobody else touches */
        {
            uint32_t left = 0u;
            for (a = i; a < j; a++) {
                if (work[a].keep) left++;
            }
            for (a = i; a < j; a++) {
                if (!work[a].keep) continue;
                if (left > 1u) {
                    if (!(keep_flags & TWLHD_GX_EDGE_KEEP_SHARED_DIFF)) work[a].keep = 0u;
                } else if (!(keep_flags & TWLHD_GX_EDGE_KEEP_UNSHARED)) {
                    work[a].keep = 0u;
                }
            }
        }
        i = j;
    }
    /* 3. back to triangle order, emit */
    qsort(work, n, sizeof work[0], cmp_order);
    for (i = 0; i < n; i++) {
        const TwlhdGxVertex *t;
        uint32_t tri, edge;
        if (!work[i].keep) continue;
        if (written >= seg_cap) {
            if (truncated) *truncated = 1;
            break;
        }
        tri = work[i].order / 3u;
        edge = work[i].order % 3u;
        t = &v[tri * 3u];
        for (k = 0; k < 4u; k++) {
            seg[written].p0[k] = t[edge].clip[k];
            seg[written].p1[k] = t[(edge + 1u) % 3u].clip[k];
        }
        seg[written].poly_id = work[i].poly_id;
        written++;
    }
    return written;
}

static void put(TwlhdGxVertex *o, float x, float y, float z, float w, const float rgb[3]) {
    o->clip[0] = x * w;
    o->clip[1] = y * w;
    o->clip[2] = z;
    o->clip[3] = w;
    o->rgba[0] = rgb[0];
    o->rgba[1] = rgb[1];
    o->rgba[2] = rgb[2];
    o->rgba[3] = 1.0f;
}

uint32_t twlhd_gx_edge_quads(const TwlhdGxEdgeSeg *seg, uint32_t n, const uint16_t edge_colours_rgb555[8],
                             float width_ndc_x, float width_ndc_y, TwlhdGxVertex *out, uint32_t cap) {
    uint32_t i, written = 0;

    if (!seg || !edge_colours_rgb555 || !out) return 0u;
    for (i = 0; i < n && cap - written >= 6u; i++) {
        const TwlhdGxEdgeSeg *s = &seg[i];
        float w0 = s->p0[3], w1 = s->p1[3];
        float ax, ay, bx, by, dx, dy, len, nx, ny, ox, oy;
        float rgb[3];
        uint16_t c = edge_colours_rgb555[(s->poly_id >> 3) & 7u];

        if (w0 <= 0.0f || w1 <= 0.0f) continue;
        ax = s->p0[0] / w0; ay = s->p0[1] / w0;
        bx = s->p1[0] / w1; by = s->p1[1] / w1;
        dx = bx - ax; dy = by - ay;
        len = sqrtf(dx * dx + dy * dy);
        if (len <= 0.0f) continue;
        nx = -dy / len; ny = dx / len;
        ox = nx * width_ndc_x * 0.5f;
        oy = ny * width_ndc_y * 0.5f;
        rgb[0] = (float)(c & 31u) / 31.0f;
        rgb[1] = (float)((c >> 5) & 31u) / 31.0f;
        rgb[2] = (float)((c >> 10) & 31u) / 31.0f;
        /* corners: a-, a+, b+, b- */
        put(&out[written + 0u], ax - ox, ay - oy, s->p0[2], w0, rgb);
        put(&out[written + 1u], ax + ox, ay + oy, s->p0[2], w0, rgb);
        put(&out[written + 2u], bx + ox, by + oy, s->p1[2], w1, rgb);
        put(&out[written + 3u], ax - ox, ay - oy, s->p0[2], w0, rgb);
        put(&out[written + 4u], bx + ox, by + oy, s->p1[2], w1, rgb);
        put(&out[written + 5u], bx - ox, by - oy, s->p1[2], w1, rgb);
        written += 6u;
    }
    return written;
}

int twlhd_gx_edge_config_from_view(const TwlhdV2View *view, int *enabled, uint16_t colours[8]) {
    uint32_t i, n;
    int seen = 0;

    if (enabled) *enabled = 0;
    if (colours) {
        for (i = 0; i < 8u; i++) colours[i] = 0u;
    }
    if (!view) return 0;
    n = view->rsta_count;
    for (i = 0; i < n; i++) {
        uint32_t addr = twlhd_v2_rsta_addr(view, i);
        uint32_t value = twlhd_v2_rsta_value(view, i);
        uint32_t width = twlhd_v2_rsta_width(view, i);

        if (addr == 0x04000060u) {
            seen = 1;
            if (enabled) *enabled = (value & 0x20u) != 0u;
        } else if (colours && addr >= 0x04000330u && addr < 0x04000340u) {
            uint32_t idx = (addr - 0x04000330u) / 2u;
            colours[idx] = (uint16_t)(value & 0xFFFFu);
            if (width >= 4u && idx + 1u < 8u) colours[idx + 1u] = (uint16_t)((value >> 16) & 0xFFFFu);
        }
    }
    return seen;
}
