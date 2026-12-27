/**
  **************************************************************************************************
  * @file   main.c
  * @brief  main for this project (bare-metal, no RTOS).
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

/* Global */
#include "zcfg.h"

/* Application */
#include "zapp.h"

/* Public function bodies ------------------------------------------------------------------------*/

/**@brief Function for application main entry. */
int main(void)
{
    zapp_open();

    for (;;)
    {
        zapp_process();
    }
}

/* END OF FILE ************************************************************************************/
