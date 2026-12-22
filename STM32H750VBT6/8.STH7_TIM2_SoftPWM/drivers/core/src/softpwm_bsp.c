/**
  **************************************************************************************************
  * @file   softpwm_bsp.c
  * @brief  TIM2 software PWM. PWM on pins without a timer output: the interrupts of TIM2 write
  *         BSRR.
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
#include "softpwm_bsp.h"

/* Private macros --------------------------------------------------------------------------------*/

#define PWM_TOP     1000U /* Steps of the duty cycle: 0..1000 */
#define PWM_CH_NUM  4U
#define PWM_STEP_MS 2U /* Time between two steps of the breathing */

/* Private variables -----------------------------------------------------------------------------*/

/* Channel 0..3 = PE3 (LED), PE4, PE5, PE6. */
static const uint32_t g_pin[PWM_CH_NUM] = { GPIO_ODR_OD3, GPIO_ODR_OD4, GPIO_ODR_OD5,
                                            GPIO_ODR_OD6 };
static volatile uint32_t g_on_mask;        /* Pins to set at the start of the period */
static volatile uint32_t g_period_count;   /* Number of PWM periods: 1 ms each */
static volatile uint32_t g_isr_cycles_max; /* Longest interrupt, in CPU cycles */
static volatile uint32_t g_duty_250;       /* Measured high time at 25 % */
static uint32_t g_level;
static int32_t g_dir = 5;
static uint32_t g_last_step;

/* Private function prototypes -------------------------------------------------------------------*/

static void softpwm_config (void);

static void softpwm_set (uint32_t ch, uint32_t duty);

static uint32_t softpwm_measure (uint32_t pin);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
softpwm_bsp_selftest (void)
{
    uint32_t count;

    softpwm_config();
    softpwm_set(0U, 250U);
    softpwm_set(1U, 0U);
    softpwm_set(2U, PWM_TOP);
    softpwm_set(3U, 750U);
    delay_bsp_ms(3U);

    g_duty_250 = softpwm_measure(GPIO_IDR_ID3);
    if ((g_duty_250 < 240U) || (g_duty_250 > 260U))
    {
        return 1;
    }
    if (0U != softpwm_measure(GPIO_IDR_ID4))
    {
        return 2;
    }
    if (PWM_TOP != softpwm_measure(GPIO_IDR_ID5))
    {
        return 3;
    }

    count = softpwm_measure(GPIO_IDR_ID6);
    if ((count < 740U) || (count > 760U))
    {
        return 4;
    }

    count = g_period_count;
    delay_bsp_ms(100U);
    count = g_period_count - count;
    if ((count < 99U) || (count > 101U))
    {
        return 5;
    }

    return 0;
}

/**
  * @brief  Start the breathing from 0 %.
  * @param  None.
  * @retval None.
  */
void
softpwm_bsp_open (void)
{
    softpwm_set(0U, 0U);
    softpwm_set(1U, 0U);
    softpwm_set(2U, 0U);
    softpwm_set(3U, 0U);
    g_last_step = HAL_GetTick();
}

/**
  * @brief  Breathing: change the duty cycle by 0.5 % every 2 ms, the main loop never waits.
  * @param  None.
  * @retval None.
  */
void
softpwm_bsp_process (void)
{
    if ((HAL_GetTick() - g_last_step) >= PWM_STEP_MS)
    {
        g_last_step = HAL_GetTick();
        g_level     = (uint32_t)((int32_t)g_level + g_dir);
        if ((0U == g_level) || (PWM_TOP == g_level))
        {
            g_dir = -g_dir;
        }

        /* Square law: the eye sees a more even change. */
        softpwm_set(0U, (g_level * g_level) / PWM_TOP);
        softpwm_set(1U, g_level);
        softpwm_set(2U, PWM_TOP - g_level);
        softpwm_set(3U, g_level / 2U);
    }
}

/**
  * @brief  TIM2 interrupt: set the pins at the update, reset each pin at its compare match.
  * @param  None.
  * @retval None.
  */
