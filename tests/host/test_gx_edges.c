// SPDX-License-Identifier: Apache-2.0
/*
 * Host tests for common/twlhd_gx_edges.c and the polygon meta of common/twlhd_gx_interp.c.
 */

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "twlhd_gx_edges.h"
#include "twlhd_gx_interp.h"
#include "twlhd_v2_write.h"

#include "tests_host.h"

/* ---------------------------------------------------------------- interpreter meta */

static uint8_t g_file[TWLHD_V2_FILE_MAX];
static TwlhdV2CmdEntry g_entries[TWLHD_V2_GXCM_MAX_ENTRIES];
static TwlhdGxVertex g_out[64];
static TwlhdGxVertex g_out2[64];
static TwlhdGxPolyMeta g_meta[32];
static TwlhdGxViewport g_vp;
static TwlhdGxStats g_st;

static uint32_t add_entry(uint32_t *n, uint32_t cmd, uint32_t value) {
    g_entries[*n].cmd_word = cmd;
    g_entries[*n].value = value;
    return (*n)++;
}

static void build_view(uint32_t entry_count, TwlhdV2View *view) {
    uint32_t i;
    for (i = 0; i < entry_count; i++) {
        uint32_t c = g_entries[i].cmd_word, v = g_entries[i].value, b;
        for (b = 0; b < 4u; b++) {
            g_file[i * 8u + b] = (uint8_t)((c >> (8u * b)) & 0xFFu);
            g_file[i * 8u + 4u + b] = (uint8_t)((v >> (8u * b)) & 0xFFu);
        }
    }
    memset(view, 0, sizeof *view);
    view->gxcm = g_file;
    view->gxcm_count = entry_count;
}

static void add_vtx(uint32_t *n, int32_t x, int32_t y) {
    add_entry(n, TWLHD_V2_CMD_VTX_16, ((uint32_t)(uint16_t)x) | ((uint32_t)(uint16_t)y << 16));
    add_entry(n, TWLHD_V2_CMD_VTX_16, 0u);
}

static uint32_t run(uint32_t n, TwlhdGxPolyMeta *meta, uint32_t *out_count) {
    TwlhdV2View view;
    memset(g_out, 0, sizeof g_out);
    memset(g_meta, 0xEE, sizeof g_meta);
    build_view(n, &view);
    return (uint32_t)twlhd_gx_interpret_opts_meta(&view, g_out, 64u, out_count, &g_vp, &g_st, NULL, 0u, meta);
}

static void test_meta_triangle_list(void) {
    uint32_t n = 0, cnt = 0;
    add_entry(&n, TWLHD_V2_CMD_POLYGON_ATTR, 5u << 24);
    add_entry(&n, TWLHD_V2_CMD_BEGIN_VTXS, 0u);
    add_vtx(&n, 0, 0); add_vtx(&n, 0x1000, 0); add_vtx(&n, 0, 0x1000);
    add_vtx(&n, 0, 0); add_vtx(&n, 0x800, 0); add_vtx(&n, 0, 0x800);
    add_entry(&n, TWLHD_V2_CMD_END_VTXS, 0u);
    CHECK_EQ_INT(run(n, g_meta, &cnt), TWLHD_GX_OK);
    CHECK_EQ_INT(cnt, 6u);
    CHECK_EQ_INT(g_meta[0].poly_id, 5u);
    CHECK_EQ_INT(g_meta[1].poly_id, 5u);
    CHECK(g_meta[0].poly_seq != g_meta[1].poly_seq);
    test_report("meta/triangle-list");
}

static void test_meta_quad_shares_sequence(void) {
    uint32_t n = 0, cnt = 0;
    add_entry(&n, TWLHD_V2_CMD_POLYGON_ATTR, 9u << 24);
    add_entry(&n, TWLHD_V2_CMD_BEGIN_VTXS, 1u);
    add_vtx(&n, 0, 0); add_vtx(&n, 0x1000, 0); add_vtx(&n, 0x1000, 0x1000); add_vtx(&n, 0, 0x1000);
    add_entry(&n, TWLHD_V2_CMD_END_VTXS, 0u);
    CHECK_EQ_INT(run(n, g_meta, &cnt), TWLHD_GX_OK);
    CHECK_EQ_INT(cnt, 6u);
    CHECK_EQ_INT(g_meta[0].poly_id, 9u);
    CHECK_EQ_INT(g_meta[1].poly_id, 9u);
    CHECK_EQ_INT(g_meta[0].poly_seq, g_meta[1].poly_seq);
    test_report("meta/quad");
}

