/* SPDX-License-Identifier: Apache-2.0 */
/*
 * Polygon boundary segments for edge marking (stage 1: host-testable geometry only).
 *
 * DS edge marking draws the edge colour table entry (polygon id >> 3) on pixels at the boundary of a polygon whose
 * neighbour has a different polygon id. The renderer has no id buffer, so the boundary is built as geometry:
 *  - the segments are the polygon edges that are not (a) the internal diagonal of a split quad and not (b) shared with
 *    another polygon of the SAME polygon id; an edge shared with a polygon of a different id is kept once for each owner,
 *    and an edge that no other polygon touches is kept.
 *  - each segment can be expanded into a thin quad (2 triangles) in clip space.
 * APPROXIMATION (UNVERIFIED against hardware): this marks the boundary of polygons, not the pixels of a per-pixel id
 * comparison; hidden edges are left to the depth test of the caller; the shared-edge test quantises NDC x/y to 1/1000.
 */
#pragma once

#include <stdint.h>

#include "twlhd_gx_interp.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    float p0[4];       /* clip-space start (x, y, z, w) */
    float p1[4];       /* clip-space end */
    uint8_t poly_id;   /* polygon id of the owning polygon */
} TwlhdGxEdgeSeg;

/* Work entry for the shared-edge search; the caller provides 3 * triangle_count of them. */
typedef struct {
    int32_t key[4];
    uint32_t order;    /* triangle * 3 + edge */
    uint32_t seq;
    uint8_t poly_id;
    uint8_t keep;
} TwlhdGxEdgeWork;

/*
 * Build the boundary segments of triangle_count triangles (3 vertices each, meta one entry per triangle).
 * Triangles with w <= 0 on a vertex are skipped. At most seg_cap segments are written (in triangle order); if more would
 * be needed *truncated is set to 1 (it may be NULL). work must hold work_cap >= 3 * triangle_count entries, otherwise
 * nothing is written and 0 is returned with *truncated set. Returns the number of segments written.
 */
uint32_t twlhd_gx_edge_segments(const TwlhdGxVertex *v, const TwlhdGxPolyMeta *meta, uint32_t triangle_count,
                                TwlhdGxEdgeSeg *seg, uint32_t seg_cap,
                                TwlhdGxEdgeWork *work, uint32_t work_cap, int *truncated);

/*
 * Expand segments into thin quads: 6 vertices per segment, centred on the segment, width_ndc_x / width_ndc_y wide in
 * NDC (the perpendicular offset is scaled per axis), w and z of the endpoints preserved, colour from
 * edge_colours_rgb555[poly_id >> 3] (RGB555 -> 0..1), alpha 1. Zero-length segments are skipped. Never writes more than
 * cap vertices; returns the number written (a multiple of 6).
 */
uint32_t twlhd_gx_edge_quads(const TwlhdGxEdgeSeg *seg, uint32_t n, const uint16_t edge_colours_rgb555[8],
                             float width_ndc_x, float width_ndc_y, TwlhdGxVertex *out, uint32_t cap);

#ifdef __cplusplus
}
#endif
