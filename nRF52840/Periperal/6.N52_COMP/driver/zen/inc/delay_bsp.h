/**
  **************************************************************************************************
  * @file   delay_bsp.h
  * @brief  Busy-wait delays based on the CPU cycle counter (DWT, 64 MHz).
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _DELAY_BSP_H
#define _DELAY_BSP_H

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Public function prototypes --------------------------------------------------------------------*/

/**
  * @brief  Start the CPU cycle counter. Call it before the other functions.
  * @param  None.
  * @retval None.
  */
void
delay_bsp_open (void);

/**
  * @brief      Busy-wait, no peripheral and no interrupt is used.
  * @param[in]  us: time to wait in microseconds.
  * @retval     None.
  */
void
delay_bsp_us (uint32_t us);

/**
  * @brief      Busy-wait, no peripheral and no interrupt is used.
  * @param[in]  ms: time to wait in milliseconds.
  * @retval     None.
  */
void
delay_bsp_ms (uint32_t ms);

#ifdef __cplusplus
}
#endif

#endif /* _DELAY_BSP_H */

/* END OF FILE ************************************************************************************/
