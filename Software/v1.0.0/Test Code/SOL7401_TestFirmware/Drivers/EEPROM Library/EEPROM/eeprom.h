#ifndef EEPROM_H
#define EEPROM_H

#include "stm32h5xx_hal.h"
#include <cstdint>
#include <cstddef>

/**
 * @brief M24C16 EEPROM Library
 *
 * This library provides read and write functions for the M24C16-W 16-Kbit (2 Kbyte) I2C EEPROM.
 *
 * Memory organization:
 * - Total size: 2048 bytes (0x000 - 0x7FF)
 * - Page size: 16 bytes
 * - Write time: max 5ms
 *
 * Device addressing:
 * - Device select code: 1010 A10 A9 A8 R/W
 * - Memory address: 11 bits (A10-A0), sent as 8-bit address byte (A7-A0)
 * - A10, A9, A8 are part of the device address
 * - A7-A0 are sent as the memory address byte
 */
class M24C16_EEPROM
{
public:
    /**
     * @brief Result enumeration for EEPROM operations
     */
    enum class Result : uint8_t
    {
        Success = 0,
        Error,
        Timeout,
        Busy,
        InvalidAddress,
        InvalidSize
    };

    /**
     * @brief Constructor
     * @param hi2c Pointer to I2C handle (e.g., &hi2c1)
     * @param deviceAddressOffset Optional offset for A10, A9, A8 bits (0-7).
     *                            Use this if you have multiple EEPROMs on the bus.
     *                            Default is 0. The actual A10, A9, A8 bits are derived
     *                            from the memory address bits 10, 9, 8.
     */
    explicit M24C16_EEPROM(I2C_HandleTypeDef* hi2c, uint8_t deviceAddressOffset = 0);

    /**
     * @brief Write a single byte to the EEPROM
     * @param address Memory address (0x000 - 0x7FF)
     * @param data Byte to write
     * @param timeout Timeout in milliseconds (default: 100ms)
     * @return Result::Success on success, error code otherwise
     */
    Result writeByte(uint16_t address, uint8_t data, uint32_t timeout = 100);

    /**
     * @brief Write multiple bytes to the EEPROM (page write)
     * @param address Starting memory address (0x000 - 0x7FF)
     * @param data Pointer to data buffer
     * @param size Number of bytes to write (max 16 bytes per page, will be split automatically)
     * @param timeout Timeout in milliseconds per operation (default: 100ms)
     * @return Result::Success on success, error code otherwise
     */
    Result write(uint16_t address, const uint8_t* data, size_t size, uint32_t timeout = 100);

    /**
     * @brief Read a single byte from the EEPROM
     * @param address Memory address (0x000 - 0x7FF)
     * @param data Pointer to store the read byte
     * @param timeout Timeout in milliseconds (default: 100ms)
     * @return Result::Success on success, error code otherwise
     */
    Result readByte(uint16_t address, uint8_t* data, uint32_t timeout = 100);

    /**
     * @brief Read multiple bytes from the EEPROM
     * @param address Starting memory address (0x000 - 0x7FF)
     * @param data Pointer to data buffer
     * @param size Number of bytes to read
     * @param timeout Timeout in milliseconds (default: 100ms)
     * @return Result::Success on success, error code otherwise
     */
    Result read(uint16_t address, uint8_t* data, size_t size, uint32_t timeout = 100);

    /**
     * @brief Check if the EEPROM is ready (not busy with internal write cycle)
     * @param timeout Timeout in milliseconds (default: 100ms)
     * @return true if ready, false if busy or error
     */
    bool isReady(uint32_t timeout = 100);

    /**
     * @brief Check if the EEPROM is ready for a specific memory address
     * @param memoryAddress The memory address to check readiness for
     * @param timeout Timeout in milliseconds (default: 100ms)
     * @return true if ready, false if busy or error
     */
    bool isReady(uint16_t memoryAddress, uint32_t timeout = 100);

    /**
     * @brief Wait for EEPROM to be ready (polling on ACK)
     * @param timeout Maximum time to wait in milliseconds (default: 10ms)
     * @return Result::Success when ready, Result::Timeout if timeout exceeded
     */
    Result waitReady(uint32_t timeout = 10);

    /**
     * @brief Wait for EEPROM to be ready for a specific memory address
     * @param memoryAddress The memory address to wait for readiness
     * @param timeout Maximum time to wait in milliseconds (default: 10ms)
     * @return Result::Success when ready, Result::Timeout if timeout exceeded
     */
    Result waitReady(uint16_t memoryAddress, uint32_t timeout = 10);

private:
    /**
     * @brief Get the I2C device address for a given memory address
     * @param memoryAddress The memory address (0x000 - 0x7FF)
     * @return I2C device address (7-bit, without R/W bit)
     */
    uint8_t getDeviceAddress(uint16_t memoryAddress) const;

    /**
     * @brief Get the memory address byte (A7-A0) for a given memory address
     * @param memoryAddress The memory address (0x000 - 0x7FF)
     * @return Memory address byte (A7-A0)
     */
    uint8_t getMemoryAddressByte(uint16_t memoryAddress) const;

    /**
     * @brief Get the page number for a given memory address
     * @param memoryAddress The memory address (0x000 - 0x7FF)
     * @return Page number
     */
    uint16_t getPageNumber(uint16_t memoryAddress) const;

    /**
     * @brief Get the offset within a page for a given memory address
     * @param memoryAddress The memory address (0x000 - 0x7FF)
     * @return Offset within page (0-15)
     */
    uint8_t getPageOffset(uint16_t memoryAddress) const;

    static constexpr uint16_t MEMORY_SIZE = 2048;      // 2 Kbyte
    static constexpr uint16_t PAGE_SIZE = 16;           // 16 bytes per page
    static constexpr uint8_t DEVICE_ID_BASE = 0xA0;    // Base device ID: 1010 000 (7-bit) shifted left by 1 for HAL
    static constexpr uint32_t WRITE_TIME_MS = 5;       // Maximum write time

    I2C_HandleTypeDef* m_hi2c;
    uint8_t m_deviceAddressOffset;  // Optional offset for A10, A9, A8 bits (0-7)
};

#endif // EEPROM_H
