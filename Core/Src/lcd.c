/*
 * lcd.c
 *
 *  Created on: 14-Oct-2026
 *      Author: Aditya
 */


#include "lcd.h"
#include "font.h"
#include <string.h>

static SPI_HandleTypeDef *lcd_spi;

// --- Hardware Control Macros ---
#define LCD_CS_LOW()    HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_RESET)
#define LCD_CS_HIGH()   HAL_GPIO_WritePin(LCD_CS_GPIO_Port, LCD_CS_Pin, GPIO_PIN_SET)
#define LCD_DC_CMD()    HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_RESET)
#define LCD_DC_DATA()   HAL_GPIO_WritePin(LCD_DC_GPIO_Port, LCD_DC_Pin, GPIO_PIN_SET)
#define LCD_RST_LOW()   HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_RESET)
#define LCD_RST_HIGH()  HAL_GPIO_WritePin(LCD_RST_GPIO_Port, LCD_RST_Pin, GPIO_PIN_SET)

// --- Bus-Safe Transmission Functions ---
static void LCD_WriteCmd(uint8_t cmd) {
    LCD_DC_CMD();
    LCD_CS_LOW(); // Claim SPI bus
    HAL_SPI_Transmit(lcd_spi, &cmd, 1, 10);
    LCD_CS_HIGH(); // Release SPI bus
}

static void LCD_WriteData(uint8_t data) {
    LCD_DC_DATA();
    LCD_CS_LOW(); // Claim SPI bus
    HAL_SPI_Transmit(lcd_spi, &data, 1, 10);
    LCD_CS_HIGH(); // Release SPI bus
}

// Sets the specific rectangular window on the screen to draw into
static void LCD_SetWindow(uint8_t x0, uint8_t y0, uint8_t x1, uint8_t y1) {
    LCD_WriteCmd(0x2A); // Column Address Set
    LCD_WriteData(0x00);
    LCD_WriteData(x0);
    LCD_WriteData(0x00);
    LCD_WriteData(x1);

    LCD_WriteCmd(0x2B); // Row Address Set
    LCD_WriteData(0x00);
    LCD_WriteData(y0);
    LCD_WriteData(0x00);
    LCD_WriteData(y1);

    LCD_WriteCmd(0x2C); // Memory Write
}

// --- Public APIs ---

void LCD_Init(SPI_HandleTypeDef *hspi) {
    lcd_spi = hspi;

    // 1. Ensure CS is HIGH (deselected) before doing anything
    LCD_CS_HIGH();

    // 2. Hardware Reset Pulse
    LCD_RST_HIGH();
    HAL_Delay(5);
    LCD_RST_LOW();
    HAL_Delay(20);
    LCD_RST_HIGH();
    HAL_Delay(150);

    // 3. ST7735 Initialization Sequence
    LCD_WriteCmd(0x01); // Software Reset
    HAL_Delay(150);
    LCD_WriteCmd(0x11); // Sleep Out
    HAL_Delay(255);

    LCD_WriteCmd(0x3A); // Color Mode
    LCD_WriteData(0x05); // 16-bit RGB565

    LCD_WriteCmd(0x36); // Memory Data Access Control (Orientation)
    LCD_WriteData(0x60); // RGB formatting, standard rotation

    LCD_WriteCmd(0x29); // Display ON
    HAL_Delay(100);

    // 4. Turn on the Backlight
    HAL_GPIO_WritePin(LCD_BL_GPIO_Port, LCD_BL_Pin, GPIO_PIN_SET);

    // 5. Clear the screen to Black
    LCD_Clear(COLOR_BLACK);
}

void LCD_FillRect(uint16_t x, uint16_t y, uint16_t w, uint16_t h, uint16_t color) {
    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT)) return;
    if ((x + w - 1) >= LCD_WIDTH) w = LCD_WIDTH - x;
    if ((y + h - 1) >= LCD_HEIGHT) h = LCD_HEIGHT - y;

    LCD_SetWindow(x, y, x + w - 1, y + h - 1);

    uint8_t color_high = color >> 8;
    uint8_t color_low = color & 0xFF;

    LCD_DC_DATA();
    LCD_CS_LOW(); // Claim SPI bus for bulk transfer
    for (uint32_t i = 0; i < (w * h); i++) {
        HAL_SPI_Transmit(lcd_spi, &color_high, 1, 10);
        HAL_SPI_Transmit(lcd_spi, &color_low, 1, 10);
    }
    LCD_CS_HIGH(); // Release SPI bus
}

void LCD_Clear(uint16_t color) {
    LCD_FillRect(0, 0, LCD_WIDTH, LCD_HEIGHT, color);
}

// Draws a single pixel safely
void LCD_DrawPixel(uint16_t x, uint16_t y, uint16_t color) {
    if ((x >= LCD_WIDTH) || (y >= LCD_HEIGHT)) return;

    LCD_SetWindow(x, y, x, y);
    uint8_t data[2] = {color >> 8, color & 0xFF};

    LCD_DC_DATA();
    LCD_CS_LOW(); // Claim SPI bus
    HAL_SPI_Transmit(lcd_spi, data, 2, 10);
    LCD_CS_HIGH(); // Release SPI bus
}

// Maps the font array to physical pixels
void LCD_DrawChar(uint16_t x, uint16_t y, char c, uint16_t textColor, uint16_t bgColor, uint8_t size) {
    if ((c < 32) || (c > 126)) return; // Ignore unprintable characters

    for (uint8_t i = 0; i < 5; i++) { // Font is 5 pixels wide
        uint8_t line = font5x7[c - 32][i];

        for (uint8_t j = 0; j < 8; j++, line >>= 1) { // Font is 8 pixels tall
            if (line & 1) {
                if (size == 1) LCD_DrawPixel(x + i, y + j, textColor);
                else LCD_FillRect(x + (i * size), y + (j * size), size, size, textColor);
            } else if (bgColor != textColor) {
                if (size == 1) LCD_DrawPixel(x + i, y + j, bgColor);
                else LCD_FillRect(x + (i * size), y + (j * size), size, size, bgColor);
            }
        }
    }
}

// Iterates through a C-string and handles line breaks
void LCD_DrawString(uint16_t x, uint16_t y, const char *str, uint16_t textColor, uint16_t bgColor, uint8_t size) {
    uint16_t startX = x;
    while (*str) {
        if (*str == '\n') { // Handle newline character
            y += 8 * size;
            x = startX;
        } else {
            LCD_DrawChar(x, y, *str, textColor, bgColor, size);
            x += 6 * size; // 5 pixels wide + 1 pixel padding
        }
        str++;
    }
}
