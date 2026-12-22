/**
  **************************************************************************************************
  * @file   tim1_bsp.h
  * @brief  TIM1 blinky. The LED blinks from the update interrupt of TIM1 while the CPU sleeps.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _TIM1_BSP_H
#define _TIM1_BSP_H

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
tim1_bsp_selftest (void);

/**
  * @brief  Start TIM1 with its update interrupt.
  * @param  None.
  * @retval None.
  */
void
tim1_bsp_open (void);

/**
  * @brief  Nothing to do: the CPU sleeps, the interrupt toggles the LED.
  * @param  None.
  * @retval None.
  */
void
tim1_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _TIM1_BSP_H */

/* END OF FILE ************************************************************************************/
