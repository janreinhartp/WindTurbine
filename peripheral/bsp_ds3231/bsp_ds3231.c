/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "bsp_ds3231.h"
#include "bsp_i2c.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
static i2c_master_dev_handle_t s_ds3231_dev = NULL;
/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Internal functions————————————————————————————————————————————*/

static uint8_t bcd_to_dec(uint8_t bcd)
{
    return ((bcd >> 4) * 10) + (bcd & 0x0F);
}

static uint8_t dec_to_bcd(uint8_t dec)
{
    return ((dec / 10) << 4) | (dec % 10);
}

/*———————————————————————————————————————Internal functions end——————————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t ds3231_init(void)
{
    s_ds3231_dev = i2c_dev_register(DS3231_I2C_ADDR);
    if (s_ds3231_dev == NULL) {
        DS3231_ERROR("Failed to register DS3231 on I2C bus");
        return ESP_FAIL;
    }
    DS3231_INFO("DS3231 registered at address 0x%02X", DS3231_I2C_ADDR);

    /* Verify communication by reading the status register */
    uint8_t status = 0;
    esp_err_t err = i2c_read_reg(s_ds3231_dev, DS3231_REG_STATUS, &status, 1);
    if (err != ESP_OK) {
        DS3231_ERROR("Failed to read status register: %s", esp_err_to_name(err));
        return err;
    }

    /* Check oscillator stop flag (OSF) — bit 7 */
    if (status & 0x80) {
        DS3231_ERROR("Oscillator was stopped — time may be invalid. Set time before use.");
    }

    DS3231_INFO("DS3231 initialized (status=0x%02X)", status);
    return ESP_OK;
}

esp_err_t ds3231_get_time(ds3231_time_t *time)
{
    if (time == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t buf[7] = {0};
    esp_err_t err = i2c_read_reg(s_ds3231_dev, DS3231_REG_SECONDS, buf, sizeof(buf));
    if (err != ESP_OK) {
        DS3231_ERROR("Failed to read time: %s", esp_err_to_name(err));
        return err;
    }

    time->seconds = bcd_to_dec(buf[0] & 0x7F);
    time->minutes = bcd_to_dec(buf[1] & 0x7F);
    time->hours   = bcd_to_dec(buf[2] & 0x3F);  /* 24-hour format mask */
    time->day     = bcd_to_dec(buf[3] & 0x07);
    time->date    = bcd_to_dec(buf[4] & 0x3F);
    time->month   = bcd_to_dec(buf[5] & 0x1F);
    time->year    = 2000 + bcd_to_dec(buf[6]);

    DS3231_DEBUG("Time: %04d-%02d-%02d %02d:%02d:%02d",
                 time->year, time->month, time->date,
                 time->hours, time->minutes, time->seconds);
    return ESP_OK;
}

esp_err_t ds3231_set_time(const ds3231_time_t *time)
{
    if (time == NULL) {
        return ESP_ERR_INVALID_ARG;
    }

    uint8_t buf[8];
    buf[0] = DS3231_REG_SECONDS;           /* Register start address */
    buf[1] = dec_to_bcd(time->seconds);
    buf[2] = dec_to_bcd(time->minutes);
    buf[3] = dec_to_bcd(time->hours);      /* 24-hour format */
    buf[4] = dec_to_bcd(time->day);
    buf[5] = dec_to_bcd(time->date);
    buf[6] = dec_to_bcd(time->month);
    buf[7] = dec_to_bcd((uint8_t)(time->year - 2000));

    esp_err_t err = i2c_write(s_ds3231_dev, buf, sizeof(buf));
    if (err != ESP_OK) {
        DS3231_ERROR("Failed to set time: %s", esp_err_to_name(err));
        return err;
    }

    /* Clear oscillator stop flag */
    uint8_t status = 0;
    err = i2c_read_reg(s_ds3231_dev, DS3231_REG_STATUS, &status, 1);
    if (err == ESP_OK && (status & 0x80)) {
        status &= ~0x80;
        i2c_write_reg(s_ds3231_dev, DS3231_REG_STATUS, status);
    }

    DS3231_INFO("Time set: %04d-%02d-%02d %02d:%02d:%02d",
                time->year, time->month, time->date,
                time->hours, time->minutes, time->seconds);
    return ESP_OK;
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
