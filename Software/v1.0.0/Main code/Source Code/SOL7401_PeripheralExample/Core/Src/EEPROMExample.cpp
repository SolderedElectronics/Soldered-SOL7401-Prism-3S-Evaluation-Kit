/*
 * EEPROMExample.cpp
 *
 *  Created on: Jul 8, 2026
 *      Author: Soldered
 */

#include "examples.h"
#include <cstring>

/**
 * @brief Example demonstrating M24C16 EEPROM read/write functionality
 *
 * This example demonstrates how to write data to and read data from an M24C16
 * EEPROM chip. The M24C16 is a 16 Kbit (2 KB) EEPROM that communicates via I2C.
 * First it writes and verifies a single byte, then it writes a multi-byte
 * message using page writes, reads it back and verifies the content.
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
		printf("ERROR: Single-byte write failed!\n");
		printf("Check the I2C connections to the EEPROM.\n");
		return;
	}

	// Wait until the EEPROM finishes its internal write cycle
	// The M24C16 needs up to 5 ms after each write before it responds again
	eeprom.waitReady(memoryAddress, 20);
	HAL_Delay(10);

	uint8_t readData;
	printf("Reading byte from EEPROM address 0x%04X...\n", memoryAddress);

	if (eeprom.readByte(memoryAddress, &readData) != M24C16_EEPROM::Result::Success)
	{
		printf("ERROR: Single-byte read failed!\n");
		return;
	}

	printf("  Written: 0x%02X, Read: 0x%02X - %s\n",
	       data, readData, (data == readData) ? "SUCCESS" : "MISMATCH");

	// --- Multi-byte write/read test ---
	// The write() function automatically splits the data across the
	// EEPROM's 16-byte pages, so any length and start address work
	const char message[] = "Hello from the M24C16 EEPROM!";
	const uint16_t messageAddress = 0x0200;

	printf("Writing string \"%s\" to address 0x%04X...\n", message, messageAddress);

	if (eeprom.write(messageAddress, (const uint8_t*)message, sizeof(message)) != M24C16_EEPROM::Result::Success)
	{
		printf("ERROR: Multi-byte write failed!\n");
		return;
	}

	// Wait for the last page write cycle to complete
	eeprom.waitReady(messageAddress, 20);
	HAL_Delay(10);

	char readBuffer[sizeof(message)];
	memset(readBuffer, 0, sizeof(readBuffer));

	printf("Reading string back from address 0x%04X...\n", messageAddress);

	if (eeprom.read(messageAddress, (uint8_t*)readBuffer, sizeof(readBuffer)) != M24C16_EEPROM::Result::Success)
	{
		printf("ERROR: Multi-byte read failed!\n");
		return;
	}

	printf("  Read back: \"%s\"\n", readBuffer);

	if (strcmp(message, readBuffer) == 0)
	{
		printf("  Comparison successful! Data matches perfectly.\n");
	}
	else
	{
		printf("  Comparison failed! Data mismatch detected.\n");
		return;
	}

	printf("=== EEPROM Example Completed ===\n\n");
}
