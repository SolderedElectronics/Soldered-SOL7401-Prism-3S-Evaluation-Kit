#include "eeprom.h"
#include <cstring>

M24C16_EEPROM::M24C16_EEPROM(I2C_HandleTypeDef* hi2c, uint8_t deviceAddressOffset)
    : m_hi2c(hi2c),
      m_deviceAddressOffset(deviceAddressOffset & 0x07)  // Ensure only bits 0-2 are used
{
}

uint8_t M24C16_EEPROM::getDeviceAddress(uint16_t memoryAddress) const
{
    // Device select code: 1010 A10 A9 A8
    // A10, A9, A8 are bits 10, 9, 8 of the memory address
    // HAL expects 7-bit address shifted left by 1 (R/W bit handled internally)
    // Base address 0xA0 = (1010 000 << 1) for A10=A9=A8=0
    // Extract A10, A9, A8 from memory address (bits 10:8)
    uint8_t addressBits = ((memoryAddress >> 8) & 0x07);
    addressBits = (addressBits + m_deviceAddressOffset) & 0x07;
    // Address bits A10, A9, A8 go into bits 3, 2, 1 of the device address byte
    // Since HAL expects address already shifted left by 1, we shift addressBits left by 1
    // Base 0xA0 = 1010 0000, addressBits in positions 3:1 = bits 3:1
    // For addressBits=1: 0xA0 | (1 << 1) = 0xA0 | 0x02 = 0xA2
    return DEVICE_ID_BASE | (addressBits << 1);
}

uint8_t M24C16_EEPROM::getMemoryAddressByte(uint16_t memoryAddress) const
{
    // Return A7-A0 (lower 8 bits)
    return static_cast<uint8_t>(memoryAddress & 0xFF);
}

uint16_t M24C16_EEPROM::getPageNumber(uint16_t memoryAddress) const
{
    return memoryAddress / PAGE_SIZE;
}

uint8_t M24C16_EEPROM::getPageOffset(uint16_t memoryAddress) const
{
    return static_cast<uint8_t>(memoryAddress % PAGE_SIZE);
}

M24C16_EEPROM::Result M24C16_EEPROM::writeByte(uint16_t address, uint8_t data, uint32_t timeout)
{
    if (address >= MEMORY_SIZE)
    {
        return Result::InvalidAddress;
    }

    uint8_t deviceAddr = getDeviceAddress(address);
    uint8_t memAddr = getMemoryAddressByte(address);

    HAL_StatusTypeDef status = HAL_I2C_Mem_Write(m_hi2c, deviceAddr, memAddr,
                                                  I2C_MEMADD_SIZE_8BIT, &data, 1, timeout);

    if (status == HAL_OK)
    {
        // Wait for write cycle to complete (polling)
        // Use the specific device address for this memory address
        // Use a longer timeout for write cycle (max 5ms per datasheet)
        uint32_t waitTimeout = (timeout > WRITE_TIME_MS + 10) ? timeout : WRITE_TIME_MS + 10;
        return waitReady(address, waitTimeout);
    }
    else if (status == HAL_TIMEOUT)
    {
        return Result::Timeout;
    }
    else
    {
        return Result::Error;
    }
}

M24C16_EEPROM::Result M24C16_EEPROM::write(uint16_t address, const uint8_t* data, size_t size, uint32_t timeout)
{
    if (address >= MEMORY_SIZE)
    {
        return Result::InvalidAddress;
    }

    if (size == 0)
    {
        return Result::InvalidSize;
    }

    if (data == nullptr)
    {
        return Result::Error;
    }

    uint16_t currentAddress = address;
    size_t remainingBytes = size;
    const uint8_t* currentData = data;

    while (remainingBytes > 0)
    {
        // Calculate how many bytes we can write in this page
        uint8_t pageOffset = getPageOffset(currentAddress);
        uint8_t bytesInPage = PAGE_SIZE - pageOffset;

        // Don't write more than remaining bytes
        if (bytesInPage > remainingBytes)
        {
            bytesInPage = static_cast<uint8_t>(remainingBytes);
        }

        // Don't write more than 16 bytes (page size limit)
        if (bytesInPage > PAGE_SIZE)
        {
            bytesInPage = PAGE_SIZE;
        }

        uint8_t deviceAddr = getDeviceAddress(currentAddress);
        uint8_t memAddr = getMemoryAddressByte(currentAddress);

        HAL_StatusTypeDef status = HAL_I2C_Mem_Write(m_hi2c, deviceAddr, memAddr,
                                                      I2C_MEMADD_SIZE_8BIT,
                                                      const_cast<uint8_t*>(currentData),
                                                      bytesInPage, timeout);

        if (status != HAL_OK)
        {
            if (status == HAL_TIMEOUT)
            {
                return Result::Timeout;
            }
            else
            {
                return Result::Error;
            }
        }

        // Wait for write cycle to complete
        // Use the specific device address for this memory address
        Result readyResult = waitReady(currentAddress, timeout);
        if (readyResult != Result::Success)
        {
            return readyResult;
        }

        // Move to next page
        currentAddress += bytesInPage;
        currentData += bytesInPage;
        remainingBytes -= bytesInPage;
    }

    return Result::Success;
}