static void test_meta_strips(void) {
    uint32_t n = 0, cnt = 0;
    add_entry(&n, TWLHD_V2_CMD_BEGIN_VTXS, 2u);              /* triangle strip */
    add_vtx(&n, 0, 0); add_vtx(&n, 0x1000, 0); add_vtx(&n, 0, 0x1000); add_vtx(&n, 0x1000, 0x1000);
    add_entry(&n, TWLHD_V2_CMD_END_VTXS, 0u);
    CHECK_EQ_INT(run(n, g_meta, &cnt), TWLHD_GX_OK);
    CHECK_EQ_INT(cnt, 6u);
    CHECK(g_meta[0].poly_seq != g_meta[1].poly_seq);          /* each strip triangle is its own polygon */

    n = 0;
    add_entry(&n, TWLHD_V2_CMD_BEGIN_VTXS, 3u);              /* quad strip: 6 vertices = 2 quads */
    add_vtx(&n, 0, 0); add_vtx(&n, 0, 0x1000);
    add_vtx(&n, 0x1000, 0); add_vtx(&n, 0x1000, 0x1000);
    add_vtx(&n, 0x2000, 0); add_vtx(&n, 0x2000, 0x1000);
    add_entry(&n, TWLHD_V2_CMD_END_VTXS, 0u);
    CHECK_EQ_INT(run(n, g_meta, &cnt), TWLHD_GX_OK);
    CHECK_EQ_INT(cnt, 12u);
    CHECK_EQ_INT(g_meta[0].poly_seq, g_meta[1].poly_seq);
    CHECK_EQ_INT(g_meta[2].poly_seq, g_meta[3].poly_seq);
    CHECK(g_meta[1].poly_seq != g_meta[2].poly_seq);
    test_report("meta/strips");
}

static void test_meta_id_applies_at_begin(void) {
    uint32_t n = 0, cnt = 0;
    add_entry(&n, TWLHD_V2_CMD_BEGIN_VTXS, 0u);
    add_entry(&n, TWLHD_V2_CMD_POLYGON_ATTR, 7u << 24);      /* latched; applies at the next BEGIN */
    add_vtx(&n, 0, 0); add_vtx(&n, 0x1000, 0); add_vtx(&n, 0, 0x1000);
    add_entry(&n, TWLHD_V2_CMD_END_VTXS, 0u);
    add_entry(&n, TWLHD_V2_CMD_BEGIN_VTXS, 0u);
    add_vtx(&n, 0, 0); add_vtx(&n, 0x1000, 0); add_vtx(&n, 0, 0x1000);
    add_entry(&n, TWLHD_V2_CMD_END_VTXS, 0u);
    CHECK_EQ_INT(run(n, g_meta, &cnt), TWLHD_GX_OK);
    CHECK_EQ_INT(cnt, 6u);
    CHECK_EQ_INT(g_meta[0].poly_id, 0u);
    CHECK_EQ_INT(g_meta[1].poly_id, 7u);
    test_report("meta/id-at-begin");
}

static void test_meta_does_not_change_output(void) {
    uint32_t n = 0, c1 = 0, c2 = 0;
    TwlhdV2View view;
    add_entry(&n, TWLHD_V2_CMD_POLYGON_ATTR, (3u << 24) | (20u << 16));
    add_entry(&n, TWLHD_V2_CMD_BEGIN_VTXS, 1u);
    add_vtx(&n, 0, 0); add_vtx(&n, 0x1000, 0); add_vtx(&n, 0x1000, 0x1000); add_vtx(&n, 0, 0x1000);
    add_entry(&n, TWLHD_V2_CMD_END_VTXS, 0u);
    build_view(n, &view);
    memset(g_out, 0, sizeof g_out);
    memset(g_out2, 0, sizeof g_out2);
    CHECK_EQ_INT(twlhd_gx_interpret_opts(&view, g_out, 64u, &c1, &g_vp, &g_st, NULL, 0u), TWLHD_GX_OK);
    CHECK_EQ_INT(twlhd_gx_interpret_opts_meta(&view, g_out2, 64u, &c2, &g_vp, &g_st, NULL, 0u, g_meta), TWLHD_GX_OK);
    CHECK_EQ_INT(c1, c2);
    CHECK_EQ_INT(memcmp(g_out, g_out2, sizeof g_out), 0);
    test_report("meta/output-unchanged");
}

