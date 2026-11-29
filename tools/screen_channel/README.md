# Screen data channel

A game that cannot write files (here: the rebuilt retail game in DSi mode) can still hand its GX command log to the host through
the screen: it stops, shows the log as pages of coloured cells on the top screen, and a passive capture board
(tools/cc3dsfs_capture) records the pages. This directory has the host side. The measurements are in
docs/reports/eq5o-screen-data-channel.md, eq5q-dsi-boot-fix-and-console-frame.md and eq5r-start-state-and-textures.md.

| File | What |
|---|---|
| `pages.py` | page format, picture of a page, decoder (direct and for the capture board's 400 x 240 crop), payload layout, builder and parser |
| `decode_grabs.py` | `decode_grabs.py <dir with g_*.png> <payload out>`: finds the pages in a directory of grabs, checks their CRCs, writes the payload |
| `payload_to_v2.c` | payload to a TWL-HD v2 capture file (build line in the file) |
| `test_pages.py` | the tests (`make test-screen-channel`); synthetic data only |

Limits (see the reports): the cell size (4 x 4 px, 3 bits a channel) was measured on one capture board; the decoder's sample offset
(-1, -1) was measured on the same board; the tests model the board with a bilinear 1.25x resampling shifted by that offset.
The recording itself (the game's side) is in a separate decompilation checkout, not in this repository.
