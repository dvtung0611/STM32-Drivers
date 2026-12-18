/**
 * File name: led-button-external.c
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
 * @brief Poll an external button on PB12 to toggle an external LED connected to PA8
 */
int main(void)
{
    GPIO_Handle_t gpio_led, gpio_button;
    memset(&gpio_led, 0, sizeof(gpio_led));
    memset(&gpio_button, 0, sizeof(gpio_button));

    // 1. Configure external LED on PA8 as Push-Pull output
    gpio_led.pGPIOx = GPIOA;
    gpio_led.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_8;
    gpio_led.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_OUTPUT;
    gpio_led.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    gpio_led.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    gpio_led.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    // 2. Configure external button on PB12 as input (external pull-down, active-HIGH)
    gpio_button.pGPIOx = GPIOB;
    gpio_button.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_12;
    gpio_button.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_INPUT;
    gpio_button.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    // 3. Initialize PB12 button and PA8 LED
    GPIO_Init(&gpio_button);
    GPIO_Init(&gpio_led);

    // 4. Toggle PA8 LED whenever PB12 external button is pressed (HIGH)
    while (1)
    {
        if (GPIO_ReadFrom_InputPin(GPIOB, GPIO_PIN_12) == SET)
        {
            GPIO_Toggle_OutputPin(GPIOA, GPIO_PIN_8);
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
