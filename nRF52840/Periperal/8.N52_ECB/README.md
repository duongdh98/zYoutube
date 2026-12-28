# 8. AES ECB

Example for the video `8.N52_ECB`.

Encrypt one AES-128 block with the FIPS-197 vector, then see the shared AES core report `ERRORECB` when it is stopped or when the CCM is running.

## Wiring

No wiring needed, only the on-board LED on P0.15 is used.

## Self-test

LED: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values are printed with `nrf_log` of the SDK on RTT channel 0.

1. The FIPS-197 C.1 vector gives the expected ciphertext
2. Encrypting the ciphertext does not give the plaintext back (the ECB only encrypts)
3. `STOPECB` right after `STARTECB` → `ERRORECB`
4. `STARTECB` while the CCM generates a key stream → `ERRORECB`
5. After an error, a retry works
6. Interrupt 14 on `ENDECB`

## Live part

One counter block is encrypted every second (CTR style) and its first 4 bytes are printed.

## Notes

- Steps 3 and 4 depend on timing: if the block is finished before `STOPECB` arrives, the step is reported as failed although the ECB is fine.

## Main files

- `driver/zen/src/ecb_bsp.c`: the code of this episode.
- `ide/ses/zN52_ECB.emProject`: open with SEGGER Embedded Studio 8.30b.

Flash address and build instructions: see `../README.md`.
