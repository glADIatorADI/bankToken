/*
 * keypad.c
 *
 *  Created on: 13-Oct-2026
 *      Author: Aditya
 */

#include "keypad.h"

static I2C_HandleTypeDef *keypad_i2c;
static char last_key = '\0';

static const char keymap[4][4] = {
    {'1', '2', '3', 'A'},
    {'4', '5', '6', 'B'},
    {'7', '8', '9', 'C'},
    {'*', '0', '#', 'D'}
};

void Keypad_Init(I2C_HandleTypeDef *hi2c) {
    keypad_i2c = hi2c;
    uint8_t data = 0xFF;
    HAL_I2C_Master_Transmit(keypad_i2c, PCF8574_ADDR, &data, 1, 100);
}

char Keypad_GetKey(void) {
    uint8_t row_data, col_read;
    char current_pressed = '\0';
    int total_keys_detected = 0;

    for (int row = 0; row < 4; row++) {
        row_data = ~(1 << row) | 0xF0;
        HAL_I2C_Master_Transmit(keypad_i2c, PCF8574_ADDR, &row_data, 1, 10);
        HAL_Delay(2);

        uint8_t port_state = 0;
        HAL_I2C_Master_Receive(keypad_i2c, PCF8574_ADDR, &port_state, 1, 10);

        col_read = (port_state >> 4) & 0x0F;

        if (col_read != 0x0F) {
            uint8_t pressed_cols = (~col_read) & 0x0F;

            // Anti-Ghosting: Verify only one column bit is active
            if (pressed_cols != 0 && (pressed_cols & (pressed_cols - 1)) == 0) {
                for (int col = 0; col < 4; col++) {
                    if ((pressed_cols >> col) & 0x01) {
                        current_pressed = keymap[row][col];
                        total_keys_detected++;
                    }
                }
            } else {
                total_keys_detected += 2;
            }
        }
    }

    row_data = 0xFF;
    HAL_I2C_Master_Transmit(keypad_i2c, PCF8574_ADDR, &row_data, 1, 10);

    // Global Anti-Ghosting
    if (total_keys_detected > 1) {
        current_pressed = '\0';
    }

    // Edge Detection: Prevent key spamming
    if (current_pressed != '\0' && current_pressed != last_key) {
        last_key = current_pressed;
        return current_pressed;
    } else if (current_pressed == '\0') {
        last_key = '\0';
    }

    return '\0';
}
