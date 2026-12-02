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
#include "can.h"
#include "IST7400Library.h"
#include "pinMapping.h"
/* USER CODE END Includes */

/* Private typedef -----------------------------------------------------------*/
/* USER CODE BEGIN PTD */

/* USER CODE END PTD */

/* Private define ------------------------------------------------------------*/
/* USER CODE BEGIN PD */
// CAN IDs. Role (and therefore ID) is picked by the MASTER/SLAVE switch, nothing is written to flash.
#define MASTER_BOARD_ID         0x0100UL
#define SLAVE_BOARD_ID          0x0200UL

// Size of the waveform LUT (S2200LUT in IST7400Library.cpp, placed in the WAVEFORM flash region).
#define WAVEFORM_SIZE_BYTES     (30UL * 1024UL)

// 1 = CANProtocol::sendWaveformAcked(): per-chunk ACK, sliding window, retransmission, no fixed delay.
// 0 = CANProtocol::sendWaveform(): original, 5 ms HAL_Delay after every frame, ACK only on the last chunk.
// Both boards must run the same setting.
#define WAVEFORM_TRANSFER_ACKED 1

// Chunks in flight for the acked transfer. Keep <= 2 (slave RX FIFO holds 3 frames, CPU stalls on flash erase).
#define WAVEFORM_WINDOW         2

// Payload bytes per CAN-FD frame.
#if WAVEFORM_TRANSFER_ACKED
#define WAVEFORM_CHUNK_BYTES    ((uint32_t)CANProtocol::c_waveformAckedChunkLen)  // 53
#else
#define WAVEFORM_CHUNK_BYTES    56UL  // 64 - 6 header - 1 len - 1 isLast
#endif

// Master waits this long for the slave to confirm the last chunk (flash burn + LUT rebuild).
#define WAVEFORM_ACK_TIMEOUT_MS 10000UL

// Slave gives up on a transfer if no chunk arrives for this long.
#define WAVEFORM_RX_TIMEOUT_MS  2000UL

// Number of cascaded IST7401D chips on the SOL7401.
#define IST_CHIP_COUNT          4

// After each waveform transfer the slave fills all segments with one color and refreshes.
// The color starts here and advances by one on every run (BTN1), so each refresh is visible.
#define FILL_COLOR_FIRST        7   // Blue
#define FILL_COLOR_COUNT        10  // Colors 0..9 of the Soldered waveform

// Max wait for the slave's timed refresh (power on + full waveform + power off).
#define DISPLAY_TIMEOUT_MS      60000UL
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
// Slave-side statistics for one waveform transfer. Times are in DWT cycles (SysTick stops while
// the IST library erases flash with interrupts disabled, the cycle counter does not).
struct WaveformRxStats
{
    bool     active;          // First chunk seen, last chunk not yet.
    bool     done;            // Last chunk handled, results waiting to be printed.
    bool     ok;              // All setWaveformChunkedDefault() calls returned true.
    uint32_t chunks;
    uint32_t bytes;
    uint32_t crc;             // CRC-32 of the received payload (running).
    uint64_t firstCyc;        // Cycle count at first chunk.
    uint32_t lastActivityTick;// HAL tick of the latest chunk (for the RX timeout).
    uint64_t endCyc;          // Cycle count after the last chunk was fully processed.
    uint32_t cbCycTotal;      // Time spent inside the chunk callback (copy + flash burn).
    uint32_t cbCycMax;        // Longest single chunk callback.
    uint32_t lastChunkCyc;    // Last chunk callback: final burn + IST7400_Set_Temperature_WF_Zone().
};

static volatile WaveformRxStats g_rx;

// Master-side flags, set from the CAN response callback.
static volatile bool     g_pongReceived = false;
static volatile bool     g_waveformAck = false;
static volatile uint8_t  g_waveformAckResult = 0;
static volatile uint64_t g_waveformAckCyc = 0;

// Slave: result of the last timed refresh, printed from the main loop after the reply is sent.
static CANProtocol::DisplayTiming g_lastDisplayTiming;
static volatile bool    g_displayReportPending = false;
static volatile uint8_t g_lastDisplayColor = 0;
static volatile bool    g_lastDisplayOk = false;

static const char* const c_colorNames[FILL_COLOR_COUNT] =
{
    "White", "Pink", "Red", "Orange", "Yellow", "Green", "Turquoise", "Blue", "Purple", "Black"
};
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

