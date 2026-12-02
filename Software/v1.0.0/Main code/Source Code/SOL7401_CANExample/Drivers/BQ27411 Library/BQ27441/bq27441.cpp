/**
 *     BQ27441 LiPo Fuel Gauge
 *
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
#include "bq27441.h"
#include <cstring>

/*****************************************************************************
 ************************ I2C Read and Write Routines ************************
 *****************************************************************************/

/**
 * @brief   Constructor for BQ27441 class.
 * 
 * @param   I2C_HandleTypeDef* hi2c
 *          Pointer to I2C handle (e.g., &hi2c1).
 * @param   uint8_t i2cAddress
 *          I2C address of the BQ27441 device. Default is 0x55.
 */
BQ27441::BQ27441(I2C_HandleTypeDef* hi2c, uint8_t i2cAddress)
    : m_hi2c(hi2c),
      m_i2cAddress(i2cAddress),
      m_sealFlag(false),
      m_userConfigControl(false)
{
}

/**
 * @brief   Initialize the BQ27441 device and verify communication.
 * 
 * @return  bool
 *          true - Communication was successful and device ID matches expected value.
 *          false - I2C handle is null or device ID verification failed.
 */
bool BQ27441::init()
{
    if (m_hi2c == nullptr)
        return false;

    // Read deviceType from BQ27441
    if (deviceType() == BQ27441_DEVICE_ID) {
        return true; // If device ID is valid, return true
    } else
        return false;
}

/**
 * @brief   Read data from I2C device register.
 * 
 * @param   uint8_t reg
 *          Register address to read from.
 * @param   uint8_t* data
 *          Pointer to buffer to store read data.
 * @param   uint8_t len
 *          Number of bytes to read.
 * @return  bool
 *          true - Read operation was successful.
 *          false - I2C handle or data pointer is null, or I2C operation failed.
 */
bool BQ27441::readData(uint8_t reg, uint8_t* data, uint8_t len)
{
    if (m_hi2c == nullptr || data == nullptr)
        return false;

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(m_hi2c, m_i2cAddress << 1, reg,
                                                 I2C_MEMADD_SIZE_8BIT, data, len, BQ27441_I2C_TIMEOUT);
    return (status == HAL_OK);
}

/**
 * @brief   Write data to I2C device register.
 * 
 * @param   uint8_t reg
 *          Register address to write to.
 * @param   const uint8_t* data
 *          Pointer to data buffer to write.
 * @param   uint8_t len
 *          Number of bytes to write.
 * @return  bool
 *          true - Write operation was successful.
 *          false - I2C handle or data pointer is null, or I2C operation failed.
 */
bool BQ27441::writeData(uint8_t reg, const uint8_t* data, uint8_t len)
{
    if (m_hi2c == nullptr || data == nullptr)
        return false;

    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(m_hi2c, m_i2cAddress << 1, reg,
                                                   I2C_MEMADD_SIZE_8BIT, const_cast<uint8_t*>(data), len, BQ27441_I2C_TIMEOUT);
    return (status == HAL_OK);
}

/*****************************************************************************
 ************************** Initialization Functions *************************
 *****************************************************************************/

/**
 * @brief   Configure the design capacity of the connected battery.
 * 
 * @param   uint16_t capacity
 *          Design capacity of the battery in milliampere-hours (mAh).
 * @return  bool
 *          true - Capacity successfully set.
 *          false - Failed to write extended data.
 */
bool BQ27441::setCapacity(uint16_t capacity)
{
    // Write to STATE subclass (82) of BQ27441 extended memory.
    // Offset 0x0A (10)
    // Design capacity is a 2-byte piece of data - MSB first
    // Unit: mAh
    uint8_t capacityData[2] = {static_cast<uint8_t>(capacity >> 8), static_cast<uint8_t>(capacity & 0x00FF)};
    return writeExtendedData(BQ27441_ID_STATE, 10, capacityData, 2);
}

/**
 * @brief   Configure the hibernate current threshold.
 *          The gauge enters HIBERNATE mode when current falls below this threshold.
 * 
 * @param   uint16_t current_mA
 *          Hibernate current threshold in milliamps (mA).
 * @return  bool
 *          true - Hibernate current successfully set.
 *          false - Failed to write extended data.
 */
