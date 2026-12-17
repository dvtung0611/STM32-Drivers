/**
 * File name: lcd.c
 *
 * Created on: 16/12/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include <string.h>
#include "lcd.h"
#include "i2c-driver.h"
#include "gpio-driver.h"

static void LCD_I2C_Pin_Config(void);
static void LCD_I2C_Config(void);
static void delay(void);
static void LCD_SendNibble(uint8_t nibble);

I2C_Handle_t g_LCD_I2C_Handle;  /*!< Global I2C handle dedicated to PCF8574 LCD transactions */


/* ====================================================== APIs ====================================================== */

/**
 * @brief Configure I2C bus and initialize HD44780 LCD controller in 4-bit 2-line mode
 */
void LCD_Init(void)
{
    // Init the I2C GPIO pins (SDA and SCL)
    LCD_I2C_Pin_Config();

    // Init the I2C peripheral configuration
    LCD_I2C_Config();

    // Enable the I2C peripheral
    I2C_PeripheralControl(LCD_I2C, ENABLE);

    // HD44780 4-bit initialization-by-instruction handshake (Figure 24):
    // Send 0x30 three times to ensure 8-bit reset state, then 0x20 to enter 4-bit bus mode
    delay();

    LCD_SendNibble(0x30);
    delay();

    LCD_SendNibble(0x30);
    delay();

    LCD_SendNibble(0x30);
    delay();

    LCD_SendNibble(0x20);
    delay();

    // Configure 4-bit interface (2 lines, 5x8 font), clear DDRAM, set entry mode, and turn display ON
    LCD_SendCommand(LCD_CMD_FUNC_SET_4BIT);
    delay();

    LCD_SendCommand(LCD_CMD_DISPLAY_OFF);
    delay();

    LCD_SendCommand(LCD_CMD_CLEAR);
    delay();

    LCD_SendCommand(LCD_CMD_ENTRY_MODE);
    delay();

    LCD_SendCommand(LCD_CMD_DISPLAY_ON);
    delay();
}


/**
 * @brief Configure I2C SDA and SCL GPIO pins in Alternate Function 4 Open-Drain mode
 */
static void LCD_I2C_Pin_Config(void)
{
    GPIO_Handle_t SDA_Pin, SCL_Pin;

    memset(&SDA_Pin, 0, sizeof(SDA_Pin));
    memset(&SCL_Pin, 0, sizeof(SCL_Pin));

    // Configure I2C SDA pin (AF4, Open-Drain)
    SDA_Pin.pGPIOx = LCD_I2C_GPIO_PORT;
    SDA_Pin.GPIO_PinConfig.GPIO_PinNumber = LCD_I2C_SDA_PIN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF4;
    SDA_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_OPENDRAIN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = LCD_I2C_PUPD;

    // Configure I2C SCL pin (AF4, Open-Drain)
    SCL_Pin.pGPIOx = LCD_I2C_GPIO_PORT;
    SCL_Pin.GPIO_PinConfig.GPIO_PinNumber = LCD_I2C_SCL_PIN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF4;
    SCL_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_OPENDRAIN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = LCD_I2C_PUPD;

    GPIO_Init(&SDA_Pin);
    GPIO_Init(&SCL_Pin);
}


/**
 * @brief Initialize the I2C peripheral handle for PCF8574 Standard-mode (100 kHz) communication
 */
static void LCD_I2C_Config(void)
{
    memset(&g_LCD_I2C_Handle, 0, sizeof(g_LCD_I2C_Handle));

    g_LCD_I2C_Handle.pI2Cx = LCD_I2C;
    g_LCD_I2C_Handle.I2C_Config.I2C_ACKControl = I2C_ACK_CONTROL_ENABLE;
    g_LCD_I2C_Handle.I2C_Config.I2C_SCLSpeed = LCD_I2C_SPEED;
    g_LCD_I2C_Handle.I2C_Config.I2C_AddressMode = LCD_I2C_ADDR_MODE;
    
    I2C_Init(&g_LCD_I2C_Handle);
}


/**
 * @brief Transmit an 8-bit HD44780 command as two 4-bit nibbles (RS = 0, R/W = 0, BL = 1)
 */
