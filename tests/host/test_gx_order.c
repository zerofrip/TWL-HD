// SPDX-License-Identifier: Apache-2.0
/*
 * Host tests for common/twlhd_gx_order.c (opaque polygons first, translucent after) and for the arm11 wiring
 * (text-extraction proxy, like test_opts.c).
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "twlhd_gx_interp.h"
#include "twlhd_gx_order.h"

#include "tests_host.h"

#define MAX_TRI 200u

static void make(TwlhdGxVertex *v, TwlhdGxTexVertex *t, uint32_t tri, float alpha, uint32_t param) {
    uint32_t k;
    for (k = 0; k < 3u; k++) {
        TwlhdGxVertex *p = &v[tri * 3u + k];
        memset(p, 0, sizeof *p);
        p->clip[0] = (float)tri;          /* identity of the triangle */
        p->clip[1] = (float)k;
        p->rgba[3] = alpha;
        memset(&t[tri * 3u + k], 0, sizeof t[0]);
        t[tri * 3u + k].teximage_param = param;
        t[tri * 3u + k].s = (float)tri;
    }
}

static const uint32_t FMT_A5I3 = 6u << 26;
static const uint32_t FMT_A3I5 = 1u << 26;
static const uint32_t FMT_16C = 3u << 26;

static void test_texture_formats(void) {
    CHECK_EQ_INT(twlhd_gx_texture_has_alpha(FMT_A5I3), 1);
    CHECK_EQ_INT(twlhd_gx_texture_has_alpha(FMT_A3I5), 1);
    CHECK_EQ_INT(twlhd_gx_texture_has_alpha(FMT_16C), 0);
    CHECK_EQ_INT(twlhd_gx_texture_has_alpha(0u), 0);
    test_report("order/texture-formats");
}

static void test_known_order(void) {
    TwlhdGxVertex v[12];
    TwlhdGxTexVertex t[12];
    uint16_t scratch[4];
    uint32_t opaque, i;

    make(v, t, 0, 1.0f, FMT_A5I3);     /* translucent: texture alpha */
    make(v, t, 1, 1.0f, FMT_16C);      /* opaque */
    make(v, t, 2, 0.5f, 0u);           /* translucent: polygon alpha */
    make(v, t, 3, 1.0f, 0u);           /* opaque */
    opaque = twlhd_gx_order_translucent(v, t, 12u, scratch, 4u);
    CHECK_EQ_INT(opaque, 6);
    CHECK_EQ_INT((int)v[0].clip[0], 1);
    CHECK_EQ_INT((int)v[3].clip[0], 3);
    CHECK_EQ_INT((int)v[6].clip[0], 0);
    CHECK_EQ_INT((int)v[9].clip[0], 2);
    for (i = 0; i < 12u; i++) {
        CHECK_EQ_INT((int)v[i].clip[1], (int)(i % 3u));        /* vertices of a triangle stay together and in order */
        CHECK_EQ_INT((int)t[i].s, (int)v[i].clip[0]);          /* the texture array moved with them */
    }
    test_report("order/known-order");
}

static void test_one_group_is_left_alone(void) {
    TwlhdGxVertex v[9], ref[9];
    TwlhdGxTexVertex t[9];
    uint16_t scratch[3];

    make(v, t, 0, 1.0f, 0u);
    make(v, t, 1, 1.0f, FMT_16C);
    make(v, t, 2, 1.0f, 0u);
    memcpy(ref, v, sizeof v);
    CHECK_EQ_INT(twlhd_gx_order_translucent(v, t, 9u, scratch, 3u), 9);
    CHECK_EQ_INT(memcmp(ref, v, sizeof v), 0);
    make(v, t, 0, 0.25f, 0u);
    make(v, t, 1, 0.5f, 0u);
    make(v, t, 2, 0.75f, 0u);
    CHECK_EQ_INT(twlhd_gx_order_translucent(v, t, 9u, scratch, 3u), 0);
    make(v, t, 0, 0.0f, 0u);          /* alpha 0 = wireframe: opaque group */
    make(v, t, 1, 0.5f, 0u);
    make(v, t, 2, 1.0f, 0u);
    CHECK_EQ_INT(twlhd_gx_order_translucent(v, t, 9u, scratch, 3u), 6);
    CHECK_EQ_INT((int)v[0].clip[0], 0);
    CHECK_EQ_INT((int)v[3].clip[0], 2);
    CHECK_EQ_INT((int)v[6].clip[0], 1);
    test_report("order/one-group");
}

