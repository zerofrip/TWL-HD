# EQ-8c: executable memory on a New 3DS without svcBackdoor

Labels: FACT = measured on the owner's New 3DS (Luma3DS, Homebrew Launcher); INFERENCE. Follows EQ-8a and EQ-8b.

## What was done (FACT)
The earlier refusals (`0xD9001BF7`) came from passing the current-process pseudo handle (0xFFFF8001). With a duplicated handle
(`svcDuplicateHandle(&h, CUR_PROCESS_HANDLE)`), `svcControlProcessMemory(h, buf, 0 or buf, 0x10000, MEMOP_PROT, RWX)` returned
success on a 64 KB heap buffer (both argument forms). A stub in the buffer returned 42. Rewriting the first instruction
and flushing only the data cache (`svcFlushProcessDataCache`) made the new instruction run at once (T1: 43), also after calling
PROT again (T2: 44): no instruction-cache maintenance was needed in this test. With this route the two JIT benchmarks were
re-run without any svcBackdoor call: v1 124.9 M guest instructions/s (MATCH), v2 377.1 / 407.7 / 411.8 M guest cycles/s at
1536 / 12288 / 100000 cycles per call (MATCH); unchanged from EQ-8b.
`svcQueryMemory` does not report the execute bit on the 3DS (running code shows "read only"); do not test for it.

## Why svcBackdoor is dropped (FACT)
Four callback-based runs gave two crashes (Luma dumps 00000002 and 00000003: prefetch abort in supervisor mode with the program
counter inside the thread's kernel stack, i.e. a corrupted return address of the Backdoor stub) and two successes. Masking
interrupts and shortening the callback did not remove the crashes. INFERENCE: the callback route is unreliable here.

## Prior art (FACT, files read)
DaedalusX64-3DS (`MemoryCTR.c`, from PicoDrive's 3DS port) uses the same `svcDuplicateHandle` + `svcControlProcessMemory(... 7)` call
for its dynamic recompiler, after enabling all SVCs through svcBackdoor; on this console the SVC enabling was not needed.

## Not yet known (UNVERIFIED)
Whether the instruction cache can still hold stale lines when code is regenerated over an address that was executed many times
(T1/T2 rewrote one word right after executing it); a long-running JIT needs a stress test. Other firmware or CFW versions.
