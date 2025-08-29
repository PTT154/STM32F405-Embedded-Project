/* USER CODE BEGIN Header */
/**
 ******************************************************************************
 * @file           : main.c
 * @brief          : Main program body
 ******************************************************************************
 * @attention
 *
 * Copyright (c) 2025 STMicroelectronics.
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
#include "cmsis_os.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include "music_data.h"
#include "LCD_Driver.h"
#include "touch.h"
#include "xpt2046.h"
#include "stdio.h"
#include <string.h>
#include <math.h>
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
/* USER CODE BEGIN PTD */
#define TS_CAL1_ADDR ((uint16_t*) ((uint32_t) 0x1FFF7A2C)) // TS_CAL1 @ 30°C
#define TS_CAL2_ADDR ((uint16_t*) ((uint32_t) 0x1FFF7A2E)) // TS_CAL2 @ 110°C
#define VREFINT_CAL  ((uint16_t*) ((uint32_t) 0x1FFF7A2A)) // VREFINT @ 3.3V

#define TEMP30_CAL_VALUE ((float)(*TS_CAL1_ADDR))
#define TEMP110_CAL_VALUE ((float)(*TS_CAL2_ADDR))
#define VREF_CAL_VALUE ((float)(*VREFINT_CAL))
#define TEMP30 30.0f
#define TEMP110 110.0f
/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
const uint8_t task2_1 = 1;
const uint8_t task2_2 = 2;
const uint8_t task2_3 = 3;
const uint8_t task2_4 = 4;
const uint8_t back = 5;

uint8_t task;

/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/
ADC_HandleTypeDef hadc1;

CAN_HandleTypeDef hcan1;
CAN_HandleTypeDef hcan2;

DAC_HandleTypeDef hdac;
DMA_HandleTypeDef hdma_dac2;

SPI_HandleTypeDef hspi1;

TIM_HandleTypeDef htim7;

osThreadId Task01Handle;
osThreadId Task02Handle;
osThreadId task02_1Handle;
osThreadId task02_2Handle;
osThreadId task02_3Handle;
osThreadId task02_4Handle;
/* USER CODE BEGIN PV */
osMutexId spiMutexHandle;
osMutexId lcdMutexHandle;
osMutexId touchMutexHandle;
osMutexId screenMutexHandle;

uint16_t x = 0, y = 0;
volatile uint8_t screenTask = 1;
volatile uint8_t needRefresh = 1;
volatile uint8_t toggleLed = 0;
volatile uint8_t canState = 0;
volatile uint8_t monhac = 0;
volatile uint8_t displayTask02_3 = 0;

CAN_TxHeaderTypeDef TxHeader;
CAN_RxHeaderTypeDef RxHeader;
CAN_TxHeaderTypeDef TxHeader2;
uint8_t TxData[8];
uint8_t RxData[8];
uint32_t TxMailbox;
//sensorval_t sensor;
volatile uint8_t can2_rx_data[8];  // Dữ liệu nhận từ CAN2
volatile uint8_t can2_data_updated = 0; // Cờ báo dữ liệu mới
/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_DMA_Init(void);
static void MX_SPI1_Init(void);
static void MX_ADC1_Init(void);
static void MX_CAN1_Init(void);
static void MX_CAN2_Init(void);
static void MX_DAC_Init(void);
static void MX_TIM7_Init(void);
void StartDefaultTask(void const * argument);
void LCDTask(void const * argument);
void LedTask(void const * argument);
void Cantask(void const * argument);
void SlepTask(void const * argument);
void musicTask(void const * argument);

/* USER CODE BEGIN PFP */

/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */


/* USER CODE END 0 */

/**
  * @brief  The application entry point.
  * @retval int
  */
