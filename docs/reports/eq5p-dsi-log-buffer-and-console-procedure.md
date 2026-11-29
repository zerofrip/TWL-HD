# EQ-5p: log buffer in DSi extended memory, NDMA display lists, and the console procedure (for approval)

Status: design and emulator checks. Nothing here has run on a console. Labels: FACT = measured, read from a log, or
read from the source or binary in this work; INFERENCE = derived; UNVERIFIED = not measured.

## 1. What changed in the rebuilt game's recorder (EQ-5n, EQ-5o)

1. FACT (source): on a DSi the game sends display lists with the NDMA twins of the DS DMA functions
   (`NNS_G3dGeSendDL` picks `MI_SendNDmaGXCommandAsync(Fast)` when running on a DSi and GX's channel is above 3). The recorder
   hooked only the DS DMA functions, so on a DSi it would have missed every display list. Both NDMA functions now
   feed the recorder the same way (a call at the start, after the empty-list check). The decompilation rebuild
   compiles with the change.
   UNVERIFIED: that the NDMA path is the one taken on the console, and that the recorded words are what the FIFO
   receives (the emulator is DS mode only and cannot run this path).
2. FACT (source): on a DSi the SDK has an extended main memory arena (`OS_ARENA_MAINEX`, 0x0D000000 to 0x0E000000 on a DSi
   per the SDK header comment). At the first recorded command, when `OS_IsRunOnTwl()` is true and the arena
   has at least 512 KB + 64 KB free, the recorder allocates 2 x 32768 entries x 8 bytes = 512 KB from it and
   records into it instead of the 2 x 2000 entry static buffer. A whole frame of the boot and field scenes is
   30947 to 30948 entries (EQ-5n; FACT, DeSmuME dumper). INFERENCE (30948 <= 32768): one buffer holds a frame; the second holds the next.
   UNVERIFIED: the real size and state of that arena on the console, whether the game or the SDK already use it, and
   whether the memory is accessible (protection regions) at the time of the first command.
3. FACT (emulator): the recorder's use of such a buffer was checked in DS-mode DeSmuME by pointing it, from the
   emulator harness, at 2 x 4096 entries of free-looking RAM (an address chosen by trial, not from the game's
   arena table): after the switch 40 swaps matched the dumper window by window, the screen pages of a 4096-entry log
   (11 pages) all passed their CRC and the decoded payload equals the RAM log byte for byte. The one mismatch is
   the swap during which the harness switched the buffer (FACT); INFERENCE: it is expected, because that frame was partly written to the old buffer.
   The allocation call itself was not run in the emulator.

## 2. Console procedure proposed for approval (nothing is run before approval)

Goal: see whether a recorded frame can be taken from a console in DSi mode through the screen.

Facts about the risk, read from the source:
- The recorder and the output routine touch only RAM, VRAM and display/power registers (`g3x.c`); they call no file
  system function and write nothing to the SD card or the NAND.
- INFERENCE (not checked in this work): the game writes its save data as it always does, into the copy of the save
  made in step 1 for the modified ROM, not into the original. RISK: that copy can be corrupted if the console is
  powered off or resets while the game is saving (a hang of the recorder or a reset is such a case).
- INFERENCE: the possible harm is a hang or reset of the game (for example a data abort on the extended memory); a
  power cycle recovers it. Brick risk is not expected from this code, but this has not been exercised. UNVERIFIED and not assessed here: the
  risk of booting a modified ROM through the custom firmware comes from that firmware, not from this code.

Steps (owner on the console, assistant on the host):
1. Back up the game's save file from the SD card to the host (owner places it; the assistant checks its size and hash).
   The modified ROM gets its own copy of the save so that the original is untouched.
2. The assistant builds the modified ROM from the local branch and tells the owner its size and hash. The ROM and
   save files stay on the host and the SD card; they are never committed or sent anywhere.
3. The owner copies the ROM to the SD card under a new name (nothing existing is overwritten or deleted) and starts it
   in DSi mode with the custom firmware that has the TWL signature check disabled (UNVERIFIED: an owner-side precondition
   that nothing in this work has checked).
4. The owner plays to a 3D scene (the first scene after the logo is enough), then holds L+R+SELECT+START until the
   screen shows coloured cells (UNVERIFIED: the key chord has never been exercised).
5. The assistant captures the top screen with the capture board for 40 s and decodes it on the host.
6. The owner powers the console off. Nothing else is changed on the console.

Pass criteria: all pages pass their CRC; the header magic, entry count and render-state words are plausible; every
command in the entries is a valid geometry command id; the entry count is 30000 or more (the buffer in the extended memory is in use).
Stop criteria: no output after 60 s, a black screen or a reset: power off, report what was seen, change nothing.
INFERENCE (no hardware dumper exists): the decoded frame can be checked for structure only, not entry by entry; the
emulator can be used to compare the same scene's command counts afterwards.

## 3. Open points

- FACT (source): the matrix and light state at the start of a frame, and textures, are not recorded.
- FACT (source only, not exercised on a console): if the extended arena is not usable, the recorder keeps the static
  2 x 2000 entry buffer, which holds 2000 entries of a frame.
