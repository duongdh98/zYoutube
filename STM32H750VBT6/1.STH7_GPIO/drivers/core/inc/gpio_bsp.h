/**
  **************************************************************************************************
  * @file   gpio_bsp.h
  * @brief  GPIO. Clock, configure, drive, read: the LED on PE3 follows the button K1 on PC13.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _GPIO_BSP_H
#define _GPIO_BSP_H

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
gpio_bsp_selftest (void);

/**
  * @brief  Configure the LED and the button for the live part.
  * @param  None.
  * @retval None.
  */
void
gpio_bsp_open (void);

/**
  * @brief  Read K1, debounce it, toggle the LED once per press.
  * @param  None.
  * @retval None.
  */
void
gpio_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _GPIO_BSP_H */

/* END OF FILE ************************************************************************************/
