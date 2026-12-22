/**
  **************************************************************************************************
  * @file   stm32h7xx_hal_conf.h
  * @brief  HAL configuration: only the modules used by this example are enabled.
  * @by     duonghd | 22-Dec-2026 | Launch for WhiteCat-FWCore (STM32H750VBTx).
  **************************************************************************************************
  * This file is part of WhiteCat-FWCore.
  **************************************************************************************************
  */

/*  Indent using spaces
    Tab width   : 4 spaces
    Line width  : 100 characters
    Line ending : LF (0x0A) */

#ifndef STM32H7xx_HAL_CONF_H
#define STM32H7xx_HAL_CONF_H

#ifdef __cplusplus
extern "C" {
#endif

/* Module selection ------------------------------------------------------------------------------*/

#define HAL_MODULE_ENABLED
#define HAL_CORTEX_MODULE_ENABLED
#define HAL_FLASH_MODULE_ENABLED
#define HAL_GPIO_MODULE_ENABLED
#define HAL_PWR_MODULE_ENABLED
#define HAL_RCC_MODULE_ENABLED

/* Oscillator values -----------------------------------------------------------------------------*/

#define HSE_VALUE                           (25000000UL)    /* External high speed crystal, Hz */
#define HSE_STARTUP_TIMEOUT                 (100UL)         /* ms */
#define CSI_VALUE                           (4000000UL)     /* Internal low power oscillator, Hz */
#define HSI_VALUE                           (64000000UL)    /* Internal high speed oscillator, Hz */
#define LSE_VALUE                           (32768UL)       /* External low speed crystal, Hz */
#define LSE_STARTUP_TIMEOUT                 (5000UL)        /* ms */
#define LSI_VALUE                           (32000UL)       /* Internal low speed oscillator, Hz */
#define EXTERNAL_CLOCK_VALUE                (12288000UL)    /* I2S_CKIN pad, not used */

/* System configuration --------------------------------------------------------------------------*/

#define VDD_VALUE                           (3300UL)        /* mV */
#define TICK_INT_PRIORITY                   (15UL)          /* SysTick: lowest priority */
#define USE_RTOS                            0

/* Includes --------------------------------------------------------------------------------------*/

#include "stm32h7xx_hal_rcc.h"
#include "stm32h7xx_hal_gpio.h"
#include "stm32h7xx_hal_cortex.h"
#include "stm32h7xx_hal_flash.h"
#include "stm32h7xx_hal_pwr.h"

/* Assert selection ------------------------------------------------------------------------------*/

#define assert_param(expr)                  ((void)0U)

#ifdef __cplusplus
}
#endif

#endif /* STM32H7xx_HAL_CONF_H */

/* END OF FILE ************************************************************************************/
