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
static uint8_t Number_to_BCD(RTC_Time_t *pRTC_Time, uint8_t reg_addr, uint8_t value);
static uint8_t Operator_Number_to_BCD(uint8_t value);
static uint8_t BCD_to_Number(RTC_Time_t *pRTC_Time, uint8_t reg_addr, uint8_t value);
static uint8_t Operator_BCD_to_Number(uint8_t value);

I2C_Handle_t g_DS1307_I2C_Handle;

uint8_t DS1307_Init(void)
{
    // Init the I2C Pin
    DS1307_I2C_Pin_Config();

    // Init the I2C peripheral
    DS1307_I2C_Config();

    // Enable the I2C peripheral
    I2C_PeripheralControl(I2C1, ENABLE);

    // Make clock halt = 0
    DS1307_Write(DS1307_ADDR_SECOND, 0);

    // Read back clock halt bit
    uint8_t clock_sate = DS1307_Read(DS1307_ADDR_SECOND);

    return READ_BIT(clock_sate, 7);
}

void DS1307_SetTime(RTC_Time_t *pRTC_Time)
{
    uint8_t second = Number_to_BCD(pRTC_Time, DS1307_ADDR_SECOND, pRTC_Time->second);
    uint8_t minute = Number_to_BCD(pRTC_Time, DS1307_ADDR_MINUTE, pRTC_Time->minute);
    uint8_t hour = Number_to_BCD(pRTC_Time, DS1307_ADDR_HOUR, pRTC_Time->hour);
    
    DS1307_Write(DS1307_ADDR_SECOND, second);
    DS1307_Write(DS1307_ADDR_MINUTE, minute);
    DS1307_Write(DS1307_ADDR_HOUR, hour);
}

void DS1307_GetTime(RTC_Time_t *pRTC_Time)
{
    uint8_t second = DS1307_Read(DS1307_ADDR_SECOND);
    uint8_t minute = DS1307_Read(DS1307_ADDR_MINUTE);
    uint8_t hour = DS1307_Read(DS1307_ADDR_HOUR);

    pRTC_Time->second = BCD_to_Number(pRTC_Time, DS1307_ADDR_SECOND, second);
    pRTC_Time->minute = BCD_to_Number(pRTC_Time, DS1307_ADDR_MINUTE, minute);
    pRTC_Time->hour = BCD_to_Number(pRTC_Time, DS1307_ADDR_HOUR, hour);
}

void DS1307_SetDate(RTC_Date_t *pRTC_Date)
{
    uint8_t day = Number_to_BCD(pRTC_Date, DS1307_ADDR_DAY, pRTC_Date->day);
    uint8_t date = Number_to_BCD(pRTC_Date, DS1307_ADDR_DATE, pRTC_Date->date);
    uint8_t month = Number_to_BCD(pRTC_Date, DS1307_ADDR_MONTH, pRTC_Date->month);
    uint8_t year = Number_to_BCD(pRTC_Date, DS1307_ADDR_YEAR, pRTC_Date->year);
    
    DS1307_Write(DS1307_ADDR_DAY, day);
    DS1307_Write(DS1307_ADDR_DATE, date);
    DS1307_Write(DS1307_ADDR_MONTH, month);
    DS1307_Write(DS1307_ADDR_YEAR, year);
}

void DS1307_GetDate(RTC_Date_t *pRTC_Date)
{
    uint8_t day = DS1307_Read(DS1307_ADDR_DAY);
    uint8_t date = DS1307_Read(DS1307_ADDR_DATE);
    uint8_t month = DS1307_Read(DS1307_ADDR_MONTH);
    uint8_t year = DS1307_Read(DS1307_ADDR_YEAR);

    pRTC_Date->day = BCD_to_Number(pRTC_Date, DS1307_ADDR_DAY, day);
    pRTC_Date->date = BCD_to_Number(pRTC_Date, DS1307_ADDR_DATE, date);
    pRTC_Date->month = BCD_to_Number(pRTC_Date, DS1307_ADDR_MONTH, month);
    pRTC_Date->year = BCD_to_Number(pRTC_Date, DS1307_ADDR_YEAR, year);
}

static void DS1307_I2C_Pin_Config(void)
{
    GPIO_Handle_t SDA_Pin, SCL_Pin;

    memset(&SDA_Pin, 0, sizeof(SDA_Pin));
    memset(&SCL_Pin, 0, sizeof(SCL_Pin));

    SDA_Pin.pGPIOx = DS1307_I2C_GPIO_PORT;
    SDA_Pin.GPIO_PinConfig.GPIO_PinNumber = DS1307_I2C_SDA_PIN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF4;
    SDA_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_OPENDRAIN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = DS1307_I2C_PUPD;

    SCL_Pin.pGPIOx = DS1307_I2C_GPIO_PORT;
    SCL_Pin.GPIO_PinConfig.GPIO_PinNumber = DS1307_I2C_SCL_PIN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF4;
    SCL_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_OPENDRAIN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = DS1307_I2C_PUPD;

    GPIO_Init(&SDA_Pin);
    GPIO_Init(&SCL_Pin);
}

