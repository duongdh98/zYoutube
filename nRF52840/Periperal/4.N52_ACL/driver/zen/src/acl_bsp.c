/**
  **************************************************************************************************
  * @file   acl_bsp.c
  * @brief  Episode 4 - ACL. Lock one flash page against reads and one against writes, then watch
  *         the bus fault.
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
#include "acl_bsp.h"

/* SDK log. */
#define NRF_LOG_MODULE_NAME acl
#include "nrf_log.h"
NRF_LOG_MODULE_REGISTER();

/* Private macros --------------------------------------------------------------------------------*/

#define PAGE_SIZE  4096u
#define PAGE_WORDS (PAGE_SIZE / 4u)
#define N_REGION   8u
#define SECRET     0x3FA2910Cu
#define BOOT_MARK  0xB0070001u
#define NAKED      __attribute__((naked))

/* Private variables -----------------------------------------------------------------------------*/

/* Two flash pages of our own: a region is made of whole pages, so nothing else may live there. */
static const volatile uint32_t key_page[PAGE_WORDS] __attribute__((aligned(4096))) = { SECRET };
static const volatile uint32_t boot_page[PAGE_WORDS]
    __attribute__((aligned(4096))) = { BOOT_MARK, 0xFFFFFFFFu };
static volatile uint32_t faults;         /* bus faults caught */
static volatile uint32_t fault_expected; /* 1 around the accesses that may fail */

/* Private function prototypes -------------------------------------------------------------------*/

static __USED void acl_bus_fault (uint32_t* frame);
static int acl_free_region (void);
static void acl_protect (uint32_t n, uint32_t addr, uint32_t perm);
static uint32_t guarded_read (const volatile uint32_t* p);
static void guarded_write (const volatile uint32_t* p, uint32_t value);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Self-test of the episode, the steps are listed in README.md.
  * @param  None.
  * @retval 0 when all the steps passed, otherwise the number of the first step that failed.
  */
int
acl_bsp_selftest (void)
{
    int key_region;
    int boot_region;
    uint32_t count;

    faults = 0u;
    SCB->SHCSR |= SCB_SHCSR_BUSFAULTENA_Msk;
    SCnSCB->ACTLR |= SCnSCB_ACTLR_DISDEFWBUF_Msk; /* a write fault points at its own instruction */
    __DSB();
    __ISB();

    /* 1. Nothing is locked after the reset: the secret is readable */
    if (guarded_read(&key_page[0]) != SECRET || faults != 0u)
    {
        return 1;
    }

    /* 2. Key page: no read, no write. ADDR, SIZE and PERM are read back */
    key_region = acl_free_region();
    if (key_region < 0)
    {
        return 2;
    }
    acl_protect((uint32_t)key_region, (uint32_t)key_page,
                (ACL_ACL_PERM_READ_Disable << ACL_ACL_PERM_READ_Pos)
                    | (ACL_ACL_PERM_WRITE_Disable << ACL_ACL_PERM_WRITE_Pos));
    if (NRF_ACL->ACL[key_region].ADDR != (uint32_t)key_page
        || NRF_ACL->ACL[key_region].SIZE != PAGE_SIZE)
    {
        return 2;
    }

    /* 3. The read is blocked and raises a bus fault */
    count = faults;
    if (guarded_read(&key_page[0]) == SECRET || faults != count + 1u)
    {
        return 3;
    }

    /* 4. Boot page: readable, not writable. The word at 0xFFFFFFFF could be programmed */
    boot_region = acl_free_region();
    if (boot_region < 0)
    {
        return 4;
    }
    acl_protect((uint32_t)boot_region, (uint32_t)boot_page,
                ACL_ACL_PERM_WRITE_Disable << ACL_ACL_PERM_WRITE_Pos);
    count = faults;
    guarded_write(&boot_page[1], 0x00000000u);
    NRF_LOG_INFO("regions %d and %d, faults on the write %u", key_region, boot_region,
                 (faults - count));
    if (guarded_read(&boot_page[1]) != 0xFFFFFFFFu)
    {
        return 4;
    }
    if (guarded_read(&boot_page[0]) != BOOT_MARK)
    {
        return 4;
    }

    /* 5. The registers are written once: the lock cannot be opened before the reset */
    NRF_ACL->ACL[key_region].PERM = 0u;
    NRF_ACL->ACL[key_region].SIZE = 0u;
    __DSB();
    __ISB();
    count = faults;
    if (guarded_read(&key_page[0]) == SECRET || faults != count + 1u)
    {
        return 5;
    }

    return 0;
}

