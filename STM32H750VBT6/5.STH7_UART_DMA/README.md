# 5. UART TX with DMA

Example for the video `5.STH7_UART_DMA`.

The CPU writes a message to a buffer and starts the DMA; DMA1 Stream 1 then gives the bytes to USART1 one by one. "DMA finished" and "line idle" are two different moments.

## Wiring

- PA9 (TX) → RX of a 3.3 V USB-UART adapter
- PA10 (RX) ← TX of the adapter
- GND ↔ GND
- Terminal 115200 8N1

## Self-test

LED on PE3: 3 long blinks = all steps passed; N short blinks (repeated 3 times) = step N failed. Measured values stay in `g_wire_us` (`uart_dma_bsp.c`), look at them in the Watch window of the debugger.

1. The buffer is in the AXI SRAM
2. Length 0 and length 129 are refused
3. The transfer starts, a second one is refused while it runs
4. The DMA finishes without error
5. At that moment `TC` is still 0, it comes later
6. 16 bytes take about 1.39 ms on the wire

## Live part

`Hello from H7!` is sent every second and the LED toggles each time.

## Main files

- `drivers/core/src/uart_dma_bsp.c`: the code of this episode.
- `app/zapp/zapp.c`: self-test, result on the LED, live part.
- `drivers/hal/src/hw.c`: MPU and clock tree.

## Build

Open `ide/zH7_UART_DMA.uvprojx` with Keil MDK 5 (ARM Compiler 5.06, pack `Keil.STM32H7xx_DFP`), build and flash with an ST-LINK.
