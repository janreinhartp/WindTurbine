// main.c
#include "main.h"
#include "ui.h"
#include "sensor.h"
#include "pulse_controller.h"
#include "gauges_controller.h"
#include "data_logger.h"
#include "bsp_ds3231.h"
#include "bsp_sd.h"
#include "wifi_portal.h"
#include "web_export.h"
#include "nvs_flash.h"
#include "esp_lvgl_port.h"
#include <string.h>
#include <stdlib.h>

/* LDO channel handle */
static esp_ldo_channel_handle_t ldo3 = NULL;
static esp_ldo_channel_handle_t ldo4 = NULL;

/* Non-critical error message buffer */
static char s_init_errors[256] = {0};
static size_t s_init_err_len = 0;

/**
 * @brief Record a non-critical initialization error for display on Main Menu
 */
static void record_init_error(const char *module_name, esp_err_t err)
{
    int written = snprintf(s_init_errors + s_init_err_len,
                           sizeof(s_init_errors) - s_init_err_len,
                           "%s: %s\n", module_name, esp_err_to_name(err));
    if (written > 0) {
        s_init_err_len += (size_t)written;
    }
    MAIN_ERROR("[%s] init failed: %s", module_name, esp_err_to_name(err));
}

/**
 * @brief Critical initialization failure handler
 */
static void init_fail_handler(const char *module_name, esp_err_t err) {
    while (1) {
        MAIN_ERROR("[%s] CRITICAL init failed: %s", module_name, esp_err_to_name(err));
        vTaskDelay(pdMS_TO_TICKS(1000));
    }
}

/**
 * @brief Parse __DATE__ ("Apr 18 2026") and __TIME__ ("14:30:00") into ds3231_time_t
 *        and set the RTC if the current time is clearly invalid (year <= 2000).
 */
static void set_rtc_from_compile_time(void)
{
    ds3231_time_t now = {0};
    if (ds3231_get_time(&now) != ESP_OK) return;

    if (now.year > 2000) {
        MAIN_INFO("RTC already set: %04d-%02d-%02d %02d:%02d:%02d",
                  now.year, now.month, now.date, now.hours, now.minutes, now.seconds);
        return;
    }

    /* Parse __DATE__ e.g. "Apr 18 2026" */
    const char *compile_date = __DATE__;   /* "Mmm dd yyyy" */
    const char *compile_time = __TIME__;   /* "hh:mm:ss"    */

    static const char *months[] = {
        "Jan","Feb","Mar","Apr","May","Jun",
        "Jul","Aug","Sep","Oct","Nov","Dec"
    };

    ds3231_time_t t = {0};
    /* Month */
    for (int i = 0; i < 12; i++) {
        if (strncmp(compile_date, months[i], 3) == 0) {
            t.month = (uint8_t)(i + 1);
            break;
        }
    }
    /* Date (skip month + space, handle single-digit with leading space) */
    t.date = (uint8_t)atoi(compile_date + 4);
    /* Year */
    t.year = (uint16_t)atoi(compile_date + 7);
    /* Time */
    t.hours   = (uint8_t)atoi(compile_time);
    t.minutes = (uint8_t)atoi(compile_time + 3);
    t.seconds = (uint8_t)atoi(compile_time + 6);
    t.day = 1; /* Day-of-week not critical */

    MAIN_INFO("RTC was unset (year=%d). Setting from compile time: %04d-%02d-%02d %02d:%02d:%02d",
              now.year, t.year, t.month, t.date, t.hours, t.minutes, t.seconds);
    ds3231_set_time(&t);
}

/**
 * @brief System initialization (LDO + LCD + backlight + other hardware)
 */
