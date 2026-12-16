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
#define AMPERE_MIN_MA   0.0f
#define AMPERE_MAX_MA   3200.0f
#define RPM_MIN         0.0f
#define FAN_RPM_MAX     1500.0f
#define GEN_RPM_MAX     1200.0f
#define POWER_MIN       0.0f
#define POWER_MAX       500.0f
#define WIND_SPEED_MIN  0.0f
#define WIND_SPEED_MAX  20.0f

/* Chart configuration */
#define CHART_POINTS    20
/* Starting axis tops. Each axis then scales automatically to the largest value in the window. */
#define CHART_LOW_RANGE_MAX           20   /* V, mA, wind (left axis, top chart) */
#define CHART_POWER_MAX_MW           30    /* power mW (right axis, top chart) */
#define CHART_WIND_MAX_MS            10
#define CHART_FAN_RPM_MAX          1800
#define CHART_GEN_RPM_MAX          1500
/* Smallest top an axis can shrink to, so idle readings near zero stay readable. */
#define CHART_LOW_MIN_TOP            10
#define CHART_POWER_MIN_TOP          10
#define CHART_RPM_MIN_TOP           100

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

static lv_obj_t *s_chart_electrical = NULL;
static lv_obj_t *s_chart_motion = NULL;
static lv_obj_t *s_chart_motion_yaxis_left = NULL;
static lv_obj_t *s_chart_motion_yaxis_right = NULL;
static lv_chart_series_t *s_chart_voltage     = NULL;
static lv_chart_series_t *s_chart_ampere_ma   = NULL;
static lv_chart_series_t *s_chart_power_mw    = NULL;
static lv_chart_series_t *s_chart_wind_before = NULL;
static lv_chart_series_t *s_chart_wind_after  = NULL;
static lv_chart_series_t *s_chart_fan_rpm     = NULL;
static lv_chart_series_t *s_chart_gen_rpm     = NULL;
static bool s_chart_initialized = false;
/* Current axis tops, so ranges are only changed when they need to be. */
static int32_t s_top_low   = CHART_LOW_RANGE_MAX;
static int32_t s_top_power = CHART_POWER_MAX_MW;
static int32_t s_top_fan   = CHART_FAN_RPM_MAX;
static int32_t s_top_gen   = CHART_GEN_RPM_MAX;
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
    /* Backward compatible parsing: old CSVs store amps, new CSVs store milliamps. */
    sample->ampere = (values[1] > 10.0f) ? (values[1] / 1000.0f) : values[1];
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
    lv_table_set_cell_value(ui_tblRecentData, 0, 0, "Time");
    lv_table_set_cell_value(ui_tblRecentData, 0, 1, "V");
    lv_table_set_cell_value(ui_tblRecentData, 0, 2, "mA");
    lv_table_set_cell_value(ui_tblRecentData, 0, 3, "mW");
    lv_table_set_cell_value(ui_tblRecentData, 0, 4, "Fan RPM");
    lv_table_set_cell_value(ui_tblRecentData, 0, 5, "Gen RPM");
    lv_table_set_cell_value(ui_tblRecentData, 0, 6, "Wind In");
    lv_table_set_cell_value(ui_tblRecentData, 0, 7, "Wind Out");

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
        snprintf(cell_value, sizeof(cell_value), "%.1f", sample->ampere * 1000.0f);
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
    if (lvgl_port_lock(100)) {
        update_recent_table();
        lvgl_port_unlock();
    }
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

/* Rounds v up to a tidy axis top: 10, 12, 15, 20, 25, 30, 40, 50, 60, 80 x 10^n. */
static int32_t chart_nice_top(int32_t v, int32_t min_top)
{
    static const int32_t steps[] = {10, 12, 15, 20, 25, 30, 40, 50, 60, 80, 100};
    if (v < min_top) v = min_top;

    int32_t mag = 1;
    while (mag <= INT32_MAX / 1000 && v > mag * 100) mag *= 10;
    for (size_t i = 0; i < sizeof(steps) / sizeof(steps[0]); i++) {
        if (steps[i] * mag >= v) {
            return (steps[i] * mag < min_top) ? min_top : steps[i] * mag;
        }
    }
    return 100 * mag;
}

/* Largest plotted value of a series (empty slots ignored). */
static int32_t chart_series_max(lv_obj_t *chart, lv_chart_series_t *ser)
{
    if (chart == NULL || ser == NULL) return 0;
    int32_t *y = lv_chart_get_y_array(chart, ser);
    uint32_t n = lv_chart_get_point_count(chart);
    int32_t max = 0;
    for (uint32_t i = 0; y != NULL && i < n; i++) {
        if (y[i] != LV_CHART_POINT_NONE && y[i] > max) max = y[i];
    }
    return max;
}