static void DS1307_I2C_Config(void)
{
    memset(&g_DS1307_I2C_Handle, 0, sizeof(g_DS1307_I2C_Handle));

    g_DS1307_I2C_Handle.pI2Cx = DS1307_I2C;
    g_DS1307_I2C_Handle.I2C_Config.I2C_ACKControl = I2C_ACK_CONTROL_ENABLE;
    g_DS1307_I2C_Handle.I2C_Config.I2C_SCLSpeed = DS1307_I2C_SPEED;
    g_DS1307_I2C_Handle.I2C_Config.I2C_AddressMode = DS1307_I2C_ADDR_MODE;
    
    I2C_Init(&g_DS1307_I2C_Handle);
}

static void DS1307_Write(uint8_t reg_addr, uint8_t value)
{
    uint8_t tx_buffer[2];
    tx_buffer[0] = reg_addr;
    tx_buffer[1] = value;

    I2C_MasterSendData(&g_DS1307_I2C_Handle, tx_buffer,
                        sizeof(tx_buffer),
                        DS1307_I2C_ADDR,
                        I2C_SR_DISABLE);
}

static uint8_t DS1307_Read(uint8_t reg_addr)
{
    uint8_t rx_buffer;

    I2C_MasterSendData(&g_DS1307_I2C_Handle, &reg_addr,
                        sizeof(reg_addr),
                        DS1307_I2C_ADDR,
                        I2C_SR_DISABLE);

    I2C_MasterReceiveData(&g_DS1307_I2C_Handle, &rx_buffer,
                        sizeof(rx_buffer),
                        DS1307_I2C_ADDR,
                        I2C_SR_DISABLE);
    
    return rx_buffer;
}

static uint8_t Number_to_BCD(RTC_Time_t *pRTC_Time, uint8_t reg_addr, uint8_t value)
{
    uint8_t result = 0;

    if (reg_addr == DS1307_ADDR_SECOND || reg_addr == DS1307_ADDR_MINUTE)
    {
        if (value <= 59)
            result = Operator_Number_to_BCD(value);
    }
    else if (reg_addr == DS1307_ADDR_HOUR)
    {
        if (pRTC_Time->time_format == TIME_FORMAT_24HOUR)
        {
            if (value <= 23)
            {
                result = Operator_Number_to_BCD(value);
                CLEAR_BIT(result, 6);
            }
        }
        else if (pRTC_Time->time_format == TIME_FORMAT_12HOURS_AM)
        {
            if (value >= 1 && value <= 12)
            {
                result = Operator_Number_to_BCD(value);
                SET_BIT(result, 6);
                CLEAR_BIT(result, 5);
            }
        }
        else if (pRTC_Time->time_format == TIME_FORMAT_12HOURS_PM)
        {
            if (value >= 1 && value <= 12)
            {
                result = Operator_Number_to_BCD(value);
                SET_BIT(result, 6);
                SET_BIT(result, 5);
            }
        }
    }
    else if (reg_addr == DS1307_ADDR_DAY)
    {
        if (value >= 1 && value <= 7)
            result = Operator_Number_to_BCD(value);
    }
    else if (reg_addr == DS1307_ADDR_DATE)
    {
        if (value >= 1 && value <= 31)
            result = Operator_Number_to_BCD(value);
    }
    else if (reg_addr == DS1307_ADDR_MONTH)
    {
        if (value >= 1 && value <= 12)
            result = Operator_Number_to_BCD(value);
    }
    else if (reg_addr == DS1307_ADDR_YEAR)
    {
        if (value <= 99)
            result = Operator_Number_to_BCD(value);
    }

    return result;
}

static uint8_t Operator_Number_to_BCD(uint8_t value)
{
    uint8_t temp = 0;
    temp |= (value % 10);
    value /= 10;
    temp |= (value << 4);

    return temp;
}

static uint8_t BCD_to_Number(RTC_Time_t *pRTC_Time, uint8_t reg_addr, uint8_t value)
{
    if (reg_addr == DS1307_ADDR_SECOND)
        CLEAR_BIT(value, 7);
    else if (reg_addr == DS1307_ADDR_HOUR)
    {
        if (pRTC_Time->time_format == TIME_FORMAT_24HOUR)
            CLEAR_BIT(value, 6);
        else if (pRTC_Time->time_format == TIME_FORMAT_12HOURS_AM || pRTC_Time->time_format == TIME_FORMAT_12HOURS_PM)
        {
            CLEAR_BIT(value, 6);
            CLEAR_BIT(value, 5);
        }
    }

    return Operator_BCD_to_Number(value);
}

static uint8_t Operator_BCD_to_Number(uint8_t value)
{
    uint8_t temp = 0;
    temp = (value >> 4);
    temp *= 10;
    temp += (value & 0x0F);
    return temp;
}