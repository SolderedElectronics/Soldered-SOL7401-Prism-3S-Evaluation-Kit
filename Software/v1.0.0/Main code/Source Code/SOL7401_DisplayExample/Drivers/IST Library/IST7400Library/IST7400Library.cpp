/**
 **************************************************
 * @file        IST7400Library.cpp
 * @brief       Source file of IST7400 C/C++ library wrapper for IST7400 library.
 *
 * @authors     Borna Biro for Soldered Engineering
 * @date        2025-08-27
 ***************************************************/

// Add library main header file.
#include "IST7400Library.h"

// Include the library wrapper.
#include "IST7400LibraryWrapper.h"

// Include the library defines and data types.
#include "IST7400LibraryDataTypes.h"

// Include source IST7400 library.
#include "librarySource/EVK8inchWF25C.H"

// Include standard C libraries.
#include <stdio.h>

// Statically allocated member in class is defined here.
IST7400* IST7400::_myInstance;

// Storage for the waveform. It's just for storage, doesn't need to be initialized (but compiler complains, so we set everything to zero or to the default waveform in this case).
// Waveform will be programmed in the run-time.
__attribute__((section(".userFlash"))) __S2200_EXTERN__ unsigned const char S2200LUT[30 * 1024] =
{
    // Soldered waveform:
    // Color Index - Color
    // 0 - White
    // 1 - Pink
    // 2 - Red
    // 3 - Orange
    // 4 - Yellow
    // 5 - Green
    // 6 - Turquoise
    // 7 - Blue
    // 8 - Purple
    // 9 - Black
    0xA5, 0x25, 0x07, 0x31, 0x13, 0x26, 0x40, 0x03, 0x01, 0x01, 0xE5, 0xAA, 0xCE, 0x2C, 0x0E, 0x0F, 0x00, 0x12, 0x32, 0x14, 0x19, 0x0C, 0x21, 0x29, 0x0C, 0x09, 0x1A, 0xB6, 0x08, 0x8E, 0x7E, 0xEB, 0x5A, 0x0A, 0x53, 0x4D, 0x50, 0x30, 0x30, 0x30, 0x20, 0x76, 0x30, 0x30, 0x30, 0x00, 0x00, 0x00, 0x00, 0x00, 0x08, 0x8F, 0x7E, 0x89, 0x5B, 0x81, 0xEA, 0x28, 0x8F, 0x78, 0x23, 0x5C, 0xB6, 0xEB, 0xBD, 0xBC, 0x78, 0xE9, 0x5A, 0x7C, 0xEA, 0x58, 0x81, 0x78, 0xE1, 0x5A, 0x7B, 0xEA, 0x50, 0x8B, 0x78, 0xFF, 0x5A, 0x7B, 0xEA, 0x4E, 0x82, 0x78, 0xE9, 0x5A, 0x7B, 0xE8, 0x50, 0x8C, 0x7C, 0xE9, 0x5A, 0x7B, 0xEB, 0x5A, 0x8C, 0x7C, 0xE9, 0x5A, 0x7B, 0xEB, 0x5A, 0x06, 0x8F, 0x7E, 0xEB, 0x5B, 0x81, 0xEA, 0x8E, 0x8F, 0x78, 0x0D, 0x5C, 0x98, 0xEB, 0x85, 0xBC, 0x78, 0xE9, 0x5A, 0x7C, 0xEA, 0x58, 0x81, 0x78, 0xE1, 0x5A, 0x7B, 0xEA, 0x50, 0x8B, 0x78, 0xFF, 0x5A, 0x7B, 0xEA, 0x4E, 0x84, 0x78, 0xEF, 0x59, 0x76, 0xEB, 0x5C, 0x07, 0x8F, 0x7E, 0x2E, 0x5B, 0x81, 0xEA, 0x55, 0x8F, 0x78, 0x23, 0x5A, 0x7E, 0xEB, 0x5A, 0xBC, 0x78, 0xE9, 0x5A, 0x7C, 0xEA, 0x58, 0x81, 0x78, 0xE1, 0x5A, 0x7B, 0xEA, 0x50, 0x8B, 0x78, 0xFF, 0x5A, 0x7B, 0xEA, 0x4E, 0x81, 0x7A, 0xFF, 0x58, 0x7C, 0xEB, 0x4E, 0x8D, 0x7A, 0xEA, 0x5A, 0x74, 0xEB, 0x5A, 0x06, 0x8F, 0x7E, 0x1A, 0x5B, 0x9C, 0xEB, 0x5A, 0x8F, 0x78, 0x23, 0x5A, 0xFB, 0xEB, 0x5A, 0xC8, 0x78, 0xE9, 0x5A, 0x7C, 0xEA, 0x58, 0x9A, 0x78, 0xE1, 0x5A, 0x7B, 0xEA, 0x50, 0x88, 0x78, 0xFF, 0x5A, 0x7B, 0xEA, 0x4E, 0x8B, 0x7B, 0xF2, 0x58, 0x76, 0xEB, 0x55, 0x07, 0x8F, 0x7E, 0x08, 0x5B, 0x8E, 0xEB, 0x5A, 0x8F, 0x78, 0x23, 0x5C, 0x14, 0xEB, 0x2A, 0xC8, 0x78, 0xE9, 0x5A, 0x7C, 0xEA, 0x58, 0x9A, 0x78, 0xE1, 0x5A, 0x7C, 0xEA, 0x50, 0x88, 0x78, 0xFF, 0x5A, 0x7B, 0xEA, 0x4E, 0x8B, 0x7B, 0xEE, 0x5B, 0x71, 0xEB, 0x4E, 0x8D, 0x7E, 0xEF, 0x58, 0x7F, 0xEB, 0x5A, 0x06, 0x8F, 0x7E, 0x14, 0x5A, 0xB6, 0xEA, 0x56, 0x8F, 0x78, 0x23, 0x5A, 0xE7, 0xEB, 0x5A, 0xB2, 0x78, 0xE9, 0x5A, 0x7C, 0xEA, 0x58, 0x9A, 0x78, 0xE1, 0x5A, 0x7B, 0xEA, 0x50, 0x88, 0x78, 0xFF, 0x5A, 0x7B, 0xEA, 0x4E, 0x9A, 0x7F, 0xE1, 0x5E, 0x7C, 0xEB, 0x58, 0x06, 0x8F, 0x7E, 0x14, 0x5A, 0xDB, 0xEA, 0x75, 0x8F, 0x78, 0x23, 0x5A, 0x50, 0xEB, 0x5A, 0xC8, 0x78, 0xE9, 0x5A, 0x7C, 0xEA, 0x58, 0x9A, 0x78, 0xE1, 0x5A, 0x7B, 0xEA, 0x50, 0x8B, 0x78, 0xFF, 0x5A, 0x7B, 0xEA, 0x4E, 0x82, 0x7C, 0xFF, 0x5A, 0x7B, 0xEE, 0x5C, 0x07, 0x8F, 0x7E, 0x14, 0x5A, 0x58, 0xEA, 0xF4, 0x8F, 0x78, 0x23, 0x5A, 0xF0, 0xEB, 0x5A, 0xC8, 0x78, 0xE9, 0x5A, 0x7C, 0xEA, 0x58, 0x9A, 0x78, 0xE1, 0x5A, 0x7B, 0xEA, 0x50, 0x88, 0x78, 0xFF, 0x5A, 0x7B, 0xEA, 0x4E, 0x8B, 0x7C, 0xE5, 0x5C, 0x7B, 0xEB, 0x4E, 0x8D, 0x7B, 0xE9, 0x5A, 0x74, 0xEB, 0x5A, 0x07, 0x8F, 0x7E, 0x14, 0x5A, 0x6A, 0xEA, 0x9A, 0x8F, 0x78, 0x23, 0x5A, 0x7E, 0xEB, 0x5A, 0xBC, 0x78, 0xE9, 0x5A, 0x7C, 0xEA, 0x58, 0x9C, 0x78, 0xE1, 0x5A, 0x7B, 0xEA, 0x50, 0x8B, 0x78, 0xFF, 0x5A, 0x7B, 0xEA, 0x4E, 0x84, 0x7D, 0xF9, 0x5C, 0x76, 0xEB, 0x4A, 0x8A, 0x7D, 0xF9, 0x5F, 0x76, 0xEB, 0x4A, 0x06, 0x8F, 0x7E, 0xF0, 0x5B, 0x81, 0xEA, 0xE3, 0x8F, 0x78, 0x23, 0x5C, 0x1A, 0xEB, 0xE2, 0xC8, 0x78, 0xE9, 0x5A, 0x7C, 0xEA, 0x58, 0x9A, 0x78, 0xE1, 0x5A, 0x7C, 0xEA, 0x50, 0x8B, 0x78, 0xE1, 0x5A, 0x7B, 0xEA, 0x50, 0x80, 0x7F, 0xE9, 0x5A, 0x79, 0xED, 0x56
};





