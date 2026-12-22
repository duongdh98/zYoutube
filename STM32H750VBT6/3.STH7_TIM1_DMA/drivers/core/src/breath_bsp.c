/**
  **************************************************************************************************
  * @file   breath_bsp.c
  * @brief  TIM1 + DMA. A breathing LED on PE9 without the CPU: DMA1 feeds CCR1 from a table.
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
#include "breath_bsp.h"

/* C standard library. */
#include <math.h>

/* Private macros --------------------------------------------------------------------------------*/

#define BREATH_STEPS      200U        /* 2 s per breath at 100 Hz */
#define BREATH_TABLE_ADDR 0x24000000U /* AXI SRAM: DMA1 cannot reach the DTCM (0x20000000) */
#define BREATH_DMAMUX_REQ 15U         /* TIM1_UP */

/* Private variables -----------------------------------------------------------------------------*/

static uint16_t g_breath[BREATH_STEPS] __attribute__((at(BREATH_TABLE_ADDR), zero_init));
static volatile uint32_t g_cycle_ms; /* Measured time of one breath */

/* Private function prototypes -------------------------------------------------------------------*/

static void breath_table_init (void);

static void breath_pwm_config (void);

static void breath_dma_config (void);

static void breath_start (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
breath_bsp_selftest (void)
{
    uint32_t start;
    uint32_t left;

    breath_table_init();
    if ((0U != g_breath[0]) || (1000U != g_breath[BREATH_STEPS / 2U]))
    {
        return 1;
    }

    breath_pwm_config();
    breath_dma_config();
    breath_start();

    /* The DMA took some values without any code. */
    delay_bsp_ms(105U);
    left = DMA1_Stream0->NDTR;
    if ((left > (BREATH_STEPS - 9U)) || (left < (BREATH_STEPS - 13U)))
    {
        return 2;
    }
    if (0U != (DMA1->LISR & (DMA_LISR_TEIF0 | DMA_LISR_DMEIF0)))
    {
        return 3;
    }

    /* One turn of the table takes 200 x 10 ms. */
    start = HAL_GetTick();
    while (0U == (DMA1->LISR & DMA_LISR_TCIF0))
    {
        if ((HAL_GetTick() - start) > 2200U)
        {
            return 4;
        }
    }
    DMA1->LIFCR = DMA_LIFCR_CTCIF0;
    start       = HAL_GetTick();
    while (0U == (DMA1->LISR & DMA_LISR_TCIF0))
    {
        if ((HAL_GetTick() - start) > 2200U)
        {
            return 4;
        }
    }
    g_cycle_ms = HAL_GetTick() - start;
    if ((g_cycle_ms < 1990U) || (g_cycle_ms > 2010U))
    {
        return 5;
    }

    return 0;
}

/**
  * @brief  Nothing to set up: the PWM and the DMA already run.
  * @param  None.
  * @retval None.
  */
void
breath_bsp_open (void)
{
    /* The self-test left TIM1 and DMA1 running. */
}

/**
  * @brief  Nothing left for the CPU.
  * @param  None.
  * @retval None.
  */
void
breath_bsp_process (void)
{
    __WFI();
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief  Fill the table of one breath: up and down, gamma corrected.
  * @param  None.
  * @retval None.
  */
static void
breath_table_init (void)
{
    uint32_t i;

    for (i = 0U; i < BREATH_STEPS; i++)
    {
        float x = (i < (BREATH_STEPS / 2U)) ? ((float)i / (BREATH_STEPS / 2U))
                                            : ((float)(BREATH_STEPS - i) / (BREATH_STEPS / 2U));

        /* Gamma 2.2: the eye sees equal steps. */
        g_breath[i] = (uint16_t)(1000.0f * powf(x, 2.2f) + 0.5f);
    }
    __DSB();
}

/**
  * @brief  Configure PE9 as TIM1_CH1, PWM 1 kHz, 1000 steps.
  * @param  None.
  * @retval None.
  */
static void
breath_pwm_config (void)
{
    /* PE9 -> AF1 = TIM1_CH1. */
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOEEN;
    (void)RCC->AHB4ENR;
    GPIOE->AFR[1] = (GPIOE->AFR[1] & ~GPIO_AFRH_AFSEL9) | (1U << GPIO_AFRH_AFSEL9_Pos);
    GPIOE->MODER  = (GPIOE->MODER & ~GPIO_MODER_MODE9) | (2U << GPIO_MODER_MODE9_Pos);

    /* 240 MHz / 240 / 1000 = 1 kHz, PWM mode 1 with preload. */
    RCC->APB2ENR |= RCC_APB2ENR_TIM1EN;
    (void)RCC->APB2ENR;
    TIM1->CR1   = TIM_CR1_ARPE;
    TIM1->PSC   = 239U;
    TIM1->ARR   = 999U;
    TIM1->CCR1  = 0U;
    TIM1->CCMR1 = (6U << TIM_CCMR1_OC1M_Pos) | TIM_CCMR1_OC1PE;
    TIM1->CCER  = TIM_CCER_CC1E;
}

/**
  * @brief  DMA1 Stream 0: table to TIM1_CCR1, 16 bit, circular.
  * @param  None.
  * @retval None.
  */
static void
breath_dma_config (void)
{
    /* DMA1 and DMAMUX1 share the same clock bit. */
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
    (void)RCC->AHB1ENR;

    DMA1_Stream0->CR &= ~DMA_SxCR_EN;
    while (0U != (DMA1_Stream0->CR & DMA_SxCR_EN))
    {
    }
    DMA1->LIFCR = DMA_LIFCR_CTCIF0 | DMA_LIFCR_CHTIF0 | DMA_LIFCR_CTEIF0 | DMA_LIFCR_CDMEIF0
                | DMA_LIFCR_CFEIF0;

    DMA1_Stream0->PAR     = (uint32_t)&TIM1->CCR1; /* To */
    DMA1_Stream0->M0AR    = (uint32_t)g_breath;    /* From */
    DMA1_Stream0->NDTR    = BREATH_STEPS;          /* How many */
    DMA1_Stream0->FCR     = 0U;
    DMA1_Stream0->CR      = DMA_SxCR_DIR_0                      /* Memory to peripheral */
                          | DMA_SxCR_MINC                       /* Walk through the table */
                          | DMA_SxCR_MSIZE_0 | DMA_SxCR_PSIZE_0 /* 16 bit */
                          | DMA_SxCR_CIRC;                      /* Forever */
    DMAMUX1_Channel0->CCR = BREATH_DMAMUX_REQ;
    DMA1_Stream0->CR |= DMA_SxCR_EN;
}

/**
  * @brief  Start the PWM, one DMA request every 10 ms.
  * @param  None.
  * @retval None.
  */
static void
breath_start (void)
{
    TIM1->RCR  = 9U;         /* One update every 10 PWM periods = 100 Hz */
    TIM1->EGR  = TIM_EGR_UG; /* Load PSC, ARR, RCR and CCR1 now */
    TIM1->SR   = 0U;
    TIM1->DIER = TIM_DIER_UDE; /* The update asks the DMA, not the CPU */
    TIM1->BDTR |= TIM_BDTR_MOE;
    TIM1->CR1 |= TIM_CR1_CEN;
}

/* END OF FILE ************************************************************************************/
