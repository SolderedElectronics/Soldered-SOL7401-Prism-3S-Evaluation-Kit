/**
 **************************************************
 * @file        IST7400Library.h
 * @brief       Header file of IST7400 C/C++ library wrapper for IST7400 library.
 *
 * @authors     Borna Biro for Soldered Engineering
 * @date        2025-08-27
 ***************************************************/

// Add a header guard.
#ifndef __IST7400LIBRARY_H__
#define __IST7400LIBRARY_H__

// Include standard C libraries.
#include <stdint.h>
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
#include <math.h>
#include <stdlib.h>

// STM32 HAL Libraries.
#include "stm32h5xx_hal.h"

// Include additional files of the libraries used in this library.
#include "IST7400LibraryDataTypes.h"
#include "librarySource/IST7400.h"

// Declaration for the waveform location.
extern unsigned const char S2200LUT[];

// Instrumentation counters (defined in IST7400LibraryWrapper.h). Reset them before a refresh and
// read them after: bytes sent to the IST chips (command + data), cycles spent bit-banging them
// (DWT cycle counter must be enabled by the application), and frames output by IST7400_Display().
extern volatile uint32_t g_istSpiBytes;
extern volatile uint64_t g_istSpiCycles;
extern volatile uint32_t g_istFrames;
// Frames whose lookup + SPI took longer than IST7400_FRAME_PERIOD_US (frame time was stretched).
extern volatile uint32_t g_istFrameOverruns;

// Timer passed to init() must tick at this frequency. Used for the microsecond delays.
#define IST7400_TIMER_FREQ_HZ   10000000UL

// Delay lengths the panel is tuned for (v1.0.0 ran TIM15 at 16.67MHz with 7 / 700 ticks).
// Changing them changes the waveform frame time and the displayed colors.
#define IST7400_DELAY_1US_NS    420UL
#define IST7400_DELAY_100US_NS  42000UL
#define IST7400_TICKS_1US       (IST7400_TIMER_FREQ_HZ / 1000UL * IST7400_DELAY_1US_NS / 1000000UL)
#define IST7400_TICKS_100US     (IST7400_TIMER_FREQ_HZ / 1000UL * IST7400_DELAY_100US_NS / 1000000UL)

// Display frame period, latch to latch (us). The panel colors are tuned for this total frame time:
// it was 6.78 ms SPI + 1.34 ms LUT lookup + 7.52 ms fixed delay = 15.637 ms, measured on a -O0 build
// on 2026-11-26 (SOL7401_CANWaveformExample, 2230 frames in 34870.871 ms). The frame delay now waits
// only for the rest of this period, so code speed (optimization level, instrumentation, faster SPI)
// no longer changes the frame time and the colors. Change only after validating colors on a panel.
#define IST7400_FRAME_PERIOD_US         15637UL

// Delay used for the first frame of a refresh, before a per-frame work time is known. Same as the
// old fixed frame delay (179 x DELAY_100US = 7.518 ms).
#define IST7400_FIRST_FRAME_DELAY_US    (179UL * IST7400_DELAY_100US_NS / 1000UL)

// Make a class for the IST7400 library. It will wrap real IST7400 library.
class IST7400
{
  public:
    // Class constructor.
    IST7400();

    // Library init - this must be called AFTER the HW setup!
    bool init(uint8_t _numberOfCascadedICs, TIM_HandleTypeDef *_timer);

    // Create pin mapping for the outputs (connectors, segments, IST7400 TCON outputs). Must be called before library init!
    bool configPinMaping(ConnectorTypeDef *_connectorMappings, int8_t _numberOfConnectors);

    // Push pixels to the panels - do a panel refresh!
    bool display(bool _keepPower);

    // Draws a single segment a specific color
    bool drawPixel(uint8_t _x, uint8_t _y, uint8_t _color, uint16_t _segmentPipelineDelay=0);

    // Set desired segment color and delay using defined segment and connector mapping.
    bool setSegmentColor(uint8_t _connectorNumber, uint8_t _segmentNumber, uint8_t _segmentColor, uint16_t _segmentPipelineDelay);

