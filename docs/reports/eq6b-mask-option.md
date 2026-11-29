# EQ-6b: --mask option for tools/eq4_hw_compare.py

Labels: FACT = measured here; INFERENCE; UNVERIFIED.

## What it does (FACT)

- `--mask X0,Y0,X1,Y1` (repeatable) excludes DS pixels inside the given
  rectangles from the DS-space per-pixel metrics only:
  `ds.mean_abs_r/g/b`, `ds.frac_within`, `ds.frac_within_flat`,
  `ds.frac_within_edge`, and `ds.frac_within_shift1` (scene mode).
- Coordinates are DS pixels (0..255 / 0..191), both ends inclusive,
  with X0<=X1 and Y0<=Y1. Invalid or out-of-range values are an InputError
  (exit 2).
- bbox checks, non-background counts, class statistics, and all `capture.*`
  metrics are unchanged by the mask.
- `mask_rects=<n>` and `mask_pixels=<n>` are printed only when at least one
  `--mask` is given; `mask_pixels` counts the union of rectangles (overlaps
  counted once). Without `--mask` the output is byte-identical to before.
- If every DS pixel is masked, the verdict is `NOT-COMPARABLE` with reason
  "all DS pixels are masked".

## What is verified (FACT)

- Unit tests in `tools/test_eq4_hw_compare.py` (class `Eq4MaskTest`) cover:
  (a) a wrong-colour block fails without the mask and passes with a covering
  mask; (b) `mask_pixels` equals the rectangle area; (c) overlapping
  rectangles counted once; (d) invalid masks exit 2; (e) a full mask is
  `NOT-COMPARABLE`; (f) no `mask_` lines without `--mask`.
- Verification command: `make test-eq4-hw-compare`.

## Notes (INFERENCE)

- The shift1 neighbourhood search may still read masked pixels of the other
  image; only the masked pixel itself is never counted. This keeps the resampling
  context intact while excluding the masked region from the score.
- The mask is intended for 2D UI boxes (message window, info boxes) that are
  outside the GX stream, as noted in `docs/reports/eq6a-battle-residual.md`.
