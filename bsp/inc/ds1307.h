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

/* ===================================================== MACROS ===================================================== */

/**
 * @DS1307_I2C_CONFIG
 */
#define DS1307_I2C                  I2C1                            /*!< I2C peripheral instance connected to DS1307 */
#define DS1307_I2C_GPIO_PORT        GPIOB                           /*!< GPIO port used for DS1307 I2C SDA/SCL pins */
#define DS1307_I2C_SDA_PIN          GPIO_PIN_7                      /*!< GPIO pin assigned to I2C1_SDA (PB7, AF4) */
#define DS1307_I2C_SCL_PIN          GPIO_PIN_8                      /*!< GPIO pin assigned to I2C1_SCL (PB8, AF4) */
#define DS1307_I2C_SPEED            I2C_SCL_SPEED_STANDARD_MODE     /*!< I2C SCL clock speed (Standard mode: 100 kHz) */
#define DS1307_I2C_ADDR_MODE        I2C_ADDRESS_MODE_7BIT           /*!< 7-bit I2C slave addressing mode */
#define DS1307_I2C_PUPD             GPIO_PIN_PULLUP                 /*!< Internal pull-up configuration for SDA/SCL */


/**
 * @DS1307_I2C_ADDRESS
 */
#define DS1307_I2C_ADDR             0x68    /*!< Fixed 7-bit I2C slave address of DS1307 (0b1101000) */


/**
 * @DS1307_REGISTER_ADDR
 */
#define DS1307_ADDR_SECOND          0x00    /*!< Seconds register (Bit 7: CH clock halt, Bits 6:0: BCD 00–59) */
#define DS1307_ADDR_MINUTE          0x01    /*!< Minutes register (Bits 6:0: BCD 00–59) */
#define DS1307_ADDR_HOUR            0x02    /*!< Hours register (Bit 6: 12/24 mode, Bit 5: AM/PM or 20h, BCD hour) */
#define DS1307_ADDR_DAY             0x03    /*!< Day-of-week register (Bits 2:0: BCD 01–07) */
#define DS1307_ADDR_DATE            0x04    /*!< Date (day-of-month) register (Bits 5:0: BCD 01–31) */
#define DS1307_ADDR_MONTH           0x05    /*!< Month register (Bits 4:0: BCD 01–12) */
#define DS1307_ADDR_YEAR            0x06    /*!< Year register (Bits 7:0: BCD 00–99) */


/**
 * @DS1307_TIME_FORMAT
 */
#define TIME_FORMAT_12HOURS_AM      0       /*!< 12-hour clock format, AM period (Bit 6 = 1, Bit 5 = 0) */
#define TIME_FORMAT_12HOURS_PM      1       /*!< 12-hour clock format, PM period (Bit 6 = 1, Bit 5 = 1) */
#define TIME_FORMAT_24HOUR          2       /*!< 24-hour clock format (Bit 6 = 0) */


/**
 * @DS1307_DAY_OF_WEEK
 */
#define SUNDAY                      1       /*!< Day of week: Sunday (1) */
#define MONDAY                      2       /*!< Day of week: Monday (2) */
#define TUESDAY                     3       /*!< Day of week: Tuesday (3) */
#define WEDNESDAY                   4       /*!< Day of week: Wednesday (4) */
#define THURSDAY                    5       /*!< Day of week: Thursday (5) */
#define FIRDAY                      6       /*!< Day of week: Friday (6) */
#define SATURDAY                    7       /*!< Day of week: Saturday (7) */


/**
 * @brief Convert a numeric day-of-week value (1–7) to its uppercase name string
 *
 * @param x Day-of-week code (1 = SUNDAY .. 7 = SATURDAY) | @DS1307_DAY_OF_WEEK
 *
 * @return Constant string literal representing the day name, or "UNKNOWN" if out of range
 */
#define GET_DAY(x) ( \
    ((x) == 1) ? "SUNDAY"    : \
    ((x) == 2) ? "MONDAY"    : \
    ((x) == 3) ? "TUESDAY"   : \
    ((x) == 4) ? "WEDNESDAY" : \
    ((x) == 5) ? "THURSDAY"  : \
    ((x) == 6) ? "FRIDAY"    : \
    ((x) == 7) ? "SATURDAY"  : "UNKNOWN" \
)


/* =================================================== STRUCTURES =================================================== */

/**
 * @brief RTC calendar date structure
 *
 * @note Holds binary (non-BCD) calendar fields exchanged with DS1307 registers 0x03–0x06.
 */
typedef struct 
{
    uint8_t date;   /*!< Day of month (1–31) */
    uint8_t day;    /*!< Day of week (1–7)                  | Possible value: @DS1307_DAY_OF_WEEK */
    uint8_t month;  /*!< Month of year (1–12) */
    uint8_t year;   /*!< Two-digit year offset from 2000 (00–99) */
} RTC_Date_t;


