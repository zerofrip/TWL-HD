# EQ-6i: an outdoor town scene (Floccesy Town, in front of the Pokemon Center)

Labels: FACT = measured here; INFERENCE; UNVERIFIED. One console, one capture board, one capture.

## Capture (FACT)
Procedure EQ-5v part B, rec3 ROM, DSi mode. Two earlier attempts were unusable and are not results: the console was still
showing the log pages of the previous capture (first attempt: payload byte-identical to EQ-6e), and the recording had been
started while the log pages were already on screen (second attempt: no pre-trigger grabs of the scene). The third attempt
started the recording while the game ran, then the owner pressed L+R+SELECT+START: 2639 distinct grabs, 240 before the
header; 60 pages found (240 CRC ok, 22 CRC-bad grabs of the same pages ignored), payload 187588 B, swap 273, 12284
entries, 59 textures. Local artifacts (not in the repo): hwtest-staging/run80/scene7.

## Comparison (FACT, Azahar render of the EQ-5t arm11 build, `gx = cull ds_stack`, `eq4_hw_compare.py --scene`)
Grabs 200-232 (static scene): mean abs R/G/B 8.8/8.7/10.4, frac_within 0.820 (edge 0.820), frac_within_shift1 0.946,
non-background pixels 48993 against 49111, bbox deviation 0. Earlier grabs of the same run (150): 0.897. This is the best
shift1 of the scenes captured so far (ref3 0.980 is higher, but a different kind of scene; sceneA 0.926, Pokemon Center
0.911, battle 0.914).
The tool prints verdict FAIL for one reason only: `ds.frac_within_flat 0.9036 < 0.95`, computed over 83 flat pixels of
49152 (the scene is almost all "edge" by the tool's colour-class grid), i.e. 75 pixels. INFERENCE: the flat gate is a gate
for synthetic patterns and is meaningless here; the verdict is not a statement about the render.

## Open
Not rendered on the 3DS console. The flat gate of `--scene` should be skipped when too few pixels are flat (proposed,
not done in this report).
