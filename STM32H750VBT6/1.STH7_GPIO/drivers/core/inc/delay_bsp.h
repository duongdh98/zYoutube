/**
  **************************************************************************************************
  * @file   delay_bsp.h
  * @brief  Public API of the delay BSP.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _DELAY_BSP_H
#define _DELAY_BSP_H

/* Includes --------------------------------------------------------------------------------------*/

/* C standard library. */
#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Public function prototypes --------------------------------------------------------------------*/

/**
  * @brief  Starts the cycle counter (DWT) used by the delays. No timer is taken.
  * @param  None.
  * @retval None.
  */
void
delay_bsp_open (void);

/**
  * @brief      Busy wait in microseconds.
  * @param[in]  us: time to wait, at most 8,000,000 at 480 MHz.
  * @retval     None.
  */
void
delay_bsp_us (uint32_t us);

/**
  * @brief      Busy wait in milliseconds.
  * @param[in]  ms: time to wait.
  * @retval     None.
  */
void
delay_bsp_ms (uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif /* _DELAY_BSP_H */

/* END OF FILE ************************************************************************************/