// Class constructor.
IST7400::IST7400()
{
    // Save the address of this specific object so that friend functions can access individual members.
    _myInstance = this;
}

/**
 * @brief   Initialization of the IST7400 libray.
 * 
 * @param   uint8_t _numberOfCascadedICs
 *          How many IST7400 TCOM IC are cascaded in current setup.
 *          The maximum is 8.
 * @param   TIM_HandleTypeDef *_timer
 *          Pointer to the timer handle for precise timing. Timer needs to
 *          be initialized and running at IST7400_TIMER_FREQ_HZ (10MHz).
 * @return  bool
 *          true - Initialization of the library was successful.
 *          false - Initialization has failed. Check the input parameters (timer must not
 *          be null, number of the cascaded ICs must be greater then 0 and less then 9 etc). 
 * 
 * @note    Before calling the init, config all the GPIO pins!
 */
bool IST7400::init(uint8_t _numberOfCascadedICs, TIM_HandleTypeDef *_timer)
{
    // Check for the input.
    if ((_numberOfCascadedICs == 0) || _timer == nullptr) return false;

    // Copy the number of cascaded ICs.
    _totalNumberOfTcons = _numberOfCascadedICs;

    // Copy the timer instance locally.
    _timerPtr = _timer;

    // Check that the timer ticks at IST7400_TIMER_FREQ_HZ, otherwise all delays are wrong.
    // Assumes the timer is on APB2 (TIM1/8/15/16/17).
    uint32_t _timerClock = HAL_RCC_GetPCLK2Freq();
    if ((RCC->CFGR2 & RCC_CFGR2_PPRE2_2) != 0U)
    {
        // APB2 prescaler > 1: timer clock is 2x PCLK2 (4x with TIMPRE), but max HCLK.
        _timerClock *= ((RCC->CFGR1 & RCC_CFGR1_TIMPRE) != 0U) ? 4U : 2U;
        if (_timerClock > HAL_RCC_GetHCLKFreq()) _timerClock = HAL_RCC_GetHCLKFreq();
    }
    if ((_timerClock / (_timer->Instance->PSC + 1U)) != IST7400_TIMER_FREQ_HZ) return false;

    // Enable the clocks of the GPIO ports.
    __HAL_RCC_GPIOA_CLK_ENABLE();
    __HAL_RCC_GPIOB_CLK_ENABLE();
    __HAL_RCC_GPIOC_CLK_ENABLE();
    __HAL_RCC_GPIOD_CLK_ENABLE();
    __HAL_RCC_GPIOF_CLK_ENABLE();

    // Check for the missing pins configurations. PWR pin is exception - it's not mandatory for this library.
    if (this->_sclPortInternal == nullptr) return false;
    if(this->_sclPortInternal == nullptr) return false;
    if(this->_sdaPortInternal == nullptr) return false;
    if(this->_lePortInternal == nullptr) return false;
    if(this->_comPortInternal == nullptr) return false;
    if(this->_a0PortInternal == nullptr) return false;
    if(this->_rstPortInternal == nullptr) return false;
    if(this->_busyNPortInternal == nullptr) return false;

    // Go though all chip select pin. At least, one CS pin must be used.
    bool _istCSAvailable = false;
    for (int i = 0; i < 8; i++)
    {
        if (this->_csPortInternal[i] != NULL) _istCSAvailable = true;
    }
    // No CS pin detected? Stop init and return false for init!
    if (!_istCSAvailable) return false;

    // Config the GPIOs.
    this->configMcuGpioAsOutput(this->_sclPortInternal, this->_sclPinInternal);
    this->configMcuGpioAsOutput(this->_sdaPortInternal, this->_sdaPinInternal);
    this->configMcuGpioAsOutput(this->_lePortInternal, this->_lePinInternal);
    this->configMcuGpioAsOutput(this->_comPortInternal, this->_comPinInternal);
    this->configMcuGpioAsOutput(this->_a0PortInternal, this->_a0PinInternal);
    this->configMcuGpioAsOutput(this->_pwrPortInternal, this->_pwrPinInternal);
    this->configMcuGpioAsOutput(this->_rstPortInternal, this->_rstPinInternal);
    this->configMcuGpioAsOutput(this->_csPortInternal[0], this->_csPinInternal[0]);
    this->configMcuGpioAsOutput(this->_csPortInternal[1], this->_csPinInternal[1]);
    this->configMcuGpioAsOutput(this->_csPortInternal[2], this->_csPinInternal[2]);
    this->configMcuGpioAsOutput(this->_csPortInternal[3], this->_csPinInternal[3]);
    this->configMcuGpioAsOutput(this->_csPortInternal[4], this->_csPinInternal[4]);
    this->configMcuGpioAsOutput(this->_csPortInternal[5], this->_csPinInternal[5]);
    this->configMcuGpioAsOutput(this->_csPortInternal[6], this->_csPinInternal[6]);
    this->configMcuGpioAsOutput(this->_csPortInternal[7], this->_csPinInternal[7]);
    this->configMcuGpioAsInput(this->_busyNPortInternal, this->_busyNPinInternal);

    // Initialize the library for IST7400.
    IST7400_Init_Library_Wrapper();

    // Load the waveform.
    if(IST7400_Set_Temperature_WF_Zone(0) == 0)
        return false;

    // Everything went ok? Return true for success!
    return true;
}

