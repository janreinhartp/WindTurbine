#ifndef _PULSE_CONTROLLER_H_
#define _PULSE_CONTROLLER_H_

/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "esp_err.h"
#include "esp_log.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
#define PULSE_TAG "PULSE"
#define PULSE_INFO(fmt, ...)  ESP_LOGI(PULSE_TAG, fmt, ##__VA_ARGS__)
#define PULSE_DEBUG(fmt, ...) ESP_LOGD(PULSE_TAG, fmt, ##__VA_ARGS__)
#define PULSE_ERROR(fmt, ...) ESP_LOGE(PULSE_TAG, fmt, ##__VA_ARGS__)

/* Function declarations */
esp_err_t pulse_controller_init(void);

/* Read derived values (call once per sample period, internally clears count) */
float pulse_controller_read_fan_rpm(void);
float pulse_controller_read_gen_rpm(void);
float pulse_controller_read_wind_before(void);
float pulse_controller_read_wind_after(void);
float pulse_controller_get_last_fan_rpm(void);
float pulse_controller_get_last_gen_rpm(void);

typedef struct {
	float rpm1;
	float actual1;
	float rpm2;
	float actual2;
} pulse_wind_cal_t;

/* Legacy aliases retained for existing UI code while migration completes */
float pulse_controller_read_rpm(void);
float pulse_controller_read_wind_flow(void);

/* Configuration getters/setters */
float pulse_controller_get_wind_before_factor(void);
float pulse_controller_get_wind_after_factor(void);
void  pulse_controller_set_wind_before_factor(float factor);
void  pulse_controller_set_wind_after_factor(float factor);
void  pulse_controller_get_wind_before_cal(pulse_wind_cal_t *cal);
void  pulse_controller_get_wind_after_cal(pulse_wind_cal_t *cal);
void  pulse_controller_set_wind_before_cal(const pulse_wind_cal_t *cal);
void  pulse_controller_set_wind_after_cal(const pulse_wind_cal_t *cal);
float pulse_controller_get_fan_ppr(void);
float pulse_controller_get_gen_ppr(void);
void  pulse_controller_set_fan_ppr(float ppr);
void  pulse_controller_set_gen_ppr(float ppr);

/* Legacy config aliases */
float pulse_controller_get_flow_factor(void);
void  pulse_controller_set_flow_factor(float factor);
float pulse_controller_get_rpm_ppr(void);
void  pulse_controller_set_rpm_ppr(float ppr);

/* NVS persistence */
esp_err_t pulse_controller_save_nvs(void);
esp_err_t pulse_controller_load_nvs(void);

/*———————————————————————————————————————Variable declaration end——————————————-—————————————————————————*/
#endif
