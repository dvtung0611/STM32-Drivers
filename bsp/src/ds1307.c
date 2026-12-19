/**
 * File name: ds1307.c
 *
 * Created on: 16/12/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include <string.h>
#include "ds1307.h"
#include "i2c-driver.h"

static void DS1307_I2C_Pin_Config(void);
static void DS1307_I2C_Config(void);
static void DS1307_Write(uint8_t reg_addr, uint8_t value);
static uint8_t DS1307_Read(uint8_t reg_addr);
static uint8_t Operator_Number_to_BCD(uint8_t value);
static uint8_t Operator_BCD_to_Number(uint8_t value);

I2C_Handle_t g_DS1307_I2C_Handle;   /*!< Global I2C handle dedicated to DS1307 bus transactions */


/* ====================================================== APIs ====================================================== */

/**
 * @brief Configure I2C pins/peripheral, enable DS1307 oscillator (CH = 0), and verify clock state
 */
uint8_t DS1307_Init(void)
{
    // Init the I2C GPIO pins (SDA and SCL)
    DS1307_I2C_Pin_Config();

    // Init the I2C peripheral configuration
    DS1307_I2C_Config();

    // Enable the I2C peripheral
    I2C_PeripheralControl(DS1307_I2C, ENABLE);

    // Clear Clock Halt (CH, bit 7 = 0) in register 0x00 to start the DS1307 crystal oscillator
    DS1307_Write(DS1307_ADDR_SECOND, 0);

    // Read back register 0x00 and return bit 7 (0 = oscillator running, 1 = clock halted)
    uint8_t clock_sate = DS1307_Read(DS1307_ADDR_SECOND);

    return READ_BIT(clock_sate, 7);
}


/**
 * @brief Encode binary time and 12h/24h format into BCD and write DS1307 registers 0x00–0x02
 */
void DS1307_SetTime(RTC_Time_t *pRTC_Time)
{
    uint8_t second = pRTC_Time->second;
    uint8_t minute = pRTC_Time->minute;
    uint8_t hour = pRTC_Time->hour;

    // Convert seconds (0–59) and minutes (0–59) to packed BCD (bit 7 CH remains 0)
    if (second <= 59)
        second = Operator_Number_to_BCD(second);

    if (minute <= 59)
        minute = Operator_Number_to_BCD(minute);

    // Encode hours in BCD along with bit 6 (12/24 mode select) and bit 5 (AM/PM indicator)
    if (pRTC_Time->time_format == TIME_FORMAT_24HOURS)
    {
        if (hour <= 23)
        {
            hour = Operator_Number_to_BCD(hour);
            CLEAR_BIT(hour, 6); // Bit 6 = 0: 24-hour mode
        }
    }
    else if (pRTC_Time->time_format == TIME_FORMAT_12HOURS_AM)
    {
        if (hour >= 1 && hour <= 12)
        {
            hour = Operator_Number_to_BCD(hour);
            SET_BIT(hour, 6);   // Bit 6 = 1: 12-hour mode
            CLEAR_BIT(hour, 5); // Bit 5 = 0: AM period
        }
    }
    else if (pRTC_Time->time_format == TIME_FORMAT_12HOURS_PM)
    {
        if (hour >= 1 && hour <= 12)
        {
            hour = Operator_Number_to_BCD(hour);
            SET_BIT(hour, 6);   // Bit 6 = 1: 12-hour mode
            SET_BIT(hour, 5);   // Bit 5 = 1: PM period
        }
    }
    
    // Write encoded time bytes to DS1307 Seconds, Minutes, and Hours registers
    DS1307_Write(DS1307_ADDR_SECOND, second);
    DS1307_Write(DS1307_ADDR_MINUTE, minute);
    DS1307_Write(DS1307_ADDR_HOUR, hour);
}


/**
 * @brief Read DS1307 registers 0x00–0x02 and decode BCD time fields and 12h/24h format
 */
