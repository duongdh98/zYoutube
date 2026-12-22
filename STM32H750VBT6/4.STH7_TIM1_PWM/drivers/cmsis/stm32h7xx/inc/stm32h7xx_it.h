/**
  **************************************************************************************************
  * @file   stm32h7xx_it.h
  * @brief  Exception handlers of the core.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _STM32H7XX_IT_H
#define _STM32H7XX_IT_H

#ifdef __cplusplus
extern "C" {
#endif

/* Public function prototypes --------------------------------------------------------------------*/

void
NMI_Handler (void);

void
HardFault_Handler (void);

void
MemManage_Handler (void);

void
BusFault_Handler (void);

void
UsageFault_Handler (void);

void
SVC_Handler (void);

void
DebugMon_Handler (void);

void
PendSV_Handler (void);

void
SysTick_Handler (void);

#ifdef __cplusplus
}
#endif

#endif /* _STM32H7XX_IT_H */

/* END OF FILE ************************************************************************************/
