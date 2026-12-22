/**
  **************************************************************************************************
  * @file   sdk_config.h
  * @brief  Configuration of the nRF5 SDK files of this example. Only the options that are used are
  *         here, the other SDK modules are neither copied nor enabled.
  * @by     duonghd | 22-Dec-2026
  **************************************************************************************************
  * nRF52_Seri: one example for each nRF52840 video, same structure as nRF_FWCoreNonOS.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef SDK_CONFIG_H
#define SDK_CONFIG_H

/* Log: nrf_log over SEGGER RTT ------------------------------------------------------------------*/

#define NRF_LOG_ENABLED                                1     /* 0: no log at all */
#define NRF_LOG_DEFAULT_LEVEL                          3     /* 1 Error, 2 Warn, 3 Info, 4 Debug */
#define NRF_LOG_DEFERRED                               0     /* 0: printed at once */
#define NRF_LOG_NON_DEFFERED_CRITICAL_REGION_ENABLED   0     /* No log in the interrupts */
#define NRF_LOG_BUFSIZE                                256   /* Bytes, power of 2 */
#define NRF_LOG_ALLOW_OVERFLOW                         1
#define NRF_LOG_MSGPOOL_ELEMENT_SIZE                   20
#define NRF_LOG_MSGPOOL_ELEMENT_COUNT                  8
#define NRF_LOG_FILTERS_ENABLED                        0
#define NRF_LOG_CLI_CMDS                               0
#define NRF_LOG_USES_COLORS                            0
#define NRF_LOG_USES_TIMESTAMP                         0
#define NRF_LOG_TIMESTAMP_DEFAULT_FREQUENCY            0
#define NRF_LOG_STR_FORMATTER_TIMESTAMP_FORMAT_ENABLED 0
#define NRF_LOG_STR_PUSH_BUFFER_SIZE                   128

/* Log back-ends ---------------------------------------------------------------------------------*/

#define NRF_LOG_BACKEND_RTT_ENABLED                    1
#define NRF_LOG_BACKEND_RTT_TEMP_BUFFER_SIZE           64
#define NRF_LOG_BACKEND_RTT_TX_RETRY_DELAY_MS          1
#define NRF_LOG_BACKEND_RTT_TX_RETRY_CNT               3
#define NRF_LOG_BACKEND_UART_ENABLED                   0

/* SEGGER RTT ------------------------------------------------------------------------------------*/

#define SEGGER_RTT_CONFIG_BUFFER_SIZE_UP               4096  /* Bytes */
#define SEGGER_RTT_CONFIG_MAX_NUM_UP_BUFFERS           1
#define SEGGER_RTT_CONFIG_BUFFER_SIZE_DOWN             16    /* Bytes */
#define SEGGER_RTT_CONFIG_MAX_NUM_DOWN_BUFFERS         1
#define SEGGER_RTT_CONFIG_DEFAULT_MODE                 0     /* 0: skip when the buffer is full */

/* Libraries needed by nrf_log -------------------------------------------------------------------*/

#define NRF_BALLOC_ENABLED                             1
#define NRF_BALLOC_CONFIG_DEBUG_ENABLED                0
#define NRF_BALLOC_CLI_CMDS                            0
#define NRF_MEMOBJ_ENABLED                             1
#define NRF_FPRINTF_ENABLED                            1
#define NRF_FPRINTF_FLAG_AUTOMATIC_CR_ON_LF_ENABLED    1
#define NRF_FPRINTF_DOUBLE_ENABLED                     0

#endif /* SDK_CONFIG_H */

/* END OF FILE ************************************************************************************/