/* ---------------------------------------------------------------- edge segments */

static void tri(TwlhdGxVertex *v, float x0, float y0, float x1, float y1, float x2, float y2, float w) {
    float p[6] = {x0, y0, x1, y1, x2, y2};
    uint32_t k;
    for (k = 0; k < 3u; k++) {
        memset(&v[k], 0, sizeof v[k]);
        v[k].clip[0] = p[2 * k] * w;
        v[k].clip[1] = p[2 * k + 1] * w;
        v[k].clip[2] = 0.5f;
        v[k].clip[3] = w;
        v[k].rgba[3] = 1.0f;
    }
}

static TwlhdGxEdgeWork g_work[64];
static TwlhdGxEdgeSeg g_seg[64];

static uint32_t segs(const TwlhdGxVertex *v, const TwlhdGxPolyMeta *m, uint32_t tris, uint32_t cap, int *trunc) {
    return twlhd_gx_edge_segments(v, m, tris, g_seg, cap, g_work, 64u, trunc);
}

static void test_single_triangle(void) {
    TwlhdGxVertex v[3];
    TwlhdGxPolyMeta m = {4u, 0u};
    int tr = 9;
    tri(v, 0, 0, 1, 0, 0, 1, 1.0f);
    CHECK_EQ_INT(segs(v, &m, 1u, 8u, &tr), 3u);
    CHECK_EQ_INT(tr, 0);
    CHECK_EQ_INT(g_seg[0].poly_id, 4u);
    test_report("edges/single-triangle");
}

static void test_split_quad_has_no_diagonal(void) {
    TwlhdGxVertex v[6];
    TwlhdGxPolyMeta m[2] = {{2u, 5u}, {2u, 5u}};
    tri(v, 0, 0, 1, 0, 1, 1, 1.0f);
    tri(v + 3, 0, 0, 1, 1, 0, 1, 1.0f);
    CHECK_EQ_INT(segs(v, m, 2u, 16u, NULL), 4u);
    /* the same two triangles as two different polygons of the same id: the shared edge is not a boundary either */
    m[1].poly_seq = 6u;
    CHECK_EQ_INT(segs(v, m, 2u, 16u, NULL), 4u);
    m[1].poly_id = 3u;                      /* different id: the diagonal is a boundary, kept once for each owner */
    CHECK_EQ_INT(segs(v, m, 2u, 16u, NULL), 6u);
    test_report("edges/split-quad");
}

static void test_neighbours_same_and_different_id(void) {
    TwlhdGxVertex v[12];
    TwlhdGxPolyMeta m[4] = {{1u, 0u}, {1u, 0u}, {1u, 1u}, {1u, 1u}};
    /* quad A (0..1) and quad B (1..2) share the edge x = 1 */
    tri(v, 0, 0, 1, 0, 1, 1, 1.0f);
    tri(v + 3, 0, 0, 1, 1, 0, 1, 1.0f);
    tri(v + 6, 1, 0, 2, 0, 2, 1, 1.0f);
    tri(v + 9, 1, 0, 2, 1, 1, 1, 1.0f);
    CHECK_EQ_INT(segs(v, m, 4u, 32u, NULL), 6u);        /* 8 outer edges minus the 2 on the shared edge */
    m[2].poly_id = 9u;
    m[3].poly_id = 9u;
    CHECK_EQ_INT(segs(v, m, 4u, 32u, NULL), 8u);        /* different id: the shared edge stays, once per owner */
    CHECK_EQ_INT(twlhd_gx_edge_segments_ex(v, m, 4u, g_seg, 32u, g_work, 64u, NULL, TWLHD_GX_EDGE_KEEP_SHARED_DIFF), 2u);
    CHECK_EQ_INT(twlhd_gx_edge_segments_ex(v, m, 4u, g_seg, 32u, g_work, 64u, NULL, TWLHD_GX_EDGE_KEEP_UNSHARED), 6u);
    CHECK_EQ_INT(twlhd_gx_edge_segments_ex(v, m, 4u, g_seg, 32u, g_work, 64u, NULL, 0u), 0u);
    test_report("edges/neighbour-ids");
}

