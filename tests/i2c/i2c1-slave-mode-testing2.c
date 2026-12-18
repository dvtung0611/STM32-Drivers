/**
 * File name: i2c1-slave-mode-testing2.c
 *
 * Created on: 14/06/2026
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

#define MY_ADDR         (0x68U)
#define CMD_GET_LEN32   (0x51U)
#define CMD_GET_DATA    (0x52U)

void delay(void);
void Configure_GPIOA_ButtonInit(void);
void Configure_GPIOB_for_I2C1(void);
void Configure_I2C1(void);

GPIO_Handle_t Button, I2C_Pin;
I2C_Handle_t I2C1_Handle;

/* Large (>255-byte) Slave payload streamed across multiple chunked Master reads */
uint8_t data[] = "TiHiHiHiHiHiHiHiHiHiHiHiHiHTTTTTTTTTTTTTiHiHiHiHiHiHiHKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKKiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiH()()()()()()()iHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHVVVVVVVVVVVVVVVVVVVVViHiHiHiHiHiHiHiHiHiHiHiHiHiHiHiHi...123456";
uint32_t szdata = sizeof(data);
__IO uint32_t count = 0;
__IO uint8_t command_code = 0;
__IO uint8_t temp = 0;


/**
 * @brief Operate I2C1 as an interrupt-driven Slave (0x68) serving a 32-bit length (0x51) and multi-chunk payload (0x52)
 */
int main(void)
{
    Configure_GPIOA_ButtonInit();
    Configure_GPIOB_for_I2C1();
    Configure_I2C1();

    // Unmask I2C1 event and error interrupt lines in NVIC
    NVIC_IRQ_InterruptConfig(IRQ_NO_I2C1_EV, ENABLE);
    NVIC_IRQ_InterruptConfig(IRQ_NO_I2C1_ER, ENABLE);

    // Enable I2C1 Slave interrupt bits (ITERREN, ITEVTEN, ITBUFEN)
    I2C_ActiveSlaveModeInterrupt(I2C1, ENABLE);

    // Enable I2C1 peripheral (PE = 1), then enable hardware ACK for address/data matching
    I2C_PeripheralControl(I2C1, ENABLE);
    I2C_ACKConfig(I2C1, ENABLE);

    while (1);

    return 0;
}


/**
 * @brief Simple software busy-wait delay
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
 * @brief Initialize I2C1 in Slave configuration (own 7-bit address 0x68, Standard Mode)
 */
void Configure_I2C1(void)
{
    memset(&I2C1_Handle, 0, sizeof(I2C1_Handle));

    I2C1_Handle.pI2Cx = I2C1;
    I2C1_Handle.I2C_Config.I2C_ACKControl = I2C_ACK_CONTROL_ENABLE;
    I2C1_Handle.I2C_Config.I2C_DeviceAddress = MY_ADDR;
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
 * @brief I2C Slave event callback supporting 4-byte length readout (0x51) and chunked payload streaming (0x52)
 */
void I2C_AppEventCallBack(I2C_Handle_t *pI2C_Handle, I2C_AppState_t AppState)
{
    if (AppState == I2C_APP_STATE_EV_TX_COMPLETE)
        printf("Tx Complete!\n");
    else if (AppState == I2C_APP_STATE_EV_RX_COMPLETE)
        printf("Rx Complete!\n");
    else if (AppState == I2C_APP_STATE_EV_STOP_DETECTION)
        printf("Stop detection\n");
    else if (AppState == I2C_APP_STATE_EV_AF_DETECTION)
    {
        printf("AF detection:\n");
        printf("temp = %u\n", (unsigned int)temp);

        if (command_code == CMD_GET_LEN32)
        {
            temp = 0;
            count = 0;
        }
        else if (command_code == CMD_GET_DATA)
        {
            // Rewind 1 prefetched byte loaded into I2C_DR before Master issued NACK
            temp = 0;
            if (count > 0U)
                count -= 1U;
        }

        if (count >= szdata)
            count = 0;

        printf("count = %lu\n", (unsigned long)count);
    }
    else if (AppState == I2C_APP_STATE_EV_TX_REQUEST)
    {
        if (command_code == CMD_GET_LEN32)
        {
            if (temp < sizeof(szdata))
            {
                I2C_SlaveSendData(pI2C_Handle, ((uint8_t *)&szdata + temp));
                temp += 1U;
            }
            else
            {
                uint8_t dummy = 0x00U;
                I2C_SlaveSendData(pI2C_Handle, &dummy);
            }
        }
        else if (command_code == CMD_GET_DATA)
        {
            if (count < szdata)
            {
                I2C_SlaveSendData(pI2C_Handle, &data[count++]);
            }
            else
            {
                uint8_t dummy = 0x00U;
                I2C_SlaveSendData(pI2C_Handle, &dummy);
            }
        }
    }
    else if (AppState == I2C_APP_STATE_EV_RX_REQUEST)
    {
        uint8_t rx_byte = 0;
        I2C_SlaveReceiveData(pI2C_Handle, &rx_byte);
        command_code = rx_byte;
    }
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
