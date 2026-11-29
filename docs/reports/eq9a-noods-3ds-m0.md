# EQ-9a: NooDS on a New 3DS (milestone M0 of the DS emulator design)

Labels: FACT = measured on the owner's New 3DS (Luma3DS, Homebrew Launcher) or on the host; INFERENCE; UNVERIFIED. The port is in a separate
GPLv3 repository (the NooDS-3DS fork, branch 3ds-port, commits 379c544, 134e4bd, 5c8691c); nothing of it is in this repository.

## What was built (FACT)
- `Makefile.ctr` (devkitARM, citro2d) and `src/ui/ctr/main_3ds.cpp`: ROM list drawn with citro2d, the two DS screens as 256x256 RGBA8 PICA
  textures drawn at 1.25x (top: 320x240 centred, bottom: 320x240), D-pad, buttons and touch, a log at `sdmc:/noods/log.txt`.
  FreeBIOS (BSD-2) or HLE; no audio yet.
- Core changes for the 32-bit ARM build: explicit `uint32_t` in `std::min/max` calls (uint32_t is `unsigned long` on devkitARM) and
  explicit instantiation of `Memory::readFallback/writeFallback`.

## Results (FACT)
- `helloworld.nds` (libnds example): text readable, orientation correct after fixing the texture row order, buttons and touch work.
  The top screen stays white, as a DS screen does when nothing is drawn on it.
- The CRC32 of both screens at frames 1, 2, 5, 10, 30, 60, 120, 240 and 600 is identical on the console (ARM11) and on the PC (x86):
  18 of 18 values. The 32-bit port does not change the emulation for this ROM.
- Pitfall: `Core::runCore()` returns not only at the end of a frame but also whenever a CPU halts or wakes up. Calling it once per
  loop showed "56 fps" while only 1-3 real frames per second were produced (log: loops 40-60/s, new frames 1-3/s).
  The loop now calls it until the GPU has queued a frame.
- Super Mario 64 DS, interpreter only, real frames (log): 6.0-8.4 fps on the title screen, up to 20 fps in light moments, 3.8-5 fps
  in the heaviest ones. Per frame: core 105-130 ms at idle (up to 245 ms), texture upload about 4.4 ms, drawing and vsync wait
  5-13 ms. The picture does not change in most seconds (`picture changes 0`) while the core still needs 105 ms per frame.
- The same ROM on the PC (interpreter, FreeBIOS): 4.07 x real time (1800 frames in 7.39 s), about 36 times faster than the console.

## Reading (INFERENCE)
Real time needs 16.7 ms per frame: about 6x at idle and 7-15x in moving scenes against the interpreter. The core is about 95% of the
time; upload and drawing together stay below 20 ms. This is the baseline against which the ARM9/ARM7 JIT (milestone M1) is measured.
