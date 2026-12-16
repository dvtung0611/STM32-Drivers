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

void DS1307_SetTime(RTC_Time_t *pRTC_Time);
void DS1307_GetTime(RTC_Time_t *pRTC_Time);

void DS1307_SetDate(RTC_Date_t *pRTC_Date);
void DS1307_GetDate(RTC_Date_t *pRTC_Date);

static void DS1307_I2C_Pin_Config(void)
{
    GPIO_Handle_t SDA_Pin, SCL_Pin;

    memset(&SDA_Pin, 0, sizeof(SDA_Pin));
    memset(&SCL_Pin, 0, sizeof(SCL_Pin));

    SDA_Pin.pGPIOx = GPIOB;
    SDA_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_7;
    SDA_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF4;
    SDA_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_OPENDRAIN;
    SDA_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_PULLUP;

    SCL_Pin.pGPIOx = GPIOB;
    SCL_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_6;
    SCL_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF4;
    SCL_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_OPENDRAIN;
    SCL_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_PULLUP;

    GPIO_Init(&SDA_Pin);
    GPIO_Init(&SCL_Pin);
}


static void DS1307_I2C_Config(void)
{
    memset(&g_DS1307_I2C_Handle, 0, sizeof(g_DS1307_I2C_Handle));

    g_DS1307_I2C_Handle.pI2Cx = I2C1;
    g_DS1307_I2C_Handle.I2C_Config.I2C_ACKControl = I2C_ACK_CONTROL_ENABLE;
    g_DS1307_I2C_Handle.I2C_Config.I2C_SCLSpeed = I2C_SCL_SPEED_STANDARD_MODE;
    g_DS1307_I2C_Handle.I2C_Config.I2C_AddressMode = I2C_ADDRESS_MODE_7BIT;
    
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