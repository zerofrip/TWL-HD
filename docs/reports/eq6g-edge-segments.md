# EQ-6g: polygon ids and edge segments (stage 1 of edge marking, host only)

Labels: FACT = measured here; INFERENCE; UNVERIFIED. Written and tested on the host; nothing runs on a console yet.
Implemented directly (not through the pipeline) on the owner's instruction that free workers are for EASY/LOW tasks only.

## Change
- `common/twlhd_gx_interp.[ch]`: `TwlhdGxPolyMeta {poly_id, poly_seq}` per output triangle, returned by the new
  `twlhd_gx_interpret_opts_meta()` / `twlhd_gx_interpret_auto_meta()`. The id is POLYGON_ATTR bits 24..29 applied at
  BEGIN_VTXS; the sequence number is one per DS polygon (the two triangles of a split quad share it, each strip
  triangle is its own polygon). The existing functions call the new ones with NULL; their output is unchanged.
- `common/twlhd_gx_edges.[ch]`: `twlhd_gx_edge_segments()` returns the polygon boundary (internal quad diagonals and edges
  shared with a polygon of the same id removed; edges shared with a different id kept once per owner; unshared edges
  kept; w <= 0 skipped); `twlhd_gx_edge_quads()` widens segments to thin quads in clip space with the colour of
  `edge_colours[poly_id >> 3]`.
- APPROXIMATION (UNVERIFIED against hardware): polygon-boundary geometry instead of a per-pixel id comparison; shared-edge
  match quantises NDC x/y to 1/1000.

## Verification (FACT)
- `tests/host/test_gx_edges.c`: 11 tests pass under ASan/UBSan; `make host-test` exits 0; `make arm11` builds.
- Mutants (each makes at least one test fail): no diagonal rule, no same-id rule, id not applied at BEGIN, colour
  channel, edge-table index, half width, w <= 0 guard in the quad builder (the last one survived until a test was added).
  One survivor is equivalent: dropping the `seq !=` condition of the same-id rule changes nothing, because the diagonal
  rule has already removed same-polygon pairs.
- Not done: renderer integration, Azahar and console measurements (stages 2 and 3).
