/**
  **************************************************************************************************
  * @file   main.c
  * @brief  Main entry point of this example (bare-metal, no RTOS).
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

/* Hardware. */
#include "hw.h"

/* Application. */
#include "zapp.h"

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief  Initializes the hardware, opens the application and runs its main loop.
  * @param  None.
  * @retval None (never returns).
  */
int
main (void)
{
    hw_open();
    zapp_open();

    for (;;)
    {
        zapp_process();
    }
}

/* END OF FILE ************************************************************************************/
