/**
  **************************************************************************************************
  * @file   comp_bsp.c
  * @brief  Episode 6 - COMP. Single-ended and differential comparison, UP / DOWN events, then the
  *         LED follows the input.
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
#include "comp_bsp.h"

/* SDK log. */
#define NRF_LOG_MODULE_NAME comp
#include "nrf_log.h"
NRF_LOG_MODULE_REGISTER();

/* Private macros --------------------------------------------------------------------------------*/

#define DRV_P 0u /* P1.00 -> 1 kOhm -> P0.02 (AIN0, VIN+) */
#define DRV_N 4u /* P1.04 -> 1 kOhm -> P0.29 (AIN5, VIN- diff) */

/* Private data types ----------------------------------------------------------------------------*/

typedef struct
{
    uint32_t refsel_reset; /* expect 4 (VDD), p.133 */
    uint32_t se_low;       /* expect 0 Below */
    uint32_t stale;        /* RESULT read without SAMPLE: expect 0 */
    uint32_t up, cross_up; /* expect 1, 1 */
    uint32_t se_high;      /* expect 1 Above */
    uint32_t down;         /* expect 1 */
    uint32_t diff_above;   /* expect 1 (READY_SAMPLE shortcut) */
    uint32_t diff_below;   /* expect 0 */
} comp_report_t;

/* Private variables -----------------------------------------------------------------------------*/

static volatile comp_report_t rep;

/* Private function prototypes -------------------------------------------------------------------*/

