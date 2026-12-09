/*
 * camera.c
 *
 *  Created on: 14-Oct-2026
 *      Author: Aditya
 */

#include "camera.h"
#include "iwdg.h"
#include "ArducamCamera.h" // Added the Arducam SDK header
#include <stdio.h>

static SPI_HandleTypeDef *cam_spi;
ArducamCamera myCam; // Create the global camera object

// --- Hardware Control Macros ---
#define CAM_CS_LOW()    HAL_GPIO_WritePin(CAM_CS_GPIO_Port, CAM_CS_Pin, GPIO_PIN_RESET)
#define CAM_CS_HIGH()   HAL_GPIO_WritePin(CAM_CS_GPIO_Port, CAM_CS_Pin, GPIO_PIN_SET)

void Camera_Init(SPI_HandleTypeDef *hspi) {
    cam_spi = hspi;

    // 1. Immediately pull CS HIGH to release the SPI1 bus for the LCD
    CAM_CS_HIGH();

    printf("[CAM] Initializing Arducam Mega 3MP...\r\n");

    // 2. Instantiate and begin the camera using the Arducam SDK
    // (Assuming CAM_CS_Pin resolves to the integer pin number expected by the SDK)
    myCam = createArducamCamera(CAM_CS_Pin);
    begin(&myCam);

    printf("[CAM] Camera Initialized.\r\n");
}

void Camera_CaptureFace(uint8_t *image_buffer) {
    printf("[CAM] Discarding 2 frames for Auto-Exposure adjustment...\r\n");

    // 1. The Auto-Exposure Settle Loop
    for (int i = 0; i < 2; i++) {
        HAL_IWDG_Refresh(&hiwdg); // Pet the watchdog before each dummy frame
        takePicture(&myCam, CAM_IMAGE_MODE_128X128, CAM_IMAGE_PIX_FMT_RGB565);
        HAL_Delay(50);
    }

    printf("[CAM] Capturing final target frame...\r\n");

    HAL_IWDG_Refresh(&hiwdg); // Pet the watchdog before the final capture

    // 2. Capture the actual frame
    takePicture(&myCam, CAM_IMAGE_MODE_128X128, CAM_IMAGE_PIX_FMT_RGB565);

    // 3. The Critical SPI Transfer (RAM write)
    printf("[CAM] Transferring to SRAM...\r\n");

    HAL_IWDG_Refresh(&hiwdg); // Pet the watchdog before the massive SPI read

    // Read only the 112x112 subset of the 128x128 image
    readBuff(&myCam, image_buffer, (112 * 112 * 2));

    printf("[CAM] Transfer complete. SPI bus released.\r\n");
}
