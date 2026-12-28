/**
  **************************************************************************************************
  * @file   ecb_bsp.h
  * @brief  Episode 8 - AES ECB. One AES-128 block, checked with the FIPS-197 vector, then what
  *         happens when the AES core is busy.
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _ECB_BSP_H
#define _ECB_BSP_H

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
ecb_bsp_selftest (void);

/**
  * @brief  Prepare the first counter block of the live part.
  * @param  None.
  * @retval None.
  */
void
ecb_bsp_open (void);

/**
  * @brief  One block per second in counter mode: the ciphertext is the key stream of the block.
  * @param  None.
  * @retval None.
  */
void
ecb_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _ECB_BSP_H */

/* END OF FILE ************************************************************************************/
