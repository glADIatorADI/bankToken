/*
 * keypad.h
 *
 *  Created on: 13-Oct-2026
 *      Author: Aditya
 */

#ifndef KEYPAD_H
#define KEYPAD_H
#include "stm32f4xx_hal.h"

#define PCF8574_ADDR 0x40

void Keypad_Init(I2C_HandleTypeDef *hi2c);
char Keypad_GetKey(void);

#endif /* KEYPAD_H */
