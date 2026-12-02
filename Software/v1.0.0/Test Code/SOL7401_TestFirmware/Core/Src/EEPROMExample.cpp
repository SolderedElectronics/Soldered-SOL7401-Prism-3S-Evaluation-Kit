/*
 * EEPROMExample.cpp
 *
 *  Created on: Jan 29, 2026
 *      Author: Soldered-25
 */

#include "examples.h"

/**
 * @brief Example demonstrating M24C16 EEPROM read/write functionality
 *
 * This example demonstrates how to write data to and read data from an M24C16
 * EEPROM chip. The M24C16 is a 16 Kbit (2 KB) EEPROM that communicates via I2C.
 * First it writes and verifies a single byte, then it writes to every memory
 * location, reads back and verifies, and prints whether the full test was valid.
 *
 * @param hi2c3 Pointer to I2C handle for communication with the EEPROM
 */
void runEEPROMExample(I2C_HandleTypeDef* hi2c3)
{
	printf("\n=== Running EEPROM (M24C16) Example ===\n");

	// Create EEPROM object with I2C handle
	M24C16_EEPROM eeprom(hi2c3);

	// Enable power to the EEPROM module
	HAL_GPIO_WritePin(POWER_EN_EEPROM_GPIO_Port, POWER_EN_EEPROM_Pin, GPIO_PIN_SET);

	// Wait for power to stabilize and EEPROM to be ready
	HAL_Delay(100);

	// --- Single-byte write/read test ---
	uint8_t data = 0x45;
	uint16_t memoryAddress = 0x0100;

	printf("Writing byte 0x%02X to EEPROM address 0x%04X...\n", data, memoryAddress);

	if (eeprom.writeByte(memoryAddress, data) != M24C16_EEPROM::Result::Success)
	{
		printf("  Single-byte write FAILED.\n");
	}
	else
	{
		eeprom.waitReady(memoryAddress, 20);
		HAL_Delay(10);
	}

	uint8_t readData;
	printf("Reading byte from EEPROM address 0x%04X...\n", memoryAddress);

	if (eeprom.readByte(memoryAddress, &readData) != M24C16_EEPROM::Result::Success)
	{
		printf("EEPROM: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
	}
	else
	{
		printf("  Written: 0x%02X, Read: 0x%02X - %s\n",
		       data, readData, (data == readData) ? "SUCCESS" : "MISMATCH");
	}

	// --- Full EEPROM write: every byte ---
	printf("Writing to every EEPROM address (0x0000 - 0x%04X)...\n",
	       (unsigned)(2048-1));

	bool writeOk = true;
	for (uint16_t addr = 0; addr < 2048; addr++)
	{
		uint8_t value = (uint8_t)(addr & 0xFF);
		if (eeprom.writeByte(addr, value) != M24C16_EEPROM::Result::Success)
		{
			printf("  Write failed at 0x%04X\n", (unsigned)addr);
			writeOk = false;
			break;
		}
		if (eeprom.waitReady(addr, 20) != M24C16_EEPROM::Result::Success)
			HAL_Delay(6);
	}

	if (!writeOk)
	{
		printf("EEPROM: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
	}

	printf("Full EEPROM write done. Checking every byte...\n");

	// --- Full EEPROM read and verify ---
	bool valid = true;

	for (uint16_t addr = 0; addr < 2048; addr++)
	{
		uint8_t value = 0;
		if (eeprom.readByte(addr, &value) != M24C16_EEPROM::Result::Success)
		{
			printf("  Read failed at 0x%04X\n", (unsigned)addr);
			valid = false;
			break;
		}
		uint8_t expected = (uint8_t)(addr & 0xFF);
		if (value != expected)
		{
			valid = false;
			break;
		}
	}

	if (valid)
	{
		printf("EEPROM: OK\n");
	}
	else
	{
		printf("EEPROM: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
	}

	printf("=== EEPROM Example Completed ===\n\n");
}
