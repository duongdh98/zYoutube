# 5. AES CCM

Example for the video `5.N52_CCM`.

Encrypt the packet `LOCK` with AES-CCM, decrypt it back, then flip one bit and see `MICSTATUS` report the modified packet.

## Wiring

No wiring needed, only the on-board LED on P0.15 is used.

## Self-test

LED: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values are printed with `nrf_log` of the SDK on RTT channel 0.

1. `MODE` is 1 (Decryption) after reset
2. Encrypt then decrypt gives `LOCK` back, with lengths 4 → 8 → 4
3. `MICSTATUS` = 1 for the untouched packet
4. `MICSTATUS` = 0 after one bit is flipped
5. `MICSTATUS` = 0 for a packet without MIC (L = 4)

## Live part

The same text is encrypted once a second with an increasing counter; the ciphertext and `MICSTATUS` are printed.

## Notes

- The all-zero key and IV are test values.

## Main files

- `driver/zen/src/ccm_bsp.c`: the code of this episode.
- `ide/ses/zN52_CCM.emProject`: open with SEGGER Embedded Studio 8.30b.

Flash address and build instructions: see `../README.md`.
