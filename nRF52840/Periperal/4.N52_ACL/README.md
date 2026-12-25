# 4. ACL

Example for the video `4.N52_ACL`.

Lock two flash pages that belong to the example: the page with the secret key blocks reads and writes, the "boot" page only blocks writes. A forbidden access raises a bus fault; the example catches it and carries on. The script of this episode has no code, so the code was written for this example from the content of the video.

## Wiring

No wiring needed, only the on-board LED on P0.15 is used.

## Self-test

LED: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values are printed with `nrf_log` of the SDK on RTT channel 0.

1. Before the lock: the secret is readable, no fault
2. The key region is configured, `ADDR` / `SIZE` read back correctly
3. Reading the key page → blocked, with a bus fault
4. Writing the boot page through the NVMC → content unchanged and still readable
5. Writing `PERM` / `SIZE` again does not open the lock (write-once registers)

## Live part

The key page is read once a second. The LED toggles each time the read is blocked as expected.

## Notes

- Only a reset removes the locks. While the chip runs, J-Link cannot see the data of the key page; reset the chip before you flash it again.
- Stepping over the faulty instruction is for demonstration only. A real product should reset.

## Main files

- `driver/zen/src/acl_bsp.c`: the code of this episode.
- `ide/ses/zN52_ACL.emProject`: open with SEGGER Embedded Studio 8.30b.

Flash address and build instructions: see `../README.md`.
