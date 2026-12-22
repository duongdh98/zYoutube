# 1. SoC block diagram

Example for the video `1.N52_SoC_BlockDiagram`.

A tour of the block diagram: the chip says who it is, then the memory map, the clocks, EasyDMA and PPI. The script of this episode has no code, so the code was written for this example from the content of the video.

## Wiring

No wiring needed, only the on-board LED on P0.15 is used.

## Self-test

LED: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values are printed with `nrf_log` of the SDK on RTT channel 0.

1. FICR reports an nRF52840 with 256 flash pages of 4096 bytes
2. Code RAM `0x00800000` and Data RAM `0x20000000` are the same RAM
3. The HFXO starts with one task and one event
4. The LFCLK runs
5. The EasyDMA of the ECB only reads the RAM: copy the constants from flash to RAM, encrypt, compare with the FIPS-197 vector
6. PPI connects TIMER1 to TIMER2: exactly 10 events are counted

## Live part

The LED toggles every 0.5 s through TIMER1 → PPI → GPIOTE while the CPU sleeps. RTT prints the chip information and the addresses.

## Main files

- `driver/zen/src/soc_bsp.c`: the code of this episode.
- `ide/ses/zN52_SoC_BlockDiagram.emProject`: open with SEGGER Embedded Studio 8.30b.

Flash address and build instructions: see `../README.md`.
