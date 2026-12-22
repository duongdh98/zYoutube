/**
  **************************************************************************************************
  * @file   uart_dma_bsp.h
  * @brief  UART TX with DMA. USART1 sends a message with DMA1 Stream 1, the CPU only starts it.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _UART_DMA_BSP_H
#define _UART_DMA_BSP_H

#ifdef __cplusplus
extern "C" {
#endif

/* Public function prototypes --------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
uart_dma_bsp_selftest (void);

/**
  * @brief  USART1 and DMA1 are ready after the self-test, only take the time.
  * @param  None.
  * @retval None.
  */
void
uart_dma_bsp_open (void);

/**
  * @brief  Send the message once a second, the main loop never waits.
  * @param  None.
  * @retval None.
  */
void
uart_dma_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _UART_DMA_BSP_H */

/* END OF FILE ************************************************************************************/