void
TIM2_IRQHandler (void)
{
    uint32_t t0 = DWT->CYCCNT;
    uint32_t sr = TIM2->SR
                & (TIM_SR_UIF | TIM_SR_CC1IF | TIM_SR_CC2IF | TIM_SR_CC3IF | TIM_SR_CC4IF);

    TIM2->SR = ~sr; /* Clear first (rc_w0), only the flags that were read */

    if (0U != (sr & TIM_SR_UIF))
    {
        GPIOE->BSRR = g_on_mask; /* Start of the period: all active pins together */
        ++g_period_count;
    }
    if (0U != (sr & TIM_SR_CC1IF))
    {
        GPIOE->BSRR = GPIO_BSRR_BR3;
    }
    if (0U != (sr & TIM_SR_CC2IF))
    {
        GPIOE->BSRR = GPIO_BSRR_BR4;
    }
    if (0U != (sr & TIM_SR_CC3IF))
    {
        GPIOE->BSRR = GPIO_BSRR_BR5;
    }
    if (0U != (sr & TIM_SR_CC4IF))
    {
        GPIOE->BSRR = GPIO_BSRR_BR6;
    }

    t0 = DWT->CYCCNT - t0;
    if (t0 > g_isr_cycles_max)
    {
        g_isr_cycles_max = t0;
    }
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief  Configure PE3 to PE6 as outputs and TIM2 for a 1 kHz period with 4 compare interrupts.
  * @param  None.
  * @retval None.
  */
static void
softpwm_config (void)
{
    /* PE3..PE6: outputs, low. */
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN;
    (void)RCC->AHB4ENR;
    GPIOE->BSRR  = (GPIO_ODR_OD3 | GPIO_ODR_OD4 | GPIO_ODR_OD5 | GPIO_ODR_OD6) << 16U;
    GPIOE->MODER = (GPIOE->MODER
                    & ~(GPIO_MODER_MODE3 | GPIO_MODER_MODE4 | GPIO_MODER_MODE5 | GPIO_MODER_MODE6))
                 | GPIO_MODER_MODE3_0 | GPIO_MODER_MODE4_0 | GPIO_MODER_MODE5_0
                 | GPIO_MODER_MODE6_0;

    /* TIM2: 1 MHz counter, 1 kHz period. The channels compare only, they drive no pin. */
    RCC->APB1LENR |= RCC_APB1LENR_TIM2EN;
    (void)RCC->APB1LENR;
    TIM2->CR1   = TIM_CR1_ARPE;
    TIM2->PSC   = 240U - 1U;
    TIM2->ARR   = PWM_TOP - 1U;
    TIM2->CCMR1 = TIM_CCMR1_OC1PE | TIM_CCMR1_OC2PE;
    TIM2->CCMR2 = TIM_CCMR2_OC3PE | TIM_CCMR2_OC4PE;
    TIM2->CCER  = 0U;
    TIM2->EGR   = TIM_EGR_UG;
    TIM2->SR    = 0U;
    TIM2->DIER  = TIM_DIER_UIE | TIM_DIER_CC1IE | TIM_DIER_CC2IE | TIM_DIER_CC3IE | TIM_DIER_CC4IE;
    NVIC_SetPriority(TIM2_IRQn, 2U);
    NVIC_EnableIRQ(TIM2_IRQn);
    TIM2->CR1 |= TIM_CR1_CEN;
}

/**
  * @brief      Set the duty cycle of one channel, used from the next period.
  * @param[in]  ch: channel 0 to 3.
  * @param[in]  duty: high time, 0 to PWM_TOP.
  * @retval     None.
  */
static void
softpwm_set (uint32_t ch, uint32_t duty)
{
    volatile uint32_t* ccr = &TIM2->CCR1;
    uint32_t primask       = __get_PRIMASK();

    /* Preload: the new value is used from the next period. 1000 never matches: always on. */
    ccr[ch] = (duty >= PWM_TOP) ? PWM_TOP : duty;

    __disable_irq();
    if (0U != duty)
    {
        g_on_mask |= g_pin[ch];
    }
    else
    {
        g_on_mask &= ~g_pin[ch];
    }
    __set_PRIMASK(primask);
}

/**
  * @brief      Measure the high time of a pin of port E by sampling it.
  * @param[in]  pin: mask of the pin.
  * @retval     High time in steps, 0 to PWM_TOP.
  */
static uint32_t
softpwm_measure (uint32_t pin)
{
    uint32_t t0    = DWT->CYCCNT;
    uint32_t span  = 20U * (SystemCoreClock / 1000U);
    uint32_t total = 0U;
    uint32_t high  = 0U;

    while ((DWT->CYCCNT - t0) < span)
    {
        if (0U != (GPIOE->IDR & pin))
        {
            ++high;
        }
        ++total;
    }
    return ((high * PWM_TOP) + (total / 2U)) / total;
}

/* END OF FILE ************************************************************************************/
