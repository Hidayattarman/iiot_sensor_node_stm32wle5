/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file    radio_board_if.c
  * @author  MCD Application Team
  * @brief   This file provides an interface layer between MW and Radio Board
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Includes ------------------------------------------------------------------*/
#include "radio_board_if.h"

/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* External variables ---------------------------------------------------------*/
/* USER CODE BEGIN EV */

/* USER CODE END EV */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#if (E77_RF_TXEN_ACTIVE_HIGH != 0U)
#define E77_RF_TXEN_ON_LEVEL        GPIO_PIN_SET
#define E77_RF_TXEN_OFF_LEVEL       GPIO_PIN_RESET
#else
#define E77_RF_TXEN_ON_LEVEL        GPIO_PIN_RESET
#define E77_RF_TXEN_OFF_LEVEL       GPIO_PIN_SET
#endif

#if (E77_RF_RXEN_ACTIVE_HIGH != 0U)
#define E77_RF_RXEN_ON_LEVEL        GPIO_PIN_SET
#define E77_RF_RXEN_OFF_LEVEL       GPIO_PIN_RESET
#else
#define E77_RF_RXEN_ON_LEVEL        GPIO_PIN_RESET
#define E77_RF_RXEN_OFF_LEVEL       GPIO_PIN_SET
#endif
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
/* USER CODE BEGIN PFP */
static void E77_RfSwitchOff(void);
/* USER CODE END PFP */

/* Exported functions --------------------------------------------------------*/
int32_t RBI_Init(void)
{
  /* USER CODE BEGIN RBI_Init_1 */
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  /* E77-900M22S: PA6 = RF_TXEN, PA7 = RF_RXEN */
  __HAL_RCC_GPIOA_CLK_ENABLE();

  E77_RfSwitchOff();

  GPIO_InitStruct.Mode  = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull  = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;

  GPIO_InitStruct.Pin = RF_TXEN_Pin;
  HAL_GPIO_Init(RF_TXEN_GPIO_Port, &GPIO_InitStruct);

  GPIO_InitStruct.Pin = RF_RXEN_Pin;
  HAL_GPIO_Init(RF_RXEN_GPIO_Port, &GPIO_InitStruct);

  E77_RfSwitchOff();
  /* USER CODE END RBI_Init_1 */
#if defined(USE_BSP_DRIVER)
  return BSP_RADIO_Init();
#else
  int32_t retcode = 0;
  /* USER CODE BEGIN RBI_Init_2 */

  /* USER CODE END RBI_Init_2 */
  return retcode;
#endif  /* USE_BSP_DRIVER */
}

int32_t RBI_DeInit(void)
{
  /* USER CODE BEGIN RBI_DeInit_1 */
  E77_RfSwitchOff();
  HAL_GPIO_DeInit(RF_TXEN_GPIO_Port, RF_TXEN_Pin);
  HAL_GPIO_DeInit(RF_RXEN_GPIO_Port, RF_RXEN_Pin);
  /* USER CODE END RBI_DeInit_1 */
#if defined(USE_BSP_DRIVER)
  return BSP_RADIO_DeInit();
#else
  int32_t retcode = 0;
  /* USER CODE BEGIN RBI_DeInit_2 */

  /* USER CODE END RBI_DeInit_2 */
  return retcode;
#endif /* USE_BSP_DRIVER */
}

