
/*
 * This file is part of the Arducam SPI Camera project.
 *
 * Copyright 2021 Arducam Technology co., Ltd. All Rights Reserved.
 *
 * This work is licensed under the MIT license, see the file LICENSE for details.
 *
 */

#ifndef __STM32HAL_H
#define __STM32HAL_H

#include "stm32f4xx_hal.h"
#include "main.h"

// Reference your SPI1 handle
extern SPI_HandleTypeDef hspi1;

// Custom SPI transfer function prototype (to be defined in spi.c)
uint8_t SPI1_Transfer(uint8_t data);

// Map Arducam macros directly to STM32 HAL functions
#define arducamSpiBegin()             // Initialization is already handled by CubeMX
#define arducamSpiTransfer(val)       SPI1_Transfer(val)
#define arducamSpiCsPinHigh(pin)      HAL_GPIO_WritePin(CAM_CS_GPIO_Port, CAM_CS_Pin, GPIO_PIN_SET)
#define arducamSpiCsPinLow(pin)       HAL_GPIO_WritePin(CAM_CS_GPIO_Port, CAM_CS_Pin, GPIO_PIN_RESET)
#define arducamCsOutputMode(pin)      // Pin mode is already set to Output in CubeMX
#define arducamDelayMs(val)           HAL_Delay(val)
#define arducamDelayUs(val)           HAL_Delay(1) // Fallback to 1ms since HAL lacks native microsecond delays
#endif /*__STM32HAL_H*/
