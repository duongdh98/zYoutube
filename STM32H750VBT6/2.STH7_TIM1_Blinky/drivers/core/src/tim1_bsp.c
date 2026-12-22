/**
  **************************************************************************************************
  * @file   tim1_bsp.c
  * @brief  TIM1 blinky. The LED blinks from the update interrupt of TIM1 while the CPU sleeps.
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
#include "tim1_bsp.h"

/* Private macros --------------------------------------------------------------------------------*/

#define TIM1_PSC_VAL (24000U - 1U) /* 240 MHz / 24000 = 10 kHz */
#define TIM1_ARR_VAL (5000U - 1U)  /* 10 kHz / 5000 = 2 Hz: one update every 500 ms */

/* Private variables -----------------------------------------------------------------------------*/

static volatile uint32_t g_update_count; /* Number of update interrupts */
static volatile uint32_t g_period_us;    /* Measured time between two updates */

/* Private function prototypes -------------------------------------------------------------------*/

static void tim1_config (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
tim1_bsp_selftest (void)
{
    uint32_t t0;
    uint32_t start;

    tim1_config();
    if (0U != (TIM1->SR & TIM_SR_UIF))
    {
        return 1;
    }

    /* Two updates in a row, the time between them is the period. */
    start = HAL_GetTick();
    while (0U == (TIM1->SR & TIM_SR_UIF))
    {
        if ((HAL_GetTick() - start) > 600U)
        {
            return 2;
        }
    }
    t0       = DWT->CYCCNT;
    TIM1->SR = ~TIM_SR_UIF;
    start    = HAL_GetTick();
    while (0U == (TIM1->SR & TIM_SR_UIF))
    {
        if ((HAL_GetTick() - start) > 600U)
        {
            return 2;
        }
    }
    g_period_us = (DWT->CYCCNT - t0) / (SystemCoreClock / 1000000U);
    if ((g_period_us < 499000U) || (g_period_us > 501000U))
    {
        return 3;
    }

    /* The same event as an interrupt. */
    g_update_count = 0U;
    TIM1->SR       = ~TIM_SR_UIF;
    TIM1->DIER |= TIM_DIER_UIE;
    NVIC_EnableIRQ(TIM1_UP_IRQn);
    delay_bsp_ms(1100U);
    NVIC_DisableIRQ(TIM1_UP_IRQn);
    if (2U != g_update_count)
    {
        return 4;
    }

    return 0;
}

/**
  * @brief  Start TIM1 with its update interrupt.
  * @param  None.
  * @retval None.
  */
void
tim1_bsp_open (void)
{
    tim1_config();
    TIM1->DIER |= TIM_DIER_UIE;
    NVIC_SetPriority(TIM1_UP_IRQn, 5U);
    NVIC_EnableIRQ(TIM1_UP_IRQn);
}

/**
  * @brief  Nothing to do: the CPU sleeps, the interrupt toggles the LED.
  * @param  None.
  * @retval None.
  */
void
tim1_bsp_process (void)
{
    __WFI();
}

/**
  * @brief  Update interrupt of TIM1: toggle the LED.
  * @param  None.
  * @retval None.
  */
void
TIM1_UP_IRQHandler (void)
{
    if (0U != (TIM1->SR & TIM_SR_UIF))
    {
        TIM1->SR = ~TIM_SR_UIF;     /* rc_w0: write 0 to clear */
        GPIOE->ODR ^= GPIO_ODR_OD3; /* Toggle PE3 */
        ++g_update_count;
    }
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief  Configure TIM1 for one update every 500 ms and start it, without interrupt.
  * @param  None.
  * @retval None.
  */
static void
tim1_config (void)
{
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;

    TIM1->PSC = TIM1_PSC_VAL;
    TIM1->ARR = TIM1_ARR_VAL;
    TIM1->RCR = 0U;
    TIM1->CR1 = TIM_CR1_ARPE;
    TIM1->EGR = TIM_EGR_UG;   /* Load PSC and ARR now */
    TIM1->SR  = ~TIM_SR_UIF;  /* Clear the flag raised by UG */
    TIM1->CR1 |= TIM_CR1_CEN; /* Start counting */
}

/* END OF FILE ************************************************************************************/
