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
#include <string.h>
#include "IST7400Library.h"
#include "pinMapping.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// USART1 baud rate (CP2102N USB-UART on the USB-C port). Used for both the upload and the log.
// Must match --baud of tools/upload_waveform.py. 921600 and 2000000 divide cleanly from 100 MHz.
#define UART_BAUD               115200UL

// Waveform slot size (S2200LUT, placed in the WAVEFORM flash region by the linker script).
#define WAVEFORM_SLOT_BYTES     (30UL * 1024UL)

// Largest frame payload accepted (data frame = 2 B sequence + chunk).
#define FRAME_MAX_PAYLOAD       1026U

// Number of cascaded IST7401D chips on the SOL7401.
#define IST_CHIP_COUNT          4

// Frame format host -> board:  0x55 0xAA | type | len (LE16) | payload[len] | CRC-16 (LE16)
// CRC-16/CCITT-FALSE over type, len and payload. Board -> host: text lines only (see README).
#define FRAME_SYNC1             0x55
#define FRAME_SYNC2             0xAA
#define FRAME_TYPE_PING         'P'   // no payload                  -> "PONG"
#define FRAME_TYPE_START        'S'   // size u32, crc32 u32         -> "OK S" / "ERR S ..."
#define FRAME_TYPE_DATA         'D'   // seq u16, data               -> "ACK seq" / "NAK expected reason"
#define FRAME_TYPE_REFRESH      'R'   // color u8                    -> "REFRESH ..."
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
// State of the current upload.
struct Upload
{
    bool     active;
    uint32_t size;            // Bytes announced in START.
    uint32_t hostCrc;         // CRC-32 announced in START.
    uint32_t received;        // Bytes applied so far.
    uint16_t nextSeq;         // Next data frame expected.
    uint32_t crc;             // Running CRC-32 of applied data.
    bool     libOk;           // All setWaveformChunkedDefault() calls returned true.
    uint64_t startCyc;        // START received.
    uint64_t firstDataCyc;    // First data frame received.
    uint64_t cbCycTotal;      // Time in setWaveformChunkedDefault() (RAM copy + flash burns).
    uint32_t cbCycMax;        // Longest single call.
    uint32_t lastCyc;         // Last call: final flash burn + LUT rebuild.
    uint32_t frames;          // Data frames applied.
    uint32_t dupFrames;       // Duplicate data frames (host resent after a lost ACK).
    uint32_t badFrames;       // Frames with a bad CRC or length.
};

static Upload g_up;

// false while flash holds a partial upload: a refresh would rebuild the LUT from it.
static bool g_waveformValid = true;

static uint32_t g_uartErrors = 0;

// Payload buffer for one frame.
static uint8_t g_payload[FRAME_MAX_PAYLOAD];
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
/* USER CODE END PFP */

/* Private user code ---------------------------------------------------------*/
/* USER CODE BEGIN 0 */

// ---------------------------------------------------------------------------------------------
// Timing: DWT cycle counter (100 MHz -> 10 ns), extended to 64 bits in the SysTick.
// ---------------------------------------------------------------------------------------------
static volatile uint64_t s_cycleAcc = 0;
static volatile uint32_t s_cycleLast = 0;

static void cycleCounterInit()
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

extern "C" void HAL_IncTick(void)
{
    uwTick += (uint32_t)uwTickFreq;

    uint32_t now = DWT->CYCCNT;
    s_cycleAcc += (uint32_t)(now - s_cycleLast);
    s_cycleLast = now;
}

static uint64_t cyclesNow()
{
    uint32_t primask = __get_PRIMASK();
    __disable_irq();
    uint64_t value = s_cycleAcc + (uint32_t)(DWT->CYCCNT - s_cycleLast);
    __set_PRIMASK(primask);
    return value;
}

static uint32_t cyclesToUs(uint64_t cycles)
{
    return (uint32_t)(cycles / (SystemCoreClock / 1000000UL));
}

// ---------------------------------------------------------------------------------------------
// Checksums
// ---------------------------------------------------------------------------------------------
static uint32_t crc32Update(uint32_t crc, const uint8_t* data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
    {
        crc ^= data[i];
        for (uint8_t b = 0; b < 8; b++)
            crc = (crc >> 1) ^ (0xEDB88320UL & (0UL - (crc & 1UL)));
    }
    return crc;
}

