# EQ-6e: an interior scene (Pokemon Center) from the console

Labels: FACT = measured here; INFERENCE; UNVERIFIED. One console, one capture board, one capture.

## Capture and decode (FACT)
Procedure EQ-5v part B, rec3 ROM, DSi mode, inside a Pokemon Center. 2732 distinct grabs; 68 pages, 272 CRC ok, 0 bad;
payload 212068 B, swap 156, 14756 entries, 43 textures. The scene is static (grabs 200-232 give the same number).
Local artifacts (not in the repo): hwtest-staging/run79.

## Comparison (FACT, Azahar render of the EQ-5t arm11 build, `gx = cull ds_stack`, `--scene`, no mask)
Grab 215: mean abs R/G/B 15.7/13.4/13.2, frac_within 0.717 (flat 0.978, edge 0.619), frac_within_shift1 0.911, PASS
(threshold 0.85 is the HYPOTHESIS of EQ-5u). Non-background pixels: reference 36020, capture 36423. The lower quarter of
the screen is empty in both.
Per 40 x 30 cell the mean difference is 16-98; the highest cells (88-98) are in the top row, x 120-240 of the capture.
Unmatched pixels (3x3 search, error sum > 90): 1776 where the console is darker, 844 where it is brighter.

## Reading (INFERENCE)
The scene passes, but the mean error (about 13-16 levels) is higher than in ref3, sceneA and the battle, and the
unmatched pixels lean to the dark side 2:1. This could be edge marking or lighting, or a 2D element; none of these was
tested here. Not rendered on the 3DS console. UNVERIFIED: what the top-row cells contain.
