/**
 * File name: ds1307.h
 *
 * Created on: 16/12/2026
 * Author: Van Tung Dinh
 */

#ifndef INC_DS1307_H_
#define INC_DS1307_H_

#include <stdint.h>
#include "stm32f407xx.h"
#include "i2c-driver.h"
#include "gpio-driver.h"

/* Application macros */
#define DS1307_I2C                  I2C1
#define DS1307_I2C_GPIO_PORT        GPIOB
#define DS1307_I2C_SDA_PIN          GPIO_PIN_7
#define DS1307_I2C_SCL_PIN          GPIO_PIN_8
#define DS1307_I2C_SPEED            I2C_SCL_SPEED_STANDARD_MODE
#define DS1307_I2C_ADDR_MODE        I2C_ADDRESS_MODE_7BIT
#define DS1307_I2C_PUPD             GPIO_PIN_PULLUP

/* Register addresses */
#define DS1307_ADDR_SECOND      0x00
#define DS1307_ADDR_MINUTE      0x01
#define DS1307_ADDR_HOUR        0x02
#define DS1307_ADDR_DAY         0x03
#define DS1307_ADDR_DATE        0x04
#define DS1307_ADDR_MONTH       0x05
#define DS1307_ADDR_YEAR        0x06

#define TIME_FORMAT_12HOURS_AM      0
#define TIME_FORMAT_12HOURS_PM      1
#define TIME_FORMAT_24HOUR          2

#define DS1307_I2C_ADDR     0x68

#define SUNDAY          1 
#define MONDAY          2
#define TUESDAY         3
#define WEDNESDAY       4
#define THURSDAY        5
#define FIRDAY          6
#define SATURDAY        7

typedef struct 
{
    uint8_t date;
    uint8_t day;
    uint8_t month;
    uint8_t year;
} RTC_Date_t;

typedef struct 
{
    uint8_t second;
    uint8_t minute;
    uint8_t hour;
    uint8_t time_format;
} RTC_Time_t;

uint8_t DS1307_Init(void);

void DS1307_SetTime(RTC_Time_t *pRTC_Time);
void DS1307_GetTime(RTC_Time_t *pRTC_Time);

void DS1307_SetDate(RTC_Date_t *pRTC_Date);
void DS1307_GetDate(RTC_Date_t *pRTC_Date);

#endif /* INC_DS1307_H_ */