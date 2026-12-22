# 1. GPIO

Example for the video `1.STH7_GPIO`.

The four steps of every GPIO pin: enable the clock of the port, configure the mode, drive an output, read an input.

## Wiring

No wiring needed, only the on-board LED on PE3 is used.

## Self-test

LED on PE3: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values stay in `g_press_count` (`gpio_bsp.c`), look at them in the Watch window of the debugger.

1. `MODER` of PE3 is output, `MODER` of PC13 is input
2. `BSRR` sets PE3 and `IDR` reads the high level
3. `BSRR` resets PE3 and `IDR` reads the low level
4. The other pins of port E do not change

## Live part

Press K1: the LED toggles once per press, contact bounce is filtered for 20 ms.

## Main files

- `drivers/core/src/gpio_bsp.c`: the code of this episode.
- `app/zapp/zapp.c`: self-test, result on the LED, live part.
- `drivers/hal/src/hw.c`: MPU and clock tree.

## Build

Open `ide/zH7_GPIO.uvprojx` with Keil MDK 5 (ARM Compiler 5.06, pack `Keil.STM32H7xx_DFP`), build and flash with an ST-LINK.
