/**
  **************************************************************************************************
  * @file   led.h
  * @brief  Public API of the LED module: on / off / toggle and blink (HAL_Delay).
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _LED_H
#define _LED_H

/* Includes --------------------------------------------------------------------------------------*/

#include <stdint.h>

#ifdef __cplusplus
extern "C" {
#endif

/* Public macros ---------------------------------------------------------------------------------*/

/* Public data types -----------------------------------------------------------------------------*/

/* LED definition. */
typedef enum
{
    LED_HEARTBEAT       /* PE3 */
} led_type_t;

/* Public function prototypes --------------------------------------------------------------------*/

/**
  * @brief  Configures all LEDs (PE3 as output) and turns them off.
  * @note   Must be called once, after hw_open().
  * @param  None.
  * @retval None.
  */
void
led_open (void);

/**
  * @brief      Turns the LED on.
  * @param[in]  type: LED to turn on.
  * @retval     None.
  */
void
led_on (led_type_t type);

/**
  * @brief      Turns the LED off.
  * @param[in]  type: LED to turn off.
  * @retval     None.
  */
void
led_off (led_type_t type);

/**
  * @brief      Toggles the LED.
  * @param[in]  type: LED to toggle.
  * @retval     None.
  */
void
led_toggle (led_type_t type);

/**
  * @brief      Blinks the LED once: on for delay_ms, then off for delay_ms.
  * @note       Blocking (HAL_Delay): returns after 2 x delay_ms.
  * @param[in]  type: LED to blink.
  * @param[in]  delay_ms: time on and time off, in ms.
  * @retval     None.
  */
void
led_blink (led_type_t type, uint32_t delay_ms);

#ifdef __cplusplus
}
#endif

#endif /* _LED_H */

/* END OF FILE ************************************************************************************/
