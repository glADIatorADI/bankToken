/*
 * flashM.h
 *
 *  Created on: 14-Oct-2026
 *      Author: Aditya
 */

#ifndef INC_FLASHM_H_
#define INC_FLASHM_H_

#include "stm32f4xx_hal.h"
#include "main.h"

// W25Q32 Standard SPI Commands
#define W25Q_WRITE_ENABLE       0x06
#define W25Q_WRITE_DISABLE      0x04
#define W25Q_READ_STATUS_REG1   0x05
#define W25Q_READ_DATA          0x03
#define W25Q_PAGE_PROGRAM       0x02
#define W25Q_SECTOR_ERASE_4KB   0x20
#define W25Q_CHIP_ERASE         0x60

#define MAGIC_WORD              0xAA55AA55
#define FLASH_START_ADDR        0x00000000

// Function Prototypes
void FlashM_Init(SPI_HandleTypeDef *hspi);
void FlashM_ReadBytes(uint32_t address, uint8_t *buffer, uint16_t length);
void FlashM_WriteBytes(uint32_t address, uint8_t *buffer, uint16_t length);
void FlashM_EraseSector(uint32_t address);

#endif /* INC_FLASHM_H_ */
