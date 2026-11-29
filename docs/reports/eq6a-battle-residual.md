# EQ-6a: what is left of the battle scene difference (no edge-marking signature, 2D boxes)

Labels: FACT = measured here; INFERENCE; UNVERIFIED. Scene of EQ-5z (hwtest-staging/run78, grab index 216, Azahar render
with the EQ-5t arm11 build, best shift (+1,+2) capture px).

## Where the error is (FACT)
Mean absolute difference per 40 x 30 cell is 8-20 over most of the screen. Three cells of the row y 30-60, x 40-160,
reach 121-159 and one cell near y 180-210, x 120 reaches 79. Pixels that stay unmatched after a 3x3 neighbourhood
search (error sum > 90): 2190 inside x < 200, y 30-64, and 584 elsewhere.
In the first region the console pixels are flat UI colours: (24,24,24), (0,138,41) and (0,121,156), where the render has
ground/sky texture ((70,74,47), (146,128,96)). INFERENCE: this is the 2D information box (name plate and HP bar) of the
battle, outside the GX stream, like the message window of EQ-5y. UNVERIFIED in this work.

## Edge marking, lights, shininess (FACT, INFERENCE)
Outside that region the unmatched pixels are balanced: 259 where the console is darker, 325 where it is brighter.
Edge marking (DISP3DCNT bit 5 or the edge colour table in the stream) would darken pixels at polygon borders on the
console only, so a one-sided dark excess would be expected; none is seen. INFERENCE: on this scene edge marking, the
other light sets and SHININESS are not a visible source of error. Not shown for other scenes.

## Consequence
A fair comparison of a battle scene should mask the 2D boxes (the message window and the information boxes), or the
renderer would have to draw them, which is outside the GX stream.
