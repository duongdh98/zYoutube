/**
  **************************************************************************************************
  * @file   uart_rx_bsp.h
  * @brief  UART RX with DMA and IDLE. DMA1 Stream 2 writes the received bytes into a ring, the
  *         IDLE event tells when a message ends.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _UART_RX_BSP_H
#define _UART_RX_BSP_H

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
uart_rx_bsp_selftest (void);

/**
  * @brief  Normal mode: the receiver listens to PA10.
  * @param  None.
  * @retval None.
  */
void
uart_rx_bsp_open (void);

/**
  * @brief  When something happened, take the new bytes and send them back.
  * @param  None.
  * @retval None.
  */
void
uart_rx_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _UART_RX_BSP_H */

/* END OF FILE ************************************************************************************/
