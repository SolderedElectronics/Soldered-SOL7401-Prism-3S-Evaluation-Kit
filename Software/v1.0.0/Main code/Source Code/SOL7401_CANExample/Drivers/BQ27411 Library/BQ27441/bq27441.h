/**
 *     Copyright (c) 2020 Vitaliy Nimych (Cvetaev) @ cvetaevvitaliy@gmail.com
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *          http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */
#ifndef BQ27441_H
#define BQ27441_H

#include "stm32h5xx_hal.h"
#include "bq27441_definitions.h"
#include <cstdint>

#define BQ27441_I2C_TIMEOUT 20000

/**
 * @brief The BQ27441 class - BQ27441 LiPo Fuel Gauge library
 */
class BQ27441
{
public:
    // Parameters for the current() function, to specify which current to read
    enum class CurrentMeasure
    {
        Avg,   // Average Current (DEFAULT)
        Stby,  // Standby Current
        Max    // Max Current
    };

    // Parameters for the capacity() function, to specify which capacity to read
    enum class CapacityMeasure
    {
        Remain,     // Remaining Capacity (DEFAULT)
        Full,       // Full Capacity
        Avail,      // Available Capacity
        AvailFull,  // Full Available Capacity
        RemainF,    // Remaining Capacity Filtered
        RemainUf,   // Remaining Capacity Unfiltered
        FullF,      // Full Capacity Filtered
        FullUf,     // Full Capacity Unfiltered
        Design,     // Design Capacity
        TrueRemain  // True Remaining Capacity
    };

    // Parameters for the soc() function
    enum class SocMeasure
    {
        Filtered,   // State of Charge Filtered (DEFAULT)
        Unfiltered  // State of Charge Unfiltered
    };

    // Parameters for the soh() function
    enum class SohMeasure
    {
        Percent,  // State of Health Percentage (DEFAULT)
        SohStat   // State of Health Status Bits
    };

    // Parameters for the temperature function
    enum class TempMeasure
    {
        Battery,      // Battery Temperature (DEFAULT)
        InternalTemp  // Internal IC Temperature
    };

    // Parameters for the setGpoOutFunction() function
    enum class GpoOutFunction
    {
        SocInt,  // Set GPOUT to SOC_INT functionality
        BatLow   // Set GPOUT to BAT_LOW functionality
    };

    /**
     * @brief Constructor
     * @param hi2c Pointer to I2C handle (e.g., &hi2c1)
     * @param i2cAddress I2C address of the BQ27441 device (default: 0x55)
     */
    explicit BQ27441(I2C_HandleTypeDef* hi2c, uint8_t i2cAddress = BQ72441_I2C_ADDRESS);

    /**
     * @brief Initialize the BQ27441 device
     * @return true if communication was successful
     */
    bool init();

    /**
     * @brief Read data from I2C device
     * @param reg Register address to read from
     * @param data Pointer to buffer to store read data
     * @param len Number of bytes to read
     * @return true on success, false on failure
     */
    bool readData(uint8_t reg, uint8_t* data, uint8_t len);

    /**
     * @brief Write data to I2C device
     * @param reg Register address to write to
     * @param data Pointer to data buffer to write
     * @param len Number of bytes to write
     * @return true on success, false on failure
     */
    bool writeData(uint8_t reg, const uint8_t* data, uint8_t len);

    /*****************************************************************************
     ************************** Initialization Functions *************************
     *****************************************************************************/

    bool setCapacity(uint16_t capacity);
    bool setHibernateCurrent(uint16_t current_mA);
    bool setDesignEnergy(uint16_t energy);
    bool setTerminateVoltageMin(uint16_t voltage);
    bool setChargeVChgTermination(uint16_t voltage);
    bool setTaperRateTime(uint16_t rate);
    bool setTaperRateVoltage(uint16_t voltage);

    /*****************************************************************************
     ********************** Battery Characteristics Functions ********************
     *****************************************************************************/

    uint16_t readVoltage();
    int16_t readCurrent(CurrentMeasure type = CurrentMeasure::Avg);
    uint16_t readCapacity(CapacityMeasure type = CapacityMeasure::Remain);
    int16_t readPower();
    uint16_t readSoc(SocMeasure type = SocMeasure::Filtered);
    uint8_t readSoh(SohMeasure type = SohMeasure::Percent);
    uint16_t readTemperature(TempMeasure type = TempMeasure::Battery);

    /*****************************************************************************
     ************************** GPOUT Control Functions **************************
     *****************************************************************************/

    bool gpoOutPolarity();
    bool setGpoOutPolarity(bool activeHigh);
    bool gpoOutFunction();
    bool setSleepEnable(bool enable);
    bool setGpoOutFunction(GpoOutFunction function);
    uint8_t soc1SetThreshold();
    uint8_t soc1ClearThreshold();
    bool setBiPuEn(bool detect_bat_pin_enable);
    bool setSoc1Thresholds(uint8_t set, uint8_t clear);
    uint8_t socfSetThreshold();
    uint8_t socfClearThreshold();
    bool setSocfThresholds(uint8_t set, uint8_t clear);
    bool socFlag();
    bool socfFlag();
    bool itporFlag();
    bool initComp();
    bool fcFlag();
    bool chgFlag();
    bool dsgFlag();
    uint8_t sociDelta();
    bool setSociDelta(uint8_t delta);
    bool pulseGpoOut();

    /*****************************************************************************
     *************************** Control Sub-Commands ****************************
     *****************************************************************************/

    uint16_t deviceType();
    bool enterConfig(bool userControl);
    bool exitConfig(bool resim);
    uint16_t flags();
    uint16_t status();
    bool setHibernate();
    bool clearHibernate();
    void fullReset();
    bool softReset();

private:
    // Private helper functions
    bool sealed();
    bool seal();
    bool unseal();
    uint16_t opConfig();
    bool writeOpConfig(uint16_t value);
    uint16_t readWord(uint16_t subAddress);
    uint16_t readControlWord(uint16_t function);
    bool executeControlWord(uint16_t function);

    /*****************************************************************************
     ************************** Extended Data Commands ***************************
     *****************************************************************************/

    bool blockDataControl();
    bool blockDataClass(uint8_t id);
    bool blockDataOffset(uint8_t offset);
    uint8_t blockDataChecksum();
    uint8_t readBlockData(uint8_t offset);
    bool writeBlockData(uint8_t offset, uint8_t data);
    uint8_t computeBlockChecksum();
    bool writeBlockChecksum(uint8_t csum);
    uint8_t readExtendedData(uint8_t classID, uint8_t offset);
    bool writeExtendedData(uint8_t classID, uint8_t offset, uint8_t* data, uint8_t len);

    uint8_t constrain(uint8_t x, uint8_t a, uint8_t b);

    // Member variables
    I2C_HandleTypeDef* m_hi2c;
    uint8_t m_i2cAddress;
    volatile bool m_sealFlag;           // Global to identify that IC was previously sealed
    volatile bool m_userConfigControl;  // Global to identify that user has control over config
};

#endif // BQ27441_H