static void drive (uint32_t pin, int high);
static void comp_clear_events (void);
static void comp_start (void);
static void comp_stop (void);
static uint32_t comp_sample (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
comp_bsp_selftest (void)
{
    rep.refsel_reset = NRF_COMP->REFSEL;

    NRF_P1->DIRSET = (1u << DRV_P) | (1u << DRV_N);
    drive(DRV_P, 0);
    drive(DRV_N, 0);

    /* 1. Single-ended: VREF 1.2 V, VUP 0.90 V, VDOWN 0.75 V (p.126, p.134) */
    NRF_COMP->PSEL   = COMP_PSEL_PSEL_AnalogInput0;
    NRF_COMP->REFSEL = COMP_REFSEL_REFSEL_Int1V2;
    NRF_COMP->TH     = (47u << COMP_TH_THUP_Pos) | (39u << COMP_TH_THDOWN_Pos);
    NRF_COMP->MODE   = (COMP_MODE_MAIN_SE << COMP_MODE_MAIN_Pos)
                     | (COMP_MODE_SP_Low << COMP_MODE_SP_Pos);
    NRF_COMP->HYST   = COMP_HYST_HYST_Hyst50mV; /* ignored in SE (Scene 6) */
    comp_start();

    rep.se_low = comp_sample(); /* VIN+ = 0 V */
    comp_clear_events();
    drive(DRV_P, 1);
    delay_bsp_us(50);                /* VIN+ = VDD */
    rep.stale    = NRF_COMP->RESULT; /* no SAMPLE (Scene 9) */
    rep.up       = NRF_COMP->EVENTS_UP;
    rep.cross_up = NRF_COMP->EVENTS_CROSS;
    rep.se_high  = comp_sample();
    comp_clear_events();
    drive(DRV_P, 0);
    delay_bsp_us(50);
    rep.down = NRF_COMP->EVENTS_DOWN;
    comp_stop();

    /* 2. Differential: VIN- = AIN5, HYST on, sample at READY (p.125, p.130) */
    NRF_COMP->EXTREFSEL = COMP_EXTREFSEL_EXTREFSEL_AnalogReference5;
    NRF_COMP->MODE      = (COMP_MODE_MAIN_Diff << COMP_MODE_MAIN_Pos)
                        | (COMP_MODE_SP_Normal << COMP_MODE_SP_Pos);
    NRF_COMP->HYST      = COMP_HYST_HYST_Hyst50mV;
    NRF_COMP->SHORTS    = COMP_SHORTS_READY_SAMPLE_Msk;
    drive(DRV_P, 1);
    drive(DRV_N, 0);
    comp_start();
    rep.diff_above = NRF_COMP->RESULT;
    drive(DRV_P, 0);
    drive(DRV_N, 1);
    delay_bsp_us(50);
    rep.diff_below = comp_sample();
    comp_stop();
    NRF_COMP->SHORTS = 0;
    drive(DRV_N, 0);

    NRF_LOG_INFO("SE low %u, high %u, RESULT without SAMPLE %u", rep.se_low, rep.se_high,
                 rep.stale);
    NRF_LOG_INFO("UP %u, CROSS %u, DOWN %u, diff above %u, below %u", rep.up, rep.cross_up,
                 rep.down, rep.diff_above, rep.diff_below);

    /* rep.stale is reported, not judged: PS only says "decision point SAMPLE" */
    if (rep.refsel_reset != 4u)
    {
        return 1;
    }
    if (rep.se_low != 0u)
    {
        return 2;
    }
    if (rep.up != 1u || rep.cross_up != 1u)
    {
        return 3;
    }
    if (rep.se_high != 1u)
    {
        return 4;
    }
    if (rep.down != 1u)
    {
        return 5;
    }
    if (rep.diff_above != 1u || rep.diff_below != 0u)
    {
        return 6;
    }

    return 0;
}

/**
  * @brief  Live mode (Scene 10): UP and DOWN interrupts drive the LED, the test pin is released.
  * @param  None.
  * @retval None.
  */
void
comp_bsp_open (void)
{
    NRF_COMP->PSEL     = COMP_PSEL_PSEL_AnalogInput0;
    NRF_COMP->REFSEL   = COMP_REFSEL_REFSEL_Int1V2;
    NRF_COMP->TH       = (47u << COMP_TH_THUP_Pos) | (39u << COMP_TH_THDOWN_Pos);
    NRF_COMP->MODE     = (COMP_MODE_MAIN_SE << COMP_MODE_MAIN_Pos)
                       | (COMP_MODE_SP_Low << COMP_MODE_SP_Pos);
    NRF_COMP->ENABLE   = COMP_ENABLE_ENABLE_Enabled;
    NRF_COMP->INTENSET = COMP_INTENSET_UP_Msk | COMP_INTENSET_DOWN_Msk;
    NVIC_EnableIRQ(COMP_LPCOMP_IRQn);
    NRF_COMP->TASKS_START = 1;

    /* Now move P1.00 by hand, or put a potentiometer on P0.02. */
    NRF_P1->DIRCLR = 1u << DRV_P;
}

/**
  * @brief  The CPU sleeps, the COMP interrupt does the work.
  * @param  None.
  * @retval None.
  */
void
comp_bsp_process (void)
{
    __WFE();
}

/**
  * @brief  LED follows the "tank" (Scene 10): on when the input goes up, off when it goes down.
  * @param  None.
  * @retval None.
  */
void
COMP_LPCOMP_IRQHandler (void)
{
    if (NRF_COMP->EVENTS_UP)
    {
        NRF_COMP->EVENTS_UP = 0;
        led_bsp_on(LED_HEARTBEAT);
    }
    if (NRF_COMP->EVENTS_DOWN)
    {
        NRF_COMP->EVENTS_DOWN = 0;
        led_bsp_off(LED_HEARTBEAT);
    }
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief      Drive one of the two test pins of port 1.
  * @param[in]  pin: DRV_P or DRV_N.
  * @param[in]  high: 1: high level, 0: low level.
  * @retval     None.
  */
static void
drive (uint32_t pin, int high)
{
    if (high)
    {
        NRF_P1->OUTSET = 1u << pin;
    }
    else
    {
        NRF_P1->OUTCLR = 1u << pin;
    }
}

/**
  * @brief  Clear the four events of the COMP.
  * @param  None.
  * @retval None.
  */
static void
comp_clear_events (void)
{
    NRF_COMP->EVENTS_READY = 0;
    NRF_COMP->EVENTS_DOWN  = 0;
    NRF_COMP->EVENTS_UP    = 0;
    NRF_COMP->EVENTS_CROSS = 0;
}

/**
  * @brief  Enable the COMP and wait for READY. The configuration must be done before.
  * @param  None.
  * @retval None.
  */
static void
comp_start (void)
{
    comp_clear_events();
    NRF_COMP->ENABLE      = COMP_ENABLE_ENABLE_Enabled; /* 2 (p.132) */
    NRF_COMP->TASKS_START = 1;
    /* p.124 */
    while (NRF_COMP->EVENTS_READY == 0)
    {
    }
    NRF_COMP->EVENTS_READY = 0;
    delay_bsp_us(2); /* let a READY_SAMPLE shortcut finish */
}

/**
  * @brief  Stop, then disable the COMP.
  * @param  None.
  * @retval None.
  */
static void
comp_stop (void)
{
    NRF_COMP->TASKS_STOP = 1;
    NRF_COMP->ENABLE     = COMP_ENABLE_ENABLE_Disabled;
}

/**
  * @brief  Trigger SAMPLE, then read RESULT (p.124).
  * @param  None.
  * @retval 1: VIN+ is above the reference, 0: below.
  */
static uint32_t
comp_sample (void)
{
    NRF_COMP->TASKS_SAMPLE = 1; /* p.124 */
    delay_bsp_us(1);
    return NRF_COMP->RESULT; /* 1 = Above */
}

/* END OF FILE ************************************************************************************/
