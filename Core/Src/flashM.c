/*
 * flashM.c
 *
 *  Created on: 14-Oct-2026
 *      Author: Aditya
 */


#include "flashM.h"
#include <stdio.h>

static SPI_HandleTypeDef *flash_spi;

// Helper to toggle the CS pin on PD2
static void CS_Select(void) {
    HAL_GPIO_WritePin(FLASH_CS_GPIO_Port, FLASH_CS_Pin, GPIO_PIN_RESET);
}

static void CS_Deselect(void) {
    HAL_GPIO_WritePin(FLASH_CS_GPIO_Port, FLASH_CS_Pin, GPIO_PIN_SET);
}

// Helper to wait until Write In Progress (WIP) bit clears
static void FlashM_WaitForWriteEnd(void) {
    uint8_t cmd = W25Q_READ_STATUS_REG1;
    uint8_t status = 0;

    CS_Select();
    HAL_SPI_Transmit(flash_spi, &cmd, 1, 100);
    do {
        HAL_SPI_Receive(flash_spi, &status, 1, 100);
    } while ((status & 0x01) == 0x01); // Check WIP bit
    CS_Deselect();
}

static void FlashM_WriteEnable(void) {
    uint8_t cmd = W25Q_WRITE_ENABLE;
    CS_Select();
    HAL_SPI_Transmit(flash_spi, &cmd, 1, 100);
    CS_Deselect();
}

void FlashM_Init(SPI_HandleTypeDef *hspi) {
    flash_spi = hspi;
    CS_Deselect();

    // 10ms hardware wake-up delay to prevent the false failsafe
    HAL_Delay(10);

    printf("[FLASH] Checking W25Q32 Integrity...\r\n");

    uint32_t check_word = 0;
    FlashM_ReadBytes(FLASH_START_ADDR, (uint8_t*)&check_word, 4);

    if (check_word == MAGIC_WORD) {
        printf("[FLASH] Magic Word OK. Database Intact.\r\n");
    } else {
        printf("[FLASH] Invalid Magic Word (0x%08lX). Formatting Chip...\r\n", check_word);

        // Format Sector 0
        FlashM_EraseSector(FLASH_START_ADDR);

        // Write the Magic Word to lock it in
        uint32_t new_word = MAGIC_WORD;
        FlashM_WriteBytes(FLASH_START_ADDR, (uint8_t*)&new_word, 4);

        printf("[FLASH] Format Complete. Magic Word Written.\r\n");
    }
}

void FlashM_ReadBytes(uint32_t address, uint8_t *buffer, uint16_t length) {
    uint8_t cmd[4];
    cmd[0] = W25Q_READ_DATA;
    cmd[1] = (address >> 16) & 0xFF;
    cmd[2] = (address >> 8) & 0xFF;
    cmd[3] = address & 0xFF;

    CS_Select();
    HAL_SPI_Transmit(flash_spi, cmd, 4, 100);
    HAL_SPI_Receive(flash_spi, buffer, length, 1000);
    CS_Deselect();
}

void FlashM_WriteBytes(uint32_t address, uint8_t *buffer, uint16_t length) {
    FlashM_WriteEnable();

    uint8_t cmd[4];
    cmd[0] = W25Q_PAGE_PROGRAM;
    cmd[1] = (address >> 16) & 0xFF;
    cmd[2] = (address >> 8) & 0xFF;
    cmd[3] = address & 0xFF;

    CS_Select();
    HAL_SPI_Transmit(flash_spi, cmd, 4, 100);
    HAL_SPI_Transmit(flash_spi, buffer, length, 1000);
    CS_Deselect();

    FlashM_WaitForWriteEnd();
}

void FlashM_EraseSector(uint32_t address) {
    FlashM_WriteEnable();

    uint8_t cmd[4];
    cmd[0] = W25Q_SECTOR_ERASE_4KB;
    cmd[1] = (address >> 16) & 0xFF;
    cmd[2] = (address >> 8) & 0xFF;
    cmd[3] = address & 0xFF;

    CS_Select();
    HAL_SPI_Transmit(flash_spi, cmd, 4, 100);
    CS_Deselect();

    FlashM_WaitForWriteEnd();
}
