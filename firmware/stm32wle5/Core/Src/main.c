/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.c
  * @brief          : Main program body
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
#include "main.h"
#include "app_lorawan.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "usart_if.h"
#include <stdbool.h>
#include <stdint.h>
#include <string.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#define FRAME_HEADER_0      0xAAU
#define FRAME_HEADER_1      0x55U
#define SENSOR_PAYLOAD_LEN  9U
#define SENSOR_QUEUE_SIZE   8U
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc;

RNG_HandleTypeDef hrng;

RTC_HandleTypeDef hrtc;

SUBGHZ_HandleTypeDef hsubghz;

UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */
volatile uint32_t hse_ready = 0U;

/* Variabel global penerima USART2 PA2/PA3 (pantau di Live Expressions) */
volatile uint8_t  uart2_rx_byte = 0U;
volatile uint8_t  uart2_rx_state = 0U;
volatile uint8_t  uart2_rx_idx = 0U;
volatile uint8_t  uart2_rx_buf[SENSOR_PAYLOAD_LEN] = {0};

volatile uint8_t  latest_sensor_payload[SENSOR_PAYLOAD_LEN] = {0};
volatile bool     latest_sensor_ready = false;
volatile uint32_t uart2_valid_frames = 0U;
volatile uint32_t uart2_crc_errors = 0U;

/* Ring buffer FIFO 8 slot */
static volatile uint8_t sensor_queue[SENSOR_QUEUE_SIZE][SENSOR_PAYLOAD_LEN];
static volatile uint8_t sensor_q_head = 0U;
static volatile uint8_t sensor_q_tail = 0U;
volatile uint8_t  uart2_queue_count = 0U;
volatile uint32_t uart2_queue_dropped = 0U;
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
void MX_GPIO_Init(void);
void MX_ADC_Init(void);
void MX_RTC_Init(void);
void MX_SUBGHZ_Init(void);
void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
static void Sensor_UART2_RxCallback(uint8_t *rxChar, uint16_t size, uint8_t error);
static void Sensor_UART2_ProcessByte(uint8_t b);
static uint8_t CalcCrc8(const volatile uint8_t *data, uint8_t len);
bool SensorBridge_ConsumeLatestPayload(uint8_t out_payload[SENSOR_PAYLOAD_LEN]);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
static void HSE_Init(void)
{
  volatile uint32_t i;
  GPIO_InitTypeDef gpio = {0};

  __HAL_RCC_GPIOB_CLK_ENABLE();
  gpio.Pin = GPIO_PIN_0;
  gpio.Mode = GPIO_MODE_ANALOG;
  gpio.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &gpio);

  /* HSE in crystal mode, VDDTCXO off. */
  CLEAR_BIT(RCC->CR, RCC_CR_HSEON);
  CLEAR_BIT(RCC->CR, RCC_CR_HSEBYPPWR);
  for (i = 0U; i < 200000U; i++)
  {
    __NOP();
  }

  SET_BIT(RCC->CR, RCC_CR_HSEON);
  for (i = 0U; i < 6000000U; i++)
  {
    if ((RCC->CR & RCC_CR_HSERDY) != 0U)
    {
      hse_ready = 1U;
      break;
    }
    __NOP();
  }

  if (hse_ready == 0U)
  {
    /* Keep the MCU alive; the radio will not work without HSE. */
    CLEAR_BIT(RCC->CR, RCC_CR_HSEON);
  }
}
/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{
  /* USER CODE BEGIN 1 */

  /* USER CODE END 1 */

  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  HSE_Init();
  /* USER CODE END SysInit */

  MX_GPIO_Init();
  MX_LoRaWAN_Init();
  /* USER CODE BEGIN 2 */
  vcom_ReceiveInit(Sensor_UART2_RxCallback);
  /* USER CODE END 2 */

  /* USER CODE BEGIN WHILE */
  while (1)
  {
    /* USER CODE END WHILE */
    MX_LoRaWAN_Process();

    /* USER CODE BEGIN 3 */
    if (huart2.RxState == HAL_UART_STATE_READY)
    {
      vcom_ReceiveInit(Sensor_UART2_RxCallback);
    }
    /* USER CODE END 3 */
  }
}

