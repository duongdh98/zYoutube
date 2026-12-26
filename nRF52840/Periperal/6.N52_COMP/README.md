# 6. COMP

Example for the video `6.N52_COMP`.

Compare the voltage on AIN0 with an internal threshold (single-ended) and with AIN5 (differential), then let the LED follow the "water level".

## Wiring

- P1.00 → 1 kΩ resistor → P0.02 (AIN0, VIN+)
- P1.04 → 1 kΩ resistor → P0.29 (AIN5, VIN− in differential mode)

## Self-test

LED: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values are printed with `nrf_log` of the SDK on RTT channel 0.

1. `REFSEL` is 4 (VDD) after reset
2. VIN+ = 0 V → `RESULT` = Below
3. VIN+ rises to VDD → events `UP` and `CROSS`
4. `RESULT` = Above
5. VIN+ falls to 0 V → event `DOWN`
6. Differential: AIN0 > AIN5, then AIN0 < AIN5

## Live part

Raise and lower the voltage on P0.02 (potentiometer or wire): the LED is on above the threshold and off below it.

## Main files

- `driver/zen/src/comp_bsp.c`: the code of this episode.
- `ide/ses/zN52_COMP.emProject`: open with SEGGER Embedded Studio 8.30b.

Flash address and build instructions: see `../README.md`.
