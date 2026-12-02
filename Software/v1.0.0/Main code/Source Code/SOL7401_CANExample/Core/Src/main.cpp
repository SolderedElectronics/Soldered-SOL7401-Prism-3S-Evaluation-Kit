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

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */
#include <stdio.h>
#include <vector>
#include "can.h"
#include "IST7400Library.h"
#include "pinMapping.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
#ifndef BOARD_ID
    #define BOARD_ID 0x0200
#endif

#define FLASH_ID_START 0x0801F800UL
/* USER CODE END PD */

/* Private macro -------------------------------------------------------------*/
/* USER CODE BEGIN PM */

/* USER CODE END PM */

/* Private variables ---------------------------------------------------------*/

FDCAN_HandleTypeDef hfdcan2;

I2C_HandleTypeDef hi2c1;
I2C_HandleTypeDef hi2c3;

SPI_HandleTypeDef hspi1;
SPI_HandleTypeDef hspi2;

TIM_HandleTypeDef htim15;

UART_HandleTypeDef huart1;
UART_HandleTypeDef huart2;

/* USER CODE BEGIN PV */

/* USER CODE END PV */

/* Private function prototypes -----------------------------------------------*/
void SystemClock_Config(void);
static void MX_GPIO_Init(void);
static void MX_FDCAN2_Init(void);
static void MX_I2C1_Init(void);
static void MX_I2C3_Init(void);
static void MX_SPI1_Init(void);
static void MX_SPI2_Init(void);
static void MX_TIM15_Init(void);
static void MX_USART1_UART_Init(void);
static void MX_USART2_UART_Init(void);
/* USER CODE BEGIN PFP */
// Object for the IST7400 TCON library.
IST7400 ist;

// Object for the CAN-Bus communication library.
CANProtocol can(&hfdcan2);
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */
void pingPacketLedAck(uint32_t /*_boardId*/)
{
    // Toggle the LED indicating that board received ping packet
    HAL_GPIO_WritePin(DEBUG_LED1_GPIO_Port, DEBUG_LED1_Pin, GPIO_PIN_SET);
    HAL_Delay(250LL);
    HAL_GPIO_WritePin(DEBUG_LED1_GPIO_Port, DEBUG_LED1_Pin, GPIO_PIN_RESET);
}

bool onSetNewBoardID(uint32_t id)
{
    bool result = false;

    HAL_FLASH_Unlock();

    __disable_irq();

    FLASH_EraseInitTypeDef erase;
    uint32_t err = 0;

    erase.TypeErase = FLASH_TYPEERASE_SECTORS;
    erase.Banks = FLASH_BANK_1;
    erase.Sector = (FLASH_ID_START - FLASH_BASE) / FLASH_SECTOR_SIZE;
    erase.NbSectors = 1;

    HAL_FLASHEx_Erase(&erase, &err);

    if (err == 0xFFFFFFFF)
    {
        uint32_t quadword[4] = {id, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};
        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_QUADWORD, FLASH_ID_START, (uint32_t)quadword) == HAL_OK)
        {
            printf("New board ID has been set to 0x%04lx\r\n", id);

            can.setBoardID(id);

            result = true;
        }
    }

    HAL_FLASH_Lock();

    __enable_irq();

    return result;
}

void readBoardID()
{
    const uint32_t* boardID = (const uint32_t*)FLASH_ID_START;

    if (*boardID == 0xffffffff)
    {
        printf("Board ID is not found, rewriting the default one 0x%04x\r\n", BOARD_ID);
        onSetNewBoardID(BOARD_ID);
    }
    else
    {
        printf("Board ID is 0x%04lx\r\n", *boardID);
        can.setBoardID(*boardID);
    }
}

/**
 * @brief Master callback when a response is received from a slave.
 */
void onMasterResponse(uint32_t senderId, CANProtocol::EMessageType type, CANProtocol::EResult result)
{
    printf("CAN response from board 0x%04lx, message type=%u, result=%u\r\n",
           senderId, static_cast<unsigned>(type), static_cast<unsigned>(result));
}

