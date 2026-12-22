/**
  **************************************************************************************************
  * @file   uart_rx_bsp.c
  * @brief  UART RX with DMA and IDLE. DMA1 Stream 2 writes the received bytes into a ring, the
  *         IDLE event tells when a message ends.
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
#include "uart_rx_bsp.h"

/* Private macros --------------------------------------------------------------------------------*/

#define UART_RX_SIZE       64U
#define UART_RX_BUF_ADDR   0x24000000U /* AXI SRAM: DMA1 cannot reach the DTCM (0x20000000) */
#define UART_BRR           1042U       /* PCLK2 120 MHz / 115200 = 1041.7 */
#define UART_RX_DMAMUX_REQ 41U         /* USART1_RX */
#define UART_DMA_FLAGS \
    (DMA_LIFCR_CFEIF2 | DMA_LIFCR_CDMEIF2 | DMA_LIFCR_CTEIF2 | DMA_LIFCR_CHTIF2 | DMA_LIFCR_CTCIF2)
#define RX_EVENT_IDLE  0x01U /* The line became idle after some bytes */
#define RX_EVENT_HALF  0x02U /* The DMA passed the middle of the ring */
#define RX_EVENT_FULL  0x04U /* The DMA passed the end of the ring */
#define RX_EVENT_ERROR 0x08U /* Overrun, framing or noise error, or DMA error */

/* Private variables -----------------------------------------------------------------------------*/

static uint8_t g_rx_ring[UART_RX_SIZE] __attribute__((at(UART_RX_BUF_ADDR), zero_init));
static volatile uint32_t g_rx_laps;   /* Complete turns of the DMA in the ring */
static volatile uint32_t g_rx_events; /* RX_EVENT_x, set by the interrupts */
static volatile uint32_t g_rx_lost;   /* Bytes overwritten before they were read */
static uint32_t g_rx_tail;            /* Total number of bytes read */

/* Private function prototypes -------------------------------------------------------------------*/

static void uart_pins_config (void);

static void uart_config (uint32_t half_duplex);

static uint32_t uart_rx_head (void);

static uint32_t uart_rx_read (uint8_t* data, uint32_t max);

static void uart_putc (uint8_t c);

