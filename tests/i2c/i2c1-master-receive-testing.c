/**
 * File name: i2c1-master-receive-testing.c
 *
 * Created on: 03/06/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include <stdio.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "gpio-driver.h"
#include "rcc-driver.h"
#include "i2c-driver.h"

#define MASTER_ADDR     (0x61U)
#define SLAVE_ADDR      (0x68U)

#define CMD_GET_LEN     (0x51U)
#define CMD_GET_DATA    (0x52U)

void delay(void);
void Configure_GPIOA_ButtonInit(void);
void Configure_GPIOB_for_I2C1(void);
void Configure_I2C1(void);

GPIO_Handle_t Button, I2C_Pin;
I2C_Handle_t I2C1_Handle;

/* Receive buffer sized to hold any 1..255 byte payload plus trailing null terminator */
uint8_t data_len = 0;
uint8_t received_data[256];


/**
 * @brief Query length (0x51) and read variable-length payload (0x52) from I2C Slave in blocking mode
 */
int main(void)
{
    uint8_t command_code = 0;

    Configure_GPIOA_ButtonInit();
    Configure_GPIOB_for_I2C1();
    Configure_I2C1();

    while (1)
    {
        // Wait for onboard user button B1 (PA0) press and debounce
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        // Enable I2C1 peripheral first, then enable CR1.ACK (hardware clears ACK when PE = 0)
        I2C_PeripheralControl(I2C1, ENABLE);
        I2C_ACKConfig(I2C1, ENABLE);

        // 1. Request payload length (command 0x51) using repeated START
        command_code = CMD_GET_LEN;
        I2C_MasterSendData(&I2C1_Handle, &command_code, 1, SLAVE_ADDR, I2C_SR_ENABLE);
        I2C_MasterReceiveData(&I2C1_Handle, &data_len, 1, SLAVE_ADDR, I2C_SR_ENABLE);

        // 2. Request payload bytes (command 0x52) and terminate transaction with STOP
        if (data_len > 0U)
        {
            command_code = CMD_GET_DATA;
            I2C_MasterSendData(&I2C1_Handle, &command_code, 1, SLAVE_ADDR, I2C_SR_ENABLE);
            I2C_MasterReceiveData(&I2C1_Handle, received_data, data_len, SLAVE_ADDR, I2C_SR_DISABLE);

            received_data[data_len] = '\0';
            printf("%s", received_data);
        }
        else
        {
            I2C_GenerateStopCondition(I2C1);
        }

        I2C_PeripheralControl(I2C1, DISABLE);
    }

    return 0;
}


/**
 * @brief Simple software busy-wait delay for button debouncing
 */
void delay(void)
{
    for (volatile uint32_t i = 0; i < 500000; i += 1);
}


/**
 * @brief Configure onboard user button B1 (PA0) as digital input
 */
void Configure_GPIOA_ButtonInit(void)
{
    memset(&Button, 0, sizeof(Button));

    Button.pGPIOx = GPIOA;
    Button.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_0;
    Button.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_INPUT;
    Button.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    GPIO_Init(&Button);
}


/**
 * @brief Configure PB6 (I2C1_SCL) and PB7 (I2C1_SDA) in Alternate Function 4 Open-Drain mode
 */
void Configure_GPIOB_for_I2C1(void)
{
    memset(&I2C_Pin, 0, sizeof(I2C_Pin));

    I2C_Pin.pGPIOx = GPIOB;
    I2C_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    I2C_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF4;
    I2C_Pin.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    I2C_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_OPENDRAIN;
    I2C_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    // PB6 -> I2C1_SCL
    I2C_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_6;
    GPIO_Init(&I2C_Pin);

    // PB7 -> I2C1_SDA
    I2C_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_7;
    GPIO_Init(&I2C_Pin);
}


/**
 * @brief Initialize I2C1 in Standard Mode (100 kHz) with 7-bit addressing and ACK enabled
 */
void Configure_I2C1(void)
{
    memset(&I2C1_Handle, 0, sizeof(I2C1_Handle));

    I2C1_Handle.pI2Cx = I2C1;
    I2C1_Handle.I2C_Config.I2C_ACKControl = I2C_ACK_CONTROL_ENABLE;
    I2C1_Handle.I2C_Config.I2C_DeviceAddress = MASTER_ADDR;
    I2C1_Handle.I2C_Config.I2C_FMDutyCycle = I2C_FM_DUTY_CYCLE_2;
    I2C1_Handle.I2C_Config.I2C_SCLSpeed = I2C_SCL_SPEED_STANDARD_MODE;

    I2C_Init(&I2C1_Handle);
}
