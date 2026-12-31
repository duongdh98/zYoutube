# 9. EGU

Example for the video `9.N52_EGU`.

The EGU as a software "bell": the urgent interrupt EGU1 hands long work down to the low-priority interrupt EGU0, and the PPI can trigger an EGU too.

## Wiring

No wiring needed, only the on-board LED on P0.15 is used.

## Self-test

LED: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values are printed with `nrf_log` of the SDK on RTT channel 0.

1. Trigger with `INTEN` = 0: the flag is set, no interrupt
2. The urgent interrupt hands the work to EGU0, which runs afterwards
3. Three triggers before service give only one run
4. PPI channel 0: an event of EGU2 triggers a task of EGU0

## Live part

EGU1 is triggered every 0.5 s; the number of runs of the low-priority handler is printed.

## Main files

- `driver/zen/src/egu_bsp.c`: the code of this episode.
- `ide/ses/zN52_EGU.emProject`: open with SEGGER Embedded Studio 8.30b.

Flash address and build instructions: see `../README.md`.
