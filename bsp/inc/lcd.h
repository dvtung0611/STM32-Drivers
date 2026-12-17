/**
 * File name: lcd.h
 *
 * Created on: 16/12/2026
 * Author: Van Tung Dinh
 */

#ifndef INC_LCD_H_
#define INC_LCD_H_

#include <stdint.h>
#include "i2c-driver.h"

/* ===================================================== MACROS ===================================================== */

/**
 * @LCD_I2C_CONFIG
 */
#define LCD_I2C                 I2C1                            /*!< I2C peripheral instance connected to PCF8574 LCD */
#define LCD_I2C_GPIO_PORT       GPIOB                           /*!< GPIO port used for LCD I2C SDA/SCL pins */
#define LCD_I2C_SDA_PIN         GPIO_PIN_7                      /*!< GPIO pin assigned to I2C1_SDA (PB7, AF4) */
#define LCD_I2C_SCL_PIN         GPIO_PIN_8                      /*!< GPIO pin assigned to I2C1_SCL (PB8, AF4) */
#define LCD_I2C_SPEED           I2C_SCL_SPEED_STANDARD_MODE     /*!< I2C SCL clock speed (Standard mode: 100 kHz) */
#define LCD_I2C_ADDR_MODE       I2C_ADDRESS_MODE_7BIT           /*!< 7-bit I2C slave addressing mode */
#define LCD_I2C_PUPD            GPIO_PIN_PULLUP                 /*!< Internal pull-up configuration for SDA/SCL */


/**
 * @LCD_I2C_ADDRESS
 */
#define LCD_I2C_ADDR            0x27    /*!< Default 7-bit I2C slave address of PCF8574 backpack (A2=A1=A0=1) */


/**
 * @LCD_PCF8574_CONTROL_BITS
 *
 * @note PCF8574 8-bit port mapping to HD44780:
 *       - P0..P3 : Control lines (RS, R/W, EN, Backlight)
 *       - P4..P7 : 4-bit data bus (D4..D7)
 */
#define LCD_BIT_RS              0x01    /*!< PCF8574 P0: Register Select (0 = Instruction/Command, 1 = Data) */
#define LCD_BIT_RW              0x02    /*!< PCF8574 P1: Read/Write select (0 = Write, 1 = Read) */
#define LCD_BIT_EN              0x04    /*!< PCF8574 P2: Enable pulse (falling edge 1 -> 0 latches 4-bit nibble) */
#define LCD_BIT_BL              0x08    /*!< PCF8574 P3: Backlight LED control (1 = Backlight ON, 0 = OFF) */


/**
 * @LCD_HD44780_COMMANDS
 */
#define LCD_CMD_CLEAR           0x01    /*!< Clear display and reset DDRAM address counter to 0x00 */
#define LCD_CMD_HOME            0x02    /*!< Return cursor to home position (DDRAM = 0x00) without clearing DDRAM */
#define LCD_CMD_ENTRY_MODE      0x06    /*!< Entry mode set: increment cursor right (I/D = 1), no shift (S = 0) */
#define LCD_CMD_DISPLAY_OFF     0x08    /*!< Display control: display OFF (D = 0), cursor OFF (C = 0), blink OFF */
#define LCD_CMD_DISPLAY_ON      0x0C    /*!< Display control: display ON (D = 1), cursor OFF (C = 0), blink OFF */
#define LCD_CMD_FUNC_SET_4BIT   0x28    /*!< Function set: 4-bit interface (DL = 0), 2 lines (N = 1), 5x8 font */


/* ====================================================== APIs ====================================================== */

/**
 * @brief Initialize the HD44780 LCD in 4-bit mode via the PCF8574 I2C expander
 *
 * @details Configures the mapped I2C GPIO pins (AF4 Open-Drain) and I2C peripheral, enables
 *          the I2C bus, executes the HD44780 initialization-by-instruction handshake
 *          (three 0x30 high-nibble writes followed by 0x20 to switch from 8-bit default mode
 *          into 4-bit mode), and configures 4-bit 2-line 5x8 display format, display off,
 *          display clear, entry mode, and display on.
 *
 * Refer to:
 * - HD44780U Datasheet,        Initializing by Instruction (4-Bit Interface, Figure 24)
 * - PCF8574/PCF8574A Datasheet, Remote 8-Bit I/O Expander for I2C-Bus
 */
void LCD_Init(void);


/**
 * @brief Send an 8-bit instruction command to the HD44780 controller
 *
 * @param cmd 8-bit HD44780 command code | @LCD_HD44780_COMMANDS
 *
 * @details Splits cmd into upper nibble (bits [7:4]) and lower nibble (bits [3:0] shifted to
 *          [7:4] for PCF8574 P7..P4), framing each nibble as an EN high-to-low pulse
 *          (EN = 1 -> EN = 0) with RS = 0 (command), R/W = 0 (write), and BL = 1 (backlight on)
 *          in a single 4-byte I2C Master transmit transaction.
 *
 * Refer to:
 * - HD44780U Datasheet,        Table 6: Instructions & 4-Bit Bus Mode Timing
 */
void LCD_SendCommand(uint8_t cmd);


/**
 * @brief Write an 8-bit character/data byte to HD44780 DDRAM or CGRAM
 *
 * @param data ASCII character code or custom CGRAM pattern byte to write at current cursor address.
 *
 * @details Splits data into upper and lower 4-bit nibbles on PCF8574 P7..P4 and latches each
 *          nibble using an EN high-to-low pulse (EN = 1 -> EN = 0) with RS = 1 (data),
 *          R/W = 0 (write), and BL = 1 (backlight on) in a single 4-byte I2C transmission.
 *
 * Refer to:
 * - HD44780U Datasheet,        Write Data to CG or DDRAM
 */
void LCD_SendData(uint8_t data);


/**
 * @brief Clear the entire LCD display and return the cursor to home (row 0, col 0)
 *
 * @details Sends LCD_CMD_CLEAR (0x01) to fill all DDRAM locations with space (0x20) and
 *          reset the DDRAM address counter to 0x00.
 *
 * @note HD44780 requires up to ~1.52 ms execution time after a Clear Display instruction
 *       before accepting subsequent commands or data.
 */
void LCD_Clear(void);


/**
 * @brief Position the LCD cursor at a specific row and column
 *
 * @param row Zero-based display row index (e.g. 0 for line 1, 1 for line 2).
 * @param col Zero-based character column index (e.g. 0–15 on a 16x2 LCD).
 *
 * @details Computes the corresponding HD44780 DDRAM address and issues a Set DDRAM Address
 *          command (0x80 | addr).
 *
 * @note Currently declared as a placeholder stub in lcd.c pending implementation.
 */
void LCD_SetCursor(uint8_t row, uint8_t col);


/**
 * @brief Print a null-terminated ASCII string on the LCD starting at the current cursor position
 *
 * @param str Pointer to a null-terminated character string.
 *
 * @note Prototype reserved for string rendering helper (pending implementation in lcd.c).
 */
void LCD_PrintString(const char *str);


/**
 * @brief Print a 2-digit decimal number (00–99) with leading-zero padding on the LCD
 *
 * @param val Unsigned value in the range 0–99 (e.g. RTC hours, minutes, seconds, date, month, year).
 *
 * @note Prototype reserved for two-digit numeric formatting helper (pending implementation in lcd.c).
 */
void LCD_Print2Digits(uint8_t val);

#endif /* INC_LCD_H_ */