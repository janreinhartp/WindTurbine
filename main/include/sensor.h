#ifndef _SENSOR_H_
#define _SENSOR_H_

/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "esp_err.h"
#include "esp_log.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
#define SENSOR_TAG "SENSOR"
#define SENSOR_INFO(fmt, ...)  ESP_LOGI(SENSOR_TAG, fmt, ##__VA_ARGS__)
#define SENSOR_DEBUG(fmt, ...) ESP_LOGD(SENSOR_TAG, fmt, ##__VA_ARGS__)
#define SENSOR_ERROR(fmt, ...) ESP_LOGE(SENSOR_TAG, fmt, ##__VA_ARGS__)

/* 2-point calibration structure */
typedef struct {
    float raw1;     /* Sensor reading at calibration point 1 */
    float actual1;  /* Known physical value at point 1       */
    float raw2;     /* Sensor reading at calibration point 2 */
    float actual2;  /* Known physical value at point 2       */
} sensor_cal_t;

/* Function declarations */
esp_err_t sensor_init(void);

/* Take one INA219 sample and update the EMA-filtered values. Call once per cycle
 * from the owning task (gauges). */
void sensor_sample(void);

/* Calibrated, filtered readings from the last sensor_sample(). Do not advance the filter. */
float sensor_read_voltage(void);
float sensor_read_ampere(void);

/* Raw (uncalibrated) readings */
float sensor_read_raw_voltage(void);
float sensor_read_raw_ampere(void);

/* Calibration getters/setters */
void sensor_get_voltage_cal(sensor_cal_t *cal);
void sensor_set_voltage_cal(const sensor_cal_t *cal);
void sensor_get_ampere_cal(sensor_cal_t *cal);
void sensor_set_ampere_cal(const sensor_cal_t *cal);

/* NVS persistence */
esp_err_t sensor_save_cal_nvs(void);
esp_err_t sensor_load_cal_nvs(void);

/*———————————————————————————————————————Variable declaration end——————————————-—————————————————————————*/
#endif