void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  HAL_PWR_EnableBkUpAccess();
  __HAL_RCC_LSEDRIVE_CONFIG(RCC_LSEDRIVE_LOW);
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_LSE|RCC_OSCILLATORTYPE_MSI;
  RCC_OscInitStruct.LSEState = RCC_LSE_ON;
  RCC_OscInitStruct.MSIState = RCC_MSI_ON;
  RCC_OscInitStruct.MSICalibrationValue = RCC_MSICALIBRATION_DEFAULT;
  RCC_OscInitStruct.MSIClockRange = RCC_MSIRANGE_11;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_NONE;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  HAL_RCCEx_EnableMSIPLLMode();

  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK3|RCC_CLOCKTYPE_HCLK
                              |RCC_CLOCKTYPE_SYSCLK|RCC_CLOCKTYPE_PCLK1
                              |RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_MSI;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.AHBCLK3Divider = RCC_SYSCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_2) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_ADC_Init(void)
{
  hadc.Instance = ADC;
  hadc.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc.Init.Resolution = ADC_RESOLUTION_12B;
  hadc.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc.Init.ScanConvMode = ADC_SCAN_DISABLE;
  hadc.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  hadc.Init.LowPowerAutoWait = DISABLE;
  hadc.Init.LowPowerAutoPowerOff = DISABLE;
  hadc.Init.ContinuousConvMode = DISABLE;
  hadc.Init.NbrOfConversion = 1;
  hadc.Init.DiscontinuousConvMode = DISABLE;
  hadc.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc.Init.DMAContinuousRequests = DISABLE;
  hadc.Init.Overrun = ADC_OVR_DATA_OVERWRITTEN;
  hadc.Init.SamplingTimeCommon1 = ADC_SAMPLETIME_160CYCLES_5;
  hadc.Init.SamplingTimeCommon2 = ADC_SAMPLETIME_160CYCLES_5;
  hadc.Init.OversamplingMode = DISABLE;
  hadc.Init.TriggerFrequencyMode = ADC_TRIGGER_FREQ_HIGH;
  if (HAL_ADC_Init(&hadc) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_RTC_Init(void)
{
  RTC_AlarmTypeDef sAlarm = {0};

  hrtc.Instance = RTC;
  hrtc.Init.AsynchPrediv = RTC_PREDIV_A;
  hrtc.Init.OutPut = RTC_OUTPUT_DISABLE;
  hrtc.Init.OutPutRemap = RTC_OUTPUT_REMAP_NONE;
  hrtc.Init.OutPutPolarity = RTC_OUTPUT_POLARITY_HIGH;
  hrtc.Init.OutPutType = RTC_OUTPUT_TYPE_OPENDRAIN;
  hrtc.Init.OutPutPullUp = RTC_OUTPUT_PULLUP_NONE;
  hrtc.Init.BinMode = RTC_BINARY_ONLY;
  if (HAL_RTC_Init(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }

  if (HAL_RTCEx_SetSSRU_IT(&hrtc) != HAL_OK)
  {
    Error_Handler();
  }

  sAlarm.BinaryAutoClr = RTC_ALARMSUBSECONDBIN_AUTOCLR_NO;
  sAlarm.AlarmTime.SubSeconds = 0x0;
  sAlarm.AlarmMask = RTC_ALARMMASK_NONE;
  sAlarm.AlarmSubSecondMask = RTC_ALARMSUBSECONDBINMASK_NONE;
  sAlarm.Alarm = RTC_ALARM_A;
  if (HAL_RTC_SetAlarm_IT(&hrtc, &sAlarm, 0) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_SUBGHZ_Init(void)
{
  hsubghz.Init.BaudratePrescaler = SUBGHZSPI_BAUDRATEPRESCALER_4;
  if (HAL_SUBGHZ_Init(&hsubghz) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_USART2_UART_Init(void)
{
  huart2.Instance = USART2;
  huart2.Init.BaudRate = 115200;
  huart2.Init.WordLength = UART_WORDLENGTH_8B;
  huart2.Init.StopBits = UART_STOPBITS_1;
  huart2.Init.Parity = UART_PARITY_NONE;
  huart2.Init.Mode = UART_MODE_TX_RX;
  huart2.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart2.Init.OverSampling = UART_OVERSAMPLING_16;
  huart2.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart2.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart2.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart2, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart2, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_EnableFifoMode(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
}

void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};

  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOC_CLK_ENABLE();

  HAL_GPIO_WritePin(GPIOA, RF_TXEN_Pin|RF_RXEN_Pin, GPIO_PIN_RESET);

  GPIO_InitStruct.Pin = RF_TXEN_Pin|RF_RXEN_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_VERY_HIGH;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);
}

/* USER CODE BEGIN 4 */
static void Sensor_UART2_RxCallback(uint8_t *rxChar, uint16_t size, uint8_t error)
{
  (void)error;
  if (rxChar == NULL)
  {
    return;
  }

  for (uint16_t i = 0U; i < size; i++)
  {
    uint8_t b = rxChar[i];
    uart2_rx_byte = b;
    Sensor_UART2_ProcessByte(b);
  }
}

static uint8_t CalcCrc8(const volatile uint8_t *data, uint8_t len)
{
  uint8_t crc = 0x00U;
  for (uint8_t i = 0U; i < len; i++)
  {
    crc ^= data[i];
    for (uint8_t bit = 0U; bit < 8U; bit++)
    {
      crc = ((crc & 0x80U) != 0U) ? (uint8_t)((crc << 1U) ^ 0x07U) : (uint8_t)(crc << 1U);
    }
  }
  return crc;
}

static void Sensor_UART2_ProcessByte(uint8_t b)
{
  switch (uart2_rx_state)
  {
    case 0U:
      if (b == FRAME_HEADER_0)
      {
        uart2_rx_state = 1U;
      }
      break;

    case 1U:
      if (b == FRAME_HEADER_1)
      {
        uart2_rx_idx = 0U;
        uart2_rx_state = 2U;
      }
      else if (b == FRAME_HEADER_0)
      {
        uart2_rx_state = 1U;
      }
      else
      {
        uart2_rx_state = 0U;
      }
      break;

    case 2U:
      uart2_rx_buf[uart2_rx_idx++] = b;
      if (uart2_rx_idx >= SENSOR_PAYLOAD_LEN)
      {
        uart2_rx_state = 3U;
      }
      break;

    case 3U:
      if (b == CalcCrc8(uart2_rx_buf, SENSOR_PAYLOAD_LEN))
      {
        if (uart2_queue_count >= SENSOR_QUEUE_SIZE)
        {
          sensor_q_tail = (uint8_t)((sensor_q_tail + 1U) % SENSOR_QUEUE_SIZE);
          uart2_queue_count--;
          uart2_queue_dropped++;
        }

        for (uint8_t i = 0U; i < SENSOR_PAYLOAD_LEN; i++)
        {
          sensor_queue[sensor_q_head][i] = uart2_rx_buf[i];
          latest_sensor_payload[i] = uart2_rx_buf[i];
        }
        sensor_q_head = (uint8_t)((sensor_q_head + 1U) % SENSOR_QUEUE_SIZE);
        uart2_queue_count++;
        latest_sensor_ready = true;
        uart2_valid_frames++;
      }
      else
      {
        uart2_crc_errors++;
      }
      uart2_rx_state = 0U;
      uart2_rx_idx = 0U;
      break;

    default:
      uart2_rx_state = 0U;
      uart2_rx_idx = 0U;
      break;
  }
}

/* Dipanggil oleh lora_app.c: mengambil frame paling lama dari FIFO (in-order) */
bool SensorBridge_ConsumeLatestPayload(uint8_t out_payload[SENSOR_PAYLOAD_LEN])
{
  bool has_new = false;
  uint32_t primask = __get_PRIMASK();
  __disable_irq();

  if (uart2_queue_count > 0U)
  {
    for (uint8_t i = 0U; i < SENSOR_PAYLOAD_LEN; i++)
    {
      out_payload[i] = sensor_queue[sensor_q_tail][i];
    }
    sensor_q_tail = (uint8_t)((sensor_q_tail + 1U) % SENSOR_QUEUE_SIZE);
    uart2_queue_count--;
    latest_sensor_ready = (uart2_queue_count > 0U);
    has_new = true;
  }

  if (primask == 0U)
  {
    __enable_irq();
  }
  return has_new;
}
/* USER CODE END 4 */

void Error_Handler(void)
{
  __disable_irq();
  while (1)
  {
  }
}

#ifdef USE_FULL_ASSERT
void assert_failed(uint8_t *file, uint32_t line)
{
  (void)file;
  (void)line;
}
#endif
