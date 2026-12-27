# 7. CRYPTOCELL

Example for the video `7.N52_CRYPTOCELL`.

Uses only the registers described in the PS: enable the CRYPTOCELL, read the life-cycle state (LCS), write the device root key K_DR and the key K_PRTL. No cryptographic operation is run, because that needs the SDK library.

## Wiring

No wiring needed, only the on-board LED on P0.15 is used.

## Self-test

LED: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values are printed with `nrf_log` of the SDK on RTT channel 0.

1. After reset `HOST_IOT_LCS` = 0x2 (Secure, not valid yet)
2. After reset `KDR0` = 0 (K_DR has been erased)
3. Write LCS = Debug → `LCS_IS_VALID`
4. A second write to LCS is ignored
5. Write K_DR: it only reads back as 1, never as the key
6. Select K_DR for the AES
7. Lock K_PRTL
8. Turn the CRYPTOCELL off and on: K_DR is still there

## Live part

The LED blinks as a heartbeat.

## Notes

- Steps 1 and 2 need a chip that has just been reset. They may fail if the debugger reloads the program without resetting the always-on domain.
- The keys in the code are test values.

## Main files

- `driver/zen/src/cryptocell_bsp.c`: the code of this episode.
- `ide/ses/zN52_CRYPTOCELL.emProject`: open with SEGGER Embedded Studio 8.30b.

Flash address and build instructions: see `../README.md`.
