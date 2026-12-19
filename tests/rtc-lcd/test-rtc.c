/**
 * File name: test-rtc.c
 *
 * Created on: 17/12/2026
 * Author: Van Tung Dinh
 */

#include <stdio.h>
#include <stdint.h>
#include "ds1307.h"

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
 * @brief Initialize DS1307 RTC, set initial date/time, and start 1 Hz SysTick periodic readout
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

    // Trigger SysTick_Handler every 1 second (1 Hz)
    init_systick_timer(1);
    
    // Configure initial calendar date: Thursday, 17/12/2026
    rtc_date.day = THURSDAY;
    rtc_date.date = 17;
    rtc_date.month = 12;
    rtc_date.year = 26;

    // Configure initial time: 04:37:00 PM (12-hour PM format)
    rtc_time.second = 0;
    rtc_time.minute = 37;
    rtc_time.hour = 4;
    rtc_time.time_format = TIME_FORMAT_12HOURS_PM;

    // Write initial date and time into DS1307 registers
    DS1307_SetDate(&rtc_date);
    DS1307_SetTime(&rtc_time);

    while (1);

    return 0;
}


/**
 * @brief SysTick interrupt handler: read current date/time from DS1307 and print via SWO (ITM)
 */
void SysTick_Handler()
{
    DS1307_GetDate(&get_date);
    DS1307_GetTime(&get_time);

    // Print current calendar date and formatted time (24H or 12H AM/PM)
    printf("Current date = %s/%02d/%02d/20%d\n", GET_DAY(get_date.day), get_date.date, get_date.month, get_date.year);
    if (get_time.time_format == TIME_FORMAT_24HOURS)
    {
        printf("Current time = %02d:%02d:%02d\n", get_time.hour, get_time.minute, get_time.second);
    }
    else if (get_time.time_format == TIME_FORMAT_12HOURS_AM)
    {
        printf("Current time = %02d:%02d:%02d AM\n", get_time.hour, get_time.minute, get_time.second);
    }
    else if (get_time.time_format == TIME_FORMAT_12HOURS_PM)
    {
        printf("Current time = %02d:%02d:%02d PM\n", get_time.hour, get_time.minute, get_time.second);
    }
}