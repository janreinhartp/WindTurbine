/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "gauges_controller.h"
#include "sensor.h"
#include "pulse_controller.h"
#include "bsp_ds3231.h"
#include "bsp_sd.h"
#include "ui.h"
#include "lvgl.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/

#define GAUGES_TASK_NAME      "gauges_task"
#define GAUGES_TASK_STACK     8192
#define GAUGES_TASK_PRIORITY  2
#define GAUGES_PERIOD_MS      1000

/* Gauge ranges for percentage mapping */
#define VOLTAGE_MIN     0.0f
#define VOLTAGE_MAX     30.0f
#define AMPERE_MIN      0.0f
#define AMPERE_MAX      20.0f
#define RPM_MIN         0.0f
#define FAN_RPM_MAX     1500.0f
#define GEN_RPM_MAX     1200.0f
#define POWER_MIN       0.0f
#define POWER_MAX       500.0f
#define WIND_SPEED_MIN  0.0f
#define WIND_SPEED_MAX  20.0f

/* Chart configuration */
#define CHART_POINTS    20

/* Recent data table configuration */
#define RECENT_SAMPLE_COUNT 50
#define RECENT_TABLE_ROWS   (RECENT_SAMPLE_COUNT + 1)
#define RECENT_TABLE_COLS   8
#define FAN_RPM_RECORD_MIN  20.0f

typedef struct {
    ds3231_time_t time;
    float voltage;
    float ampere;
    float power;
    float fan_rpm;
    float gen_rpm;
    float wind_before;
    float wind_after;
} recent_sample_t;

static lv_chart_series_t *s_chart_voltage  = NULL;
static lv_chart_series_t *s_chart_ampere   = NULL;
static lv_chart_series_t *s_chart_fan_rpm  = NULL;
static lv_chart_series_t *s_chart_gen_rpm  = NULL;
static bool s_chart_initialized = false;
static recent_sample_t s_recent_samples[RECENT_SAMPLE_COUNT] = {0};
static uint32_t s_recent_next = 0;
static uint32_t s_recent_count = 0;
static bool s_recent_sd_loaded = false;
static TickType_t s_recent_next_sd_load_tick = 0;

/* Month abbreviations for time display */
static const char *s_months[] = {
    "", "Jan", "Feb", "Mar", "Apr", "May", "Jun",
    "Jul", "Aug", "Sep", "Oct", "Nov", "Dec"
};

/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Internal functions————————————————————————————————————————————*/

/**
 * @brief Map a value to 0-100 percentage for gauge arcs
 */
static int32_t map_to_percent(float value, float min_val, float max_val)
{
    if (value <= min_val) return 0;
    if (value >= max_val) return 100;
    return (int32_t)(((value - min_val) / (max_val - min_val)) * 100.0f);
}

static void format_timestamp(const ds3231_time_t *time, char *buf, size_t buf_size)
{
    if (time == NULL) {
        snprintf(buf, buf_size, "--");
        return;
    }

    snprintf(buf, buf_size, "%04d-%02d-%02d %02d:%02d:%02d",
             time->year, time->month, time->date,
             time->hours, time->minutes, time->seconds);
}

static bool should_record_recent_sample(float fan_rpm)
{
    return fan_rpm > FAN_RPM_RECORD_MIN;
}

static void reset_recent_samples(void)
{
    memset(s_recent_samples, 0, sizeof(s_recent_samples));
    s_recent_next = 0;
    s_recent_count = 0;
}

static void record_recent_sample(float voltage, float ampere, float power,
                                 float fan_rpm, float gen_rpm,
                                 float wind_before, float wind_after,
                                 const ds3231_time_t *time)
{
    if (!should_record_recent_sample(fan_rpm)) return;

    recent_sample_t *sample = &s_recent_samples[s_recent_next];

    if (time) {
        sample->time = *time;
    } else {
        sample->time = (ds3231_time_t){0};
    }
    sample->voltage = voltage;
    sample->ampere = ampere;
    sample->power = power;
    sample->fan_rpm = fan_rpm;
    sample->gen_rpm = gen_rpm;
    sample->wind_before = wind_before;
    sample->wind_after = wind_after;

    s_recent_next = (s_recent_next + 1) % RECENT_SAMPLE_COUNT;
    if (s_recent_count < RECENT_SAMPLE_COUNT) {
        s_recent_count++;
    }
}

