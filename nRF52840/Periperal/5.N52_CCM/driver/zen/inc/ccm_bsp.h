/**
  **************************************************************************************************
  * @file   ccm_bsp.h
  * @brief  Episode 5 - AES CCM. Encrypt a BLE packet, decrypt it back, then let the MIC catch a
  *         modified packet.
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _CCM_BSP_H
#define _CCM_BSP_H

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
ccm_bsp_selftest (void);

/**
  * @brief  Enable the CCM for the live part.
  * @param  None.
  * @retval None.
  */
void
ccm_bsp_open (void);

/**
  * @brief  One packet per second: the counter moves on, so the same text gives another ciphertext.
  * @param  None.
  * @retval None.
  */
void
ccm_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _CCM_BSP_H */

/* END OF FILE ************************************************************************************/
