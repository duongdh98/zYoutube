# 2. Peripheral interface

Example for the video `2.N52_PeripheralInterface`.

Every nRF52840 peripheral follows the same pattern: tasks, events, shortcuts, interrupts. The example tries each part on TIMER1. The script of this episode has no code, so the code was written for this example from the content of the video.

## Wiring

No wiring needed, only the on-board LED on P0.15 is used.

## Self-test

LED: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values are printed with `nrf_log` of the SDK on RTT channel 0.

1. ID 9 ↔ address `0x40009000` ↔ interrupt number 9
2. `INTENSET` / `INTENCLR`: only writing 1 has an effect
3. Writing 0 to a task does nothing, writing 1 starts it
4. An event stays at 1 until the software writes 0
5. The shortcut `COMPARE0_CLEAR` runs inside the peripheral, without the CPU
6. Exactly one interrupt per event (clear the event, then read it back)

## Live part

The LED toggles every 0.5 s in the TIMER1 interrupt.

## Main files

- `driver/zen/src/periph_bsp.c`: the code of this episode.
- `ide/ses/zN52_PeripheralInterface.emProject`: open with SEGGER Embedded Studio 8.30b.

Flash address and build instructions: see `../README.md`.
