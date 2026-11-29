# EQ-5v: console procedure for the EQ-5t renderer and a second scene (for approval)

Labels: FACT = measured; INFERENCE; UNVERIFIED. Nothing here is run before approval. No NAND, system or boot-chain
access in part A. Part B uses the same console state as EQ-5q/EQ-5r (modified ROM through the custom firmware; the
owner-side precondition is UNVERIFIED by this work).

## Part A: renderer with the opaque/translucent order (3DS side)
Goal: see whether the console render of the same frames matches the host render of EQ-5t.
Risk (SOURCE-READ): the 3dsx reads `/twlhd_frame.bin` and `/twlhd_opts.txt` from the SD card and draws; it writes
nothing. INFERENCE: worst case is a hang of the homebrew; a power cycle recovers it.
Steps:
1. The assistant builds the arm11 3dsx from main (330cbe4 or later) and tells the owner its sha256.
2. The owner copies, without deleting or overwriting anything that is not a twlhd test file: `/twlhd_frame.bin` (ref3 v2
   frame, 450640 B), `/twlhd_opts.txt` (`gx = cull ds_stack`). The existing files are first copied back to the host for
   restore.
3. The owner starts the 3dsx, presses the button that loads the frame; the assistant captures the top screen (NTR-HR)
   and repeats with the sceneA frame (269696 B).
4. The assistant restores the original `/twlhd_frame.bin`, deletes `/twlhd_opts.txt` (own file) and checks the listing.
Pass: `eq4_hw_compare.py` vs the host render of the same frame is no worse than the EQ-5f/EQ-5j figures (7.5/5.1/6.5
mean abs difference); no black screen. Stop: no output after 60 s, black screen, reset: power off, report, change nothing.

## Part B: a second scene from the DSi (battle or other)
Same as EQ-5p section 2 with the rec3 ROM (sha256 prefix 04257fa4183fc436, DSi mode): 1) the owner copies the save to the
rec3 name (original untouched); 2) starts the ROM and plays to the scene; 3) holds L+R+SELECT+START until the cells
appear; 4) the assistant records 40 s with the capture board and decodes it; 5) the owner powers off.
RISK (INFERENCE): the save copy can be corrupted if the console resets while saving. Stop criteria as in EQ-5p.
Pass: all pages pass CRC; the frame decodes, renders in the host, and `eq4_hw_compare.py --scene` is run on it.
The game ROM and save never leave the host or the SD card.

## Open
- The console grab of part A shows the 3DS render, the grab of part B the DS screen; they are separate measurements.
