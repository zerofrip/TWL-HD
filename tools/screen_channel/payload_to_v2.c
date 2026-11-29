/* SPDX-License-Identifier: Apache-2.0 */
/* Turns the payload of the screen data channel (tools/screen_channel/pages.py) into a TWL-HD v2 capture file.
 *
 *   payload_to_v2 <payload> <out.bin>
 *
 * The first command of the frame is a COLOR with the vertex colour the frame began with; the render state words are
 * written for the registers, in the order, of the emulator dumper (disp3dcnt, edge colours, alpha test reference,
 * clear colour and depth, fog colour, offset and table, toon table). Build (from the repository root):
 *
 *   gcc -Icommon tools/screen_channel/payload_to_v2.c common/twlhd_v2_write.c common/twlhd_v2_parse.c -o payload_to_v2
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "twlhd_v2_format.h"
#include "twlhd_v2_write.h"

#define PAYLOAD_MAGIC 0x32475754u

int main(int argc, char **argv) {
    if (argc != 3) {
        fprintf(stderr, "usage: %s <payload> <out.bin>\n", argv[0]);
        return 2;
    }
    FILE *f = fopen(argv[1], "rb");
    if (!f) { perror("payload"); return 1; }
    fseek(f, 0, SEEK_END);
    long n = ftell(f);
    fseek(f, 0, SEEK_SET);
    if (n < 332) { fprintf(stderr, "payload too short\n"); return 1; }
    uint32_t *w = malloc((size_t)n);
    if (!w || fread(w, 1, (size_t)n, f) != (size_t)n) { fprintf(stderr, "read failed\n"); return 1; }
    fclose(f);
    if (w[0] != PAYLOAD_MAGIC) { fprintf(stderr, "bad magic %08x\n", w[0]); return 1; }
    uint32_t seq = w[1], count = w[2], start_color = w[3], tex_words = w[4];
    if ((uint64_t)(5 + 78 + 2ull * count + tex_words) * 4 > (uint64_t)n) { fprintf(stderr, "payload shorter than its header says\n"); return 1; }
    const uint32_t *rs = w + 5;
    const uint32_t *ent = w + 83;
    const uint32_t *tex = ent + 2 * (size_t)count;

    TwlhdV2RstaEntry rsta[78];
    int ri = 0;
#define ADD(a, wd) do { rsta[ri].addr = (a); rsta[ri].value = rs[ri]; rsta[ri].gx_index = 0; rsta[ri].width = (wd); ri++; } while (0)
    ADD(0x04000060u, 2);
    for (int i = 0; i < 8; i++) ADD(0x04000330u + 2u * i, 2);
    ADD(0x04000340u, 2); ADD(0x04000350u, 4); ADD(0x04000354u, 2); ADD(0x04000358u, 4); ADD(0x0400035Cu, 2);
    for (int i = 0; i < 32; i++) ADD(0x04000360u + i, 1);
    for (int i = 0; i < 32; i++) ADD(0x04000380u + 2u * i, 2);

    TwlhdV2CmdEntry *g = malloc(sizeof(TwlhdV2CmdEntry) * ((size_t)count + 1));
    g[0].cmd_word = 0x20;
    g[0].value = start_color;
    for (uint32_t i = 0; i < count; i++) {
        g[i + 1].cmd_word = ent[2 * i];
        g[i + 1].value = ent[2 * i + 1];
    }

    uint32_t nrec = tex_words ? tex[0] : 0;
    TwlhdV2TexEntry *te = calloc(nrec ? nrec : 1, sizeof(TwlhdV2TexEntry));
    const uint8_t *p = (const uint8_t *)(tex + 1);
    for (uint32_t i = 0; i < nrec; i++) {
        const uint32_t *h = (const uint32_t *)p;
        te[i].teximage_param = h[0];
        te[i].pltt_base = h[1];
        te[i].texel_bytes = h[2];
        te[i].palette_bytes = h[3];
        te[i].index_bytes = h[4];
        p += 20;
        te[i].texel = p; p += (h[2] + 3u) & ~3u;
        te[i].palette = p; p += (h[3] + 3u) & ~3u;
        te[i].index = p; p += (h[4] + 3u) & ~3u;
    }

    TwlhdV2WriteParams prm;
    memset(&prm, 0, sizeof prm);
    prm.rsta = rsta;
    prm.rsta_count = 78;
    prm.frame_index = seq;
    prm.flags = TWLHD_V2_FLAG_FRAME_COMPLETE;
    prm.backend_id = TWLHD_V2_BACKEND_SYNTHETIC;
    prm.coverage_flags = 0x7;
    prm.gxcm = g;
    prm.gxcm_count = count + 1;
    prm.tex = nrec ? te : NULL;
    prm.tex_count = nrec;
    uint8_t *out = calloc(1, TWLHD_V2_FILE_MAX);
    size_t sz = 0;
    TwlhdV2Result r = twlhd_v2_write(&prm, out, TWLHD_V2_FILE_MAX, &sz);
    if (r != TWLHD_V2_OK) { fprintf(stderr, "write failed (%d)\n", (int)r); return 1; }
    FILE *o = fopen(argv[2], "wb");
    if (!o || fwrite(out, 1, sz, o) != sz) { fprintf(stderr, "cannot write %s\n", argv[2]); return 1; }
    fclose(o);
    printf("wrote %zu bytes: %u commands, %u textures, frame %u\n", sz, count + 1, nrec, seq);
    return 0;
}
