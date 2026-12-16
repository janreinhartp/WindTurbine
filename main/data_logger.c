/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "data_logger.h"
#include "sensor.h"
#include "pulse_controller.h"
#include "bsp_ds3231.h"
#include "bsp_sd.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <string.h>
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/

#define LOGGER_TASK_NAME      "data_logger"
#define LOGGER_TASK_STACK     8192
#define LOGGER_TASK_PRIORITY  5
#define LOGGER_PERIOD_MS      1000
#define LOGGER_CORE           1

#define LOG_CSV_HEADER  "Timestamp,Voltage(V),Current(mA),Power(mW),FanRPM,GeneratorRPM,WindSpeed_Before(m/s),WindSpeed_After(m/s)\n"
#define FAN_RPM_RECORD_MIN  20.0f

static char s_current_path[64] = {0};
static uint8_t s_current_date  = 0;
static uint8_t s_current_month = 0;
static uint16_t s_current_year = 0;

/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Internal functions————————————————————————————————————————————*/

/**
 * @brief Build the log file path from date: /sdcard/YYYY-MM-DD-log.csv
 */
static void build_log_path(const ds3231_time_t *time)
{
    snprintf(s_current_path, sizeof(s_current_path),
             "%s/%04d-%02d-%02d-log.csv",
             SD_MOUNT_POINT, time->year, time->month, time->date);
}

/**
 * @brief Ensure the correct log file is open for today's date.
 *        Creates a new file with CSV header if needed.
 */
static bool ensure_log_file(const ds3231_time_t *time)
{
    /* Check if date changed (daily rotation) */
    if (time->date != s_current_date || time->month != s_current_month ||
        time->year != s_current_year) {
        build_log_path(time);

        /* Check if file exists, if not write header */
        sd_lock();
        FILE *f = fopen(s_current_path, "r");
        if (f == NULL) {
            /* New file — write header */
            f = fopen(s_current_path, "w");
            if (f == NULL) {
                sd_unlock();
                DATA_LOG_ERROR("Failed to create log file: %s", s_current_path);
                return false;
            }
            fprintf(f, LOG_CSV_HEADER);
            fclose(f);
            sd_unlock();
            DATA_LOG_INFO("Created new log file: %s", s_current_path);
        } else {
            fclose(f);
            sd_unlock();
            DATA_LOG_INFO("Appending to existing log file: %s", s_current_path);
        }

        /* Only cache the date after successful file verification */
        s_current_date  = time->date;
        s_current_month = time->month;
        s_current_year  = time->year;
    }
    return true;
}

/**
 * @brief Data logger task — logs sensor data to SD card every second
 */
static void data_logger_task(void *pvParameters)
{
    TickType_t last_wake = xTaskGetTickCount();

    DATA_LOG_INFO("Data logger task started (period=%dms)", LOGGER_PERIOD_MS);

    while (1) {
        /* Wait for exact period */
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(LOGGER_PERIOD_MS));

        /* Check SD card is mounted */
        if (!sd_is_mounted()) {
            DATA_LOG_DEBUG("SD card not mounted, skipping log");
            continue;
        }

        /* Read RTC time */
        ds3231_time_t rtc_time = {0};
        esp_err_t err = ds3231_get_time(&rtc_time);
        if (err != ESP_OK) {
            DATA_LOG_ERROR("Failed to read RTC time");
            continue;
        }

        /* Ensure correct log file for today */
        if (!ensure_log_file(&rtc_time)) {
            continue;
        }

        /* Read sensor data */
        float voltage   = sensor_read_voltage();
        float current_a = sensor_read_ampere();

        /* Skip if voltage or current is negative (invalid reading) */
        if (voltage < 0.0f || current_a < 0.0f) {
            DATA_LOG_DEBUG("Invalid sensor reading (V=%.3f, mA=%.1f), skipping", voltage, current_a * 1000.0f);
            continue;
        }

        float current_ma  = current_a * 1000.0f;
        float power       = voltage * current_ma;
        /* Gauges task is the single owner that samples+clears PCNT; logger reads cached values. */
        float fan_rpm     = pulse_controller_get_last_fan_rpm();
        float gen_rpm     = pulse_controller_get_last_gen_rpm();
        float wind_before = pulse_controller_read_wind_before();
        float wind_after  = pulse_controller_read_wind_after();

        if (fan_rpm <= FAN_RPM_RECORD_MIN) {
            DATA_LOG_DEBUG("Fan RPM %.1f is at or below %.1f RPM, skipping log", fan_rpm, FAN_RPM_RECORD_MIN);
            continue;
        }

        /* Append to CSV file */
        sd_lock();
        FILE *f = fopen(s_current_path, "a");
        if (f == NULL) {
            sd_unlock();
            DATA_LOG_ERROR("Failed to open log file: %s", s_current_path);
            continue;
        }

        fprintf(f, "%04d-%02d-%02d %02d:%02d:%02d,%.3f,%.3f,%.3f,%.1f,%.1f,%.2f,%.2f\n",
            rtc_time.year, rtc_time.month, rtc_time.date,
                rtc_time.hours, rtc_time.minutes, rtc_time.seconds,
            voltage, current_ma, power, fan_rpm, gen_rpm, wind_before, wind_after);
        fflush(f);
        fclose(f);
        sd_unlock();

        /* Also log to serial console */
        DATA_LOG_INFO("%04d-%02d-%02d %02d:%02d:%02d | V=%.3f mA=%.1f PmW=%.3f FanRPM=%.1f GenRPM=%.1f WindBefore=%.2f WindAfter=%.2f",
                  rtc_time.year, rtc_time.month, rtc_time.date,
                      rtc_time.hours, rtc_time.minutes, rtc_time.seconds,
                  voltage, current_ma, power, fan_rpm, gen_rpm, wind_before, wind_after);
    }
}

/*———————————————————————————————————————Internal functions end——————————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t data_logger_start(void)
{
    BaseType_t ret = xTaskCreatePinnedToCore(data_logger_task,
                                              LOGGER_TASK_NAME,
                                              LOGGER_TASK_STACK,
                                              NULL,
                                              LOGGER_TASK_PRIORITY,
                                              NULL,
                                              LOGGER_CORE);
    if (ret != pdPASS) {
        DATA_LOG_ERROR("Failed to create data logger task");
        return ESP_FAIL;
    }

    DATA_LOG_INFO("Data logger started (core=%d)", LOGGER_CORE);
    return ESP_OK;
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