static uint32_t crc32(const uint8_t* data, uint32_t len)
{
    return ~crc32Update(0xFFFFFFFFUL, data, len);
}

// CRC-16/CCITT-FALSE (poly 0x1021, init 0xFFFF).
static uint16_t crc16Update(uint16_t crc, const uint8_t* data, uint32_t len)
{
    for (uint32_t i = 0; i < len; i++)
    {
        crc ^= (uint16_t)data[i] << 8;
        for (uint8_t b = 0; b < 8; b++)
            crc = (crc & 0x8000U) ? (uint16_t)((crc << 1) ^ 0x1021U) : (uint16_t)(crc << 1);
    }
    return crc;
}

// ---------------------------------------------------------------------------------------------
// UART receive (polled). The host sends one frame and waits for the answer before the next,
// so nothing arrives while the board is busy (flash burn with interrupts off, printf, refresh).
// ---------------------------------------------------------------------------------------------
static bool uartGetByte(uint8_t* b, uint32_t timeoutMs)
{
    USART_TypeDef* u = huart1.Instance;
    uint32_t start = HAL_GetTick();

    while (1)
    {
        uint32_t isr = u->ISR;

        if (isr & (USART_ISR_ORE | USART_ISR_FE | USART_ISR_NE | USART_ISR_PE))
        {
            u->ICR = USART_ICR_ORECF | USART_ICR_FECF | USART_ICR_NECF | USART_ICR_PECF;
            g_uartErrors++;
        }

        if (isr & USART_ISR_RXNE_RXFNE)
        {
            *b = (uint8_t)u->RDR;
            return true;
        }

        if (HAL_GetTick() - start >= timeoutMs)
            return false;
    }
}

enum FrameResult { eFrameNone, eFrameOk, eFrameBad };

// Wait up to 100 ms for a frame start; once it started, each further byte may take up to 50 ms.
static FrameResult readFrame(uint8_t& type, uint16_t& len)
{
    uint8_t b;

    // Sync: 0x55 0xAA.
    if (!uartGetByte(&b, 100) || b != FRAME_SYNC1)
        return eFrameNone;
    if (!uartGetByte(&b, 50) || b != FRAME_SYNC2)
        return eFrameNone;

    uint8_t hdr[3];
    for (uint8_t i = 0; i < 3; i++)
        if (!uartGetByte(&hdr[i], 50))
            return eFrameBad;

    type = hdr[0];
    len = hdr[1] | (hdr[2] << 8);
    if (len > FRAME_MAX_PAYLOAD)
        return eFrameBad;

    for (uint16_t i = 0; i < len; i++)
        if (!uartGetByte(&g_payload[i], 50))
            return eFrameBad;

    uint8_t c[2];
    if (!uartGetByte(&c[0], 50) || !uartGetByte(&c[1], 50))
        return eFrameBad;

    uint16_t crc = crc16Update(0xFFFFU, hdr, 3);
    crc = crc16Update(crc, g_payload, len);

    return (crc == (uint16_t)(c[0] | (c[1] << 8))) ? eFrameOk : eFrameBad;
}

// ---------------------------------------------------------------------------------------------
// Upload handling
// ---------------------------------------------------------------------------------------------
static void handleStart(uint16_t len)
{
    if (len != 8)
    {
        printf("ERR S length\n");
        return;
    }

    uint32_t size, hostCrc;
    memcpy(&size, &g_payload[0], 4);
    memcpy(&hostCrc, &g_payload[4], 4);

    if (size == 0 || size > WAVEFORM_SLOT_BYTES)
    {
        printf("ERR S size %lu (max %lu)\n", size, WAVEFORM_SLOT_BYTES);
        return;
    }

    if (g_up.active)
        printf("# Previous upload abandoned after %lu of %lu bytes.\n", g_up.received, g_up.size);

    // Start clean even if a previous upload stopped half way.
    ist.resetWaveformChunked();

    memset(&g_up, 0, sizeof(g_up));
    g_up.active = true;
    g_up.size = size;
    g_up.hostCrc = hostCrc;
    g_up.crc = 0xFFFFFFFFUL;
    g_up.libOk = true;
    g_up.startCyc = cyclesNow();

    HAL_GPIO_WritePin(DEBUG_LED2_GPIO_Port, DEBUG_LED2_Pin, GPIO_PIN_SET);
    printf("OK S\n");
}

