/**
  **************************************************************************************************
  * @file   comp_bsp.h
  * @brief  Episode 6 - COMP. Single-ended and differential comparison, UP / DOWN events, then the
  *         LED follows the input.
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _COMP_BSP_H
#define _COMP_BSP_H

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
comp_bsp_selftest (void);

/**
  * @brief  Live mode (Scene 10): UP and DOWN interrupts drive the LED, the test pin is released.
  * @param  None.
  * @retval None.
  */
void
comp_bsp_open (void);

/**
  * @brief  The CPU sleeps, the COMP interrupt does the work.
  * @param  None.
  * @retval None.
  */
void
comp_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _COMP_BSP_H */

/* END OF FILE ************************************************************************************/
