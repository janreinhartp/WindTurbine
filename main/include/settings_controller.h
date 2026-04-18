#ifndef _SETTINGS_CONTROLLER_H_
#define _SETTINGS_CONTROLLER_H_

/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "esp_err.h"
#include "esp_log.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
#define SETTINGS_TAG "SETTINGS"
#define SETTINGS_INFO(fmt, ...)  ESP_LOGI(SETTINGS_TAG, fmt, ##__VA_ARGS__)
#define SETTINGS_DEBUG(fmt, ...) ESP_LOGD(SETTINGS_TAG, fmt, ##__VA_ARGS__)
#define SETTINGS_ERROR(fmt, ...) ESP_LOGE(SETTINGS_TAG, fmt, ##__VA_ARGS__)

/* Function declarations */
void settings_controller_on_screen_init(void);

/*———————————————————————————————————————Variable declaration end——————————————-—————————————————————————*/
#endif