// ---------------------------------------------------------------------------------------------
// Timing helpers (DWT cycle counter, SYSCLK = 100 MHz -> 10 ns resolution, extended to 64 bits).
// ---------------------------------------------------------------------------------------------
static void cycleCounterInit()
{
    CoreDebug->DEMCR |= CoreDebug_DEMCR_TRCENA_Msk;
    DWT->CYCCNT = 0;
    DWT->CTRL |= DWT_CTRL_CYCCNTENA_Msk;
}

// The 32-bit DWT counter wraps every ~42.9 s at 100 MHz, a slave refresh can take longer.
// It is extended to 64 bits in the SysTick (HAL_IncTick below), so any interval is measured
// correctly as long as interrupts are not disabled for more than ~42 s at a time.
static volatile uint64_t s_cycleAcc = 0;
static volatile uint32_t s_cycleLast = 0;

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

// Microseconds fit in 32 bits for ~71 minutes.
static uint32_t cyclesToUs(uint64_t cycles)
{
    return (uint32_t)(cycles / (SystemCoreClock / 1000000UL));
}

// Prints microseconds as "x.yyy ms".
static void printMs(const char* label, uint32_t us)
{
    printf("  %-28s %6lu.%03lu ms\r\n", label, us / 1000UL, us % 1000UL);
}

// ---------------------------------------------------------------------------------------------
// CRC-32 (IEEE 802.3, reflected, poly 0xEDB88320). Used to check that the slave got exactly
// what the master sent. Start with 0xFFFFFFFF, finish with ~crc.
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

// ---------------------------------------------------------------------------------------------
// SLAVE
// ---------------------------------------------------------------------------------------------
void pingPacketLedAck(uint32_t /*_boardId*/)
{
    // Toggle the LED indicating that board received ping packet
    HAL_GPIO_WritePin(DEBUG_LED1_GPIO_Port, DEBUG_LED1_Pin, GPIO_PIN_SET);
    HAL_Delay(50);
    HAL_GPIO_WritePin(DEBUG_LED1_GPIO_Port, DEBUG_LED1_Pin, GPIO_PIN_RESET);
}

/**
 * @brief Called by CANProtocol for every received waveform chunk (from can.process(), not ISR).
 *        Collects timing/CRC and hands the chunk to the IST library, which buffers it in RAM and
 *        burns each full 8 kB flash sector into S2200LUT. On the last chunk the library also burns
 *        the remainder and rebuilds the RAM LUT (IST7400_Set_Temperature_WF_Zone(0)).
 */
void onWaveformChunk(const uint8_t* data, uint32_t len, bool last)
{
    uint64_t t0 = cyclesNow();

    if (!g_rx.active)
    {
        g_rx.active = true;
        g_rx.done = false;
        g_rx.ok = true;
        g_rx.chunks = 0;
        g_rx.bytes = 0;
        g_rx.crc = 0xFFFFFFFFUL;
        g_rx.firstCyc = t0;
        g_rx.cbCycTotal = 0;
        g_rx.cbCycMax = 0;
        g_rx.lastChunkCyc = 0;
        HAL_GPIO_WritePin(DEBUG_LED2_GPIO_Port, DEBUG_LED2_Pin, GPIO_PIN_SET);
    }

    g_rx.crc = crc32Update(g_rx.crc, data, len);
    g_rx.bytes += len;
    g_rx.chunks++;

    if (!ist.setWaveformChunkedDefault(data, len, last))
        g_rx.ok = false;

    uint64_t t1 = cyclesNow();
    uint32_t dt = (uint32_t)(t1 - t0);
    g_rx.cbCycTotal += dt;
    if (dt > g_rx.cbCycMax)
        g_rx.cbCycMax = dt;
    g_rx.lastActivityTick = HAL_GetTick();

    if (last)
    {
        g_rx.lastChunkCyc = dt;
        g_rx.endCyc = t1;
        g_rx.active = false;
        g_rx.done = true;
        HAL_GPIO_WritePin(DEBUG_LED2_GPIO_Port, DEBUG_LED2_Pin, GPIO_PIN_RESET);
    }
}

