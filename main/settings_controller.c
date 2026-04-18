/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "settings_controller.h"
#include "sensor.h"
#include "pulse_controller.h"
#include "ui.h"
#include "lvgl.h"
#include "esp_lvgl_port.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/

/* Calibration page definitions */
typedef enum {
    PAGE_V_RAW_LOW = 0,
    PAGE_V_REF_LOW,
    PAGE_V_RAW_HIGH,
    PAGE_V_REF_HIGH,
    PAGE_A_RAW_LOW,
    PAGE_A_REF_LOW,
    PAGE_A_RAW_HIGH,
    PAGE_A_REF_HIGH,
    PAGE_WIND_FLOW_FACTOR,
    PAGE_RPM_PPR,
    PAGE_COUNT
} settings_page_t;

static const char *s_page_titles[PAGE_COUNT] = {
    "V RAW REF LOW",
    "V REF LOW (Actual)",
    "V RAW REF HIGH",
    "V REF HIGH (Actual)",
    "A RAW REF LOW",
    "A REF LOW (Actual)",
    "A RAW REF HIGH",
    "A REF HIGH (Actual)",
    "WIND FLOW FACTOR",
    "RPM PPR",
};

static settings_page_t s_current_page = PAGE_V_RAW_LOW;
static float s_page_values[PAGE_COUNT] = {0};
static lv_timer_t *s_raw_timer = NULL;

/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Internal functions————————————————————————————————————————————*/

/**
 * @brief Load current calibration values into page value array
 */
static void load_calibration_values(void)
{
    sensor_cal_t v_cal, a_cal;
    sensor_get_voltage_cal(&v_cal);
    sensor_get_ampere_cal(&a_cal);

    s_page_values[PAGE_V_RAW_LOW]    = v_cal.raw1;
    s_page_values[PAGE_V_REF_LOW]    = v_cal.actual1;
    s_page_values[PAGE_V_RAW_HIGH]   = v_cal.raw2;
    s_page_values[PAGE_V_REF_HIGH]   = v_cal.actual2;
    s_page_values[PAGE_A_RAW_LOW]    = a_cal.raw1;
    s_page_values[PAGE_A_REF_LOW]    = a_cal.actual1;
    s_page_values[PAGE_A_RAW_HIGH]   = a_cal.raw2;
    s_page_values[PAGE_A_REF_HIGH]   = a_cal.actual2;
    s_page_values[PAGE_WIND_FLOW_FACTOR] = pulse_controller_get_flow_factor();
    s_page_values[PAGE_RPM_PPR]      = pulse_controller_get_rpm_ppr();
}

/**
 * @brief Show the current settings page on the UI
 */
static void show_page(void)
{
    if (ui_lblCurrentSettings == NULL || ui_txtbSettingsCurrentValue == NULL) return;

    /* Update title */
    lv_label_set_text(ui_lblCurrentSettings, s_page_titles[s_current_page]);

    /* Update value in text area */
    char buf[16];
    snprintf(buf, sizeof(buf), "%.3f", s_page_values[s_current_page]);
    lv_textarea_set_text(ui_txtbSettingsCurrentValue, buf);

    /* Show/hide BACK button based on page */
    if (ui_btnSettingsBack) {
        if (s_current_page == PAGE_V_RAW_LOW) {
            lv_obj_add_flag(ui_btnSettingsBack, LV_OBJ_FLAG_HIDDEN);
        } else {
            lv_obj_remove_flag(ui_btnSettingsBack, LV_OBJ_FLAG_HIDDEN);
        }
    }

    SETTINGS_DEBUG("Showing page %d: %s = %.3f", s_current_page,
                   s_page_titles[s_current_page], s_page_values[s_current_page]);
}

/**
 * @brief Save current text input to page value
 */
static void save_current_input(void)
{
    if (ui_txtbSettingsCurrentValue == NULL) return;

    const char *text = lv_textarea_get_text(ui_txtbSettingsCurrentValue);
    if (text && strlen(text) > 0) {
        s_page_values[s_current_page] = strtof(text, NULL);
    }
}

/**
 * @brief Apply all calibration values and save to NVS
 */
