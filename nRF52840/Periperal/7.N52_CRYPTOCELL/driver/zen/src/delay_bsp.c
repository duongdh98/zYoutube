/**
  **************************************************************************************************
  * @file   delay_bsp.c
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

/* Includes --------------------------------------------------------------------------------------*/

/* BSP. */
#include "delay_bsp.h"

/* nRF MDK. */
#include "nrf.h"

/* Private macros --------------------------------------------------------------------------------*/

#define DELAY_BSP_CYCLES_PER_US             64u     /* The CPU always runs at 64 MHz */

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Start the CPU cycle counter. Call it before the other functions.
  * @param  None.
  * @retval None.
  */
void
delay_bsp_open (void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT       = 0u;
    DWT->CTRL        |= DWT_CTRL_CYCCNTENA_Msk;
}

/**
  * @brief      Busy-wait, no peripheral and no interrupt is used.
  * @param[in]  us: time to wait in microseconds.
  * @retval     None.
  */
void
delay_bsp_us (uint32_t us)
{
    uint32_t start = DWT->CYCCNT;

    while ((DWT->CYCCNT - start) < (us * DELAY_BSP_CYCLES_PER_US))
    {
    }
}

/**
  * @brief      Busy-wait, no peripheral and no interrupt is used.
  * @param[in]  ms: time to wait in milliseconds.
  * @retval     None.
  */
void
delay_bsp_ms (uint32_t ms)
{
    while (0u != ms)
    {
        delay_bsp_us(1000u);
        --ms;
    }
}

/* END OF FILE ************************************************************************************/
