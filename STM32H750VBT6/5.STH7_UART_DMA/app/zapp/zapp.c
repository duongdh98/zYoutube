/**
  **************************************************************************************************
  * @file   zapp.c
  * @brief  Starting point of this example (bare-metal, no RTOS).
  *         zapp_open() once, then zapp_process() forever, both called from main().
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

/* Includes --------------------------------------------------------------------------------------*/

/* Global configuration. */
#include "zcfg.h"

/* Application. */
#include "zapp.h"

/* Middleware. */
#include "led.h"

/* BSP. */
#include "delay_bsp.h"
#include "uart_dma_bsp.h"

/* Private macros --------------------------------------------------------------------------------*/

#define ZAPP_REPORT_ROUNDS                  3U    /* A failure is shown 3 times on the LED */

/* Private variables -----------------------------------------------------------------------------*/

/* Result of the self-test for the debugger, 0: all the steps passed, -1: not finished yet. */
static volatile int g_selftest_step = -1;

/* Private function prototypes -------------------------------------------------------------------*/

static void
zapp_report (int step);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Opens the delay and the LED, runs the self-test of the episode, shows the result on the
  *         LED, then sets up the live part. Call it once from main() before the main loop.
  * @param  None.
  * @retval None.
  */
void
zapp_open (void)
{
    delay_bsp_open();
    led_open();

    /* Self-test of the episode, 0: all the steps passed. */
    g_selftest_step = uart_dma_bsp_selftest();
    zapp_report(g_selftest_step);

    /* Live part of the episode. */
    uart_dma_bsp_open();
}

/**
  * @brief  Main loop body: one pass of the live part. Call it forever from main().
  * @param  None.
  * @retval None.
  */
void
zapp_process (void)
{
    uart_dma_bsp_process();
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief      Shows the result of the self-test on the LED: 3 long blinks when it passed, N short
  *             blinks when step N failed, repeated ZAPP_REPORT_ROUNDS times.
  * @param[in]  step: 0 when all the steps passed, otherwise the first step that failed.
  * @retval     None.
  */
static void
zapp_report (int step)
{
    uint32_t on_ms  = (0 == step) ? 500U : 150U;
    uint32_t off_ms = (0 == step) ? 300U : 200U;
    int      blinks = (0 == step) ? 3 : step;
    uint32_t rounds = (0 == step) ? 1U : ZAPP_REPORT_ROUNDS;

    for (uint32_t round = 0U; round < rounds; ++round)
    {
        for (int i = 0; i < blinks; ++i)
        {
            led_on(LED_HEARTBEAT);
            delay_bsp_ms(on_ms);
            led_off(LED_HEARTBEAT);
            delay_bsp_ms(off_ms);
        }
        delay_bsp_ms(800U);
    }
}

/* END OF FILE ************************************************************************************/