int main(void)
{

  /* USER CODE BEGIN 1 */


  /* USER CODE END 1 */

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */

  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */

  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_DMA_Init();
  MX_SPI1_Init();
  MX_ADC1_Init();
  MX_CAN1_Init();
  MX_CAN2_Init();
  MX_DAC_Init();
  MX_TIM7_Init();
  /* USER CODE BEGIN 2 */
  lcd_init();
  tp_init();
  tp_adjust();
  /* USER CODE END 2 */

  /* USER CODE BEGIN RTOS_MUTEX */
  /* add mutexes, ... */
  osMutexDef(spiMutex);
  spiMutexHandle = osMutexCreate(osMutex(spiMutex));
  osMutexDef(lcdMutex);
  lcdMutexHandle = osMutexCreate(osMutex(lcdMutex));
  osMutexDef(touchMutex);
  touchMutexHandle = osMutexCreate(osMutex(touchMutex));
  osMutexDef(screenMutex);
  screenMutexHandle = osMutexCreate(osMutex(screenMutex));
  /* USER CODE END RTOS_MUTEX */

  /* USER CODE BEGIN RTOS_SEMAPHORES */
  /* add semaphores, ... */
  /* USER CODE END RTOS_SEMAPHORES */

  /* USER CODE BEGIN RTOS_TIMERS */
  /* start timers, add new ones, ... */
  /* USER CODE END RTOS_TIMERS */

  /* USER CODE BEGIN RTOS_QUEUES */
  /* add queues, ... */
  /* USER CODE END RTOS_QUEUES */

  /* Create the thread(s) */
  /* definition and creation of Task01 */
  osThreadDef(Task01, StartDefaultTask, osPriorityNormal, 0, 512);
  Task01Handle = osThreadCreate(osThread(Task01), NULL);

  /* definition and creation of Task02 */
  osThreadDef(Task02, LCDTask, osPriorityNormal, 0, 512);
  Task02Handle = osThreadCreate(osThread(Task02), NULL);

  /* definition and creation of task02_1 */
  osThreadDef(task02_1, LedTask, osPriorityLow, 0, 256);
  task02_1Handle = osThreadCreate(osThread(task02_1), NULL);

  /* definition and creation of task02_2 */
  osThreadDef(task02_2, Cantask, osPriorityLow, 0, 256);
  task02_2Handle = osThreadCreate(osThread(task02_2), NULL);

  /* definition and creation of task02_3 */
  osThreadDef(task02_3, SlepTask, osPriorityLow, 0, 256);
  task02_3Handle = osThreadCreate(osThread(task02_3), NULL);

  /* definition and creation of task02_4 */
  osThreadDef(task02_4, musicTask, osPriorityLow, 0, 256);
  task02_4Handle = osThreadCreate(osThread(task02_4), NULL);

  /* USER CODE BEGIN RTOS_THREADS */
  /* add threads, ... */
  /* USER CODE END RTOS_THREADS */

  /* Start scheduler */
  osKernelStart();

  /* We should never get here as control is now taken by the scheduler */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
	while (1) {

    /* USER CODE END WHILE */

    /* USER CODE BEGIN 3 */
	}
  /* USER CODE END 3 */
}

/**
  * @brief System Clock Configuration
  * @retval None
  */
void SystemClock_Config(void)
{
  RCC_OscInitTypeDef RCC_OscInitStruct = {0};
  RCC_ClkInitTypeDef RCC_ClkInitStruct = {0};

  /** Configure the main internal regulator output voltage
  */
  __HAL_RCC_PWR_CLK_ENABLE();
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE1);

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLLSOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 25;
  RCC_OscInitStruct.PLL.PLLN = 336;
  RCC_OscInitStruct.PLL.PLLP = RCC_PLLP_DIV2;
  RCC_OscInitStruct.PLL.PLLQ = 8;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV4;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV2;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_5) != HAL_OK)
  {
    Error_Handler();
  }
}