/**
 * @brief   Set the mapping of the output of each of the IST7400 ICs and its outputs.
 * 
 * @param   ConnectorTypeDef *_connectorMappings
 *          Pointer that defines connection internal connectors of the one output connector.
 *          Multiple IST7400 controls multiple output connectors. And there are multiple outputs
 *          (segments) per one output connector. To form one segment, multiple IST7400 outputs
 *          are connected together due current constraints. Maximal number of paralleled
 *          outputs are 4 and maximal number of the segments per one output connector is 6.
 *          These parameters can be changed in IST7400LibraryDataTypes.h file.
 * @param   int8_t _numberOfConnectors
 *          Total number of connectors per board.
 * @return  bool
 *          true - Memory allocation for pin mapping was successful and IST7400 pins and output
 *          connectors are mapped.
 *          false - Memory allocation has failed. 
 */
bool IST7400::configPinMaping(ConnectorTypeDef *_connectorMappings, int8_t _numberOfConnectors)
{
    // Try to allocate the memory for copying the pin mapping.
    // Check if the memory is already allocated.
    if (_connectorMappingsPtr)
    {
        // Release the memory!
        free(_connectorMappingsPtr);

        // Set the null-pointer!
        _connectorMappingsPtr = nullptr;
    }

    // Check the number of connectors.
    if (_numberOfConnectors == 0) return false;

    // If is ok, then save it!
    this->_totalNumberOfConnectors = _numberOfConnectors;

    // Allocate the memory for new mapping.
    _connectorMappingsPtr = (ConnectorTypeDef*)malloc(sizeof(ConnectorTypeDef) * this->_totalNumberOfConnectors);

    // Check if the allocation was successful.
    if (_connectorMappingsPtr == nullptr)
    {
        // Failed to allocate the memory, failing.
        return false;
    }

    // If allocation was successful, copy the new mapping.
    memcpy(_connectorMappingsPtr, _connectorMappings, sizeof(ConnectorTypeDef) * this->_totalNumberOfConnectors);

    // Everything went ok? Return true for success!
    return true;
}

/**
 * @brief   Method forces update to the screen.
 * 
 * @param   bool _keepPower
 *          true - Keep the power to the ICs after refresh.
 *          false - Turn off the supply of the TCON after refresh.
 * @return  bool
 *          true - Refresh was successful.
 *          false - Refresh failed due supply power on/power off 
 *          failure.
 * @note    This is a blocking function.
 */
