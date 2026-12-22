/**
  **************************************************************************************************
  * @file   soc_bsp.c
  * @brief  Episode 1 - SoC block diagram. A tour of the chip: identity, memory map, clocks,
  *         EasyDMA and PPI, without any driver.
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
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
#include "soc_bsp.h"

/* SDK log. */
#define NRF_LOG_MODULE_NAME soc
#include "nrf_log.h"
NRF_LOG_MODULE_REGISTER();

/* Private macros --------------------------------------------------------------------------------*/

#define CODE_RAM_BASE 0x00800000u /* second address of the same RAM */
#define DATA_RAM_BASE 0x20000000u
#define TICK_US       1000u

/* Private data types ----------------------------------------------------------------------------*/

/* Data structure of the ECB: read and written by its EasyDMA. */
typedef struct
{
    uint8_t key[16];
    uint8_t cleartext[16];
    uint8_t ciphertext[16];
} ecb_block_t;

/* Private variables -----------------------------------------------------------------------------*/

/* Constants stay in the flash, EasyDMA cannot read them there (FIPS-197, C.1). */
static const uint8_t flash_key[16]    = { 0x00, 0x01, 0x02, 0x03, 0x04, 0x05, 0x06, 0x07,
                                          0x08, 0x09, 0x0A, 0x0B, 0x0C, 0x0D, 0x0E, 0x0F };
static const uint8_t flash_text[16]   = { 0x00, 0x11, 0x22, 0x33, 0x44, 0x55, 0x66, 0x77,
                                          0x88, 0x99, 0xAA, 0xBB, 0xCC, 0xDD, 0xEE, 0xFF };
static const uint8_t flash_cipher[16] = { 0x69, 0xC4, 0xE0, 0xD8, 0x6A, 0x7B, 0x04, 0x30,
                                          0xD8, 0xCD, 0xB7, 0x80, 0x70, 0xB4, 0xC5, 0x5A };
static ecb_block_t ecb; /* in RAM, for the EasyDMA */
static volatile uint32_t ram_word;

/* Private function prototypes -------------------------------------------------------------------*/

static void soc_print (void);
static void tick_start (uint32_t period_us);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
soc_bsp_selftest (void)
{
    volatile uint32_t* code_ram;
    uint32_t guard;
    uint32_t count;

    soc_print();

    /* 1. The chip says who it is */
    if (NRF_FICR->INFO.PART != FICR_INFO_PART_PART_N52840)
    {
        return 1;
    }
    if (NRF_FICR->CODEPAGESIZE != 4096u || NRF_FICR->CODESIZE != 256u)
    {
        return 1;
    }

    /* 2. One RAM, two addresses: data at 0x20000000, code at 0x00800000 */
    code_ram = (volatile uint32_t*)((uint32_t)&ram_word - DATA_RAM_BASE + CODE_RAM_BASE);
    ram_word = 0xCAFE1234u;
    __DSB();
    if (*code_ram != 0xCAFE1234u)
    {
        return 2;
    }

    /* 3. The crystal: one task, one event. No clock gate to open first */
    NRF_CLOCK->EVENTS_HFCLKSTARTED = 0;
    NRF_CLOCK->TASKS_HFCLKSTART    = 1;
    for (guard = 0; NRF_CLOCK->EVENTS_HFCLKSTARTED == 0 && guard < 100u; guard++)
    {
        delay_bsp_us(100u);
    }
    if ((NRF_CLOCK->HFCLKSTAT & CLOCK_HFCLKSTAT_SRC_Msk)
        != (CLOCK_HFCLKSTAT_SRC_Xtal << CLOCK_HFCLKSTAT_SRC_Pos))
    {
        return 3;
    }

    /* 4. The 32.768 kHz clock. The source is locked while it runs: a bootloader may have started it
     */
    if ((NRF_CLOCK->LFCLKSTAT & CLOCK_LFCLKSTAT_STATE_Msk) == 0u)
    {
        NRF_CLOCK->LFCLKSRC            = CLOCK_LFCLKSRC_SRC_RC << CLOCK_LFCLKSRC_SRC_Pos;
        NRF_CLOCK->EVENTS_LFCLKSTARTED = 0;
        NRF_CLOCK->TASKS_LFCLKSTART    = 1;
        for (guard = 0; NRF_CLOCK->EVENTS_LFCLKSTARTED == 0 && guard < 100u; guard++)
        {
            delay_bsp_us(100u);
        }
    }
    if ((NRF_CLOCK->LFCLKSTAT & CLOCK_LFCLKSTAT_STATE_Msk) == 0u)
    {
        return 4;
    }

    /* 5. EasyDMA reaches the RAM only: copy the constants first, then give the pointer */
    memcpy(ecb.key, flash_key, sizeof ecb.key);
    memcpy(ecb.cleartext, flash_text, sizeof ecb.cleartext);
    NRF_ECB->ECBDATAPTR    = (uint32_t)&ecb;
    NRF_ECB->EVENTS_ENDECB = 0;
    __DSB();
    NRF_ECB->TASKS_STARTECB = 1;
    for (guard = 0; NRF_ECB->EVENTS_ENDECB == 0 && guard < 100u; guard++)
    {
        delay_bsp_us(1u);
    }
    __DSB();
    if (memcmp(ecb.ciphertext, flash_cipher, sizeof ecb.ciphertext) != 0)
    {
        return 5;
    }

    /* 6. PPI: TIMER1 rings, TIMER2 counts. The CPU takes no part in it */
    NRF_TIMER2->TASKS_STOP  = 1;
    NRF_TIMER2->MODE        = TIMER_MODE_MODE_Counter;
    NRF_TIMER2->BITMODE     = TIMER_BITMODE_BITMODE_32Bit;
    NRF_TIMER2->TASKS_CLEAR = 1;
    NRF_TIMER2->TASKS_START = 1;
    NRF_PPI->CH[0].EEP      = (uint32_t)&NRF_TIMER1->EVENTS_COMPARE[0];
    NRF_PPI->CH[0].TEP      = (uint32_t)&NRF_TIMER2->TASKS_COUNT;
    NRF_PPI->CHENSET        = PPI_CHENSET_CH0_Msk;
    tick_start(TICK_US);
    delay_bsp_us(10u * TICK_US + TICK_US / 2u);
    NRF_TIMER1->TASKS_STOP       = 1;
    NRF_TIMER2->TASKS_CAPTURE[0] = 1;
    count                        = NRF_TIMER2->CC[0];
    NRF_PPI->CHENCLR             = PPI_CHENCLR_CH0_Msk;
    NRF_TIMER2->TASKS_STOP       = 1;
    NRF_LOG_INFO("TIMER2 counted %u events in 10.5 ms, expect 10", count);
    if (count != 10u)
    {
        return 6;
    }

    return 0;
}