bool BQ27441::setHibernateCurrent(uint16_t current_mA)
{
    // Write to STATE subclass (68) of BQ27441 extended memory.
    // Offset 0x07 (7)
    // Hibernate I is a 2-byte piece of data - MSB first
    // Unit: mA
    uint8_t current_mA_Data[2] = {static_cast<uint8_t>(current_mA >> 8), static_cast<uint8_t>(current_mA & 0x00FF)};
    return writeExtendedData(BQ27441_ID_POWER, 7, current_mA_Data, 2);
}

/**
 * @brief   Configure the design energy of the connected battery.
 * 
 * @param   uint16_t energy
 *          Design energy of the battery in milliwatt-hours (mWh).
 * @return  bool
 *          true - Energy successfully set.
 *          false - Failed to write extended data.
 */
bool BQ27441::setDesignEnergy(uint16_t energy)
{
    // Write to STATE subclass (82) of BQ27441 extended memory.
    // Offset 0x0C (12)
    // Design energy is a 2-byte piece of data - MSB first
    // Unit: mWh
    uint8_t energyData[2] = {static_cast<uint8_t>(energy >> 8), static_cast<uint8_t>(energy & 0x00FF)};
    return writeExtendedData(BQ27441_ID_STATE, 12, energyData, 2);
}

/**
 * @brief   Configure terminate voltage (lowest operational voltage of battery powered circuit).
 * 
 * @param   uint16_t voltage
 *          Terminate voltage in millivolts (mV).
 *          Minimum: 2500 mV, Maximum: 3700 mV.
 *          Values outside this range will be clamped.
 * @return  bool
 *          true - Terminate voltage successfully set.
 *          false - Failed to write extended data.
 */
bool BQ27441::setTerminateVoltageMin(uint16_t voltage)
{
    // Write to STATE subclass (82) of BQ27441 extended memory.
    // Offset 0x0F (16)
    // Terminate voltage is a 2-byte piece of data - MSB first
    // Unit: mV
    // Min 2500, Max 3700
    if (voltage < 2500) voltage = 2500;
    if (voltage > 3700) voltage = 3700;

    uint8_t tvData[2] = {static_cast<uint8_t>(voltage >> 8), static_cast<uint8_t>(voltage & 0x00FF)};
    return writeExtendedData(BQ27441_ID_STATE, 16, tvData, 2);
}

/**
 * @brief   Configure charge termination voltage.
 * 
 * @param   uint16_t voltage
 *          Charge termination voltage in millivolts (mV).
 *          Minimum: 0 mV, Maximum: 5000 mV.
 * @return  bool
 *          true - Charge termination voltage successfully set.
 *          false - Failed to write extended data.
 */
bool BQ27441::setChargeVChgTermination(uint16_t voltage)
{
    // V at Chg Term
    // Write to STATE subclass (82) of BQ27441 extended memory.
    // Offset 0x21 (33)
    // Terminate voltage is a 2-byte piece of data - MSB first
    // Unit: mV
    // Min 0, Max 5000

    uint8_t tvData[2] = {static_cast<uint8_t>(voltage >> 8), static_cast<uint8_t>(voltage & 0x00FF)};
    return writeExtendedData(BQ27441_ID_STATE, 33, tvData, 2);
}

/**
 * @brief   Configure taper rate time.
 * 
 * @param   uint16_t rate
 *          Taper rate time in 0.1 hour units.
 *          Maximum: 2000 (200 hours).
 *          Default: 100 (10 hours).
 *          Values above maximum will be clamped.
 * @return  bool
 *          true - Taper rate time successfully set.
 *          false - Failed to write extended data.
 */
bool BQ27441::setTaperRateTime(uint16_t rate)
{
    // Write to STATE subclass (82) of BQ27441 extended memory.
    // Offset 0x1B (27)
    // Terminate voltage is a 2-byte piece of data - MSB first
    // Unit: 0.1 Hr
    // Max 2000
    // default 100
    if (rate > 2000)
        rate = 2000;

    uint8_t trData[2] = {static_cast<uint8_t>(rate >> 8), static_cast<uint8_t>(rate & 0x00F)};
    return writeExtendedData(BQ27441_ID_STATE, 27, trData, 2);
}

/**
 * @brief   Configure taper rate voltage.
 * 
 * @param   uint16_t voltage
 *          Taper rate voltage in millivolts (mV).
 *          Maximum: 5000 mV.
 *          Default: 4100 mV.
 *          Values above maximum will be clamped.
 * @return  bool
 *          true - Taper rate voltage successfully set.
 *          false - Failed to write extended data.
 */
