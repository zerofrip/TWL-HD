# EQ-6f: edge marking is on in the field and interior scenes and shows on the console

Labels: FACT = measured here; INFERENCE; UNVERIFIED. Scenes: Pokemon Center (EQ-6e), sceneA, battles (EQ-5w/5z).

## The registers (FACT, from the recorded RSTA words of each payload)
| scene | DISP3DCNT | edge colours 0..7 (RGB555) |
|---|---|---|
| Pokemon Center | 0x39 (bit 5 set: edge marking) | 0000 1084 2108 318c 4210 5294 6318 4210 (black to dark grey) |
| sceneA (EQ-5t) | 0x39 | not extracted here |
| battle with and without message | 0x19 (bit 5 clear) | 0000 0027..002d |
So edge marking is enabled in the field and interior scenes and disabled in the battle scenes.

## Where the unmatched pixels are (FACT, Pokemon Center, grab 215, Azahar render, 3x3 match, error sum > 90)
Triangle edges of the interpreter output were drawn into a DS-resolution mask and widened by 1 DS px (script
hwtest-staging/run79/edge_band.py; 41050 of 61600 sampled pixels are inside the band because the scene is dense):
| | in the edge band | outside the band |
|---|---|---|
| console darker than the render | 1686 (rate 0.041) | 90 (0.0044) |
| console brighter than the render | 733 (rate 0.018) | 111 (0.0054) |
The dark excess near polygon borders (rate ratio 9.3 against 3.3 for the bright side) is what edge marking would give.
In the battle scenes (bit 5 clear) the unmatched pixels were balanced (EQ-6a: 259 dark, 325 bright).

## Reading (INFERENCE)
The renderer does not implement edge marking; the console does, in the scenes whose DISP3DCNT has bit 5. This is the
likely cause of the low edge fractions (sceneA 0.64-0.69, Pokemon Center 0.62) and part of the dark bias. UNVERIFIED:
how much of the remaining mean error it explains; the exact DS rule (edge pixels where the polygon ID differs from a
neighbour, colour from the edge colour table by ID/8) is from DeSmuME knowledge, not checked here.

## Needed to implement (SOURCE-READ, not done)
Edge marking needs the polygon ID of every pixel (an ID buffer): the PICA path has no ID attribute in the clip vertex
format and no second render target in `arm11`. Options: an ID pass into a second target followed by a screen-space
pass, or an approximation from the depth/silhouette. Both are new renderer work with hardware risk only for the 3DS
homebrew (no system access).
