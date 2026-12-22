/**
  **************************************************************************************************
  * @file   gpio_bsp.c
  * @brief  GPIO. Clock, configure, drive, read: the LED on PE3 follows the button K1 on PC13.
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

/* BSP. */
#include "delay_bsp.h"
#include "gpio_bsp.h"

/* Private macros --------------------------------------------------------------------------------*/

#define GPIO_LED_PIN     3U  /* PE3: LED, active high */
#define GPIO_K1_PIN      13U /* PC13: button K1, pressed = 1 */
#define GPIO_DEBOUNCE_MS 20U /* The level must be stable for this time */

/* Private variables -----------------------------------------------------------------------------*/

static volatile uint32_t g_press_count; /* Number of accepted presses */
static uint8_t g_k1_stable;             /* Debounced level of K1 */
static uint8_t g_k1_last;               /* Level of the last reading */
static uint32_t g_k1_since;             /* Tick of the last change */

/* Private function prototypes -------------------------------------------------------------------*/

static void gpio_led_config (void);

static void gpio_k1_config (void);

static uint8_t gpio_k1_read (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
gpio_bsp_selftest (void)
{
    uint32_t others;

    gpio_led_config();
    gpio_k1_config();
    delay_bsp_ms(1U);

    /* MODER 01: output, 00: input. */
    if (1U != ((GPIOE->MODER >> (GPIO_LED_PIN * 2U)) & 3U))
    {
        return 1;
    }
    if (0U != ((GPIOC->MODER >> (GPIO_K1_PIN * 2U)) & 3U))
    {
        return 1;
    }

    /* BSRR bits 0..15 set a pin, IDR shows the real level of the pin. */
    others      = GPIOE->ODR & ~(1U << GPIO_LED_PIN);
    GPIOE->BSRR = 1U << GPIO_LED_PIN;
    delay_bsp_us(10U);
    if (0U == (GPIOE->IDR & (1U << GPIO_LED_PIN)))
    {
        return 2;
    }

    /* BSRR bits 16..31 reset a pin. */
    GPIOE->BSRR = 1U << (GPIO_LED_PIN + 16U);
    delay_bsp_us(10U);
    if (0U != (GPIOE->IDR & (1U << GPIO_LED_PIN)))
    {
        return 3;
    }

    /* One write to BSRR, the other pins of the port do not move. */
    if (others != (GPIOE->ODR & ~(1U << GPIO_LED_PIN)))
    {
        return 4;
    }

    return 0;
}

/**
  * @brief  Configure the LED and the button for the live part.
  * @param  None.
  * @retval None.
  */
void
gpio_bsp_open (void)
{
    gpio_led_config();
    gpio_k1_config();
    g_k1_stable = gpio_k1_read();
    g_k1_last   = g_k1_stable;
    g_k1_since  = HAL_GetTick();
}

/**
  * @brief  Read K1, debounce it, toggle the LED once per press.
  * @param  None.
  * @retval None.
  */
void
gpio_bsp_process (void)
{
    uint8_t level = gpio_k1_read();

    if (level != g_k1_last)
    {
        /* The contact still moves: restart the window. */
        g_k1_last  = level;
        g_k1_since = HAL_GetTick();
    }
    else if ((level != g_k1_stable) && ((HAL_GetTick() - g_k1_since) >= GPIO_DEBOUNCE_MS))
    {
        g_k1_stable = level;
        if (0U != level)
        {
            GPIOE->ODR ^= 1U << GPIO_LED_PIN;
            ++g_press_count;
        }
    }
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief  Configure PE3 as a push-pull output, low.
  * @param  None.
  * @retval None.
  */
static void
gpio_led_config (void)
{
    /* 1. Clock: without it the registers of the port ignore every write. */
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN;
    (void)RCC->AHB4ENR;

    /* 2. Configure: output, push-pull, low speed, no pull resistor. */
    GPIOE->BSRR = GPIO_BSRR_BR3;
    GPIOE->OTYPER &= ~GPIO_OTYPER_OT3;
    GPIOE->OSPEEDR &= ~GPIO_OSPEEDR_OSPEED3;
    GPIOE->PUPDR &= ~GPIO_PUPDR_PUPD3;
    GPIOE->MODER = (GPIOE->MODER & ~GPIO_MODER_MODE3) | GPIO_MODER_MODE3_0;
}

/**
  * @brief  Configure PC13 as an input with pull-down.
  * @param  None.
  * @retval None.
  */
static void
gpio_k1_config (void)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN;
    (void)RCC->AHB4ENR;

    /* Input with pull-down: the button connects the pin to 3.3 V. */
    GPIOC->PUPDR = (GPIOC->PUPDR & ~GPIO_PUPDR_PUPD13) | GPIO_PUPDR_PUPD13_1;
    GPIOC->MODER &= ~GPIO_MODER_MODE13;
}

/**
  * @brief  Read the raw level of K1.
  * @param  None.
  * @retval 1: pressed, 0: released.
  */
static uint8_t
gpio_k1_read (void)
{
    return (uint8_t)((GPIOC->IDR >> GPIO_K1_PIN) & 1U);
}

/* END OF FILE ************************************************************************************/
