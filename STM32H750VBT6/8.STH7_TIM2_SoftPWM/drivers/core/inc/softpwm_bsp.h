/**
  **************************************************************************************************
  * @file   softpwm_bsp.h
  * @brief  TIM2 software PWM. PWM on pins without a timer output: the interrupts of TIM2 write
  *         BSRR.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _SOFTPWM_BSP_H
#define _SOFTPWM_BSP_H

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
softpwm_bsp_selftest (void);

/**
  * @brief  Start the breathing from 0 %.
  * @param  None.
  * @retval None.
  */
void
softpwm_bsp_open (void);

/**
  * @brief  Breathing: change the duty cycle by 0.5 % every 2 ms, the main loop never waits.
  * @param  None.
  * @retval None.
  */
void
softpwm_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _SOFTPWM_BSP_H */

/* END OF FILE ************************************************************************************/
