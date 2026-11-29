# EQ-5z: a battle scene without the message window passes the scene comparison

Labels: FACT = measured here; INFERENCE; UNVERIFIED. One console, one capture board, one capture, one battle.

## Capture (FACT)
Procedure EQ-5v part B, rec3 ROM, DSi mode. The owner went on to the command-selection screen of a battle (no message
window) and pressed L+R+SELECT+START. 2787 distinct grabs; 53 pages, 212 CRC ok, 0 bad; payload 165128 B, swap 712,
10030 entries, 12 textures. Local artifacts (not in the repo): hwtest-staging/run78.

## Comparison (FACT, Azahar host, EQ-5t arm11 build, `gx = cull ds_stack`, `eq4_hw_compare.py --scene`)
Best grab (index 215-218 of the 240 before the header; the scene still animates, so the grab index matters):
ds.mean_abs R/G/B 10.7/10.7/10.4, frac_within 0.800, frac_within_shift1 0.914, verdict PASS.
Grabs 205/210/221: 0.729/0.832/0.876. The earlier battle frame with the message window (EQ-5w/EQ-5y): 0.665-0.700, FAIL.
The 3D rendering of this battle frame was not run on the 3DS console.

## Reading (INFERENCE)
The dark lower band of EQ-5w came from the message window (a 2D layer outside the GX stream), not from the recorded
stream, the interpreter or the renderer: without the window the same pipeline passes. The threshold 0.85 is the
HYPOTHESIS of EQ-5u. Not checked: edge marking, light sets 2-4, SHININESS on this scene.
