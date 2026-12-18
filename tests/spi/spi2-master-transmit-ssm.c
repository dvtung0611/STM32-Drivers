/**
 * File name: spi2-master-transmit-ssm.c
 *
 * Created on: 10/05/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "gpio-driver.h"
#include "spi-driver.h"

void Configure_GPIO_for_SPI(void);
void Configure_SPI2(void);

SPI_Handle_t SPI2_Handle;


/**
 * @brief Transmit a string once over SPI2 Master in blocking mode with Software Slave Management (SSM)
 */
int main(void)
{
    Configure_GPIO_for_SPI();
    Configure_SPI2();

    // Pull internal NSS high (SSI = 1) to prevent MODF fault when SSM = ENABLE in Master mode
    SPI_SSIConfig(SPI2, SET);

    // Enable SPI2 peripheral (SPE = 1)
    SPI_PeripheralControl(SPI2, ENABLE);

    char data[] = "Hello Embedded World :)\n";

    // Blocking transmission (waits until TXE = 1, RXNE cleared, and BSY = 0 before returning)
    SPI_Transmit(SPI2, (uint8_t *)data, sizeof(data));

    // Safely disable SPI2 peripheral after BSY clears
    SPI_PeripheralControl(SPI2, DISABLE);

    while (1);

    return 0;
}


/**
 * @brief Configure PB13 (SPI2_SCK) and PB15 (SPI2_MOSI) in Alternate Function 5 mode
 */
void Configure_GPIO_for_SPI(void)
{
    GPIO_Handle_t SPI_Pin;
    memset(&SPI_Pin, 0, sizeof(SPI_Pin));

    SPI_Pin.pGPIOx = GPIOB;
    SPI_Pin.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_ALTFN;
    SPI_Pin.GPIO_PinConfig.GPIO_PinAltFunMode = GPIO_AF5;
    SPI_Pin.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    SPI_Pin.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    SPI_Pin.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    // PB13 -> SPI2_SCK
    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_13;
    GPIO_Init(&SPI_Pin);

    // PB15 -> SPI2_MOSI
    SPI_Pin.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_15;
    GPIO_Init(&SPI_Pin);
}


/**
 * @brief Initialize SPI2 as 8-bit Full-Duplex Master (8 MHz SCLK, Mode 0, SSM enabled)
 */
void Configure_SPI2(void)
{
    memset(&SPI2_Handle, 0, sizeof(SPI2_Handle));

    SPI2_Handle.pSPIx = SPI2;
    SPI2_Handle.SPI_Config.SPI_BusConfig = SPI_BUSCONFIG_FULL_DUPLEX;
    SPI2_Handle.SPI_Config.SPI_DeviceMode = SPI_DEVICE_MODE_MASTER;
    SPI2_Handle.SPI_Config.SPI_DFF = SPI_DFF_8BITS;
    SPI2_Handle.SPI_Config.SPI_SCLKSpeed = SPI_SCLK_SPEED_DIV_2; // PCLK1 / 2 = 8 MHz
    SPI2_Handle.SPI_Config.SPI_CPOL = SPI_CPOL_LOW;
    SPI2_Handle.SPI_Config.SPI_CPHA = SPI_CPHA_FIRST_CLK;
    SPI2_Handle.SPI_Config.SPI_SSM = SPI_SSM_ENABLE;

    SPI_Init(&SPI2_Handle);
}
