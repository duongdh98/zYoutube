/**
  **************************************************************************************************
  * @file   uart_rb_bsp.c
  * @brief  UART interrupt with ring buffers. The interrupt only moves bytes, the main loop reads
  *         complete lines and executes the commands.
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
#include "uart_rb_bsp.h"

/* Middleware. */
#include "lwrb.h"

/* Private macros --------------------------------------------------------------------------------*/

#define UART_BRR       1042U /* PCLK2 120 MHz / 115200 = 1041.7 */
#define UART_RX_SIZE   256U  /* The ring holds one byte less */
#define UART_TX_SIZE   512U
#define UART_LINE_SIZE 128U

/* Private data types ----------------------------------------------------------------------------*/

/* Counters for the debugger: what went wrong and how often. */
typedef struct
{
    uint32_t rx_dropped;    /* RX ring full */
    uint32_t tx_dropped;    /* Messages refused: no room in the TX ring */
    uint32_t line_overflow; /* Lines longer than the line buffer */
    uint32_t ore;           /* Overrun errors */
    uint32_t fe;            /* Framing errors */
    uint32_t ne;            /* Noise errors */
} uart_stats_t;

/* Private variables -----------------------------------------------------------------------------*/

static uint8_t g_rx_data[UART_RX_SIZE];
static uint8_t g_tx_data[UART_TX_SIZE];
static lwrb_t g_rx_rb;
static lwrb_t g_tx_rb;
static char g_line[UART_LINE_SIZE];
static bool g_discard; /* Throw everything away until the next new line */
static volatile uint32_t g_line_count;
static volatile uart_stats_t g_stats;

/* Private function prototypes -------------------------------------------------------------------*/

static void uart_pins_config (void);

static void uart_config (uint32_t half_duplex);

static void uart_send (const char* s, uint32_t len);

static void uart_handle_command (const char* line);