bool IST7400::display(bool _keepPower)
{
    // Check the power status.
    if (!_powerEnabled) powerOn();

    // Wait a little bit.
    HAL_Delay(200ULL);

    // Issue a display command.
    IST7400_Display(0, _totalNumberOfTcons - 1);

    if (!_keepPower) powerOff();

    // Everything went ok? Return true for success!
    return true;
}

/**
 * @brief   Draw a single pixel by mapping X/Y coordinates to the corresponding
 *          hardware segment and setting its color and pipeline delay.
 *
 *          This function uses an internal segment lookup table to translate
 *          pixel coordinates into a segment index, then forwards the request
 *          to setSegmentColor() on connector 0.
 *
 * @param   uint8_t _x
 *          X coordinate of the pixel.
 * @param   uint8_t _y
 *          Y coordinate of the pixel.
 * @param   uint8_t _color
 *          Color of the pixel. It depends on the selected waveform.
 * @param   uint16_t _segmentPipelineDelay
 *          Pipeline delay applied to the segment associated with this pixel.
 *          It goes from 0 to 65535. Each step is 20ms.
 * @return  bool
 *          true  - Pixel parameters set successfully.
 *          false - Segment mapping is missing or invalid.
 */
bool IST7400::drawPixel(uint8_t _x, uint8_t _y, uint8_t _color, uint16_t _segmentPipelineDelay)
{
    return setSegmentColor(0, segmentLookup[_y][_x], _color, _segmentPipelineDelay);
}

/**
 * @brief   Set the color and pipeline delay depending on the pin mapping config on one output pin
 *          (segment) on the choosen connector.
 * 
 * @param   int8_t _connectorNumber
 *          Select the connector number. It goes from 0 to defined number of connectors.
 * @param   int8_t _segmentNumber
 *          Select the segment within the selected connector. It goes from 0 to IST7400_LIBRARY_MAX_SEGMENTS_PER_OUTPUT
 * @param   uint8_t _segmentColor
 *          Select the color of the segment. It depends on selected waveform.
 * @param   uint16_t _segmentPipelineDelay
 *          Select the pipeline delay for this specific segment. It goes from 0 to
 *          65535. Each step is 20ms.
 * @return  bool
 *          true - Segment parameters set successfully.
 *          false -  Connector mapping is missing.
 */
bool IST7400::setSegmentColor(uint8_t _connectorNumber, uint8_t _segmentNumber, uint8_t _segmentColor, uint16_t _segmentPipelineDelay)
{
    // First check if the mapping exists.
    if (_connectorMappingsPtr == nullptr) return false;

    // Check the segment number.
    if (_segmentNumber >= IST7400_LIBRARY_MAX_SEGMENTS_PER_OUTPUT) return false;

    // Check the connector number.
    if (_connectorNumber >= this->_totalNumberOfConnectors) return false;

    // Assign the correct color to pre-defined outputs.
    for (int i = 0; i < _connectorMappingsPtr[_connectorNumber].segments[_segmentNumber].pinsPerSegment; i++)
    {
        IST7400_Assign_Segment_Color_Pipeline(_connectorMappingsPtr[_connectorNumber].segments[_segmentNumber].chipId[i], _connectorMappingsPtr[_connectorNumber].segments[_segmentNumber].pinList[i], _segmentColor, _segmentPipelineDelay);
    }

    // Everything went ok? Return true for success!
    return true;
}

/**
 * @brief   Power off all the IST7400 ISc.
 * 
 * @return  bool
 *          true - Power off was successful.
 *          false - Power off failed due timeout.
 */
