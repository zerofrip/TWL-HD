# EQ-5y: the dark lower band of the battle scene is a full-width overlay, not geometry (INFERENCE)

Labels: FACT = measured here; INFERENCE; UNVERIFIED. Scene and artifacts as in EQ-5w (hwtest-staging/run75, run76).

## 3DS console render of the battle frame (FACT)
Procedure EQ-5v part A with the battle frame (164344 B, prefix e9f310d397289590) and `gx = cull ds_stack`, same 3dsx as
EQ-5x. Against the DS console (`eq4_hw_compare.py --scene`): 3DS render mean abs R/G/B 24.3/21.6/12.4,
frac_within_shift1 0.700 (FAIL); Azahar 28.0/24.5/14.0, 0.665 (FAIL). 3DS render against the Azahar render: 5.5/3.6/3.8.
So the lower-band difference is not a PICA or Azahar difference. After the run the owner-side files were restored over
FTP (twlhd_frame.bin 1128 B, prefix 2decd74dead1044f, read back identical; own twlhd_opts.txt deleted; log in
CONSOLE_ACTION_LOG.txt).

## Where the difference starts (FACT, DS console grab vs Azahar render, brightness ratio per 8 capture rows)
Ratio console/render is 0.98-1.08 from DS y 59 to 136 (one dip to 0.79 at DS y 46), then falls at DS y about 147 and
stays at 0.42-0.44 across the full width (20 columns of 16 px each, x 40-360 of the capture) at capture rows 222-228,
with bright and dark bands near rows 184-198 (frame-like lines). A step at one row, constant over the whole width,
with the texture kept, is not what polygons of the recorded stream would give: the stream has no dark translucent
polygon there (EQ-5w) and the lighting ablations do not reach it.
INFERENCE (not verified): a 2D layer over the lower part of the top screen, for example the battle message window (a
dark translucent box with a border) at the start of the battle. UNVERIFIED: whether that window is on the top screen
in this game; a DeSmuME run of the same battle with only the 3D layer, or a console capture of a battle without a
message, would settle it.

## Consequence
The GX stream and the renderer are not shown to be wrong in the lower band. For battle scenes the comparison should
exclude the rows of the overlay (or use a capture without the message window) before a verdict is read.