// Printed from the main loop, after the library has already sent the ACK to the master.
static void slavePrintWaveformReport()
{
    uint32_t rxCrc = ~g_rx.crc;
    uint32_t flashCrc = crc32(S2200LUT, g_rx.bytes <= WAVEFORM_SIZE_BYTES ? g_rx.bytes : WAVEFORM_SIZE_BYTES);
    uint32_t totalUs = cyclesToUs(g_rx.endCyc - g_rx.firstCyc);

    printf("\r\n=== SLAVE: waveform received ===\r\n");
    printf("  Chunks / bytes               %lu / %lu (expected %lu / %lu)\r\n",
           g_rx.chunks, g_rx.bytes,
           (WAVEFORM_SIZE_BYTES + WAVEFORM_CHUNK_BYTES - 1) / WAVEFORM_CHUNK_BYTES, WAVEFORM_SIZE_BYTES);
    printMs("First chunk -> LUT ready", totalUs);
    printMs("Time in chunk callbacks", cyclesToUs(g_rx.cbCycTotal));
    printMs("Longest chunk callback", cyclesToUs(g_rx.cbCycMax));
    printMs("Last chunk (burn+LUT load)", cyclesToUs(g_rx.lastChunkCyc));
    printf("  CRC32 received payload       0x%08lX\r\n", rxCrc);
    printf("  CRC32 S2200LUT in flash      0x%08lX %s\r\n", flashCrc, (flashCrc == rxCrc) ? "(match)" : "(MISMATCH)");
    printf("  IST library result           %s\r\n", g_rx.ok ? "OK" : "FAILED");
    printf("  Compare CRC with master log. Waveform is now in this board's flash (S2200LUT @ 0x%08lX).\r\n",
           (uint32_t)S2200LUT);
}

static const char* colorName(uint8_t color)
{
    return (color < FILL_COLOR_COUNT) ? c_colorNames[color] : "?";
}

// Used by both boards: slave prints its own measurement, master prints what it got over CAN.
static void printDisplayTiming(const CANProtocol::DisplayTiming& t)
{
    printMs("Fill all segments (RAM)", t.fillUs);
    printMs("Power on (rst+LUT+init+boost)", t.powerOnUs);
    printMs("Settle (fixed delay)", t.settleUs);
    printMs("IST7400_Display (waveform)", t.displayUs);
    printf("    frames / per frame         %lu / %lu us (target %lu us)\r\n",
           t.frames, t.frames ? t.displayUs / t.frames : 0UL, IST7400_FRAME_PERIOD_US);
    printf("    frame overruns             %lu\r\n", t.overruns);
    printf("    SPI to IST                 %lu bytes in %lu.%03lu ms\r\n", t.spiBytes, t.spiUs / 1000UL, t.spiUs % 1000UL);
    printMs("Power off", t.powerOffUs);
    printMs("TOTAL refresh", t.totalUs);
}

/**
 * @brief Slave handler for CANProtocol::displayTimed(). Same steps as IST7400::display(false), split
 *        up so each one can be timed: fill colors, power on, 200 ms settle, IST7400_Display(), power off.
 *        IST7400_Display() is where the waveform reaches the IST chips: for every waveform frame the MCU
 *        looks up the drive level of each output in the RAM LUT, shifts it out over bit-banged SPI,
 *        latches it (LE) and waits one frame time (~7.5 ms).
 */
bool slaveTimedDisplay(uint8_t color, CANProtocol::DisplayTiming& t)
{
    bool ok = true;

    HAL_GPIO_WritePin(DEBUG_LED1_GPIO_Port, DEBUG_LED1_Pin, GPIO_PIN_SET);

    uint64_t c0 = cyclesNow();

    // All segments of connector 0 (64 segments, each driven by 4 IST outputs). RAM only.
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

    t.spiBytes = g_istSpiBytes;
    t.spiUs = cyclesToUs(g_istSpiCycles);
    t.frames = g_istFrames;
    t.overruns = g_istFrameOverruns;

    if (!ist.powerOff())
        ok = false;
    uint64_t c5 = cyclesNow();

    HAL_GPIO_WritePin(DEBUG_LED1_GPIO_Port, DEBUG_LED1_Pin, GPIO_PIN_RESET);

    t.fillUs = cyclesToUs(c1 - c0);
    t.powerOnUs = cyclesToUs(c2 - c1);
    t.settleUs = cyclesToUs(c3 - c2);
    t.displayUs = cyclesToUs(c4 - c3);
    t.powerOffUs = cyclesToUs(c5 - c4);
    t.totalUs = cyclesToUs(c5 - c0);

    g_lastDisplayTiming = t;
    g_lastDisplayColor = color;
    g_lastDisplayOk = ok;
    g_displayReportPending = true;

    return ok;
}

