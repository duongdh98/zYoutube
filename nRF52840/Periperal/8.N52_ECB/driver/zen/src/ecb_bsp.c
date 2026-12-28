/**
  **************************************************************************************************
  * @file   ecb_bsp.c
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

/* Includes --------------------------------------------------------------------------------------*/

/* Global configuration. */
#include "zcfg.h"

/* BSP. */
#include "delay_bsp.h"
#include "led_bsp.h"
#include "ecb_bsp.h"

/* SDK log. */
#define NRF_LOG_MODULE_NAME ecb
#include "nrf_log.h"
NRF_LOG_MODULE_REGISTER();

/* Private data types ----------------------------------------------------------------------------*/

/* Table 40: KEY @0, CLEARTEXT @16, CIPHERTEXT @32 -> 48 bytes, in Data RAM */
typedef struct
{
    uint8_t key[16];
    uint8_t cleartext[16];
    uint8_t ciphertext[16];
} ecb_data_t;
_Static_assert(sizeof(ecb_data_t) == 48, "ECB data structure is 48 bytes");

/* Private variables -----------------------------------------------------------------------------*/

static ecb_data_t ecb __attribute__((aligned(4)));

/* FIPS-197 Appendix C.1 (outside the PS) */
static const uint8_t k_key[16]   = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                                     0x08, 0x09, 0x0a, 0x0b, 0x0c, 0x0d, 0x0e, 0x0f };
static const uint8_t k_plain[16] = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                     0x88, 0x99, 0xaa, 0xbb, 0xcc, 0xdd, 0xee, 0xff };
static const uint8_t k_ciph[16]  = { 0x69, 0xc4, 0xe0, 0xd8, 0x6a, 0x7b, 0x04, 0x30,
                                     0xd8, 0xcd, 0xb7, 0x80, 0x70, 0xb4, 0xc5, 0x5a };

/* CCM config for test 4 (Table 26 of episode 5): 33 bytes, test values */
static uint8_t ccm_cfg[33] __attribute__((aligned(4)));
static uint8_t ccm_scratch[43] __attribute__((aligned(4)));
static volatile uint32_t r_t_end, r_stop_err, r_busy_err, r_ints;

/* Private function prototypes -------------------------------------------------------------------*/