static void finishUpload()
{
    uint64_t endCyc = cyclesNow();
    uint32_t rxCrc = ~g_up.crc;
    uint32_t flashCrc = crc32(S2200LUT, g_up.size);
    bool ok = g_up.libOk && (rxCrc == g_up.hostCrc) && (flashCrc == g_up.hostCrc);

    g_up.active = false;
    g_waveformValid = ok;
    HAL_GPIO_WritePin(DEBUG_LED2_GPIO_Port, DEBUG_LED2_Pin, GPIO_PIN_RESET);

    // Machine-readable result for the script.
    printf("DONE ok=%d bytes=%lu frames=%lu dup=%lu bad=%lu uart_err=%lu "
           "crc=%08lX flash_crc=%08lX total_us=%lu rx_us=%lu cb_us=%lu cb_max_us=%lu last_us=%lu\n",
           ok ? 1 : 0, g_up.received, g_up.frames, g_up.dupFrames, g_up.badFrames, g_uartErrors,
           rxCrc, flashCrc,
           cyclesToUs(endCyc - g_up.startCyc),
           cyclesToUs(endCyc - g_up.firstDataCyc),
           cyclesToUs(g_up.cbCycTotal),
           cyclesToUs(g_up.cbCycMax),
           cyclesToUs(g_up.lastCyc));

    if (!ok)
        printf("# Upload FAILED (%s). Do not refresh until a complete upload succeeded.\n",
               !g_up.libOk ? "flash write" : "CRC mismatch");
}

static void handleData(uint16_t len)
{
    if (len < 3)
    {
        g_up.badFrames++;
        printf("NAK %u length\n", g_up.nextSeq);
        return;
    }

    const uint16_t seq = g_payload[0] | (g_payload[1] << 8);
    const uint8_t* data = &g_payload[2];
    const uint32_t dataLen = len - 2U;

    if (!g_up.active)
    {
        printf("NAK %u not_started\n", seq);
        return;
    }

    if (seq < g_up.nextSeq)
    {
        // Already applied, our ACK got lost. Acknowledge again, do not write twice.
        g_up.dupFrames++;
        printf("ACK %u\n", seq);
        return;
    }

    if (seq > g_up.nextSeq)
    {
        printf("NAK %u gap\n", g_up.nextSeq);
        return;
    }

    if (g_up.received + dataLen > g_up.size)
    {
        printf("NAK %u overflow\n", g_up.nextSeq);
        return;
    }

    if (g_up.frames == 0)
    {
        g_up.firstDataCyc = cyclesNow();
        g_waveformValid = false;   // Flash is being overwritten from now on.
    }

    const bool last = (g_up.received + dataLen) == g_up.size;

    g_up.crc = crc32Update(g_up.crc, data, dataLen);

    uint64_t c0 = cyclesNow();
    if (!ist.setWaveformChunkedDefault(data, dataLen, last))
        g_up.libOk = false;
    uint32_t dt = (uint32_t)(cyclesNow() - c0);

    g_up.cbCycTotal += dt;
    if (dt > g_up.cbCycMax)
        g_up.cbCycMax = dt;

    g_up.received += dataLen;
    g_up.frames++;
    g_up.nextSeq++;

    printf("ACK %u\n", seq);

    if (last)
    {
        g_up.lastCyc = dt;
        finishUpload();
    }
}

