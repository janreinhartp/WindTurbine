#ifndef _BSP_INA219_H_
#define _BSP_INA219_H_

/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "esp_err.h"
#include "esp_log.h"
#include "driver/i2c_master.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
#define INA219_TAG "INA219"
#define INA219_INFO(fmt, ...)  ESP_LOGI(INA219_TAG, fmt, ##__VA_ARGS__)
#define INA219_DEBUG(fmt, ...) ESP_LOGD(INA219_TAG, fmt, ##__VA_ARGS__)
#define INA219_ERROR(fmt, ...) ESP_LOGE(INA219_TAG, fmt, ##__VA_ARGS__)

/* INA219 I2C address */
#define INA219_I2C_ADDR         0x40

/* INA219 Registers */
#define INA219_REG_CONFIG       0x00
#define INA219_REG_SHUNT_VOLT   0x01
#define INA219_REG_BUS_VOLT     0x02
#define INA219_REG_POWER        0x03
#define INA219_REG_CURRENT      0x04
#define INA219_REG_CALIBRATION  0x05

/* Configuration: BRNG=1(32V), PGA=3(±320mV), BADC=128avg(~68ms), SADC=128avg(~68ms), MODE=continuous */
/* 0x399F (single 12-bit sample) replaced with 0x3FFF (128-sample hardware averaging)                  */
/* Hardware averaging eliminates ADC noise seen when no load is connected                               */
#define INA219_CONFIG_32V_320MV 0x3FFF

/* Shunt resistor value in ohms */
#define INA219_SHUNT_OHMS       0.1f

/* Calibration value for 32V 3.2A range with 0.1ohm shunt */
/* Cal = trunc(0.04096 / (CurrentLSB * Rshunt))           */
/* CurrentLSB = MaxCurrent / 2^15 = 3.2 / 32768 ≈ 0.0000976 */
/* Cal = trunc(0.04096 / (0.0000976 * 0.1)) = 4194        */
#define INA219_CAL_VALUE        4194

/* LSB constants */
#define INA219_CURRENT_LSB      0.0000976563f   /* 3.2A / 32768 */
#define INA219_POWER_LSB        0.0019531250f   /* 20 * CurrentLSB */

/* Function declarations */
esp_err_t ina219_init(void);
float     ina219_read_bus_voltage(void);
float     ina219_read_current(void);
float     ina219_read_power(void);

/*———————————————————————————————————————Variable declaration end——————————————-—————————————————————————*/
#endif
