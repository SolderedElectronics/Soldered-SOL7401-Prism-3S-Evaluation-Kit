/*
 * examples.h
 *
 *  Created on: Jan 29, 2026
 *      Author: Soldered-25
 */

#ifndef INC_EXAMPLES_H_
#define INC_EXAMPLES_H_

#include "main.h"
#include "bq27441.h"
#include "eeprom.h"
#include <cstdio>
#include "can.h"
#include "IST7400Library.h"
#include "pinMapping.h"
#include "fatfs.h"
#include "user_diskio_spi.h"
#include "bq27441.h"

// Forward declaration
class CANProtocol;

// Object for the IST7400 TCON library (defined in main.cpp)
extern IST7400 ist;

// Global CAN protocol instance (initialized in runCANExample)
extern CANProtocol* can;

// Board ID and Flash address definitions
#ifndef BOARD_ID
    #define BOARD_ID 0x0100
#endif

#ifndef FLASH_ID_START
    #define FLASH_ID_START 0x0801F800UL
#endif

void runBQ27441Example(I2C_HandleTypeDef* hi2c1);

void runEEPROMExample(I2C_HandleTypeDef* hi2c3);

void runDisplayExample(TIM_HandleTypeDef* htim15);

void runCANExample(FDCAN_HandleTypeDef* hfdcan2, TIM_HandleTypeDef* _htim15);

void runSDCardExample(void);

void runIOExample(void);

#endif /* INC_EXAMPLES_H_ */
