# 3. TIM1 + DMA

Example for the video `3.STH7_TIM1_DMA`.

A breathing LED that costs no CPU time: the update event of TIM1 asks DMA1 Stream 0 to copy the next duty value from a table to `CCR1`.

## Wiring

- PE9 → 330 Ω resistor → LED → GND

## Self-test

LED on PE3: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values stay in `g_cycle_ms` (`breath_bsp.c`), look at them in the Watch window of the debugger.

1. The table goes from 0 to 1000
2. The DMA consumed about 10 values in 105 ms
3. No transfer error: the table is in the AXI SRAM, not in the DTCM
4. The circular transfer completes
5. One breath takes 2 s ± 10 ms

## Live part

The LED on PE9 breathes with a period of 2 s, the CPU sleeps in `__WFI()`.

## Notes

- DMA1 and DMA2 cannot read the DTCM at `0x20000000`, where normal variables are. The table is placed at `0x24000000` (AXI SRAM) with `__attribute__((at()))`.
- The D-cache is off in these examples. When it is on, clean it after filling the table.

## Main files

- `drivers/core/src/breath_bsp.c`: the code of this episode.
- `app/zapp/zapp.c`: self-test, result on the LED, live part.
- `drivers/hal/src/hw.c`: MPU and clock tree.

## Build

Open `ide/zH7_TIM1_DMA.uvprojx` with Keil MDK 5 (ARM Compiler 5.06, pack `Keil.STM32H7xx_DFP`), build and flash with an ST-LINK.