M24C16_EEPROM::Result M24C16_EEPROM::readByte(uint16_t address, uint8_t* data, uint32_t timeout)
{
    if (address >= MEMORY_SIZE)
    {
        return Result::InvalidAddress;
    }

    if (data == nullptr)
    {
        return Result::Error;
    }

    uint8_t deviceAddr = getDeviceAddress(address);
    uint8_t memAddr = getMemoryAddressByte(address);

    HAL_StatusTypeDef status = HAL_I2C_Mem_Read(m_hi2c, deviceAddr, memAddr,
                                                 I2C_MEMADD_SIZE_8BIT, data, 1, timeout);

    if (status == HAL_OK)
    {
        return Result::Success;
    }
    else if (status == HAL_TIMEOUT)
    {
        return Result::Timeout;
    }
    else
    {
        return Result::Error;
    }
}

M24C16_EEPROM::Result M24C16_EEPROM::read(uint16_t address, uint8_t* data, size_t size, uint32_t timeout)
{
    if (address >= MEMORY_SIZE)
    {
        return Result::InvalidAddress;
    }

    if (size == 0)
    {
        return Result::InvalidSize;
    }

    if (data == nullptr)
    {
        return Result::Error;
    }

    // Check if read would exceed memory bounds
    if (address + size > MEMORY_SIZE)
    {
        return Result::InvalidAddress;
    }

    uint16_t currentAddress = address;
    size_t remainingBytes = size;
    uint8_t* currentData = data;

    while (remainingBytes > 0)
    {
        // Calculate how many bytes we can read before crossing a device address boundary
        // Device address changes when A10, A9, A8 change (every 256 bytes)
        uint16_t currentPage = currentAddress / 256;  // Device address page
        uint16_t nextPageBoundary = (currentPage + 1) * 256;
        size_t bytesToRead = static_cast<size_t>(nextPageBoundary - currentAddress);

        // Don't read more than remaining bytes
        if (bytesToRead > remainingBytes)
        {
            bytesToRead = remainingBytes;
        }

        uint8_t deviceAddr = getDeviceAddress(currentAddress);
        uint8_t memAddr = getMemoryAddressByte(currentAddress);

        HAL_StatusTypeDef status = HAL_I2C_Mem_Read(m_hi2c, deviceAddr, memAddr,
                                                    I2C_MEMADD_SIZE_8BIT, currentData, bytesToRead, timeout);

        if (status != HAL_OK)
        {
            if (status == HAL_TIMEOUT)
            {
                return Result::Timeout;
            }
            else
            {
                return Result::Error;
            }
        }

        // Move to next chunk
        currentAddress += bytesToRead;
        currentData += bytesToRead;
        remainingBytes -= bytesToRead;
    }

    return Result::Success;
}

bool M24C16_EEPROM::isReady(uint32_t timeout)
{
    // Poll the device by sending a device select code
    // If the device ACKs, it's ready. If it doesn't ACK, it's busy with a write cycle.
    // Use address 0x000 to get device address with A10=A9=A8=0
    uint8_t deviceAddr = DEVICE_ID_BASE | (m_deviceAddressOffset << 1);

    // Try to start a read operation - if device ACKs, it's ready
    // We use HAL_I2C_IsDeviceReady which sends the address and checks for ACK
    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(m_hi2c, deviceAddr, 1, timeout);

    return (status == HAL_OK);
}

bool M24C16_EEPROM::isReady(uint16_t memoryAddress, uint32_t timeout)
{
    // Poll the device using the specific device address for this memory address
    uint8_t deviceAddr = getDeviceAddress(memoryAddress);
    HAL_StatusTypeDef status = HAL_I2C_IsDeviceReady(m_hi2c, deviceAddr, 1, timeout);
    return (status == HAL_OK);
}

M24C16_EEPROM::Result M24C16_EEPROM::waitReady(uint32_t timeout)
{
    uint32_t startTime = HAL_GetTick();
    uint32_t elapsedTime = 0;

    while (elapsedTime < timeout)
    {
        if (isReady((uint32_t)10))  // Use short timeout for each check (U suffix makes it uint32_t)
        {
            return Result::Success;
        }

        elapsedTime = HAL_GetTick() - startTime;
    }

    return Result::Timeout;
}

M24C16_EEPROM::Result M24C16_EEPROM::waitReady(uint16_t memoryAddress, uint32_t timeout)
{
    // Wait for the specific device address to be ready
    uint32_t startTime = HAL_GetTick();
    uint32_t elapsedTime = 0;

    while (elapsedTime < timeout)
    {
        if (isReady(memoryAddress, 10))  // Use short timeout for each check
        {
            return Result::Success;
        }

        elapsedTime = HAL_GetTick() - startTime;
    }

    return Result::Timeout;
}