static void test_no_texture_array_and_remainder(void) {
    TwlhdGxVertex v[9];
    TwlhdGxTexVertex t[9];
    uint16_t scratch[3];
    uint32_t opaque;

    make(v, t, 0, 0.5f, 0u);
    make(v, t, 1, 1.0f, 0u);
    make(v, t, 2, 0.5f, 0u);           /* only 2 vertices of it exist: a remainder */
    opaque = twlhd_gx_order_translucent(v, 0, 8u, scratch, 3u);
    CHECK_EQ_INT(opaque, 3);
    CHECK_EQ_INT((int)v[0].clip[0], 1);
    CHECK_EQ_INT((int)v[3].clip[0], 0);
    CHECK_EQ_INT((int)v[6].clip[0], 2);        /* the remainder (vertices 6 and 7) is where it was */
    CHECK_EQ_INT((int)v[7].clip[1], 1);
    test_report("order/no-tex-array-and-remainder");
}

static void test_scratch_too_small_leaves_everything(void) {
    TwlhdGxVertex v[6], ref[6];
    TwlhdGxTexVertex t[6];
    uint16_t scratch[1];

    make(v, t, 0, 0.5f, 0u);
    make(v, t, 1, 1.0f, 0u);
    memcpy(ref, v, sizeof v);
    CHECK_EQ_INT(twlhd_gx_order_translucent(v, t, 6u, scratch, 1u), 6);
    CHECK_EQ_INT(memcmp(ref, v, sizeof v), 0);
    CHECK_EQ_INT(twlhd_gx_order_translucent(0, t, 6u, scratch, 1u), 6);
    CHECK_EQ_INT(twlhd_gx_order_translucent(v, t, 6u, 0, 0u), 6);
    CHECK_EQ_INT(twlhd_gx_order_translucent(v, t, 0u, scratch, 1u), 0);
    test_report("order/scratch-and-null");
}

static void test_random_against_naive_partition(void) {
    TwlhdGxVertex v[MAX_TRI * 3u], ref[MAX_TRI * 3u];
    TwlhdGxTexVertex t[MAX_TRI * 3u], tref[MAX_TRI * 3u];
    uint16_t scratch[MAX_TRI];
    unsigned seed = 12345u;
    int round;

    for (round = 0; round < 300; round++) {
        uint32_t tris, i, opaque_ref = 0, got;
        seed = seed * 1103515245u + 12345u;
        tris = 1u + (seed >> 8) % MAX_TRI;
        for (i = 0; i < tris; i++) {
            uint32_t pick;
            seed = seed * 1103515245u + 12345u;
            pick = (seed >> 10) % 4u;
            make(v, t, i, pick == 1u ? 0.5f : 1.0f, pick == 2u ? FMT_A5I3 : (pick == 3u ? FMT_A3I5 : FMT_16C));
            if (pick == 0u || pick == 1u) { /* pick 1 is translucent by alpha */ }
        }
        memcpy(ref, v, sizeof v);
        memcpy(tref, t, sizeof t);
        /* naive stable partition into a second array */
        for (i = 0; i < tris; i++) {
            if (!((ref[i * 3u].rgba[3] > 0.0f && ref[i * 3u].rgba[3] < 1.0f) || twlhd_gx_texture_has_alpha(tref[i * 3u].teximage_param))) opaque_ref++;
        }
        {
            uint32_t a = 0, b = opaque_ref;
            static TwlhdGxVertex nv[MAX_TRI * 3u];
            static TwlhdGxTexVertex nt[MAX_TRI * 3u];
            for (i = 0; i < tris; i++) {
                int tr = (ref[i * 3u].rgba[3] > 0.0f && ref[i * 3u].rgba[3] < 1.0f) || twlhd_gx_texture_has_alpha(tref[i * 3u].teximage_param);
                uint32_t d = tr ? b++ : a++;
                memcpy(&nv[d * 3u], &ref[i * 3u], 3 * sizeof nv[0]);
                memcpy(&nt[d * 3u], &tref[i * 3u], 3 * sizeof nt[0]);
            }
            got = twlhd_gx_order_translucent(v, t, tris * 3u, scratch, MAX_TRI);
            CHECK_EQ_INT(got, opaque_ref * 3u);
            CHECK_EQ_INT(memcmp(nv, v, tris * 3u * sizeof nv[0]), 0);
            CHECK_EQ_INT(memcmp(nt, t, tris * 3u * sizeof nt[0]), 0);
        }
    }
    test_report("order/random-equals-naive-stable-partition");
}

