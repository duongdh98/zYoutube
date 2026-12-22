/**
  **************************************************************************************************
  * @file   breath_bsp.h
  * @brief  TIM1 + DMA. A breathing LED on PE9 without the CPU: DMA1 feeds CCR1 from a table.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _BREATH_BSP_H
#define _BREATH_BSP_H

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
breath_bsp_selftest (void);

/**
  * @brief  Nothing to set up: the PWM and the DMA already run.
  * @param  None.
  * @retval None.
  */
void
breath_bsp_open (void);

/**
  * @brief  Nothing left for the CPU.
  * @param  None.
  * @retval None.
  */
void
breath_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _BREATH_BSP_H */

/* END OF FILE ************************************************************************************/
