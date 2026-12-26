/**
  **************************************************************************************************
  * @file   ccm_bsp.c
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

/* Includes --------------------------------------------------------------------------------------*/

/* Global configuration. */
#include "zcfg.h"

/* BSP. */
#include "delay_bsp.h"
#include "led_bsp.h"
#include "ccm_bsp.h"

/* SDK log. */
#define NRF_LOG_MODULE_NAME ccm
#include "nrf_log.h"
NRF_LOG_MODULE_REGISTER();

/* Private data types ----------------------------------------------------------------------------*/

typedef struct __attribute__((packed))
{
    uint8_t key[16];    /* 0 : AES-128 key (test value) */
    uint8_t counter[8]; /* 16: 39-bit packet counter, LSO first */
    uint8_t direction;  /* 24: bit 0 */
    uint8_t iv[8];      /* 25: IV (test value) */
} ccm_cfg_t;            /* 33 bytes, Table 26 */

/* Private variables -----------------------------------------------------------------------------*/

static ccm_cfg_t ccm_cfg;   /* Data RAM */
static uint8_t scratch[43]; /* Default: 43 bytes */
static uint8_t plain[3 + 27], sealed[3 + 27 + 4], back[3 + 27];

/* Private function prototypes -------------------------------------------------------------------*/

static void ccm_run (uint32_t mode, void* in, void* out);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
ccm_bsp_selftest (void)
{
    uint32_t mode_at_reset = NRF_CCM->MODE; /* expect 1 (Decryption) */
    plain[0]               = 0x00;
    plain[1]               = 4;
    plain[2]               = 0;
    memcpy(&plain[3], "LOCK", 4);
    NRF_CCM->ENABLE = CCM_ENABLE_ENABLE_Enabled;

    ccm_run(CCM_MODE_MODE_Encryption, plain, sealed); /* sealed[1] == 8 */
    ccm_run(CCM_MODE_MODE_Decryption, sealed, back);  /* back[1] == 4 */
    uint32_t pass  = NRF_CCM->MICSTATUS;              /* expect 1 */
    int round_trip = (sealed[1] == 8u) && (back[1] == 4u) && (memcmp(&back[3], "LOCK", 4) == 0);

    sealed[3] ^= 0x01; /* flip one bit */
    memset(back, 0xAA, sizeof back);
    ccm_run(CCM_MODE_MODE_Decryption, sealed, back);
    uint32_t fail = NRF_CCM->MICSTATUS; /* expect 0 */
    /* back[]: was OUTPTR written on a failed MIC? (Scene 7, not stated in PS) */

    ccm_run(CCM_MODE_MODE_Decryption, plain, back); /* L = 4: MIC error */
    uint32_t short_pkt = NRF_CCM->MICSTATUS;        /* expect 0 (Scene 5) */

    NRF_CCM->ENABLE = CCM_ENABLE_ENABLE_Disabled;

    NRF_LOG_INFO("MODE at reset %u, MICSTATUS ok %u, bad %u, short %u", mode_at_reset, pass, fail,
                 short_pkt);

    if (mode_at_reset != 1u)
    {
        return 1;
    }
    if (!round_trip)
    {
        return 2;
    }
    if (pass != 1u)
    {
        return 3;
    }
    if (fail != 0u)
    {
        return 4;
    }
    if (short_pkt != 0u)
    {
        return 5;
    }

    return 0;
}

/**
  * @brief  Enable the CCM for the live part.
  * @param  None.
  * @retval None.
  */
void
ccm_bsp_open (void)
{
    NRF_CCM->ENABLE = CCM_ENABLE_ENABLE_Enabled;
}

/**
  * @brief  One packet per second: the counter moves on, so the same text gives another ciphertext.
  * @param  None.
  * @retval None.
  */
void
ccm_bsp_process (void)
{
    ccm_cfg.counter[0]++; /* never reuse a counter with the same key */
    ccm_run(CCM_MODE_MODE_Encryption, plain, sealed);
    ccm_run(CCM_MODE_MODE_Decryption, sealed, back);

    NRF_LOG_INFO("counter %3u, sealed %02X %02X %02X %02X, MICSTATUS %u", ccm_cfg.counter[0],
                 sealed[3], sealed[4], sealed[5], sealed[6], NRF_CCM->MICSTATUS);
    led_bsp_toggle(LED_HEARTBEAT);
    delay_bsp_ms(1000u);
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief      Run one key-stream generation followed by the encryption or the decryption (shortcut
  *             ENDKSGEN to CRYPT).
  * @param[in]  mode: CCM_MODE_MODE_Encryption or CCM_MODE_MODE_Decryption.
  * @param[in]  in: packet to process, in Data RAM.
  * @param[in]  out: result, in Data RAM.
  * @retval     None.
  */
static void
ccm_run (uint32_t mode, void* in, void* out)
{
    NRF_CCM->MODE            = mode; /* before KSGEN */
    NRF_CCM->CNFPTR          = (uint32_t)&ccm_cfg;
    NRF_CCM->SCRATCHPTR      = (uint32_t)scratch;
    NRF_CCM->INPTR           = (uint32_t)in;
    NRF_CCM->OUTPTR          = (uint32_t)out;
    NRF_CCM->SHORTS          = CCM_SHORTS_ENDKSGEN_CRYPT_Msk;
    NRF_CCM->EVENTS_ENDKSGEN = 0;
    NRF_CCM->EVENTS_ENDCRYPT = 0;
    NRF_CCM->TASKS_KSGEN     = 1;
    while (NRF_CCM->EVENTS_ENDCRYPT == 0)
    {
    }
}

/* END OF FILE ************************************************************************************/
