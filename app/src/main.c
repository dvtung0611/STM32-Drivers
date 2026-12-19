/**
 * File name: main.c
 *
 * Created on: 17/12/2026
 * Author: Van Tung Dinh
 */

#include <stdio.h>
#include <stdint.h>
#include "ds1307.h"
#include "lcd.h"

#define SYSTICK_TIM_CLK 16000000UL  /*!< Default HSI processor clock frequency (16 MHz) */

RTC_Time_t rtc_time, get_time;
RTC_Date_t rtc_date, get_date;

/**
 * @brief Configure and start the ARM Cortex-M4 SysTick timer to generate periodic interrupts
 *
 * @param tick_hz Desired SysTick interrupt frequency in Hz (e.g. 1 Hz for 1-second ticks)
 */
void init_systick_timer(uint32_t tick_hz)
{
	uint32_t *pSRVR = (uint32_t*)0xE000E014;    // SysTick Reload Value Register (SYST_RVR)
	uint32_t *pSCSR = (uint32_t*)0xE000E010;    // SysTick Control and Status Register (SYST_CSR)

    /* calculation of reload value */
    uint32_t count_value = (SYSTICK_TIM_CLK/tick_hz)-1;

    // Clear the value of SVR
    *pSRVR &= ~(0x00FFFFFFFF);

    // Load the reload value into SVR
    *pSRVR |= count_value;

    // Configure SysTick exception and clock source
    *pSCSR |= ( 1 << 1); // Enables SysTick exception request (TICKINT)
    *pSCSR |= ( 1 << 2); // Selects processor clock source (CLKSOURCE = AHB)

    // Enable the SysTick counter
    *pSCSR |= ( 1 << 0); // Enables the counter (ENABLE)
}


/**
 * @brief Initialize DS1307 RTC and HD44780 I2C LCD, program initial date/time, and start 1 Hz SysTick update
 */
int main()
{
    printf("RTC test\n");

    // Initialize DS1307 I2C interface and verify Clock Halt (CH) bit is cleared (0)
    if (DS1307_Init())
    {
        printf("RTC init has failed\n");
        while (1);
    }

    // Initialize HD44780 16x2 LCD over PCF8574 I2C expander
    LCD_Init();
    
    // Configure initial calendar date: Saturday, 19/12/2026
    rtc_date.day = SATURDAY;
    rtc_date.date = 19;
    rtc_date.month = 12;
    rtc_date.year = 26;

    // Configure initial time: 17:30:00 (24-hour format)
    rtc_time.second = 0;
    rtc_time.minute = 30;
    rtc_time.hour = 17;
    rtc_time.time_format = TIME_FORMAT_24HOURS;

    // Uncomment once to program initial date and time into DS1307 registers
    // DS1307_SetDate(&rtc_date);
    // DS1307_SetTime(&rtc_time);

    // Trigger SysTick_Handler every 1 second (1 Hz) after I2C devices are configured
    init_systick_timer(1);

    while (1);

    return 0;
}


/**
 * @brief SysTick interrupt handler: read current DS1307 date/time every second and display on 16x2 LCD
 */
void SysTick_Handler()
{
    DS1307_GetDate(&get_date);
    DS1307_GetTime(&get_time);

    // Row 0: Display calendar date formatted as "DAY DD/MM/20YY" (14 chars)
    LCD_SetCursor(0, 0);
    LCD_PrintString(GET_DAY(get_date.day));
    LCD_SendData(' ');
    LCD_Print2Digits(get_date.date);
    LCD_SendData('/');
    LCD_Print2Digits(get_date.month);
    LCD_PrintString("/20");
    LCD_Print2Digits(get_date.year);

    // Row 1: Display time formatted as "HH:MM:SS" (24H) or "HH:MM:SS AM/PM" (12H)
    LCD_SetCursor(1, 0);
    LCD_Print2Digits(get_time.hour);
    LCD_SendData(':');
    LCD_Print2Digits(get_time.minute);
    LCD_SendData(':');
    LCD_Print2Digits(get_time.second);

    if (get_time.time_format == TIME_FORMAT_12HOURS_AM)
        LCD_PrintString(" AM");
    else if (get_time.time_format == TIME_FORMAT_12HOURS_PM)
        LCD_PrintString(" PM");
}