static void test_skips_and_limits(void) {
    TwlhdGxVertex v[3];
    TwlhdGxPolyMeta m = {0u, 0u};
    int tr = 0;
    tri(v, 0, 0, 1, 0, 0, 1, 1.0f);
    v[1].clip[3] = 0.0f;                                  /* w <= 0 */
    CHECK_EQ_INT(segs(v, &m, 1u, 8u, NULL), 0u);
    tri(v, 0, 0, 1, 0, 0, 1, 1.0f);
    CHECK_EQ_INT(segs(v, &m, 1u, 2u, &tr), 2u);          /* capacity 2 of 3 */
    CHECK_EQ_INT(tr, 1);
    tr = 0;
    CHECK_EQ_INT(twlhd_gx_edge_segments(v, &m, 1u, g_seg, 8u, g_work, 2u, &tr), 0u);   /* work too small */
    CHECK_EQ_INT(tr, 1);
    CHECK_EQ_INT(segs(v, &m, 0u, 8u, NULL), 0u);
    test_report("edges/skips-and-limits");
}

static void test_w_does_not_break_sharing(void) {
    TwlhdGxVertex v[6];
    TwlhdGxPolyMeta m[2] = {{1u, 0u}, {1u, 1u}};
    tri(v, 0, 0, 1, 0, 0, 1, 2.0f);                       /* same NDC edge (1,0)-(0,1) with w 2 and 4 */
    tri(v + 3, 1, 0, 1, 1, 0, 1, 4.0f);
    CHECK_EQ_INT(segs(v, m, 2u, 16u, NULL), 4u);         /* 6 edges, the common one removed from both */
    test_report("edges/ndc-sharing");
}

/* ---------------------------------------------------------------- edge quads */

static void test_quads(void) {
    TwlhdGxEdgeSeg s[2];
    uint16_t col[8] = {0, 0x7FFF, 0x001F, 0x03E0, 0x7C00, 0, 0, 0};
    TwlhdGxVertex out[16];
    uint32_t k, n;

    memset(s, 0, sizeof s);
    s[0].p0[0] = -0.5f * 2.0f; s[0].p0[1] = 0.0f; s[0].p0[2] = 0.25f; s[0].p0[3] = 2.0f;
    s[0].p1[0] = 0.5f * 2.0f;  s[0].p1[1] = 0.0f; s[0].p1[2] = 0.75f; s[0].p1[3] = 2.0f;
    s[0].poly_id = 8u;                                    /* table entry 1 */
    s[1] = s[0];
    s[1].poly_id = 24u;                                   /* table entry 3 */

    n = twlhd_gx_edge_quads(s, 1u, col, 0.1f, 0.2f, out, 16u);
    CHECK_EQ_INT(n, 6u);
    for (k = 0; k < n; k++) {
        float nx = out[k].clip[0] / out[k].clip[3], ny = out[k].clip[1] / out[k].clip[3];
        CHECK_EQ_INT(out[k].clip[3] == 2.0f, 1);
        CHECK(fabsf(fabsf(ny) - 0.1f) < 1e-5f);           /* perpendicular offset: width_y / 2 */
        CHECK(fabsf(fabsf(nx) - 0.5f) < 1e-5f);           /* no offset along the segment */
        CHECK_EQ_INT(out[k].rgba[0] == 1.0f && out[k].rgba[1] == 1.0f && out[k].rgba[2] == 1.0f, 1);
        CHECK_EQ_INT(out[k].rgba[3] == 1.0f, 1);
    }
    CHECK_EQ_INT(out[0].clip[2] == 0.25f && out[2].clip[2] == 0.75f, 1);
    n = twlhd_gx_edge_quads(s + 1, 1u, col, 0.1f, 0.2f, out, 16u);
    CHECK_EQ_INT(n, 6u);
    CHECK(out[0].rgba[0] < 0.01f && out[0].rgba[1] > 0.99f && out[0].rgba[2] < 0.01f);   /* 0x03E0 = green */

    CHECK_EQ_INT(twlhd_gx_edge_quads(s, 2u, col, 0.1f, 0.2f, out, 11u), 6u);   /* second quad does not fit */
    CHECK_EQ_INT(twlhd_gx_edge_quads(s, 1u, col, 0.1f, 0.2f, out, 5u), 0u);
    s[1].p0[3] = 0.0f;                                    /* w <= 0 is skipped, no division by zero */
    CHECK_EQ_INT(twlhd_gx_edge_quads(s + 1, 1u, col, 0.1f, 0.2f, out, 16u), 0u);
    s[0].p1[0] = s[0].p0[0];                              /* zero length */
    CHECK_EQ_INT(twlhd_gx_edge_quads(s, 1u, col, 0.1f, 0.2f, out, 16u), 0u);
    test_report("edges/quads");
}