bool IST7400::powerOff()
{
    // Update the variable for power status.
    _powerEnabled = false;

    // Disable boost converters of all TCONs.
    for (int i = 0; i < _totalNumberOfTcons; i++)
        IST7400_Boost_Off(i);

    // Wait for power off sequence to finish.
    if (!waitForBusyWithTimeout(2000ULL)) return false;

    // Turn off the common electrode.
    HAL_GPIO_WritePin(_comPortInternal, _comPinInternal, GPIO_PIN_RESET);

    if (_pwrPortInternal != nullptr)
    {
        // Check the power pin state inversion.
        GPIO_PinState _powerPinEn = _pwrPinInvert ? GPIO_PIN_SET : GPIO_PIN_RESET;

        // Enable power to the ICs.
        HAL_GPIO_WritePin(_pwrPortInternal, _pwrPinInternal, _powerPinEn);
    }


    // Power down the IST chips to achieve low power mode
    HAL_GPIO_WritePin(_sclPortInternal, _sclPinInternal, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(_sdaPortInternal, _sdaPinInternal, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(_lePortInternal, _lePinInternal, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(_comPortInternal, _comPinInternal, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(_a0PortInternal, _a0PinInternal, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(_rstPortInternal, _rstPinInternal, GPIO_PIN_RESET);
    HAL_GPIO_WritePin(_csPortInternal[0], _csPinInternal[0], GPIO_PIN_RESET);
    HAL_GPIO_WritePin(_csPortInternal[1], _csPinInternal[1], GPIO_PIN_RESET);
    HAL_GPIO_WritePin(_csPortInternal[2], _csPinInternal[2], GPIO_PIN_RESET);
    HAL_GPIO_WritePin(_csPortInternal[3], _csPinInternal[3], GPIO_PIN_RESET);

    // Everything went ok? Return true for success!
    return true;
}

/**
 * @brief   Power on all the IST7400 ISc.
 * 
 * @return  bool
 *          true - Power on was successful.
 *          false - Power on failed due timeout.
 */
bool IST7400::powerOn()
{
    // Update the variable for power status.
    _powerEnabled = true;

    if (_pwrPortInternal != nullptr)
    {
        // Check the power pin state inversion.
        GPIO_PinState _powerPinEn = _pwrPinInvert ? GPIO_PIN_RESET : GPIO_PIN_SET;

        // Enable power to the ICs.
        HAL_GPIO_WritePin(_pwrPortInternal, _pwrPinInternal, _powerPinEn);
    }

    // Reset IST7400 IC.
    for (int i = 0; i < _totalNumberOfTcons; i++)
        IST7400_Reset(i);

    // Wait until all ICs finish reset.
    if (!waitForBusyWithTimeout(2000ULL)) return false;

    // Select WF block.
    if (IST7400_Set_Temperature_WF_Zone(0) == 0)
        return false;

    // Initialize all TCONs.
    for (int i = 0; i < _totalNumberOfTcons; i++)
        IST7400_Initial(i);

    // Wait a little bit after init.
    HAL_Delay(1);

    // Turn all boost circuits on all ICs.
    for (int i = 0; i < _totalNumberOfTcons; i++)
        IST7400_Boost_On(i);

    // Wait a little bit after boost circuit enable.
    HAL_Delay(1);

    // Wait until all power on sequence finish.
    if (!waitForBusyWithTimeout(2000ULL)) return false;

    // Enable common electrode.
    HAL_GPIO_WritePin(_comPortInternal, _comPinInternal, GPIO_PIN_SET);

    // Everything went ok? Return true for success!
    return true;
}

/**
 * @brief   Select the number of temperature segments used from the waveform.
 *          More temperature segments mean more memory will be used for the LUT.
 * 
 * @param   uint8_t _segment
 *          Number of temperature segments used from the waveform. 0 means
 *          one temperature segment. This also needs to be called whenever the
 *          waveform is changed (but not if setWaveform or setWaveformChunked is used
 *          since is called already from this methods).
 * @return  bool
 *          true - LUT generated from the waveform.
 *          false - Not enough memory, LUT generation failed, waveform not applied.
 */
bool IST7400::setTemperatureSegment(uint8_t _segment)
{
    return IST7400_Set_Temperature_WF_Zone(_segment);
}

/**
 * @brief   Method loads the new waveform in the memory and sets the waveform.
 * 
 * @param   uint8_t *_source
 *          Pointer to the waveform source (array).
 * @param   uint32_t _size
 *          Size of the waveform in bytes.
 * @param   uint8_t *_destinaiton
 *          Pointer to the destination address stored in FLASH memory. This should not be changed, since the
 *          precompiled library is using S2200LUT array for that. This is also set as overriden parameter of
 *          this method.
 * @param   uint32_t_flashPageSize
 *          Size of the one page in FLASH memory. For STM32C092 is 2kB. Can be found in the datasheet.
 *          This also should be overriden parameter and it can be changed in .h file of this library if
 *          is needed.
 * @return  bool
 *          true - New waveform is loadad in the flash memory (and the old waveform is overwritten)
 *          and it's loaded.  
 * @return  false - Failed to save new waveform or to load it.
 */
bool IST7400::setWaveform(uint8_t *_source, uint32_t _size, uint8_t *_destinaiton, uint32_t _flashPageSize)
{
    // Check the arguments.
    if ((_source == nullptr) || (_destinaiton == nullptr) || (_size == 0) || (_flashPageSize == 0)) return 0;

    // Since USER flash memory is used, memory must be erased first.
    // Memory is erased in pages, so first number of pages that needed to be erased must be calculated.
    uint16_t _numberOfSectors = (int)(ceil((double)(_size) / _flashPageSize));

    // Now calculate the first page of the erase.
    uint16_t _startSector = (uint32_t)(_destinaiton - FLASH_BASE) / _flashPageSize;

    // First unlock the FLASH memory and prepare is for programming.
    if (HAL_FLASH_Unlock() != HAL_OK)
        return false;

    __HAL_FLASH_CLEAR_FLAG(FLASH_FLAG_ALL_ERRORS);

    // Go though all needed pages and erase them!
    FLASH_EraseInitTypeDef userFlash = {0};
    userFlash.TypeErase = FLASH_TYPEERASE_SECTORS;
    userFlash.Banks = FLASH_BANK_1;
    userFlash.Sector = _startSector;
    userFlash.NbSectors = _numberOfSectors;
    uint32_t pageEraseError = 0;
    if (HAL_FLASHEx_Erase(&userFlash, &pageEraseError) != HAL_OK)
        return false;

    // Now write new data inside in 64-bit chunks.
    for (uint32_t i = 0; i < _size; i += 16)
    {
        uint32_t quadword[4] = {0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};

        // Copy 16 bytes at the time.
        memcpy(quadword, _source + i, (_size - i >= 16) ? 16 : (_size - i));

        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_QUADWORD, (uint32_t)(_destinaiton + i), (uint32_t)quadword) != HAL_OK)
            return false;
    }

    // Unlock the flash memory.
    if (HAL_FLASH_Lock() != HAL_OK)
        return false;

    // Use the waveform!
    if (IST7400_Set_Temperature_WF_Zone(0) == 0)
        return false;

    // Everything went ok? Return true for success!
    return true;
}

/**
 * @brief   Method loads the new waveform in the memory and sets the waveform. Same as setWaveform
 *          but this method can receive chunked data while previous must have complete waveform.
 * 
 * @param   const uint8_t *_chunk
 *          Pointer to the chunk of waveform source (array).
 * @param   uint32_t _size
 *          Size of the chunk waveform in bytes.
 * @param   bool _lastChunk
 *          true - This is the last chunk and waveform can be completely stored in flash memory and it
 *          can be loaded.
 *          false - This chunk is not the last chunk, so keep receiving the data.
 * @param   uint8_t *_destinaiton
 *          Pointer to the destination address stored in FLASH memory. This should not be changed, since the
 *          precompiled library is using S2200LUT array for that. This is also set as overriden parameter of
 *          this method.
 * @param   uint32_t_flashPageSize
 *          Size of the one page in FLASH memory. For STM32C092 is 2kB. Can be found in the datasheet.
 *          This also should be overriden parameter and it can be changed in .h file of this library if
 *          is needed.
 * @return  bool
 *          true - New waveform is loadad in the flash memory (and the old waveform is overwritten)
 *          and it's loaded.  
 * @return  false - Failed to save new waveform or to load it.
 */
bool IST7400::setWaveformChunked(const uint8_t *_chunk, uint32_t _chunkSize, bool _lastChunk, uint8_t *_destinaiton, uint32_t _flashPageSize)
{
    // This is similar function to the IST7400::setWavefrom() but it can receive chunked data.
    // Check the arguments.
    if ((_chunk == nullptr) || (_destinaiton == nullptr) || (_chunkSize == 0) || (_flashPageSize == 0)) return 0;

    // Now calculate the first sector of the erase.
    uint16_t _startSector = (uint32_t)(_destinaiton - FLASH_BASE) / _flashPageSize;

    // Check if the chunk is allocated.
    if (_waveformChunkData == nullptr)
    {
        // No allocated memory? Allocate it!
        _waveformChunkData = (uint8_t*)malloc(_flashPageSize * sizeof(uint8_t));

        // Check for allocation success.
        if (_waveformChunkData == nullptr)
            return false;

        // Clear it.
        memset(_waveformChunkData, 0, _flashPageSize * sizeof(uint8_t));
    }

    // Calculate how much data is available to fill the chunk.
    uint16_t _availableChunk = _flashPageSize - _waveformChunkIndex;

    // Chunk will fit into the remaining chunk.
    if (_availableChunk > _chunkSize)
    {
        // Copy the chunk.
        memcpy(_waveformChunkData + _waveformChunkIndex, _chunk, _chunkSize);

        // Increment the index variable.
        _waveformChunkIndex += _chunkSize;
    }
    else if (_availableChunk <= _chunkSize)
    {
        // If is the same as remaining chunk or bigger chunk needs to be programmed into flash and
        // other part stored into chunk.
        uint16_t _chunkRemainder = _chunkSize - _availableChunk;

        // Copy the remaining part into the chunk and burn it info flash memory.
        memcpy(_waveformChunkData + _waveformChunkIndex, _chunk, _availableChunk);

        if (!burnIntoFlash(_waveformChunkData, _flashPageSize, (uint8_t*)(_destinaiton + (_waveformChunkFlashMemoryOffset * _flashPageSize)), _startSector + _waveformChunkFlashMemoryOffset, 1))
            return false;

        // Increment the page offset.
        _waveformChunkFlashMemoryOffset++;

        // Clean chunk data.
        memset(_waveformChunkData, 0, _flashPageSize);

        // Copy the rest of the data in the chunked buffer.
        memcpy(_waveformChunkData, _chunk + _availableChunk, _chunkRemainder);

        // Set the new index offset.
        _waveformChunkIndex = _chunkRemainder;
    }

    if (_lastChunk)
    {
        // Check if there is some chunk leftover.
        if (_waveformChunkIndex != 0)
        {
            // If it is, load it into the flash!
            if (!burnIntoFlash(_waveformChunkData, _waveformChunkIndex, (uint8_t*)(_destinaiton + (_waveformChunkFlashMemoryOffset * _flashPageSize)), _startSector + _waveformChunkFlashMemoryOffset, 1))
                return false;
        }

        // Clear everything regarding the chunks.
        memset(_waveformChunkData, 0, sizeof(_flashPageSize));
        _waveformChunkIndex = 0;
        free(_waveformChunkData);
        _waveformChunkData = nullptr;
        _waveformChunkFlashMemoryOffset = 0;

        // Use the waveform!
        if (IST7400_Set_Temperature_WF_Zone(0) == 0)
            return false;
    }

    // Everything went ok? Return true for success!
    return true;
}

/**
 * @brief   [NOT IMPLEMENTED] Get the temperature from the IST7400
 * 
 * @param   uint8_t _chipId
 *          Specify the chip ID from which the temperature must be read.
 */
void IST7400::getTemperature(uint8_t _chipId)
{

}

/**
 * @brief   Configures the SCL GPIO pin for the IST7400 on STM32.
 * 
 * @param   GPIO_TypeDef *_sclPort
 *          GPIO port for the SCL pin.
 * @param   uint32_t _sclPin
 *          GPIO pin for the SCL pin (use GPIO_PIN_XY!).
 *          
 */
void IST7400::configSCLPin(GPIO_TypeDef *_sclPort, uint32_t _sclPin)
{
    // Copy the values internally.
    _sclPortInternal = _sclPort;
    _sclPinInternal = _sclPin;
}

/**
 * @brief   Configures the SDA GPIO pin for the IST7400 on STM32.
 * 
 * @param   GPIO_TypeDef *_sdaPort
 *          GPIO port for the SDA pin.
 * @param   uint32_t _sdaPin
 *          GPIO pin for the SDA pin (use GPIO_PIN_XY!).
 *          
 */
void IST7400::configSDAPin(GPIO_TypeDef *_sdaPort, uint32_t _sdaPin)
{
    // Copy the values internally.
    _sdaPortInternal = _sdaPort;
    _sdaPinInternal = _sdaPin;
}

/**
 * @brief   Configures the LE GPIO pin for the IST7400 on STM32.
 * 
 * @param   GPIO_TypeDef *_lePort
 *          GPIO port for the LE pin.
 * @param   uint32_t _lePin
 *          GPIO pin for the LE pin (use GPIO_PIN_XY!).
 *          
 */
void IST7400::configLEPin(GPIO_TypeDef *_lePort, uint32_t _lePin)
{
    // Copy the values internally.
    _lePortInternal = _lePort;
    _lePinInternal = _lePin;
}

/**
 * @brief   Configures the common electrode GPIO pin for the IST7400 on STM32.
 * 
 * @param   GPIO_TypeDef *_comPort
 *          GPIO port for the common electrode pin.
 * @param   uint32_t _comPin
 *          GPIO pin for the common electrode pin (use GPIO_PIN_XY!).
 *          
 */
void IST7400::configCOMPin(GPIO_TypeDef *_comPort, uint32_t _comPin)
{
    // Copy the values internally.
    _comPortInternal = _comPort;
    _comPinInternal = _comPin;
}

/**
 * @brief   Configures the DC/A0 GPIO pin for the IST7400 on STM32.
 * 
 * @param   GPIO_TypeDef *_a0Port
 *          GPIO port for the DC/A0 pin.
 * @param   uint32_t _a0Pin
 *          GPIO pin for the DC/A0 pin (use GPIO_PIN_XY!).
 *          
 */
void IST7400::configA0Pin(GPIO_TypeDef *_a0Port, uint32_t _a0Pin)
{
    // Copy the values internally.
    _a0PortInternal = _a0Port;
    _a0PinInternal = _a0Pin;
}

/**
 * @brief   Configures the power GPIO pin for the IST7400 on STM32.
 * 
 * @param   GPIO_TypeDef *_pwrPort
 *          GPIO port for the power pin.
 * @param   uint32_t _pwrPin
 *          GPIO pin for the power pin (use GPIO_PIN_XY!).
 * @param   bool _invertLogic
 *          true - Inverts the logic of this pin.
 *          false - Keeps the logic non-inverted of this pin.
 */
void IST7400::configPWRPin(GPIO_TypeDef *_pwrPort, uint32_t _pwrPin, bool _invertLogic)
{
    // Copy the values internally.
    _pwrPortInternal = _pwrPort;
    _pwrPinInternal = _pwrPin;

    // Save config for logic inversion.
    _pwrPinInvert = _invertLogic;
}

/**
 * @brief   Configures the reset GPIO pin for the IST7400 on STM32.
 * 
 * @param   GPIO_TypeDef *_rstPort
 *          GPIO port for the reset pin.
 * @param   uint32_t _rstPin
 *          GPIO pin for the reset pin (use GPIO_PIN_XY!).
 *          
 */
void IST7400::configRstPin(GPIO_TypeDef *_rstPort, uint32_t _rstPin)
{
    // Copy the values internally.
    _rstPortInternal = _rstPort;
    _rstPinInternal = _rstPin;
}

/**
 * @brief   Configures the chip select GPIO pin for the IST7400 on STM32.
 * 
 * @param   uint8_t _deviceNumber
 *          Enumerates the device connected to this chip select pin.
 * @param   GPIO_TypeDef *_csPort
 *          GPIO port for the chip select pin.
 * @param   uint32_t _csPin
 *          GPIO pin for the chip select pin (use GPIO_PIN_XY!).
 *          
 */
void IST7400::configCSPin(uint8_t _deviceNumber, GPIO_TypeDef *_csPort, uint32_t _csPin)
{
    // Copy the values internally.
    _csPortInternal[_deviceNumber] = _csPort;
    _csPinInternal[_deviceNumber] = _csPin;
}

/**
 * @brief   Configures the BUSY GPIO pin for the IST7400 on STM32.
 * 
 * @param   GPIO_TypeDef *_busyNPort
 *          GPIO port for the BUSY pin.
 * @param   uint32_t _busyNPin
 *          GPIO pin for the BUSY pin (use GPIO_PIN_XY!).
 *          
 */
void IST7400::configBusyNPin(GPIO_TypeDef *_busyNPort, uint32_t _busyNPin)
{
    // Copy the values internally.
    _busyNPortInternal = _busyNPort;
    _busyNPinInternal = _busyNPin;
}

/**
 * @brief   [NOT IMPLEMENTED] Configures the HW SPI instead of the software one.
 * 
 * @param   SPI_HandleTypeDef *_hwSpi
 *          Pointer to the HW SPI typedef. 
 */
void IST7400::configHwSPI(SPI_HandleTypeDef *_hwSpi)
{
    // Check if the pointer is not null. If the pointer is null, do not use the HW SPI.
    if (_hwSpi == NULL)
    {
        _hwSpiPtr = NULL;
        _useHwSpi = false;
    }
    else
    {
        // Copy the peripheral typedef address internally.
        _useHwSpi = _hwSpi;
        _useHwSpi = true;
    }
}

/**
 * @brief   Sets specific GPIO as an input. Used at initialization at the begining.
 * 
 * @param   GPIO_TypeDef *_gpioPort
 *          GPIO port of the GPIO pin that needs to be set as input.
 * @param   uint32_t _gpioPin
 *          GPIO pin that needs to be set as an input (use GPIO_PIN_XY!).
 * @return  bool
 *          true - Pin successfully set as input.
 *          false - Check parameters - GPIOTypeDef could be null-pointer.
 */
bool IST7400::configMcuGpioAsInput(GPIO_TypeDef *_gpioPort, uint32_t _gpioPin)
{
    // Check the input parameter, null-pointer is not allowed!
    if (_gpioPort == nullptr) return false;

    // Config the selected pin to be input with pull-up enabled.
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = _gpioPin;
    GPIO_InitStruct.Mode = GPIO_MODE_INPUT;
    GPIO_InitStruct.Pull = GPIO_PULLUP;
    HAL_GPIO_Init(_gpioPort, &GPIO_InitStruct);

    // If everything went ok, return true for success.
    return true;
}

/**
 * @brief   Sets specific GPIO as an output. Used at initialization at the begining.
 * 
 * @param   GPIO_TypeDef *_gpioPort
 *          GPIO port of the GPIO pin that needs to be set as output.
 * @param   uint32_t _gpioPin
 *          GPIO pin that needs to be set as an output (use GPIO_PIN_XY!).
 * @return  bool
 *          true - Pin successfully set as output.
 *          false - Check parameters - GPIOTypeDef could be null-pointer.
 */
bool IST7400::configMcuGpioAsOutput(GPIO_TypeDef *_gpioPort, uint32_t _gpioPin)
{
    // Check the input parameter, null-pointer is not allowed!
    if (_gpioPort == nullptr) return false;

    // Config the selected pin to be push-pull output.
    GPIO_InitTypeDef GPIO_InitStruct = {0};
    GPIO_InitStruct.Pin = _gpioPin;
    GPIO_InitStruct.Mode = GPIO_MODE_OUTPUT_PP;
    GPIO_InitStruct.Pull = GPIO_NOPULL;
    GPIO_InitStruct.Speed = GPIO_SPEED_FREQ_LOW;
    HAL_GPIO_Init(_gpioPort, &GPIO_InitStruct);

    // If everything went ok, return true for success.
    return true;
}

/**
 * @brief   Burn the data into the FLASH memory of the microcontroller. This method is used
 *          by the setWaveformChunked() method.
 * 
 * @param   uint8_t *_source
 *          Pointer to the source of the data that needs to be stored in FLASH memory.
 * @param   uint32_t _size
 *          Size of the data that needs to be stored (in bytes). Must be same or larger as the size of
 *          the FLASH memory page.
 * @param   uint8_t *_destinaiton
 *          Destination address that points at the flash memory location.
 * @param   uint16_t _startSector
 *          Start sector of the flash memory location
 * @param   uint8_t _numberOfSectors
 *          Number of sectors that needs to be written in the FLASH memory.
 * @return  bool
 *          true - Writing was successful.
 *          false - Either erase has failed or the writing into the FLASH.
 */
bool IST7400::burnIntoFlash(uint8_t *_source, uint32_t _size, uint8_t *_destinaiton, uint16_t _startSector, uint8_t _numberOfSectors)
{
    // First unlock the FLASH memory and prepare is for programming.
    HAL_FLASH_Unlock();

    // Disable all interrupts!
    __disable_irq();

    // Go though all needed pages and erase them!
    FLASH_EraseInitTypeDef userFlash;
    userFlash.TypeErase = FLASH_TYPEERASE_SECTORS;
    userFlash.Banks = FLASH_BANK_1;
    userFlash.Sector = _startSector;
    userFlash.NbSectors = _numberOfSectors;
    uint32_t pageEraseError;
    if (HAL_FLASHEx_Erase(&userFlash, &pageEraseError) != HAL_OK)
        return false;

    // Now write new data inside in 64-bit chunks.
    for (uint32_t i = 0; i < _size; i += 16)
    {
        uint32_t quadword[4] = {0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU, 0xFFFFFFFFU};

        // Copy 16 bytes at the time.
        memcpy(quadword, _source + i, (_size - i >= 16) ? 16 : (_size - i));

        if (HAL_FLASH_Program(FLASH_TYPEPROGRAM_QUADWORD, (uint32_t)(_destinaiton + i), (uint32_t)quadword) != HAL_OK)
            return false;
    }

    // Unlock the flash memory.
    HAL_FLASH_Lock();

    // Re-enable all interrupts.
    __enable_irq();

    // If everything went ok, return true for success.
    return true;
}

/**
 * @brief   Wait for the HIGH logic signal from the IST7400 indicating that
 *          it can receive more commands (or the processing of the previous data/commands has
 *          been finished).
 * 
 * @param   uint32_t _timeout
 *          Timeout value - in other words how long to wait until timeout occurs.
 * @return  bool
 *          true - Busy signal is set to high - IST7400 is in the idle ready to accept new data
 *          or commands. 
 * @return  false - Timeout occurred.
 */
bool IST7400::waitForBusyWithTimeout(uint32_t _timeout)
{
    // Capture the current time.
    uint32_t _capturedBusyTimestamp = HAL_GetTick();

    // Wait until busy signal goes high. If it does not go high in pre-defined time, return false.
    while ((uint32_t)(HAL_GetTick() - _capturedBusyTimestamp) < _timeout)
    {
        // If at some moment busy pin goes high, that means that device is not at busy state anymore,
        // return true.
        if (IST7400_Read_BusyPin_Status()) return true;
    }

    // Timeouted? Return false!
    return false;
}