static void uart_rx_process (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
uart_rb_bsp_selftest (void)
{
    static const char text[] = "0123456789 the quick brown fox\n";
    lwrb_sz_t idx;
    uint32_t i;

    uart_config(1U);
    if ((255U != lwrb_get_free(&g_rx_rb)) || (511U != lwrb_get_free(&g_tx_rb)))
    {
        return 1;
    }

    /* The line leaves through the TX ring and comes back through the RX ring. */
    uart_send(text, sizeof(text) - 1U);
    delay_bsp_ms(5U);
    if (0U == lwrb_find(&g_rx_rb, "\n", 1U, 0U, &idx))
    {
        return 2;
    }
    if ((sizeof(text) - 2U) != idx)
    {
        return 2;
    }
    (void)lwrb_read(&g_rx_rb, g_line, idx + 1U);
    if (0 != memcmp(g_line, text, idx + 1U))
    {
        return 3;
    }

    /* Longer than the free space: refused as a whole. */
    uart_send((const char*)g_tx_data, UART_TX_SIZE);
    if ((1U != g_stats.tx_dropped) || (0U != lwrb_get_full(&g_tx_rb)))
    {
        return 4;
    }

    /* 255 bytes without a new line: dropped, then the next line works again. */
    NVIC_DisableIRQ(USART1_IRQn);
    for (i = 0U; i < 255U; i++)
    {
        (void)lwrb_write(&g_rx_rb, "x", 1U);
    }
    uart_rx_process();
    if ((!g_discard) || (1U != g_stats.line_overflow))
    {
        return 5;
    }
    (void)lwrb_write(&g_rx_rb, "tail\n", 5U);
    uart_rx_process();
    if (g_discard || (0U != lwrb_get_full(&g_rx_rb)))
    {
        return 5;
    }

    if (0U != (g_stats.ore + g_stats.fe + g_stats.ne + g_stats.rx_dropped))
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
uart_rb_bsp_open (void)
{
    uart_config(0U);
    uart_send("Ready: led on | led off\r\n", 25U);
}

/**
  * @brief  Execute the received command lines.
  * @param  None.
  * @retval None.
  */
void
uart_rb_bsp_process (void)
{
    uart_rx_process();
}

/**
  * @brief  USART1 interrupt: move one byte in each direction, count the errors.
  * @param  None.
  * @retval None.
  */
void
USART1_IRQHandler (void)
{
    uint32_t isr = USART1->ISR;
    uint8_t b;

    if (0U != (isr & USART_ISR_RXNE_RXFNE))
    {
        b = (uint8_t)USART1->RDR; /* Reading RDR clears RXNE */
        if (0U == lwrb_write(&g_rx_rb, &b, 1U))
        {
            ++g_stats.rx_dropped;
        }
    }

    if (0U != (isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE)))
    {
        if (0U != (isr & USART_ISR_ORE))
        {
            ++g_stats.ore;
        }
        if (0U != (isr & USART_ISR_FE))
        {
            ++g_stats.fe;
        }
        if (0U != (isr & USART_ISR_NE))
        {
            ++g_stats.ne;
        }
        USART1->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF;
    }

    if ((0U != (USART1->CR1 & USART_CR1_TXEIE_TXFNFIE)) && (0U != (isr & USART_ISR_TXE_TXFNF)))
    {
        if (0U != lwrb_read(&g_tx_rb, &b, 1U))
        {
            USART1->TDR = b;
        }
        else
        {
            USART1->CR1 &= ~USART_CR1_TXEIE_TXFNFIE; /* Nothing left to send */
        }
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
  * @brief      Configure the two rings and USART1 (115200 8N1) with its interrupt.
  * @param[in]  half_duplex: 1: the receiver listens to the TX pin (self-test), 0: normal mode.
  * @retval     None.
  */
static void
uart_config (uint32_t half_duplex)
{
    NVIC_DisableIRQ(USART1_IRQn);
    uart_pins_config();
    lwrb_init(&g_rx_rb, g_rx_data, sizeof(g_rx_data));
    lwrb_init(&g_tx_rb, g_tx_data, sizeof(g_tx_data));
    g_discard = false;
    memset((void*)&g_stats, 0, sizeof(g_stats));

    RCC->APB2ENR |= RCC_APB2ENR_USART1EN;
    (void)RCC->APB2ENR;
    USART1->CR1   = 0U;
    USART1->CR2   = 0U;
    USART1->CR3   = USART_CR3_EIE | ((0U != half_duplex) ? USART_CR3_HDSEL : 0U);
    USART1->PRESC = 0U;
    USART1->BRR   = UART_BRR;
    USART1->CR1   = USART_CR1_TE | USART_CR1_RE | USART_CR1_UE;
    USART1->CR1 |= USART_CR1_RXNEIE_RXFNEIE;
    NVIC_SetPriority(USART1_IRQn, 5U);
    NVIC_EnableIRQ(USART1_IRQn);
}

/**
  * @brief      Put a message in the TX ring, the interrupt sends it.
  * @param[in]  s: message.
  * @param[in]  len: length of the data in bytes.
  * @retval     None.
  */
static void
uart_send (const char* s, uint32_t len)
{
    /* The whole message or nothing: half a line is worse than no line. */
    if (0U == lwrb_write_ex(&g_tx_rb, s, len, NULL, LWRB_FLAG_WRITE_ALL))
    {
        ++g_stats.tx_dropped;
        return;
    }

    /* Data first, then wake the transmitter. */
    USART1->CR1 |= USART_CR1_TXEIE_TXFNFIE;
}

/**
  * @brief      Execute one command line.
  * @param[in]  line: null-terminated line.
  * @retval     None.
  */
static void
uart_handle_command (const char* line)
{
    ++g_line_count;
    if (0 == strncmp(line, "led on", 6U))
    {
        led_bsp_on(LED_HEARTBEAT);
        uart_send("OK led on\r\n", 11U);
    }
    else if (0 == strncmp(line, "led off", 7U))
    {
        led_bsp_off(LED_HEARTBEAT);
        uart_send("OK led off\r\n", 12U);
    }
    else
    {
        uart_send("? led on | led off\r\n", 20U);
    }
}

/**
  * @brief  Take at most one line out of the RX ring and execute it.
  * @param  None.
  * @retval None.
  */
static void
uart_rx_process (void)
{
    lwrb_sz_t idx;
    uint8_t b;

    if (g_discard)
    {
        while (0U != lwrb_read(&g_rx_rb, &b, 1U))
        {
            if ((uint8_t)'\n' == b)
            {
                g_discard = false;
                break;
            }
        }
        return;
    }

    if (0U != lwrb_find(&g_rx_rb, "\n", 1U, 0U, &idx))
    {
        lwrb_sz_t len = idx + 1U;

        if (len < sizeof(g_line))
        {
            (void)lwrb_read(&g_rx_rb, g_line, len);
            g_line[len] = 0;
            uart_handle_command(g_line);
        }
        else
        {
            (void)lwrb_skip(&g_rx_rb, len); /* Too long: drop this line */
            ++g_stats.line_overflow;
        }
    }
    else if (0U == lwrb_get_free(&g_rx_rb))
    {
        /* Full and still no new line: it will never fit. */
        (void)lwrb_skip(&g_rx_rb, lwrb_get_full(&g_rx_rb));
        ++g_stats.line_overflow;
        g_discard = true;
    }
}

/* END OF FILE ************************************************************************************/