// ---------------------------------------------------------------------------------------------
// MASTER
// ---------------------------------------------------------------------------------------------
void onMasterResponse(uint32_t senderId, CANProtocol::EMessageType type, CANProtocol::EResult result)
{
    switch (type)
    {
    case CANProtocol::EMessageType::ePing:
        g_pongReceived = true;
        break;

    case CANProtocol::EMessageType::eWaveform:
        g_waveformAckCyc = cyclesNow();
        g_waveformAckResult = (uint8_t)result;
        g_waveformAck = true;
        break;

    default:
        printf("CAN response from 0x%04lx, type=%u, result=%u\r\n",
               senderId, (unsigned)type, (unsigned)result);
        break;
    }
}

// Ping the slave until it answers, so the transfer does not start into an empty bus.
static void masterWaitForSlave(uint32_t slaveId)
{
    printf("Waiting for slave 0x%04lx...\r\n", slaveId);
    while (1)
    {
        g_pongReceived = false;
        can.ping(slaveId);

        uint32_t start = HAL_GetTick();
        while (HAL_GetTick() - start < 500UL)
        {
            can.process();
            if (g_pongReceived)
            {
                printf("Slave 0x%04lx is online.\r\n", slaveId);
                return;
            }
        }
    }
}

/**
 * @brief Send this board's waveform (S2200LUT, 30 kB) to the slave over CAN-FD and log timing.
 *        Acked mode: the call returns once the slave ACKed the last chunk, i.e. the waveform is
 *        burned into the slave's flash and its LUT is rebuilt. That is the TOTAL time.
 *        Paced mode: "TX time" is sendWaveform(), then the master waits for the slave's final ACK.
 */
static bool masterSendWaveform(uint32_t slaveId)
{
    bool success = false;
    const uint32_t frames = (WAVEFORM_SIZE_BYTES + WAVEFORM_CHUNK_BYTES - 1) / WAVEFORM_CHUNK_BYTES;
    const uint32_t txCrc = crc32(S2200LUT, WAVEFORM_SIZE_BYTES);

    printf("\r\n=== MASTER: sending waveform to 0x%04lx (%s) ===\r\n", slaveId,
           WAVEFORM_TRANSFER_ACKED ? "acked" : "paced 5 ms");
    printf("  Waveform                     %lu bytes, %lu chunks of %lu B, CRC32 0x%08lX\r\n",
           WAVEFORM_SIZE_BYTES, frames, WAVEFORM_CHUNK_BYTES, txCrc);

    HAL_GPIO_WritePin(DEBUG_LED2_GPIO_Port, DEBUG_LED2_Pin, GPIO_PIN_SET);

#if WAVEFORM_TRANSFER_ACKED
    CANProtocol::WaveformTxStats st;

    uint64_t t0 = cyclesNow();
    bool ok = can.sendWaveformAcked(cspan(S2200LUT, WAVEFORM_SIZE_BYTES), slaveId, WAVEFORM_WINDOW,
                                    200, 5000, 10, &st);
    uint64_t t1 = cyclesNow();

    HAL_GPIO_WritePin(DEBUG_LED2_GPIO_Port, DEBUG_LED2_Pin, GPIO_PIN_RESET);

    uint32_t totalUs = cyclesToUs(t1 - t0);
    printf("  Result                       %s\r\n", ok ? "SUCCESS (all chunks ACKed)" : "FAILED (too many timeouts)");
    printMs("TOTAL (start -> last ACK)", totalUs);
    printf("  Per chunk                    %lu us\r\n", totalUs / (st.chunks ? st.chunks : 1));
    printf("  Effective throughput         %lu B/s\r\n",
           (uint32_t)((uint64_t)WAVEFORM_SIZE_BYTES * 1000000ULL / (totalUs ? totalUs : 1)));
    printf("  Frames sent / retransmitted  %lu / %lu\r\n", st.framesSent, st.retransmits);
    printf("  ACK timeouts / NACKs         %lu / %lu\r\n", st.timeouts, st.nacks);
    success = ok;
#else
    g_waveformAck = false;

    uint64_t t0 = cyclesNow();
    bool txOk = can.sendWaveform(cspan(S2200LUT, WAVEFORM_SIZE_BYTES), slaveId);
    uint64_t t1 = cyclesNow();

    uint32_t waitStart = HAL_GetTick();
    while (!g_waveformAck && (HAL_GetTick() - waitStart) < WAVEFORM_ACK_TIMEOUT_MS)
        can.process();

    HAL_GPIO_WritePin(DEBUG_LED2_GPIO_Port, DEBUG_LED2_Pin, GPIO_PIN_RESET);

    uint32_t txUs = cyclesToUs(t1 - t0);
    printf("  sendWaveform()               %s\r\n", txOk ? "OK" : "FAILED (TX FIFO timeout)");
    printMs("TX time (all frames sent)", txUs);
    printf("  TX per frame                 %lu us\r\n", txUs / frames);

    if (g_waveformAck)
    {
        uint32_t totalUs = cyclesToUs(g_waveformAckCyc - t0);
        printMs("Last frame -> slave ACK", cyclesToUs(g_waveformAckCyc - t1));
        printMs("TOTAL (start -> slave ACK)", totalUs);
        printf("  Effective throughput         %lu B/s\r\n",
               (uint32_t)((uint64_t)WAVEFORM_SIZE_BYTES * 1000000ULL / (totalUs ? totalUs : 1)));
        printf("  Slave result                 %s\r\n",
               (g_waveformAckResult == (uint8_t)CANProtocol::EResult::eSuccess) ? "SUCCESS" : "FAILURE");
        success = (g_waveformAckResult == (uint8_t)CANProtocol::EResult::eSuccess);
    }
    else
    {
        printf("  No ACK from slave within %lu ms (frames lost or slave stuck).\r\n", WAVEFORM_ACK_TIMEOUT_MS);
    }
#endif
    return success;
}

