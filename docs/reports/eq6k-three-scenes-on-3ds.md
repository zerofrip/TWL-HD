# EQ-6k: three more scenes on a New 3DS (sequence mode) against the DS console and Azahar

Labels: FACT = measured here; INFERENCE; UNVERIFIED. One 3DS, one DSi, one capture board, one capture each.

## Run (FACT)
Build: arm11 from main (EQ-5t renderer, 3dsx sha256 prefix c6bb82bead0bb5ea), options `gx = cull ds_stack`. SD (written by FTP, own
files, to be removed afterwards): `/twlhd_seq/seq_000.bin` battle without message window (EQ-5z), `seq_001.bin` Pokemon
Center (EQ-6e), `seq_002.bin` Floccesy Town (EQ-6i); `/twlhd_frame.bin` untouched. The owner started the 3dsx and pressed X
(sequence mode); 90 top-screen grabs at 0.5 s with cc3dsfs show the three frames in a loop (26 / 39 / 25 grabs). Local
artifacts (not in the repo): hwtest-staging/run76/seqshots.
The 3DS grab nearest the Azahar render of the same frame was used (mean abs per channel over the screen: Pokemon Center
1.6, Floccesy 3.9, battle 4.0), then compared to the DS console capture used in EQ-5z/6e/6i.

## Against the DS console (FACT, `eq4_hw_compare.py --scene`; mean abs R/G/B, frac_within, frac_within_shift1)
| scene | 3DS console render | Azahar render |
|---|---|---|
| Pokemon Center | 12.5/10.5/10.8, 0.751, 0.929 | 15.7/13.4/13.2, 0.717, 0.911 |
| Floccesy Town | 8.2/7.6/9.8, 0.844, 0.964 | 8.8/8.7/10.4, 0.820, 0.946 |
| battle (no message) | 9.7/8.7/9.2, 0.876, 0.934 | 10.7/10.7/10.4, 0.800, 0.914 |
All six PASS under `--scene` (HYPOTHESIS thresholds of EQ-5u and EQ-6j; the flat gate is skipped for the last four).

## Reading (INFERENCE)
As on ref3 and sceneA (EQ-5x) the 3DS console render is closer to the DS console than the Azahar render in every scene,
so Azahar is a conservative stand-in for the console on these six frames. The battle frame still contains the 2D
information box (EQ-6a) that no GX stream can reproduce; it is not masked here.
