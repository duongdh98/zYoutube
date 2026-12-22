# 7. UART interrupt with ring buffers

Example for the video `7.STH7_UART_IRQ_RingBuffer`.

The interrupt must be short, so it only moves bytes between USART1 and two ring buffers (`lwrb`). The main loop finds complete lines and executes the commands.

## Wiring

- PA9 (TX) → RX of a 3.3 V USB-UART adapter
- PA10 (RX) ← TX of the adapter
- GND ↔ GND
- Terminal 115200 8N1

## Self-test

LED on PE3: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values stay in `g_stats` (`uart_rb_bsp.c`), look at them in the Watch window of the debugger.

1. The rings hold 255 and 511 bytes
2. A line sent through the TX ring comes back in the RX ring
3. The content is right
4. A message that does not fit is refused as a whole
5. An endless line is dropped until the next new line
6. No overrun, framing or noise error

## Live part

Type `led on` or `led off` and Enter (LF or CR+LF).

## Notes

- The self-test uses the half-duplex mode (`HDSEL`): inside the chip the receiver listens to the TX pin, so no wire is needed. Do not type on the terminal during the self-test.

## Main files

- `drivers/core/src/uart_rb_bsp.c`: the code of this episode.
- `mid/lwrb`: ring buffer (LwRB library).
- `app/zapp/zapp.c`: self-test, result on the LED, live part.
- `drivers/hal/src/hw.c`: MPU and clock tree.

## Build

Open `ide/zH7_UART_IRQ_RingBuffer.uvprojx` with Keil MDK 5 (ARM Compiler 5.06, pack `Keil.STM32H7xx_DFP`), build and flash with an ST-LINK.
