/**
  **************************************************************************************************
  * @file   led_bsp.h
  * @brief  Public API of the status LED BSP (open, on, off, toggle).
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _LED_BSP_H
#define _LED_BSP_H

/* Includes --------------------------------------------------------------------------------------*/

/* Middleware. */
#include "led.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Public macros ---------------------------------------------------------------------------------*/

/* Public data types -----------------------------------------------------------------------------*/

/* Public function prototypes --------------------------------------------------------------------*/

/**
  * @brief      Configures the GPIO pin of one LED as a push-pull output and turns the LED off.
  * @param[in]  type: LED to configure; unknown values are ignored.
  * @retval     None.
  */
void
led_bsp_open (led_type_t type);

/**
  * @brief      Turns the LED on.
  * @param[in]  type: LED to turn on; unknown values are ignored.
  * @retval     None.
  */
void
led_bsp_on (led_type_t type);

/**
  * @brief      Turns the LED off.
  * @param[in]  type: LED to turn off; unknown values are ignored.
  * @retval     None.
  */
void
led_bsp_off (led_type_t type);

/**
  * @brief      Toggles the LED.
  * @param[in]  type: LED to toggle; unknown values are ignored.
  * @retval     None.
  */
void
led_bsp_toggle (led_type_t type);

#ifdef __cplusplus
}
#endif

#endif /* _LED_BSP_H */

/* END OF FILE ************************************************************************************/