/* Sets an axis (and its scale labels) so data_max plus 10% headroom fits. */
static void chart_autoscale_axis(lv_obj_t *chart, lv_chart_axis_t axis, lv_obj_t *scale,
                                 int32_t data_max, int32_t min_top, int32_t *current_top)
{
    int32_t top = chart_nice_top(data_max + data_max / 10, min_top);
    if (top == *current_top) return;
    *current_top = top;
    lv_chart_set_range(chart, axis, 0, top);
    if (scale) lv_scale_set_range(scale, 0, top);
}

static void chart_autoscale_all(void)
{
    if (s_chart_electrical) {
        int32_t low_max = chart_series_max(s_chart_electrical, s_chart_voltage);
        int32_t m = chart_series_max(s_chart_electrical, s_chart_ampere_ma);
        if (m > low_max) low_max = m;
        m = chart_series_max(s_chart_electrical, s_chart_wind_before);
        if (m > low_max) low_max = m;
        m = chart_series_max(s_chart_electrical, s_chart_wind_after);
        if (m > low_max) low_max = m;

        chart_autoscale_axis(s_chart_electrical, LV_CHART_AXIS_PRIMARY_Y, ui_Chart1_Yaxis1,
                             low_max, CHART_LOW_MIN_TOP, &s_top_low);
        chart_autoscale_axis(s_chart_electrical, LV_CHART_AXIS_SECONDARY_Y, ui_Chart1_Yaxis2,
                             chart_series_max(s_chart_electrical, s_chart_power_mw),
                             CHART_POWER_MIN_TOP, &s_top_power);
    }
    if (s_chart_motion) {
        chart_autoscale_axis(s_chart_motion, LV_CHART_AXIS_PRIMARY_Y, s_chart_motion_yaxis_left,
                             chart_series_max(s_chart_motion, s_chart_fan_rpm),
                             CHART_RPM_MIN_TOP, &s_top_fan);
        chart_autoscale_axis(s_chart_motion, LV_CHART_AXIS_SECONDARY_Y, s_chart_motion_yaxis_right,
                             chart_series_max(s_chart_motion, s_chart_gen_rpm),
                             CHART_RPM_MIN_TOP, &s_top_gen);
    }
}

/**
 * @brief Initialize the chart with 4 line series
 */