/**
  * @brief ADC1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_ADC1_Init(void)
{

  /* USER CODE BEGIN ADC1_Init 0 */

  /* USER CODE END ADC1_Init 0 */

  ADC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN ADC1_Init 1 */

  /* USER CODE END ADC1_Init 1 */

  /** Configure the global features of the ADC (Clock, Resolution, Data Alignment and number of conversion)
  */
  hadc1.Instance = ADC1;
  hadc1.Init.ClockPrescaler = ADC_CLOCK_SYNC_PCLK_DIV4;
  hadc1.Init.Resolution = ADC_RESOLUTION_12B;
  hadc1.Init.ScanConvMode = DISABLE;
  hadc1.Init.ContinuousConvMode = DISABLE;
  hadc1.Init.DiscontinuousConvMode = DISABLE;
  hadc1.Init.ExternalTrigConvEdge = ADC_EXTERNALTRIGCONVEDGE_NONE;
  hadc1.Init.ExternalTrigConv = ADC_SOFTWARE_START;
  hadc1.Init.DataAlign = ADC_DATAALIGN_RIGHT;
  hadc1.Init.NbrOfConversion = 1;
  hadc1.Init.DMAContinuousRequests = DISABLE;
  hadc1.Init.EOCSelection = ADC_EOC_SINGLE_CONV;
  if (HAL_ADC_Init(&hadc1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure for the selected ADC regular channel its corresponding rank in the sequencer and its sample time.
  */
  sConfig.Channel = ADC_CHANNEL_TEMPSENSOR;
  sConfig.Rank = 1;
  sConfig.SamplingTime = ADC_SAMPLETIME_3CYCLES;
  if (HAL_ADC_ConfigChannel(&hadc1, &sConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN ADC1_Init 2 */

  /* USER CODE END ADC1_Init 2 */

}

/**
  * @brief CAN1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_CAN1_Init(void)
{

  /* USER CODE BEGIN CAN1_Init 0 */

  /* USER CODE END CAN1_Init 0 */

  /* USER CODE BEGIN CAN1_Init 1 */

  /* USER CODE END CAN1_Init 1 */
  hcan1.Instance = CAN1;
  hcan1.Init.Prescaler = 3;
  hcan1.Init.Mode = CAN_MODE_NORMAL;
  hcan1.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan1.Init.TimeSeg1 = CAN_BS1_6TQ;
  hcan1.Init.TimeSeg2 = CAN_BS2_7TQ;
  hcan1.Init.TimeTriggeredMode = DISABLE;
  hcan1.Init.AutoBusOff = DISABLE;
  hcan1.Init.AutoWakeUp = DISABLE;
  hcan1.Init.AutoRetransmission = DISABLE;
  hcan1.Init.ReceiveFifoLocked = DISABLE;
  hcan1.Init.TransmitFifoPriority = DISABLE;
  if (HAL_CAN_Init(&hcan1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CAN1_Init 2 */
  CAN_FilterTypeDef sFilterConfig;

  sFilterConfig.FilterBank = 0;
  sFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
  sFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
  sFilterConfig.FilterIdHigh = 0x0000; // Chấp nhận tất cả ID (có thể sửa để chỉ nhận ID cụ thể)
  sFilterConfig.FilterIdLow = 0x0000;
  sFilterConfig.FilterMaskIdHigh = 0x0000;
  sFilterConfig.FilterMaskIdLow = 0x0000;
  sFilterConfig.FilterFIFOAssignment = CAN_RX_FIFO0;
  sFilterConfig.FilterActivation = ENABLE;

  if (HAL_CAN_ConfigFilter(&hcan1, &sFilterConfig) != HAL_OK)
  {
      Error_Handler();
  }
    TxHeader.StdId = 0x321;
    TxHeader.ExtId = 0x01;
    TxHeader.RTR = CAN_RTR_DATA;
    TxHeader.IDE = CAN_ID_STD;
    TxHeader.DLC = 1;
    TxHeader.TransmitGlobalTime = DISABLE;
    if (HAL_CAN_Start(&hcan1) != HAL_OK)
      {
        Error_Handler();
      }

      // 4. Kích hoạt interrupt nhận dữ liệu FIFO0
      if (HAL_CAN_ActivateNotification(&hcan1, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
      {
        Error_Handler();
      }
  /* USER CODE END CAN1_Init 2 */

}

/**
  * @brief CAN2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_CAN2_Init(void)
{

  /* USER CODE BEGIN CAN2_Init 0 */

  /* USER CODE END CAN2_Init 0 */

  /* USER CODE BEGIN CAN2_Init 1 */
	 CAN_FilterTypeDef canFilterConfig;

  /* USER CODE END CAN2_Init 1 */
  hcan2.Instance = CAN2;
  hcan2.Init.Prescaler = 3;
  hcan2.Init.Mode = CAN_MODE_NORMAL;
  hcan2.Init.SyncJumpWidth = CAN_SJW_1TQ;
  hcan2.Init.TimeSeg1 = CAN_BS1_6TQ;
  hcan2.Init.TimeSeg2 = CAN_BS2_7TQ;
  hcan2.Init.TimeTriggeredMode = DISABLE;
  hcan2.Init.AutoBusOff = DISABLE;
  hcan2.Init.AutoWakeUp = DISABLE;
  hcan2.Init.AutoRetransmission = DISABLE;
  hcan2.Init.ReceiveFifoLocked = DISABLE;
  hcan2.Init.TransmitFifoPriority = DISABLE;
  if (HAL_CAN_Init(&hcan2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN CAN2_Init 2 */
    canFilterConfig.FilterBank = 14;
    canFilterConfig.FilterMode = CAN_FILTERMODE_IDMASK;
    canFilterConfig.FilterScale = CAN_FILTERSCALE_32BIT;
    canFilterConfig.FilterIdHigh = 0x0000;
    canFilterConfig.FilterIdLow = 0x0000;
    canFilterConfig.FilterMaskIdHigh = 0x0000;
    canFilterConfig.FilterMaskIdLow = 0x0000;
    canFilterConfig.FilterFIFOAssignment = CAN_FILTER_FIFO0;
    canFilterConfig.FilterActivation = ENABLE;
    canFilterConfig.SlaveStartFilterBank = 14;

    if (HAL_CAN_ConfigFilter(&hcan2, &canFilterConfig) != HAL_OK)
    {
      Error_Handler();
    }

    TxHeader2.StdId = 0x123;
    TxHeader2.ExtId = 0x01;
    TxHeader2.RTR = CAN_RTR_DATA;
    TxHeader2.IDE = CAN_ID_STD;
    TxHeader2.DLC = 1;
    TxHeader2.TransmitGlobalTime = DISABLE;

    if (HAL_CAN_Start(&hcan2) != HAL_OK)
    {
      Error_Handler();
    }

    if (HAL_CAN_ActivateNotification(&hcan2, CAN_IT_RX_FIFO0_MSG_PENDING) != HAL_OK)
    {
      Error_Handler();
    }

  /* USER CODE END CAN2_Init 2 */

}

/**
  * @brief DAC Initialization Function
  * @param None
  * @retval None
  */
static void MX_DAC_Init(void)
{

  /* USER CODE BEGIN DAC_Init 0 */

  /* USER CODE END DAC_Init 0 */

  DAC_ChannelConfTypeDef sConfig = {0};

  /* USER CODE BEGIN DAC_Init 1 */

  /* USER CODE END DAC_Init 1 */

  /** DAC Initialization
  */
  hdac.Instance = DAC;
  if (HAL_DAC_Init(&hdac) != HAL_OK)
  {
    Error_Handler();
  }

  /** DAC channel OUT2 config
  */
  sConfig.DAC_Trigger = DAC_TRIGGER_T7_TRGO;
  sConfig.DAC_OutputBuffer = DAC_OUTPUTBUFFER_ENABLE;
  if (HAL_DAC_ConfigChannel(&hdac, &sConfig, DAC_CHANNEL_2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN DAC_Init 2 */

  /* USER CODE END DAC_Init 2 */

}

/**
  * @brief SPI1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI1_Init(void)
{

  /* USER CODE BEGIN SPI1_Init 0 */

  /* USER CODE END SPI1_Init 0 */

  /* USER CODE BEGIN SPI1_Init 1 */

  /* USER CODE END SPI1_Init 1 */
  /* SPI1 parameter configuration*/
  hspi1.Instance = SPI1;
  hspi1.Init.Mode = SPI_MODE_MASTER;
  hspi1.Init.Direction = SPI_DIRECTION_2LINES;
  hspi1.Init.DataSize = SPI_DATASIZE_8BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_64;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 10;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief TIM7 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM7_Init(void)
{

  /* USER CODE BEGIN TIM7_Init 0 */

  /* USER CODE END TIM7_Init 0 */

  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM7_Init 1 */

  /* USER CODE END TIM7_Init 1 */
  htim7.Instance = TIM7;
  htim7.Init.Prescaler = 83;
  htim7.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim7.Init.Period = 21;
  htim7.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim7) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_UPDATE;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim7, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM7_Init 2 */

  /* USER CODE END TIM7_Init 2 */

}

/**
  * Enable DMA controller clock
  */
static void MX_DMA_Init(void)
{

  /* DMA controller clock enable */
  __HAL_RCC_DMA1_CLK_ENABLE();

  /* DMA interrupt init */
  /* DMA1_Stream6_IRQn interrupt configuration */
  HAL_NVIC_SetPriority(DMA1_Stream6_IRQn, 5, 0);
  HAL_NVIC_EnableIRQ(DMA1_Stream6_IRQn);

}

/**
  * @brief GPIO Initialization Function
  * @param None
  * @retval None
  */
static void MX_GPIO_Init(void)
{
  GPIO_InitTypeDef GPIO_InitStruct = {0};
  /* USER CODE BEGIN MX_GPIO_Init_1 */

  /* USER CODE END MX_GPIO_Init_1 */

  /* GPIO Ports Clock Enable */
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, LED_Pin|LCD_RST_Pin|LCD_CS_Pin|LCD_DC_Pin
                          |TP_CS_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(LCD_BL_GPIO_Port, LCD_BL_Pin, GPIO_PIN_SET);

  /*Configure GPIO pins : LED_Pin LCD_RST_Pin LCD_BL_Pin LCD_CS_Pin
                           LCD_DC_Pin TP_CS_Pin */
  GPIO_InitStruct.Pin = LED_Pin|LCD_RST_Pin|LCD_BL_Pin|LCD_CS_Pin
                          |LCD_DC_Pin|TP_CS_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pin : TP_IRQ_Pin */
  GPIO_InitStruct.Pin = TP_IRQ_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_IT_RISING;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(TP_IRQ_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
uint8_t Read_Temperature(void)
{
  uint32_t raw_adc = 0;
  float temperature = 0;
  ADC->CCR |= ADC_CCR_TSVREFE;

  HAL_ADC_Start(&hadc1);

  if (HAL_ADC_PollForConversion(&hadc1, HAL_MAX_DELAY) == HAL_OK)
  {
    raw_adc = HAL_ADC_GetValue(&hadc1);
  }

  HAL_ADC_Stop(&hadc1);

  uint16_t *TS_CAL1 = (uint16_t *)0x1FFF7A2C;
  uint16_t *TS_CAL2 = (uint16_t *)0x1FFF7A2E;

  temperature = ((110.0f - 30.0f) * (raw_adc - *TS_CAL1)) / ((float)(*TS_CAL2 - *TS_CAL1)) + 30.0f;
  return (uint8_t)roundf(temperature);
}
void LCD_DisplayTaskDefault(void)
{
  lcd_init();
  lcd_clear_screen(GBLUE);
  lcd_fill_rect(20, 40, 120, 40, GRAY);
  lcd_display_string(35, 55, (uint8_t *)"NHOM 04", FONT_1206, WHITE);

  lcd_display_string(20, 120, (uint8_t *)"MSSV      HO Va TEN",FONT_1206 , BLACK);
  lcd_display_string(20, 140, (uint8_t *)"22200110  Nguyen tan Nhac", FONT_1206, BLACK);
  lcd_display_string(20, 160, (uint8_t *)"22200115  Do Minh Nhat", FONT_1206, BLACK);
  lcd_display_string(20, 180, (uint8_t *)"22200106  Dang Xuan Nam", FONT_1206, BLACK);
  lcd_display_string(20, 200, (uint8_t *)"22200128 Nguyen Minh Phuoc", FONT_1206, BLACK);
  lcd_display_string(20, 220, (uint8_t *)"22200120 Tran The Phap", FONT_1206, BLACK);
  lcd_fill_rect(75, 240, 80, 50, GREEN);
  lcd_display_string(85, 250, (uint8_t *)" Next >>>", FONT_1206, WHITE);
}
void lcd_dis_lay(void){
	  lcd_init();
	  lcd_clear_screen(GBLUE);
	  lcd_fill_rect(90, 20, 140, 30, WHITE);  // khung tiêu đề
	  lcd_draw_rect(90, 20, 140, 30, BLACK);
	  lcd_display_string(100, 28, (uint8_t*) "Nhom: 6", FONT_1206, RED);

		// Task 02-1
		lcd_fill_rect(30, 60, 80, 50, WHITE);
		lcd_draw_rect(30, 60, 80, 50, BLACK);
		lcd_display_string(40, 78, (uint8_t*) "Task 02-1", FONT_1206, BLACK);

		// Task 02-2
		lcd_fill_rect(130, 60, 80, 50, WHITE);
		lcd_draw_rect(130, 60, 80, 50, BLACK);
		lcd_display_string(140, 78, (uint8_t*) "Task 02-2", FONT_1206, BLACK);

		// Task 02-3
		lcd_fill_rect(30, 120, 80, 50, WHITE);
		lcd_draw_rect(30, 120, 80, 50, BLACK);
		lcd_display_string(40, 138, (uint8_t*) "Task 02-3", FONT_1206, BLACK);

		// Task 02-4
		lcd_fill_rect(130, 120, 80, 50, WHITE);
		lcd_draw_rect(130, 120, 80, 50, BLACK);
		lcd_display_string(140, 138, (uint8_t*) "Task 02-4", FONT_1206, BLACK);

		// Back button
		lcd_fill_rect(140, 190, 80, 50, WHITE);
		lcd_draw_rect(140, 190, 80, 50, BLACK);
		lcd_display_string(150, 208, (uint8_t*) "<<Back", FONT_1608, BLACK);
		//tp_init();
		//tp_adjust();

}

void LCD_UpdateTask02_1(void)
{
  // Chỉ vẽ lại ô Task02_1
	lcd_fill_rect(30, 60, 80, 50, WHITE);
	lcd_draw_rect(30, 60, 80, 50, BLACK);
    lcd_display_string(40, 78, (uint8_t*) "Task 02-1", FONT_1206, BLACK);
}
void LCD_UpdateTask02_2(void)
{
	lcd_fill_rect(130, 60, 80, 50, WHITE);
	lcd_draw_rect(130, 60, 80, 50, BLACK);
	lcd_display_string(140, 78, (uint8_t*) "Task 02-2", FONT_1206, BLACK);
}

void LCD_UpdateTask02_4(void)
{
	lcd_fill_rect(130, 120, 80, 50, WHITE);
	lcd_draw_rect(130, 120, 80, 50, BLACK);
	lcd_display_string(140, 138, (uint8_t*) "Task 02-4", FONT_1206, BLACK);

}

void HAL_CAN_RxFifo0MsgPendingCallback(CAN_HandleTypeDef *hcan)
{
  if (hcan->Instance == CAN2)
  {
	  {
	      CAN_RxHeaderTypeDef rxHeader;
	      uint8_t rxData[8];
	      HAL_CAN_GetRxMessage(hcan, CAN_RX_FIFO0, &rxHeader, rxData);

	      memcpy((void*)can2_rx_data, rxData, 8);
	      can2_data_updated = 1;
	    }
  }
}
void Can1SendData(uint16_t ID, uint8_t *TxData)
{
  CAN_TxHeaderTypeDef TxHeader;
  uint32_t TxMailbox;

  TxHeader.StdId = ID;
  TxHeader.ExtId = 0x00;
  TxHeader.IDE = CAN_ID_STD;
  TxHeader.RTR = CAN_RTR_DATA;
  TxHeader.DLC = 8;
  TxHeader.TransmitGlobalTime = DISABLE;

  if (HAL_CAN_AddTxMessage(&hcan1, &TxHeader, TxData, &TxMailbox) != HAL_OK)
  {
    Error_Handler();
  }
}
/* USER CODE END 4 */

/* USER CODE BEGIN Header_StartDefaultTask */
/**
  * @brief  Function implementing the Task01 thread.
  * @param  argument: Not used
  * @retval None
  */
/* USER CODE END Header_StartDefaultTask */
void StartDefaultTask(void const * argument)
{
  /* USER CODE BEGIN 5 */
	  osThreadSuspend(task02_1Handle);
	  osThreadSuspend(task02_2Handle);
	  osThreadSuspend(task02_3Handle);
	  osThreadSuspend(task02_4Handle);
  /* Infinite loop */
  for(;;)
  {
	  osMutexWait(screenMutexHandle, osWaitForever);
	      if (screenTask == 1)
	      {
	        osMutexRelease(screenMutexHandle);
	        osMutexWait(lcdMutexHandle, osWaitForever);
	        if (needRefresh)
	        {
	          needRefresh = 0;
	          LCD_DisplayTaskDefault();
	        }
	        osMutexRelease(lcdMutexHandle);

	        osMutexWait(touchMutexHandle, osWaitForever);
	        tp_scan(0);
	        tp_get_xy(&x, &y);
	        osMutexRelease(touchMutexHandle);
	        if (x > 75 && x < 100 && y > 240 && y < 300  && screenTask == 1)
	        {
	          osMutexWait(screenMutexHandle, osWaitForever);
	          screenTask = 2;
	          needRefresh = 1;
	          osMutexRelease(screenMutexHandle);
	        }
	      }
	      else
	      {
	        osMutexRelease(screenMutexHandle);
	      }
	      osDelay(20);
	    }
  /* USER CODE END 5 */
}

/* USER CODE BEGIN Header_LCDTask */
/**
* @brief Function implementing the Task02 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_LCDTask */
void LCDTask(void const * argument)
{
  /* USER CODE BEGIN LCDTask */
  /* Infinite loop */
  for(;;)
  {
	  osMutexWait(screenMutexHandle, osWaitForever);
	    if (screenTask == 2)
	    {
	      osMutexRelease(screenMutexHandle);
	      osMutexWait(lcdMutexHandle, osWaitForever);
	      if (needRefresh)
	      {
	        needRefresh = 0;
	        lcd_dis_lay();
	      }
	      osMutexRelease(lcdMutexHandle);

	      osMutexWait(touchMutexHandle, osWaitForever);
	      tp_scan(0);
	      tp_get_xy(&x, &y);
	      osMutexRelease(touchMutexHandle);
	      if (x != 0 && y != 0)
	        HAL_Delay(200);
	      //		BACK
	      if (x > 140  && x < 180  && y > 190 && y < 210 && screenTask == 2)
	      {
	        osMutexWait(screenMutexHandle, osWaitForever);
	        screenTask = 1;
	        needRefresh = 1;
	        osMutexRelease(screenMutexHandle);
	      }
	      //		Task02_1
	      if (x > 30 && x < 110 && y > 60  && y < 110 && screenTask == 2)
	      {
	        toggleLed = !toggleLed;
	        if (toggleLed)
	          osThreadResume(task02_1Handle);
	        else
	        {
	          osThreadSuspend(task02_1Handle);
	          HAL_GPIO_WritePin(LED_GPIO_Port, LED_Pin, GPIO_PIN_RESET);
	        }
	        osMutexWait(lcdMutexHandle, osWaitForever);
	        LCD_UpdateTask02_1();
	        osMutexRelease(lcdMutexHandle);
	      }
	      //		Task02_2
	      if (x > 130 && x < 210 && y > 60 && y < 110 && screenTask == 2)
	      {
	          canState = !canState;
	           if (canState)
	             osThreadResume(task02_2Handle);
	           else
	             osThreadSuspend(task02_2Handle);
	           osMutexWait(lcdMutexHandle, osWaitForever);
	           LCD_UpdateTask02_2();
	           osMutexRelease(lcdMutexHandle);
	           if (can2_data_updated)
	           {
	             can2_data_updated = 0;

	             osMutexWait(lcdMutexHandle, osWaitForever);
	             char displayStr[32];
	             snprintf(displayStr, sizeof(displayStr), "CAN2: %c%c%c%c%c%c%c%c",
	                      can2_rx_data[0], can2_rx_data[1], can2_rx_data[2], can2_rx_data[3],
	                      can2_rx_data[4], can2_rx_data[5], can2_rx_data[6], can2_rx_data[7]);

	             lcd_display_string(10, 220, (const unsigned char *)displayStr,FONT_1206,RED);  // Ví dụ in tại tọa độ (10,220)
	             osMutexRelease(lcdMutexHandle);
	           }

	      }
	      //		Task02_3
	      if (x > 30  && x < 110 && y > 120 && y < 170 && screenTask == 2)
	      {
	        osThreadResume(task02_3Handle);
	      }
	      //		Task02_4
	      if (x > 130 && x < 210  && y > 120 && y < 170 && screenTask == 2)
	      {
	        monhac = !monhac;
	        if (monhac)
	          osThreadResume(task02_4Handle);
	        else
	          osThreadSuspend(task02_4Handle);
	        osMutexWait(lcdMutexHandle, osWaitForever);
	        LCD_UpdateTask02_4();
	        osMutexRelease(lcdMutexHandle);
	      }
	    }
	    else
	      osMutexRelease(screenMutexHandle);
	    osDelay(20);
        }
  /* USER CODE END LCDTask */
}

/* USER CODE BEGIN Header_LedTask */
/**
* @brief Function implementing the myTask03 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_LedTask */
void LedTask(void const * argument)
{
  /* USER CODE BEGIN LedTask */
  /* Infinite loop */
  for(;;)
  {
	 HAL_GPIO_TogglePin(LED_GPIO_Port, LED_Pin);
	 osDelay(500);
  }
  /* USER CODE END LedTask */
}

/* USER CODE BEGIN Header_Cantask */
/**
* @brief Function implementing the myTask04 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_Cantask */
void Cantask(void const * argument)
{
  /* USER CODE BEGIN Cantask */

  /* Infinite loop */
  for(;;)
  {
	  uint8_t temperature = Read_Temperature();
	  char temp_str[4];
	  snprintf(temp_str, sizeof(temp_str), "%02d", temperature);
      uint8_t txData[8] = {'N', '0', '6', ':', ' ', temp_str[0], temp_str[1], 'C'};
 	  Can1SendData(0x123, txData);
 	  osDelay(500);
  }
  /* USER CODE END Cantask */
}

/* USER CODE BEGIN Header_SlepTask */
/**
* @brief Function implementing the myTask05 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_SlepTask */
void SlepTask(void const * argument)
{
  /* USER CODE BEGIN SlepTask */

  /* Infinite loop */
  for(;;)
  {
  }
  osDelay(1);
  /* USER CODE END SlepTask */
}

/* USER CODE BEGIN Header_musicTask */
/**
* @brief Function implementing the myTask06 thread.
* @param argument: Not used
* @retval None
*/
/* USER CODE END Header_musicTask */
void musicTask(void const * argument)
{
  /* USER CODE BEGIN musicTask */
  /* Infinite loop */
  for(;;)
  {
	 if(monhac){
		 HAL_TIM_Base_Start(&htim7);
		 HAL_DAC_Start_DMA(&hdac, DAC1_CHANNEL_2, (uint32_t*)music_data, music_len, DAC_ALIGN_12B_R);
	 }
	 else
	 {
		 HAL_DAC_Stop_DMA(&hdac, DAC_CHANNEL_2);
		 HAL_TIM_Base_Stop(&htim7);
	 }

    osDelay(1);
  }
  /* USER CODE END musicTask */
}

/**
  * @brief  Period elapsed callback in non blocking mode
  * @note   This function is called  when TIM6 interrupt took place, inside
  * HAL_TIM_IRQHandler(). It makes a direct call to HAL_IncTick() to increment
  * a global variable "uwTick" used as application time base.
  * @param  htim : TIM handle
  * @retval None
  */
void HAL_TIM_PeriodElapsedCallback(TIM_HandleTypeDef *htim)
{
  /* USER CODE BEGIN Callback 0 */

  /* USER CODE END Callback 0 */
  if (htim->Instance == TIM6)
  {
    HAL_IncTick();
  }
  /* USER CODE BEGIN Callback 1 */

  /* USER CODE END Callback 1 */
}

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
	/* User can add his own implementation to report the HAL error return state */
	__disable_irq();
	while (1) {
	}
  /* USER CODE END Error_Handler_Debug */
}

#ifdef  USE_FULL_ASSERT
/**
  * @brief  Reports the name of the source file and the source line number
  *         where the assert_param error has occurred.
  * @param  file: pointer to the source file name
  * @param  line: assert_param error line source number
  * @retval None
  */
void assert_failed(uint8_t *file, uint32_t line)
{
  /* USER CODE BEGIN 6 */
  /* User can add his own implementation to report the file name and line number,
     ex: printf("Wrong parameters value: file %s on line %d\r\n", file, line) */
  /* USER CODE END 6 */
}
#endif /* USE_FULL_ASSERT */