void DS1307_GetTime(RTC_Time_t *pRTC_Time)
{
    uint8_t second = DS1307_Read(DS1307_ADDR_SECOND);
    uint8_t minute = DS1307_Read(DS1307_ADDR_MINUTE);
    uint8_t hour = DS1307_Read(DS1307_ADDR_HOUR);

    // Mask out Clock Halt (CH) bit 7 before BCD-to-binary conversion
    CLEAR_BIT(second, 7);

    // Decode 24-hour (Bit 6 = 0) vs. 12-hour AM/PM (Bit 6 = 1, Bit 5 = AM/PM) mode
    if (READ_BIT(hour, 6) == 0)
    {
        // Time format 24H
        pRTC_Time->time_format = TIME_FORMAT_24HOURS;
    }
    else
    {
        CLEAR_BIT(hour, 6);
        if (READ_BIT(hour, 5) == 0)
        {
            // Time format 12H AM
            pRTC_Time->time_format = TIME_FORMAT_12HOURS_AM;
        }
        else
        {
            // Time format 12H PM (clear bit 5 before converting BCD hour 01–12)
            CLEAR_BIT(hour, 5);
            pRTC_Time->time_format = TIME_FORMAT_12HOURS_PM;
        }
    }

    // Convert masked BCD values back to binary numbers
    pRTC_Time->second = Operator_BCD_to_Number(second);
    pRTC_Time->minute = Operator_BCD_to_Number(minute);
    pRTC_Time->hour = Operator_BCD_to_Number(hour);
}


/**
 * @brief Encode binary calendar date fields into BCD and write DS1307 registers 0x03–0x06
 */
void DS1307_SetDate(RTC_Date_t *pRTC_Date)
{
    uint8_t day = pRTC_Date->day;
    uint8_t date = pRTC_Date->date;
    uint8_t month = pRTC_Date->month;
    uint8_t year = pRTC_Date->year;

    // Validate calendar ranges and convert each field to packed BCD
    if (day >= 1 && day <= 7)
        day = Operator_Number_to_BCD(day);

    if (date >= 1 && date <= 31)
        date = Operator_Number_to_BCD(date);

    if (month >= 1 && month <= 12)
        month = Operator_Number_to_BCD(month);

    if (year <= 99)
        year = Operator_Number_to_BCD(year);
    
    // Write encoded calendar bytes to DS1307 Day, Date, Month, and Year registers
    DS1307_Write(DS1307_ADDR_DAY, day);
    DS1307_Write(DS1307_ADDR_DATE, date);
    DS1307_Write(DS1307_ADDR_MONTH, month);
    DS1307_Write(DS1307_ADDR_YEAR, year);
}


/**
 * @brief Read DS1307 registers 0x03–0x06 and decode BCD calendar fields to binary
 */
void DS1307_GetDate(RTC_Date_t *pRTC_Date)
{
    uint8_t day = DS1307_Read(DS1307_ADDR_DAY);
    uint8_t date = DS1307_Read(DS1307_ADDR_DATE);
    uint8_t month = DS1307_Read(DS1307_ADDR_MONTH);
    uint8_t year = DS1307_Read(DS1307_ADDR_YEAR);

    // Convert packed BCD calendar registers to binary values
    pRTC_Date->day = Operator_BCD_to_Number(day);
    pRTC_Date->date = Operator_BCD_to_Number(date);
    pRTC_Date->month = Operator_BCD_to_Number(month);
    pRTC_Date->year = Operator_BCD_to_Number(year);
}


/* ================================================ STATIC HELPERS ================================================== */

/**
 * @brief Configure I2C SDA and SCL GPIO pins in Alternate Function 4 Open-Drain mode
 */
