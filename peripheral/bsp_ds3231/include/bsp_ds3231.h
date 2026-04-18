#ifndef _BSP_DS3231_H_
#define _BSP_DS3231_H_

/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "esp_err.h"
#include "esp_log.h"
#include "driver/i2c_master.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
#define DS3231_TAG "DS3231"
#define DS3231_INFO(fmt, ...)  ESP_LOGI(DS3231_TAG, fmt, ##__VA_ARGS__)
#define DS3231_DEBUG(fmt, ...) ESP_LOGD(DS3231_TAG, fmt, ##__VA_ARGS__)
#define DS3231_ERROR(fmt, ...) ESP_LOGE(DS3231_TAG, fmt, ##__VA_ARGS__)

/* DS3231 I2C address */
#define DS3231_I2C_ADDR     0x68

/* DS3231 Registers */
#define DS3231_REG_SECONDS  0x00
#define DS3231_REG_MINUTES  0x01
#define DS3231_REG_HOURS    0x02
#define DS3231_REG_DAY      0x03
#define DS3231_REG_DATE     0x04
#define DS3231_REG_MONTH    0x05
#define DS3231_REG_YEAR     0x06
#define DS3231_REG_CONTROL  0x0E
#define DS3231_REG_STATUS   0x0F

/* Time structure */
typedef struct {
    uint8_t  seconds;   /* 0–59 */
    uint8_t  minutes;   /* 0–59 */
    uint8_t  hours;     /* 0–23 */
    uint8_t  day;       /* Day of week 1–7 */
    uint8_t  date;      /* Date of month 1–31 */
    uint8_t  month;     /* 1–12 */
    uint16_t year;      /* e.g. 2026 */
} ds3231_time_t;

/* Function declarations */
esp_err_t ds3231_init(void);
esp_err_t ds3231_get_time(ds3231_time_t *time);
esp_err_t ds3231_set_time(const ds3231_time_t *time);

/*———————————————————————————————————————Variable declaration end——————————————-—————————————————————————*/
#endif
