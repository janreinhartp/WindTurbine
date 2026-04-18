#ifndef _BSP_PCNT_H_
#define _BSP_PCNT_H_

/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "esp_err.h"
#include "esp_log.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
#define PCNT_TAG "PCNT"
#define PCNT_INFO(fmt, ...)  ESP_LOGI(PCNT_TAG, fmt, ##__VA_ARGS__)
#define PCNT_DEBUG(fmt, ...) ESP_LOGD(PCNT_TAG, fmt, ##__VA_ARGS__)
#define PCNT_ERROR(fmt, ...) ESP_LOGE(PCNT_TAG, fmt, ##__VA_ARGS__)

/* RPM sensor GPIO (hall-effect sensor) */
#define PCNT_RPM_GPIO   4

/* Function declarations */
esp_err_t pcnt_sensor_init(void);
int       pcnt_get_rpm_count(void);
void      pcnt_clear_rpm(void);

/*———————————————————————————————————————Variable declaration end——————————————-—————————————————————————*/
#endif
