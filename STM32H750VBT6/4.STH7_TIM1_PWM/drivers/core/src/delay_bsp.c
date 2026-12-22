/**
  **************************************************************************************************
  * @file   delay_bsp.c
  * @brief  BSP of the delay: busy waits on the cycle counter (DWT) of the core.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

/* Includes --------------------------------------------------------------------------------------*/

/* Global configuration. */
#include "zcfg.h"

/* BSP. */
#include "delay_bsp.h"

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Starts the cycle counter (DWT) used by the delays. No timer is taken.
  * @param  None.
  * @retval None.
  */
void
delay_bsp_open (void)
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->LAR = 0xC5ACCE55U; /* Unlock the DWT (Cortex-M7) */
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

/**
  * @brief      Busy wait in microseconds.
  * @param[in]  us: time to wait, at most 8,000,000 at 480 MHz.
  * @retval     None.
  */
void
delay_bsp_us (uint32_t us)
{
    uint32_t start  = DWT->CYCCNT;
    uint32_t cycles = us * (SystemCoreClock / 1000000U);

    while ((DWT->CYCCNT - start) < cycles)
    {
    }
}

/**
  * @brief      Busy wait in milliseconds.
  * @param[in]  ms: time to wait.
  * @retval     None.
  */
void
delay_bsp_ms (uint32_t ms)
{
    while (0U != ms)
    {
        delay_bsp_us(1000U);
        --ms;
    }
}

/* END OF FILE ************************************************************************************/