static void test_meta_follows_the_triangles(void) {
    TwlhdGxVertex v[12];
    TwlhdGxTexVertex t[12];
    TwlhdGxPolyMeta m[4];
    uint16_t scratch[4];
    uint32_t i;

    make(v, t, 0, 1.0f, FMT_A5I3);     /* translucent */
    make(v, t, 1, 1.0f, FMT_16C);      /* opaque */
    make(v, t, 2, 0.5f, 0u);           /* translucent */
    make(v, t, 3, 1.0f, 0u);           /* opaque */
    for (i = 0; i < 4u; i++) {
        m[i].poly_id = (uint8_t)(10u + i);
        m[i].poly_seq = 100u + i;
    }
    CHECK_EQ_INT(twlhd_gx_order_translucent_meta(v, t, m, 12u, scratch, 4u), 6);
    CHECK_EQ_INT(m[0].poly_seq, 101);
    CHECK_EQ_INT(m[1].poly_seq, 103);
    CHECK_EQ_INT(m[2].poly_seq, 100);
    CHECK_EQ_INT(m[3].poly_seq, 102);
    for (i = 0; i < 4u; i++) {
        CHECK_EQ_INT(m[i].poly_id, 10 + (int)(m[i].poly_seq - 100u));
        CHECK_EQ_INT((int)v[i * 3u].clip[0], (int)(m[i].poly_seq - 100u));
    }
    /* the meta array may be NULL */
    make(v, t, 0, 1.0f, FMT_A5I3);
    make(v, t, 1, 1.0f, FMT_16C);
    CHECK_EQ_INT(twlhd_gx_order_translucent_meta(v, t, 0, 6u, scratch, 4u), 3);
    test_report("order/meta-follows");
}

static char *slurp(const char *path, size_t *n) {
    FILE *f = fopen(path, "rb");
    char *b;
    long len;
    if (!f) return NULL;
    fseek(f, 0, SEEK_END);
    len = ftell(f);
    fseek(f, 0, SEEK_SET);
    b = malloc((size_t)len + 1u);
    if (!b || fread(b, 1, (size_t)len, f) != (size_t)len) { fclose(f); free(b); return NULL; }
    b[len] = 0;
    fclose(f);
    *n = (size_t)len;
    return b;
}

static int count_substr(const char *hay, const char *needle) {
    int c = 0;
    const char *p = hay;
    while ((p = strstr(p, needle)) != NULL) { c++; p += strlen(needle); }
    return c;
}

static void test_arm11_wiring(void) {
    size_t n;
    char *m = slurp("arm11/source/main.c", &n);
    char *r = slurp("arm11/source/renderer.c", &n);

    CHECK(m != NULL && r != NULL);
    if (m && r) {
        CHECK_EQ_INT(count_substr(m, "twlhd_gx_order_translucent("), 1);
        CHECK_EQ_INT(count_substr(m, "renderer_set_translucent_start("), 1);
        CHECK_EQ_INT(count_substr(r, "draw_vertex_range("), 3);   /* the definition and the two draw paths */
        CHECK(strstr(r, "GPU_WRITE_COLOR") != NULL);
        CHECK(strstr(r, "g_translucent_start_active") != NULL);
    }
    free(m);
    free(r);
    test_report("order/arm11-wiring");
}

int main(void) {
    test_texture_formats();
    test_known_order();
    test_one_group_is_left_alone();
    test_no_texture_array_and_remainder();
    test_scratch_too_small_leaves_everything();
    test_random_against_naive_partition();
    test_meta_follows_the_triangles();
    test_arm11_wiring();
    return test_exit_code();
}
