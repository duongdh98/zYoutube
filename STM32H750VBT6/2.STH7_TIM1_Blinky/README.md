# 2. TIM1 blinky

Example for the video `2.STH7_TIM1_Blinky`.

A blinking LED without a delay loop: TIM1 counts 240 MHz / 24000 / 5000 = 2 Hz and its update interrupt toggles PE3.

## Wiring

No wiring needed, only the on-board LED on PE3 is used.

## Self-test

LED on PE3: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values stay in `g_period_us` and `g_update_count` (`tim1_bsp.c`), look at them in the Watch window of the debugger.

1. After `UG` the update flag has been cleared
2. `UIF` rises
3. Two updates are 500 ms ± 1 ms apart
4. The interrupt runs twice in 1.1 s

## Live part

The LED toggles every 500 ms in the interrupt of TIM1, the CPU runs `__WFI()`.

## Main files

- `drivers/core/src/tim1_bsp.c`: the code of this episode.
- `app/zapp/zapp.c`: self-test, result on the LED, live part.
- `drivers/hal/src/hw.c`: MPU and clock tree.

## Build

Open `ide/zH7_TIM1_Blinky.uvprojx` with Keil MDK 5 (ARM Compiler 5.06, pack `Keil.STM32H7xx_DFP`), build and flash with an ST-LINK.
