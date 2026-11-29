# EQ-5r: what the frame needs besides its commands (start state, textures) and a first end-to-end check

Status: emulator measurements (two emulators) and one frame from a console (EQ-5q). The version of the recorder that adds
textures has NOT run on a console. Labels: FACT = measured, read from a log, or read from the source or binary in this
work (a statement of the owner is marked "owner's statement"); INFERENCE = derived; UNVERIFIED = not measured. Game
data, ROMs, BIOS, firmware and NAND dumps stay on the host; none of them is in this repository.

## 1. Does a frame depend on state it does not set itself?

Method: follow the recorded commands of a frame in order and note, at the first BEGIN_VTXS, which of the four matrices
(projection, position, vector, texture) the frame has loaded or reset itself, which material/light/texture
commands it has issued, and whether a matrix operation (push, pop, store, restore, multiply, scale, translate) works on a
matrix the frame has not set.

- FACT (the frame taken from the console, 30947 entries): all four matrices, polygon attribute, texture parameter, palette
  base, light vector, light colour, diffuse/ambient and specular/emission are set before the first BEGIN_VTXS; no matrix operation depends on earlier
  state (the first POP has count 0); no vertex comes before the first COLOR command. Not set in the frame: the SHININESS table.
- FACT (360 frames from the emulator dumper's files, field and battle scenes of the same game; the dumper's 154-entry start state removed): every
  frame sets all four matrices and the material/light state before its first BEGIN_VTXS. Two exceptions: 120 frames
  push the position matrix before they have set it (a carried-over matrix), and 120 frames send vertices before their
  first COLOR command (a carried-over vertex colour). The files were grouped by their scene; which group is which was not recorded.
- INFERENCE: the frame from the console needs neither a start state of the matrices nor a start vertex colour. The 240 emulator frames without the push case
  need no matrix start state; the start vertex colour (one word) is needed for the 120 emulator frames that send vertices before their first COLOR command.
  UNVERIFIED: whether the carried-over position matrix changes the output in the 120 push-case frames.
- UNVERIFIED: the carried-over position matrix of the push case (16 words, not recorded), whether any material uses the SHININESS table,
  and scenes other than the ones above.

## 2. What the recorder now records

- FACT (source): per frame, in addition to the commands and render state: the vertex colour current when the frame began (the last
  COLOR command value before it), and the textures that a vertex of the frame used, read after the game is stopped.
  The output layout (called TWG2): 5 header words (magic, swap number, entry count, start colour, number of words of the texture section), 78
  render-state words, the (command, value) entries, then the texture section: a record count and, for each texture, its parameter, palette base, byte sizes
  of texels, palette and index data, and those bytes (each part padded to a word).
- FACT (source): the texture bytes come from the VRAM banks that the game's own bank state (`gGXState.tex`, `texPltt`) says hold
  the texture and palette slots; they are put in LCDC mode first (their contents stay). Compressed textures take their index data from the
  slot after the texel slot. The log buffer allocation grew from 512 KB to 768 KB (256 KB for textures) from the same arena.
- INFERENCE: the texture bytes of the frame fit in 256 KB (262,144 bytes). FACT (dumper logs): 57,280 to 82,432 bytes of texels in the DeSmuME dumps of the field
  and battle scenes; 199,584 bytes of texels and 1,440 bytes of palette (201,024 bytes) in the first 3D scene. The 16 textures of the first 3D scene take 201,024
  bytes of texel, palette and index data, 201,348 bytes (50,337 words) with the record count and the 16 record headers.

## 3. Checks

- FACT (emulator 1, DSi mode, no NAND, the first 3D scene): the screen output is 143 pages of 3160 data bytes each, carrying a 449,256-byte payload (5 + 78 header and render-state words,
  30947 x 2 entry words, 50,337 texture words); all passed their CRC; the decoded payload
  equals the emulated RAM (header, render state, 30947 entries, 50337 texture words) word for word.
- FACT (cross-emulator): the 16 texture records (parameter, palette base, texel, palette, index bytes) read by the recorder in emulator 1 are byte-identical to the
  16 records that the DeSmuME dumper wrote for the same scene (16 of 16, same keys).
- FACT (DeSmuME in DS mode with a buffer injected by its harness; only the first 4096 entries fitted): the one texture the log held was byte-identical to the dumper's record.
- FACT (conversion): a small host program turned the decoded payload into a v2 capture file (30948 commands: the start colour and the frame; 16
  textures; 78 render-state words) with the project's own writer. Against the emulator dumper's frame of the same scene (its start state removed): 30775 of
  30947 commands are identical (99.4 %); the other 172 have the same command and a different value (measured: no entry has a different command) and 78 of 78 render-state words are equal.
- FACT (render): both v2 files were rendered with the project's ARM11 program in the Azahar host; the two images are identical
  (0 of 192000 pixels differ; 8164 colours).
- INFERENCE: for this scene the frame without the dumper's start state renders like the frame with it. UNVERIFIED: other scenes, other animation phases.

## 4. Not done

- FACT (source, log): the new recorder has not run on a console. INFERENCE: the whole frame with textures is about 143 pages; at 4 frames a page (FACT, source) that is 572 frames, about 9.5 s at 60 frames a second.
- FACT (source): the carried-over position matrix, the SHININESS table and the clear colour image / rear plane are not recorded.
- FACT: the v2 conversion program is a host tool in local staging, not in this repository yet.