static int ecb_run (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
ecb_bsp_selftest (void)
{
    /* 1. Known-answer test: 16 bytes in, 16 bytes out at offset 32 */
    memcpy(ecb.key, k_key, 16); /* flash -> RAM copy */
    memcpy(ecb.cleartext, k_plain, 16);
    memset(ecb.ciphertext, 0, 16);
    if (!ecb_run())
    {
        return 1;
    }
    if (memcmp(ecb.ciphertext, k_ciph, 16) != 0)
    {
        return 1;
    }
    if (memcmp(ecb.key, k_key, 16) != 0 || memcmp(ecb.cleartext, k_plain, 16) != 0)
    {
        return 1;
    }

    /* 2. Encrypt only: feeding the ciphertext back does NOT give the plaintext (Intro) */
    memcpy(ecb.cleartext, k_ciph, 16);
    if (!ecb_run())
    {
        return 2;
    }
    if (memcmp(ecb.ciphertext, k_plain, 16) == 0)
    {
        return 2;
    }

    /* 3. STOPECB right after STARTECB -> ERRORECB (p.143). If the block already
          finished (ENDECB), the test is inconclusive, not failed: see section 7. */
    memcpy(ecb.cleartext, k_plain, 16);
    NRF_ECB->ECBDATAPTR      = (uint32_t)&ecb;
    NRF_ECB->EVENTS_ENDECB   = 0;
    NRF_ECB->EVENTS_ERRORECB = 0;
    NRF_ECB->TASKS_STARTECB  = 1;
    NRF_ECB->TASKS_STOPECB   = 1;
    delay_bsp_us(125u);
    r_stop_err = NRF_ECB->EVENTS_ERRORECB; /* expect 1 */

    /* 4. AES core busy with CCM key-stream generation -> STARTECB gives ERRORECB (p.143) */
    memset(ccm_cfg, 0x5A, sizeof ccm_cfg);
    NRF_CCM->ENABLE          = CCM_ENABLE_ENABLE_Enabled << CCM_ENABLE_ENABLE_Pos;
    NRF_CCM->MODE            = CCM_MODE_MODE_Encryption << CCM_MODE_MODE_Pos;
    NRF_CCM->CNFPTR          = (uint32_t)ccm_cfg;
    NRF_CCM->SCRATCHPTR      = (uint32_t)ccm_scratch;
    NRF_CCM->SHORTS          = 0;
    NRF_CCM->EVENTS_ENDKSGEN = 0;
    NRF_ECB->EVENTS_ENDECB   = 0;
    NRF_ECB->EVENTS_ERRORECB = 0;
    NRF_CCM->TASKS_KSGEN     = 1;
    NRF_ECB->TASKS_STARTECB  = 1; /* core busy */
    while (NRF_ECB->EVENTS_ENDECB == 0 && NRF_ECB->EVENTS_ERRORECB == 0)
    {
    }
    r_busy_err = NRF_ECB->EVENTS_ERRORECB; /* expect 1 */
    while (NRF_CCM->EVENTS_ENDKSGEN == 0)
    {
    }
    NRF_CCM->ENABLE = CCM_ENABLE_ENABLE_Disabled << CCM_ENABLE_ENABLE_Pos;

    /* 5. After an error, simply try again: now ENDECB and the right answer */
    memcpy(ecb.cleartext, k_plain, 16);
    int ok = 0;
    for (int tries = 0; tries < 10 && !ok; tries++)
    {
        ok = ecb_run();
    }
    if (!ok || memcmp(ecb.ciphertext, k_ciph, 16) != 0)
    {
        return 5;
    }

    /* 6. Interrupt 14 from ENDECB (p.144-145) */
    r_ints            = 0;
    NRF_ECB->INTENSET = ECB_INTENSET_ENDECB_Msk | ECB_INTENSET_ERRORECB_Msk;
    NVIC_ClearPendingIRQ(ECB_IRQn);
    NVIC_EnableIRQ(ECB_IRQn);
    NRF_ECB->EVENTS_ENDECB   = 0;
    NRF_ECB->EVENTS_ERRORECB = 0;
    NRF_ECB->TASKS_STARTECB  = 1;
    for (volatile int i = 0; i < 10000 && r_ints == 0; i++)
    {
    }
    NVIC_DisableIRQ(ECB_IRQn);
    NRF_ECB->INTENCLR = ECB_INTENCLR_ENDECB_Msk | ECB_INTENCLR_ERRORECB_Msk;
    if ((r_ints & 1u) == 0)
    {
        return 6;
    }

    NRF_LOG_INFO("ERRORECB after STOPECB %u, with the CCM running %u", r_stop_err, r_busy_err);

    /* 3 and 4 checked last so a timing surprise does not hide 5 and 6 */
    if (r_stop_err != 1u)
    {
        return 3;
    }
    if (r_busy_err != 1u)
    {
        return 4;
    }
    return 0;
}

/**
  * @brief  Prepare the first counter block of the live part.
  * @param  None.
  * @retval None.
  */
void
ecb_bsp_open (void)
{
    memcpy(ecb.key, k_key, 16);
    memset(ecb.cleartext, 0, 16);
}

/**
  * @brief  One block per second in counter mode: the ciphertext is the key stream of the block.
  * @param  None.
  * @retval None.
  */
void
ecb_bsp_process (void)
{
    ecb.cleartext[15]++;
    if (ecb_run())
    {
        NRF_LOG_INFO("counter %3u -> %02X %02X %02X %02X ...", ecb.cleartext[15], ecb.ciphertext[0],
                     ecb.ciphertext[1], ecb.ciphertext[2], ecb.ciphertext[3]);
    }
    led_bsp_toggle(LED_HEARTBEAT);
    delay_bsp_ms(1000u);
}

/**
  * @brief  Note which event raised the interrupt.
  * @param  None.
  * @retval None.
  */
void
ECB_IRQHandler (void)
{
    if (NRF_ECB->EVENTS_ENDECB)
    {
        NRF_ECB->EVENTS_ENDECB = 0;
        r_ints |= 1u;
    }
    if (NRF_ECB->EVENTS_ERRORECB)
    {
        NRF_ECB->EVENTS_ERRORECB = 0;
        r_ints |= 2u;
    }
    (void)NRF_ECB->EVENTS_ERRORECB; /* p.101: read back */
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief  Encrypt the block of the ECB data structure.
  * @param  None.
  * @retval 1: ENDECB, 0: ERRORECB.
  */
static int
ecb_run (void)
{
    NRF_ECB->ECBDATAPTR      = (uint32_t)&ecb; /* before STARTECB */
    NRF_ECB->EVENTS_ENDECB   = 0;
    NRF_ECB->EVENTS_ERRORECB = 0;
    NRF_ECB->TASKS_STARTECB  = 1;
    while (NRF_ECB->EVENTS_ENDECB == 0 && NRF_ECB->EVENTS_ERRORECB == 0)
    {
    }
    return NRF_ECB->EVENTS_ENDECB != 0;
}

/* END OF FILE ************************************************************************************/