bool BQ27441::setTaperRateVoltage(uint16_t voltage)
{
    // Write to STATE subclass (82) of BQ27441 extended memory.
    // Offset 0x1B (27)
    // Terminate voltage is a 2-byte piece of data - MSB first
    // Unit: mV
    // Max 2000
    // default 4100
    if (voltage > 5000)
        voltage = 5000;

    uint8_t trData[2] = {static_cast<uint8_t>(voltage >> 8), static_cast<uint8_t>(voltage & 0x00FF)};
    return writeExtendedData(BQ27441_ID_STATE, 29, trData, 2);
}

/*****************************************************************************
 ********************** Battery Characteristics Functions ********************
 *****************************************************************************/

/**
 * @brief   Read the battery voltage.
 * 
 * @return  uint16_t
 *          Battery voltage in millivolts (mV).
 */
uint16_t BQ27441::readVoltage()
{
    return readWord(BQ27441_COMMAND_VOLTAGE);
}

/**
 * @brief   Read the specified current measurement.
 * 
 * @param   CurrentMeasure type
 *          Specifies which current value to read.
 *          Avg - Average Current (DEFAULT)
 *          Stby - Standby Current
 *          Max - Max Current
 * @return  int16_t
 *          Specified current measurement in milliamps (mA).
 *          Positive values indicate charging, negative values indicate discharging.
 */
int16_t BQ27441::readCurrent(CurrentMeasure type)
{
    int16_t current = 0;
    switch (type) {
        case CurrentMeasure::Avg:
            current = static_cast<int16_t>(readWord(BQ27441_COMMAND_AVG_CURRENT));
            break;
        case CurrentMeasure::Stby:
            current = static_cast<int16_t>(readWord(BQ27441_COMMAND_STDBY_CURRENT));
            break;
        case CurrentMeasure::Max:
            current = static_cast<int16_t>(readWord(BQ27441_COMMAND_MAX_CURRENT));
            break;
    }

    return current;
}

/**
 * @brief   Read the specified capacity measurement.
 * 
 * @param   CapacityMeasure type
 *          Specifies which capacity value to read.
 *          Remain - Remaining Capacity (DEFAULT)
 *          Full - Full Capacity
 *          Avail - Available Capacity
 *          AvailFull - Full Available Capacity
 *          RemainF - Remaining Capacity Filtered
 *          RemainUf - Remaining Capacity Unfiltered
 *          FullF - Full Capacity Filtered
 *          FullUf - Full Capacity Unfiltered
 *          Design - Design Capacity
 *          TrueRemain - True Remaining Capacity
 * @return  uint16_t
 *          Specified capacity measurement in milliampere-hours (mAh).
 */
uint16_t BQ27441::readCapacity(CapacityMeasure type)
{
    uint16_t capacity = 0;
    switch (type) {
        case CapacityMeasure::Remain:
            return readWord(BQ27441_COMMAND_REM_CAPACITY);
        case CapacityMeasure::Full:
            return readWord(BQ27441_COMMAND_FULL_CAPACITY);
        case CapacityMeasure::Avail:
            capacity = readWord(BQ27441_COMMAND_NOM_CAPACITY);
            break;
        case CapacityMeasure::AvailFull:
            capacity = readWord(BQ27441_COMMAND_AVAIL_CAPACITY);
            break;
        case CapacityMeasure::RemainF:
            capacity = readWord(BQ27441_COMMAND_REM_CAP_FIL);
            break;
        case CapacityMeasure::RemainUf:
            capacity = readWord(BQ27441_COMMAND_REM_CAP_UNFL);
            break;
        case CapacityMeasure::FullF:
            capacity = readWord(BQ27441_COMMAND_FULL_CAP_FIL);
            break;
        case CapacityMeasure::FullUf:
            capacity = readWord(BQ27441_COMMAND_FULL_CAP_UNFL);
            break;
        case CapacityMeasure::TrueRemain:
            capacity = readWord(BQ27441_COMMAND_TRUE_REM_CAP);
            break;
        case CapacityMeasure::Design:
            capacity = readWord(BQ27441_EXTENDED_CAPACITY);
            break;
        default:
            return readWord(BQ27441_COMMAND_REM_CAPACITY);
    }

    return capacity;
}

