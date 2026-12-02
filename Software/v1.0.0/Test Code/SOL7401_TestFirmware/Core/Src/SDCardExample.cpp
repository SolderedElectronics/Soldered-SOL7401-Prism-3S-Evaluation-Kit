/*
 * SDCardExample.cpp
 *
 *  Created on: Jan 29, 2026
 *      Author: Soldered-25
 */

#include "examples.h"
#include <cstring>

/**
 * @brief Example demonstrating microSD card read/write functionality using FatFS
 * 
 * This example demonstrates how to:
 * - Initialize and mount a microSD card using the FatFS file system
 * - Read card information (capacity, serial number, manufacture date)
 * - Write text data to a file on the SD card
 * - Read the data back and verify it matches
 * 
 * The example uses the FatFS library which provides a standard file system
 * interface for SD cards. Communication with the SD card is done via SPI.
 */
void runSDCardExample(void)
{
	printf("\n=== Running SD Card Test ===\n");
	
	// Enable power to the microSD card module
	// This ensures the SD card has power before attempting communication
	HAL_GPIO_WritePin(POWER_EN_MICROSD_GPIO_Port, POWER_EN_MICROSD_Pin, GPIO_PIN_SET);
	
	// Wait for power to stabilize and SD card to initialize
	// SD cards need a short delay after power-on before they're ready
	HAL_Delay(100);

	printf("Initializing FatFS file system...\n");
	
	// Initialize the FatFS library
	// This sets up the low-level disk I/O functions for SPI communication
	MX_FATFS_Init();

	// File system and file handles for FatFS operations
	FATFS FatFs;      // File system object (one per logical drive)
	FIL filWrite;     // File object for writing
	FIL filRead;      // File object for reading
	FRESULT fres;     // Result code from FatFS operations

	printf("Mounting microSD card...\n");
	
	// Mount the file system
	// Empty string "" means default drive (drive 0)
	// Second parameter (1) forces a mount even if already mounted
	fres = f_mount(&FatFs, "", 1);
	if (fres != FR_OK)
	{
		printf("ERROR: microSD card mount failed (error code: %d)\n", fres);
		printf("  Check SD card insertion and SPI connections.\n");
		printf("SDCard: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
		return;
	}

	printf("microSD card mounted successfully!\n");

	// Buffer to store card information registers (CSD, CID)
	// SD cards have several internal registers that contain card-specific information
	uint8_t cardDataBuffer[16];

	printf("\n[INFO] Reading SD Card Information:\n");

	// Read CSD (Card Specific Data) register using SD command 9
	// CSD contains card capacity, block size, and other card-specific parameters
	user_send_cmd(9, 0);
	if (user_rcvr_datablock(cardDataBuffer, 16) == 1)
	{
		// Extract card capacity from CSD register
		// The capacity is encoded in specific bits of the CSD register
		// For SDSC (Standard Capacity) cards, capacity = (C_SIZE + 1) * 512 KB
		uint32_t c_size = ((cardDataBuffer[6] & 0x03) << 10) | 
		                  (cardDataBuffer[7] << 2) | 
		                  ((cardDataBuffer[8] & 0xC0) >> 6);
		uint32_t capacity = (c_size + 1) * 512; // Capacity in KB

		printf("  Card Size: %lu MB\n", capacity / 1024);
	}

	// Read CID (Card Identification) register using SD command 10
	// CID contains manufacturer ID, product name, serial number, and manufacture date
	user_send_cmd(10, 0);
	if (user_rcvr_datablock(cardDataBuffer, 16) == 1)
	{
		// Extract Serial Number from CID register bytes 9-12
		// Serial number is a 32-bit value unique to each card
		uint32_t serial_number = ((uint32_t)cardDataBuffer[9] << 24) | 
		                        ((uint32_t)cardDataBuffer[10] << 16) |
		                        ((uint32_t)cardDataBuffer[11] << 8) | 
		                        (uint32_t)cardDataBuffer[12];

		// Extract Production Date from CID register
		// Manufacture date is encoded in bytes 13-14
		// Year: bits in byte 13-14, offset by 2000
		// Month: lower 4 bits of byte 14
		uint16_t mfg_year = 2000 + ((cardDataBuffer[13] & 0x0F) << 4) + 
		                   (cardDataBuffer[14] >> 4);
		uint8_t mfg_month = cardDataBuffer[14] & 0x0F;

		printf("  Serial Number: %lu\n", serial_number);
		printf("  Manufacture Date: %02d-%04d\n", mfg_month, mfg_year);
	}

	// Test file name - file will be created in the root directory of the SD card
	const char filename[] = "testFile.txt";

	// Test message to write and read back
	// This is a readable text string that will be written to the file
	const char testMessage[] = "Hello! This is a writing and reading test.";
	const size_t messageLength = strlen(testMessage);

	// Buffer for reading back the data from the file
	// Size is 101 to accommodate the message plus null terminator
	char readBuffer[101];
	memset(readBuffer, 0, sizeof(readBuffer));

	// ========== WRITE TEST ==========
	printf("\n[TEST] Writing to file: %s\n", filename);
	
	// Open file for writing
	// FA_WRITE: Open for write access
	// FA_READ: Also allow read access
	// FA_CREATE_ALWAYS: Create new file or overwrite existing one
	fres = f_open(&filWrite, filename, FA_WRITE | FA_READ | FA_CREATE_ALWAYS);
	if (fres == FR_OK)
	{
		unsigned int bytesWritten = 0;
		
		// Write the test message to the file
		// Parameters: file object, data buffer, number of bytes, pointer to bytes written
		fres = f_write(&filWrite, testMessage, messageLength, &bytesWritten);
		
		if (fres == FR_OK && bytesWritten == messageLength)
		{
			printf("  Successfully wrote %u bytes\n", bytesWritten);
			printf("  Written text: \"%s\"\n", testMessage);
		}
		else
		{
			printf("  Write failed or incomplete (error: %d, written: %u/%zu)\n",
			       fres, bytesWritten, messageLength);
			f_close(&filWrite);
			f_mount(0, "", 0);
			printf("SDCard: FAIL\n");
			// Enter infinite loop on failure
			while(1)
			{
				HAL_Delay(1000);
			}
			return;
		}

		// Sync the file to ensure data is written to the SD card
		// This flushes any cached data to the physical media
		f_sync(&filWrite);
		
		// Close the file
		f_close(&filWrite);

		// Small delay to ensure file system operations are complete
		// SD cards have internal write buffers that need time to flush
		HAL_Delay(100);

		// ========== READ TEST ==========
		printf("\n[TEST] Reading from file: %s\n", filename);
		
		// Open file for reading
		fres = f_open(&filRead, filename, FA_READ);
		if (fres != FR_OK)
		{
			printf("Failed to open file for reading (error code: %d)\n", fres);
			f_mount(0, "", 0);
			printf("SDCard: FAIL\n");
			// Enter infinite loop on failure
			while(1)
			{
				HAL_Delay(1000);
			}
			return;
		}
		
		// Seek to the beginning of the file
		// This ensures we read from the start, not from where we left off
		f_lseek(&filRead, 0);

		unsigned int bytesRead = 0;
		
		// Read data from the file
		// Read up to sizeof(readBuffer)-1 bytes to leave room for null terminator
		fres = f_read(&filRead, readBuffer, sizeof(readBuffer) - 1, &bytesRead);

		if (fres != FR_OK)
		{
			printf("Read operation failed (error code: %d)\n", fres);
			f_close(&filRead);
			f_mount(0, "", 0);
			printf("SDCard: FAIL\n");
			// Enter infinite loop on failure
			while(1)
			{
				HAL_Delay(1000);
			}
			return;
		}
		
		// Null terminate the string for safe string operations
		readBuffer[bytesRead] = '\0';
		
		printf("  ✓ Successfully read %u bytes\n", bytesRead);
		printf("  Read text: \"%s\"\n", readBuffer);

		// Close the file
		f_close(&filRead);

		// ========== VERIFICATION TEST ==========
		printf("\n[TEST] Comparing written and read data:\n");
		
		// Compare the original message with what was read back
		// strcmp returns 0 if strings are identical
		if (strcmp(testMessage, readBuffer) != 0)
		{
			printf("  Comparison failed! Data mismatch detected.\n");
			printf("  Expected: \"%s\"\n", testMessage);
			printf("  Got:      \"%s\"\n", readBuffer);
			f_mount(0, "", 0);
			printf("SDCard: FAIL\n");
			// Enter infinite loop on failure
			while(1)
			{
				HAL_Delay(1000);
			}
			return;
		}
		
		printf("  Comparison successful! Data matches perfectly.\n");
		printf("  SD Card read/write test PASSED!\n");
	}
	else
	{
		printf("Failed to open/create file (error code: %d)\n", fres);
		printf("Check SD card format and available space.\n");
		f_mount(0, "", 0);
		printf("SDCard: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
		return;
	}

	// Unmount the file system
	// This ensures all cached data is written and the file system is properly closed
	f_mount(0, "", 0);
	
	printf("\n=== SD Card Test Completed ===\n");
	printf("SDCard: OK\n");
}