/**
  * @brief  Nothing to set up: the locks stay closed until the next reset.
  * @param  None.
  * @retval None.
  */
void
acl_bsp_open (void)
{
    NRF_LOG_INFO("%u bus faults so far", faults);
}

/**
  * @brief  Every second: knock at the key page, the bus fault answers.
  * @param  None.
  * @retval None.
  */
void
acl_bsp_process (void)
{
    uint32_t count = faults;

    if (guarded_read(&key_page[0]) != SECRET && faults == count + 1u)
    {
        led_bsp_toggle(LED_HEARTBEAT);
    }
    NRF_LOG_INFO("read blocked, %u bus faults", faults);
    delay_bsp_ms(1000u);
}

/**
  * @brief  Give the exception frame to acl_bus_fault(). Only the main stack is used here.
  * @param  None.
  * @retval None.
  */
NAKED void
BusFault_Handler (void)
{
    __asm volatile("mrs r0, msp      \n"
                   "b   acl_bus_fault\n");
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief      Count the fault, then step over the instruction that caused it.
  * @param[in]  frame: stacked registers R0-R3, R12, LR, PC, xPSR.
  * @retval     None.
  */
static __USED void
acl_bus_fault (uint32_t* frame)
{
    uint32_t status = SCB->CFSR;

    SCB->CFSR = status; /* write 1 to clear */

    /* Not one of our tests: a real bug, stop here for the debugger */
    if (!fault_expected)
    {
        for (;;)
        {
        }
    }

    faults = faults + 1u;

    /* Imprecise: the instruction has already completed, nothing to step over */
    if (status & SCB_CFSR_IMPRECISERR_Msk)
    {
        return;
    }

    /* frame[6] is the stacked PC. A Thumb-2 instruction is 4 bytes long when its first half-word
       starts with 11101, 11110 or 11111, otherwise 2 bytes */
    frame[6] += ((*(const uint16_t*)frame[6] >> 11) >= 0x1Du) ? 4u : 2u;
}

/**
  * @brief  Find a region which is still free, a bootloader may already use some.
  * @param  None.
  * @retval Number of the region, -1: all the regions are used.
  */
static int
acl_free_region (void)
{
    for (uint32_t n = 0u; n < N_REGION; ++n)
    {
        if (NRF_ACL->ACL[n].SIZE == 0u && NRF_ACL->ACL[n].PERM == 0u)
        {
            return (int)n;
        }
    }

    return -1;
}

/**
  * @brief      Protect one page until the next reset.
  * @param[in]  n: number of the region.
  * @param[in]  addr: first address of the page.
  * @param[in]  perm: value of PERM, a bit at 1 blocks the access.
  * @retval     None.
  */
static void
acl_protect (uint32_t n, uint32_t addr, uint32_t perm)
{
    NRF_ACL->ACL[n].ADDR = addr;
    NRF_ACL->ACL[n].SIZE = PAGE_SIZE;
    NRF_ACL->ACL[n].PERM = perm;
    __DSB(); /* in force 2 CPU cycles later */
    __ISB();
}

/**
  * @brief      Read a word that may be protected.
  * @param[in]  p: address in the flash.
  * @retval     The word, 0 when the read ended in a bus fault.
  */
static uint32_t
guarded_read (const volatile uint32_t* p)
{
    uint32_t before = faults;
    volatile uint32_t value;

    fault_expected = 1u;
    __DSB();
    value = *p;
    __DSB();
    fault_expected = 0u;

    return (faults != before) ? 0u : value;
}

/**
  * @brief      Try to program a word that may be protected.
  * @param[in]  p: address in the flash.
  * @param[in]  value: word to program.
  * @retval     None.
  */
static void
guarded_write (const volatile uint32_t* p, uint32_t value)
{
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Wen << NVMC_CONFIG_WEN_Pos;
    while (NRF_NVMC->READY == NVMC_READY_READY_Busy)
    {
    }
    fault_expected = 1u;
    __DSB();
    *(volatile uint32_t*)(uint32_t)p = value;
    __DSB();
    fault_expected = 0u;
    while (NRF_NVMC->READY == NVMC_READY_READY_Busy)
    {
    }
    NRF_NVMC->CONFIG = NVMC_CONFIG_WEN_Ren << NVMC_CONFIG_WEN_Pos;
    while (NRF_NVMC->READY == NVMC_READY_READY_Busy)
    {
    }
}

/* END OF FILE ************************************************************************************/
