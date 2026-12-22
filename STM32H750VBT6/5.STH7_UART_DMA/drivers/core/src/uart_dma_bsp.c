/**
  **************************************************************************************************
  * @file   uart_dma_bsp.c
  * @brief  UART TX with DMA. USART1 sends a message with DMA1 Stream 1, the CPU only starts it.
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
#include "led_bsp.h"
#include "uart_dma_bsp.h"

/* Private macros --------------------------------------------------------------------------------*/

#define UART_TX_MAX        128U
#define UART_TX_BUF_ADDR   0x24000000U /* AXI SRAM: DMA1 cannot reach the DTCM (0x20000000) */
#define UART_BRR           1042U       /* PCLK2 120 MHz / 115200 = 1041.7 */
#define UART_TX_DMAMUX_REQ 42U         /* USART1_TX */
#define UART_TX_PERIOD_MS  1000U
#define UART_DMA_FLAGS \
    (DMA_LIFCR_CFEIF1 | DMA_LIFCR_CDMEIF1 | DMA_LIFCR_CTEIF1 | DMA_LIFCR_CHTIF1 | DMA_LIFCR_CTCIF1)

/* Private data types ----------------------------------------------------------------------------*/

typedef enum
{
    UART_TX_OK = 0,
    UART_TX_BUSY,
    UART_TX_INVALID,
    UART_TX_ERROR
} uart_tx_status_t;

/* Private variables -----------------------------------------------------------------------------*/

static uint8_t g_tx_buf[UART_TX_MAX] __attribute__((at(UART_TX_BUF_ADDR), zero_init));
static volatile uint8_t g_tx_busy;
static volatile uart_tx_status_t g_tx_status;
static volatile uint32_t g_wire_us; /* Measured time of 16 bytes on the wire */
static uint32_t g_last_send;
static const uint8_t g_message[] = "Hello from H7!\r\n";

/* Private function prototypes -------------------------------------------------------------------*/

static void uart_pins_config (void);

static void uart_config (void);

static uart_tx_status_t uart_send_dma (const uint8_t* data, uint32_t len);

