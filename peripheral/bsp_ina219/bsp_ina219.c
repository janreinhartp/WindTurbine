/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "bsp_ina219.h"
#include "bsp_i2c.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
static i2c_master_dev_handle_t s_ina219_dev = NULL;
/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Internal functions————————————————————————————————————————————*/

/**
 * @brief Write a 16-bit value to an INA219 register
 */
static esp_err_t ina219_write_reg16(uint8_t reg, uint16_t value)
{
    uint8_t buf[3] = { reg, (uint8_t)(value >> 8), (uint8_t)(value & 0xFF) };
    return i2c_write(s_ina219_dev, buf, sizeof(buf));
}

/**
 * @brief Read a 16-bit value from an INA219 register
 */
static esp_err_t ina219_read_reg16(uint8_t reg, uint16_t *value)
{
    uint8_t buf[2] = {0};
    esp_err_t err = i2c_read_reg(s_ina219_dev, reg, buf, sizeof(buf));
    if (err == ESP_OK) {
        *value = ((uint16_t)buf[0] << 8) | buf[1];
    }
    return err;
}

/*———————————————————————————————————————Internal functions end——————————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t ina219_init(void)
{
    /* Register device on I2C bus */
    s_ina219_dev = i2c_dev_register(INA219_I2C_ADDR);
    if (s_ina219_dev == NULL) {
        INA219_ERROR("Failed to register INA219 on I2C bus");
        return ESP_FAIL;
    }
    INA219_INFO("INA219 registered at address 0x%02X", INA219_I2C_ADDR);

    /* Write configuration register */
    esp_err_t err = ina219_write_reg16(INA219_REG_CONFIG, INA219_CONFIG_32V_320MV);
    if (err != ESP_OK) {
        INA219_ERROR("Failed to write config register: %s", esp_err_to_name(err));
        return err;
    }

    /* Write calibration register */
    err = ina219_write_reg16(INA219_REG_CALIBRATION, INA219_CAL_VALUE);
    if (err != ESP_OK) {
        INA219_ERROR("Failed to write calibration register: %s", esp_err_to_name(err));
        return err;
    }

    INA219_INFO("INA219 initialized (32V, 3.2A, 0.1Ω shunt)");
    return ESP_OK;
}

float ina219_read_bus_voltage(void)
{
    uint16_t raw = 0;
    esp_err_t err = ina219_read_reg16(INA219_REG_BUS_VOLT, &raw);
    if (err != ESP_OK) {
        INA219_ERROR("Failed to read bus voltage: %s", esp_err_to_name(err));
        return -1.0f;
    }
    /* Bits [15:3] = voltage value, LSB = 4mV. Shift right by 3 and multiply by 0.004 */
    float voltage = (float)((int16_t)(raw >> 3)) * 0.004f;
    INA219_DEBUG("Bus voltage: %.3f V (raw=0x%04X)", voltage, raw);
    return voltage;
}

float ina219_read_current(void)
{
    uint16_t raw = 0;
    esp_err_t err = ina219_read_reg16(INA219_REG_CURRENT, &raw);
    if (err != ESP_OK) {
        INA219_ERROR("Failed to read current: %s", esp_err_to_name(err));
        return -1.0f;
    }
    float current = (float)((int16_t)raw) * INA219_CURRENT_LSB;
    INA219_DEBUG("Current: %.3f A (raw=0x%04X)", current, raw);
    return current;
}

float ina219_read_power(void)
{
    uint16_t raw = 0;
    esp_err_t err = ina219_read_reg16(INA219_REG_POWER, &raw);
    if (err != ESP_OK) {
        INA219_ERROR("Failed to read power: %s", esp_err_to_name(err));
        return -1.0f;
    }
    float power = (float)raw * INA219_POWER_LSB;
    INA219_DEBUG("Power: %.3f W (raw=0x%04X)", power, raw);
    return power;
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
