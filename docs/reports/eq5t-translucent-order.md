# EQ-5t: opaque-first / translucent-second draw order

## Change
- `common/twlhd_gx_order.{h,c}`: stable partition of triangles, opaque first, translucent after (submission order kept).
  Translucent = vertex alpha < 1, or texture format A3I5 (1) / A5I3 (6).
- `arm11`: after interpretation the vertices are reordered; the renderer draws the opaque part with depth write
  and the translucent part with `GPU_WRITE_COLOR` (no depth write).
- Alpha 0 (wireframe on the DS) is treated as opaque.
- Not honoured (approximations, UNVERIFIED against hardware): POLYGON_ATTR bit 11; depth write of opaque texels of
  alpha-textured polygons; the translucent group keeps submission order (manual-sort), the DS auto-sort by Y
  (SWAP_BUFFERS bit 0 = 0) is not implemented.

## Tests
- `tests/host/test_gx_order.c` (7 checks, ASan/UBSan): known order, one-group, remainder, small scratch, NULL arrays,
  300 random cases against a naive stable partition, arm11 wiring text checks. All pass.

## Measurement (Azahar host, arm11 build, options `gx = cull ds_stack`) against console grabs
Reproduce: `az44/az_three.sh <label> <v2> <3dsx> <opts>` with v2 from `tools/screen_channel/payload_to_v2` of the decoded
payloads, then `tools/eq4_hw_compare.py --capture <grab> --reference <ppm> --azahar-correction auto`.
Raw artifacts (local, not in the repo): hwtest-staging/run74 (v2 files), az44/az_ordref3_199.ppm, az44/az_ordA_199.ppm,
console grabs run72/ref3 (index 238) and run73/sceneA (index 200/230). Results from this session; the numbers are
single runs, one console, one capture.
| scene | before (mean abs R/G/B, within) | after |
|---|---|---|
| ref3 (eq4_hw_compare) | 5.3 / 11.5 / 15.9, 79.9% — PASS | 4.0 / 5.7 / 5.6, 88.6% — PASS (edge 68.9% -> 83.7%) |
| sceneA | 23.0 / 17.1 / 12.0, 64.2% — FAIL | 15.7 / 11.5 / 8.2, 68.9% — FAIL (flat 99.7%, edge 68.5%) |

## Status
- The ordering explains most of the blue/green bias in ref3. sceneA still fails on edge pixels and red error.
- Console re-test of the new 3dsx: not done (needs an approved procedure).
- Open: edge marking (DISP3DCNT bit 5 is set in sceneA), bit 11, carried-over position matrix, SHININESS table.
