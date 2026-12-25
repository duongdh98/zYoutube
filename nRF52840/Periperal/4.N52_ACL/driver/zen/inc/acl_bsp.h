/**
  **************************************************************************************************
  * @file   acl_bsp.h
  * @brief  Episode 4 - ACL. Lock one flash page against reads and one against writes, then watch
  *         the bus fault.
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _ACL_BSP_H
#define _ACL_BSP_H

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
acl_bsp_selftest (void);

/**
  * @brief  Nothing to set up: the locks stay closed until the next reset.
  * @param  None.
  * @retval None.
  */
void
acl_bsp_open (void);

/**
  * @brief  Every second: knock at the key page, the bus fault answers.
  * @param  None.
  * @retval None.
  */
void
acl_bsp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _ACL_BSP_H */

/* END OF FILE ************************************************************************************/
