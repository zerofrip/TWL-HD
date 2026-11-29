# EQ-5x: the arm11 renderer on a New 3DS console (EQ-5t build), against Azahar and against the DS console

Labels: FACT = measured here; INFERENCE; UNVERIFIED. One 3DS, one DS/DSi, one capture board, one capture each.

## Run (FACT)
Procedure: EQ-5v part A. Build: arm11 from main b2d036a (3dsx sha256 prefix c6bb82bead0bb5ea, 208988 B). SD root:
`/twlhd_frame.bin` = ref3 (450640 B, prefix 666793fb4e2d3a0e) and then sceneA (269696 B, prefix 19466f2743de9a5b);
`/twlhd_opts.txt` = `gx = cull ds_stack`. The owner started the 3dsx and pressed A; the top screen was captured with
cc3dsfs (6 grabs each, identical). Afterwards the owner restored the files: FTP read-only check showed
`/twlhd_frame.bin` 1128 B (prefix 2decd74dead1044f) and `/twlhd_frame_v2.bin` 952 B (prefix f75747cd30acfbb4), both
equal to the backups taken before the run; no `twlhd_opts.txt`. No NAND, system or boot-chain access.
Local artifacts (not in the repo): hwtest-staging/run76.

## 3DS console against the Azahar render of the same frame (FACT, mean abs R/G/B, display row shift 1 applied)
| frame | 3DS vs Azahar |
|---|---|
| ref3 | 0.62 / 0.79 / 0.81 |
| sceneA | 10.4 / 7.6 / 6.2 (old draw order, before EQ-5t: 18.3 / 13.5 / 10.1) |
sceneA: the error sits in the right upper half (grass-like texture), x about 250-340, y about 40-170; there the best
shift is (-1,+2) against (0,+1) in the left part, and the sum of channel differences stays at 41 per pixel.
INFERENCE (not verified): a texture sampling or interpolation difference between the PICA and Azahar.

## Which render is closer to the DS console (FACT, `eq4_hw_compare.py --scene`, DS capture as `--capture`)
| scene | reference | mean abs R/G/B | frac_within | frac_within_shift1 |
|---|---|---|---|---|
| ref3 | 3DS console | 3.2 / 4.3 / 4.4 | 0.912 | 0.987 |
| ref3 | Azahar | 4.0 / 5.7 / 5.6 | 0.886 | 0.980 |
| sceneA | 3DS console | 12.5 / 9.1 / 6.9 | 0.739 | 0.954 |
| sceneA | Azahar | 15.9 / 11.6 / 8.3 | 0.688 | 0.926 |
All four are PASS under the `--scene` gate (HYPOTHESIS threshold 0.85, EQ-5u).
INFERENCE: on both scenes the 3DS console render is closer to the DS console than the Azahar render is, so Azahar is a
conservative stand-in for the console on these two frames. The battle scene (EQ-5w) was not run on the 3DS.
