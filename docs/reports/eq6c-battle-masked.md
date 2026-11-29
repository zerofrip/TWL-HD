# EQ-6c: the battle scene compared with the information box masked

Labels: FACT = measured here; INFERENCE; UNVERIFIED. Scene and renders of EQ-5z/EQ-6a (hwtest-staging/run78).

## Comparison (FACT)
`eq4_hw_compare.py --scene --mask 0,16,130,60` (EQ-6b; the rectangle is the DS area of the 2D information box found in
EQ-6a, 5895 pixels, chosen by eye from the measured error cells, so it is generous), grabs 215-218 of the 240 before the
header, Azahar render of the EQ-5t arm11 build:

| | mean abs R/G/B | frac_within | frac_within_shift1 | verdict |
|---|---|---|---|---|
| no mask (EQ-5z, grab 216) | 10.7 / 10.7 / 10.4 | 0.800 | 0.914 | PASS |
| mask 0,16,130,60 (grab 216) | 7.6 / 8.4 / 7.8 | 0.841 | 0.940 | PASS |
Grabs 215/217/218 with the mask: shift1 0.9396 / 0.9405 / 0.9401.

## Reading (INFERENCE)
The masked area explains about 3 levels of the mean error and 2.6 points of shift1; the rest of the scene is within the
tolerance. The mask hides a region on purpose, so the masked figure is not a claim about that region. The threshold
0.85 is the HYPOTHESIS of EQ-5u. One console, one capture, one battle.