    // Turn of the IST7400 TCON.
    bool powerOff();

    // Turn on the IST7400 TCON.
    bool powerOn();

    // Set temperature segment for the waveform.
    bool setTemperatureSegment(uint8_t _segment);

    // Set waveform to be used in the refresh process.
    bool setWaveform(uint8_t *_source, uint32_t _size, uint8_t *_destinaiton = (uint8_t*)S2200LUT, uint32_t _flashPageSize = FLASH_SECTOR_SIZE);

    // Get the temperature from the specific TCON.
    void getTemperature(uint8_t _chipId);

    // Loading waveform chunk-by-chunk.
    bool setWaveformChunked(const uint8_t *_chunk, uint32_t _chunkSize, bool _lastChunk, uint8_t *_destinaiton, uint32_t _flashPageSize);

    // Drop a partially received chunked waveform (frees the RAM buffer, resets the offsets) so the
    // next setWaveformChunked() starts at the beginning of the waveform slot again.
    void resetWaveformChunked()
    {
        if (_waveformChunkData != nullptr)
        {
            free(_waveformChunkData);
            _waveformChunkData = nullptr;
        }
        _waveformChunkIndex = 0;
        _waveformChunkFlashMemoryOffset = 0;
    }

    bool setWaveformChunkedDefault(const uint8_t *_chunk, uint32_t _chunkSize, bool _lastChunk)
    {
        return setWaveformChunked(_chunk, _chunkSize, _lastChunk, (uint8_t*)S2200LUT, FLASH_SECTOR_SIZE);
    }

    // Get the instance of the object of this class.
    static IST7400 *getInstance()
    {
        return _myInstance;
    }

    // Setters for the HW setup.
    void configSCLPin(GPIO_TypeDef *_sclPort, uint32_t _sclPin);
    void configSDAPin(GPIO_TypeDef *_sdaPort, uint32_t _sdaPin);
    void configLEPin(GPIO_TypeDef *_lePort, uint32_t _lePin);
    void configCOMPin(GPIO_TypeDef *_comPort, uint32_t _comPin);
    void configA0Pin(GPIO_TypeDef *_a0Port, uint32_t _a0Pin);
    void configPWRPin(GPIO_TypeDef *_pwrPort, uint32_t _pwrPin, bool _invertLogic);
    void configRstPin(GPIO_TypeDef *_rstPort, uint32_t _rstPin);
    void configCSPin(uint8_t _deviceNumber, GPIO_TypeDef *_csPort, uint32_t _csPin);
    void configBusyNPin(GPIO_TypeDef *_busyNPort, uint32_t _busyNPin);
    void configHwSPI(SPI_HandleTypeDef *_hwSpi);

    // Configure friend function - function used in pre-compiled library.
    friend void DELAY_SPI_SIGNAL(void);
    friend void Delay_ms(unsigned int time);
    friend void DELAY_100US(void);
    friend void DELAY_1US(void);
    friend void IST7400_delay_one_frame_time_in_Display(void);
    friend void IST7400_delay_one_frame_time_in_CleanWF(void);
    friend void IST7400_Set_SDA_Pin_Output(void);    // Not directly used by the pre-compiled library.
    friend void IST7400_Set_SDA_Pin_Input(void);     // Not directly used by the pre-compiled library.
    friend void IST7400_RSTN_H(void);
    friend void IST7400_RSTN_L(void);
    friend void IST7400_CSB_H(unsigned char u8ChipNo);
    friend void IST7400_CSB_L(unsigned char u8ChipNo);
    friend void IST7400_SDA_H(void);     // Not directly used by the pre-compiled library.
    friend void IST7400_SDA_L(void);     // Not directly used by the pre-compiled library.
    friend void IST7400_SCL_H(void);     // Not directly used by the pre-compiled library.
    friend void IST7400_SCL_L(void);     // Not directly used by the pre-compiled library.
    friend void IST7400_LE_H(void);
    friend void IST7400_LE_L(void);
    friend void IST7400_DC_H(void);
    friend void IST7400_DC_L(void);
    friend void IST7400_COM_H(void);
    friend void IST7400_COM_L(void);
    friend unsigned char IST7400_READ_BUSYN(void);
    friend unsigned char IST7400_READ_SDA(void); // Not directly used by the pre-compiled library.
    friend void SPI_COMMAND(unsigned char u8ChipNo, unsigned char dat);
    friend void SPI_DATA(unsigned char u8ChipNo, unsigned char dat);
    friend void IST7400_Init_Library_Wrapper();

