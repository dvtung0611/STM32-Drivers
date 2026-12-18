/**
 * File name: spi2-master-full-duplex.c
 *
 * Created on: 18/05/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include <stdio.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "nvic-driver.h"
#include "spi-driver.h"
#include "gpio-driver.h"

void delay(void);
void Configure_GPIO_ButtonInit(void);
void Configure_GPIO_for_SPI(void);
void Configure_SPI2(void);
void Configure_SPI2_for_Interrupt(void);

SPI_Handle_t SPI2_Handle;
GPIO_Handle_t SPI_Pin;
GPIO_Handle_t Button;

char data_reception[6];
char data_transmission[5] = {'H', 'E', 'L', 'L', 'O'};


/**
 * @brief Simultaneous 5-byte full-duplex SPI2 Master TX/RX interrupt transfer triggered by PA0 button
 */
int main(void)
{
    Configure_GPIO_ButtonInit();
    Configure_GPIO_for_SPI();
    Configure_SPI2();
    Configure_SPI2_for_Interrupt();

    // Enable hardware NSS output (driven LOW while SPE = 1)
    SPI_SSOEConfig(SPI2, SET);

    while (1)
    {
        // Wait for onboard button B1 (PA0) press and debounce
        while (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == CLEAR);
        delay();

        SPI_PeripheralControl(SPI2, ENABLE);

        // Simultaneously transmit 5 bytes ("HELLO") and receive 5 bytes from Slave
        SPI_TransmitReceiveIT(&SPI2_Handle,
                              (uint8_t *)data_transmission, sizeof(data_transmission),
                              (uint8_t *)data_reception, sizeof(data_transmission));

        while (SPI_FinalProcess(&SPI2_Handle) != SPI_FUNC_STATUS_OK);

        data_reception[5] = '\0';
        printf("RX: %s\n", data_reception);

        // Disable SPI2 peripheral (SPE = 0 releases NSS HIGH)
        SPI_PeripheralControl(SPI2, DISABLE);

        delay();
    }

    return 0;
}


/**
 * @brief SPI2 ISR forwarding to SPI driver interrupt dispatcher
 */
void SPI2_IRQHandler(void)
{
    SPI_IRQHandling(&SPI2_Handle);
}


/**
 * @brief SPI application callback logging completion and overrun events via SWO
 */
void SPI_ApplicationEventCallBack(SPI_Handle_t *pSPI_Handle, SPI_AppEvent_t SPI_AppEventFlag)
{
    (void)(pSPI_Handle);

    if (SPI_AppEventFlag == SPI_APP_EVENT_TX_COMPLETE)
    {
        printf("Transmit data complete!\n");
    }
    else if (SPI_AppEventFlag == SPI_APP_EVENT_RX_COMPLETE)
    {
        printf("Receive data complete!\n");
    }
    else if (SPI_AppEventFlag == SPI_APP_EVENT_TX_RX_COMPLETE)
    {
        printf("Transmit and Receive complete!\n");
    }
    else if (SPI_AppEventFlag == SPI_APP_EVENT_ERROR_OVR)
    {
        printf("OVR ERROR\n");
        while (1);
    }
}


/**
 * @brief Simple software busy-wait delay for button debouncing
 */
void delay(void)
{
    for (volatile uint32_t i = 0; i < 500000; i += 1);
}


/**
 * @brief Configure onboard user button B1 (PA0) as input
 */
void Configure_GPIO_ButtonInit(void)
{
    memset(&Button, 0, sizeof(Button));

    Button.pGPIOx = GPIOA;
    Button.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_0;
    Button.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_INPUT;
    Button.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    GPIO_Init(&Button);
}


/**
 * @brief Configure PB12 (NSS), PB13 (SCK), PB14 (MISO), and PB15 (MOSI) as AF5 for SPI2
 */
void Configure_GPIO_for_SPI(void)
{
    memset(&SPI_Pin, 0, sizeof(SPI_Pin));

    SPI_Pin.pGPIOx = GPIOB;
    SPI_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SPI_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF5;
    SPI_Pin.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    SPI_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    SPI_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    // PB12 -> SPI2_NSS
    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_12;
    GPIO_Init(&SPI_Pin);

    // PB13 -> SPI2_SCK
    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_13;
    GPIO_Init(&SPI_Pin);

    // PB14 -> SPI2_MISO
    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_14;
    GPIO_Init(&SPI_Pin);

    // PB15 -> SPI2_MOSI
    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_15;
    GPIO_Init(&SPI_Pin);
}


/**
 * @brief Initialize SPI2 as 8-bit Full-Duplex Master (1 MHz SCLK, Mode 0, hardware NSS)
 */
void Configure_SPI2(void)
{
    memset(&SPI2_Handle, 0, sizeof(SPI2_Handle));

    SPI2_Handle.pSPIx = SPI2;
    SPI2_Handle.SPI_Config.SPI_BusConfig = SPI_BUSCONFIG_FULL_DUPLEX;
    SPI2_Handle.SPI_Config.SPI_DeviceMode = SPI_DEVICE_MODE_MASTER;
    SPI2_Handle.SPI_Config.SPI_DFF = SPI_DFF_8BITS;
    SPI2_Handle.SPI_Config.SPI_SCLKSpeed = SPI_SCLK_SPEED_DIV_16; // PCLK1 / 16 = 1 MHz
    SPI2_Handle.SPI_Config.SPI_CPOL = SPI_CPOL_LOW;
    SPI2_Handle.SPI_Config.SPI_CPHA = SPI_CPHA_FIRST_CLK;
    SPI2_Handle.SPI_Config.SPI_SSM = SPI_SSM_DISABLE;

    SPI_Init(&SPI2_Handle);
}


/**
 * @brief Enable SPI2 IRQ line in NVIC
 */
void Configure_SPI2_for_Interrupt(void)
{
    NVIC_IRQ_InterruptConfig(IRQ_NO_SPI2, ENABLE);
}