/* ---------------------------------------------------------------- edge configuration */

static void put_rsta(uint8_t *o, uint32_t addr, uint32_t value, uint32_t width) {
    uint32_t w[4] = {addr, value, 0u, width};
    uint32_t i, b;
    for (i = 0; i < 4u; i++) {
        for (b = 0; b < 4u; b++) o[i * 4u + b] = (uint8_t)((w[i] >> (8u * b)) & 0xFFu);
    }
}

static void test_config_from_view(void) {
    uint8_t rsta[16 * 6];
    TwlhdV2View view;
    uint16_t col[8];
    int en = 9;

    memset(&view, 0, sizeof view);
    view.rsta = rsta;
    put_rsta(rsta + 0, 0x04000060u, 0x39u, 2u);                 /* bit 5 set */
    put_rsta(rsta + 16, 0x04000330u, 0x1084u, 2u);              /* entry 0, 16-bit write */
    put_rsta(rsta + 32, 0x04000332u, 0x2108u, 2u);
    put_rsta(rsta + 48, 0x04000338u, 0x7FFF5294u, 4u);          /* entries 4 and 5, one 32-bit write */
    put_rsta(rsta + 64, 0x0400033Eu, 0x00FFu, 2u);              /* entry 7 */
    view.rsta_count = 5;
    CHECK_EQ_INT(twlhd_gx_edge_config_from_view(&view, &en, col), 1);
    CHECK_EQ_INT(en, 1);
    CHECK_EQ_INT(col[0], 0x1084);
    CHECK_EQ_INT(col[1], 0x2108);
    CHECK_EQ_INT(col[2], 0);
    CHECK_EQ_INT(col[4], 0x5294);
    CHECK_EQ_INT(col[5], 0x7FFF);
    CHECK_EQ_INT(col[7], 0x00FF);
    put_rsta(rsta + 80, 0x04000060u, 0x19u, 2u);                /* later write: bit 5 clear, last write wins */
    view.rsta_count = 6;
    CHECK_EQ_INT(twlhd_gx_edge_config_from_view(&view, &en, col), 1);
    CHECK_EQ_INT(en, 0);
    view.rsta_count = 0;
    CHECK_EQ_INT(twlhd_gx_edge_config_from_view(&view, &en, col), 0);
    CHECK_EQ_INT(en, 0);
    CHECK_EQ_INT(col[0], 0);
    test_report("edges/config-from-view");
}

int main(void) {
    test_meta_triangle_list();
    test_meta_quad_shares_sequence();
    test_meta_strips();
    test_meta_id_applies_at_begin();
    test_meta_does_not_change_output();
    test_single_triangle();
    test_split_quad_has_no_diagonal();
    test_neighbours_same_and_different_id();
    test_skips_and_limits();
    test_w_does_not_break_sharing();
    test_quads();
    test_config_from_view();
    return test_exit_code();
}
