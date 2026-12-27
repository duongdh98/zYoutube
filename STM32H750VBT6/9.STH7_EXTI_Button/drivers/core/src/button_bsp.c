/**
  **************************************************************************************************
  * @file   button_bsp.c
  * @brief  EXTI button. K1 on PC13: the interrupt records the edges, the main loop debounces and
  *         decides short or long.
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
#include "led_bsp.h"
#include "button_bsp.h"

/* Private macros --------------------------------------------------------------------------------*/

/* Options of the video, they show a mistake on purpose. Uncomment at most one, then rebuild. */

/* Clear the pending bit as if it were rc_w0. PR1 is rc_w1: this clears every other line, not 13. */
/* #define BTN_GAG_WRONG_CLEAR */

#define BTN_QUIET_MS 20U /* No edge for this time: the contact is stable */
#define BTN_LONG_MS  800U

/* Private data types ----------------------------------------------------------------------------*/

typedef enum
{
    BTN_SHORT = 0,
    BTN_LONG
} btn_event_t;

/* Private variables -----------------------------------------------------------------------------*/

static volatile uint32_t g_t_edge;    /* Time of the last edge */
static volatile uint8_t g_pending;    /* An edge waits for the main loop */
static volatile uint32_t g_irq_count; /* Number of edges, bounces included */
static volatile uint32_t g_short_count;
static volatile uint32_t g_long_count;
static uint8_t g_stable; /* Debounced level, 1 = pressed */
static uint8_t g_long_sent;
static uint32_t g_t_down;

/* Private function prototypes -------------------------------------------------------------------*/

static void button_k1_config (void);

static uint8_t button_read (void);

static void button_exti_config (void);

static void button_emit (btn_event_t ev);

static void button_changed (uint8_t pressed, uint32_t edge_time);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
button_bsp_selftest (void)
{
    button_k1_config();
    delay_bsp_ms(2U);
    if (0U != button_read())
    {
        return 1;
    }

    /* SWIER1 raises the line by software, as if there were an edge. */
    button_exti_config();
    g_irq_count  = 0U;
    EXTI->SWIER1 = EXTI_SWIER1_SWIER13;
    delay_bsp_us(10U);
    if (1U != g_irq_count)
    {
        return 2;
    }
    if (0U != (EXTI->PR1 & EXTI_PR1_PR13))
    {
        return 3;
    }

    /* An edge without a new level is a bounce: it must not become a press. */
    delay_bsp_ms(BTN_QUIET_MS + 5U);
    button_bsp_process();
    if ((0U != g_pending) || (0U != (g_short_count + g_long_count)))
    {
        return 4;
    }

    /* Decisions from the times of the two edges. */
    button_changed(1U, 1000U);
    button_changed(0U, 1200U);
    button_changed(1U, 2000U);
    button_changed(0U, 2900U);
    if ((1U != g_short_count) || (1U != g_long_count))
    {
        return 5;
    }

    return 0;
}

/**
  * @brief  Forget the events of the self-test.
  * @param  None.
  * @retval None.
  */
void
button_bsp_open (void)
{
    led_bsp_off(LED_HEARTBEAT);
    g_short_count = 0U;
    g_long_count  = 0U;
    button_exti_config();
}

/**
  * @brief  Debounce K1 and send the long press as soon as 800 ms have passed.
  * @param  None.
  * @retval None.
  */
void
button_bsp_process (void)
{
    uint32_t primask   = __get_PRIMASK();
    uint32_t edge_time = 0U;
    uint8_t level      = 0U;
    uint8_t ready      = 0U;

    __disable_irq();
    if ((0U != g_pending) && ((HAL_GetTick() - g_t_edge) >= BTN_QUIET_MS))
    {
        edge_time = g_t_edge;
        level     = button_read();

        /* A new edge after the sample: not stable yet, the interrupt restarts the window. */
        if (0U == (EXTI->PR1 & EXTI_PR1_PR13))
        {
            g_pending = 0U;
            ready     = 1U;
        }
    }
    __set_PRIMASK(primask);

    if ((0U != ready) && (level != g_stable))
    {
        g_stable = level;
        button_changed(level, edge_time);
    }
    if ((0U != g_stable) && (0U == g_long_sent) && ((HAL_GetTick() - g_t_down) >= BTN_LONG_MS))
    {
        g_long_sent = 1U;
        button_emit(BTN_LONG);
    }
}

