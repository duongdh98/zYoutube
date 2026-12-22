/**
  **************************************************************************************************
  * @file   soc_bsp.h
  * @brief  Episode 1 - SoC block diagram. A tour of the chip: identity, memory map, clocks,
  *         EasyDMA and PPI, without any driver.
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _SOC_BSP_H
#define _SOC_BSP_H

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
soc_bsp_selftest (void);

/**
  * @brief  TIMER1, PPI and GPIOTE toggle the LED every 500 ms.
  * @param  None.
  * @retval None.
  */
void
soc_bsp_open (void);

/**
  * @brief  The CPU sleeps, the peripherals blink the LED on their own.
  * @param  None.
  * @retval None.
  */
void
soc_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _SOC_BSP_H */

/* END OF FILE ************************************************************************************/
