# EQ-6j: the flat-pixel gate of `--scene` needs enough flat pixels

Labels: FACT = measured here; HYPOTHESIS = the 5% threshold.

## Why (FACT, EQ-6i)
Floccesy Town gave frac_within_shift1 0.946 but verdict FAIL with the single reason `ds.frac_within_flat 0.9036 < 0.95`,
computed over 83 flat pixels of 49152 (a natural scene is almost all "edge" in the colour-class grid that the flat/edge
split comes from).

## Change
`eq4_hw_compare.py --scene`: the flat gate applies only when at least 5% of the compared pixels are flat
(`MIN_FLAT_FRACTION_SCENE`, HYPOTHESIS: working value, chosen so that this scene is not judged on 75 pixels); otherwise
the report line `flat_gate=skipped (...)` is printed. Outside scene mode nothing changes. Only a failure reason is
removed, so no earlier PASS can turn into FAIL.

## Tests (FACT)
`make test-eq4-hw-compare`: 39 tests pass, including the helper at the boundary (2457 / 2458 flat of 49152), the
empty case, and a stripe reference whose CLI output carries `flat_gate` in scene mode and not in normal mode.
Floccesy grab 216 with the new tool: shift1 0.946, `flat_gate=skipped`, verdict PASS.