static void system_init(void) {
    esp_err_t err = ESP_OK;

    // 1. Initialize LDO (required for screen)
    esp_ldo_channel_config_t ldo3_cof = {
        .chan_id = 3,
        .voltage_mv = 2500,
    };
    err = esp_ldo_acquire_channel(&ldo3_cof, &ldo3);
    if (err != ESP_OK) init_fail_handler("ldo3", err);

    esp_ldo_channel_config_t ldo4_cof = {
        .chan_id = 4,
        .voltage_mv = 3300,
    };
    err = esp_ldo_acquire_channel(&ldo4_cof, &ldo4);
    if (err != ESP_OK) init_fail_handler("ldo4", err);
    MAIN_INFO("LDO3 and LDO4 init success");

    // 2. Initialize NVS flash (needed for calibration data)
    MAIN_INFO("Initializing NVS flash...");
    err = nvs_flash_init();
    if (err == ESP_ERR_NVS_NO_FREE_PAGES || err == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        MAIN_INFO("NVS needs erase, erasing...");
        nvs_flash_erase();
        err = nvs_flash_init();
    }
    if (err != ESP_OK) init_fail_handler("NVS", err);
    MAIN_INFO("NVS flash init success");

    // 3. Initialize I2C (required for touch chip and sensors)
    MAIN_INFO("Initializing I2C...");
    err = i2c_init();
    if (err != ESP_OK) init_fail_handler("I2C", err);
    MAIN_INFO("I2C init success");

    // 4. Initialize touch panel (low-level driver)
    MAIN_INFO("Initializing touch panel...");
    err = touch_init();
    if (err != ESP_OK) init_fail_handler("Touch", err);
    MAIN_INFO("Touch panel init success");

    // 5. Initialize LCD hardware and LVGL
    err = display_init();
    if (err != ESP_OK) init_fail_handler("LCD", err);
    MAIN_INFO("LCD init success");

    // 6. Turn on LCD backlight
    err = set_lcd_blight(100);
    if (err != ESP_OK) init_fail_handler("LCD Backlight", err);
    MAIN_INFO("LCD backlight opened (brightness: 100)");

    // 7. Initialize LED control GPIO (GPIO48)
    MAIN_INFO("Initializing GPIO48 for LED...");
    err = gpio_extra_init();
    if (err != ESP_OK) init_fail_handler("GPIO48", err);
    gpio_extra_set_level(false);
    MAIN_INFO("LED initialized to OFF state");

    // 8. Initialize INA219 sensor + calibration (non-critical)
    MAIN_INFO("Initializing sensor (INA219)...");
    err = sensor_init();
    if (err != ESP_OK) {
        record_init_error("INA219", err);
    } else {
        MAIN_INFO("Sensor init success");
    }

    // 9. Initialize pulse controller for RPM (non-critical)
    MAIN_INFO("Initializing pulse controller (RPM)...");
    err = pulse_controller_init();
    if (err != ESP_OK) {
        record_init_error("PCNT/RPM", err);
    } else {
        MAIN_INFO("Pulse controller init success");
    }

    // 10. Initialize DS3231 RTC (non-critical)
    MAIN_INFO("Initializing DS3231 RTC...");
    err = ds3231_init();
    if (err != ESP_OK) {
        record_init_error("DS3231", err);
    } else {
        MAIN_INFO("DS3231 RTC init success");
        set_rtc_from_compile_time();
    }

    // 11. Initialize SD card (non-critical)
    MAIN_INFO("Initializing SD card...");
    err = sd_init();
    if (err != ESP_OK) {
        record_init_error("SD Card", err);
    } else {
        MAIN_INFO("SD card init success");
    }

    // 12. Wi-Fi hotspot + CSV download page (non-critical, ESP32-C6 via ESP-Hosted)
    MAIN_INFO("Starting Wi-Fi hotspot...");
    err = wifi_portal_start();
    if (err != ESP_OK) {
        record_init_error("Wi-Fi", err);
    } else {
        err = web_export_start();
        if (err != ESP_OK) {
            record_init_error("CSV web", err);
        } else {
            MAIN_INFO("CSV download page ready at %s", WIFI_PORTAL_URL);
        }
    }
}

void app_main(void)
{
    MAIN_INFO("Starting Wind Turbine Simulator...");

    // System initialization
    system_init();
    MAIN_INFO("System initialized successfully");

    // Initialize UI components (must hold LVGL lock — the port task is already running)
    if (lvgl_port_lock(0)) {
        ui_init();
        lvgl_port_unlock();
    }
    MAIN_INFO("UI initialized successfully");

    // Settings controller now hooks via ui_Settings_screen_init() (lazy loaded)

    // Start gauges update task
    gauges_controller_start();
    MAIN_INFO("Gauges controller started");

    // Start data logger task
    data_logger_start();
    MAIN_INFO("Data logger started");

    // Display any init errors on main menu if applicable
    if (s_init_err_len > 0) {
        MAIN_ERROR("Init errors detected:\n%s", s_init_errors);
    }

    MAIN_INFO("Wind Turbine Simulator running.");
}
