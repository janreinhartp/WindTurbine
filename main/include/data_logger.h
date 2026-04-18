#ifndef _DATA_LOGGER_H_
#define _DATA_LOGGER_H_

/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "esp_err.h"
#include "esp_log.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
#define DATA_LOG_TAG "DATA_LOG"
#define DATA_LOG_INFO(fmt, ...)  ESP_LOGI(DATA_LOG_TAG, fmt, ##__VA_ARGS__)
#define DATA_LOG_DEBUG(fmt, ...) ESP_LOGD(DATA_LOG_TAG, fmt, ##__VA_ARGS__)
#define DATA_LOG_ERROR(fmt, ...) ESP_LOGE(DATA_LOG_TAG, fmt, ##__VA_ARGS__)

/* Function declarations */
esp_err_t data_logger_start(void);

/*———————————————————————————————————————Variable declaration end——————————————-—————————————————————————*/
#endif
