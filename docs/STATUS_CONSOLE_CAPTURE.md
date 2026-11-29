# Status: DS GX streams from a console, rendered on a New 3DS (EQ-5m .. EQ-6c)

Labels: FACT = measured in the cited report; INFERENCE; HYPOTHESIS; UNVERIFIED. One DSi, one New 3DS, one capture board;
nothing here is a hardware-equality claim.

## What works (FACT, reports in `docs/reports/`)
- A rebuilt retail game (local decompilation, not in this repo) records its GX command stream, stops, and shows the log as
  colour-cell pages on the top screen; a passive capture board records them; `tools/screen_channel` decodes them
  (EQ-5o .. EQ-5s). DSi boot fix, extended log buffer, textures and start state: EQ-5p, EQ-5q, EQ-5r.
- The decoded frame is converted to a v2 file and rendered by `arm11` on a New 3DS (EQ-5x) and by the Azahar host.
- Draw order opaque-first / translucent-second (EQ-5t) lowered the mean absolute difference against the DS console:
  ref3 5.3/11.5/15.9 -> 4.0/5.7/5.6; sceneA 23.0/17.1/12.0 -> 15.7/11.5/8.2.
- `tools/eq4_hw_compare.py --scene` (shift-tolerant match, EQ-5u) and `--mask` (EQ-6b) compare natural scenes.

## Scenes (FACT, `frac_within_shift1`, `--scene`, threshold 0.85 is a HYPOTHESIS)
| scene | Azahar render | 3DS console render | report |
|---|---|---|---|
| ref3 (first 3D scene) | 0.980 | 0.987 | EQ-5s, EQ-5x |
| sceneA (field) | 0.926 | 0.954 | EQ-5u, EQ-5x |
| battle, message window shown | 0.665 | 0.700 | EQ-5w, EQ-5y (FAIL) |
| battle, no message window | 0.914 (0.940 with the info box masked) | not run | EQ-5z, EQ-6c |
| Pokemon Center (interior) | 0.911 | not run | EQ-6e |

## Open
- 2D layers (message window, information boxes) are outside the GX stream: INFERENCE, not verified with a 3D-only render.
- State carried over from before the recorded frame (matrices, mode) is not recorded; first light set does not depend on
  it (EQ-5w), other sets unchecked. Edge marking and SHININESS: no visible effect on the battle scene (EQ-6a).
- POLYGON_ATTR bit 11 and depth write of opaque texels of alpha textures are not honoured (EQ-5t, approximations).
- The translucent group keeps submission order; DS auto-sort by Y is not implemented.
- sceneA, right upper area: the 3DS console and Azahar differ (EQ-5x); cause not found.
- One console, one capture per scene; more scenes (interiors, effects) not captured.
