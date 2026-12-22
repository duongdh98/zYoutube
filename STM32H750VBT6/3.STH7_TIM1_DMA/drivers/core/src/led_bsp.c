/**
  **************************************************************************************************
  * @file   led_bsp.c
  * @brief  BSP of the status LED: PE3 as a push-pull GPIO output, active high.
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

/* BSP. */
#include "led_bsp.h"

/* ST driver. */
#include "stm32h7xx_hal.h"

/* Private macros --------------------------------------------------------------------------------*/

#define LED_HEARTBEAT_BSP_GPIO_CLK_ENB()    __HAL_RCC_GPIOE_CLK_ENABLE()
#define LED_HEARTBEAT_BSP_PIN               GPIO_PIN_3
#define LED_HEARTBEAT_BSP_PORT              GPIOE

/* Private data types ----------------------------------------------------------------------------*/
/* Private variables -----------------------------------------------------------------------------*/
/* Private function prototypes -------------------------------------------------------------------*/
/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief      Configures the GPIO pin of the LED as a push-pull output and turns the LED off.
  * @param[in]  type: LED to configure; unknown values are ignored.
  * @retval     None.
  */
void
led_bsp_open (led_type_t type)
{
    GPIO_InitTypeDef GPIO_InitStruct = {0};

    switch (type)
    {
        case LED_HEARTBEAT:
            LED_HEARTBEAT_BSP_GPIO_CLK_ENB();

            /* LED off before the pin becomes an output. */
            HAL_GPIO_WritePin(LED_HEARTBEAT_BSP_PORT, LED_HEARTBEAT_BSP_PIN, GPIO_PIN_RESET);

            /* Configure PE3 as output. */
            GPIO_InitStruct.Pin   = LED_HEARTBEAT_BSP_PIN;
            GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
            GPIO_InitStruct.Pull  = GPIO_NOPULL;
            GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
            HAL_GPIO_Init(LED_HEARTBEAT_BSP_PORT, &GPIO_InitStruct);
        break;

        default:
            /* Unknown type. */
        break;
    }
}

/**
  * @brief      Turns the LED on (drives its pin high).
  * @param[in]  type: LED to turn on; unknown values are ignored.
  * @retval     None.
  */
void
led_bsp_on (led_type_t type)
{
    switch (type)
    {
        case LED_HEARTBEAT:
            HAL_GPIO_WritePin(LED_HEARTBEAT_BSP_PORT, LED_HEARTBEAT_BSP_PIN, GPIO_PIN_SET);
        break;

        default:
            /* Unknown type. */
        break;
    }
}

/**
  * @brief      Turns the LED off (drives its pin low).
  * @param[in]  type: LED to turn off; unknown values are ignored.
  * @retval     None.
  */
void
led_bsp_off (led_type_t type)
{
    switch (type)
    {
        case LED_HEARTBEAT:
            HAL_GPIO_WritePin(LED_HEARTBEAT_BSP_PORT, LED_HEARTBEAT_BSP_PIN, GPIO_PIN_RESET);
        break;

        default:
            /* Unknown type. */
        break;
    }
}

/**
  * @brief      Toggles the LED.
  * @param[in]  type: LED to toggle; unknown values are ignored.
  * @retval     None.
  */
void
led_bsp_toggle (led_type_t type)
{
    switch (type)
    {
        case LED_HEARTBEAT:
            HAL_GPIO_TogglePin(LED_HEARTBEAT_BSP_PORT, LED_HEARTBEAT_BSP_PIN);
        break;

        default:
            /* Unknown type. */
        break;
    }
}

/* Private function bodies -----------------------------------------------------------------------*/

/* END OF FILE ************************************************************************************/
