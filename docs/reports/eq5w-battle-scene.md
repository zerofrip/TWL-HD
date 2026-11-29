# EQ-5w: a battle scene from the console (Pokemon Black 2 US, rec3 ROM, DSi mode)

Labels: FACT = measured here; INFERENCE; HYPOTHESIS; UNVERIFIED. One console, one capture board, one scene.

## Capture and decode (FACT)
Procedure of EQ-5v part B. Capture board recording until the page header, 45 s after it: 2684 distinct grabs.
`tools/screen_channel/decode_grabs.py`: 52 pages, 208 CRC ok, 0 bad. Payload 163040 B: swap 3911, 9769 entries,
12 textures. `payload_to_v2`: 9770 commands. Local artifacts (not in the repo): hwtest-staging/run75
(battle/ grabs, battle.payload, battle.v2.bin). The static scene is grab index 230..236 (index 238 is the switch to the
page screen).

## Render against the console (FACT, Azahar host, EQ-5t arm11 build, `gx = cull ds_stack`)
`eq4_hw_compare.py --scene`: ds.frac_within_shift1 best 0.665 (threshold 0.85, HYPOTHESIS from EQ-5u) -> FAIL;
mean abs R/G/B 28.5/24.9/14.3; ds.frac_within_flat 0.979. Upper part of the screen agrees (sampled pixels within a few
levels); the lower third (DS y >= about 145) is darker on the console: sampled pixels (41,48,16) against (100,105,40),
ratio 0.4-0.6, texture detail kept. Band y 160-230 mean R/G/B: console 57/73/30, render 89/107/35.

## What was ruled out or narrowed (FACT unless marked)
- Ablation on the same payload, band mean: without NORMAL commands 83/120/51; without LIGHT_COLOR 6/17/2. The console
  value lies between "lights black" and the lit render: the lit render is too bright, lighting is not simply absent.
- The stream has one translucent group only: 126 vertices, alpha 0.5, white, x 43-220, y 64-171 (textures with a
  palette whose colours 1..15 are black: a shadow-like texture; INFERENCE, not verified). No dark translucent quad
  covers the lower band.
- LIGHT_VECTOR is set after an in-frame MTX_MODE=2 load of a 4x3 matrix (entries 77-89, first LIGHT_VECTOR 90), so the
  first light set does not depend on a carried-over directional matrix. The other three sets were not checked.
- Vertex colours in the lower band (0.9/0.7/0.5, 0.5/0.4/0.3) are the same values as in the upper part, which agrees.
- Recorder palette read (g3x.c TwlhdTexCollect/TwlhdPalByte) reviewed in source: reads the banks as the game left them.
  No defect found.

## Open (HYPOTHESIS, UNVERIFIED)
- The darkening of the lower band may come from a 2D layer (alpha blend or brightness) outside the GX stream. Check:
  render the same scene in DeSmuME with only the 3D layer and compare with the console; or show only the 3D layer on the
  console (recorder change, needs a procedure).
- Not checked: light sets 2-4, SHININESS table, edge marking on this scene.
