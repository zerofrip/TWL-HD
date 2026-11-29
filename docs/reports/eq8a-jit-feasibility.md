# EQ-8a: can a New 3DS homebrew run generated ARM code, and how fast is a minimal ARM-to-ARM JIT?

Labels: FACT = measured on the owner's New 3DS (Luma3DS, Homebrew Launcher); INFERENCE; UNVERIFIED. One console. The experiment
code is in the host directory jit-3ds (not in this repository: it edits the page table of its own process through
svcBackdoor and is meant for this research only).

## Executable memory (FACT)
- `svcControlMemory(ALLOC, RWX)` -> 0xE0E01BF5; `svcControlProcessMemory(PROT, RX or RWX)` -> 0xD9001BF7: refused. Luma's
  ControlMemory special case applies to process id 1 only (source read).
- `svcBackdoor` works (its return value is meaningless: Luma's Backdoor.s returns the saved stack pointer).
- Clearing the XN bit of the heap's 1 MB section entry (0x22076C16 -> 0x22076C06, TTBR0 0x2E14A012, TTBCR.N = 2) was applied, but
  executing there raised a prefetch abort (IFSR 0xD, permission fault); cause not found.
- What works: the executable's own code segment is mapped with 64 KB large pages (L1 entry 0x2E154001, L2 entry 0x27BE6C25,
  executable, read-only). Setting AP = 3, APX = 0 on that group (0x...25 -> 0x...35) through svcBackdoor, then cleaning the D cache
  and invalidating TLB, I cache and branch cache, lets the program write and run code in a 16 KB array placed in `.text`
  (a stub returned 42).

## Minimal JIT (FACT)
Template translator: guest registers in a context struct, flags in the host CPSR, memory through mask and base. A 14-instruction
guest loop (ALU, MUL, LDR/STR with register offset, backward conditional branch) became 52 host instructions (3.71 per guest
instruction; code read back and checked). After 1000 iterations the registers equal those of the same loop in C (MATCH).
Speed: 124.9 M guest instructions/s (8.92 M iterations/s); the same loop in C: 47.2 M iterations/s (JIT / native 0.19).
For comparison the NooDS interpreter (EQ-7, interpreter, ARM7 HLE) ran the busy-loop ROM at 0.15 x real time on the same console.

## Reading (INFERENCE)
The DS needs about 67 M ARM9 cycles/s plus 33 M ARM7 cycles/s (about 55-65 M instructions/s at CPI 1.5-2). The minimal JIT
is about twice that on one core, and about 12-25 x the interpreter on this loop. Not included: address range checks and MMIO
dispatch, cycle counting, interrupts and DMA, Thumb, the remaining instruction forms, 2D drawing, audio. Register allocation
(registers in host registers) is the main optimisation still open.

## Caveats (FACT / INFERENCE)
Needs Luma3DS (svcBackdoor) and the Homebrew Launcher; code is not portable to other CFWs. A guarded dry run precedes every
page-table write. Two Luma crash dumps from the experiments remain on the SD card.
