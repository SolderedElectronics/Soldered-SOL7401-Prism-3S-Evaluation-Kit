/* USER CODE BEGIN Header */
/**
  ******************************************************************************
  * @file           : main.h
  * @brief          : Header for main.c file.
  *                   This file contains the common defines of the application.
  ******************************************************************************
  * @attention
  *
  * Copyright (c) 2026 STMicroelectronics.
  * All rights reserved.
  *
  * This software is licensed under terms that can be found in the LICENSE file
  * in the root directory of this software component.
  * If no LICENSE file comes with this software, it is provided AS-IS.
  *
  ******************************************************************************
  */
/* USER CODE END Header */

/* Define to prevent recursive inclusion -------------------------------------*/
#ifndef __MAIN_H
#define __MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

/* Includes ------------------------------------------------------------------*/
#include "stm32h5xx_hal.h"

/* Private includes ----------------------------------------------------------*/
/* USER CODE BEGIN Includes */

/* USER CODE END Includes */

/* Exported types ------------------------------------------------------------*/
/* USER CODE BEGIN ET */

/* USER CODE END ET */

/* Exported constants --------------------------------------------------------*/
/* USER CODE BEGIN EC */

/* USER CODE END EC */

/* Exported macro ------------------------------------------------------------*/
/* USER CODE BEGIN EM */

/* USER CODE END EM */

/* Exported functions prototypes ---------------------------------------------*/
void Error_Handler(void);

/* USER CODE BEGIN EFP */

/* USER CODE END EFP */

/* Private defines -----------------------------------------------------------*/
#define DEBUG_LED1_Pin GPIO_PIN_0
#define DEBUG_LED1_GPIO_Port GPIOC
#define MICROSD_SPI_MOSI_Pin GPIO_PIN_1
#define MICROSD_SPI_MOSI_GPIO_Port GPIOC
#define MICROSD_SPI_MISO_Pin GPIO_PIN_2
#define MICROSD_SPI_MISO_GPIO_Port GPIOC
#define DEBUG_LED2_Pin GPIO_PIN_3
#define DEBUG_LED2_GPIO_Port GPIOC
#define DEBUG_TX_Pin GPIO_PIN_2
#define DEBUG_TX_GPIO_Port GPIOA
#define DEBUG_RX_Pin GPIO_PIN_3
#define DEBUG_RX_GPIO_Port GPIOA
#define GPIO_MASTER_SLAVE_Pin GPIO_PIN_4
#define GPIO_MASTER_SLAVE_GPIO_Port GPIOA
#define IST7401_SPI_SCK_NT_Pin GPIO_PIN_5
#define IST7401_SPI_SCK_NT_GPIO_Port GPIOA
#define IST7401_SPI_DATA_NT_Pin GPIO_PIN_7
#define IST7401_SPI_DATA_NT_GPIO_Port GPIOA
#define POWER_EN_IST7401_Pin GPIO_PIN_4
#define POWER_EN_IST7401_GPIO_Port GPIOC
#define POWER_EN_EEPROM_Pin GPIO_PIN_5
#define POWER_EN_EEPROM_GPIO_Port GPIOC
#define POWER_EN_CAN_Pin GPIO_PIN_0
#define POWER_EN_CAN_GPIO_Port GPIOB
#define POWER_EN_MICROSD_Pin GPIO_PIN_1
#define POWER_EN_MICROSD_GPIO_Port GPIOB
#define MICROSD_SPI_SCK_Pin GPIO_PIN_2
#define MICROSD_SPI_SCK_GPIO_Port GPIOB
#define GPIO_SYNC_STM_Pin GPIO_PIN_10
#define GPIO_SYNC_STM_GPIO_Port GPIOB
#define IST7401_RESET_Pin GPIO_PIN_14
#define IST7401_RESET_GPIO_Port GPIOB
#define IST7401_BUSY_Pin GPIO_PIN_15
#define IST7401_BUSY_GPIO_Port GPIOB
#define IST7401_SPI_CS1_Pin GPIO_PIN_6
#define IST7401_SPI_CS1_GPIO_Port GPIOC
#define IST7401_SPI_CS2_Pin GPIO_PIN_7
#define IST7401_SPI_CS2_GPIO_Port GPIOC
#define IST7401_SPI_CS3_Pin GPIO_PIN_8
#define IST7401_SPI_CS3_GPIO_Port GPIOC
#define I2C3_EEPROM_SDA_Pin GPIO_PIN_9
#define I2C3_EEPROM_SDA_GPIO_Port GPIOC
#define I2C3_EEPROM_SCL_Pin GPIO_PIN_8
#define I2C3_EEPROM_SCL_GPIO_Port GPIOA
#define USB_UART_TX_Pin GPIO_PIN_9
#define USB_UART_TX_GPIO_Port GPIOA
#define USB_UART_RX_Pin GPIO_PIN_10
#define USB_UART_RX_GPIO_Port GPIOA
#define MICROSD_SPI_CS_Pin GPIO_PIN_11
#define MICROSD_SPI_CS_GPIO_Port GPIOA
#define IST7401_SPI_CS4_Pin GPIO_PIN_12
#define IST7401_SPI_CS4_GPIO_Port GPIOA
#define IST7401_COMMON_Pin GPIO_PIN_10
#define IST7401_COMMON_GPIO_Port GPIOC
#define IST7401_A0_Pin GPIO_PIN_11
#define IST7401_A0_GPIO_Port GPIOC
#define IST7401_LE_Pin GPIO_PIN_12
#define IST7401_LE_GPIO_Port GPIOC
#define FUEL_GAUGE_INT_Pin GPIO_PIN_2
#define FUEL_GAUGE_INT_GPIO_Port GPIOD
#define DEBUG_BTN1_Pin GPIO_PIN_4
#define DEBUG_BTN1_GPIO_Port GPIOB
#define DEBUG_BTN2_Pin GPIO_PIN_5
#define DEBUG_BTN2_GPIO_Port GPIOB
#define PERIPH_I2C_SCL_Pin GPIO_PIN_6
#define PERIPH_I2C_SCL_GPIO_Port GPIOB
#define PERIPH_I2C_SDA_Pin GPIO_PIN_7
#define PERIPH_I2C_SDA_GPIO_Port GPIOB

/* USER CODE BEGIN Private defines */
#define SD_SPI_HANDLE hspi2
/* USER CODE END Private defines */

#ifdef __cplusplus
}
#endif

#endif /* __MAIN_H */
