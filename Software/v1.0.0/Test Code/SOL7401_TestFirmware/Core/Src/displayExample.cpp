/*
 * displayExample.cpp
 *
 *  Created on: Jan 29, 2026
 *      Author: Soldered-25
 */

#include "examples.h"
#include <cstdio>

/**
 * @brief Example demonstrating IST7400 display driver functionality
 * 
 * This example configures and initializes the IST7400 TCON (Timing Controller)
 * display driver library and draws a test pattern on an 8x8 pixel grid.
 * The IST7400 is used to drive e-paper displays with multiple parallel drivers.
 * 
 * @param htim15 Pointer to TIM15 handle used for timing/delays in the display driver
 */
void runDisplayExample(TIM_HandleTypeDef* htim15)
{
	printf("\n=== Running Display (IST7400) TEST ===\n");
	
	// Configure all GPIO pins used for driving the IST7400 TCON display driver
	// These pins control the communication and control signals for the display
	
	// SCL (Serial Clock) pin - used for SPI-like communication
	ist.configSCLPin(IST7401_SPI_SCK_NT_GPIO_Port, IST7401_SPI_SCK_NT_Pin);
	
	// SDA (Serial Data) pin - used for data transmission
	ist.configSDAPin(IST7401_SPI_DATA_NT_GPIO_Port, IST7401_SPI_DATA_NT_Pin);
	
	// LE (Latch Enable) pin - latches data into the driver
	ist.configLEPin(IST7401_LE_GPIO_Port, IST7401_LE_Pin);
	
	// COM (Common) pin - common electrode control
	ist.configCOMPin(IST7401_COMMON_GPIO_Port, IST7401_COMMON_Pin);
	
	// A0 pin - address/control line
	ist.configA0Pin(IST7401_A0_GPIO_Port, IST7401_A0_Pin);
	
	// Power enable pin - controls power to the IST7401 driver
	// false parameter means active low (power enabled when pin is LOW)
	ist.configPWRPin(POWER_EN_IST7401_GPIO_Port, POWER_EN_IST7401_Pin, false);
	
	// Reset pin - hardware reset for the driver
	ist.configRstPin(IST7401_RESET_GPIO_Port, IST7401_RESET_Pin);
	
	// Configure Chip Select (CS) pins for multiple IST7401 drivers
	// Up to 4 drivers can be daisy-chained/controlled independently
	ist.configCSPin(0, IST7401_SPI_CS1_GPIO_Port, IST7401_SPI_CS1_Pin);  // Driver 0
	ist.configCSPin(1, IST7401_SPI_CS2_GPIO_Port, IST7401_SPI_CS2_Pin);  // Driver 1
	ist.configCSPin(2, IST7401_SPI_CS3_GPIO_Port, IST7401_SPI_CS3_Pin);  // Driver 2
	ist.configCSPin(3, IST7401_SPI_CS4_GPIO_Port, IST7401_SPI_CS4_Pin);  // Driver 3
	
	// Busy pin - indicates when the driver is busy processing commands
	ist.configBusyNPin(IST7401_BUSY_GPIO_Port, IST7401_BUSY_Pin);

	printf("Configuring IST7400 display driver...\n");
	
	// Initialize the IST7400 library
	// NUM_OF_PARALLEL_LINES (4) specifies how many parallel driver lines are used
	// htim15 is used for timing-critical delays in the driver
	if (!ist.init(NUM_OF_PARALLEL_LINES, htim15))
	{
		printf("ERROR: IST7400 Library initialization failed!\n");
		printf("  Check hardware connections and power supply.\n");
		printf("Display: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
	}

	printf("Setting pin mapping configuration...\n");
	
	// Configure the pin mapping which defines how display segments map to driver outputs
	// pinMappingDefine contains the mapping configuration (defined in pinMapping.h)
	// The second parameter (1) specifies the number of connectors
	if (!ist.configPinMaping(pinMappingDefine, 1))
	{
		printf("ERROR: Pin mapping configuration failed!\n");
		printf("  Check pinMapping.h configuration.\n");
		printf("Display: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
	}

	printf("Drawing test pattern on 8x8 grid...\n");
	
	// Draw a test pattern on an 8x8 pixel grid
	// This demonstrates basic pixel drawing functionality
	int i = 0;
	for(int y = 0; y < 8; y++)
	{
		for(int x = 0; x < 8; x++)
		{
			// Draw pixel at position (x, y) with color i%10 and delay 0
			// i%10 cycles through colors 0-9, creating a gradient pattern
			ist.drawPixel(x, y, i % 10, 0);
			i++;
		}
	}

	printf("Updating display...\n");
	
	// Update the display to show the drawn pixels
	// false parameter means don't keep power on after display update
	// (allows the display to enter low-power mode)
	ist.display(false);
	
	printf("Is the display showing the test pattern correctly?\n");
	printf("Send 'A' if yes, any other character if no:\n");
	
	// Read response using scanf
	char response = 0;
	if (scanf("%c", &response) == 1)
	{
		if (response == 'A' || response == 'a')
		{
			printf("Display: OK\n");
		}
		else
		{
			// Send 'B' over UART to indicate failure
			printf("Display: FAIL\n");
			// Enter infinite loop on failure
			while(1)
			{
				HAL_Delay(1000);
			}
		}
	}
	else
	{
		// No input received - send 'B' over UART
		printf("Display: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
	}

	printf("=== Display Example Completed ===\n\n");
}
