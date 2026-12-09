/*
 * lcd.h
 *
 *  Created on: 14-Oct-2026
 *      Author: Aditya
 */

#ifndef INC_LCD_H_
#define INC_LCD_H_

#include "stm32f4xx_hal.h"
#include "main.h"

// ST7735 1.44" Resolution
#define LCD_WIDTH   128
#define LCD_HEIGHT  128

// Basic RGB565 Colors
#define COLOR_BLACK   0x0000
#define COLOR_WHITE   0xFFFF
#define COLOR_RED     0x001F
#define COLOR_GREEN   0x07E0
#define COLOR_BLUE    0xF800
#define COLOR_CYAN    0x07FF
#define COLOR_MAGENTA 0xF81F
#define COLOR_YELLOW  0xFFE0

// Function Prototypes
// Function Prototypes
void LCD_Init(SPI_HandleTypeDef *hspi);
void LCD_Clear(uint16_t color);
void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color);
void LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color);
void LCD_DrawChar(uint16_t x, uint16_t y, char c, uint16_t textColor, uint16_t bgColor, uint8_t size);
void LCD_DrawString(uint16_t x, uint16_t y, const char *str, uint16_t textColor, uint16_t bgColor, uint8_t size);

#endif /* INC_LCD_H_ */
