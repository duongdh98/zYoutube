/**
  **************************************************************************************************
  * @file   zapp.c
  * @brief  Starting point of this example (bare-metal, no RTOS).
  *         zapp_open() once, then zapp_process() forever, both called from main().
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

/* Global */
#include "zcfg.h"

/* Application. */
#include "zapp.h"

/* Middle */
#include "led.h"

/* BSP. */
#include "delay_bsp.h"
#include "cryptocell_bsp.h"

/* SDK log. */
#define NRF_LOG_MODULE_NAME zapp
#include "nrf_log.h"
#include "nrf_log_ctrl.h"
#include "nrf_log_default_backends.h"
NRF_LOG_MODULE_REGISTER();

/* Private macros --------------------------------------------------------------------------------*/

#define ZAPP_REPORT_ROUNDS                  3u      /* A failure is shown 3 times on the LED */

/* Private function prototypes -------------------------------------------------------------------*/

static void zapp_report (int step);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Open the board, run the self-test of the episode, show the result (RTT and LED), then
  *         set up the live part. Call once from main() before the main loop.
  * @param  None.
  * @retval None.
  */
void
zapp_open (void)
{
    int step;

    /* Log over SEGGER RTT (channel 0), nrf_log of the SDK. */
    if (NRF_SUCCESS == NRF_LOG_INIT(NULL))
    {
        NRF_LOG_DEFAULT_BACKENDS_INIT();
    }
    NRF_LOG_INFO("%s", ZAPP_NAME);

    delay_bsp_open();
    led_open();

    /* Self-test of the episode, 0: all the steps passed. */
    step = cryptocell_bsp_selftest();
    if (0 == step)
    {
        NRF_LOG_INFO("self-test passed");
    }
    else
    {
        NRF_LOG_ERROR("self-test FAILED at step %d", step);
    }
    zapp_report(step);

    /* Live part of the episode. */
    cryptocell_bsp_open();
}

/**
  * @brief  Main loop body: one pass of the live part. Call it forever from main().
  * @param  None.
  * @retval None.
  */
void
zapp_process (void)
{
    cryptocell_bsp_process();
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief      Show the result of the self-test on the LED: 3 long blinks when it passed, N short
  *             blinks when step N failed, repeated ZAPP_REPORT_ROUNDS times.
  * @param[in]  step: 0 when all the steps passed, otherwise the first step that failed.
  * @retval     None.
  */
static void
zapp_report (int step)
{
    uint32_t on_ms  = (0 == step) ? 500u : 150u;
    uint32_t off_ms = (0 == step) ? 300u : 200u;
    int      blinks = (0 == step) ? 3 : step;
    uint32_t rounds = (0 == step) ? 1u : ZAPP_REPORT_ROUNDS;

    for (uint32_t round = 0u; round < rounds; ++round)
    {
        for (int i = 0; i < blinks; ++i)
        {
            led_on(LED_HEARTBEAT);
            delay_bsp_ms(on_ms);
            led_off(LED_HEARTBEAT);
            delay_bsp_ms(off_ms);
        }
        delay_bsp_ms(800u);
    }
}

/* END OF FILE ************************************************************************************/
