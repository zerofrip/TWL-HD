# EQ-5o: moving a recorded GX frame off a DSi-mode console through the screen

Status: measurements on one console and one capture board, plus an emulator check of the output routine. The
output routine has NOT been run on a console. Labels: FACT = measured, read from a log, or read from the source or binary in this work,
INFERENCE = derived from facts, UNVERIFIED = not measured.

## 1. Why a screen channel

- FACT (read from the source): the rebuilt retail game (decompilation rebuild, recorder added; see EQ-5n) writes
  its GX command log to RAM only.
- UNVERIFIED (owner's statement for DS mode, not tested in DSi mode in this work): the console's own FTP, input
  redirection and NTR-HR do not work while a game runs; if so, the log has to leave the console some other way.
- FACT: the ARM7 side of the DSi file system is in the game's `arm7i` image (FAT code, `sdmc:` and `nand:` path
  strings) and has a 33-entry table of request handlers (the 27th handler's index matches the ARM9 library's
  `UNMOUNT_ALL` command number 26). The command numbers and argument layouts of open/write were NOT recovered.
- INFERENCE: a wrong request could address `nand:`, so a file-system route needs more analysis and an approved
  procedure before it is tried. The screen route has no such risk.

## 2. Calibration (DS mode, passive capture board, top screen)

Method: a small homebrew ROM draws grids of cells whose R, G and B levels come from a fixed pseudo-random generator;
a capture of the top screen is decoded with the same generator and compared cell by cell. Capture: the board's
viewer under a virtual X server, root-window grabs, top-left 400x240 crop; DS pixel (x, y) appears at
(40 + 1.25x, 1.25y) (see EQ-4c).

- FACT (slow pages, 18 pages held about 1.5 s, 100 grabs): cells of 4, 6 and 8 px with 2, 4 and 8 levels per
  channel: 0 wrong cells in every page (2816 / 1218 / 704 cells per page).
- FACT (fast pages, 108 pages, 11464 grabs in 30 s, about 380 grabs/s, every page seen in 50 to 183 grabs with a valid header; for decoding, exact duplicate images were skipped and at most 6 distinct
  images per page, first in time order, were decoded, which gave 48 decoded grabs per hold value of a table row (the
  rows list three hold values each); the wrong-cell percentages are means over those 48 grabs of each hold value):

| cell | levels per channel | hold (frames) | wrong cells |
|---|---|---|---|
| 4 px | 8 | 12, 6, 4 | 0 % (48 of 48 decoded grabs exact at each hold value) |
| 3 px | 8 | 12, 6, 4 | about 34 % |
| 4 px | 16 | 12, 6, 4 | about 19 % |

- INFERENCE: 4 px cells with 8 levels (9 bits per cell, 64 x 44 cells, about 3.1 KB per page) are usable and the
  switching speed (down to 4 frames per page) is not the limit. The 3 px and 16-level failures are not
  explained: the 1.25x resampling and the decoder's sample position are both candidates (UNVERIFIED).
- UNVERIFIED: holds below 4 frames, cells of 2 px, and other boards or captures of a DSi-mode screen.

## 3. Output routine in the rebuilt game

- FACT (read from the source, run in the emulator): at a swap, when a flag in the log structure is set (by an
  emulator harness), the routine stops the game (interrupts off) and shows the closed frame's log as pages of 3168 bytes: 2 bytes page, 2 bytes page count,
  3160 data bytes, CRC32. Payload: 3 header words, the 78 render-state words, the (command, value) entries.
  Each page is 64 x 44 cells of 4 x 4 px, 9 bits per cell, under a header row of 16 cells of 16 x 16 px (cell 0
  white, cells 1 to 8 the 8 bits of the page number as white or black, cells 9 to 14 grey, cell 15 black), double buffered in VRAM A/B, 4 frames per page, main screen.
- The code is also written to start when L+R+SELECT+START are held at a swap. UNVERIFIED: never exercised, neither in
  the emulator nor on a console.
- FACT (emulator, DS mode, field scene of the retail game): the payload of a 2000-entry window is 81 + 2 x 2000 =
  4081 words = 16324 bytes, padded to 6 x 3160 = 18960 bytes; its six pages were decoded from screen shots of the emulator; all six CRCs were correct and the decoded payload
  equals the log read from emulated RAM byte for byte (header, render state, 2000 entries).
- UNVERIFIED: running it on a console; the screen scaling of the real game on the capture board (only a homebrew
  pattern was measured); DSi-mode memory for a log longer than the current 2 x 2000 entries (a whole frame is
  about 30000 entries: 81 + 2 x 30000 words, about 240 KB, about 76 pages of 3160 data bytes); whether the key chord is read correctly
  by the game state at the swap.
- INFERENCE: at 4 frames per page a whole frame (81 + 2 x 30000 words, about 240 KB) needs about 76 pages, about 5 s of screen time, if the log
  fits in memory. If it does not fit, windows of one frame are not consistent across frames of a live game.

## 4. Not done / next

1. Place a longer log buffer in DSi-mode memory (needs a console test; a procedure document and approval first).
2. Run the output routine on the console in DSi mode and decode the capture.
3. Matrix and light state at the frame start, and texture data, are not in the log yet.
