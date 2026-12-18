/**
 * File name: i2c1-master-transmitIT-testing.c
 *
 * Created on: 06/06/2026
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

void delay(void);
void Configure_GPIOA_ButtonInit(void);
void Configure_GPIOB_for_I2C1(void);
void Configure_I2C1(void);

GPIO_Handle_t Button, I2C_Pin;
I2C_Handle_t I2C1_Handle;

/* Test payloads transmitted sequentially via interrupt-driven I2C Master transfers */
uint8_t data1[] = "lew lew\n";
uint8_t data2[] = "";
uint8_t data3[] = "t";
uint8_t data4[] = "?\n";
__IO uint32_t count = 0;


/**
 * @brief Transmit multiple buffers over I2C1 Master in non-blocking (interrupt) mode on PA0 button press
 */
int main(void)
{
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

        I2C_PeripheralControl(I2C1, ENABLE);

        // Chain 4 non-blocking Master transmissions with repeated START, ending with STOP
        I2C_MasterSendDataIT(&I2C1_Handle, data1, sizeof(data1), SLAVE_ADDR, I2C_SR_ENABLE);
        while (I2C1_Handle.TxRxState != I2C_APP_STATE_READY);

        I2C_MasterSendDataIT(&I2C1_Handle, data2, sizeof(data2), SLAVE_ADDR, I2C_SR_ENABLE);
        while (I2C1_Handle.TxRxState != I2C_APP_STATE_READY);

        I2C_MasterSendDataIT(&I2C1_Handle, data3, sizeof(data3), SLAVE_ADDR, I2C_SR_ENABLE);
        while (I2C1_Handle.TxRxState != I2C_APP_STATE_READY);

        I2C_MasterSendDataIT(&I2C1_Handle, data4, sizeof(data4), SLAVE_ADDR, I2C_SR_DISABLE);
        while (I2C1_Handle.TxRxState != I2C_APP_STATE_READY);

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

    count += 1;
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