/**
 * @brief   Read the measured average power.
 * 
 * @return  int16_t
 *          Average power in milliwatts (mW).
 *          Positive values indicate charging, negative values indicate discharging.
 */
int16_t BQ27441::readPower()
{
    return static_cast<int16_t>(readWord(BQ27441_COMMAND_AVG_POWER));
}

/**
 * @brief   Read the specified state of charge measurement.
 * 
 * @param   SocMeasure type
 *          Specifies filtered or unfiltered measurement.
 *          Filtered - State of Charge Filtered (DEFAULT)
 *          Unfiltered - State of Charge Unfiltered
 * @return  uint16_t
 *          Specified state of charge measurement in percent (%).
 */
uint16_t BQ27441::readSoc(SocMeasure type)
{
    uint16_t socRet = 0;
    switch (type) {
        case SocMeasure::Filtered:
            socRet = readWord(BQ27441_COMMAND_SOC);
            break;
        case SocMeasure::Unfiltered:
            socRet = readWord(BQ27441_COMMAND_SOC_UNFL);
            break;
    }

    return socRet;
}

/**
 * @brief   Read the specified state of health measurement.
 * 
 * @param   SohMeasure type
 *          Specifies percentage or status bits.
 *          Percent - State of Health Percentage (DEFAULT)
 *          SohStat - State of Health Status Bits
 * @return  uint8_t
 *          State of health measurement in percent (%) or status bits, depending on type.
 */
uint8_t BQ27441::readSoh(SohMeasure type)
{
    uint16_t sohRaw = readWord(BQ27441_COMMAND_SOH);
    uint8_t sohStatus = static_cast<uint8_t>(sohRaw >> 8);
    uint8_t sohPercent = static_cast<uint8_t>(sohRaw & 0x00FF);

    if (type == SohMeasure::Percent)
        return sohPercent;
    else
        return sohStatus;
}

/**
 * @brief   Read the specified temperature measurement.
 * 
 * @param   TempMeasure type
 *          Specifies internal or battery measurement.
 *          Battery - Battery Temperature (DEFAULT)
 *          InternalTemp - Internal IC Temperature
 * @return  uint16_t
 *          Specified temperature measurement in degrees Celsius (°C).
 */
uint16_t BQ27441::readTemperature(TempMeasure type)
{
    uint16_t temp = 0;
    switch (type) {
        case TempMeasure::Battery:
            temp = readWord(BQ27441_COMMAND_TEMP);
            break;
        case TempMeasure::InternalTemp:
            temp = readWord(BQ27441_COMMAND_INT_TEMP);
            break;
    }
    return temp;
}

/*****************************************************************************
 ************************** GPOUT Control Functions **************************
 *****************************************************************************/

bool BQ27441::gpoOutPolarity()
{
    uint16_t opConfigRegister = opConfig();
    return (opConfigRegister & BQ27441_OPCONFIG_GPIOPOL) != 0;
}

bool BQ27441::setSleepEnable(bool enable)
{
    uint16_t oldOpConfig = opConfig();

    // Check to see if we need to update opConfig:
    if ((enable && (oldOpConfig & BQ27441_OPCONFIG_SLEEP)) ||
        (!enable && !(oldOpConfig & BQ27441_OPCONFIG_SLEEP)))
        return true;

    uint16_t newOpConfig = oldOpConfig;
    if (enable)
        newOpConfig |= BQ27441_OPCONFIG_SLEEP;
    else
        newOpConfig &= ~(BQ27441_OPCONFIG_SLEEP);

    return writeOpConfig(newOpConfig);
}

bool BQ27441::setGpoOutPolarity(bool activeHigh)
{
    uint16_t oldOpConfig = opConfig();

    // Check to see if we need to update opConfig:
    if ((activeHigh && (oldOpConfig & BQ27441_OPCONFIG_GPIOPOL)) ||
        (!activeHigh && !(oldOpConfig & BQ27441_OPCONFIG_GPIOPOL)))
        return true;

    uint16_t newOpConfig = oldOpConfig;
    if (activeHigh)
        newOpConfig |= BQ27441_OPCONFIG_GPIOPOL;
    else
        newOpConfig &= ~(BQ27441_OPCONFIG_GPIOPOL);

    return writeOpConfig(newOpConfig);
}

