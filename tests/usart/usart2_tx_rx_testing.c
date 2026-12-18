/**
 * File name: usart2_tx_rx_testing.c
 *
 * Created on: 15/12/2026
 * Author: Van Tung Dinh
 */

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include "stm32f407xx.h"
#include "tiny-string.h"
#include "gpio-driver.h"
#include "rcc-driver.h"
#include "usart-driver.h"
#include "nvic-driver.h"

void delay(void);
void Configure_GPIOA_ButtonInit(void);
void Configure_GPIOA_for_USART2(void);
void Configure_USART2(void);

GPIO_Handle_t Button, USART2_Pin;
USART_Handle_t USART2_Handle;

const char *msg[3] = {
    "My name is Van Tung Dinh\n",
    "I'm Robotics Engineer\n",
    "and Embedded Engineer\n"
};
char rx_buffer[1024];
__IO uint8_t count = 0;


/**
 * @brief Non-blocking (interrupt) USART2 TX/RX loopback/echo verification triggered by PA0 button
 */
int main(void)
{
    Configure_GPIOA_ButtonInit();
    Configure_GPIOA_for_USART2();
    Configure_USART2();

    // Enable USART2 peripheral and unmask USART2 IRQ in NVIC
    USART_PeripheralControl(USART2, ENABLE);
    NVIC_IRQ_InterruptConfig(IRQ_NO_USART2, ENABLE);

    while (1)
    {
        // Wait for onboard button B1 (PA0) press and debounce
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        // Arm non-blocking RX first, then initiate non-blocking TX of current message
        uint32_t len = (uint32_t)strlen(msg[count]);
        USART_ReceiveDataIT(&USART2_Handle, (uint8_t *)rx_buffer, len);
        USART_SendDataIT(&USART2_Handle, (uint8_t *)msg[count], len);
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
 * @brief Configure PA2 (USART2_TX) and PA3 (USART2_RX) in Alternate Function 7 mode
 */
void Configure_GPIOA_for_USART2(void)
{
    memset(&USART2_Pin, 0, sizeof(USART2_Pin));

    USART2_Pin.pGPIOx = GPIOA;
    USART2_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    USART2_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF7;
    USART2_Pin.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    USART2_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    USART2_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_PULLUP;

    // PA2 -> USART2_TX
    USART2_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_2;
    GPIO_Init(&USART2_Pin);

    // PA3 -> USART2_RX
    USART2_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_3;
    GPIO_Init(&USART2_Pin);
}


/**
 * @brief Initialize USART2 in full-duplex TX/RX 115200-8N1 configuration
 */
void Configure_USART2(void)
{
    memset(&USART2_Handle, 0, sizeof(USART2_Handle));

    USART2_Handle.pUSARTx = USART2;
    USART2_Handle.USART_Config.USART_Mode = USART_MODE_TX_RX;
    USART2_Handle.USART_Config.USART_WordLength = USART_WORD_LEN_8BITS;
    USART2_Handle.USART_Config.USART_BaudRate = USART_BAUD_RATE_115200;
    USART2_Handle.USART_Config.USART_HWFlowControl = USART_HW_FLOW_NONE;
    USART2_Handle.USART_Config.USART_NumStopBit = USART_NUM_STOPBIT_1;
    USART2_Handle.USART_Config.USART_ParityControl = USART_PARITY_DISABLE;
    USART2_Handle.USART_Config.USART_OverSampling = USART_OVERSAMPLING_16;

    USART_Init(&USART2_Handle);
}


/**
 * @brief USART application callback logging TX/RX completion and errors over SWO
 */
void USART_AppEventCallBack(USART_Handle_t *pUSART_Handle, USART_AppState_t AppState)
{
    (void)(pUSART_Handle);

    if (AppState == USART_APP_STATE_TC || AppState == USART_APP_STATE_TX_COMPLETE)
    {
        printf("Tx Complete\n");
        printf("Tx: %s\n", msg[count]);
    }
    else if (AppState == USART_APP_STATE_RX_COMPLETE)
    {
        printf("Rx Complete\n");

        rx_buffer[strlen(msg[count])] = '\0';
        printf("Rx: %s\n", rx_buffer);

        count = (uint8_t)((count + 1U) % 3U);
    }
    else
    {
        printf("Error is detected, AppState = %d\n", AppState);
        while (1);
    }
}


/**
 * @brief USART2 interrupt service routine forwarding to the USART driver dispatcher
 */
void USART2_IRQHandler(void)
{
    USART_IRQHandling(&USART2_Handle);
}