static void init_data_chart(void)
{
    if (ui_Chart1 == NULL || s_chart_initialized) return;

    s_chart_electrical = ui_Chart1;
    s_top_low   = CHART_LOW_RANGE_MAX;
    s_top_power = CHART_POWER_MAX_MW;
    s_top_fan   = CHART_FAN_RPM_MAX;
    s_top_gen   = CHART_GEN_RPM_MAX;

    /* Top chart: low-range data (Voltage + Current + Wind) */
    lv_obj_set_width(s_chart_electrical, 650);
    lv_obj_set_height(s_chart_electrical, 250);
    lv_obj_set_x(s_chart_electrical, -142);
    lv_obj_set_y(s_chart_electrical, -136);
    lv_obj_set_align(s_chart_electrical, LV_ALIGN_CENTER);
    lv_obj_remove_flag(s_chart_electrical, LV_OBJ_FLAG_SCROLLABLE);
    lv_chart_set_type(s_chart_electrical, LV_CHART_TYPE_LINE);
    lv_chart_set_point_count(s_chart_electrical, CHART_POINTS);
    lv_chart_set_update_mode(s_chart_electrical, LV_CHART_UPDATE_MODE_SHIFT);
    lv_chart_set_range(s_chart_electrical, LV_CHART_AXIS_PRIMARY_Y, 0, CHART_LOW_RANGE_MAX);
    lv_chart_set_range(s_chart_electrical, LV_CHART_AXIS_SECONDARY_Y, 0, CHART_POWER_MAX_MW);

    lv_obj_set_style_bg_color(s_chart_electrical, lv_color_hex(0x1A1A2E), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(s_chart_electrical, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(s_chart_electrical, lv_color_hex(0x2D2D44), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_line_color(s_chart_electrical, lv_color_hex(0x2D2D44), LV_PART_MAIN | LV_STATE_DEFAULT);

    if (ui_Chart1_Xaxis) lv_obj_set_style_text_color(ui_Chart1_Xaxis, lv_color_hex(0x808080), LV_PART_MAIN | LV_STATE_DEFAULT);
    if (ui_Chart1_Yaxis1) {
        lv_obj_set_style_text_color(ui_Chart1_Yaxis1, lv_color_hex(0x808080), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_scale_set_range(ui_Chart1_Yaxis1, 0, CHART_LOW_RANGE_MAX);
    }
    if (ui_Chart1_Yaxis2) {
        lv_obj_set_style_text_color(ui_Chart1_Yaxis2, lv_color_hex(0x9B59B6), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_scale_set_range(ui_Chart1_Yaxis2, 0, CHART_POWER_MAX_MW);
    }

    lv_chart_series_t *ser;
    while ((ser = lv_chart_get_series_next(s_chart_electrical, NULL)) != NULL) {
        lv_chart_remove_series(s_chart_electrical, ser);
    }

    s_chart_voltage = lv_chart_add_series(s_chart_electrical, lv_color_hex(0xF60707),
                                          LV_CHART_AXIS_PRIMARY_Y);
    s_chart_ampere_ma = lv_chart_add_series(s_chart_electrical, lv_color_hex(0x0D06E9),
                                            LV_CHART_AXIS_PRIMARY_Y);
    s_chart_wind_before = lv_chart_add_series(s_chart_electrical, lv_color_hex(0xF3E913),
                                              LV_CHART_AXIS_PRIMARY_Y);
    s_chart_wind_after = lv_chart_add_series(s_chart_electrical, lv_color_hex(0x2ECC71),
                                             LV_CHART_AXIS_PRIMARY_Y);
    s_chart_power_mw = lv_chart_add_series(s_chart_electrical, lv_color_hex(0x9B59B6),
                                           LV_CHART_AXIS_SECONDARY_Y);

    /* Bottom chart: RPM data (fan + generator) */
    if (ui_Data) {
        s_chart_motion = lv_chart_create(ui_Data);
        lv_obj_set_width(s_chart_motion, 650);
        lv_obj_set_height(s_chart_motion, 250);
        lv_obj_set_x(s_chart_motion, -142);
        lv_obj_set_y(s_chart_motion, 136);
        lv_obj_set_align(s_chart_motion, LV_ALIGN_CENTER);
        lv_obj_add_flag(s_chart_motion, LV_OBJ_FLAG_OVERFLOW_VISIBLE);
        lv_obj_remove_flag(s_chart_motion, LV_OBJ_FLAG_SCROLLABLE);

        lv_chart_set_type(s_chart_motion, LV_CHART_TYPE_LINE);
        lv_chart_set_point_count(s_chart_motion, CHART_POINTS);
        lv_chart_set_update_mode(s_chart_motion, LV_CHART_UPDATE_MODE_SHIFT);
        lv_chart_set_range(s_chart_motion, LV_CHART_AXIS_PRIMARY_Y, 0, CHART_FAN_RPM_MAX);
        lv_chart_set_range(s_chart_motion, LV_CHART_AXIS_SECONDARY_Y, 0, CHART_GEN_RPM_MAX);

        lv_obj_set_style_bg_color(s_chart_motion, lv_color_hex(0x1A1A2E), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_opa(s_chart_motion, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_border_color(s_chart_motion, lv_color_hex(0x2D2D44), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_line_color(s_chart_motion, lv_color_hex(0x2D2D44), LV_PART_MAIN | LV_STATE_DEFAULT);

        s_chart_fan_rpm = lv_chart_add_series(s_chart_motion, lv_color_hex(0x4D7DD3),
                                              LV_CHART_AXIS_PRIMARY_Y);
        s_chart_gen_rpm = lv_chart_add_series(s_chart_motion, lv_color_hex(0x808080),
                                              LV_CHART_AXIS_SECONDARY_Y);

        /* Add numeric Y scales so RPM chart shows ticks/labels like the generated chart. */
        s_chart_motion_yaxis_left = lv_scale_create(s_chart_motion);
        lv_scale_set_mode(s_chart_motion_yaxis_left, LV_SCALE_MODE_VERTICAL_LEFT);
        lv_obj_set_size(s_chart_motion_yaxis_left, 50, lv_pct(100));
        lv_obj_set_align(s_chart_motion_yaxis_left, LV_ALIGN_LEFT_MID);
        lv_obj_set_x(s_chart_motion_yaxis_left,
                     -50 - lv_obj_get_style_pad_left(s_chart_motion, LV_PART_MAIN)
                     - lv_obj_get_style_border_width(s_chart_motion, LV_PART_MAIN) + 2);
        lv_obj_set_style_line_width(s_chart_motion_yaxis_left, 0, LV_PART_MAIN);
        lv_obj_set_style_line_width(s_chart_motion_yaxis_left, 1, LV_PART_ITEMS);
        lv_obj_set_style_line_width(s_chart_motion_yaxis_left, 1, LV_PART_INDICATOR);
        lv_obj_set_style_length(s_chart_motion_yaxis_left, 5, LV_PART_ITEMS);
        lv_obj_set_style_length(s_chart_motion_yaxis_left, 10, LV_PART_INDICATOR);
        lv_obj_set_style_text_color(s_chart_motion_yaxis_left, lv_color_hex(0x4D7DD3), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_opa(s_chart_motion_yaxis_left, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_align(s_chart_motion_yaxis_left, LV_TEXT_ALIGN_AUTO, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(s_chart_motion_yaxis_left, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_scale_set_range(s_chart_motion_yaxis_left, 0, CHART_FAN_RPM_MAX);
        lv_scale_set_total_tick_count(s_chart_motion_yaxis_left, 13);
        lv_scale_set_major_tick_every(s_chart_motion_yaxis_left, 2);
        lv_scale_set_label_show(s_chart_motion_yaxis_left, true);

        s_chart_motion_yaxis_right = lv_scale_create(s_chart_motion);
        lv_scale_set_mode(s_chart_motion_yaxis_right, LV_SCALE_MODE_VERTICAL_RIGHT);
        lv_obj_set_size(s_chart_motion_yaxis_right, 25, lv_pct(100));
        lv_obj_set_align(s_chart_motion_yaxis_right, LV_ALIGN_RIGHT_MID);
        lv_obj_set_x(s_chart_motion_yaxis_right,
                     25 + lv_obj_get_style_pad_right(s_chart_motion, LV_PART_MAIN)
                     + lv_obj_get_style_border_width(s_chart_motion, LV_PART_MAIN) + 1);
        lv_obj_set_style_line_width(s_chart_motion_yaxis_right, 0, LV_PART_MAIN);
        lv_obj_set_style_line_width(s_chart_motion_yaxis_right, 1, LV_PART_ITEMS);
        lv_obj_set_style_line_width(s_chart_motion_yaxis_right, 1, LV_PART_INDICATOR);
        lv_obj_set_style_length(s_chart_motion_yaxis_right, 5, LV_PART_ITEMS);
        lv_obj_set_style_length(s_chart_motion_yaxis_right, 10, LV_PART_INDICATOR);
        lv_obj_set_style_text_color(s_chart_motion_yaxis_right, lv_color_hex(0x808080), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_opa(s_chart_motion_yaxis_right, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_align(s_chart_motion_yaxis_right, LV_TEXT_ALIGN_AUTO, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_text_font(s_chart_motion_yaxis_right, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_scale_set_range(s_chart_motion_yaxis_right, 0, CHART_GEN_RPM_MAX);
        lv_scale_set_total_tick_count(s_chart_motion_yaxis_right, 11);
        lv_scale_set_major_tick_every(s_chart_motion_yaxis_right, 2);
        lv_scale_set_label_show(s_chart_motion_yaxis_right, true);

        /* LVGL 9.1 workaround: overflow-visible flag needs an invisible outline to actually clip outside */
        lv_obj_set_style_outline_pad(s_chart_motion, LV_MAX3(50, 50, 25), LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_outline_width(s_chart_motion, -1, LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    /* Style data cards on the Data screen */
    STYLE_DATA_CARD(ui_FlowRate, ui_lblFlowRate, ui_lblFlowRateValue, 0xF3E913);
    STYLE_DATA_CARD(ui_Voltage,  ui_lblVoltage,  ui_lblVoltageValue,  0xF60707);
    STYLE_DATA_CARD(ui_Ampere,   ui_lblAmpere,   ui_lblAmpereValue,   0x0D06E9);
    STYLE_DATA_CARD(ui_Power,    ui_lblPower,     ui_lblPowerValue,    0x9B59B6);
    STYLE_DATA_CARD(ui_RPM,      ui_lblRpm,       ui_lblRpmValue,      0x2ECC71);

    if (ui_lblFlowRate) lv_label_set_text(ui_lblFlowRate, "Wind B/A (m/s)");
    if (ui_lblAmpere) lv_label_set_text(ui_lblAmpere, "Current (mA)");
    if (ui_lblRpm) lv_label_set_text(ui_lblRpm, "RPM Fan/Gen");
    if (ui_lblVoltage) lv_label_set_text(ui_lblVoltage, "Low Range Chart");

    /* Style BACK button dark theme on data screen */
    if (ui_btnDataBack) {
        lv_obj_set_style_radius(ui_btnDataBack, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
        lv_obj_set_style_bg_color(ui_btnDataBack, lv_color_hex(0x1A1A2E), LV_PART_MAIN | LV_STATE_DEFAULT);
    }

    /* Charts are ready – make them visible */
    lv_obj_remove_flag(s_chart_electrical, LV_OBJ_FLAG_HIDDEN);
    if (s_chart_motion) {
        lv_obj_remove_flag(s_chart_motion, LV_OBJ_FLAG_HIDDEN);
    }

    s_chart_initialized = true;
    GAUGES_INFO("Charts initialized (low-range + rpm) with %d point window", CHART_POINTS);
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
    float current_ma = ampere * 1000.0f;

    /* === Gauges Screen === */
    if (ui_gVoltage) {
        lv_arc_set_value(ui_gVoltage, map_to_percent(voltage, VOLTAGE_MIN, VOLTAGE_MAX));
    }
    if (ui_gVoltageValue) {
        snprintf(buf, sizeof(buf), "%.3f V", voltage);
        lv_label_set_text(ui_gVoltageValue, buf);
    }

    if (ui_gAmpere) {
        lv_arc_set_value(ui_gAmpere, map_to_percent(current_ma, AMPERE_MIN_MA, AMPERE_MAX_MA));
    }
    if (ui_gAmpereValue) {
        snprintf(buf, sizeof(buf), "%.1f mA", current_ma);
        lv_label_set_text(ui_gAmpereValue, buf);
    }
    if (ui_titAmpere) {
        lv_label_set_text(ui_titAmpere, "CURRENT mA");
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
        snprintf(buf, sizeof(buf), "%.0f mW", power);
        lv_label_set_text(ui_gPowerValue, buf);
    }
    if (ui_titPower) {
        lv_label_set_text(ui_titPower, "POWER mW");
    }

    /* === Data Screen === */
    if (ui_lblVoltageValue) {
        snprintf(buf, sizeof(buf), "%.3f V", voltage);
        lv_label_set_text(ui_lblVoltageValue, buf);
    }
    if (ui_lblAmpereValue) {
        snprintf(buf, sizeof(buf), "%.1f mA", current_ma);
        lv_label_set_text(ui_lblAmpereValue, buf);
    }
    if (ui_lblPowerValue) {
        snprintf(buf, sizeof(buf), "%.0f mW", power);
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
    if (s_chart_initialized && s_chart_electrical) {
        lv_chart_set_next_value(s_chart_electrical, s_chart_voltage, (int32_t)(voltage));
        lv_chart_set_next_value(s_chart_electrical, s_chart_ampere_ma, (int32_t)(current_ma));
        lv_chart_set_next_value(s_chart_electrical, s_chart_wind_before, (int32_t)(wind_before));
        lv_chart_set_next_value(s_chart_electrical, s_chart_wind_after, (int32_t)(wind_after));
        lv_chart_set_next_value(s_chart_electrical, s_chart_power_mw, (int32_t)(power));
    }
    if (s_chart_initialized && s_chart_motion) {
        lv_chart_set_next_value(s_chart_motion, s_chart_fan_rpm, (int32_t)(fan_rpm));
        lv_chart_set_next_value(s_chart_motion, s_chart_gen_rpm, (int32_t)(gen_rpm));
    }
    if (s_chart_initialized) {
        chart_autoscale_all();
    }

    /* Only refresh the table when the RecentData screen is actually on-screen to avoid
     * heap fragmentation from ~408 lv_table_set_cell_value() allocations per second. */
    if (ui_RecentData != NULL && lv_screen_active() == ui_RecentData) {
        update_recent_table();
    }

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
        /* Single owner of the sensor sample: updates the EMA once per cycle.
         * The data logger reads the cached values via sensor_read_*(). */
        sensor_sample();
        float voltage   = sensor_read_voltage();
        float ampere    = sensor_read_ampere();
        float power     = (voltage >= 0.0f && ampere >= 0.0f) ? voltage * (ampere * 1000.0f) : 0.0f;
        float fan_rpm     = pulse_controller_read_fan_rpm();
        float gen_rpm     = pulse_controller_read_gen_rpm();
        float wind_before = pulse_controller_read_wind_before();
        float wind_after  = pulse_controller_read_wind_after();

        /* Read RTC time */
        ds3231_time_t rtc_time = {0};
        ds3231_get_time(&rtc_time);

        GAUGES_DEBUG("V=%.3f mA=%.1f PmW=%.0f FanRPM=%.1f GenRPM=%.1f WindBefore=%.2f WindAfter=%.2f",
             voltage, ampere * 1000.0f, power, fan_rpm, gen_rpm, wind_before, wind_after);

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
