#ifndef _GAUGES_CONTROLLER_H_
#define _GAUGES_CONTROLLER_H_

/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "esp_err.h"
#include "esp_log.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
#define GAUGES_TAG "GAUGES"
#define GAUGES_INFO(fmt, ...)  ESP_LOGI(GAUGES_TAG, fmt, ##__VA_ARGS__)
#define GAUGES_DEBUG(fmt, ...) ESP_LOGD(GAUGES_TAG, fmt, ##__VA_ARGS__)
#define GAUGES_ERROR(fmt, ...) ESP_LOGE(GAUGES_TAG, fmt, ##__VA_ARGS__)

/* Function declarations */
esp_err_t gauges_controller_start(void);
void gauges_controller_refresh_recent_table(void);

/*———————————————————————————————————————Variable declaration end——————————————-—————————————————————————*/
#endif
