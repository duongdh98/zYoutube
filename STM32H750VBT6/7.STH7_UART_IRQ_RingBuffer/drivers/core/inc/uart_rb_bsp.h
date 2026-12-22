/**
  **************************************************************************************************
  * @file   uart_rb_bsp.h
  * @brief  UART interrupt with ring buffers. The interrupt only moves bytes, the main loop reads
  *         complete lines and executes the commands.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _UART_RB_BSP_H
#define _UART_RB_BSP_H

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
uart_rb_bsp_selftest (void);

/**
  * @brief  Normal mode: the receiver listens to PA10.
  * @param  None.
  * @retval None.
  */
void
uart_rb_bsp_open (void);

/**
  * @brief  Execute the received command lines.
  * @param  None.
  * @retval None.
  */
void
uart_rb_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _UART_RB_BSP_H */

/* END OF FILE ************************************************************************************/
