# 9. EXTI button

Example for the video `9.STH7_EXTI_Button`.

An external interrupt for a button: port C is connected to EXTI line 13, the interrupt only stores the time of the edge, and the main loop filters the bounces and separates short and long presses.

## Wiring

No wiring needed, only the on-board LED on PE3 is used.

## Self-test

LED on PE3: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values stay in `g_irq_count`, `g_short_count` and `g_long_count` (`button_bsp.c`), look at them in the Watch window of the debugger.

1. K1 reads 0 when released
2. A software trigger (`SWIER1`) runs the interrupt once
3. Writing 1 to `PR1` cleared the flag
4. An edge without a change of level is ignored
5. 200 ms gives a short press, 900 ms gives a long press

## Live part

Short press on K1: the LED toggles. Hold K1 for 0.8 s: the LED turns on.

## Options

The mistakes shown in the video can be tried: uncomment **one** option at the top of `button_bsp.c` and rebuild. All of them are off by default.

| Option | Effect |
| --- | --- |
| `BTN_GAG_WRONG_CLEAR` | Clear the pending bit as if it were rc_w0. PR1 is rc_w1: this clears every other line, not 13. |

## Notes

- Do not press K1 during the self-test.
- Compare `g_irq_count` with the number of presses to see the bounces of your button.

## Main files

- `drivers/core/src/button_bsp.c`: the code of this episode.
- `app/zapp/zapp.c`: self-test, result on the LED, live part.
- `drivers/hal/src/hw.c`: MPU and clock tree.

## Build

Open `ide/zH7_EXTI_Button.uvprojx` with Keil MDK 5 (ARM Compiler 5.06, pack `Keil.STM32H7xx_DFP`), build and flash with an ST-LINK.