/**
  * @brief  EXTI interrupt: record the edge and its time, nothing else.
  * @param  None.
  * @retval None.
  */
void
EXTI15_10_IRQHandler (void)
{
    /* Lines 10 to 15 share this vector, only line 13 is used here. */
    if (0U != (EXTI->PR1 & EXTI_PR1_PR13))
    {
#ifdef BTN_GAG_WRONG_CLEAR
        EXTI->PR1 = ~EXTI_PR1_PR13;
#else
        EXTI->PR1 = EXTI_PR1_PR13;
#endif
        g_t_edge  = HAL_GetTick();
        g_pending = 1U;
        ++g_irq_count;
    }
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief  Configure PC13 as an input with pull-down.
  * @param  None.
  * @retval None.
  */
static void
button_k1_config (void)
{
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOCEN;
    (void)RCC->AHB4ENR;
    GPIOC->PUPDR = (GPIOC->PUPDR & ~GPIO_PUPDR_PUPD13) | GPIO_PUPDR_PUPD13_1; /* Pull-down */
    GPIOC->MODER &= ~GPIO_MODER_MODE13;                                       /* Input */
}

/**
  * @brief  Read the raw level of K1.
  * @param  None.
  * @retval 1: pressed, 0: released.
  */
static uint8_t
button_read (void)
{
    return (0U != (GPIOC->IDR & GPIO_IDR_ID13)) ? 1U : 0U;
}

/**
  * @brief  Connect line 13 of the EXTI to PC13, both edges, and enable its interrupt.
  * @param  None.
  * @retval None.
  */
static void
button_exti_config (void)
{
    /* Line 13 <- port C, both edges. */
    RCC->APB4ENR |= RCC_APB4ENR_SYSCFGEN;
    (void)RCC->APB4ENR;
    SYSCFG->EXTICR[3] = (SYSCFG->EXTICR[3] & ~SYSCFG_EXTICR4_EXTI13) | SYSCFG_EXTICR4_EXTI13_PC;
    EXTI->RTSR1 |= EXTI_RTSR1_TR13; /* Press */
    EXTI->FTSR1 |= EXTI_FTSR1_TR13; /* Release */

    g_stable    = button_read();
    g_pending   = 0U;
    g_t_edge    = HAL_GetTick();
    g_t_down    = g_t_edge;
    g_long_sent = g_stable; /* Held at reset: no long press */

    EXTI->PR1 = EXTI_PR1_PR13; /* rc_w1: write 1 to clear */
    EXTI->IMR1 |= EXTI_IMR1_IM13;
    NVIC_SetPriority(EXTI15_10_IRQn, 10U);
    NVIC_EnableIRQ(EXTI15_10_IRQn);
}

/**
  * @brief      Act on a decision of the button: short press toggles the LED, long press turns it
  *             on.
  * @param[in]  ev: BTN_SHORT or BTN_LONG.
  * @retval     None.
  */
static void
button_emit (btn_event_t ev)
{
    if (BTN_SHORT == ev)
    {
        led_bsp_toggle(LED_HEARTBEAT);
        ++g_short_count;
    }
    else
    {
        led_bsp_on(LED_HEARTBEAT);
        ++g_long_count;
    }
}

/**
  * @brief      The debounced level changed: decide between short and long.
  * @param[in]  pressed: new level, 1 = pressed.
  * @param[in]  edge_time: time of the edge, ms.
  * @retval     None.
  */
static void
button_changed (uint8_t pressed, uint32_t edge_time)
{
    if (0U != pressed)
    {
        g_t_down    = edge_time;
        g_long_sent = 0U;
    }
    else if (0U == g_long_sent)
    {
        /* Released before the long press was sent. */
        if ((edge_time - g_t_down) >= BTN_LONG_MS)
        {
            g_long_sent = 1U;
            button_emit(BTN_LONG);
        }
        else
        {
            button_emit(BTN_SHORT);
        }
    }
}

/* END OF FILE ************************************************************************************/
