/**
  **************************************************************************************************
  * @file   egu_bsp.h
  * @brief  Episode 9 - EGU. An urgent interrupt passes its long work down to a low-priority
  *         interrupt with one trigger.
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _EGU_BSP_H
#define _EGU_BSP_H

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
egu_bsp_selftest (void);

/**
  * @brief  Start again from zero, the interrupts stay enabled.
  * @param  None.
  * @retval None.
  */
void
egu_bsp_open (void);

/**
  * @brief  Twice a second: ring the urgent bell, EGU1 hands the work to EGU0.
  * @param  None.
  * @retval None.
  */
void
egu_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _EGU_BSP_H */

/* END OF FILE ************************************************************************************/