bool BQ27441::gpoOutFunction()
{
    uint16_t opConfigRegister = opConfig();
    return (opConfigRegister & BQ27441_OPCONFIG_BATLOWEN) != 0;
}

bool BQ27441::setGpoOutFunction(GpoOutFunction function)
{
    uint16_t oldOpConfig = opConfig();

    // Check to see if we need to update opConfig:
    bool functionValue = (function == GpoOutFunction::BatLow);
    if ((functionValue && (oldOpConfig & BQ27441_OPCONFIG_BATLOWEN)) ||
        (!functionValue && !(oldOpConfig & BQ27441_OPCONFIG_BATLOWEN)))
        return true;

    // Modify BATLOWN_EN bit of opConfig:
    uint16_t newOpConfig = oldOpConfig;
    if (functionValue)
        newOpConfig |= BQ27441_OPCONFIG_BATLOWEN;
    else
        newOpConfig &= ~(BQ27441_OPCONFIG_BATLOWEN);

    // Write new opConfig
    return writeOpConfig(newOpConfig);
}

bool BQ27441::setBiPuEn(bool detect_bat_pin_enable)
{
    uint16_t oldOpConfig = opConfig();

    // Check to see if we need to update opConfig:
    if ((detect_bat_pin_enable && (oldOpConfig & BQ27441_OPCONFIG_BI_PU_EN)) ||
        (!detect_bat_pin_enable && !(oldOpConfig & BQ27441_OPCONFIG_BI_PU_EN)))
        return true;

    uint16_t newOpConfig = oldOpConfig;
    if (detect_bat_pin_enable)
        newOpConfig |= BQ27441_OPCONFIG_BI_PU_EN;
    else
        newOpConfig &= ~(BQ27441_OPCONFIG_BI_PU_EN);

    return writeOpConfig(newOpConfig);
}

uint8_t BQ27441::soc1SetThreshold()
{
    return readExtendedData(BQ27441_ID_DISCHARGE, 0);
}

uint8_t BQ27441::soc1ClearThreshold()
{
    return readExtendedData(BQ27441_ID_DISCHARGE, 1);
}

bool BQ27441::setSoc1Thresholds(uint8_t set, uint8_t clear)
{
    uint8_t thresholds[2];
    thresholds[0] = constrain(set, 0, 100);
    thresholds[1] = constrain(clear, 0, 100);
    return writeExtendedData(BQ27441_ID_DISCHARGE, 0, thresholds, 2);
}

uint8_t BQ27441::socfSetThreshold()
{
    return readExtendedData(BQ27441_ID_DISCHARGE, 2);
}

uint8_t BQ27441::socfClearThreshold()
{
    return readExtendedData(BQ27441_ID_DISCHARGE, 3);
}

bool BQ27441::setSocfThresholds(uint8_t set, uint8_t clear)
{
    uint8_t thresholds[2];
    thresholds[0] = constrain(set, 0, 100);
    thresholds[1] = constrain(clear, 0, 100);
    return writeExtendedData(BQ27441_ID_DISCHARGE, 2, thresholds, 2);
}

bool BQ27441::socFlag()
{
    uint16_t flagState = flags();
    return (flagState & BQ27441_FLAG_SOC1) != 0;
}

bool BQ27441::socfFlag()
{
    uint16_t flagState = flags();
    return (flagState & BQ27441_FLAG_SOCF) != 0;
}

bool BQ27441::itporFlag()
{
    uint16_t flagState = flags();
    return (flagState & BQ27441_FLAG_ITPOR) != 0;
}

bool BQ27441::initComp()
{
    uint16_t stat = status();
    return (stat & BQ27441_STATUS_INITCOMP) != 0;
}

bool BQ27441::fcFlag()
{
    uint16_t flagState = flags();
    return (flagState & BQ27441_FLAG_FC) != 0;
}

bool BQ27441::chgFlag()
{
    uint16_t flagState = flags();
    return (flagState & BQ27441_FLAG_CHG) != 0;
}

bool BQ27441::dsgFlag()
{
    uint16_t flagState = flags();
    return (flagState & BQ27441_FLAG_DSG) != 0;
}

uint8_t BQ27441::sociDelta()
{
    return readExtendedData(BQ27441_ID_STATE, 26);
}

bool BQ27441::setSociDelta(uint8_t delta)
{
    uint8_t soci = constrain(delta, 0, 100);
    return writeExtendedData(BQ27441_ID_STATE, 26, &soci, 1);
}