static void DS1307_I2C_Pin_Config(void)
{
    GPIO_Handle_t SDA_Pin, SCL_Pin;

    memset(&SDA_Pin, 0, sizeof(SDA_Pin));
    memset(&SCL_Pin, 0, sizeof(SCL_Pin));

    // Configure I2C SDA pin (AF4, Open-Drain with pull-up)
    SDA_Pin.pGPIOx = DS1307_I2C_GPIO_PORT;
    SDA_Pin.GPIO_PinConfig.GPIO_PinNumber = DS1307_I2C_SDA_PIN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF4;
    SDA_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_OPENDRAIN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = DS1307_I2C_PUPD;

    // Configure I2C SCL pin (AF4, Open-Drain with pull-up)
    SCL_Pin.pGPIOx = DS1307_I2C_GPIO_PORT;
    SCL_Pin.GPIO_PinConfig.GPIO_PinNumber = DS1307_I2C_SCL_PIN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF4;
    SCL_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_OPENDRAIN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = DS1307_I2C_PUPD;

    GPIO_Init(&SDA_Pin);
    GPIO_Init(&SCL_Pin);
}


/**
 * @brief Initialize the I2C peripheral handle for DS1307 Standard-mode (100 kHz) communication
 */
static void DS1307_I2C_Config(void)
{
    memset(&g_DS1307_I2C_Handle, 0, sizeof(g_DS1307_I2C_Handle));

    g_DS1307_I2C_Handle.pI2Cx = DS1307_I2C;
    g_DS1307_I2C_Handle.I2C_Config.I2C_ACKControl = I2C_ACK_CONTROL_ENABLE;
    g_DS1307_I2C_Handle.I2C_Config.I2C_SCLSpeed = DS1307_I2C_SPEED;
    g_DS1307_I2C_Handle.I2C_Config.I2C_AddressMode = DS1307_I2C_ADDR_MODE;
    
    I2C_Init(&g_DS1307_I2C_Handle);
}


/**
 * @brief Write a single byte to a DS1307 register address over I2C
 */
static void DS1307_Write(uint8_t reg_addr, uint8_t value)
{
    // Frame [register pointer, data byte] in a single Master write followed by STOP
    uint8_t tx_buffer[2];
    tx_buffer[0] = reg_addr;
    tx_buffer[1] = value;

    I2C_MasterSendData(&g_DS1307_I2C_Handle, tx_buffer,
                        sizeof(tx_buffer),
                        DS1307_I2C_ADDR,
                        I2C_SR_DISABLE);
}


/**
 * @brief Read a single byte from a DS1307 register address using an I2C repeated START
 */
static uint8_t DS1307_Read(uint8_t reg_addr)
{
    uint8_t rx_buffer;

    // Set DS1307 internal register pointer without releasing the bus (Repeated START enabled)
    I2C_MasterSendData(&g_DS1307_I2C_Handle, &reg_addr,
                        sizeof(reg_addr),
                        DS1307_I2C_ADDR,
                        I2C_SR_ENABLE);

    // Read back 1 byte from the selected register and terminate with STOP
    I2C_MasterReceiveData(&g_DS1307_I2C_Handle, &rx_buffer,
                        sizeof(rx_buffer),
                        DS1307_I2C_ADDR,
                        I2C_SR_DISABLE);
    
    return rx_buffer;
}


/**
 * @brief Convert a 2-digit binary number (0–99) into packed 8-bit BCD ([7:4] tens, [3:0] ones)
 */
static uint8_t Operator_Number_to_BCD(uint8_t value)
{
    uint8_t temp = 0;
    temp |= (value % 10);   // Lower nibble: units digit
    value /= 10;
    temp |= (value << 4);   // Upper nibble: tens digit

    return temp;
}


/**
 * @brief Convert a packed 8-bit BCD byte ([7:4] tens, [3:0] ones) into a binary number (0–99)
 */
static uint8_t Operator_BCD_to_Number(uint8_t value)
{
    uint8_t temp = 0;
    temp = (value >> 4);    // Extract tens digit from upper nibble
    temp *= 10;
    temp += (value & 0x0F); // Add units digit from lower nibble
    return temp;
}