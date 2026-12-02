/*
 * bq27441Example.cpp
 *
 * Created on: Jan 29, 2026
 * Author: Josip Šimun Kuči
 */
#include "examples.h"

/**
 * @brief Example demonstrating BQ27441 fuel gauge (battery monitor) functionality
 * 
 * This example initializes the BQ27441 fuel gauge IC and reads battery parameters
 * including voltage, current, and remaining capacity. The BQ27441 communicates
 * via I2C and provides accurate battery monitoring for Li-Ion/Li-Po batteries.
 * 
 * @param hi2c1 Pointer to I2C handle for communication with the fuel gauge
 */
void runBQ27441Example(I2C_HandleTypeDef* hi2c1)
{
	printf("\n=== Running BQ27441 Fuel Gauge and BQ25306 Charger Example ===\n");
	
	// Initialize the BQ27441 fuel gauge with I2C handle and device address (0x55)
	// The BQ27441 has a fixed I2C address of 0x55
	BQ27441 fuelGauge(hi2c1, 0x55);
	
	// Attempt to initialize the fuel gauge IC
	// This sets up the device and configures it for battery monitoring
	if (fuelGauge.init()) 
	{
		// Read battery voltage in millivolts (mV)
		// This gives the current voltage of the battery pack
		uint16_t voltage = fuelGauge.readVoltage();

		// Read battery current in milliamps (mA)
		// Using average current measurement for more stable readings
		// Positive values indicate charging, negative values indicate discharging
		int16_t current = fuelGauge.readCurrent(BQ27441::CurrentMeasure::Avg);

		// Read remaining battery capacity in mAh
		// This indicates how much charge is left in the battery
		uint16_t capacity = fuelGauge.readCapacity(BQ27441::CapacityMeasure::Remain);

		// Print all the battery parameters
		printf("Battery Status:\n");
		printf("Voltage: %d mV\n", voltage);
		printf("Current: %d mA\n", current);
		printf("Remaining Capacity: %d mAh\n", capacity);

		if(current == 0)
		{
			printf("Charger: FAIL\n");
			// Enter infinite loop on failure
			while(1)
			{
				HAL_Delay(1000);
			}
		}
	}
	else
	{
		// Initialization failed - the device may not be present or I2C communication failed
		printf("ERROR: Fuel gauge initialization failed!\n");
		printf("Fuel gauge: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
	}
	
	printf("Fuel gauge and charger: OK\n");

	printf("=== BQ27441 Fuel Gauge and BQ25306 Charger Test Completed ===\n\n");
}





