#ifndef _BSP_SD_H_
#define _BSP_SD_H_

/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include <stdbool.h>
#include "esp_err.h"
#include "esp_log.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
#define SD_TAG "SD"
#define SD_INFO(fmt, ...)  ESP_LOGI(SD_TAG, fmt, ##__VA_ARGS__)
#define SD_DEBUG(fmt, ...) ESP_LOGD(SD_TAG, fmt, ##__VA_ARGS__)
#define SD_ERROR(fmt, ...) ESP_LOGE(SD_TAG, fmt, ##__VA_ARGS__)

/* SD card GPIO pins (CrowPanel 9" ESP32-P4 1-wire SDIO) */
#define SD_GPIO_CMD     44
#define SD_GPIO_CLK     43
#define SD_GPIO_D0      39

/* Mount point */
#define SD_MOUNT_POINT  "/sdcard"

/* Retry configuration — card power-up can take up to ~250 ms */
#define SD_INIT_RETRY_COUNT     3
#define SD_INIT_POWERUP_DELAY_MS 200   /* wait before first attempt       */
#define SD_INIT_RETRY_DELAY_MS   500   /* wait between subsequent attempts */

/* Function declarations */
esp_err_t sd_init(void);
bool      sd_is_mounted(void);

/* Hold around any FATFS access (fopen/fwrite/fread/fclose/opendir/stat).
 * Only valid after sd_init() has run. */
void      sd_lock(void);
void      sd_unlock(void);

/*———————————————————————————————————————Variable declaration end——————————————-—————————————————————————*/
#endif
