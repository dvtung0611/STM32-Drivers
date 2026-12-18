/**
 * File name: button-interrupt.c
 *
 * Created on: 28/04/2026
 * Author: Van Tung Dinh
 */

#include <stdint.h>
#include "tiny-string.h"
#include "stm32f407xx.h"
#include "gpio-driver.h"
#include "exti-driver.h"
#include "nvic-driver.h"

void delay(void);

__IO uint8_t button_flag = 0;   /*!< Set inside EXTI9_5_IRQHandler when button edge is detected */


/**
 * @brief Toggle an external LED on PD7 using an EXTI6 rising-edge button interrupt on PD6
 */
int main(void)
{
    // 1. Configure PD6 (external button input) and PD7 (external LED output)
    GPIO_Handle_t gpio_button, gpio_led;
    memset(&gpio_button, 0, sizeof(gpio_button));
    memset(&gpio_led, 0, sizeof(gpio_led));

    gpio_button.pGPIOx = GPIOD;
    gpio_button.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_6;
    gpio_button.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_INPUT;
    gpio_button.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    gpio_led.pGPIOx = GPIOD;
    gpio_led.GPIO_PinConfig.GPIO_PinNumber = GPIO_PIN_7;
    gpio_led.GPIO_PinConfig.GPIO_PinMode = GPIO_PIN_MODE_OUTPUT;
    gpio_led.GPIO_PinConfig.GPIO_PinOutputSpeed = GPIO_PIN_SPEED_HIGH;
    gpio_led.GPIO_PinConfig.GPIO_PinOutputType = GPIO_PIN_OTYPE_PUSHPULL;
    gpio_led.GPIO_PinConfig.GPIO_PinPuPdControl = GPIO_PIN_NOPULL;

    GPIO_Init(&gpio_button);
    GPIO_Init(&gpio_led);

    // 2. Map PD6 to EXTI Line 6 with rising-edge interrupt trigger
    EXTI_Handle_t exti_button;
    memset(&exti_button, 0, sizeof(exti_button));

    exti_button.EXTI_Config.EXTI_LineNumber = EXTI_LINE_6;
    exti_button.EXTI_Config.EXTI_Mode = EXTI_MODE_INTERRUPT;
    exti_button.EXTI_Config.EXTI_GPIO_PortCode = GPIO_GetPortCode(GPIOD);
    exti_button.EXTI_Config.EXTI_Trigger = EXTI_TRIGGER_RISING;

    EXTI_Init(&exti_button);

    // 3. Configure priority and unmask EXTI9_5 IRQ line in NVIC
    NVIC_IRQ_PriorityConfig(IRQ_NO_EXTI9_5, NVIC_IRQ_PRIORITY_5);
    NVIC_IRQ_InterruptConfig(IRQ_NO_EXTI9_5, ENABLE);

    // 4. Debounce and toggle LED whenever ISR signals a button press
    while (1)
    {
        if (button_flag)
        {
            delay();
            GPIO_Toggle_OutputPin(GPIOD, GPIO_PIN_7);
            button_flag = 0;
        }
    }

    return 0;
}


/**
 * @brief Simple software busy-wait delay for button debouncing
 */
void delay(void)
{
    for (volatile uint32_t i = 0; i < 50000; i += 1);
}


/**
 * @brief EXTI lines [9:5] ISR: clear EXTI6 pending flag and notify main loop
 */
void EXTI9_5_IRQHandler(void)
{
    EXTI_ClearPending(EXTI_LINE_6);
    button_flag = 1;
}
