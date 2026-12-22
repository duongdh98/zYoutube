# 4. TIM1 PWM

Example for the video `4.STH7_TIM1_PWM`.

PWM with the advanced timer TIM1: prescaler, period, compare value, preload, and the main output enable `MOE` that is easy to forget.

## Wiring

- PE9 → 330 Ω resistor → LED → GND (the self-test also works without it)

## Self-test

LED on PE3: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values stay in `g_duty_10`, `g_duty_50` and `g_period_us` (`pwm_bsp.c`), look at them in the Watch window of the debugger.

1. Without `MOE` the pin stays low
2. `CCR1` = 100 gives 10 % ± 1 %
3. `CCR1` = 500 gives 50 % ± 1 %
4. The period is 1000 µs

## Live part

The LED on PE9 breathes: 0 → 100 → 0 % in 2 s.

## Main files

- `drivers/core/src/pwm_bsp.c`: the code of this episode.
- `app/zapp/zapp.c`: self-test, result on the LED, live part.
- `drivers/hal/src/hw.c`: MPU and clock tree.

## Build

Open `ide/zH7_TIM1_PWM.uvprojx` with Keil MDK 5 (ARM Compiler 5.06, pack `Keil.STM32H7xx_DFP`), build and flash with an ST-LINK.
