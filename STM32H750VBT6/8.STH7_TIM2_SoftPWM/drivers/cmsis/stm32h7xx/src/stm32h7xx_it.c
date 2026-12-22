/**
  **************************************************************************************************
  * @file   stm32h7xx_it.c
  * @brief  Exception handlers of the core. The interrupt handlers of the peripherals are in the BSP file
  *         of the episode.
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

/* Interrupt handlers. */
#include "stm32h7xx_it.h"

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Handles a non-maskable interrupt.
  * @param  None.
  * @retval None.
  */
void
NMI_Handler (void)
{
    for (;;)
    {
    }
}

/**
  * @brief  Handles a hard fault.
  * @param  None.
  * @retval None.
  */
void
HardFault_Handler (void)
{
    for (;;)
    {
    }
}

/**
  * @brief  Handles a memory management fault.
  * @param  None.
  * @retval None.
  */
void
MemManage_Handler (void)
{
    for (;;)
    {
    }
}

/**
  * @brief  Handles a bus fault.
  * @param  None.
  * @retval None.
  */
void
BusFault_Handler (void)
{
    for (;;)
    {
    }
}

/**
  * @brief  Handles a usage fault.
  * @param  None.
  * @retval None.
  */
void
UsageFault_Handler (void)
{
    for (;;)
    {
    }
}

/**
  * @brief  Handles a supervisor call (not used: no RTOS).
  * @param  None.
  * @retval None.
  */
void
SVC_Handler (void)
{
}

/**
  * @brief  Handles a debug monitor event (not used).
  * @param  None.
  * @retval None.
  */
void
DebugMon_Handler (void)
{
}

/**
  * @brief  Handles a pendable service request (not used: no RTOS).
  * @param  None.
  * @retval None.
  */
void
PendSV_Handler (void)
{
}

/**
  * @brief  Handles the system tick: 1 ms time base of the HAL.
  * @param  None.
  * @retval None.
  */
void
SysTick_Handler (void)
{
    HAL_IncTick();
}

/* END OF FILE ************************************************************************************/