static bool parse_recent_csv_line(char *line, recent_sample_t *sample)
{
    if (line == NULL || sample == NULL || strncmp(line, "Timestamp", 9) == 0) {
        return false;
    }

    char *saveptr = NULL;
    char *timestamp = strtok_r(line, ",", &saveptr);
    if (timestamp == NULL) return false;

    unsigned int year = 0;
    unsigned int month = 0;
    unsigned int date = 0;
    unsigned int hours = 0;
    unsigned int minutes = 0;
    unsigned int seconds = 0;
    if (sscanf(timestamp, "%u-%u-%u %u:%u:%u",
               &year, &month, &date, &hours, &minutes, &seconds) != 6) {
        return false;
    }

    float values[7] = {0};
    for (int i = 0; i < 7; i++) {
        char *field = strtok_r(NULL, ",", &saveptr);
        if (field == NULL) return false;
        values[i] = strtof(field, NULL);
    }

    if (!should_record_recent_sample(values[3])) return false;

    sample->time = (ds3231_time_t) {
        .seconds = (uint8_t)seconds,
        .minutes = (uint8_t)minutes,
        .hours = (uint8_t)hours,
        .date = (uint8_t)date,
        .month = (uint8_t)month,
        .year = (uint16_t)year,
    };
    sample->voltage = values[0];
    sample->ampere = values[1];
    sample->power = values[2];
    sample->fan_rpm = values[3];
    sample->gen_rpm = values[4];
    sample->wind_before = values[5];
    sample->wind_after = values[6];

    return true;
}

static void load_recent_samples_from_sd(const ds3231_time_t *time)
{
    if (s_recent_sd_loaded || time == NULL || !sd_is_mounted()) return;

    TickType_t now = xTaskGetTickCount();
    if (now < s_recent_next_sd_load_tick) return;
    s_recent_next_sd_load_tick = now + pdMS_TO_TICKS(5000);

    char path[64];
    snprintf(path, sizeof(path), "%s/%04d-%02d-%02d-log.csv",
             SD_MOUNT_POINT, time->year, time->month, time->date);

    FILE *file = fopen(path, "r");
    if (file == NULL) {
        GAUGES_DEBUG("Recent data log not found: %s", path);
        return;
    }

    char line[192];
    recent_sample_t loaded_samples[RECENT_SAMPLE_COUNT] = {0};
    uint32_t loaded_count = 0;

    while (fgets(line, sizeof(line), file) != NULL) {
        recent_sample_t sample = {0};
        if (parse_recent_csv_line(line, &sample)) {
            loaded_samples[loaded_count % RECENT_SAMPLE_COUNT] = sample;
            loaded_count++;
        }
    }

    fclose(file);

    if (loaded_count == 0) {
        GAUGES_INFO("Loaded 0 recent sample(s) from %s; will retry", path);
        return;
    }

    reset_recent_samples();

    uint32_t samples_to_copy = loaded_count < RECENT_SAMPLE_COUNT ? loaded_count : RECENT_SAMPLE_COUNT;
    uint32_t first_sample = loaded_count > RECENT_SAMPLE_COUNT ? loaded_count % RECENT_SAMPLE_COUNT : 0;
    for (uint32_t i = 0; i < samples_to_copy; i++) {
        recent_sample_t *sample = &loaded_samples[(first_sample + i) % RECENT_SAMPLE_COUNT];
        record_recent_sample(sample->voltage, sample->ampere, sample->power,
                             sample->fan_rpm, sample->gen_rpm,
                             sample->wind_before, sample->wind_after,
                             &sample->time);
    }

    s_recent_sd_loaded = true;
    GAUGES_INFO("Loaded %lu recent sample(s) from %s", (unsigned long)s_recent_count, path);
}

