/**
  **************************************************************************************************
  * @file   egu_bsp.c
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

/* Includes --------------------------------------------------------------------------------------*/

/* Global configuration. */
#include "zcfg.h"

/* BSP. */
#include "delay_bsp.h"
#include "led_bsp.h"
#include "egu_bsp.h"

/* SDK log. */
#define NRF_LOG_MODULE_NAME egu
#include "nrf_log.h"
NRF_LOG_MODULE_REGISTER();

/* Private variables -----------------------------------------------------------------------------*/

static volatile uint32_t low_runs;           /* runs of the low-priority handler */
static volatile uint32_t low_flags;          /* flags seen by the low handler */
static volatile uint32_t low_runs_in_urgent; /* low_runs seen inside urgent ISR */

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
egu_bsp_selftest (void)
{
    uint32_t fail_mask = 0u;

    NVIC_SetPriority(SWI1_EGU1_IRQn, 1); /* urgent */
    NVIC_SetPriority(SWI0_EGU0_IRQn, 6); /* lower floor */
    NVIC_ClearPendingIRQ(SWI1_EGU1_IRQn);
    NVIC_ClearPendingIRQ(SWI0_EGU0_IRQn);
    NVIC_EnableIRQ(SWI1_EGU1_IRQn);
    NVIC_EnableIRQ(SWI0_EGU0_IRQn);

    /* Test 1 (Scene 4): trigger with INTEN = 0 -> flag set, no interrupt */
    NRF_EGU0->INTENCLR         = 0xFFFFFFFFu;
    NRF_EGU0->TASKS_TRIGGER[3] = 1;
    delay_bsp_us(125u);
    if (NRF_EGU0->EVENTS_TRIGGERED[3] != 1 || low_runs != 0)
    {
        fail_mask |= 1u << 0;
    }
    NRF_EGU0->EVENTS_TRIGGERED[3] = 0;
    (void)NRF_EGU0->EVENTS_TRIGGERED[3];

    /* Test 2 (Scene 6): urgent ISR passes work to the low-priority EGU0 ISR */
    NRF_EGU0->INTENSET         = EGU_INTENSET_TRIGGERED0_Msk | EGU_INTENSET_TRIGGERED1_Msk
                               | EGU_INTENSET_TRIGGERED2_Msk;
    NRF_EGU1->INTENSET         = EGU_INTENSET_TRIGGERED0_Msk;
    NRF_EGU1->TASKS_TRIGGER[0] = 1; /* "urgent event" arrives */
    delay_bsp_us(125u);
    if (low_runs_in_urgent != 0 || low_runs != 1 || !(low_flags & 1u))
    {
        fail_mask |= 1u << 1;
    }

    /* Test 3 (Scene 7): three triggers before the handler runs -> one run */
    NVIC_DisableIRQ(SWI0_EGU0_IRQn);
    low_runs                   = 0;
    low_flags                  = 0;
    NRF_EGU0->TASKS_TRIGGER[1] = 1;
    NRF_EGU0->TASKS_TRIGGER[1] = 1;
    NRF_EGU0->TASKS_TRIGGER[1] = 1;
    uint32_t flag_value        = NRF_EGU0->EVENTS_TRIGGERED[1]; /* expect 1, not 3 */
    NVIC_EnableIRQ(SWI0_EGU0_IRQn);
    delay_bsp_us(125u);
    if (flag_value != 1 || low_runs != 1)
    {
        fail_mask |= 1u << 2;
    }

    /* Test 4 (Scene 8): PPI CH0: EGU2 TRIGGERED[0] -> EGU0 TRIGGER[2] */
    low_runs                   = 0;
    low_flags                  = 0;
    NRF_PPI->CH[0].EEP         = (uint32_t)&NRF_EGU2->EVENTS_TRIGGERED[0];
    NRF_PPI->CH[0].TEP         = (uint32_t)&NRF_EGU0->TASKS_TRIGGER[2];
    NRF_PPI->CHENSET           = PPI_CHENSET_CH0_Msk;
    NRF_EGU2->TASKS_TRIGGER[0] = 1; /* EGU2 has no INTEN: only the PPI sees it */
    delay_bsp_us(125u);
    if (low_runs != 1 || !(low_flags & (1u << 2)))
    {
        fail_mask |= 1u << 3;
    }
    NRF_PPI->CHENCLR              = PPI_CHENCLR_CH0_Msk;
    NRF_EGU2->EVENTS_TRIGGERED[0] = 0;

    /* Bit k of fail_mask is step k + 1: return the first one that failed. */
    return (0u == fail_mask) ? 0 : (int)(__CLZ(__RBIT(fail_mask)) + 1u);
}

/**
  * @brief  Start again from zero, the interrupts stay enabled.
  * @param  None.
  * @retval None.
  */
void
egu_bsp_open (void)
{
    low_runs  = 0;
    low_flags = 0;
}

/**
  * @brief  Twice a second: ring the urgent bell, EGU1 hands the work to EGU0.
  * @param  None.
  * @retval None.
  */
void
egu_bsp_process (void)
{
    NRF_EGU1->TASKS_TRIGGER[0] = 1;
    delay_bsp_ms(500u);
    led_bsp_toggle(LED_HEARTBEAT);
    NRF_LOG_INFO("low-priority handler ran %u times", low_runs);
}

/**
  * @brief  "Urgent" interrupt, EGU1 at high priority: it stands for any urgent ISR.
  * @param  None.
  * @retval None.
  */
void
SWI1_EGU1_IRQHandler (void)
{
    if (NRF_EGU1->EVENTS_TRIGGERED[0])
    {
        NRF_EGU1->EVENTS_TRIGGERED[0] = 0;
        (void)NRF_EGU1->EVENTS_TRIGGERED[0];
        low_runs_in_urgent         = low_runs; /* low handler must not have run yet */
        NRF_EGU0->TASKS_TRIGGER[0] = 1;        /* pass the long work down */
    }
}

/**
  * @brief  Low-priority worker, EGU0: look at the 16 flags (Scene 10).
  * @param  None.
  * @retval None.
  */
void
SWI0_EGU0_IRQHandler (void)
{
    low_runs++;
    for (int n = 0; n < 16; n++)
    {
        if (!NRF_EGU0->EVENTS_TRIGGERED[n])
        {
            continue;
        }
        NRF_EGU0->EVENTS_TRIGGERED[n] = 0;
        (void)NRF_EGU0->EVENTS_TRIGGERED[n];
        low_flags |= (1u << n);
    }
}

/* END OF FILE ************************************************************************************/