  private:
    // Method for setting GPIOs.
    bool configMcuGpioAsInput(GPIO_TypeDef *_gpioPort, uint32_t _gpioPin);
    bool configMcuGpioAsOutput(GPIO_TypeDef *_gpioPort, uint32_t _gpioPin);

    // Method for burning the waveform into the FLASH memory in chunks.
    bool burnIntoFlash(uint8_t *_source, uint32_t _size, uint8_t *_destinaiton, uint16_t _startSector, uint8_t _numberOfSectors);

    // Method for waiting at busyN signal with timeout.
    bool waitForBusyWithTimeout(uint32_t _timeout);

    // Library internal pin configs.
    GPIO_TypeDef *_sclPortInternal = nullptr;
    uint32_t _sclPinInternal = 0;
    GPIO_TypeDef *_sdaPortInternal = nullptr;
    uint32_t _sdaPinInternal = 0;
    GPIO_TypeDef *_lePortInternal = nullptr;
    uint32_t _lePinInternal = 0;
    GPIO_TypeDef *_comPortInternal = nullptr;
    uint32_t _comPinInternal = 0;
    GPIO_TypeDef *_a0PortInternal = nullptr;
    uint32_t _a0PinInternal = 0;
    GPIO_TypeDef *_pwrPortInternal = nullptr;
    uint32_t _pwrPinInternal = 0;
    bool _pwrPinInvert = 0;
    GPIO_TypeDef *_rstPortInternal = nullptr;
    uint32_t _rstPinInternal = 0;
    // IST7400 library only supports up to 8 controllers.
    GPIO_TypeDef *_csPortInternal[8] = {nullptr};
    uint32_t _csPinInternal[8] = {0};
    GPIO_TypeDef *_busyNPortInternal = nullptr;
    uint32_t _busyNPinInternal = 0;

    // Save total number of timing ICs used in the code.
    uint8_t _totalNumberOfTcons = 0;

    // Save the total number of the connectors used in the pin mapping.
    uint8_t _totalNumberOfConnectors = 0;

    // Power status of the TCON.
    bool _powerEnabled = false;

    // Pointer for the custom connector mapping.
    ConnectorTypeDef *_connectorMappingsPtr = nullptr;

    // Static member that stores address of this specific class object.
    static IST7400* _myInstance;

    // Storage for the chunked waveform load.
    uint8_t *_waveformChunkData = nullptr;
    uint16_t _waveformChunkIndex = 0;
    uint16_t _waveformChunkFlashMemoryOffset = 0;

    // HW SPI for IST7400 Communication - must be used a half-duplex!
    SPI_HandleTypeDef *_hwSpiPtr = nullptr;

    // Timer needed for microsecond delay.
    TIM_HandleTypeDef *_timerPtr = nullptr;

    // Flag for HW SPI usage. If false, fallback to bit-banging. If set to true, use SPI peripheral.
    bool _useHwSpi = false;


    /* A lookup table which is used by the drawPixel function,
     * it arranges the segments defined in the pinMapping.h file
     * so that the upper left corner of the panel coincides with
     * coordinate (0,0). Makes it simpler to draw on a specific screen segment
     */
     uint8_t segmentLookup[8][8]={
    		{20,21,22,30,31,39,40,41},
			{17,18,19,29,32,42,43,44},
			{14,15,16,28,33,45,46,47},
			{11,12,13,27,34,50,51,52},
			{8,9,10,26,35,53,54,55},
			{5,6,7,25,36,56,57,58},
			{4,0,3,24,37,60,63,59},
			{0,1,2,23,38,61,62,63},

    };

};

#endif
