# EQ-6h: edge marking as polygon-boundary geometry does not help (negative result)

Labels: FACT = measured here; INFERENCE; UNVERIFIED. Azahar host, EQ-5t arm11 build plus the EQ-6g edge quads; scenes
Pokemon Center (EQ-6e, grab 215/216) and sceneA (EQ-5u, grab 200), `eq4_hw_compare.py --scene`. The arm11 integration was
tried and removed; only helpers that are tested on the host stay.

## What was tried (FACT)
After the opaque/translucent ordering, the opaque triangles' boundary segments (EQ-6g) were widened to one-DS-pixel quads
with the edge colour of `poly_id >> 3` (colours and DISP3DCNT bit 5 read from the RSTA words), appended behind the
vertices and drawn colour-only with the depth test. The quads' z was moved by a bias of -0.002 (towards the viewer) or
+0.002 / +0.02 (away).

## Result (FACT, mean abs R, frac_within_edge, frac_within_shift1; baseline without edges)
| variant | Pokemon Center | sceneA |
|---|---|---|
| baseline | 15.72, 0.619, 0.911 | 15.91, 0.684, 0.926 |
| all kept segments, bias -0.002 | 28.31, 0.536, 0.810 | 27.71, 0.633, 0.853 |
| bias +0.002 (edges mostly hidden) | 16.17, 0.616, 0.909 | 16.06, 0.683, 0.925 |
| bias +0.02 (edges hidden) | 15.72, 0.619, 0.911 | 15.91, 0.684, 0.926 |
| only edges shared with a polygon of another id | 15.71, 0.619, 0.911 | 15.91, 0.684, 0.926 |
| only edges no polygon touches | 28.36, 0.536, 0.809 | 27.71, 0.633, 0.853 |

## Reading (INFERENCE)
Edges between two polygons of different ids that share a vertex pair are rare in these meshes (almost no change). The
unshared edges are the ones that matter, but they include every mesh border that does not match vertex for vertex and
every tile border, so the quads over-mark and the error doubles. The DS compares polygon ids per pixel; boundary
geometry cannot tell a silhouette from a mesh seam. A real fix needs a per-pixel id buffer (a second render target and a
screen-space pass), which is not built. The gain at stake is small: edge-band pixels are about 2.7% of the screen and both
scenes pass the scene comparison already (EQ-6e).
Kept: `twlhd_gx_edge_config_from_view()`, `twlhd_gx_edge_segments_ex()` (flags) and
`twlhd_gx_order_translucent_meta()` with host tests; no arm11 wiring.
