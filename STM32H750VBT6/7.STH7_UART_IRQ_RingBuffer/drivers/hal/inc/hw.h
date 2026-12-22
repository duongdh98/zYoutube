/**
  **************************************************************************************************
  * @file   hw.h
  * @brief  Public API of the hardware initialization (hw_open).
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _HW_H
#define _HW_H

#ifdef __cplusplus
extern "C" {
#endif

/* Public macros ---------------------------------------------------------------------------------*/

/* Public data types -----------------------------------------------------------------------------*/

/* Public function prototypes --------------------------------------------------------------------*/

/**
  * @brief  Initializes the MPU, the HAL (SysTick 1 ms) and the system clock (480 MHz).
  * @note   Must be called first in main(). Loops forever if a clock configuration fails.
  * @param  None.
  * @retval None.
  */
void
hw_open (void);

#ifdef __cplusplus
}
#endif

#endif /* _HW_H */

/* END OF FILE ************************************************************************************/
