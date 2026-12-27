/**
  **************************************************************************************************
  * @file   cryptocell_bsp.h
  * @brief  Episode 7 - CRYPTOCELL. Life-cycle state, device root key and key lock of the always-
  *         on domain.
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _CRYPTOCELL_BSP_H
#define _CRYPTOCELL_BSP_H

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
cryptocell_bsp_selftest (void);

/**
  * @brief  Nothing to set up, the episode is fully covered by the self-test.
  * @param  None.
  * @retval None.
  */
void
cryptocell_bsp_open (void);

/**
  * @brief  One pass of the main loop: LED heartbeat, the peripheral is no longer used.
  * @param  None.
  * @retval None.
  */
void
cryptocell_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _CRYPTOCELL_BSP_H */

/* END OF FILE ************************************************************************************/
