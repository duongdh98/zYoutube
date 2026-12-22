/**
  **************************************************************************************************
  * @file   zapp.h
  * @brief  Starting point of this example (bare-metal, no RTOS).
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef _ZAPP_H
#define _ZAPP_H

#ifdef __cplusplus
extern "C" {
#endif

/* Public macros ---------------------------------------------------------------------------------*/

#define ZAPP_NAME                           "2.N52_PeripheralInterface"

/* Public function prototypes --------------------------------------------------------------------*/

/**
  * @brief  Open the board, run the self-test of the episode, show the result (RTT and LED), then
  *         set up the live part. Call once from main() before the main loop.
  */
void
zapp_open (void);

/**
  * @brief  Main loop body: one pass of the live part. Call it forever from main().
  */
void
zapp_process (void);

#ifdef __cplusplus
}
#endif

#endif /* _ZAPP_H */

/* END OF FILE ************************************************************************************/