/**
 * @brief Example 1: Ping a slave device at a specific address.
 *        Call this from master; the slave will acknowledge with PONG (LED blinks on slave).
 * @param slaveAddress Board ID of the slave to ping (e.g. 0x0200).
 */
void example1_PingSlave(uint32_t slaveAddress)
{
    printf("Example 1: Pinging slave at 0x%04lx\r\n", slaveAddress);
    for (int i = 0; i < 50; ++i)
    {
		can.ping(slaveAddress);
		can.process();
		HAL_Delay(1000);
    }

}

/**
 * @brief Example 2: Change a slave's board ID and then ping it at the new address.
 * @param oldId Current board ID of the slave (cannot be 0).
 * @param newId New board ID to assign (cannot be 0).
 */
void example2_ChangeBoardIdAndPing(int16_t oldId, int16_t newId)
{
    printf("Example 2: Changing board ID from 0x%04x to 0x%04x\r\n", (unsigned)oldId & 0xFFFF, (unsigned)newId & 0xFFFF);
    if (can.sendNewBoardID(oldId, newId))
    {
        printf("SetBoardID command sent. Waiting for slave to apply and respond...\r\n");
        for (int i = 0; i < 100; ++i)
        {
            can.process();
            HAL_Delay(10);
        }
        HAL_Delay(500);
        printf("Pinging new address 0x%04x\r\n", (unsigned)newId & 0xFFFF);
        if (can.ping(static_cast<uint32_t>(newId)))
        {
            for (int i = 0; i < 50; ++i)
            {
                can.process();
                HAL_Delay(10);
            }
        }
    }
    else
        printf("Failed to send SetBoardID command.\r\n");
}

/**
 * @brief Example 3: Draw pixels on a slave board and trigger display update.
 *        Fills an 8x8 pattern with colors and sends display command.
 * @param slaveId Board ID of the slave display (e.g. 0x0200).
 */
void example3_DrawToSlaveAndDisplay(uint32_t slaveId)
{
    printf("Example 3: Drawing to slave 0x%04lx and displaying\r\n", slaveId);
    int color = 0;
    for (int y = 0; y < 8; ++y)
    {
        for (int x = 0; x < 8; ++x)
        {
            if (can.sendDrawPixel(x, y,7, 0, slaveId))
                color++;
            can.process();
        }
    }
    if (can.display(slaveId))
    {
        printf("Display command sent. Process CAN until slave finishes update.\r\n");
        for (int i = 0; i < 200; ++i)
        {
            can.process();
            HAL_Delay(10);
        }
    }
    else
        printf("Failed to send display command.\r\n");
}

/**
 * @brief Example 4: Synchronized power-up of multiple slave devices, then display on all.
 *        Sends powerOn to all listed slaves, waits for all to respond, then sends display.
 * @param boardIds List of slave board IDs to power on (e.g. {0x0200, 0x0201}).
 * @param keepPower Passed to powerOn (true to keep power state).
 */