static void update_recent_table(void)
{
    if (ui_tblRecentData == NULL) return;

    char cell_value[24];

    lv_table_set_row_count(ui_tblRecentData, RECENT_TABLE_ROWS);
    lv_table_set_column_count(ui_tblRecentData, RECENT_TABLE_COLS);

    for (uint32_t row = 0; row < RECENT_SAMPLE_COUNT; row++) {
        uint32_t table_row = row + 1;
        if (row >= s_recent_count) {
            for (uint32_t col = 0; col < RECENT_TABLE_COLS; col++) {
                lv_table_set_cell_value(ui_tblRecentData, table_row, col, "");
            }
            continue;
        }

        uint32_t sample_index = (s_recent_next + RECENT_SAMPLE_COUNT - 1 - row) % RECENT_SAMPLE_COUNT;
        const recent_sample_t *sample = &s_recent_samples[sample_index];
        char timestamp[24];

        format_timestamp(&sample->time, timestamp, sizeof(timestamp));
        lv_table_set_cell_value(ui_tblRecentData, table_row, 0, timestamp);
        snprintf(cell_value, sizeof(cell_value), "%.2f", sample->voltage);
        lv_table_set_cell_value(ui_tblRecentData, table_row, 1, cell_value);
        snprintf(cell_value, sizeof(cell_value), "%.2f", sample->ampere);
        lv_table_set_cell_value(ui_tblRecentData, table_row, 2, cell_value);
        snprintf(cell_value, sizeof(cell_value), "%.0f", sample->power);
        lv_table_set_cell_value(ui_tblRecentData, table_row, 3, cell_value);
        snprintf(cell_value, sizeof(cell_value), "%.0f", sample->fan_rpm);
        lv_table_set_cell_value(ui_tblRecentData, table_row, 4, cell_value);
        snprintf(cell_value, sizeof(cell_value), "%.0f", sample->gen_rpm);
        lv_table_set_cell_value(ui_tblRecentData, table_row, 5, cell_value);
        snprintf(cell_value, sizeof(cell_value), "%.2f", sample->wind_before);
        lv_table_set_cell_value(ui_tblRecentData, table_row, 6, cell_value);
        snprintf(cell_value, sizeof(cell_value), "%.2f", sample->wind_after);
        lv_table_set_cell_value(ui_tblRecentData, table_row, 7, cell_value);
    }
}

void gauges_controller_refresh_recent_table(void)
{
    update_recent_table();
}

/**
 * @brief Style a data card with dark theme and colored accent border
 */
#define STYLE_DATA_CARD(card, lbl, val_lbl, accent_color) do { \
    if (card) { \
        lv_obj_set_style_bg_color(card, lv_color_hex(0x1A1A2E), LV_PART_MAIN | LV_STATE_DEFAULT); \
        lv_obj_set_style_bg_opa(card, 255, LV_PART_MAIN | LV_STATE_DEFAULT); \
        lv_obj_set_style_radius(card, 8, LV_PART_MAIN | LV_STATE_DEFAULT); \
        lv_obj_set_style_border_color(card, lv_color_hex(accent_color), LV_PART_MAIN | LV_STATE_DEFAULT); \
        lv_obj_set_style_border_opa(card, 255, LV_PART_MAIN | LV_STATE_DEFAULT); \
        lv_obj_set_style_border_width(card, 2, LV_PART_MAIN | LV_STATE_DEFAULT); \
        lv_obj_set_style_border_side(card, LV_BORDER_SIDE_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT); \
        lv_obj_set_style_pad_all(card, 5, LV_PART_MAIN | LV_STATE_DEFAULT); \
    } \
    if (lbl) { \
        lv_obj_set_style_text_color(lbl, lv_color_hex(accent_color), LV_PART_MAIN | LV_STATE_DEFAULT); \
    } \
    if (val_lbl) { \
        lv_obj_set_style_text_color(val_lbl, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT); \
    } \
} while (0)

/**
 * @brief Initialize the chart with 4 line series
 */