/**
  * @brief  TIMER1, PPI and GPIOTE toggle the LED every 500 ms.
  * @param  None.
  * @retval None.
  */
void
soc_bsp_open (void)
{
    NRF_GPIOTE->CONFIG[0] = (GPIOTE_CONFIG_MODE_Task << GPIOTE_CONFIG_MODE_Pos)
                          | (LED_BSP_HEARTBEAT << GPIOTE_CONFIG_PSEL_Pos)
                          | (GPIOTE_CONFIG_POLARITY_Toggle << GPIOTE_CONFIG_POLARITY_Pos);
    NRF_PPI->CH[0].EEP    = (uint32_t)&NRF_TIMER1->EVENTS_COMPARE[0];
    NRF_PPI->CH[0].TEP    = (uint32_t)&NRF_GPIOTE->TASKS_OUT[0];
    NRF_PPI->CHENSET      = PPI_CHENSET_CH0_Msk;
    tick_start(500000u);
}

/**
  * @brief  The CPU sleeps, the peripherals blink the LED on their own.
  * @param  None.
  * @retval None.
  */
void
soc_bsp_process (void)
{
    __WFE();
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief  Print the identity of the chip and its memory map.
  * @param  None.
  * @retval None.
  */
static void
soc_print (void)
{
    NRF_LOG_INFO("nRF%X, variant 0x%08X, package 0x%X", NRF_FICR->INFO.PART, NRF_FICR->INFO.VARIANT,
                 NRF_FICR->INFO.PACKAGE);
    NRF_LOG_INFO("flash %u kB (%u pages of %u bytes), RAM %u kB", NRF_FICR->INFO.FLASH,
                 NRF_FICR->CODESIZE, NRF_FICR->CODEPAGESIZE, NRF_FICR->INFO.RAM);
    NRF_LOG_INFO("a constant at 0x%08X, a variable at 0x%08X", (uint32_t)flash_key,
                 (uint32_t)&ram_word);
    NRF_LOG_INFO("FICR 0x%08X, UICR 0x%08X, TIMER1 (APB) 0x%08X, P0 (AHB) 0x%08X", NRF_FICR_BASE,
                 NRF_UICR_BASE, NRF_TIMER1_BASE, NRF_P0_BASE);
}

/**
  * @brief      TIMER1 as a periodic event source: 1 MHz, COMPARE[0] clears the counter.
  * @param[in]  period_us: period in microseconds.
  * @retval     None.
  */
static void
tick_start (uint32_t period_us)
{
    NRF_TIMER1->TASKS_STOP        = 1;
    NRF_TIMER1->TASKS_CLEAR       = 1;
    NRF_TIMER1->MODE              = TIMER_MODE_MODE_Timer;
    NRF_TIMER1->BITMODE           = TIMER_BITMODE_BITMODE_32Bit;
    NRF_TIMER1->PRESCALER         = 4;
    NRF_TIMER1->CC[0]             = period_us;
    NRF_TIMER1->SHORTS            = TIMER_SHORTS_COMPARE0_CLEAR_Msk;
    NRF_TIMER1->EVENTS_COMPARE[0] = 0;
    NRF_TIMER1->TASKS_START       = 1;
}

/* END OF FILE ************************************************************************************/
