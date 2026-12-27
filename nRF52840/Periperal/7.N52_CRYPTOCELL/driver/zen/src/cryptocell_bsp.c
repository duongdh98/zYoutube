/**
  **************************************************************************************************
  * @file   cryptocell_bsp.c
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

/* Includes --------------------------------------------------------------------------------------*/

/* Global configuration. */
#include "zcfg.h"

/* BSP. */
#include "delay_bsp.h"
#include "led_bsp.h"
#include "cryptocell_bsp.h"

/* SDK log. */
#define NRF_LOG_MODULE_NAME cryptocell
#include "nrf_log.h"
NRF_LOG_MODULE_REGISTER();

/* Private variables -----------------------------------------------------------------------------*/

/* TEST VALUE ONLY (bits 31:0 in word 0 ... bits 127:96 in word 3) */
static const uint32_t kdr_test[4] = { 0x03020100u, 0x07060504u, 0x0B0A0908u, 0x0F0E0D0Cu };

/* Results kept in RAM so a debugger (if any) or a later UART print can see them */
static volatile uint32_t r_lcs_reset, r_kdr_reset, r_lcs_debug, r_lcs_again;
static volatile uint32_t r_kdr_after, r_sel, r_lock, r_kdr_after_off;

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
cryptocell_bsp_selftest (void)
{
    NRF_CRYPTOCELL->ENABLE = CRYPTOCELL_ENABLE_ENABLE_Enabled << CRYPTOCELL_ENABLE_ENABLE_Pos;

    /* 1. After reset: LCS = Secure (2), LCS_IS_VALID = Invalid -> 0x00000002 (p.142) */
    r_lcs_reset = NRF_CC_HOST_RGF->HOST_IOT_LCS;
    if (r_lcs_reset != 0x00000002u)
    {
        return 1;
    }

    /* 2. AO domain erased by reset: K_DR not retained -> KDR0 reads 0 (p.136, p.141) */
    r_kdr_reset = NRF_CC_HOST_RGF->HOST_IOT_KDR0;
    if (r_kdr_reset != 0u)
    {
        return 2;
    }

    /* 3. Write LCS = Debug (0): LCS_IS_VALID -> Valid, register -> 0x00000100 (p.137, p.142) */
    NRF_CC_HOST_RGF->HOST_IOT_LCS = CC_HOST_RGF_HOST_IOT_LCS_LCS_Debug
                                 << CC_HOST_RGF_HOST_IOT_LCS_LCS_Pos;
    r_lcs_debug                   = NRF_CC_HOST_RGF->HOST_IOT_LCS;
    if ((r_lcs_debug & CC_HOST_RGF_HOST_IOT_LCS_LCS_IS_VALID_Msk) == 0u)
    {
        return 3;
    }
    if ((r_lcs_debug & CC_HOST_RGF_HOST_IOT_LCS_LCS_Msk)
        != (CC_HOST_RGF_HOST_IOT_LCS_LCS_Debug << CC_HOST_RGF_HOST_IOT_LCS_LCS_Pos))
    {
        return 3;
    }

    /* 4. LCS is write-once per reset: a second write (Secure) is ignored (p.142) */
    NRF_CC_HOST_RGF->HOST_IOT_LCS = CC_HOST_RGF_HOST_IOT_LCS_LCS_Secure
                                 << CC_HOST_RGF_HOST_IOT_LCS_LCS_Pos;
    r_lcs_again                   = NRF_CC_HOST_RGF->HOST_IOT_LCS;
    if (r_lcs_again != r_lcs_debug)
    {
        return 4;
    }

    /* 5. Write K_DR, read-back of KDR0 -> 1 (retained), never the key (p.137, p.141) */
    NRF_CC_HOST_RGF->HOST_IOT_KDR0 = kdr_test[0];
    NRF_CC_HOST_RGF->HOST_IOT_KDR1 = kdr_test[1];
    NRF_CC_HOST_RGF->HOST_IOT_KDR2 = kdr_test[2];
    NRF_CC_HOST_RGF->HOST_IOT_KDR3 = kdr_test[3];
    for (uint32_t t = 0; t < 100000u && NRF_CC_HOST_RGF->HOST_IOT_KDR0 != 1u; t++)
    {
    }
    r_kdr_after = NRF_CC_HOST_RGF->HOST_IOT_KDR0;
    if (r_kdr_after != 1u)
    {
        return 5;
    }

    /* 6. Select K_DR for the AES engine (p.140) */
    NRF_CC_HOST_RGF->HOST_CRYPTOKEY_SEL = CC_HOST_RGF_HOST_CRYPTOKEY_SEL_HOST_CRYPTOKEY_SEL_K_DR
                                       << CC_HOST_RGF_HOST_CRYPTOKEY_SEL_HOST_CRYPTOKEY_SEL_Pos;
    r_sel                               = NRF_CC_HOST_RGF->HOST_CRYPTOKEY_SEL;
    if (r_sel != 0u)
    {
        return 6;
    }

    /* 7. Lock K_PRTL until next (power-on) reset; reads back 1 (p.140) */
    NRF_CC_HOST_RGF
        ->HOST_IOT_KPRTL_LOCK = CC_HOST_RGF_HOST_IOT_KPRTL_LOCK_HOST_IOT_KPRTL_LOCK_Enabled
                             << CC_HOST_RGF_HOST_IOT_KPRTL_LOCK_HOST_IOT_KPRTL_LOCK_Pos;
    r_lock                    = NRF_CC_HOST_RGF->HOST_IOT_KPRTL_LOCK;
    if ((r_lock & CC_HOST_RGF_HOST_IOT_KPRTL_LOCK_HOST_IOT_KPRTL_LOCK_Msk) == 0u)
    {
        return 7;
    }

    /* 8. AO keeps K_DR while CRYPTOCELL is disabled (p.136): off, on, KDR0 still 1 */
    NRF_CRYPTOCELL->ENABLE = CRYPTOCELL_ENABLE_ENABLE_Disabled << CRYPTOCELL_ENABLE_ENABLE_Pos;
    delay_bsp_ms(10);
    NRF_CRYPTOCELL->ENABLE = CRYPTOCELL_ENABLE_ENABLE_Enabled << CRYPTOCELL_ENABLE_ENABLE_Pos;
    r_kdr_after_off        = NRF_CC_HOST_RGF->HOST_IOT_KDR0;
    if (r_kdr_after_off != 1u)
    {
        return 8;
    }

    /* crypto operations would go here: SDK library (not part of this test) */

    NRF_CRYPTOCELL->ENABLE = CRYPTOCELL_ENABLE_ENABLE_Disabled << CRYPTOCELL_ENABLE_ENABLE_Pos;
    NRF_LOG_INFO("LCS reset 0x%X, debug 0x%X, second write 0x%X", r_lcs_reset, r_lcs_debug,
                 r_lcs_again);
    NRF_LOG_INFO("KDR0 reset %u, written %u, after off/on %u", r_kdr_reset, r_kdr_after,
                 r_kdr_after_off);
    NRF_LOG_INFO("KEY_SEL %u, KPRTL_LOCK %u", r_sel, r_lock);

    return 0;
}

/**
  * @brief  Nothing to set up, the episode is fully covered by the self-test.
  * @param  None.
  * @retval None.
  */
void
cryptocell_bsp_open (void)
{
    /* No live part: the self-test leaves the peripheral disabled. */
}

/**
  * @brief  One pass of the main loop: LED heartbeat, the peripheral is no longer used.
  * @param  None.
  * @retval None.
  */
void
cryptocell_bsp_process (void)
{
    /* Nothing left to do with the peripheral: heartbeat. */
    led_bsp_toggle(LED_HEARTBEAT);
    delay_bsp_ms(500u);
}

/* END OF FILE ************************************************************************************/
