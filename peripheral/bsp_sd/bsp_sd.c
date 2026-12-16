/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "bsp_sd.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdmmc_host.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "freertos/semphr.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
static bool s_mounted = false;
static sdmmc_card_t *s_card = NULL;
/* Serializes all FATFS access: data logger writes and CSV web downloads. */
static SemaphoreHandle_t s_sd_mutex = NULL;
/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t sd_init(void)
{
    if (s_mounted) {
        SD_INFO("SD card already mounted");
        return ESP_OK;
    }

    SD_INFO("Initializing SD card (1-wire SDIO)...");

    if (s_sd_mutex == NULL) {
        s_sd_mutex = xSemaphoreCreateMutex();
        if (s_sd_mutex == NULL) {
            SD_ERROR("Failed to create SD mutex");
            return ESP_ERR_NO_MEM;
        }
    }

    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024,
    };

    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    /* SDMMC_HOST_DEFAULT() picks slot 1, but slot 1 belongs to the ESP32-C6 Wi-Fi link
     * (ESP-Hosted, GPIO 14/15/18/19). The TF card is wired to slot 0's fixed pins (GPIO 39/43/44).
     * Mounting it on slot 1 makes the C6 handshake time out (sdmmc_io_rw_direct returns 0x107). */
    host.slot = SDMMC_HOST_SLOT_0;
    /* Restrict to 1-bit, no-DDR mode.
     * SDMMC_HOST_DEFAULT() enables DDR and 4/8-bit flags which can cause
     * sdmmc_host_clock_update_command to time out on the ESP32-P4 when the
     * CMD/D0 lines are driven only by the weak internal pull-ups. */
    host.flags = SDMMC_HOST_FLAG_1BIT;
    host.max_freq_khz = SDMMC_FREQ_DEFAULT;

    sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT();
    slot_config.width = 1;
    slot_config.clk = SD_GPIO_CLK;
    slot_config.cmd = SD_GPIO_CMD;
    slot_config.d0  = SD_GPIO_D0;
    slot_config.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

    /* Allow the SD card's internal power-up sequence to complete */
    vTaskDelay(pdMS_TO_TICKS(SD_INIT_POWERUP_DELAY_MS));

    esp_err_t err = ESP_FAIL;
    for (int attempt = 1; attempt <= SD_INIT_RETRY_COUNT; attempt++) {
        err = esp_vfs_fat_sdmmc_mount(SD_MOUNT_POINT, &host, &slot_config,
                                      &mount_config, &s_card);
        if (err == ESP_OK) break;
        SD_ERROR("Mount attempt %d/%d failed: %s",
                 attempt, SD_INIT_RETRY_COUNT, esp_err_to_name(err));
        if (attempt < SD_INIT_RETRY_COUNT) {
            vTaskDelay(pdMS_TO_TICKS(SD_INIT_RETRY_DELAY_MS));
        }
    }

    if (err != ESP_OK) {
        if (err == ESP_FAIL) {
            SD_ERROR("Failed to mount filesystem on SD card");
        } else {
            SD_ERROR("Failed to initialize SD card: %s", esp_err_to_name(err));
        }
        s_mounted = false;
        return err;
    }

    s_mounted = true;
    SD_INFO("SD card mounted at %s", SD_MOUNT_POINT);
    sdmmc_card_print_info(stdout, s_card);
    return ESP_OK;
}

bool sd_is_mounted(void)
{
    return s_mounted;
}

void sd_lock(void)
{
    if (s_sd_mutex != NULL) {
        xSemaphoreTake(s_sd_mutex, portMAX_DELAY);
    }
}

void sd_unlock(void)
{
    if (s_sd_mutex != NULL) {
        xSemaphoreGive(s_sd_mutex);
    }
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
