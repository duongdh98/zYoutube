/**
  **************************************************************************************************
  * @file   led_bsp.c
  * @brief  Starting point of this project.
  * @by     duonghd | 26-July-2025
  **************************************************************************************************
  * Fiverr: https://www.fiverr.com/duonghd_catw
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

/* Includes --------------------------------------------------------------------------------------*/

/* BSP. */
#include "led_bsp.h"

/* nRF MDK. */
#include "nrf.h"

/* Private macros --------------------------------------------------------------------------------*/

/* Private data types ----------------------------------------------------------------------------*/

/* Private variables -----------------------------------------------------------------------------*/

/* Private function prototypes -------------------------------------------------------------------*/

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief      Configures GPIO relating to LED.
  * @param[in]  type: type to be configured.
  * @retval     None.
  */
void
led_bsp_open (led_type_t type)
{
    switch (type)
    {
        case LED_ERROR:
            /* No error LED on this board. */
        break;

        case LED_HEARTBEAT:
            NRF_P0->PIN_CNF[LED_BSP_HEARTBEAT] =
                  (GPIO_PIN_CNF_DIR_Output       << GPIO_PIN_CNF_DIR_Pos)
                | (GPIO_PIN_CNF_INPUT_Disconnect << GPIO_PIN_CNF_INPUT_Pos);
        break;

        default:
            /* Unknown type. */
        break;
    }
}

/**
  * @brief      Turns the LED on.
  * @param[in]  type: type to be set on.
  * @retval     None.
  */
void
led_bsp_on (led_type_t type)
{
    switch (type)
    {
        case LED_ERROR:
            /* No error LED on this board. */
        break;

        case LED_HEARTBEAT:
            NRF_P0->OUTSET = 1UL << LED_BSP_HEARTBEAT;
        break;

        default:
            /* Unknown type. */
        break;
    }
}

/**
  * @brief      Turns the LED off.
  * @param[in]  type: type to be set off.
  * @retval     None.
  */
void
led_bsp_off (led_type_t type)
{
    switch (type)
    {
        case LED_ERROR:
            /* No error LED on this board. */
        break;

        case LED_HEARTBEAT:
            NRF_P0->OUTCLR = 1UL << LED_BSP_HEARTBEAT;
        break;

        default:
            /* Unknown type. */
        break;
    }
}

/**
  * @brief      Toggles the LED.
  * @param[in]  type: type to be toggled.
  * @retval     None.
  */
void
led_bsp_toggle (led_type_t type)
{
    switch (type)
    {
        case LED_ERROR:
            /* No error LED on this board. */
        break;

        case LED_HEARTBEAT:
            if (0UL != (NRF_P0->OUT & (1UL << LED_BSP_HEARTBEAT)))
            {
                NRF_P0->OUTCLR = 1UL << LED_BSP_HEARTBEAT;
            }
            else
            {
                NRF_P0->OUTSET = 1UL << LED_BSP_HEARTBEAT;
            }
        break;

        default:
            /* Unknown type. */
        break;
    }
}

/* Private function bodies -----------------------------------------------------------------------*/

/* END OF FILE ************************************************************************************/