bool BQ27441::pulseGpoOut()
{
    return executeControlWord(BQ27441_CONTROL_PULSE_SOC_INT);
}

bool BQ27441::setHibernate()
{
    return executeControlWord(BQ27441_CONTROL_SET_HIBERNATE);
}

bool BQ27441::clearHibernate()
{
    return executeControlWord(BQ27441_CONTROL_CLEAR_HIBERNATE);
}

/*****************************************************************************
 *************************** Control Sub-Commands ****************************
 *****************************************************************************/

uint16_t BQ27441::deviceType()
{
    return readControlWord(BQ27441_CONTROL_DEVICE_TYPE);
}

bool BQ27441::enterConfig(bool userControl)
{
    if (userControl)
    {
        m_userConfigControl = true;

        if (sealed())
        {
            m_sealFlag = true;
            unseal(); // Must be unsealed before making changes
        }

        if (executeControlWord(BQ27441_CONTROL_SET_CFGUPDATE))
        {
            int16_t timeout = BQ27441_I2C_TIMEOUT;
            while ((timeout--) && (!(flags() & BQ27441_FLAG_CFGUPMODE)))
                HAL_Delay(10);

            if (timeout > 0)
                return true;
            else
                return false;
        }
        else
            return false;
    }
    else
        return false;
}

bool BQ27441::exitConfig(bool resim)
{
    // There are two methods for exiting config mode:
    //    1. Execute the EXIT_CFGUPDATE command
    //    2. Execute the SOFT_RESET command
    // EXIT_CFGUPDATE exits config mode _without_ an OCV (open-circuit voltage)
    // measurement, and without resimulating to update unfiltered-SoC and SoC.
    // If a new OCV measurement or resimulation is desired, SOFT_RESET or
    // EXIT_RESIM should be used to exit config mode.
    if (resim) {
        if (softReset()) {
            int16_t timeout = BQ27441_I2C_TIMEOUT;
            while ((timeout--) && ((flags() & BQ27441_FLAG_CFGUPMODE)))
                HAL_Delay(1);
            if (timeout > 0) {
                if (m_sealFlag) seal(); // Seal back up if we IC was sealed coming in
                return true;
            }
        }
        return false;
    } else {
        return executeControlWord(BQ27441_CONTROL_EXIT_CFGUPDATE);
    }
}

uint16_t BQ27441::flags()
{
    return readWord(BQ27441_COMMAND_FLAGS);
}

uint16_t BQ27441::status()
{
    return readControlWord(BQ27441_CONTROL_STATUS);
}

/*****************************************************************************
 ***************************** Private Functions *****************************
 *****************************************************************************/

bool BQ27441::sealed()
{
    uint16_t stat = status();
    return (stat & BQ27441_STATUS_SS) != 0;
}

bool BQ27441::seal()
{
    return readControlWord(BQ27441_CONTROL_SEALED) != 0;
}

bool BQ27441::unseal()
{
    // To unseal the BQ27441, write the key to the control
    // command. Then immediately write the same key to control again.
    if (readControlWord(BQ27441_UNSEAL_KEY) != 0) {
        return readControlWord(BQ27441_UNSEAL_KEY) != 0;
    }
    return false;
}

uint16_t BQ27441::opConfig()
{
    return readWord(BQ27441_EXTENDED_OPCONFIG);
}

bool BQ27441::writeOpConfig(uint16_t value)
{
    uint8_t opConfigData[2] = {static_cast<uint8_t>(value >> 8), static_cast<uint8_t>(value & 0x00FF)};

    // OpConfig register location: BQ27441_ID_REGISTERS id, offset 0
    return writeExtendedData(BQ27441_ID_REGISTERS, 0, opConfigData, 2);
}

bool BQ27441::softReset()
{
    return executeControlWord(BQ27441_CONTROL_SOFT_RESET);
}

void BQ27441::fullReset()
{
    enterConfig(true);
    executeControlWord(BQ27441_CONTROL_RESET);
    exitConfig(true);
}

uint16_t BQ27441::readWord(uint16_t subAddress)
{
    uint8_t data[2];
    readData(static_cast<uint8_t>(subAddress), data, 2);
    return (static_cast<uint16_t>(data[1]) << 8) | data[0];
}

