/**
  **************************************************************************************************
  * @file   pwm_bsp.h
  * @brief  TIM1 PWM. 1 kHz PWM on PE9, the duty cycle changes in the update interrupt.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _PWM_BSP_H
#define _PWM_BSP_H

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
pwm_bsp_selftest (void);

/**
  * @brief  Start from 0 % and let the update interrupt change the duty cycle.
  * @param  None.
  * @retval None.
  */
void
pwm_bsp_open (void);

/**
  * @brief  Nothing to do: the interrupt changes the duty cycle.
  * @param  None.
  * @retval None.
  */
void
pwm_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _PWM_BSP_H */

/* END OF FILE ************************************************************************************/
