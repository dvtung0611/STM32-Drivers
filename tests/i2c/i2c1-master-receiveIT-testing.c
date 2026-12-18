/**
 * File name: i2c1-master-receiveIT-testing.c
 *
 * Created on: 08/06/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include <stdio.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "gpio-driver.h"
#include "rcc-driver.h"
#include "i2c-driver.h"
#include "nvic-driver.h"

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
 * @brief Query length (0x51) and receive payload (0x52) from I2C Slave via non-blocking (interrupt) transfers
 */
int main(void)
{
    uint8_t command_code = 0;

    Configure_GPIOA_ButtonInit();
    Configure_GPIOB_for_I2C1();
    Configure_I2C1();

    // Unmask I2C1 event and error interrupt lines in NVIC
    NVIC_IRQ_InterruptConfig(IRQ_NO_I2C1_EV, ENABLE);
    NVIC_IRQ_InterruptConfig(IRQ_NO_I2C1_ER, ENABLE);

    while (1)
    {
        // Wait for onboard user button B1 (PA0) press and debounce
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        // Enable I2C1 peripheral first, then enable CR1.ACK (hardware clears ACK when PE = 0)
        I2C_PeripheralControl(I2C1, ENABLE);
        I2C_ACKConfig(I2C1, ENABLE);

        // 1. Send command 0x51 and receive 1-byte payload length with repeated START
        command_code = CMD_GET_LEN;
        I2C_MasterSendDataIT(&I2C1_Handle, &command_code, 1, SLAVE_ADDR, I2C_SR_ENABLE);
        while (I2C1_Handle.TxRxState != I2C_APP_STATE_READY);

        I2C_MasterReceiveDataIT(&I2C1_Handle, &data_len, 1, SLAVE_ADDR, I2C_SR_ENABLE);
        while (I2C1_Handle.TxRxState != I2C_APP_STATE_READY);

        // 2. Send command 0x52 and receive payload bytes, releasing bus with STOP
        if (data_len > 0U)
        {
            command_code = CMD_GET_DATA;
            I2C_MasterSendDataIT(&I2C1_Handle, &command_code, 1, SLAVE_ADDR, I2C_SR_ENABLE);
            while (I2C1_Handle.TxRxState != I2C_APP_STATE_READY);

            I2C_MasterReceiveDataIT(&I2C1_Handle, received_data, data_len, SLAVE_ADDR, I2C_SR_DISABLE);
            while (I2C1_Handle.TxRxState != I2C_APP_STATE_READY);

            received_data[data_len] = '\0';
            printf("%s\n", received_data);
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


/**
 * @brief I2C1 Event ISR forwarding to I2C driver event handler
 */
void I2C1_EV_IRQHandler(void)
{
    I2C_EV_IRQHandling(&I2C1_Handle);
}


/**
 * @brief I2C1 Error ISR forwarding to I2C driver error handler
 */
void I2C1_ER_IRQHandler(void)
{
    I2C_ER_IRQHandling(&I2C1_Handle);
}


/**
 * @brief I2C application event callback invoked upon TX/RX transfer completion
 */
void I2C_AppEventCallBack(I2C_Handle_t *pI2C_Handle, I2C_AppState_t AppState)
{
    (void)pI2C_Handle;

    if (AppState == I2C_APP_STATE_EV_TX_COMPLETE)
        printf("Tx Complete!\n");
    else if (AppState == I2C_APP_STATE_EV_RX_COMPLETE)
        printf("Rx Complete\n");
}


/**
 * @brief I2C application error callback: log bus error, close transfer, and halt
 */
void I2C_AppErrorCallBack(I2C_Handle_t *pI2C_Handle, I2C_AppState_t AppState)
{
    if (AppState == I2C_APP_STATE_ER_BERR)
        printf("Error: BERR\n");
    else if (AppState == I2C_APP_STATE_ER_ARLO)
        printf("Error: ARLO\n");
    else if (AppState == I2C_APP_STATE_ER_AF)
        printf("Error: AF\n");
    else if (AppState == I2C_APP_STATE_ER_OVR)
        printf("Error: OVR\n");
    else if (AppState == I2C_APP_STATE_ER_PECERR)
        printf("Error: PECERR\n");
    else if (AppState == I2C_APP_STATE_ER_TIMEOUT)
        printf("Error: TIMEOUT\n");
    else if (AppState == I2C_APP_STATE_ER_SMBALERT)
        printf("Error: SMBALERT\n");

    if (pI2C_Handle->TxRxState == I2C_APP_STATE_EV_TX)
        I2C_CloseTx(pI2C_Handle);
    else if (pI2C_Handle->TxRxState == I2C_APP_STATE_EV_RX)
        I2C_CloseRx(pI2C_Handle);

    while (1);
}
