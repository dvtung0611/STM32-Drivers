/**
 * File name: led-toggle.c
 *
 * Created on: 22/04/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "gpio-driver.h"

void delay_function(void);


/**
 * @brief Toggle onboard blue user LED LD6 (PD15) on STM32F407VG-DISC1 in a polling loop
 */
int main(void)
{
    GPIO_Handle_t gpio_led;
    memset(&gpio_led, 0, sizeof(gpio_led));

    // 1. Configure onboard LED LD6 (PD15) as Push-Pull output
    gpio_led.pGPIOx = GPIOD;
    gpio_led.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_15;
    gpio_led.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_OUTPUT;
    gpio_led.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    gpio_led.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    gpio_led.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    // 2. Initialize GPIOD pin 15 (clock is enabled automatically inside GPIO_Init)
    GPIO_Init(&gpio_led);

    // 3. Periodically toggle LED state
    while (1)
    {
        GPIO_Toggle_OutputPin(GPIOD, GPIO_PIN_15);
        delay_function();
    }

    return 0;
}


/**
 * @brief Simple software busy-wait delay
 */
void delay_function(void)
{
    for (volatile uint32_t i = 0; i < 100000; i += 1);
}
