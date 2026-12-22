/**
  **************************************************************************************************
  * @file   periph_bsp.h
  * @brief  Episode 2 - Peripheral interface. Tasks, events, shortcuts and interrupts, the same
  *         pattern in each peripheral, seen on TIMER1.
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _PERIPH_BSP_H
#define _PERIPH_BSP_H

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
periph_bsp_selftest (void);

/**
  * @brief  The example of the video: COMPARE[0] every 500 000 us, the interrupt toggles the LED.
  * @param  None.
  * @retval None.
  */
void
periph_bsp_open (void);

/**
  * @brief  The CPU sleeps between two interrupts.
  * @param  None.
  * @retval None.
  */
void
periph_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _PERIPH_BSP_H */

/* END OF FILE ************************************************************************************/