uint16_t BQ27441::readControlWord(uint16_t function)
{
    uint8_t command[2] = {static_cast<uint8_t>(function & 0x00FF), static_cast<uint8_t>(function >> 8)};
    uint8_t data[2] = {0, 0};

    writeData(0, command, 2);

    if (readData(0, data, 2)) {
        return (static_cast<uint16_t>(data[1]) << 8) | data[0];
    }

    return 0;
}

bool BQ27441::executeControlWord(uint16_t function)
{
    uint8_t command[2] = {static_cast<uint8_t>(function & 0x00FF), static_cast<uint8_t>(function >> 8)};

    if (writeData(0, command, 2))
        return true;

    return false;
}

/*****************************************************************************
 ************************** Extended Data Commands ***************************
 *****************************************************************************/

bool BQ27441::blockDataControl()
{
    uint8_t enableByte = 0x00;
    return writeData(BQ27441_EXTENDED_CONTROL, &enableByte, 1);
}

bool BQ27441::blockDataClass(uint8_t id)
{
    return writeData(BQ27441_EXTENDED_DATACLASS, &id, 1);
}

bool BQ27441::blockDataOffset(uint8_t offset)
{
    return writeData(BQ27441_EXTENDED_DATABLOCK, &offset, 1);
}

uint8_t BQ27441::blockDataChecksum()
{
    uint8_t csum;
    readData(BQ27441_EXTENDED_CHECKSUM, &csum, 1);
    return csum;
}

uint8_t BQ27441::readBlockData(uint8_t offset)
{
    uint8_t ret;
    uint8_t address = offset + BQ27441_EXTENDED_BLOCKDATA;
    readData(address, &ret, 1);
    return ret;
}

bool BQ27441::writeBlockData(uint8_t offset, uint8_t data)
{
    uint8_t address = offset + BQ27441_EXTENDED_BLOCKDATA;
    return writeData(address, &data, 1);
}

uint8_t BQ27441::computeBlockChecksum()
{
    uint8_t data[32];
    readData(BQ27441_EXTENDED_BLOCKDATA, data, 32);

    uint8_t csum = 0;
    for (uint8_t i = 0; i < 32; i++) {
        csum += data[i];
    }
    csum = 255 - csum;

    return csum;
}

bool BQ27441::writeBlockChecksum(uint8_t csum)
{
    return writeData(BQ27441_EXTENDED_CHECKSUM, &csum, 1);
}

uint8_t BQ27441::readExtendedData(uint8_t classID, uint8_t offset)
{
    uint8_t retData = 0;
    if (!m_userConfigControl) enterConfig(false);

    if (!blockDataControl()) // enable block data memory control
        return false; // Return false if enable fails
    if (!blockDataClass(classID)) // Write class ID using DataBlockClass()
        return false;

    blockDataOffset(offset / 32); // Write 32-bit block offset (usually 0)

    computeBlockChecksum(); // Compute checksum going in
    uint8_t oldCsum = blockDataChecksum();
    retData = readBlockData(offset % 32); // Read from offset (limit to 0-31)

    if (!m_userConfigControl) exitConfig(true);

    return retData;
}

bool BQ27441::writeExtendedData(uint8_t classID, uint8_t offset, uint8_t* data, uint8_t len)
{
    if (len > 32)
        return false;

    if (!m_userConfigControl) enterConfig(false);

    if (!blockDataControl()) // enable block data memory control
        return false; // Return false if enable fails
    if (!blockDataClass(classID)) // Write class ID using DataBlockClass()
        return false;

    blockDataOffset(offset / 32); // Write 32-bit block offset (usually 0)
    computeBlockChecksum(); // Compute checksum going in
    uint8_t oldCsum = blockDataChecksum();

    // Write data bytes:
    for (int i = 0; i < len; i++) {
        // Write to offset, mod 32 if offset is greater than 32
        // The blockDataOffset above sets the 32-bit block
        writeBlockData((offset % 32) + i, data[i]);
    }

    // Write new checksum using BlockDataCheckSum (0x60)
    uint8_t newCsum = computeBlockChecksum(); // Compute the new checksum
    writeBlockChecksum(newCsum);

    if (!m_userConfigControl) exitConfig(true);

    return true;
}

uint8_t BQ27441::constrain(uint8_t x, uint8_t a, uint8_t b)
{
    if(x < a) {
        return a;
    }else if(b < x) {
        return b;
    }else
        return x;
}
