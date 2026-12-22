# 6. UART RX with DMA and IDLE

Example for the video `6.STH7_UART_RX_DMA`.

The DMA stores every received byte in a circular buffer, even while the CPU is busy. The IDLE event announces a message of any length, the half and full events protect against a long burst.

## Wiring

- PA9 (TX) → RX of a 3.3 V USB-UART adapter
- PA10 (RX) ← TX of the adapter
- GND ↔ GND
- Terminal 115200 8N1

## Self-test

LED on PE3: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values stay in `g_rx_lost` and `g_rx_events` (`uart_rx_bsp.c`), look at them in the Watch window of the debugger.

1. 5 bytes raise only the IDLE event
2. The 5 bytes are read correctly
3. 200 bytes go around the 64-byte ring without loss
4. The "end of the ring" event came
5. 100 bytes without reading: 64 are left and 36 are counted as lost
6. No reception error

## Live part

Everything typed on the terminal is echoed and the LED toggles for each group of bytes.

## Notes

- The self-test uses the half-duplex mode (`HDSEL`): inside the chip the receiver listens to the TX pin, so no wire is needed. Do not type on the terminal during the self-test.

## Main files

- `drivers/core/src/uart_rx_bsp.c`: the code of this episode.
- `app/zapp/zapp.c`: self-test, result on the LED, live part.
- `drivers/hal/src/hw.c`: MPU and clock tree.

## Build

Open `ide/zH7_UART_RX_DMA.uvprojx` with Keil MDK 5 (ARM Compiler 5.06, pack `Keil.STM32H7xx_DFP`), build and flash with an ST-LINK.
