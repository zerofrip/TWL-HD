# EQ-7a: TWL_FIRM (New 3DS) static analysis: what TwlBg is

Labels: FACT = measured from the dump here; INFERENCE; UNVERIFIED. The dump is the owner's own TWL_FIRM_N3DS, taken with
GodMode9 (NCCH `.firm` of title 00040138-20000102; Decrypt9WIP failed on this console, cause not found). It stays on the
host (hwtest-staging/twl_firm) and is not in the repository. Only structure facts are recorded here.

## The image (FACT)
`.firm` 1,728,512 B, magic FIRM, ARM11 entry 0x1FFAC01C, ARM9 entry 0x080570A4. Sections: 0 at +0x200, load 0x18000000, size
0x13BA00 (ARM11, an NCCH); 1 at +0x13BC00, load 0x1FF96000, 0x15000 (ARM11 kernel); 2 at +0x150C00, load 0x1FFAB000, 0x3000
(ARM11); 3 at +0x153C00, load 0x08006000, 0x51A00 (ARM9, entropy 7.9: encrypted, not analysed).

## Section 0 is TwlBg (FACT)
NCCH title id 00040138-000001FF, ExeFS `.code` compressed 0x13ACF4 -> 0x1AA750 (backward LZ; the size equals text + ro +
data of the exheader, which checks the decompression). Exheader: text at 0x300000 (0x4720C bytes, 0x48 pages), ro at
0x34720C (0x163088, 0x164 pages), data 0x4AA294 (0x4BC), bss 0x10F50, stack 0x1000. Slack in the executable text pages:
0x48000 - 0x4720C = 0xDF4 bytes (3.5 KB); ro slack 0xF78. The NCCH can be rebuilt with larger page counts (not tried).
Kernel capabilities: interrupts 0x28-0x2D (GPU: PSC0/PSC1/PDC0/PDC1/PPF/P3D) plus 0x4C-0x4D, 0x50-0x57, 0x59, 0x5C, 0x60,
0x62-0x64, 0x66, 0x68-0x73; 41 SVCs allowed; kernel flags 0x380; no service-access list in the exheader.

## What TwlBg contains (FACT, from strings of the decompressed code)
- Initialisation text: `[Common] nn::drivers::lgy::CTR::InitializeHardwareGpu`, `nn::drivers::pxi::Initialize`,
  `nn::srv::Initialize`, `[TWL] AxiWramCommonInit`, `[TWL] PrepareArm9ForTwl`, config reads (`nn::cfg`, touch-panel
  calibration, RTC offset).
- A complete GPU pipeline: shader uniform names of the PICA (`dmp_TexEnv[n]`, `dmp_Texture[n]`, `dmp_LightEnv`,
  `VShader.vsh`), UI layout resources (`Ds*.bclyt/.bclan`: error and dialog screens), font and pane shaders.
- Device services by name: `i2c:MCU`, `gpio:*`, `mcu::*` (GPU, LGY, CAM, RTC, SND, NWM), `pdn:*`, `SPI::*`, `cfg:nor`.
- No file-system service name (`fs:`, `sdmc`, `dir:`) was found.

## Reading (INFERENCE)
- TwlBg already drives the PICA itself (GPU interrupts, shaders, display-transfer); presenting the legacy video through
  it is how the "deblur" patch of the existing patcher works. A different scaling or filtering pass is therefore
  plausible inside TwlBg. A re-render of 3D geometry would need the GX commands, which TwlBg has no path for.
- TwlBg cannot read files, so a patch must be self-contained or fed through the legacy side.
- The 3.5 KB executable slack only fits a trampoline; anything larger needs a rebuilt NCCH.

## Not known (UNVERIFIED)
Whether TwlBg maps the DS main RAM or the AXI WRAM that the legacy cores use; where the legacy video buffers (LGYFB) are;
how the existing patcher repacks TwlBg. The next step is disassembly of the ARM11 code (arm-none-eabi-objdump on the raw
binary, mixed ARM/Thumb) around `InitializeHardwareGpu`, `AxiWramCommonInit` and the display-transfer setup.
