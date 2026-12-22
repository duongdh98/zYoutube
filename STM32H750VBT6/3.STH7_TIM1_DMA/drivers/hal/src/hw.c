/**
  **************************************************************************************************
  * @file   hw.c
  * @brief  Hardware initialization: MPU, HAL, system clock (PLL1 from HSI, SYSCLK 480 MHz,
  *         HCLK 240 MHz, APB1..4 120 MHz).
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

#include "hw.h"

/* ST driver. */
#include "stm32h7xx_hal.h"

/* Private macros --------------------------------------------------------------------------------*/

/* Private data types ----------------------------------------------------------------------------*/

/* Private variables -----------------------------------------------------------------------------*/

/* Private function prototypes -------------------------------------------------------------------*/

static void
hw_mpu_config (void);

static void
hw_sysclk_config (void);

static void
hw_error (void);

/* Public function bodies ------------------------------------------------------------------------*/

/**
  * @brief      Initializes the MPU, the HAL and the system clock.
  * @note       Loops forever if a clock configuration fails.
  * @param      None.
  * @retval     None.
  */
void
hw_open (void)
{
    /* MPU configuration. */
    hw_mpu_config();

    /* Reset of all peripherals, initializes the Flash interface and the SysTick. */
    HAL_Init();

    /* SYSCFG clock: needed by the voltage scale 0 (overdrive) setting. */
    __HAL_RCC_SYSCFG_CLK_ENABLE();

    /* Configure the system clock. */
    hw_sysclk_config();
    return;
}

/* Private function bodies -----------------------------------------------------------------------*/

/**
  * @brief      Configures MPU region 0 (whole 4 GB, sub-regions mask 0x87) as no access and not
  *             executable, then enables the MPU with the default privileged memory map.
  * @note       Blocks speculative accesses to the unused address space (CubeMX default).
  * @param      None.
  * @retval     None.
  */
static void
hw_mpu_config (void)
{
    MPU_Region_InitTypeDef MPU_InitStruct = {0};

    /* Disables the MPU. */
    HAL_MPU_Disable();

    /* Initializes and configures the region and the memory to be protected. */
    MPU_InitStruct.Enable           = MPU_REGION_ENABLE;
    MPU_InitStruct.Number           = MPU_REGION_NUMBER0;
    MPU_InitStruct.BaseAddress      = 0x0;
    MPU_InitStruct.Size             = MPU_REGION_SIZE_4GB;
    MPU_InitStruct.SubRegionDisable = 0x87;
    MPU_InitStruct.TypeExtField     = MPU_TEX_LEVEL0;
    MPU_InitStruct.AccessPermission = MPU_REGION_NO_ACCESS;
    MPU_InitStruct.DisableExec      = MPU_INSTRUCTION_ACCESS_DISABLE;
    MPU_InitStruct.IsShareable      = MPU_ACCESS_SHAREABLE;
    MPU_InitStruct.IsCacheable      = MPU_ACCESS_NOT_CACHEABLE;
    MPU_InitStruct.IsBufferable     = MPU_ACCESS_NOT_BUFFERABLE;
    HAL_MPU_ConfigRegion(&MPU_InitStruct);

    /* Enables the MPU. */
    HAL_MPU_Enable(MPU_PRIVILEGED_DEFAULT);
    return;
}

/**
  * @brief      Configures the LDO supply, voltage scale 0, PLL1 from HSI 64 MHz
  *             (M = 4, N = 60, P = 2: SYSCLK 480 MHz) and the bus dividers (AHB /2, APB1..4 /2).
  * @note       Loops forever (hw_error) if a configuration fails.
  * @param      None.
  * @retval     None.
  */
static void
hw_sysclk_config (void)
{
    RCC_OscInitTypeDef RCC_OscInitStruct = {0};
    RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

    /* Supply configuration update enable. */
    HAL_PWREx_ConfigSupply(PWR_LDO_SUPPLY);

    /* Configure the main internal regulator output voltage. */
    __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE0);
    while (!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

    /* Initializes the RCC oscillators. */
    RCC_OscInitStruct.OscillatorType      = RCC_OSCILLATORTYPE_HSI;
    RCC_OscInitStruct.HSIState            = RCC_HSI_DIV1;
    RCC_OscInitStruct.HSICalibrationValue = RCC_HSICALIBRATION_DEFAULT;
    RCC_OscInitStruct.PLL.PLLState        = RCC_PLL_ON;
    RCC_OscInitStruct.PLL.PLLSource       = RCC_PLLSOURCE_HSI;
    RCC_OscInitStruct.PLL.PLLM            = 4;
    RCC_OscInitStruct.PLL.PLLN            = 60;
    RCC_OscInitStruct.PLL.PLLP            = 2;
    RCC_OscInitStruct.PLL.PLLQ            = 2;
    RCC_OscInitStruct.PLL.PLLR            = 2;
    RCC_OscInitStruct.PLL.PLLRGE          = RCC_PLL1VCIRANGE_3;
    RCC_OscInitStruct.PLL.PLLVCOSEL       = RCC_PLL1VCOWIDE;
    RCC_OscInitStruct.PLL.PLLFRACN        = 0;
    if (HAL_OK != HAL_RCC_OscConfig(&RCC_OscInitStruct))
    {
        hw_error();
    }

    /* Initializes the CPU, AHB and APB buses clocks. */
    RCC_ClkInitStruct.ClockType      = RCC_CLOCKTYPE_HCLK | RCC_CLOCKTYPE_SYSCLK |
                                       RCC_CLOCKTYPE_PCLK1 | RCC_CLOCKTYPE_PCLK2 |
                                       RCC_CLOCKTYPE_D3PCLK1 | RCC_CLOCKTYPE_D1PCLK1;
    RCC_ClkInitStruct.SYSCLKSource   = RCC_SYSCLKSOURCE_PLLCLK;
    RCC_ClkInitStruct.SYSCLKDivider  = RCC_SYSCLK_DIV1;
    RCC_ClkInitStruct.AHBCLKDivider  = RCC_HCLK_DIV2;
    RCC_ClkInitStruct.APB3CLKDivider = RCC_APB3_DIV2;
    RCC_ClkInitStruct.APB1CLKDivider = RCC_APB1_DIV2;
    RCC_ClkInitStruct.APB2CLKDivider = RCC_APB2_DIV2;
    RCC_ClkInitStruct.APB4CLKDivider = RCC_APB4_DIV2;
    if (HAL_OK != HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4))
    {
        hw_error();
    }
    return;
}

/**
  * @brief      Stops the system after a fatal hardware initialization error.
  * @param      None.
  * @retval     None (never returns).
  */
static void
hw_error (void)
{
    __disable_irq();
    for (;;)
    {
    }
}

#ifdef USE_FULL_ASSERT
/**
  * @brief      Reports the source file and line of a failed assert_param.
  * @param[in]  file: source file name.
  * @param[in]  line: source line number.
  * @retval     None.
  */
void
assert_failed (uint8_t* file, uint32_t line)
{
    (void)file;
    (void)line;
    hw_error();
}
#endif /* USE_FULL_ASSERT */

/* END OF FILE ************************************************************************************/
