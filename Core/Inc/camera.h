/*
 * camera.h
 *
 *  Created on: 14-Oct-2026
 *      Author: Aditya
 */

#ifndef INC_CAMERA_H_
#define INC_CAMERA_H_

#include "stm32f4xx_hal.h"
#include "main.h"

// Function Prototypes
void Camera_Init(SPI_HandleTypeDef *hspi);
void Camera_CaptureFace(uint8_t *image_buffer);

#endif /* INC_CAMERA_H_ */
