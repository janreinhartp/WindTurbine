#ifndef _BSP_PCNT_H_
#define _BSP_PCNT_H_

/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "esp_err.h"
#include "esp_log.h"
#include <stdint.h>
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
#define PCNT_TAG "PCNT"
#define PCNT_INFO(fmt, ...)  ESP_LOGI(PCNT_TAG, fmt, ##__VA_ARGS__)
#define PCNT_DEBUG(fmt, ...) ESP_LOGD(PCNT_TAG, fmt, ##__VA_ARGS__)
#define PCNT_ERROR(fmt, ...) ESP_LOGE(PCNT_TAG, fmt, ##__VA_ARGS__)

/* RPM sensor GPIOs (hall-effect sensors) */
#define PCNT_FAN_RPM_GPIO   4
#define PCNT_GEN_RPM_GPIO   3

#define PCNT_FAN_UNIT       0
#define PCNT_GEN_UNIT       1
#define PCNT_UNIT_COUNT     2

/* Function declarations */
esp_err_t pcnt_sensor_init(int gpio_num, int unit_index);
int       pcnt_get_rpm_count(int unit_index);
void      pcnt_clear_rpm(int unit_index);
uint32_t  pcnt_take_gpio_edge_count(int unit_index);

/*———————————————————————————————————————Variable declaration end——————————————-—————————————————————————*/
#endif
