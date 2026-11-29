# EQ-5s: a frame taken from a console, rendered, and compared with the console's screen

Status: one console, one capture board, one scene (the first 3D scene after the logos of the retail game, US release, in DSi
mode). Labels: FACT = measured, read from a log, or read from the source or binary in this work (a statement of the owner is
marked "owner's statement"); INFERENCE = derived; UNVERIFIED = not measured. Game data, ROMs and console dumps are not in this
repository; the numbers below come from them.

## 1. What was done

- FACT: the owner started the rebuilt game (EQ-5r, with the texture-capable recorder) on the console in DSi mode, reached the
  scene and, while the capture board was already recording the top screen, held L+R+SELECT+START (owner's statement for the order of events).
  The capture program kept the 240 grabs before the first page appeared (a ring buffer) and every grab after it.
- FACT: all 143 pages passed their CRC (568 distinct grabs); the payload is 30947 entries, 16 textures, swap number 6048 (the scene
  had run for a long time), start vertex colour 0x7E80.
- FACT: the payload was converted to a v2 capture file and rendered with the project's ARM11 program in the Azahar host.
  The picture was compared with the screen as it was shown just before the pages (the 240 grabs before the header).

## 2. The first comparison was wrong, because of two settings, not because of the renderer

- FACT: with the default settings the ARM11 program showed its built-in fallback picture (a small blob in the middle; 5268
  non-black pixels of 49152). Against the console's screen: mean absolute difference 74.2 (0..255), 34.0 % of the pixels within 16.
- FACT (host interpreter, same file): without options the interpreter stops at the 5th command with ERR_STACK (stack_errors=1): the
  default is stricter than the DS and treats the frame's first command sequence, a POP with count 0 on an empty position stack, as an error and
  rejects the whole frame. With the options `cull` and `ds_stack` (SD file `twlhd_opts.txt`, line `gx = cull ds_stack`) it runs the whole frame:
  21290 commands, 9023 vertices, 3710 triangles, 790 polygons culled, no stack error.
- FACT: the ARM11 build with a clip vertex capacity of 8192 cannot take the 9023 vertices of the frame; the build with 16384 can.
- FACT (render with the 16384 build and the options): 34,414 non-black pixels (the console's screen: 34,323); mean absolute difference to the
  console's screen 12.3, 78.9 % of the pixels within 16 (the same value for every grab of the static scene before the pages; grabs during a scene
  change differ, up to a mean of 91 in one grab).
- FACT (the project's comparison tool `tools/eq4_hw_compare.py`, one grab, presentation row correction not applied): verdict PASS; mean absolute
  difference R/G/B 5.3 / 11.5 / 15.9 on the DS grid; 79.9 % of the pixels within tolerance (flat areas 95.7 %, edge areas 68.9 %);
  the basis line of the tool: one console, one capture.
- INFERENCE: the settings were the whole cause of the first mismatch; the renderer code was not changed.
- UNVERIFIED: why blue differs more than red (15.9 against 5.3); texture colour conversion and the capture's filter are candidates.
- UNVERIFIED: the frame the recorder logged and the last picture shown differ by at most one frame (the game is stopped at the swap before
  the first page is drawn); the scene was static, so no difference was measured.

## 3. Tools added in this change

- FACT: `tools/screen_channel/` (page codec, grab decoder, payload to v2 converter, README) and `make test-screen-channel`: 10 tests with
  synthetic data only. FACT (mutants, each run by hand against the tests): changing the level table, reversing the bit order of a cell, not checking the CRC,
  or dropping the capture offset makes the tests fail (4 of 4); two of them survived the first version of the tests, which therefore got
  the recorder's levels and the board's offset pinned as constants.
- FACT: the decoder's sample offset of (-1, -1) capture pixels decoded 45 of 45 grabs of the real recording; offset (0, 0) decoded 29 of 45.
  The test's model of the board is a bilinear 1.25x resampling shifted by that offset; it is an approximation (UNVERIFIED against other boards).

## 4. Not done

- Other scenes (field, battle) were not taken from a console; the carried-over position matrix and the SHININESS table are not recorded (EQ-5r).
- The cause of the colour bias, and the polygon-level comparison against the emulator's 3D layer, are open.