static void init_data_chart(void)
{
    if (ui_Chart1 == NULL || s_chart_initialized) return;

    /* Change chart to line type */
    lv_chart_set_type(ui_Chart1, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(ui_Chart1, CHART_POINTS);
    lv_chart_set_update_mode(ui_Chart1, LV_CHART_UPDATE_MODE_SHIFT);

    /* Dark chart styling */
    lv_obj_set_style_bg_color(ui_Chart1, lv_color_hex(0x1A1A2E), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Chart1, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_Chart1, lv_color_hex(0x2D2D44), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_line_color(ui_Chart1, lv_color_hex(0x2D2D44), LV_PART_MAIN | LV_STATE_DEFAULT);

    /* Axis label colors */
    if (ui_Chart1_Xaxis) lv_obj_set_style_text_color(ui_Chart1_Xaxis, lv_color_hex(0x808080), LV_PART_MAIN | LV_STATE_DEFAULT);
    if (ui_Chart1_Yaxis1) lv_obj_set_style_text_color(ui_Chart1_Yaxis1, lv_color_hex(0x808080), LV_PART_MAIN | LV_STATE_DEFAULT);
    if (ui_Chart1_Yaxis2) lv_obj_set_style_text_color(ui_Chart1_Yaxis2, lv_color_hex(0x808080), LV_PART_MAIN | LV_STATE_DEFAULT);

    /* Set Y-axis ranges */
    lv_chart_set_range(ui_Chart1, LV_CHART_AXIS_PRIMARY_Y, 0, 300);    /* Voltage / Ampere x10 */
    lv_chart_set_range(ui_Chart1, LV_CHART_AXIS_SECONDARY_Y, 0, 1500); /* Fan / generator RPM */

    /* Remove the default SquareLine-generated series */
    lv_chart_series_t *ser;
    while ((ser = lv_chart_get_series_next(ui_Chart1, NULL)) != NULL) {
        lv_chart_remove_series(ui_Chart1, ser);
    }

    /* Add our series */
    s_chart_voltage = lv_chart_add_series(ui_Chart1, lv_color_hex(0xF60707),
                                           LV_CHART_AXIS_PRIMARY_Y);
    s_chart_ampere  = lv_chart_add_series(ui_Chart1, lv_color_hex(0x0D06E9),
                                           LV_CHART_AXIS_PRIMARY_Y);
    s_chart_fan_rpm = lv_chart_add_series(ui_Chart1, lv_color_hex(0xF3E913),
                                           LV_CHART_AXIS_SECONDARY_Y);
    s_chart_gen_rpm = lv_chart_add_series(ui_Chart1, lv_color_hex(0x808080),
                                           LV_CHART_AXIS_SECONDARY_Y);

    /* Style data cards on the Data screen */
    STYLE_DATA_CARD(ui_FlowRate, ui_lblFlowRate, ui_lblFlowRateValue, 0xF3E913);
    STYLE_DATA_CARD(ui_Voltage,  ui_lblVoltage,  ui_lblVoltageValue,  0xF60707);
    STYLE_DATA_CARD(ui_Ampere,   ui_lblAmpere,   ui_lblAmpereValue,   0x0D06E9);
    STYLE_DATA_CARD(ui_Power,    ui_lblPower,     ui_lblPowerValue,    0x9B59B6);
    STYLE_DATA_CARD(ui_RPM,      ui_lblRpm,       ui_lblRpmValue,      0x2ECC71);

    if (ui_lblFlowRate) lv_label_set_text(ui_lblFlowRate, "Wind m/s");
    if (ui_lblRpm) lv_label_set_text(ui_lblRpm, "RPM Fan/Gen");

    /* Style BACK button dark theme on data screen */
    if (ui_btnDataBack) {
        lv_obj_set_style_radius(ui_btnDataBack, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(ui_btnDataBack, lv_color_hex(0x1A1A2E), LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    /* Chart is ready – make it visible */
    lv_obj_remove_flag(ui_Chart1, LV_OBJ_FLAG_HIDDEN);

    s_chart_initialized = true;
    GAUGES_INFO("Chart initialized with %d point window", CHART_POINTS);
}

/**
 * @brief Update all gauge and data UI elements
 */
static void update_ui(float voltage, float ampere, float power,
                       float fan_rpm, float gen_rpm,
                       float wind_before, float wind_after,
                       const ds3231_time_t *time)
{
    char buf[32];

    /* === Gauges Screen === */
    if (ui_gVoltage) {
        lv_arc_set_value(ui_gVoltage, map_to_percent(voltage, VOLTAGE_MIN, VOLTAGE_MAX));
    }
    if (ui_gVoltageValue) {
        snprintf(buf, sizeof(buf), "%.3f V", voltage);
        lv_label_set_text(ui_gVoltageValue, buf);
    }

    if (ui_gAmpere) {
        lv_arc_set_value(ui_gAmpere, map_to_percent(ampere, AMPERE_MIN, AMPERE_MAX));
    }
    if (ui_gAmpereValue) {
        snprintf(buf, sizeof(buf), "%.3f A", ampere);
        lv_label_set_text(ui_gAmpereValue, buf);
    }

    if (ui_titRpm) {
        lv_label_set_text(ui_titRpm, "GEN RPM");
    }
    if (ui_gRPM) {
        lv_arc_set_value(ui_gRPM, map_to_percent(gen_rpm, RPM_MIN, GEN_RPM_MAX));
    }
    if (ui_gRpmValue) {
        snprintf(buf, sizeof(buf), "%.1f RPM", gen_rpm);
        lv_label_set_text(ui_gRpmValue, buf);
    }

    if (ui_titFanRpm) {
        lv_label_set_text(ui_titFanRpm, "FAN RPM");
    }
    if (ui_gFanRPM) {
        lv_arc_set_value(ui_gFanRPM, map_to_percent(fan_rpm, RPM_MIN, FAN_RPM_MAX));
    }
    if (ui_gFanRpmValue) {
        snprintf(buf, sizeof(buf), "%.1f RPM", fan_rpm);
        lv_label_set_text(ui_gFanRpmValue, buf);
    }

    if (ui_gPower) {
        lv_arc_set_value(ui_gPower, map_to_percent(power, POWER_MIN, POWER_MAX));
    }
    if (ui_gPowerValue) {
        snprintf(buf, sizeof(buf), "%.0f W", power);
        lv_label_set_text(ui_gPowerValue, buf);
    }

    if (ui_titWaterFlow) {
        lv_label_set_text(ui_titWaterFlow, "WIND BEFORE");
    }
    if (ui_gWaterFlow) {
        lv_arc_set_value(ui_gWaterFlow, map_to_percent(wind_before, WIND_SPEED_MIN, WIND_SPEED_MAX));
    }
    if (ui_gWaterFlowValue) {
        snprintf(buf, sizeof(buf), "%.2f m/s", wind_before);
        lv_label_set_text(ui_gWaterFlowValue, buf);
    }

    if (ui_titWindAfter) {
        lv_label_set_text(ui_titWindAfter, "WIND AFTER");
    }
    if (ui_gWindAfter) {
        lv_arc_set_value(ui_gWindAfter, map_to_percent(wind_after, WIND_SPEED_MIN, WIND_SPEED_MAX));
    }
    if (ui_gWindAfterValue) {
        snprintf(buf, sizeof(buf), "%.2f m/s", wind_after);
        lv_label_set_text(ui_gWindAfterValue, buf);
    }

    /* === Data Screen === */
    if (ui_lblVoltageValue) {
        snprintf(buf, sizeof(buf), "%.3f V", voltage);
        lv_label_set_text(ui_lblVoltageValue, buf);
    }
    if (ui_lblAmpereValue) {
        snprintf(buf, sizeof(buf), "%.3f A", ampere);
        lv_label_set_text(ui_lblAmpereValue, buf);
    }
    if (ui_lblPowerValue) {
        snprintf(buf, sizeof(buf), "%.0f W", power);
        lv_label_set_text(ui_lblPowerValue, buf);
    }
    if (ui_lblRpmValue) {
        snprintf(buf, sizeof(buf), "%.0f / %.0f", fan_rpm, gen_rpm);
        lv_label_set_text(ui_lblRpmValue, buf);
    }
    if (ui_lblFlowRateValue) {
        snprintf(buf, sizeof(buf), "%.2f / %.2f", wind_before, wind_after);
        lv_label_set_text(ui_lblFlowRateValue, buf);
    }

    /* Update chart */
    if (s_chart_initialized && ui_Chart1) {
        lv_chart_set_next_value(ui_Chart1, s_chart_voltage, (int32_t)(voltage * 10.0f));
        lv_chart_set_next_value(ui_Chart1, s_chart_ampere,  (int32_t)(ampere * 10.0f));
        lv_chart_set_next_value(ui_Chart1, s_chart_fan_rpm, (int32_t)(fan_rpm));
        lv_chart_set_next_value(ui_Chart1, s_chart_gen_rpm, (int32_t)(gen_rpm));
    }

    update_recent_table();

    /* Update time display (reuse lblFlowRate label area for time - or create separate) */
    /* For now we log the time; the Data screen time label can be added later if needed */
    if (time) {
        GAUGES_DEBUG("Time: %02d-%s-%04d %02d:%02d:%02d",
                     time->date,
                     (time->month >= 1 && time->month <= 12) ? s_months[time->month] : "???",
                     time->year, time->hours, time->minutes, time->seconds);
    }
}

/**
 * @brief Main gauges task — runs every GAUGES_PERIOD_MS
 */
static void gauges_task(void *pvParameters)
{
    TickType_t last_wake = xTaskGetTickCount();

    GAUGES_INFO("Gauges task started (period=%dms)", GAUGES_PERIOD_MS);

    while (1) {
        /* Read sensors */
        float voltage   = sensor_read_voltage();
        float ampere    = sensor_read_ampere();
        float power     = (voltage >= 0.0f && ampere >= 0.0f) ? voltage * ampere : 0.0f;
        float fan_rpm     = pulse_controller_read_fan_rpm();
        float gen_rpm     = pulse_controller_read_gen_rpm();
        float wind_before = pulse_controller_read_wind_before();
        float wind_after  = pulse_controller_read_wind_after();

        /* Read RTC time */
        ds3231_time_t rtc_time = {0};
        ds3231_get_time(&rtc_time);

        GAUGES_DEBUG("V=%.3f A=%.3f P=%.0f FanRPM=%.1f GenRPM=%.1f WindBefore=%.2f WindAfter=%.2f",
                 voltage, ampere, power, fan_rpm, gen_rpm, wind_before, wind_after);

        load_recent_samples_from_sd(&rtc_time);
        record_recent_sample(voltage, ampere, power, fan_rpm, gen_rpm, wind_before, wind_after, &rtc_time);

        /* Update UI under LVGL lock */
        if (lvgl_port_lock(100)) {
            /* Initialize chart on first valid access */
            if (!s_chart_initialized) {
                init_data_chart();
            }
            update_ui(voltage, ampere, power, fan_rpm, gen_rpm, wind_before, wind_after, &rtc_time);
            lvgl_port_unlock();
        }

        /* Wait for exact period using vTaskDelayUntil */
        vTaskDelayUntil(&last_wake, pdMS_TO_TICKS(GAUGES_PERIOD_MS));
    }
}

/*———————————————————————————————————————Internal functions end——————————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t gauges_controller_start(void)
{
    BaseType_t ret = xTaskCreate(gauges_task,
                                  GAUGES_TASK_NAME,
                                  GAUGES_TASK_STACK,
                                  NULL,
                                  GAUGES_TASK_PRIORITY,
                                  NULL);
    if (ret != pdPASS) {
        GAUGES_ERROR("Failed to create gauges task");
        return ESP_FAIL;
    }

    GAUGES_INFO("Gauges controller started");
    return ESP_OK;
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
