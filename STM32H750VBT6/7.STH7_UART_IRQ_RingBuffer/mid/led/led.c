/**
  **************************************************************************************************
  * @file   led.c
  * @brief  LED module: wrappers over the LED BSP, and a blocking blink using HAL_Delay.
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

/* Middleware. */
#include "led.h"

/* BSP. */
#include "led_bsp.h"

/* ST driver (HAL_Delay). */
#include "stm32h7xx_hal.h"

/* Private macros --------------------------------------------------------------------------------*/
/* Private data types ----------------------------------------------------------------------------*/
/* Private variables -----------------------------------------------------------------------------*/
/* Private function prototypes -------------------------------------------------------------------*/
/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief      Configures all LEDs (PE3 as output) and turns them off.
  * @param      None.
  * @retval     None.
  */
void
led_open (void)
{
    led_bsp_open(LED_HEARTBEAT);
    return;
}

/**
  * @brief      Turns the LED on.
  * @param[in]  type: LED to turn on.
  * @retval     None.
  */
void
led_on (led_type_t type)
{
    led_bsp_on(type);
    return;
}

/**
  * @brief      Turns the LED off.
  * @param[in]  type: LED to turn off.
  * @retval     None.
  */
void
led_off (led_type_t type)
{
    led_bsp_off(type);
    return;
}

/**
  * @brief      Toggles the LED.
  * @param[in]  type: LED to toggle.
  * @retval     None.
  */
void
led_toggle (led_type_t type)
{
    led_bsp_toggle(type);
    return;
}

/**
  * @brief      Blinks the LED once: on for delay_ms, then off for delay_ms.
  * @note       Blocking (HAL_Delay, SysTick 1 ms). Not to be called from an ISR.
  * @param[in]  type: LED to blink.
  * @param[in]  delay_ms: time on and time off, in ms.
  * @retval     None.
  */
void
led_blink (led_type_t type, uint32_t delay_ms)
{
    led_bsp_on(type);
    HAL_Delay(delay_ms);
    led_bsp_off(type);
    HAL_Delay(delay_ms);
    return;
}

/* Private function bodies -----------------------------------------------------------------------*/

/* END OF FILE ************************************************************************************/
