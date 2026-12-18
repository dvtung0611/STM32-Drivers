/**
 * File name: led-button.c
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
 * @brief Poll onboard user button B1 (PA0) to toggle onboard blue LED LD6 (PD15)
 */
int main(void)
{
    GPIO_Handle_t gpio_led, gpio_button;
    memset(&gpio_led, 0, sizeof(gpio_led));
    memset(&gpio_button, 0, sizeof(gpio_button));

    // 1. Configure onboard LED LD6 (PD15) as Push-Pull output
    gpio_led.pGPIOx = GPIOD;
    gpio_led.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_15;
    gpio_led.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_OUTPUT;
    gpio_led.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    gpio_led.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    gpio_led.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    // 2. Configure onboard user button B1 (PA0, active-HIGH on STM32F407VG-DISC1) as input
    gpio_button.pGPIOx = GPIOA;
    gpio_button.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_0;
    gpio_button.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_INPUT;
    gpio_button.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    // 3. Initialize button (PA0) and LED (PD15)
    GPIO_Init(&gpio_button);
    GPIO_Init(&gpio_led);

    // 4. Toggle LED whenever user button is pressed
    while (1)
    {
        if (GPIO_ReadFrom_InputPin(GPIOA, GPIO_PIN_0) == SET)
        {
            GPIO_Toggle_OutputPin(GPIOD, GPIO_PIN_15);
            delay_function();
        }
    }

    return 0;
}


/**
 * @brief Simple software busy-wait delay for button debouncing
 */
void delay_function(void)
{
    for (volatile uint32_t i = 0; i < 100000; i += 1);
}