/**
 * @brief One test run: send the waveform, then have the slave refresh with one color and report
 *        the timing of the refresh back over CAN.
 */
static void masterRunTest(uint32_t slaveId)
{
    static uint8_t color = FILL_COLOR_FIRST;

    if (masterSendWaveform(slaveId))
    {
        printf("\r\n=== MASTER: slave refresh, all segments %u (%s) ===\r\n", color, colorName(color));

        CANProtocol::DisplayTiming t;
        uint64_t c0 = cyclesNow();
        bool ok = can.displayTimed(color, slaveId, t, DISPLAY_TIMEOUT_MS);
        uint32_t roundTripUs = cyclesToUs(cyclesNow() - c0);

        if (ok)
        {
            printf("  Timing reported by slave:\r\n");
            printDisplayTiming(t);
            printMs("Master request -> response", roundTripUs);
        }
        else
        {
            printf("  Refresh failed or no response within %lu ms.\r\n", DISPLAY_TIMEOUT_MS);
        }

        color = (color + 1) % FILL_COLOR_COUNT;
    }
    else
    {
        printf("Waveform transfer failed, refresh skipped.\r\n");
    }

    printf("Press BTN1 to run again.\r\n");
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

  HAL_GPIO_WritePin(GPIO_SYNC_STM_GPIO_Port, GPIO_SYNC_STM_Pin, GPIO_PIN_SET);
  HAL_GPIO_WritePin(POWER_EN_CAN_GPIO_Port, POWER_EN_CAN_Pin, GPIO_PIN_SET);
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

  // Init also builds the RAM LUT from S2200LUT in flash (IST7400_Set_Temperature_WF_Zone(0)).
  if (!ist.init(IST_CHIP_COUNT, &htim15))
  {
      printf("IST7400 Library init failed, halting!\r\n");
      Error_Handler();
  }

  if (!ist.configPinMaping(pinMappingDefine, 1))
  {
      printf("Pin mapping has failed, halting!\r\n");
      Error_Handler();
  }

  // MASTER/SLAVE switch (PA4): HIGH = master, LOW = slave. Same firmware on both boards.
  bool isMaster = (HAL_GPIO_ReadPin(GPIO_MASTER_SLAVE_GPIO_Port, GPIO_MASTER_SLAVE_Pin) != GPIO_PIN_RESET);

  printf("\r\nSOL7401 CAN waveform transfer example (%s transfer)\r\n",
         WAVEFORM_TRANSFER_ACKED ? "acked" : "paced");
  printf("S2200LUT @ 0x%08lX, %lu bytes, CRC32 0x%08lX\r\n",
         (uint32_t)S2200LUT, WAVEFORM_SIZE_BYTES, crc32(S2200LUT, WAVEFORM_SIZE_BYTES));

  if (isMaster)
  {
      printf("Board configured as MASTER (CAN ID 0x%04lx).\r\n", MASTER_BOARD_ID);
      can.setBoardID(MASTER_BOARD_ID);
      can.setMasterCallback(onMasterResponse);
  }
  else
  {
      printf("Board configured as SLAVE (CAN ID 0x%04lx). Waiting for waveform...\r\n", SLAVE_BOARD_ID);
      can.setBoardID(SLAVE_BOARD_ID);
      can.setSlaveCallbacks(
              pingPacketLedAck,
              std::bind(&IST7400::display, &ist, std::placeholders::_1),
              std::bind(&IST7400::setSegmentColor, &ist, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4),
              onWaveformChunk,
              [](uint32_t){ return false; },   // Board ID change not used in this example.
              std::bind(&IST7400::drawPixel, &ist, std::placeholders::_1, std::placeholders::_2, std::placeholders::_3, std::placeholders::_4),
              [](bool){ return IST7400::getInstance()->powerOn(); }
              );
      can.setDisplayTimedCallback(slaveTimedDisplay);
  }

  if (!can.start())
  {
      printf("CAN Bus library init failed, halting!\r\n");
      Error_Handler();
  }

  // Button idle level is captured at boot, so any press (either polarity) is detected.
  GPIO_PinState btnIdle = HAL_GPIO_ReadPin(DEBUG_BTN1_GPIO_Port, DEBUG_BTN1_Pin);

  if (isMaster)
  {
      masterWaitForSlave(SLAVE_BOARD_ID);
      masterRunTest(SLAVE_BOARD_ID);
  }
  /* USER CODE END 2 */

  /* Infinite loop */
  /* USER CODE BEGIN WHILE */
  while (1)
  {
    can.process();

    if (isMaster)
    {
        if (HAL_GPIO_ReadPin(DEBUG_BTN1_GPIO_Port, DEBUG_BTN1_Pin) != btnIdle)
        {
            HAL_Delay(30);
            if (HAL_GPIO_ReadPin(DEBUG_BTN1_GPIO_Port, DEBUG_BTN1_Pin) != btnIdle)
            {
                masterRunTest(SLAVE_BOARD_ID);
                while (HAL_GPIO_ReadPin(DEBUG_BTN1_GPIO_Port, DEBUG_BTN1_Pin) != btnIdle)
                    can.process();
            }
        }
    }
    else
    {
        if (g_rx.done)
        {
            g_rx.done = false;
            slavePrintWaveformReport();
        }
        else if (g_displayReportPending)
        {
            g_displayReportPending = false;
            printf("\r\n=== SLAVE: refresh, all segments %u (%s) - %s ===\r\n",
                   g_lastDisplayColor, colorName(g_lastDisplayColor), g_lastDisplayOk ? "OK" : "IST power on/off timeout");
            printDisplayTiming(g_lastDisplayTiming);
        }
        else if (g_rx.active && (HAL_GetTick() - g_rx.lastActivityTick) > WAVEFORM_RX_TIMEOUT_MS)
        {
            g_rx.active = false;
            HAL_GPIO_WritePin(DEBUG_LED2_GPIO_Port, DEBUG_LED2_Pin, GPIO_PIN_RESET);
            printf("\r\nSLAVE: transfer incomplete, got %lu chunks / %lu bytes, last chunk never arrived.\r\n",
                   g_rx.chunks, g_rx.bytes);
            printf("Reset this board before the next transfer (IST library chunk state is not cleared).\r\n");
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

// Declare FDCAN
void HAL_FDCAN_RxFifo0Callback(FDCAN_HandleTypeDef* hfdcan, uint32_t RxFifo0ITs)
{
    (void)hfdcan;

    // Intentionally empty. can.process() polls the hardware RX FIFO itself. Draining it here
    // would push into CANProtocol's std::deque (malloc) from an ISR while the main loop pops from
    // it (free) - a heap race that becomes likely at the higher frame rate of the acked transfer.
    (void)RxFifo0ITs;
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