void example4_SynchronizedPowerOnAndDisplay(const std::vector<uint32_t>& boardIds, bool keepPower)
{
    if (boardIds.empty())
    {
        printf("Example 4: No board IDs provided.\r\n");
        return;
    }
    printf("Example 4: Synchronized power-on of %u slave(s)\r\n", (unsigned)boardIds.size());
    if (can.synchronizedPowerOn(boardIds, keepPower, 10000))
    {
        printf("All slaves powered on. Sending display to all...\r\n");
        for (uint32_t id : boardIds)
        {
            can.display(id);
            for (int i = 0; i < 20; ++i)
            {
                can.process();
                HAL_Delay(10);
            }
        }
        printf("Display commands sent.\r\n");
    }
    else
        printf("Synchronized power-on failed or timed out.\r\n");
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

  /* MCU Configuration--------------------------------------------------------*/

  /* Reset of all peripherals, Initializes the Flash interface and the Systick. */
  HAL_Init();

  /* USER CODE BEGIN Init */
  /* USER CODE END Init */

  /* Configure the system clock */
  SystemClock_Config();

  /* USER CODE BEGIN SysInit */
  RCC_OscInitTypeDef rcc = {0};
  rcc.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  rcc.HSEState = RCC_HSE_ON;

  if (HAL_RCC_OscConfig(&rcc) != HAL_OK)
	  Error_Handler();
  /* USER CODE END SysInit */

  /* Initialize all configured peripherals */
  MX_GPIO_Init();
  MX_FDCAN2_Init();
  MX_I2C1_Init();
  MX_I2C3_Init();
  MX_SPI1_Init();
  MX_SPI2_Init();
  MX_TIM15_Init();
  MX_USART1_UART_Init();
  MX_USART2_UART_Init();
  /* USER CODE BEGIN 2 */

  HAL_GPIO_WritePin(GPIO_SYNC_STM_GPIO_Port, GPIO_SYNC_STM_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(POWER_EN_CAN_GPIO_Port, POWER_EN_CAN_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(POWER_EN_EEPROM_GPIO_Port, POWER_EN_EEPROM_Pin, GPIO_PIN_SET);
  // TIM15 runs at 10MHz (100MHz APB2 timer clock / 10), prescaler is set in MX_TIM15_Init().
  // Activate the timer!
  HAL_TIM_Base_Start(&htim15);

  // Configure all the pins used for driving the IST7400 TCON.
  ist.configSCLPin(IST7401_SPI_SCK_NT_GPIO_Port, IST7401_SPI_SCK_NT_Pin);
  ist.configSDAPin(IST7401_SPI_DATA_NT_GPIO_Port, IST7401_SPI_DATA_NT_Pin);
  ist.configLEPin(IST7401_LE_GPIO_Port, IST7401_LE_Pin);
  ist.configCOMPin(IST7401_COMMON_GPIO_Port, IST7401_COMMON_Pin);
  ist.configA0Pin(IST7401_A0_GPIO_Port, IST7401_A0_Pin);
  ist.configPWRPin(POWER_EN_IST7401_GPIO_Port, POWER_EN_IST7401_Pin, false);
  ist.configRstPin(IST7401_RESET_GPIO_Port, IST7401_RESET_Pin);
  ist.configCSPin(0, IST7401_SPI_CS1_GPIO_Port, IST7401_SPI_CS1_Pin);
  ist.configCSPin(1, IST7401_SPI_CS2_GPIO_Port, IST7401_SPI_CS2_Pin);
  ist.configCSPin(2, IST7401_SPI_CS3_GPIO_Port, IST7401_SPI_CS3_Pin);
  ist.configCSPin(3, IST7401_SPI_CS4_GPIO_Port, IST7401_SPI_CS4_Pin);
  ist.configBusyNPin(IST7401_BUSY_GPIO_Port, IST7401_BUSY_Pin);

  // Initialize library. If failed, stop the code from executing.
  if (!ist.init(4, &htim15))
  {
      printf("IST7400 Library init failed, halting!\n");
      Error_Handler();
  }

  // Set pin mapping. Complete pin mapping can be found in the separate file.
  if (!ist.configPinMaping(pinMappingDefine, 1))
  {
      printf("Pin mapping has failed, halting!\n");
      Error_Handler();
  }

   // Determine master or slave mode from GPIO (HIGH = master, LOW = slave).
   bool isMaster = (HAL_GPIO_ReadPin(GPIO_MASTER_SLAVE_GPIO_Port, GPIO_MASTER_SLAVE_Pin) != GPIO_PIN_RESET);

   // Sets a new CAN ID to the board
   onSetNewBoardID(BOARD_ID);


   if (isMaster)
   {
       printf("Board configured as MASTER.\r\n");
       can.setMasterCallback(onMasterResponse);
   }
   else
   {
       printf("Board configured as SLAVE.\r\n");
       can.setSlaveCallbacks(
               pingPacketLedAck,
               std::bind(&IST7400::display, &ist, std::placeholders::_1),
               std::bind(&IST7400::setSegmentColor, &ist, std::placeholders::_1 ,std::placeholders::_2, std::placeholders::_3, std::placeholders::_4),
               std::bind(&IST7400::setWaveformChunkedDefault, &ist, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3),
               onSetNewBoardID,
               std::bind(&IST7400::drawPixel, &ist, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4),
               [](bool){ return IST7400::getInstance()->powerOn(); }
               );
   }

   // Init CAN Bus communication library.
   readBoardID();


   printf("Hello from STM32H523RET Local Board ID=0x%04lx!\r\n", can.getBoardID());
   if (!can.start())
   {
       printf("CAN Bus library init failed, halting!\n");
       Error_Handler();
   }

   if (isMaster)
   {
       // Run one of the CAN examples (uncomment the one you want to try).
       example1_PingSlave(0x0200);
       // example2_ChangeBoardIdAndPing(0x0200, 0x0201);
	     // example3_DrawToSlaveAndDisplay(0x200)
       // example4_SynchronizedPowerOnAndDisplay({0x0200, 0x0201}, false);
   }
   else
   {
       // Slave: just wait for commands in the following infnite loop.

   }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
	  can.process();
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
  __HAL_PWR_VOLTAGESCALING_CONFIG(PWR_REGULATOR_VOLTAGE_SCALE3);

  while(!__HAL_PWR_GET_FLAG(PWR_FLAG_VOSRDY)) {}

  /** Initializes the RCC Oscillators according to the specified parameters
  * in the RCC_OscInitTypeDef structure.
  */
  RCC_OscInitStruct.OscillatorType = RCC_OSCILLATORTYPE_HSE;
  RCC_OscInitStruct.HSEState = RCC_HSE_ON;
  RCC_OscInitStruct.PLL.PLLState = RCC_PLL_ON;
  RCC_OscInitStruct.PLL.PLLSource = RCC_PLL1_SOURCE_HSE;
  RCC_OscInitStruct.PLL.PLLM = 3;
  RCC_OscInitStruct.PLL.PLLN = 15;
  RCC_OscInitStruct.PLL.PLLP = 2;
  RCC_OscInitStruct.PLL.PLLQ = 10;
  RCC_OscInitStruct.PLL.PLLR = 2;
  RCC_OscInitStruct.PLL.PLLRGE = RCC_PLL1_VCIRANGE_3;
  RCC_OscInitStruct.PLL.PLLVCOSEL = RCC_PLL1_VCORANGE_WIDE;
  RCC_OscInitStruct.PLL.PLLFRACN = 0;
  if (HAL_RCC_OscConfig(&RCC_OscInitStruct) != HAL_OK)
  {
    Error_Handler();
  }

  /** Initializes the CPU, AHB and APB buses clocks
  */
  RCC_ClkInitStruct.ClockType = RCC_CLOCKTYPE_HCLK|RCC_CLOCKTYPE_SYSCLK
                              |RCC_CLOCKTYPE_PCLK1|RCC_CLOCKTYPE_PCLK2
                              |RCC_CLOCKTYPE_PCLK3;
  RCC_ClkInitStruct.SYSCLKSource = RCC_SYSCLKSOURCE_PLLCLK;
  RCC_ClkInitStruct.AHBCLKDivider = RCC_SYSCLK_DIV1;
  RCC_ClkInitStruct.APB1CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB2CLKDivider = RCC_HCLK_DIV1;
  RCC_ClkInitStruct.APB3CLKDivider = RCC_HCLK_DIV1;

  if (HAL_RCC_ClockConfig(&RCC_ClkInitStruct, FLASH_LATENCY_4) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure the programming delay
  */
  __HAL_FLASH_SET_PROGRAM_DELAY(FLASH_PROGRAMMING_DELAY_2);
}

/**
  * @brief FDCAN2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_FDCAN2_Init(void)
{

  /* USER CODE BEGIN FDCAN2_Init 0 */

  /* USER CODE END FDCAN2_Init 0 */

  /* USER CODE BEGIN FDCAN2_Init 1 */

  /* USER CODE END FDCAN2_Init 1 */
  hfdcan2.Instance = FDCAN2;
  hfdcan2.Init.ClockDivider = FDCAN_CLOCK_DIV1;
  hfdcan2.Init.FrameFormat = FDCAN_FRAME_FD_BRS;
  hfdcan2.Init.Mode = FDCAN_MODE_NORMAL;
  hfdcan2.Init.AutoRetransmission = ENABLE;
  hfdcan2.Init.TransmitPause = DISABLE;
  hfdcan2.Init.ProtocolException = DISABLE;
  hfdcan2.Init.NominalPrescaler = 1;
  hfdcan2.Init.NominalSyncJumpWidth = 2;
  hfdcan2.Init.NominalTimeSeg1 = 157;
  hfdcan2.Init.NominalTimeSeg2 = 2;
  hfdcan2.Init.DataPrescaler = 1;
  hfdcan2.Init.DataSyncJumpWidth = 9;
  hfdcan2.Init.DataTimeSeg1 = 10;
  hfdcan2.Init.DataTimeSeg2 = 9;
  hfdcan2.Init.StdFiltersNbr = 1;
  hfdcan2.Init.ExtFiltersNbr = 1;
  hfdcan2.Init.TxFifoQueueMode = FDCAN_TX_FIFO_OPERATION;
  if (HAL_FDCAN_Init(&hfdcan2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN FDCAN2_Init 2 */

  /* USER CODE END FDCAN2_Init 2 */

}

/**
  * @brief I2C1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C1_Init(void)
{

  /* USER CODE BEGIN I2C1_Init 0 */

  /* USER CODE END I2C1_Init 0 */

  /* USER CODE BEGIN I2C1_Init 1 */

  /* USER CODE END I2C1_Init 1 */
  hi2c1.Instance = I2C1;
  hi2c1.Init.Timing = 0x10C0ECFF;
  hi2c1.Init.OwnAddress1 = 0;
  hi2c1.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c1.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c1.Init.OwnAddress2 = 0;
  hi2c1.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c1.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c1.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c1) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c1, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c1, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C1_Init 2 */

  /* USER CODE END I2C1_Init 2 */

}

/**
  * @brief I2C3 Initialization Function
  * @param None
  * @retval None
  */
static void MX_I2C3_Init(void)
{

  /* USER CODE BEGIN I2C3_Init 0 */

  /* USER CODE END I2C3_Init 0 */

  /* USER CODE BEGIN I2C3_Init 1 */

  /* USER CODE END I2C3_Init 1 */
  hi2c3.Instance = I2C3;
  hi2c3.Init.Timing = 0x10C0ECFF;
  hi2c3.Init.OwnAddress1 = 0;
  hi2c3.Init.AddressingMode = I2C_ADDRESSINGMODE_7BIT;
  hi2c3.Init.DualAddressMode = I2C_DUALADDRESS_DISABLE;
  hi2c3.Init.OwnAddress2 = 0;
  hi2c3.Init.OwnAddress2Masks = I2C_OA2_NOMASK;
  hi2c3.Init.GeneralCallMode = I2C_GENERALCALL_DISABLE;
  hi2c3.Init.NoStretchMode = I2C_NOSTRETCH_DISABLE;
  if (HAL_I2C_Init(&hi2c3) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Analogue filter
  */
  if (HAL_I2CEx_ConfigAnalogFilter(&hi2c3, I2C_ANALOGFILTER_ENABLE) != HAL_OK)
  {
    Error_Handler();
  }

  /** Configure Digital filter
  */
  if (HAL_I2CEx_ConfigDigitalFilter(&hi2c3, 0) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN I2C3_Init 2 */

  /* USER CODE END I2C3_Init 2 */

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
  hspi1.Init.Direction = SPI_DIRECTION_1LINE;
  hspi1.Init.DataSize = SPI_DATASIZE_4BIT;
  hspi1.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi1.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi1.Init.NSS = SPI_NSS_SOFT;
  hspi1.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi1.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi1.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi1.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi1.Init.CRCPolynomial = 0x7;
  hspi1.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi1.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi1.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi1.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi1.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi1.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi1.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi1.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  hspi1.Init.ReadyMasterManagement = SPI_RDY_MASTER_MANAGEMENT_INTERNALLY;
  hspi1.Init.ReadyPolarity = SPI_RDY_POLARITY_HIGH;
  if (HAL_SPI_Init(&hspi1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI1_Init 2 */

  /* USER CODE END SPI1_Init 2 */

}

/**
  * @brief SPI2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_SPI2_Init(void)
{

  /* USER CODE BEGIN SPI2_Init 0 */

  /* USER CODE END SPI2_Init 0 */

  /* USER CODE BEGIN SPI2_Init 1 */

  /* USER CODE END SPI2_Init 1 */
  /* SPI2 parameter configuration*/
  hspi2.Instance = SPI2;
  hspi2.Init.Mode = SPI_MODE_MASTER;
  hspi2.Init.Direction = SPI_DIRECTION_2LINES;
  hspi2.Init.DataSize = SPI_DATASIZE_4BIT;
  hspi2.Init.CLKPolarity = SPI_POLARITY_LOW;
  hspi2.Init.CLKPhase = SPI_PHASE_1EDGE;
  hspi2.Init.NSS = SPI_NSS_SOFT;
  hspi2.Init.BaudRatePrescaler = SPI_BAUDRATEPRESCALER_2;
  hspi2.Init.FirstBit = SPI_FIRSTBIT_MSB;
  hspi2.Init.TIMode = SPI_TIMODE_DISABLE;
  hspi2.Init.CRCCalculation = SPI_CRCCALCULATION_DISABLE;
  hspi2.Init.CRCPolynomial = 0x7;
  hspi2.Init.NSSPMode = SPI_NSS_PULSE_ENABLE;
  hspi2.Init.NSSPolarity = SPI_NSS_POLARITY_LOW;
  hspi2.Init.FifoThreshold = SPI_FIFO_THRESHOLD_01DATA;
  hspi2.Init.MasterSSIdleness = SPI_MASTER_SS_IDLENESS_00CYCLE;
  hspi2.Init.MasterInterDataIdleness = SPI_MASTER_INTERDATA_IDLENESS_00CYCLE;
  hspi2.Init.MasterReceiverAutoSusp = SPI_MASTER_RX_AUTOSUSP_DISABLE;
  hspi2.Init.MasterKeepIOState = SPI_MASTER_KEEP_IO_STATE_DISABLE;
  hspi2.Init.IOSwap = SPI_IO_SWAP_DISABLE;
  hspi2.Init.ReadyMasterManagement = SPI_RDY_MASTER_MANAGEMENT_INTERNALLY;
  hspi2.Init.ReadyPolarity = SPI_RDY_POLARITY_HIGH;
  if (HAL_SPI_Init(&hspi2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN SPI2_Init 2 */

  /* USER CODE END SPI2_Init 2 */

}

/**
  * @brief TIM15 Initialization Function
  * @param None
  * @retval None
  */
static void MX_TIM15_Init(void)
{

  /* USER CODE BEGIN TIM15_Init 0 */

  /* USER CODE END TIM15_Init 0 */

  TIM_ClockConfigTypeDef sClockSourceConfig = {0};
  TIM_MasterConfigTypeDef sMasterConfig = {0};

  /* USER CODE BEGIN TIM15_Init 1 */

  /* USER CODE END TIM15_Init 1 */
  htim15.Instance = TIM15;
  htim15.Init.Prescaler = 9;
  htim15.Init.CounterMode = TIM_COUNTERMODE_UP;
  htim15.Init.Period = 65535;
  htim15.Init.ClockDivision = TIM_CLOCKDIVISION_DIV1;
  htim15.Init.RepetitionCounter = 0;
  htim15.Init.AutoReloadPreload = TIM_AUTORELOAD_PRELOAD_DISABLE;
  if (HAL_TIM_Base_Init(&htim15) != HAL_OK)
  {
    Error_Handler();
  }
  sClockSourceConfig.ClockSource = TIM_CLOCKSOURCE_INTERNAL;
  if (HAL_TIM_ConfigClockSource(&htim15, &sClockSourceConfig) != HAL_OK)
  {
    Error_Handler();
  }
  sMasterConfig.MasterOutputTrigger = TIM_TRGO_RESET;
  sMasterConfig.MasterSlaveMode = TIM_MASTERSLAVEMODE_DISABLE;
  if (HAL_TIMEx_MasterConfigSynchronization(&htim15, &sMasterConfig) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN TIM15_Init 2 */

  /* USER CODE END TIM15_Init 2 */

}

/**
  * @brief USART1 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART1_UART_Init(void)
{

  /* USER CODE BEGIN USART1_Init 0 */

  /* USER CODE END USART1_Init 0 */

  /* USER CODE BEGIN USART1_Init 1 */

  /* USER CODE END USART1_Init 1 */
  huart1.Instance = USART1;
  huart1.Init.BaudRate = 115200;
  huart1.Init.WordLength = UART_WORDLENGTH_8B;
  huart1.Init.StopBits = UART_STOPBITS_1;
  huart1.Init.Parity = UART_PARITY_NONE;
  huart1.Init.Mode = UART_MODE_TX_RX;
  huart1.Init.HwFlowCtl = UART_HWCONTROL_NONE;
  huart1.Init.OverSampling = UART_OVERSAMPLING_16;
  huart1.Init.OneBitSampling = UART_ONE_BIT_SAMPLE_DISABLE;
  huart1.Init.ClockPrescaler = UART_PRESCALER_DIV1;
  huart1.AdvancedInit.AdvFeatureInit = UART_ADVFEATURE_NO_INIT;
  if (HAL_UART_Init(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetTxFifoThreshold(&huart1, UART_TXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_SetRxFifoThreshold(&huart1, UART_RXFIFO_THRESHOLD_1_8) != HAL_OK)
  {
    Error_Handler();
  }
  if (HAL_UARTEx_DisableFifoMode(&huart1) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART1_Init 2 */

  /* USER CODE END USART1_Init 2 */

}

/**
  * @brief USART2 Initialization Function
  * @param None
  * @retval None
  */
static void MX_USART2_UART_Init(void)
{

  /* USER CODE BEGIN USART2_Init 0 */

  /* USER CODE END USART2_Init 0 */

  /* USER CODE BEGIN USART2_Init 1 */

  /* USER CODE END USART2_Init 1 */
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
  if (HAL_UARTEx_DisableFifoMode(&huart2) != HAL_OK)
  {
    Error_Handler();
  }
  /* USER CODE BEGIN USART2_Init 2 */

  /* USER CODE END USART2_Init 2 */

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
  __HAL_RCC_GPIOC_CLK_ENABLE();
  __HAL_RCC_GPIOH_CLK_ENABLE();
  __HAL_RCC_GPIOA_CLK_ENABLE();
  __HAL_RCC_GPIOB_CLK_ENABLE();
  __HAL_RCC_GPIOD_CLK_ENABLE();

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOC, DEBUG_LED1_Pin|DEBUG_LED2_Pin|POWER_EN_IST7401_Pin|POWER_EN_EEPROM_Pin
                          |IST7401_SPI_CS1_Pin|IST7401_SPI_CS2_Pin|IST7401_SPI_CS3_Pin|IST7401_COMMON_Pin
                          |IST7401_A0_Pin|IST7401_LE_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOB, POWER_EN_CAN_Pin|POWER_EN_MICROSD_Pin|GPIO_SYNC_STM_Pin|IST7401_RESET_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pin Output Level */
  HAL_GPIO_WritePin(GPIOA, MICROSD_SPI_CS_Pin|IST7401_SPI_CS4_Pin, GPIO_PIN_RESET);

  /*Configure GPIO pins : DEBUG_LED1_Pin DEBUG_LED2_Pin POWER_EN_IST7401_Pin POWER_EN_EEPROM_Pin
                           IST7401_SPI_CS1_Pin IST7401_SPI_CS2_Pin IST7401_SPI_CS3_Pin IST7401_COMMON_Pin
                           IST7401_A0_Pin IST7401_LE_Pin */
  GPIO_InitStruct.Pin = DEBUG_LED1_Pin|DEBUG_LED2_Pin|POWER_EN_IST7401_Pin|POWER_EN_EEPROM_Pin
                          |IST7401_SPI_CS1_Pin|IST7401_SPI_CS2_Pin|IST7401_SPI_CS3_Pin|IST7401_COMMON_Pin
                          |IST7401_A0_Pin|IST7401_LE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOC, &GPIO_InitStruct);

  /*Configure GPIO pin : GPIO_MASTER_SLAVE_Pin */
  GPIO_InitStruct.Pin = GPIO_MASTER_SLAVE_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIO_MASTER_SLAVE_GPIO_Port, &GPIO_InitStruct);

  /*Configure GPIO pins : POWER_EN_CAN_Pin POWER_EN_MICROSD_Pin GPIO_SYNC_STM_Pin IST7401_RESET_Pin */
  GPIO_InitStruct.Pin = POWER_EN_CAN_Pin|POWER_EN_MICROSD_Pin|GPIO_SYNC_STM_Pin|IST7401_RESET_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : IST7401_BUSY_Pin DEBUG_BTN1_Pin DEBUG_BTN2_Pin */
  GPIO_InitStruct.Pin = IST7401_BUSY_Pin|DEBUG_BTN1_Pin|DEBUG_BTN2_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(GPIOB, &GPIO_InitStruct);

  /*Configure GPIO pins : MICROSD_SPI_CS_Pin IST7401_SPI_CS4_Pin */
  GPIO_InitStruct.Pin = MICROSD_SPI_CS_Pin|IST7401_SPI_CS4_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
  HAL_GPIO_Init(GPIOA, &GPIO_InitStruct);

  /*Configure GPIO pin : FUEL_GAUGE_INT_Pin */
  GPIO_InitStruct.Pin = FUEL_GAUGE_INT_Pin;
  GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
  GPIO_InitStruct.Pull = GPIO_NOPULL;
  HAL_GPIO_Init(FUEL_GAUGE_INT_GPIO_Port, &GPIO_InitStruct);

  /* USER CODE BEGIN MX_GPIO_Init_2 */

  /* USER CODE END MX_GPIO_Init_2 */
}

/* USER CODE BEGIN 4 */
extern "C" int _write(int file, char *ptr, int len)
{
    HAL_UART_Transmit(&huart1, (uint8_t *)ptr, len, HAL_MAX_DELAY);
    return len;
}

// Declare FDCAN
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef* hfdcan, uint32_t RxFifo0ITs)
{
    (void)hfdcan;

    if ((RxFifo0ITs & FDCAN_IT_RX_FIFO0_NEW_MESSAGE) != 0)
    {
        while (HAL_FDCAN_GetRxFifoFillLevel(hfdcan, FDCAN_RX_FIFO0) > 0)
            can.onMessageReceived();
    }
}

// Callback for the FDCAN - If for some case errors triggers bus-off mode, this should be triggered and
// should start the FDCAN back again. Better way would be to add some indication that there is come issue
// on the CAN BUS so the user is somehow informed about the issue.
void HAL_FDCAN_ErrorStatusCallback(FDCAN_HandleTypeDef* hfdcan, uint32_t ErrorStatusITs)
{
    // If the error is bus-off (disable CAN due too much errors accumulated), try to re-enable the CAN bus.
    if (ErrorStatusITs == FDCAN_IT_BUS_OFF)
    {
        // Stop the CAN-Bus so we can re-initialize/restart it.
        HAL_FDCAN_Stop(hfdcan);
        HAL_FDCAN_Start(hfdcan);
    }
}

void HAL_FDCAN_TxFifoEmptyCallback(FDCAN_HandleTypeDef* hfdcan)
{
    (void)hfdcan;

    can.onTransmissionDone();
}
/* USER CODE END 4 */

/**
  * @brief  This function is executed in case of error occurrence.
  * @retval None
  */
void Error_Handler(void)
{
  /* USER CODE BEGIN Error_Handler_Debug */
  /* User can add his own implementation to report the HAL error return state */
  __disable_irq();
  while (1)
  {
  }
  /* USER CODE END Error_Handler_Debug */
}
#ifdef USE_FULL_ASSERT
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
