# Design sketch: a JIT-based DS emulator for the New 3DS with PICA200 3D

Status: proposal (EQ-8). Labels: FACT = measured in this project (reports cited); INFERENCE; UNVERIFIED.
The owner's goal: DS games upscaled on the PICA200 without patching the games. Routes that need game patches (recorder in the game)
or the TWL_FIRM side (no GX stream reaches TwlBg, EQ-7a) cannot do that for arbitrary games; the emulator route can.

## Why this is plausible now (FACT)
- Interpreter on the console: 0.15 x real time (NooDS core, EQ-7). A published 3DS port (DeSmuME based) is interpreter only and slow.
- Executable memory works without kernel code: duplicated process handle + `svcControlProcessMemory(RWX)` (EQ-8c).
- A small ARM-to-ARM JIT with guest registers in host registers, a region check and a cycle budget reaches about 377-412 M
  guest cycles/s on one core (EQ-8b) against about 100 M needed; real overheads are not included yet.
- The GX stream to PICA renderer and the comparison tools exist and were validated against a DS and a 3DS console (EQ-5t to EQ-6k).

## Base and licence
Start from the NooDS core (GPLv3), which already builds for the 3DS in a private copy (type fixes for 32-bit `std::min/max`). The
resulting application is GPLv3 and lives in its own repository; TWL-HD (Apache-2.0) code can be included one way (Apache into GPL).
mGBA (MPL 2.0) is a reference for the PICA screen path only; copy nothing from it without keeping the MPL files separate.

## Components
1. CPU: ARM9 (ARMv5TE: ARM and Thumb, CP15, ITCM/DTCM) and ARM7 (ARMv4T). Dynamic recompiler producing host ARM code in an RWX
   buffer; basic blocks; guest r0-r10 mapped to host registers where possible, spill otherwise; flags in the host CPSR; the
   interpreter stays as the fallback for rare instructions and for MMIO-heavy code. Block cache keyed by physical address; blocks
   linked by direct branches; invalidation when guest memory is written (DMA, CPU stores into code pages).
2. Scheduling: reuse NooDS's event scheduler. The budget of one JIT call is the cycles up to the next event (scanline events are
   about 1.5 K ARM9 cycles apart); ARM9 and ARM7 run in quanta (start: 1 scanline) instead of NooDS's lock step; later one thread
   per CPU (New 3DS has two usable app cores). Accuracy cost of the quantum is to be measured on games.
3. Memory: main RAM, WRAM, VRAM, palettes, OAM through a region table with inline fast paths (as in EQ-8b); MMIO and everything
   else through a slow-path call into the NooDS memory system. ROM from the SD card, not held in RAM.
4. 2D: NooDS software 2D engines per scanline into 256x192 buffers. The 3D layer (BG0 of engine A) is left as transparent holes
   wherever it wins the layer priority; the PICA draws the 3D render first and the 2D overlay (alpha test) on top. Blend and
   brightness effects on the 3D layer are approximated first.
5. 3D: take the polygons after NooDS's geometry engine (transformed, lit vertices, texture parameters, polygon attributes) at
   SWAP_BUFFERS and give them to the existing PICA renderer (opaque first, translucent after, EQ-5t); textures decoded from VRAM with
   the existing decoders. This bypasses the project's GX interpreter, whose results were validated against hardware (6 scenes) and
   can serve as a cross-check of NooDS's geometry output.
6. Output: top and bottom screens as PICA textures with a selectable filter (reference: mGBA's `ctr-gpu.c`); audio through ndsp;
   touch and buttons; saves on the SD card.

## Test strategy
- Correctness of the JIT: run the same program in the interpreter and the JIT and compare register and memory hashes at every
  scheduler event (differential testing). The Azahar host harness of this project can run the 3dsx on a PC (it implements
  `svcControlProcessMemory`; UNVERIFIED for RWX with a duplicated handle there), so most JIT work needs no console. Speed is only
  measured on the console.
- Frame accuracy: the DS-console captures and the 3DS-console renders of EQ-5t to EQ-6k remain the references for 3D.

## Milestones (each with an exit criterion)
- M0: NooDS interpreter on the console with the two screens drawn through the PICA; libnds homebrew runs. (Exit: 30 fps on a 2D demo.)
- M1: ARM9 JIT, ARM-state data-processing, load/store, branches; differential test passes on homebrew. (Exit: busy-loop ROM at or above real time.)
- M2: Thumb, ARM7 JIT, CP15, ITCM/DTCM, MMIO slow path; a commercial game boots to its title screen. (Exit: state hashes equal to the interpreter for 10 minutes of play.)
- M3: PICA 3D path from NooDS's polygons; one game scene matches the DS capture at the EQ-5z/EQ-6k level.
- M4: threading and optimisation until the reference games run at full speed; audio; saves.
- M5: compatibility and cleanup.

## Risks
Speed of a complete core (the EQ-8b numbers are an upper bound for one hot loop); the quantum scheduling accuracy; Thumb and
self-modifying code; 3D layer blending; the reliance on Luma3DS plus the Homebrew Launcher; instruction-cache staleness under long
use (UNVERIFIED, EQ-8c); effort (months). Failure of M1 or M2's speed target would end the route without loss to the rest of the project.
