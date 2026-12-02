/*
 * examples.h
 *
 *  Created on: Jul 8, 2026
 *      Author: Soldered
 *
 *  Declarations for the peripheral examples demonstrated in this project:
 *  - BQ27441 fuel gauge (battery monitor) on I2C1
 *  - M24C16 EEPROM on I2C3
 *  - MicroSD card adapter on SPI2 (via FatFS)
 */

#ifndef INC_EXAMPLES_H_
#define INC_EXAMPLES_H_

#include "main.h"
#include "bq27441.h"
#include "eeprom.h"
#include "fatfs.h"
#include "user_diskio_spi.h"
#include <cstdio>

void runBQ27441Example(I2C_HandleTypeDef* hi2c1);

void runEEPROMExample(I2C_HandleTypeDef* hi2c3);

void runSDCardExample(void);

#endif /* INC_EXAMPLES_H_ */
