/**
  **************************************************************************************************
  * @file   button_bsp.h
  * @brief  EXTI button. K1 on PC13: the interrupt records the edges, the main loop debounces and
  *         decides short or long.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _BUTTON_BSP_H
#define _BUTTON_BSP_H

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
button_bsp_selftest (void);

/**
  * @brief  Forget the events of the self-test.
  * @param  None.
  * @retval None.
  */
void
button_bsp_open (void);

/**
  * @brief  Debounce K1 and send the long press as soon as 800 ms have passed.
  * @param  None.
  * @retval None.
  */
void
button_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _BUTTON_BSP_H */

/* END OF FILE ************************************************************************************/