/**
 * @brief RTC time-of-day structure
 *
 * @note Holds binary (non-BCD) time fields and hour format exchanged with DS1307 registers 0x00–0x02.
 */
typedef struct 
{
    uint8_t second;         /*!< Seconds (0–59) */
    uint8_t minute;         /*!< Minutes (0–59) */
    uint8_t hour;           /*!< Hours (0–23 in 24H mode, or 1–12 in 12H AM/PM mode) */
    uint8_t time_format;    /*!< 12-hour (AM/PM) or 24-hour format  | Possible value: @DS1307_TIME_FORMAT */
} RTC_Time_t;


/* ====================================================== APIs ====================================================== */

/**
 * @brief Initialize the DS1307 RTC and its underlying I2C interface
 *
 * @return uint8_t
 *         - 0 : Clock Halt (CH) bit is cleared; DS1307 crystal oscillator is running
 *         - 1 : Clock Halt (CH) bit remains set; RTC oscillator failed to start
 *
 * @details Configures the mapped I2C GPIO pins (Alternate Function 4, Open-Drain) and I2C
 *          peripheral in Standard mode (100 kHz), enables the I2C peripheral, writes 0x00
 *          to the Seconds register (0x00) to clear the Clock Halt (CH, bit 7) flag, and
 *          reads back bit 7 to verify that the oscillator is active.
 *
 * @note Clearing register 0x00 resets both the CH bit and the seconds counter to 00.
 *
 * Refer to:
 * - DS1307 Datasheet,  Timekeeper Registers (Register 0x00, Bit 7: Clock Halt)
 */
uint8_t DS1307_Init(void);


/**
 * @brief Program the current time of day into the DS1307 RTC
 *
 * @param pRTC_Time Pointer to an RTC_Time_t structure containing binary hour, minute,
 *                  second, and desired time format (@DS1307_TIME_FORMAT).
 *
 * @details Converts binary seconds (0–59), minutes (0–59), and hours (0–23 in 24-hour mode,
 *          or 1–12 in 12-hour mode) to packed BCD, encodes the 12/24-hour mode bit (bit 6)
 *          and AM/PM indicator bit (bit 5) in the Hours byte, and writes registers 0x00–0x02
 *          over I2C.
 *
 * @note Writing the BCD seconds value (0x00–0x59) keeps bit 7 (CH) cleared so the RTC
 *       oscillator continues running.
 *
 * Refer to:
 * - DS1307 Datasheet,  Timekeeper Registers (Registers 0x00–0x02)
 */
void DS1307_SetTime(RTC_Time_t *pRTC_Time);


/**
 * @brief Read the current time of day from the DS1307 RTC
 *
 * @param pRTC_Time Pointer to an RTC_Time_t structure where the decoded binary time
 *                  and detected time format (@DS1307_TIME_FORMAT) will be stored.
 *
 * @details Reads registers 0x00–0x02 over I2C, masks out the Clock Halt bit (bit 7 of
 *          Seconds), inspects bit 6 (12/24 select) and bit 5 (AM/PM indicator in 12-hour
 *          mode) of the Hours register to populate time_format, strips control bits, and
 *          converts the BCD fields to binary values.
 *
 * Refer to:
 * - DS1307 Datasheet,  Timekeeper Registers (Registers 0x00–0x02)
 */
void DS1307_GetTime(RTC_Time_t *pRTC_Time);


/**
 * @brief Program the current calendar date into the DS1307 RTC
 *
 * @param pRTC_Date Pointer to an RTC_Date_t structure containing binary day of week (1–7),
 *                  date (1–31), month (1–12), and 2-digit year (0–99).
 *
 * @details Validates field ranges, converts binary calendar fields into packed BCD, and
 *          writes the Day (0x03), Date (0x04), Month (0x05), and Year (0x06) registers
 *          over I2C.
 *
 * Refer to:
 * - DS1307 Datasheet,  Timekeeper Registers (Registers 0x03–0x06)
 */
void DS1307_SetDate(RTC_Date_t *pRTC_Date);


/**
 * @brief Read the current calendar date from the DS1307 RTC
 *
 * @param pRTC_Date Pointer to an RTC_Date_t structure where the decoded binary day of week,
 *                  date, month, and 2-digit year will be stored.
 *
 * @details Reads the Day (0x03), Date (0x04), Month (0x05), and Year (0x06) registers from
 *          the DS1307 over I2C and converts each packed BCD byte to binary.
 *
 * Refer to:
 * - DS1307 Datasheet,  Timekeeper Registers (Registers 0x03–0x06)
 */
void DS1307_GetDate(RTC_Date_t *pRTC_Date);

#endif /* INC_DS1307_H_ */