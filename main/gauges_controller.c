/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "gauges_controller.h"
#include "sensor.h"
#include "pulse_controller.h"
#include "bsp_ds3231.h"
#include "ui.h"
#include "lvgl.h"
#include "esp_lvgl_port.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include <stdio.h>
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
#define RPM_MAX         1200.0f
#define POWER_MIN       0.0f
#define POWER_MAX       500.0f
#define WIND_FLOW_MIN   0.0f
#define WIND_FLOW_MAX   20.0f

/* Chart configuration */
#define CHART_POINTS    20

static lv_chart_series_t *s_chart_voltage  = NULL;
static lv_chart_series_t *s_chart_ampere   = NULL;
static lv_chart_series_t *s_chart_flow     = NULL;
static lv_chart_series_t *s_chart_rpm      = NULL;
static bool s_chart_initialized = false;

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
    lv_chart_set_range(ui_Chart1, LV_CHART_AXIS_PRIMARY_Y, 0, 50);    /* Voltage / Ampere */
    lv_chart_set_range(ui_Chart1, LV_CHART_AXIS_SECONDARY_Y, 0, 1500); /* RPM / Flow×100 */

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
    s_chart_flow    = lv_chart_add_series(ui_Chart1, lv_color_hex(0xF3E913),
                                           LV_CHART_AXIS_SECONDARY_Y);
    s_chart_rpm     = lv_chart_add_series(ui_Chart1, lv_color_hex(0x808080),
                                           LV_CHART_AXIS_SECONDARY_Y);

    /* Style data cards on the Data screen */
    STYLE_DATA_CARD(ui_FlowRate, ui_lblFlowRate, ui_lblFlowRateValue, 0xF3E913);
    STYLE_DATA_CARD(ui_Voltage,  ui_lblVoltage,  ui_lblVoltageValue,  0xF60707);
    STYLE_DATA_CARD(ui_Ampere,   ui_lblAmpere,   ui_lblAmpereValue,   0x0D06E9);
    STYLE_DATA_CARD(ui_Power,    ui_lblPower,     ui_lblPowerValue,    0x9B59B6);
    STYLE_DATA_CARD(ui_RPM,      ui_lblRpm,       ui_lblRpmValue,      0x2ECC71);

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
                       float rpm, float wind_flow, const ds3231_time_t *time)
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

    if (ui_gRPM) {
        lv_arc_set_value(ui_gRPM, map_to_percent(rpm, RPM_MIN, RPM_MAX));
    }
    if (ui_gRpmValue) {
        snprintf(buf, sizeof(buf), "%.1f RPM", rpm);
        lv_label_set_text(ui_gRpmValue, buf);
    }

    if (ui_gPower) {
        lv_arc_set_value(ui_gPower, map_to_percent(power, POWER_MIN, POWER_MAX));
    }
    if (ui_gPowerValue) {
        snprintf(buf, sizeof(buf), "%.0f W", power);
        lv_label_set_text(ui_gPowerValue, buf);
    }

    if (ui_gWaterFlow) {
        lv_arc_set_value(ui_gWaterFlow, map_to_percent(wind_flow, WIND_FLOW_MIN, WIND_FLOW_MAX));
    }
    if (ui_gWaterFlowValue) {
        snprintf(buf, sizeof(buf), "%.3f", wind_flow);
        lv_label_set_text(ui_gWaterFlowValue, buf);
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
    if (ui_lblRpmValue && time) {
        snprintf(buf, sizeof(buf), "%02d:%02d:%02d", time->hours, time->minutes, time->seconds);
        lv_label_set_text(ui_lblRpmValue, buf);
    }
    if (ui_lblFlowRateValue) {
        snprintf(buf, sizeof(buf), "%.3f", wind_flow);
        lv_label_set_text(ui_lblFlowRateValue, buf);
    }

    /* Update chart */
    if (s_chart_initialized && ui_Chart1) {
        lv_chart_set_next_value(ui_Chart1, s_chart_voltage, (int32_t)(voltage * 1.0f));
        lv_chart_set_next_value(ui_Chart1, s_chart_ampere,  (int32_t)(ampere * 10.0f));
        lv_chart_set_next_value(ui_Chart1, s_chart_flow,    (int32_t)(wind_flow * 100.0f));
        lv_chart_set_next_value(ui_Chart1, s_chart_rpm,     (int32_t)(rpm));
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
        /* Read sensors */
        float voltage   = sensor_read_voltage();
        float ampere    = sensor_read_ampere();
        float power     = (voltage >= 0.0f && ampere >= 0.0f) ? voltage * ampere : 0.0f;
        float rpm       = pulse_controller_read_rpm();
        float wind_flow = pulse_controller_read_wind_flow();

        /* Read RTC time */
        ds3231_time_t rtc_time = {0};
        ds3231_get_time(&rtc_time);

        GAUGES_DEBUG("V=%.3f A=%.3f P=%.0f RPM=%.1f Flow=%.3f",
                     voltage, ampere, power, rpm, wind_flow);

        /* Update UI under LVGL lock */
        if (lvgl_port_lock(100)) {
            /* Initialize chart on first valid access */
            if (!s_chart_initialized) {
                init_data_chart();
            }
            update_ui(voltage, ampere, power, rpm, wind_flow, &rtc_time);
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
