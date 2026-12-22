/**
  **************************************************************************************************
  * @file   periph_bsp.c
  * @brief  Episode 2 - Peripheral interface. Tasks, events, shortcuts and interrupts, the same
  *         pattern in each peripheral, seen on TIMER1.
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
#include "periph_bsp.h"

/* SDK log. */
#define NRF_LOG_MODULE_NAME periph
#include "nrf_log.h"
NRF_LOG_MODULE_REGISTER();

/* Private macros --------------------------------------------------------------------------------*/

#define PERIPH_BLOCK 0x1000u /* each ID owns 4 kB of addresses */
#define TIMER1_ID    9u

/* Private variables -----------------------------------------------------------------------------*/

static volatile uint32_t irq_count;

/* Private function prototypes -------------------------------------------------------------------*/

static uint32_t timer1_count (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
periph_bsp_selftest (void)
{
    uint32_t stopped;
    uint32_t before;

    /* 1. ID, address and interrupt number are the same number */
    if (NRF_TIMER1_BASE != (0x40000000u + TIMER1_ID * PERIPH_BLOCK))
    {
        return 1;
    }
    if ((uint32_t)TIMER1_IRQn != TIMER1_ID)
    {
        return 1;
    }

    /* 2. SET and CLR registers: a 1 acts, a 0 changes nothing, both read back INTEN */
    NRF_TIMER1->INTENCLR = 0xFFFFFFFFu;
    NRF_TIMER1->INTENSET = TIMER_INTENSET_COMPARE0_Msk | TIMER_INTENSET_COMPARE1_Msk;
    NRF_TIMER1->INTENSET = 0u;
    NRF_TIMER1->INTENCLR = TIMER_INTENCLR_COMPARE1_Msk;
    if (NRF_TIMER1->INTENSET != TIMER_INTENSET_COMPARE0_Msk)
    {
        return 2;
    }
    NRF_TIMER1->INTENCLR = 0xFFFFFFFFu;

    /* 3. A task starts when 1 is written, writing 0 does nothing */
    NRF_TIMER1->TASKS_STOP        = 1;
    NRF_TIMER1->MODE              = TIMER_MODE_MODE_Timer;
    NRF_TIMER1->BITMODE           = TIMER_BITMODE_BITMODE_32Bit;
    NRF_TIMER1->PRESCALER         = 4; /* 16 MHz / 2^4 = 1 MHz */
    NRF_TIMER1->SHORTS            = 0;
    NRF_TIMER1->CC[0]             = 1000u;
    NRF_TIMER1->TASKS_CLEAR       = 1;
    NRF_TIMER1->EVENTS_COMPARE[0] = 0;
    NRF_TIMER1->TASKS_START       = 0;
    delay_bsp_us(100u);
    stopped                 = timer1_count();
    NRF_TIMER1->TASKS_START = 1;
    delay_bsp_us(100u);
    if (stopped != 0u || timer1_count() == 0u)
    {
        return 3;
    }

    /* 4. An event stays at 1 until the software writes 0 */
    delay_bsp_us(1500u);
    if (NRF_TIMER1->EVENTS_COMPARE[0] != 1u)
    {
        return 4;
    }
    delay_bsp_us(500u);
    if (NRF_TIMER1->EVENTS_COMPARE[0] != 1u)
    {
        return 4;
    }
    NRF_TIMER1->EVENTS_COMPARE[0] = 0;
    if (NRF_TIMER1->EVENTS_COMPARE[0] != 0u)
    {
        return 4;
    }

    /* 5. Shortcut: COMPARE[0] triggers CLEAR inside the timer, the counter never passes 1000 */
    before                  = timer1_count();
    NRF_TIMER1->SHORTS      = TIMER_SHORTS_COMPARE0_CLEAR_Msk;
    NRF_TIMER1->TASKS_CLEAR = 1;
    delay_bsp_us(3500u);
    NRF_LOG_INFO("counter without shortcut %u, with shortcut %u", before, timer1_count());
    if (before <= 1000u || timer1_count() > 1000u)
    {
        return 5;
    }

    /* 6. Interrupt: one per event, not a second one for an event already cleared */
    irq_count                     = 0u;
    NRF_TIMER1->TASKS_CLEAR       = 1;
    NRF_TIMER1->EVENTS_COMPARE[0] = 0;
    (void)NRF_TIMER1->EVENTS_COMPARE[0];
    NVIC_ClearPendingIRQ(TIMER1_IRQn);
    NRF_TIMER1->INTENSET = TIMER_INTENSET_COMPARE0_Msk;
    NVIC_EnableIRQ(TIMER1_IRQn);
    delay_bsp_us(4500u);
    NVIC_DisableIRQ(TIMER1_IRQn);
    led_bsp_off(LED_HEARTBEAT);
    NRF_LOG_INFO("%u interrupts in 4.5 ms, expect 4", irq_count);
    if (irq_count != 4u)
    {
        return 6;
    }

    return 0;
}

/**
  * @brief  The example of the video: COMPARE[0] every 500 000 us, the interrupt toggles the LED.
  * @param  None.
  * @retval None.
  */
void
periph_bsp_open (void)
{
    NRF_TIMER1->TASKS_STOP        = 1;
    NRF_TIMER1->TASKS_CLEAR       = 1;
    NRF_TIMER1->CC[0]             = 500000u;
    NRF_TIMER1->SHORTS            = TIMER_SHORTS_COMPARE0_CLEAR_Msk;
    NRF_TIMER1->EVENTS_COMPARE[0] = 0;
    NRF_TIMER1->INTENSET          = TIMER_INTENSET_COMPARE0_Msk;
    NVIC_ClearPendingIRQ(TIMER1_IRQn);
    NVIC_EnableIRQ(TIMER1_IRQn);
    NRF_TIMER1->TASKS_START = 1;
}

/**
  * @brief  The CPU sleeps between two interrupts.
  * @param  None.
  * @retval None.
  */
void
periph_bsp_process (void)
{
    __WFE();
}

/**
  * @brief  COMPARE[0] of TIMER1: clear the event, read it back, toggle the LED.
  * @param  None.
  * @retval None.
  */
void
TIMER1_IRQHandler (void)
{
    if (NRF_TIMER1->EVENTS_COMPARE[0])
    {
        NRF_TIMER1->EVENTS_COMPARE[0] = 0;
        (void)NRF_TIMER1->EVENTS_COMPARE[0]; /* the clear has arrived before we leave */
        irq_count = irq_count + 1u;
        led_bsp_toggle(LED_HEARTBEAT);
    }
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief  Capture, then read: COUNTER has no register of its own.
  * @param  None.
  * @retval Value of the counter.
  */
static uint32_t
timer1_count (void)
{
    NRF_TIMER1->TASKS_CAPTURE[1] = 1;
    return NRF_TIMER1->CC[1];
}

/* END OF FILE ************************************************************************************/
