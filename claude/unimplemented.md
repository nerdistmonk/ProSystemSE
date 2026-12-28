# Unimplemented hardware

## 2600 mode
A real 7800 also runs 2600 games. This would need the 2600's very different video hardware, effectively a second emulator. Stella already does the job well.

## Banksets
A newer homebrew cartridge layout with separate banks for the graphics chip and processor. No game in the test set uses it. Needs changes in the memory and video code.

## BupChip / CDF
Music hardware used by the homebrew *Rikki & Vikki*, loaded from a `.cdf` file bundle. The cartridge type (Souper) is supported, the music isn't. Porting it from libretro means about 2,800 lines (mostly the CoreTone engine, permissive licence), a `.cdf` loader and audio mixing. Not done because the game isn't available to test with.

## POKEY timers and interrupts
Only POKEY sound is emulated, not its timers or interrupt line. Few 7800 programs use them. Revisit if a game misbehaves.

## YM2151
FM sound chip. In the test set only 1942 asks for it (header byte 53, bit 3), alongside POKEY. The user reports its effects and music sound fine, so it isn't being added. The libretro core's header parsing doesn't appear to handle it either. `ymfm` (BSD) is one candidate if it's ever needed.
