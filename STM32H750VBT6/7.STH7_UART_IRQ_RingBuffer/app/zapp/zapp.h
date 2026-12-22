/**
  **************************************************************************************************
  * @file   zapp.h
  * @brief  Starting point of this example (bare-metal, no RTOS).
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _ZAPP_H
#define _ZAPP_H

#ifdef __cplusplus
extern "C" {
#endif

/* Public macros ---------------------------------------------------------------------------------*/

#define ZAPP_NAME                           "7.STH7_UART_IRQ_RingBuffer"

/* Public function prototypes --------------------------------------------------------------------*/

/**
  * @brief  Opens the delay and the LED, runs the self-test of the episode, shows the result on the
  *         LED, then sets up the live part. Call it once from main() before the main loop.
  * @param  None.
  * @retval None.
  */
void
zapp_open (void);

/**
  * @brief  Main loop body: one pass of the live part. Call it forever from main().
  * @param  None.
  * @retval None.
  */
void
zapp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _ZAPP_H */

/* END OF FILE ************************************************************************************/