static void apply_and_save(void)
{
    /* Save current page input first */
    save_current_input();

    /* Apply voltage calibration */
    sensor_cal_t v_cal = {
        .raw1    = s_page_values[PAGE_V_RAW_LOW],
        .actual1 = s_page_values[PAGE_V_REF_LOW],
        .raw2    = s_page_values[PAGE_V_RAW_HIGH],
        .actual2 = s_page_values[PAGE_V_REF_HIGH],
    };
    sensor_set_voltage_cal(&v_cal);

    /* Apply ampere calibration */
    sensor_cal_t a_cal = {
        .raw1    = s_page_values[PAGE_A_RAW_LOW],
        .actual1 = s_page_values[PAGE_A_REF_LOW],
        .raw2    = s_page_values[PAGE_A_RAW_HIGH],
        .actual2 = s_page_values[PAGE_A_REF_HIGH],
    };
    sensor_set_ampere_cal(&a_cal);

    /* Apply pulse config */
    pulse_controller_set_flow_factor(s_page_values[PAGE_WIND_FLOW_FACTOR]);
    pulse_controller_set_rpm_ppr(s_page_values[PAGE_RPM_PPR]);

    /* Save to NVS */
    sensor_save_cal_nvs();
    pulse_controller_save_nvs();

    SETTINGS_INFO("All calibration values applied and saved");
}

/**
 * @brief LVGL timer callback to update raw readings on applicable pages
 */
static void raw_reading_timer_cb(lv_timer_t *timer)
{
    /* Only update raw reading on RAW pages */
    if (s_current_page == PAGE_V_RAW_LOW || s_current_page == PAGE_V_RAW_HIGH) {
        float raw_v = sensor_read_raw_voltage();
        char buf[16];
        snprintf(buf, sizeof(buf), "%.3f", raw_v);
        if (ui_txtbSettingsCurrentValue) {
            lv_textarea_set_text(ui_txtbSettingsCurrentValue, buf);
        }
    } else if (s_current_page == PAGE_A_RAW_LOW || s_current_page == PAGE_A_RAW_HIGH) {
        float raw_a = sensor_read_raw_ampere();
        char buf[16];
        snprintf(buf, sizeof(buf), "%.3f", raw_a);
        if (ui_txtbSettingsCurrentValue) {
            lv_textarea_set_text(ui_txtbSettingsCurrentValue, buf);
        }
    }
}

/**
 * @brief NEXT button event handler
 */
static void on_next_clicked(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code != LV_EVENT_CLICKED) return;

    save_current_input();

    if (s_current_page < PAGE_COUNT - 1) {
        s_current_page++;
        show_page();
    }
}

/**
 * @brief BACK button event handler
 */
static void on_back_clicked(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code != LV_EVENT_CLICKED) return;

    save_current_input();

    if (s_current_page > PAGE_V_RAW_LOW) {
        s_current_page--;
        show_page();
    }
}

/**
 * @brief SAVE button event handler (overrides the default SquareLine handler)
 */
static void on_save_clicked(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code != LV_EVENT_CLICKED) return;

    apply_and_save();

    /* Navigate back to Main Menu is handled by the existing SquareLine event */
}

/*———————————————————————————————————————Internal functions end——————————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

void settings_controller_on_screen_init(void)
{
    /* Register NEXT button handler */
    if (ui_btnSettingsNext) {
        lv_obj_add_event_cb(ui_btnSettingsNext, on_next_clicked, LV_EVENT_ALL, NULL);
    }

    /* Register BACK button handler */
    if (ui_btnSettingsBack) {
        lv_obj_add_event_cb(ui_btnSettingsBack, on_back_clicked, LV_EVENT_ALL, NULL);
    }

    /* Register SAVE button handler (added after SquareLine's handler) */
    if (ui_btnSettingsSave) {
        lv_obj_add_event_cb(ui_btnSettingsSave, on_save_clicked, LV_EVENT_ALL, NULL);
    }

    /* Create LVGL timer for live raw readings (500ms) */
    if (s_raw_timer) {
        lv_timer_delete(s_raw_timer);
    }
    s_raw_timer = lv_timer_create(raw_reading_timer_cb, 500, NULL);

    /* Load calibration and show first page */
    s_current_page = PAGE_V_RAW_LOW;
    load_calibration_values();
    show_page();

    SETTINGS_INFO("Settings controller initialized (%d pages)", PAGE_COUNT);
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
