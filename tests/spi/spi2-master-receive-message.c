/**
 * File name: spi2-master-receive-message.c
 *
 * Created on: 16/05/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include <stdio.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "nvic-driver.h"
#include "exti-driver.h"
#include "gpio-driver.h"
#include "spi-driver.h"

#define MAX_LEN 2000U

void Configure_GPIOB_for_SPI2(void);
void Configure_GPIOD_for_Interrupt(void);
void Configure_SPI2(void);
void Configure_SPI2_for_Interrupt(void);

__IO uint8_t data_available = 0;
__IO uint8_t stop_reception = 0;
__IO uint32_t data_len = 0;
__IO uint32_t count = 0;

char read_byte;
char receive_data[MAX_LEN];

GPIO_Handle_t GPIOB_Handle, GPIOD_Handle;
SPI_Handle_t SPI2_Handle;
EXTI_Handle_t EXTI_Handle;


/**
 * @brief Receive a null-terminated message from an SPI Slave when signaled by an EXTI6 falling edge on PD6
 */
int main(void)
{
    Configure_GPIOB_for_SPI2();
    Configure_GPIOD_for_Interrupt();
    Configure_SPI2();
    Configure_SPI2_for_Interrupt();

    // Drive NSS automatically via hardware while SPE = 1
    SPI_SSOEConfig(SPI2, SET);

    while (1)
    {
        stop_reception = 0;
        data_len = 0;
        count = 0;
        data_available = 0;

        // Wait until Slave pulls PD6 LOW to signal data readiness
        while (!data_available);

        // Mask EXTI interrupt during active SPI reception
        NVIC_IRQ_InterruptConfig(IRQ_NO_EXTI9_5, DISABLE);

        SPI_PeripheralControl(SPI2, ENABLE);

        // Read message byte-by-byte via SPI2 interrupt transfers until '\0' or MAX_LEN
        while (!stop_reception)
        {
            SPI_ReceiveIT(&SPI2_Handle, (uint8_t *)&read_byte, sizeof(read_byte));
            while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);
        }

        SPI_PeripheralControl(SPI2, DISABLE);

        printf("Count interrupt trigger: %lu\n", (unsigned long)count);
        printf("Data length: %lu\n", (unsigned long)data_len);
        printf("Receive data: %s\n", receive_data);

        // Re-enable Slave data-ready EXTI line
        NVIC_IRQ_InterruptConfig(IRQ_NO_EXTI9_5, ENABLE);
    }

    return 0;
}


/**
 * @brief EXTI lines [9:5] ISR: clear pending flags and assert data_available
 */
void EXTI9_5_IRQHandler(void)
{
    for (uint8_t line = (uint8_t)EXTI_LINE_5; line <= (uint8_t)EXTI_LINE_9; line += 1)
    {
        if (EXTI_GetPending((EXTI_LineNumber_t)line))
            EXTI_ClearPending((EXTI_LineNumber_t)line);
    }

    data_available = 1;
}


/**
 * @brief SPI2 ISR forwarding to SPI driver interrupt handler
 */
void SPI2_IRQHandler(void)
{
    SPI_IRQHandling(&SPI2_Handle);
    count++;
}


/**
 * @brief SPI event callback appending each received byte until null terminator or buffer limit
 */
void SPI_ApplicationEventCallBack(SPI_Handle_t *pSPI_Handle, SPI_AppEvent_t SPI_AppEventFlag)
{
    (void)pSPI_Handle;

    if (SPI_AppEventFlag == SPI_APP_EVENT_TX_COMPLETE)
    {
        printf("Transmit data complete!\n");
    }
    else if (SPI_AppEventFlag == SPI_APP_EVENT_RX_COMPLETE)
    {
        receive_data[data_len++] = read_byte;
        if (read_byte == '\0' || data_len == MAX_LEN)
        {
            receive_data[data_len - 1] = '\0';
            stop_reception = 1;
        }
    }
    else if (SPI_AppEventFlag == SPI_APP_EVENT_ERROR_OVR)
    {
        printf("OVR ERROR\n");
        while (1);
    }
}


