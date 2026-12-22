/**
  **************************************************************************************************
  * @file   pwm_bsp.c
  * @brief  TIM1 PWM. 1 kHz PWM on PE9, the duty cycle changes in the update interrupt.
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
#include "pwm_bsp.h"

/* Private macros --------------------------------------------------------------------------------*/

#define PWM_TOP 1000U /* Steps of the duty cycle: 0..1000 */

/* Private variables -----------------------------------------------------------------------------*/

static volatile uint32_t g_duty_10;   /* Measured high time at 10 %, in steps */
static volatile uint32_t g_duty_50;   /* Measured high time at 50 %, in steps */
static volatile uint32_t g_period_us; /* Measured period */

/* Private function prototypes -------------------------------------------------------------------*/

static void pwm_config (uint32_t duty);

static uint32_t pwm_measure_high (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
pwm_bsp_selftest (void)
{
    uint32_t t0;
    uint32_t i;

    pwm_config(100U);

    /* TIM1 is an advanced timer: no output without MOE. */
    TIM1->BDTR &= ~TIM_BDTR_MOE;
    GPIOE->PUPDR = (GPIOE->PUPDR & ~GPIO_PUPDR_PUPD9) | GPIO_PUPDR_PUPD9_1;
    delay_bsp_ms(1U);
    if (0U != pwm_measure_high())
    {
        return 1;
    }

    TIM1->BDTR |= TIM_BDTR_MOE;
    delay_bsp_ms(2U);
    g_duty_10 = pwm_measure_high();
    if ((g_duty_10 < 90U) || (g_duty_10 > 110U))
    {
        return 2;
    }

    TIM1->CCR1 = 500U;
    delay_bsp_ms(2U);
    g_duty_50 = pwm_measure_high();
    if ((g_duty_50 < 490U) || (g_duty_50 > 510U))
    {
        return 3;
    }

    /* Time of 100 updates. */
    TIM1->SR = ~TIM_SR_UIF;
    while (0U == (TIM1->SR & TIM_SR_UIF))
    {
    }
    t0 = DWT->CYCCNT;
    for (i = 0U; i < 100U; i++)
    {
        TIM1->SR = ~TIM_SR_UIF;
        while (0U == (TIM1->SR & TIM_SR_UIF))
        {
        }
    }
    g_period_us = (DWT->CYCCNT - t0) / (SystemCoreClock / 1000000U) / 100U;
    if ((g_period_us < 998U) || (g_period_us > 1002U))
    {
        return 4;
    }

    return 0;
}

/**
  * @brief  Start from 0 % and let the update interrupt change the duty cycle.
  * @param  None.
  * @retval None.
  */
void
pwm_bsp_open (void)
{
    TIM1->CCR1 = 0U;
    TIM1->SR   = ~TIM_SR_UIF;
    TIM1->DIER |= TIM_DIER_UIE;
    NVIC_SetPriority(TIM1_UP_IRQn, 5U);
    NVIC_EnableIRQ(TIM1_UP_IRQn);
}

/**
  * @brief  Nothing to do: the interrupt changes the duty cycle.
  * @param  None.
  * @retval None.
  */
void
pwm_bsp_process (void)
{
    __WFI();
}

/**
  * @brief  Update interrupt of TIM1: change the duty cycle by 1 % every 10 periods.
  * @param  None.
  * @retval None.
  */
void
TIM1_UP_IRQHandler (void)
{
    static uint16_t tick;
    static uint16_t duty;
    static int16_t step = 10;

    TIM1->SR = ~TIM_SR_UIF;
    if (++tick >= 10U)
    {
        tick = 0U;
        duty = (uint16_t)(duty + step);
        if ((0U == duty) || (PWM_TOP == duty))
        {
            step = (int16_t)-step;
        }
        TIM1->CCR1 = duty; /* Applied at the next update */
    }
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief      Configure PE9 as TIM1_CH1 and start the 1 kHz PWM, the output stays off until MOE is
  *             set.
  * @param[in]  duty: high time, 0 to PWM_TOP.
  * @retval     None.
  */
static void
pwm_config (uint32_t duty)
{
    /* PE9 -> AF1 = TIM1_CH1. */
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN;
    (void)RCC->AHB4ENR;
    GPIOE->AFR[1] = (GPIOE->AFR[1] & ~GPIO_AFRH_AFSEL9) | (1U << GPIO_AFRH_AFSEL9_Pos);
    GPIOE->MODER  = (GPIOE->MODER & ~GPIO_MODER_MODE9) | (2U << GPIO_MODER_MODE9_Pos);

    /* 240 MHz / 240 / 1000 = 1 kHz. */
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;
    TIM1->CR1   = TIM_CR1_ARPE;
    TIM1->PSC   = 239U; /* 1 MHz counter */
    TIM1->ARR   = PWM_TOP - 1U;
    TIM1->CCR1  = duty;
    TIM1->CCMR1 = (6U << TIM_CCMR1_OC1M_Pos) /* PWM mode 1 */
                | TIM_CCMR1_OC1PE;           /* CCR1 is preloaded */
    TIM1->CCER  = TIM_CCER_CC1E;             /* Channel 1 output, active high */
    TIM1->EGR   = TIM_EGR_UG;                /* Load PSC, ARR and CCR1 now */
    TIM1->SR    = ~TIM_SR_UIF;
    TIM1->CR1 |= TIM_CR1_CEN;
}

/**
  * @brief  Measure the high time of PE9 by sampling the pin.
  * @param  None.
  * @retval High time in steps, 0 to PWM_TOP.
  */
static uint32_t
pwm_measure_high (void)
{
    uint32_t t0    = DWT->CYCCNT;
    uint32_t span  = 20U * (SystemCoreClock / 1000U);
    uint32_t total = 0U;
    uint32_t high  = 0U;

    /* IDR shows the pin even in alternate function mode: sample it for 20 periods. */
    while ((DWT->CYCCNT - t0) < span)
    {
        high += (GPIOE->IDR >> 9U) & 1U;
        ++total;
    }
    return (high * PWM_TOP) / total;
}

/* END OF FILE ************************************************************************************/