// ---------------------------------------------------------------------------------------------
// Refresh with one color, timed (same steps as IST7400::display(false)).
// ---------------------------------------------------------------------------------------------
static void handleRefresh(uint16_t len)
{
    if (len != 1)
    {
        printf("ERR R length\n");
        return;
    }

    if (g_up.active || !g_waveformValid)
    {
        printf("ERR R waveform in flash is incomplete, upload it again first\n");
        return;
    }

    const uint8_t color = g_payload[0];
    bool ok = true;

    HAL_GPIO_WritePin(DEBUG_LED1_GPIO_Port, DEBUG_LED1_Pin, GPIO_PIN_SET);

    uint64_t c0 = cyclesNow();
    for (uint8_t seg = 0; seg < IST7400_LIBRARY_MAX_SEGMENTS_PER_OUTPUT; seg++)
        ist.setSegmentColor(0, seg, color, 0);

    uint64_t c1 = cyclesNow();
    if (!ist.powerOn())
        ok = false;

    uint64_t c2 = cyclesNow();
    HAL_Delay(200);

    g_istSpiBytes = 0;
    g_istSpiCycles = 0;
    g_istFrames = 0;
    g_istFrameOverruns = 0;

    uint64_t c3 = cyclesNow();
    IST7400_Display(0, IST_CHIP_COUNT - 1);
    uint64_t c4 = cyclesNow();

    if (!ist.powerOff())
        ok = false;
    uint64_t c5 = cyclesNow();

    HAL_GPIO_WritePin(DEBUG_LED1_GPIO_Port, DEBUG_LED1_Pin, GPIO_PIN_RESET);

    const uint32_t displayUs = cyclesToUs(c4 - c3);
    printf("REFRESH ok=%d color=%u fill_us=%lu power_on_us=%lu settle_us=%lu display_us=%lu "
           "frames=%lu per_frame_us=%lu target_us=%lu overruns=%lu spi_bytes=%lu spi_us=%lu "
           "power_off_us=%lu total_us=%lu\n",
           ok ? 1 : 0, color,
           cyclesToUs(c1 - c0), cyclesToUs(c2 - c1), cyclesToUs(c3 - c2), displayUs,
           g_istFrames, g_istFrames ? displayUs / g_istFrames : 0UL, IST7400_FRAME_PERIOD_US,
           g_istFrameOverruns, g_istSpiBytes, cyclesToUs(g_istSpiCycles),
           cyclesToUs(c5 - c4), cyclesToUs(c5 - c0));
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
  cycleCounterInit();

  // Upload and log share USART1. Re-init at UART_BAUD (CubeMX config is 115200).
  if (huart1.Init.BaudRate != UART_BAUD)
  {
      huart1.Init.BaudRate = UART_BAUD;
      if (HAL_UART_Init(&huart1) != HAL_OK)
          Error_Handler();
  }

  HAL_GPIO_WritePin(POWER_EN_EEPROM_GPIO_Port, POWER_EN_EEPROM_Pin, GPIO_PIN_SET);
  // TIM15 runs at 10MHz (100MHz APB2 timer clock / 10), prescaler is set in MX_TIM15_Init().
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

  // Init also builds the RAM LUT from S2200LUT in flash.
  if (!ist.init(IST_CHIP_COUNT, &htim15))
  {
      printf("# IST7400 Library init failed, halting!\n");
      Error_Handler();
  }

  if (!ist.configPinMaping(pinMappingDefine, 1))
  {
      printf("# Pin mapping has failed, halting!\n");
      Error_Handler();
  }

  printf("# SOL7401 UART waveform upload example, %lu baud\n", UART_BAUD);
  printf("# S2200LUT @ 0x%08lX, slot %lu bytes, CRC32 of slot 0x%08lX\n",
         (uint32_t)S2200LUT, WAVEFORM_SLOT_BYTES, crc32(S2200LUT, WAVEFORM_SLOT_BYTES));
  printf("# Waiting for tools/upload_waveform.py\n");
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    uint8_t type = 0;
    uint16_t len = 0;

    FrameResult r = readFrame(type, len);

    if (r == eFrameBad)
    {
        g_up.badFrames++;
        if (g_up.active)
            printf("NAK %u crc\n", g_up.nextSeq);
        else
            printf("ERR frame\n");
    }
    else if (r == eFrameOk)
    {
        switch (type)
        {
        case FRAME_TYPE_PING:    printf("PONG\n"); break;
        case FRAME_TYPE_START:   handleStart(len); break;
        case FRAME_TYPE_DATA:    handleData(len); break;
        case FRAME_TYPE_REFRESH: handleRefresh(len); break;
        default:                 printf("ERR type %u\n", type); break;
        }
    }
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