/**
 * @brief Configure PB12 (NSS), PB13 (SCK), PB14 (MISO), and PB15 (MOSI) as AF5 for SPI2
 */
void Configure_GPIOB_for_SPI2(void)
{
    memset(&GPIOB_Handle, 0, sizeof(GPIOB_Handle));

    GPIOB_Handle.pGPIOx = GPIOB;
    GPIOB_Handle.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    GPIOB_Handle.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF5;
    GPIOB_Handle.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    GPIOB_Handle.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    GPIOB_Handle.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    // PB12 -> SPI2_NSS
    GPIOB_Handle.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_12;
    GPIO_Init(&GPIOB_Handle);

    // PB13 -> SPI2_SCK
    GPIOB_Handle.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_13;
    GPIO_Init(&GPIOB_Handle);

    // PB14 -> SPI2_MISO
    GPIOB_Handle.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_14;
    GPIO_Init(&GPIOB_Handle);

    // PB15 -> SPI2_MOSI
    GPIOB_Handle.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_15;
    GPIO_Init(&GPIOB_Handle);
}


/**
 * @brief Configure PD6 as pulled-up input routed to EXTI6 falling-edge interrupt
 */
void Configure_GPIOD_for_Interrupt(void)
{
    memset(&GPIOD_Handle, 0, sizeof(GPIOD_Handle));
    memset(&EXTI_Handle, 0, sizeof(EXTI_Handle));

    GPIOD_Handle.pGPIOx = GPIOD;
    GPIOD_Handle.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_INPUT;
    GPIOD_Handle.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_PULLUP;
    GPIOD_Handle.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_6;

    GPIO_Init(&GPIOD_Handle);

    EXTI_Handle.EXTI_Config.EXTI_LineNumber = EXTI_LINE_6;
    EXTI_Handle.EXTI_Config.EXTI_Mode = EXTI_MODE_INTERRUPT;
    EXTI_Handle.EXTI_Config.EXTI_GPIO_PortCode = GPIO_GetPortCode(GPIOD);
    EXTI_Handle.EXTI_Config.EXTI_Trigger = EXTI_TRIGGER_FALLING;

    EXTI_Init(&EXTI_Handle);

    NVIC_IRQ_PriorityConfig(IRQ_NO_EXTI9_5, NVIC_IRQ_PRIORITY_0);
    NVIC_IRQ_InterruptConfig(IRQ_NO_EXTI9_5, ENABLE);
}


/**
 * @brief Initialize SPI2 as 8-bit Full-Duplex Master (2 MHz SCLK, Mode 0, hardware NSS)
 */
void Configure_SPI2(void)
{
    memset(&SPI2_Handle, 0, sizeof(SPI2_Handle));

    SPI2_Handle.pSPIx = SPI2;
    SPI2_Handle.SPI_Config.SPI_DeviceMode = SPI_DEVICE_MODE_MASTER;
    SPI2_Handle.SPI_Config.SPI_BusConfig = SPI_BUSCONFIG_FULL_DUPLEX;
    SPI2_Handle.SPI_Config.SPI_SCLKSpeed = SPI_SCLK_SPEED_DIV_8; // PCLK1 / 8 = 2 MHz
    SPI2_Handle.SPI_Config.SPI_CPHA = SPI_CPHA_FIRST_CLK;
    SPI2_Handle.SPI_Config.SPI_CPOL = SPI_CPOL_LOW;
    SPI2_Handle.SPI_Config.SPI_DFF = SPI_DFF_8BITS;
    SPI2_Handle.SPI_Config.SPI_SSM = SPI_SSM_DISABLE;

    SPI_Init(&SPI2_Handle);
}


/**
 * @brief Enable SPI2 IRQ line in NVIC with priority 1
 */
void Configure_SPI2_for_Interrupt(void)
{
    NVIC_IRQ_PriorityConfig(IRQ_NO_SPI2, NVIC_IRQ_PRIORITY_1);
    NVIC_IRQ_InterruptConfig(IRQ_NO_SPI2, ENABLE);
}