static uint32_t uart_wire_idle (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
uart_dma_bsp_selftest (void)
{
    uint32_t t0;
    uint32_t len = sizeof(g_message) - 1U;
    uint32_t start;

    uart_config();
    if (0x24U != ((uint32_t)g_tx_buf >> 24U))
    {
        return 1;
    }
    if (UART_TX_INVALID != uart_send_dma(g_message, 0U))
    {
        return 2;
    }
    if (UART_TX_INVALID != uart_send_dma(g_message, UART_TX_MAX + 1U))
    {
        return 2;
    }

    t0 = DWT->CYCCNT;
    if (UART_TX_OK != uart_send_dma(g_message, len))
    {
        return 3;
    }
    if (UART_TX_BUSY != uart_send_dma(g_message, len))
    {
        return 3;
    }

    start = HAL_GetTick();
    while (0U != g_tx_busy)
    {
        if ((HAL_GetTick() - start) > 10U)
        {
            return 4;
        }
    }
    if (UART_TX_OK != g_tx_status)
    {
        return 4;
    }

    /* The DMA has finished but the line has not. */
    if (0U != uart_wire_idle())
    {
        return 5;
    }
    while (0U == uart_wire_idle())
    {
        if ((HAL_GetTick() - start) > 10U)
        {
            return 5;
        }
    }

    /* 16 bytes x 10 bits / 115200 = 1389 us. */
    g_wire_us = (DWT->CYCCNT - t0) / (SystemCoreClock / 1000000U);
    if ((g_wire_us < 1350U) || (g_wire_us > 1500U))
    {
        return 6;
    }

    return 0;
}

/**
  * @brief  USART1 and DMA1 are ready after the self-test, only take the time.
  * @param  None.
  * @retval None.
  */
void
uart_dma_bsp_open (void)
{
    g_last_send = HAL_GetTick();
}

/**
  * @brief  Send the message once a second, the main loop never waits.
  * @param  None.
  * @retval None.
  */
void
uart_dma_bsp_process (void)
{
    if ((HAL_GetTick() - g_last_send) >= UART_TX_PERIOD_MS)
    {
        g_last_send += UART_TX_PERIOD_MS;
        if (UART_TX_OK == uart_send_dma(g_message, sizeof(g_message) - 1U))
        {
            led_bsp_toggle(LED_HEARTBEAT);
        }
    }
}

/**
  * @brief  DMA interrupt: the buffer has been read, or a transfer error.
  * @param  None.
  * @retval None.
  */
void
DMA1_Stream1_IRQHandler (void)
{
    uint32_t status = DMA1->LISR;

    if (0U != (status & (DMA_LISR_TEIF1 | DMA_LISR_DMEIF1)))
    {
        DMA1->LIFCR = DMA_LIFCR_CTEIF1 | DMA_LIFCR_CDMEIF1;
        DMA1_Stream1->CR &= ~DMA_SxCR_EN;
        g_tx_status = UART_TX_ERROR;
        g_tx_busy   = 0U;
    }
    else if (0U != (status & DMA_LISR_TCIF1))
    {
        /* The buffer is free again, but the last bytes are still on their way: see TC. */
        DMA1->LIFCR = DMA_LIFCR_CTCIF1;
        g_tx_status = UART_TX_OK;
        g_tx_busy   = 0U;
    }
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief  Configure PA9 and PA10 for USART1.
  * @param  None.
  * @retval None.
  */
static void
uart_pins_config (void)
{
    /* PA9 = TX, PA10 = RX, AF7 = USART1. TX is set high first: the idle level of the line. */
    RCC->AHB4ENR |= RCC_AHB4ENR_GPIOAEN;
    (void)RCC->AHB4ENR;
    GPIOA->BSRR    = GPIO_BSRR_BS9;
    GPIOA->AFR[1]  = (GPIOA->AFR[1] & ~(GPIO_AFRH_AFSEL9 | GPIO_AFRH_AFSEL10))
                   | (7U << GPIO_AFRH_AFSEL9_Pos) | (7U << GPIO_AFRH_AFSEL10_Pos);
    GPIOA->OSPEEDR = (GPIOA->OSPEEDR & ~(GPIO_OSPEEDR_OSPEED9 | GPIO_OSPEEDR_OSPEED10))
                   | GPIO_OSPEEDR_OSPEED9_1 | GPIO_OSPEEDR_OSPEED10_1;
    GPIOA->PUPDR   = (GPIOA->PUPDR & ~(GPIO_PUPDR_PUPD9 | GPIO_PUPDR_PUPD10)) | GPIO_PUPDR_PUPD9_0
                   | GPIO_PUPDR_PUPD10_0;
    GPIOA->MODER   = (GPIOA->MODER & ~(GPIO_MODER_MODE9 | GPIO_MODER_MODE10)) | GPIO_MODER_MODE9_1
                   | GPIO_MODER_MODE10_1;
}

/**
  * @brief  Configure USART1 (115200 8N1, transmitter only) and DMA1 Stream 1.
  * @param  None.
  * @retval None.
  */
static void
uart_config (void)
{
    uart_pins_config();

    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    (void)RCC->APB2ENR;

    /* Kernel clock = PCLK2 (reset value of USART16SEL), 8N1, oversampling by 16, no FIFO. */
    USART1->CR1   = 0U;
    USART1->CR2   = 0U;
    USART1->CR3   = 0U;
    USART1->PRESC = 0U;
    USART1->BRR   = UART_BRR;
    USART1->CR1   = USART_CR1_TE | USART_CR1_UE;

    /* DMA1 and DMAMUX1 share the same clock bit. Channel 1 of the DMAMUX feeds Stream 1. */
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
    (void)RCC->AHB1ENR;
    DMA1_Stream1->CR &= ~DMA_SxCR_EN;
    while (0U != (DMA1_Stream1->CR & DMA_SxCR_EN))
    {
    }
    DMA1_Stream1->FCR     = 0U;
    DMAMUX1_Channel1->CCR = UART_TX_DMAMUX_REQ;
    DMA1->LIFCR           = UART_DMA_FLAGS;
    NVIC_SetPriority(DMA1_Stream1_IRQn, 6U);
    NVIC_EnableIRQ(DMA1_Stream1_IRQn);

    g_tx_busy   = 0U;
    g_tx_status = UART_TX_OK;
}

/**
  * @brief      Copy the data to the DMA buffer and start the transfer, does not wait.
  * @param[in]  data: data to send.
  * @param[in]  len: number of bytes, 1 to UART_TX_MAX.
  * @retval     UART_TX_OK: started, UART_TX_BUSY: the previous transfer still runs,
  *             UART_TX_INVALID: wrong parameter.
  */
static uart_tx_status_t
uart_send_dma (const uint8_t* data, uint32_t len)
{
    if ((NULL == data) || (0U == len) || (len > UART_TX_MAX))
    {
        return UART_TX_INVALID;
    }
    if (0U != g_tx_busy)
    {
        return UART_TX_BUSY;
    }

    g_tx_busy   = 1U;
    g_tx_status = UART_TX_BUSY;
    memcpy(g_tx_buf, data, len);

    /* With the D-cache on, clean the buffer here so that the DMA reads the new data. */
    SCB_CleanDCache_by_Addr((uint32_t*)g_tx_buf, (int32_t)sizeof(g_tx_buf));
    __DSB();

    DMA1->LIFCR        = UART_DMA_FLAGS;
    USART1->ICR        = USART_ICR_TCCF;
    DMA1_Stream1->PAR  = (uint32_t)&USART1->TDR;
    DMA1_Stream1->M0AR = (uint32_t)g_tx_buf;
    DMA1_Stream1->NDTR = len;

    /* Memory to peripheral, bytes, one shot, interrupt at the end and on errors. */
    DMA1_Stream1->CR = DMA_SxCR_DIR_0 | DMA_SxCR_MINC | DMA_SxCR_TCIE | DMA_SxCR_TEIE
                     | DMA_SxCR_DMEIE;
    DMA1_Stream1->CR |= DMA_SxCR_EN;
    USART1->CR3 |= USART_CR3_DMAT;

    return UART_TX_OK;
}

/**
  * @brief  Tell if the last stop bit has left the pin.
  * @param  None.
  * @retval 1: the line is idle, 0: still sending.
  */
static uint32_t
uart_wire_idle (void)
{
    return (0U != (USART1->ISR & USART_ISR_TC)) ? 1U : 0U;
}

/* END OF FILE ************************************************************************************/
