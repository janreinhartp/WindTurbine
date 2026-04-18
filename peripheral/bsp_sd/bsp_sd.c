/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "bsp_sd.h"
#include "esp_vfs_fat.h"
#include "sdmmc_cmd.h"
#include "driver/sdmmc_host.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
static bool s_mounted = false;
static sdmmc_card_t *s_card = NULL;
/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t sd_init(void)
{
    if (s_mounted) {
        SD_INFO("SD card already mounted");
        return ESP_OK;
    }

    SD_INFO("Initializing SD card (1-wire SDIO)...");

    esp_vfs_fat_sdmmc_mount_config_t mount_config = {
        .format_if_mount_failed = false,
        .max_files = 5,
        .allocation_unit_size = 16 * 1024,
    };

    sdmmc_host_t host = SDMMC_HOST_DEFAULT();
    host.max_freq_khz = SDMMC_FREQ_DEFAULT;

    sdmmc_slot_config_t slot_config = SDMMC_SLOT_CONFIG_DEFAULT();
    slot_config.width = 1;  /* 1-wire mode */
    slot_config.clk = SD_GPIO_CLK;
    slot_config.cmd = SD_GPIO_CMD;
    slot_config.d0  = SD_GPIO_D0;
    slot_config.flags |= SDMMC_SLOT_FLAG_INTERNAL_PULLUP;

    esp_err_t err = esp_vfs_fat_sdmmc_mount(SD_MOUNT_POINT, &host, &slot_config,
                                             &mount_config, &s_card);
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

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
