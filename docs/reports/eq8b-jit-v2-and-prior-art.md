# EQ-8b: a register-allocated ARM-to-ARM JIT on a New 3DS, and what other 3DS ports do

Labels: FACT = measured on the owner's New 3DS; INFERENCE; UNVERIFIED. Follows EQ-8a. Code and raw results are on the host
(jit-3ds/, results in jit-3ds/results), not in this repository.

## Result (FACT)
v2: guest r0-r9 live in host r0-r9 (data-processing and MUL words are copied unchanged), guest memory access goes through a region
check (top byte == 0x02, DS main RAM mirror) and a 4 MB mask, a cycle budget is subtracted at the block head
(`subs r11, r11, #19; bmi exit`) and the function returns when it is used up. 14 guest instructions -> 39 host instructions
including prologue and exit (1.86 per guest instruction in the loop). After 1000 iterations the registers equal the C
reference (MATCH). Speed, one core, per-call cycle budget 1536 / 12288 / 100000 guest cycles:
| budget per call | guest cycles/s | guest instructions/s | calls/s |
|---|---|---|---|
| 1536 (one DS scanline of ARM9 cycles) | 377.0 M | 277.8 M | 248,038 |
| 12288 | 407.6 M | 300.4 M | 33,211 |
| 100000 | 411.8 M | 303.4 M | 4,118 |
v1 (EQ-8a, all guest registers in memory): 124.9 M guest instructions/s. Interpreter (NooDS, EQ-7): about 0.15 x real time.
Needed by the DS: about 67 M ARM9 plus 33 M ARM7 guest cycles/s (100 M on one core, 67 M and 33 M on two).
Two attempts at this test crashed first (Luma crash dumps 00000001/00000002): the heap-section XN edit gave a permission fault on
execution; a long-running svcBackdoor callback with interrupts enabled crashed in kernel mode. The final version masks
interrupts and cleans only the edited page-table lines; the data cache is flushed from user mode.

## Reading (INFERENCE)
About 3.8 x the DS need on one core for this loop, so the margin is large enough that overheads can be absorbed. This is an
upper bound: one hot block with linked back-edge, flags assumed dead across memory accesses, no MMIO dispatch, no ITCM/DTCM,
no Thumb, no interrupts/DMA/timer events, no 2D, no audio, no self-modifying-code handling. A real core typically loses a factor
of two to three to these, which leaves the DS in reach on two cores (ARM9 and ARM7 separately) and not comfortably on one.

## Prior art in the owner's tree (FACT, files read)
- 3DeSmume (`~/3ds/3DeSmume`): DeSmuME on 3DS, "fully interpreted ... performance is not so great", no sound, no touch.
  Consistent with the interpreter result above.
- DaedalusX64-3DS: an N64 emulator with a dynamic recompiler on the 3DS. `Source/SysCTR/Utility/MemoryCTR.c` (taken from PicoDrive's
  libretro 3DS port): `svcBackdoor` rewrites the process's SVC access-control words so that all SVCs are allowed, then
  `svcControlProcessMemory(duplicated process handle, buffer, 0, size, MEMOP_PROT, permission)` makes buffers RWX. That is the
  established route to executable memory on 3DS CFW; this experiment used a different one (page-table AP bits) and did not test
  this one (UNVERIFIED whether the plain SVC route works on this console; the earlier refusals used the pseudo handle).
- mGBA 3DS (`src/platform/3ds`): interpreter only; `ctr-gpu.c` shows GPU scaling of an emulated screen (MPL 2.0).

## Open
Whether a duplicated process handle makes `svcControlProcessMemory` accept RWX on this console (simpler than page-table edits);
everything in the "Not included" list above; both screens plus 2D composition on the PICA.
