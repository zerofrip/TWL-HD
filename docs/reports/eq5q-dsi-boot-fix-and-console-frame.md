# EQ-5q: DSi-mode boot of the rebuilt game, and one recorded frame taken from a console

Status: one console, one capture board, one scene (the first 3D scene after the logos of the retail game, US release).
Labels: FACT = measured, read from a log, or read from the source or binary in this work (a statement of the owner is always marked "owner's statement" and is not measured here); INFERENCE = derived;
UNVERIFIED = not measured. The rebuilt game and every file taken from it stay on the host and the owner's SD card;
nothing of them is in this repository.

## 1. The white screen on the console (first attempt)

- FACT (owner's report): the first modified ROM (EQ-5p) showed white on both screens after start in DSi mode.
- FACT (emulator, melonDS in DSi mode with the DS and DSi BIOS dumps and a firmware dump, no NAND, direct boot): the same
  ROM stopped in the startup code: the ARM9 took a prefetch abort at an address that is the text "xlib".
  The retail ROM, run the same way, boots (frame by frame the same screens: white, light grey, black, logo scenes).
- FACT (emulator, same set-up): a rebuild of the decompilation without any recorder code, built with the project's
  non-matching option, stops the same way; so the recorder was not the cause.
- FACT (trace with a write watch on the DTCM, in a copy of the emulator's CP15 file): the startup routine that appends
  each autoload block's static-initializer list to a table in the DTCM (a loop at the start of the program) copied
  words from address 0x02767480, which is the `sinit_start` of the LTD autoload in the ROM configuration, and the words there
  were text. FACT (link map): in the rebuilt program the LTD's list is at 0x02767500 (`LTD_AUTOLOAD_0_CTOR_START`), 0x80 bytes
  higher, because the code before it in the LTD is larger in that build.
- FACT (source of the build): `dsd rom config --elf` takes `code_size` from the link but leaves `sinit_start` as in the extracted
  ROM (the generated `ltd_autoload_0.yaml` has the new code size and the old `sinit_start`).
- INFERENCE: on a DS (and in a DS-mode emulator) the table is read from a different place and the stale pointer does
  no harm, which is why every earlier check (DeSmuME, DS mode) passed.
- Fix (FACT): in a local branch of a separate decompilation checkout on the host; the fix is not in this repository. A small post-processing step after `dsd rom config` writes
  the linker's `LTD_AUTOLOAD_0_CTOR_START` into `ltd_autoload_0.yaml`. INFERENCE (not checked): a matching build gives the original value, so the step would change nothing there.
- FACT (emulator): with the fix the modified ROM shows the same screens as the retail ROM at every checkpoint to frame 1500.

## 2. The recorder in DSi mode

- FACT (emulator, DSi mode): this game leaves the extended main memory arena empty and gives its main arena about 3.4 MB
  of free space (arena table read from emulated RAM at frame 1000). The recorder therefore takes its 512 KB log
  buffer (2 x 32768 entries) from the extended arena when that has room, and otherwise from the main arena if 1 MB stays free.
  In the emulator it got 0x02C35B00 from the main arena.
- FACT (source): the recorder also records display lists sent through the DSi's NDMA functions (the DSi path of the
  engine's `NNS_G3dGeSendDL`); before this work only the DS DMA functions fed it.
- FACT (emulator): with L+R+SELECT+START held the output routine started; a whole frame of 30947 entries is 79 pages;
  all pages passed their CRC and the decoded payload equals the log read from emulated RAM byte for byte.
- FACT (emulator): the screen showed wrong levels until the master brightness register of the main engine was set to 0 in the
  output routine; that was fixed. (The emulator's frame buffer is 8 bits per channel, BGR byte order; the test driver had first
  read it as 6 bits per channel, which made the levels look wrong. That was a driver error, not a game error.)

## 3. The console

- FACT: the ROM with the fix, 294,568,960 bytes (the used part of the build), was started by the owner in DSi mode (custom firmware with the TWL
  signature check disabled; owner's statement). The owner reached the first 3D scene after the logos and held L+R+SELECT+START.
- FACT (capture board, top screen, 40 s, about 29 grabs/s of 400x240): 316 distinct grabs passed their CRC; all 79 pages
  of the frame were decoded (DS pixel (x, y) at (40 + 1.25x, 1.25y) in the crop, cells of 4 x 4 DS pixels, 3 bits per channel).
- FACT (decoded payload): magic `TWLG`, swap number 202, 30947 entries, no invalid geometry command id, one swap command (the last entry), render
  state words: 3 non-zero (DISP3DCNT 0x0019, clear colour 0x3F000000, clear depth 0x7FFF).
- FACT: compared with the emulator's frame of the same scene, 61726 of 61894 words are identical (99.73%); the 168 differing words are
  all odd word indices (values of entries). INFERENCE: the scene was captured at a different animation time. UNVERIFIED: that
  explanation; a decoder error is excluded for those words only as far as the CRCs are correct.
- UNVERIFIED: other scenes (field, battle) on the console; more than one console; the behaviour when the arena has less room.

## 4. Not done

- The matrix and light state at the start of a frame and the textures are not in the log, so the frame cannot be rendered on its own yet.
- The first capture of this session was all black because the capture program had not started (its log directory did not exist); that was a host error.