static uint32_t uart_take_events (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
uart_rx_bsp_selftest (void)
{
    uint8_t buf[UART_RX_SIZE];
    uint32_t i;
    uint32_t sent = 0U;
    uint32_t got  = 0U;

    uart_config(1U);

    /* A short message: the ring is not half full, only IDLE can announce it. */
    for (i = 0U; i < 5U; i++)
    {
        uart_putc((uint8_t)("Hello"[i]));
    }
    delay_bsp_ms(2U);
    if (RX_EVENT_IDLE != uart_take_events())
    {
        return 1;
    }
    if ((5U != uart_rx_read(buf, sizeof(buf))) || (0 != memcmp(buf, "Hello", 5U)))
    {
        return 2;
    }

    /* 200 bytes go around the ring of 64 bytes three times. */
    while (sent < 200U)
    {
        for (i = 0U; i < 40U; i++)
        {
            uart_putc((uint8_t)sent++);
        }
        delay_bsp_ms(1U);
        i = uart_rx_read(buf, sizeof(buf));
        while (0U != i--)
        {
            if (buf[i] != (uint8_t)(got + i))
            {
                return 3;
            }
        }
        got = g_rx_tail - 5U;
    }
    if ((200U != got) || (0U != g_rx_lost))
    {
        return 3;
    }
    if (0U == (uart_take_events() & RX_EVENT_FULL))
    {
        return 4;
    }

    /* 100 bytes without reading: the ring keeps the last 64, the other 36 are counted. */
    for (i = 0U; i < 100U; i++)
    {
        uart_putc((uint8_t)i);
    }
    delay_bsp_ms(1U);
    if ((UART_RX_SIZE != uart_rx_read(buf, sizeof(buf))) || (36U != g_rx_lost) || (36U != buf[0]))
    {
        return 5;
    }
    if (0U != (uart_take_events() & RX_EVENT_ERROR))
    {
        return 6;
    }

    return 0;
}

/**
  * @brief  Normal mode: the receiver listens to PA10.
  * @param  None.
  * @retval None.
  */
void
uart_rx_bsp_open (void)
{
    uart_config(0U);
}

/**
  * @brief  When something happened, take the new bytes and send them back.
  * @param  None.
  * @retval None.
  */
void
uart_rx_bsp_process (void)
{
    uint8_t buf[UART_RX_SIZE];
    uint32_t n;
    uint32_t i;

    if (0U != uart_take_events())
    {
        n = uart_rx_read(buf, sizeof(buf));
        for (i = 0U; i < n; i++)
        {
            uart_putc(buf[i]);
        }
        if (0U != n)
        {
            led_bsp_toggle(LED_HEARTBEAT);
        }
    }
}

/**
  * @brief  DMA interrupt: half of the ring, end of the ring or error.
  * @param  None.
  * @retval None.
  */
void
DMA1_Stream2_IRQHandler (void)
{
    uint32_t status = DMA1->LISR;

    if (0U != (status & DMA_LISR_HTIF2))
    {
        DMA1->LIFCR = DMA_LIFCR_CHTIF2;
        g_rx_events |= RX_EVENT_HALF;
    }
    if (0U != (status & DMA_LISR_TCIF2))
    {
        DMA1->LIFCR = DMA_LIFCR_CTCIF2;
        g_rx_events |= RX_EVENT_FULL;
        ++g_rx_laps;
    }
    if (0U != (status & DMA_LISR_TEIF2))
    {
        DMA1->LIFCR = DMA_LIFCR_CTEIF2;
        g_rx_events |= RX_EVENT_ERROR;
    }
}

/**
  * @brief  USART1 interrupt: idle line or reception error.
  * @param  None.
  * @retval None.
  */
void
USART1_IRQHandler (void)
{
    uint32_t isr = USART1->ISR;

    if (0U != (isr & USART_ISR_IDLE))
    {
        USART1->ICR = USART_ICR_IDLECF;
        g_rx_events |= RX_EVENT_IDLE;
    }
    if (0U != (isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE)))
    {
        USART1->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF;
        g_rx_events |= RX_EVENT_ERROR;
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
  * @brief      Configure USART1 (115200 8N1) and the circular reception with DMA1 Stream 2.
  * @param[in]  half_duplex: 1: the receiver listens to the TX pin (self-test), 0: normal mode.
  * @retval     None.
  */
static void
uart_config (uint32_t half_duplex)
{
    uart_pins_config();

    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    RCC->AHB1ENR |= RCC_AHB1ENR_DMA1EN;
    (void)RCC->AHB1ENR;

    USART1->CR1   = 0U;
    USART1->CR2   = 0U;
    USART1->CR3   = (0U != half_duplex) ? USART_CR3_HDSEL : 0U;
    USART1->PRESC = 0U;
    USART1->BRR   = UART_BRR;

    DMA1_Stream2->CR &= ~DMA_SxCR_EN;
    while (0U != (DMA1_Stream2->CR & DMA_SxCR_EN))
    {
    }
    DMA1->LIFCR           = UART_DMA_FLAGS;
    DMAMUX1_Channel2->CCR = UART_RX_DMAMUX_REQ;
    DMA1_Stream2->FCR     = 0U;
    DMA1_Stream2->PAR     = (uint32_t)&USART1->RDR;
    DMA1_Stream2->M0AR    = (uint32_t)g_rx_ring;
    DMA1_Stream2->NDTR    = UART_RX_SIZE;

    /* Peripheral to memory, bytes, circular, interrupt at half and at the end of the ring. */
    DMA1_Stream2->CR = DMA_SxCR_MINC | DMA_SxCR_CIRC | DMA_SxCR_HTIE | DMA_SxCR_TCIE
                     | DMA_SxCR_TEIE;
    DMA1_Stream2->CR |= DMA_SxCR_EN;
    g_rx_laps   = 0U;
    g_rx_events = 0U;
    g_rx_lost   = 0U;
    g_rx_tail   = 0U;

    USART1->CR3 |= USART_CR3_DMAR | USART_CR3_EIE;
    USART1->CR1 = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
    USART1->ICR = USART_ICR_IDLECF | USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF;
    USART1->CR1 |= USART_CR1_IDLEIE;

    NVIC_SetPriority(DMA1_Stream2_IRQn, 5U);
    NVIC_SetPriority(USART1_IRQn, 5U);
    NVIC_EnableIRQ(DMA1_Stream2_IRQn);
    NVIC_EnableIRQ(USART1_IRQn);
}

/**
  * @brief  Total number of bytes written by the DMA since the start.
  * @param  None.
  * @retval Number of bytes.
  */
static uint32_t
uart_rx_head (void)
{
    uint32_t primask = __get_PRIMASK();
    uint32_t laps;
    uint32_t pos;

    __disable_irq();
    pos  = UART_RX_SIZE - DMA1_Stream2->NDTR;
    laps = g_rx_laps;
    if (0U != (DMA1->LISR & DMA_LISR_TCIF2))
    {
        /* The ring wrapped but its interrupt has not run yet. */
        ++laps;
        pos = UART_RX_SIZE - DMA1_Stream2->NDTR;
    }
    __set_PRIMASK(primask);
    return (laps * UART_RX_SIZE) + (pos % UART_RX_SIZE);
}

/**
  * @brief      Take the received bytes out of the ring.
  * @param[in]  data: buffer for the bytes.
  * @param[in]  max: size of the buffer.
  * @retval     Number of bytes read.
  */
static uint32_t
uart_rx_read (uint8_t* data, uint32_t max)
{
    uint32_t head  = uart_rx_head();
    uint32_t avail = head - g_rx_tail;
    uint32_t n     = 0U;

    /* The position alone cannot tell "empty" from "one full turn", the total can. */
    if (avail > UART_RX_SIZE)
    {
        g_rx_lost += avail - UART_RX_SIZE;
        g_rx_tail = head - UART_RX_SIZE;
        avail     = UART_RX_SIZE;
    }

    SCB_InvalidateDCache_by_Addr((uint32_t*)g_rx_ring, (int32_t)sizeof(g_rx_ring));
    while ((n < avail) && (n < max))
    {
        data[n++] = g_rx_ring[g_rx_tail % UART_RX_SIZE];
        ++g_rx_tail;
    }
    return n;
}

/**
  * @brief      Send one byte, wait for a free data register.
  * @param[in]  c: byte to send.
  * @retval     None.
  */
static void
uart_putc (uint8_t c)
{
    while (0U == (USART1->ISR & USART_ISR_TXE_TXFNF))
    {
    }
    USART1->TDR = c;
}

/**
  * @brief  Read and clear the events.
  * @param  None.
  * @retval RX_EVENT_x flags.
  */
static uint32_t
uart_take_events (void)
{
    uint32_t primask = __get_PRIMASK();
    uint32_t events;

    __disable_irq();
    events      = g_rx_events;
    g_rx_events = 0U;
    __set_PRIMASK(primask);
    return events;
}

/* END OF FILE ************************************************************************************/