int32_t RBI_ConfigRFSwitch(RBI_Switch_TypeDef Config)
{
  /* USER CODE BEGIN RBI_ConfigRFSwitch_1 */
  switch (Config)
  {
    case RBI_SWITCH_RX:
      /* RX: RF_TXEN=0, RF_RXEN=1 */
      HAL_GPIO_WritePin(RF_TXEN_GPIO_Port, RF_TXEN_Pin, E77_RF_TXEN_OFF_LEVEL);
      HAL_GPIO_WritePin(RF_RXEN_GPIO_Port, RF_RXEN_Pin, E77_RF_RXEN_ON_LEVEL);
      break;

    case RBI_SWITCH_RFO_LP:
    case RBI_SWITCH_RFO_HP:
      /* TX: RF_TXEN=1, RF_RXEN=0 */
      HAL_GPIO_WritePin(RF_TXEN_GPIO_Port, RF_TXEN_Pin, E77_RF_TXEN_ON_LEVEL);
      HAL_GPIO_WritePin(RF_RXEN_GPIO_Port, RF_RXEN_Pin, E77_RF_RXEN_OFF_LEVEL);
      break;

    case RBI_SWITCH_OFF:
    default:
      E77_RfSwitchOff();
      break;
  }
  /* USER CODE END RBI_ConfigRFSwitch_1 */
#if defined(USE_BSP_DRIVER)
  return BSP_RADIO_ConfigRFSwitch((BSP_RADIO_Switch_TypeDef) Config);
#else
  int32_t retcode = 0;
  /* USER CODE BEGIN RBI_ConfigRFSwitch_2 */

  /* USER CODE END RBI_ConfigRFSwitch_2 */
  return retcode;
#endif /* USE_BSP_DRIVER */
}

int32_t RBI_GetTxConfig(void)
{
  /* USER CODE BEGIN RBI_GetTxConfig_1 */

  /* USER CODE END RBI_GetTxConfig_1 */
#if defined(USE_BSP_DRIVER)
  return BSP_RADIO_GetTxConfig();
#else
  int32_t retcode = RBI_CONF_RFO;
  /* USER CODE BEGIN RBI_GetTxConfig_2 */

  /* USER CODE END RBI_GetTxConfig_2 */
  return retcode;
#endif  /* USE_BSP_DRIVER */
}

int32_t RBI_IsTCXO(void)
{
  /* USER CODE BEGIN RBI_IsTCXO_1 */

  /* USER CODE END RBI_IsTCXO_1 */
#if defined(USE_BSP_DRIVER)
  return BSP_RADIO_IsTCXO();
#else
  int32_t retcode = IS_TCXO_SUPPORTED;
  /* USER CODE BEGIN RBI_IsTCXO_2 */

  /* USER CODE END RBI_IsTCXO_2 */
  return retcode;
#endif  /* USE_BSP_DRIVER */
}

int32_t RBI_IsDCDC(void)
{
  /* USER CODE BEGIN RBI_IsDCDC_1 */

  /* USER CODE END RBI_IsDCDC_1 */
#if defined(USE_BSP_DRIVER)
  return BSP_RADIO_IsDCDC();
#else
  int32_t retcode = IS_DCDC_SUPPORTED;
  /* USER CODE BEGIN RBI_IsDCDC_2 */

  /* USER CODE END RBI_IsDCDC_2 */
  return retcode;
#endif  /* USE_BSP_DRIVER */
}

int32_t RBI_GetRFOMaxPowerConfig(RBI_RFOMaxPowerConfig_TypeDef Config)
{
  /* USER CODE BEGIN RBI_GetRFOMaxPowerConfig_1 */

  /* USER CODE END RBI_GetRFOMaxPowerConfig_1 */
#if defined(USE_BSP_DRIVER)
  return BSP_RADIO_GetRFOMaxPowerConfig((BSP_RADIO_RFOMaxPowerConfig_TypeDef) Config);
#else
  int32_t ret = 0;
  /* USER CODE BEGIN RBI_GetRFOMaxPowerConfig_2 */
  if (Config == RBI_RFO_LP_MAXPOWER)
  {
    ret = 15; /* dBm */
  }
  else
  {
    ret = 22; /* dBm */
  }
  /* USER CODE END RBI_GetRFOMaxPowerConfig_2 */
  return ret;
#endif  /* USE_BSP_DRIVER */
}
/* USER CODE BEGIN EF */

/* USER CODE END EF */

/* Private Functions Definition -----------------------------------------------*/
/* USER CODE BEGIN PrFD */
static void E77_RfSwitchOff(void)
{
  HAL_GPIO_WritePin(RF_TXEN_GPIO_Port, RF_TXEN_Pin, E77_RF_TXEN_OFF_LEVEL);
  HAL_GPIO_WritePin(RF_RXEN_GPIO_Port, RF_RXEN_Pin, E77_RF_RXEN_OFF_LEVEL);
}
/* USER CODE END PrFD */