void LCD_SendCommand(uint8_t cmd)
{
    uint8_t reg[4];
    // Map upper [7:4] and lower [3:0] nibbles onto PCF8574 data lines P7..P4
    uint8_t upper_bits = cmd & 0xF0;
    uint8_t lower_bits = ((cmd & 0x0F) << 4);

    // Latch each nibble on the falling edge of EN (EN = 1 -> EN = 0) with RS = 0 (command)
    reg[0] = upper_bits | (0x0C); // BL = 1, EN = 1, R/W = 0, RS = 0
    reg[1] = upper_bits | (0x08); // BL = 1, EN = 0, R/W = 0, RS = 0
    reg[2] = lower_bits | (0x0C); // BL = 1, EN = 1, R/W = 0, RS = 0
    reg[3] = lower_bits | (0x08); // BL = 1, EN = 0, R/W = 0, RS = 0

    I2C_MasterSendData(&g_LCD_I2C_Handle, reg, sizeof(reg), LCD_I2C_ADDR, I2C_SR_DISABLE);
}


/**
 * @brief Transmit an 8-bit character/data byte as two 4-bit nibbles (RS = 1, R/W = 0, BL = 1)
 */
void LCD_SendData(uint8_t data)
{
    uint8_t reg[4];
    // Map upper [7:4] and lower [3:0] nibbles onto PCF8574 data lines P7..P4
    uint8_t upper_bits = data & 0xF0;
    uint8_t lower_bits = ((data & 0x0F) << 4);

    // Latch each nibble on the falling edge of EN (EN = 1 -> EN = 0) with RS = 1 (data)
    reg[0] = upper_bits | (0x0D); // BL = 1, EN = 1, R/W = 0, RS = 1
    reg[1] = upper_bits | (0x09); // BL = 1, EN = 0, R/W = 0, RS = 1
    reg[2] = lower_bits | (0x0D); // BL = 1, EN = 1, R/W = 0, RS = 1
    reg[3] = lower_bits | (0x09); // BL = 1, EN = 0, R/W = 0, RS = 1

    I2C_MasterSendData(&g_LCD_I2C_Handle, reg, sizeof(reg), LCD_I2C_ADDR, I2C_SR_DISABLE);
}


/**
 * @brief Busy-wait software delay for HD44780 command execution and reset settling times
 */
static void delay(void)
{
    for (volatile uint32_t i = 0; i < 20000; i += 1);
}


/**
 * @brief Send a single high 4-bit instruction nibble during 8-bit-to-4-bit initialization
 */
static void LCD_SendNibble(uint8_t nibble)
{
    uint8_t upper_bits = nibble & 0xF0;
    uint8_t reg[2];

    // Pulse EN high-to-low once for a single 4-bit instruction transfer (RS = 0, R/W = 0, BL = 1)
    reg[0] = upper_bits | (0x0C); // BL = 1, EN = 1, R/W = 0, RS = 0
    reg[1] = upper_bits | (0x08); // BL = 1, EN = 0, R/W = 0, RS = 0

    I2C_MasterSendData(&g_LCD_I2C_Handle, reg, sizeof(reg), LCD_I2C_ADDR, I2C_SR_DISABLE);
}


/**
 * @brief Clear display contents, reset cursor to home (DDRAM = 0x00), and wait >1.52 ms
 */
void LCD_Clear(void)
{
    LCD_SendCommand(LCD_CMD_CLEAR);
    delay(); // Wait for HD44780 Clear Display execution time (~1.52 ms max)
}


/**
 * @brief Position the LCD cursor at the specified 0-based (row, col) coordinate
 */
void LCD_SetCursor(uint8_t row, uint8_t col)
{
    // Guard against out-of-range row or column indices
    if (row >= LCD_MAX_ROWS || col >= LCD_MAX_COLS)
        return;
    
    // Compute 2-line DDRAM address (Row 0: 0x00 + col, Row 1: 0x40 + col)
    uint8_t ddram_addr = (row == 0 ? LCD_DDRAM_ROW0_ADDR : LCD_DDRAM_ROW1_ADDR) + col;

    LCD_SendCommand(LCD_CMD_SET_DDRAM_ADDR | ddram_addr);
}


/**
 * @brief Print a null-terminated ASCII string starting at the current cursor position
 */
void LCD_PrintString(const char *str)
{
    if (str == NULL)
        return;
    
    // Write each character sequentially; HD44780 auto-increments AC after each write
    while (*str != '\0')
    {
        LCD_SendData(*str);
        str++;
    }
}


/**
 * @brief Print a two-digit decimal value (00–99) as two ASCII characters
 */
void LCD_Print2Digits(uint8_t value)
{
    if (value > 99)
        return;
    
    LCD_SendData((value / 10) + '0'); // Tens digit in ASCII
    LCD_SendData((value % 10) + '0'); // Units digit in ASCII
}