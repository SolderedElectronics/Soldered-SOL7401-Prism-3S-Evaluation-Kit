/*
 * IOExample.cpp
 *
 *  Created on: Feb 2, 2026
 *      Author: Soldered-25
 */
#include "examples.h"
#include <cstdio>

/**
 * @brief Test DEBUG_BUTTON1 and DEBUG_BUTTON2 with timeout
 * 
 * Waits for both buttons to be pressed within a 10 second timeout period.
 * 
 * @return true if both buttons were pressed within timeout, false otherwise
 */
bool testDebugButtons()
{
    printf("\n=== Testing DEBUG_BUTTON1 and DEBUG_BUTTON2 ===\n");
    printf("Please press both buttons within 30 seconds...\n");
    
    uint32_t startTime = HAL_GetTick();
    const uint32_t timeoutMs = 30000; // 30 seconds
    bool button1Pressed = false;
    bool button2Pressed = false;
    
    // Read initial button states
    GPIO_PinState btn1Initial = HAL_GPIO_ReadPin(DEBUG_BTN1_GPIO_Port, DEBUG_BTN1_Pin);
    GPIO_PinState btn2Initial = HAL_GPIO_ReadPin(DEBUG_BTN2_GPIO_Port, DEBUG_BTN2_Pin);
    
    // Wait for both buttons to be pressed or timeout
    while ((HAL_GetTick() - startTime) < timeoutMs)
    {
        GPIO_PinState btn1State = HAL_GPIO_ReadPin(DEBUG_BTN1_GPIO_Port, DEBUG_BTN1_Pin);
        GPIO_PinState btn2State = HAL_GPIO_ReadPin(DEBUG_BTN2_GPIO_Port, DEBUG_BTN2_Pin);
        

        // Check if button states changed from initial state (pressed)
        if (btn1State != btn1Initial && button1Pressed == false)
        {
            button1Pressed = true;
            printf("DEBUG_BUTTON1 pressed!\n");
        }
        
        if (btn2State != btn2Initial && button2Pressed == false)
        {
            button2Pressed = true;
            printf("DEBUG_BUTTON2 pressed!\n");
        }
        
        if (button1Pressed && button2Pressed)
        {
            printf("DEBUG_BUTTON: OK\n");
            return true;
        }
        
        HAL_Delay(10); // Small delay to avoid excessive CPU usage
    }
    
    printf("DEBUG_BUTTON: FAIL\n");
    // Enter infinite loop on failure
    while(1)
    {
        HAL_Delay(1000);
    }
    return false;
}

/**
 * @brief Test DEBUG_LED1 and DEBUG_LED2 with visual confirmation
 * 
 * Blinks both LEDs and waits for UART confirmation ('A' for success).
 * 
 * @return true if 'A' received, false otherwise
 */
bool testDebugLEDs()
{
    printf("\n=== Testing DEBUG_LED1 and DEBUG_LED2 ===\n");
    printf("Are both LEDs Turned on?\n");
    
    // Start blinking LEDs for visual test
    // Note: scanf is blocking, so LEDs will continue blinking until input is received
    char response = 0;
    getchar();
    
	HAL_GPIO_WritePin(DEBUG_LED1_GPIO_Port, DEBUG_LED1_Pin, GPIO_PIN_SET);
	HAL_GPIO_WritePin(DEBUG_LED2_GPIO_Port, DEBUG_LED2_Pin, GPIO_PIN_SET);
    // Since scanf blocks, we'll blink for a short period before calling scanf
    // The user can send input at any time

    scanf("%c", &response);


	// Turn off LEDs
	HAL_GPIO_WritePin(DEBUG_LED1_GPIO_Port, DEBUG_LED1_Pin, GPIO_PIN_RESET);
	HAL_GPIO_WritePin(DEBUG_LED2_GPIO_Port, DEBUG_LED2_Pin, GPIO_PIN_RESET);

	if (response == 'A' || response == 'a')
	{
		printf("DEBUG_LED: OK\n");
		return true;
	}
	else
	{
		printf("DEBUG_LED: FAIL\n");
		// Enter infinite loop on failure
		while(1)
		{
			HAL_Delay(1000);
		}
		return false;
	}

}

/**
 * @brief Test MASTER_SLAVE pin state change detection
 * 
 * Waits for the MASTER_SLAVE pin state to change within a 10 second timeout.
 * 
 * @return true if state change detected, false otherwise
 */
bool testMasterSlavePin()
{
    printf("\n=== Testing MASTER_SLAVE Pin ===\n");
    printf("Please change the state of the MASTER_SLAVE pin within 30 seconds...\n");
    
    uint32_t startTime = HAL_GetTick();
    const uint32_t timeoutMs = 30000; // 30 seconds
    
    // Read initial pin state
    GPIO_PinState initialState = HAL_GPIO_ReadPin(GPIO_MASTER_SLAVE_GPIO_Port, GPIO_MASTER_SLAVE_Pin);
    printf("Initial MASTER_SLAVE pin state: %s\n", 
           (initialState == GPIO_PIN_SET) ? "HIGH" : "LOW");
    
    // Wait for state change or timeout
    while ((HAL_GetTick() - startTime) < timeoutMs)
    {
        GPIO_PinState currentState = HAL_GPIO_ReadPin(GPIO_MASTER_SLAVE_GPIO_Port, GPIO_MASTER_SLAVE_Pin);
        
        if (currentState != initialState)
        {
            printf("MASTER_SLAVE: OK\n");
            return true;
        }
        
        HAL_Delay(10); // Small delay to avoid excessive CPU usage
    }
    
    printf("MASTER_SLAVE: FAIL\n");
    // Enter infinite loop on failure
    while(1)
    {
        HAL_Delay(1000);
    }
    return false;
}

/**
 * @brief Run all IO tests
 * 
 * Executes button tests, LED tests, and MASTER_SLAVE pin test.
 */
void runIOExample()
{
    printf("\n\n");
    printf("========================================\n");
    printf("=== IO Example Test Suite ===\n");
    printf("========================================\n");
    
    // Test DEBUG_BUTTON1 and DEBUG_BUTTON2
    testDebugButtons();
    
    // Test DEBUG_LED1 and DEBUG_LED2
    testDebugLEDs();
    
    // Test MASTER_SLAVE pin
    testMasterSlavePin();
}
