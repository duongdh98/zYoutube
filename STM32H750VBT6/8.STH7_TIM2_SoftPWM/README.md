# 8. TIM2 software PWM

Example for the video `8.STH7_TIM2_SoftPWM`.

PE3 has no timer channel. TIM2 gives the timing instead: the update interrupt sets the pin, the compare interrupt resets it, always with a single write to `BSRR`.

## Wiring

- Nothing for PE3 (on-board LED)
- Optional: LEDs with 330 Ω resistors on PE4, PE5, PE6

## Self-test

LED on PE3: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values stay in `g_isr_cycles_max` and `g_duty_250` (`softpwm_bsp.c`), look at them in the Watch window of the debugger.

1. 25 % on PE3 (± 1 %)
2. 0 %: PE4 never goes high
3. 100 %: PE5 never goes low
4. 75 % on PE6 (± 1 %)
5. 100 periods in 100 ms

## Live part

The LED on PE3 breathes; PE4, PE5 and PE6 show the other duty cycles.

## Main files

- `drivers/core/src/softpwm_bsp.c`: the code of this episode.
- `app/zapp/zapp.c`: self-test, result on the LED, live part.
- `drivers/hal/src/hw.c`: MPU and clock tree.

## Build

Open `ide/zH7_TIM2_SoftPWM.uvprojx` with Keil MDK 5 (ARM Compiler 5.06, pack `Keil.STM32H7xx_DFP`), build and flash with an ST-LINK.
