/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "settings_controller.h"
#include "sensor.h"
#include "pulse_controller.h"
#include "ui.h"
#include "lvgl.h"
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/

static lv_timer_t *s_fan_rpm_timer = NULL;
static lv_obj_t *s_active_textarea = NULL;
static sensor_cal_t s_loaded_voltage_cal = {0};
static sensor_cal_t s_loaded_ampere_cal = {0};
static pulse_wind_cal_t s_loaded_before_cal = {0};
static pulse_wind_cal_t s_loaded_after_cal = {0};

/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Internal functions————————————————————————————————————————————*/

static void set_textarea_value(lv_obj_t *textarea, float value);

static void hide_keyboard(void)
{
    if (ui_Keyboard2 == NULL) return;

    lv_keyboard_set_textarea(ui_Keyboard2, NULL);
    lv_obj_add_flag(ui_Keyboard2, LV_OBJ_FLAG_HIDDEN);
    s_active_textarea = NULL;
}

static void show_keyboard(lv_obj_t *textarea)
{
    if (ui_Keyboard2 == NULL || textarea == NULL) return;

    s_active_textarea = textarea;
    lv_keyboard_set_textarea(ui_Keyboard2, textarea);
    lv_obj_remove_flag(ui_Keyboard2, LV_OBJ_FLAG_HIDDEN);
    lv_obj_scroll_to_view_recursive(textarea, LV_ANIM_ON);
}

static bool is_one_of(lv_obj_t *target, lv_obj_t *first, lv_obj_t *second)
{
    return target == first || target == second;
}

static void copy_value_to_field(float value, lv_obj_t *low_field, lv_obj_t *high_field)
{
    lv_obj_t *target = low_field;
    if (is_one_of(s_active_textarea, low_field, high_field)) {
        target = s_active_textarea;
    }

    set_textarea_value(target, value);
    show_keyboard(target);
}

static void update_live_sensor_labels(void)
{
    char buf[24];

    if (ui_lblSettingsVoltage) {
        snprintf(buf, sizeof(buf), "Raw V: %.3f", sensor_read_raw_voltage());
        lv_label_set_text(ui_lblSettingsVoltage, buf);
    }

    if (ui_lblSettingsAmpere) {
        snprintf(buf, sizeof(buf), "Raw A: %.3f", sensor_read_raw_ampere());
        lv_label_set_text(ui_lblSettingsAmpere, buf);
    }
}

static void update_fan_rpm_label(void)
{
    if (ui_lblSettingsFanRpm == NULL) return;

    char buf[24];
    snprintf(buf, sizeof(buf), "Fan RPM: %.1f", pulse_controller_get_last_fan_rpm());
    lv_label_set_text(ui_lblSettingsFanRpm, buf);
}

static void fan_rpm_timer_cb(lv_timer_t *timer)
{
    (void)timer;
    update_live_sensor_labels();
    update_fan_rpm_label();
}

static void set_textarea_value(lv_obj_t *textarea, float value)
{
    if (textarea == NULL) return;

    char buf[16];
    snprintf(buf, sizeof(buf), "%.3f", value);
    lv_textarea_set_text(textarea, buf);
}

static float get_textarea_value_or_default(lv_obj_t *textarea, float fallback)
{
    if (textarea == NULL) return fallback;

    const char *text = lv_textarea_get_text(textarea);
    if (text == NULL || text[0] == '\0') {
        return fallback;
    }

    return strtof(text, NULL);
}

static bool values_differ(float a, float b)
{
    return fabsf(a - b) > 0.0001f;
}

static void keyboard_target_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_FOCUSED &&
        lv_event_get_code(e) != LV_EVENT_CLICKED) {
        return;
    }

    lv_obj_t *textarea = lv_event_get_target(e);
    show_keyboard(textarea);
}

static void keyboard_event_cb(lv_event_t *e)
{
    lv_event_code_t code = lv_event_get_code(e);
    if (code == LV_EVENT_READY || code == LV_EVENT_CANCEL) {
        hide_keyboard();
    }
}

static void settings_screen_event_cb(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    if (lv_event_get_target(e) == ui_Settings) {
        hide_keyboard();
    }
}

static void register_textarea(lv_obj_t *textarea)
{
    if (textarea == NULL) return;

    lv_obj_add_event_cb(textarea, keyboard_target_event_cb, LV_EVENT_FOCUSED, NULL);
    lv_obj_add_event_cb(textarea, keyboard_target_event_cb, LV_EVENT_CLICKED, NULL);
}

static void load_wind_calibration_values(void)
{
    sensor_get_voltage_cal(&s_loaded_voltage_cal);
    sensor_get_ampere_cal(&s_loaded_ampere_cal);
    pulse_controller_get_wind_before_cal(&s_loaded_before_cal);
    pulse_controller_get_wind_after_cal(&s_loaded_after_cal);

    set_textarea_value(ui_txtVoltageRawLow, s_loaded_voltage_cal.raw1);
    set_textarea_value(ui_txtVoltageActualLow, s_loaded_voltage_cal.actual1);
    set_textarea_value(ui_txtVoltageRawHigh, s_loaded_voltage_cal.raw2);
    set_textarea_value(ui_txtVoltageActualHigh, s_loaded_voltage_cal.actual2);
    set_textarea_value(ui_txtAmpereRawLow, s_loaded_ampere_cal.raw1);
    set_textarea_value(ui_txtAmpereActualLow, s_loaded_ampere_cal.actual1);
    set_textarea_value(ui_txtAmpereRawHigh, s_loaded_ampere_cal.raw2);
    set_textarea_value(ui_txtAmpereActualHigh, s_loaded_ampere_cal.actual2);
    set_textarea_value(ui_txtWindBeforeRpmLow, s_loaded_before_cal.rpm1);
    set_textarea_value(ui_txtWindBeforeActualLow, s_loaded_before_cal.actual1);
    set_textarea_value(ui_txtWindBeforeRpmHigh, s_loaded_before_cal.rpm2);
    set_textarea_value(ui_txtWindBeforeActualHigh, s_loaded_before_cal.actual2);
    set_textarea_value(ui_txtWindAfterRpmLow, s_loaded_after_cal.rpm1);
    set_textarea_value(ui_txtWindAfterActualLow, s_loaded_after_cal.actual1);
    set_textarea_value(ui_txtWindAfterRpmHigh, s_loaded_after_cal.rpm2);
    set_textarea_value(ui_txtWindAfterActualHigh, s_loaded_after_cal.actual2);
}

static bool read_calibration_values(sensor_cal_t *voltage, sensor_cal_t *ampere,
                                    pulse_wind_cal_t *before, pulse_wind_cal_t *after)
{
    if (voltage == NULL || ampere == NULL || before == NULL || after == NULL) return false;

    voltage->raw1 = get_textarea_value_or_default(ui_txtVoltageRawLow, s_loaded_voltage_cal.raw1);
    voltage->actual1 = get_textarea_value_or_default(ui_txtVoltageActualLow, s_loaded_voltage_cal.actual1);
    voltage->raw2 = get_textarea_value_or_default(ui_txtVoltageRawHigh, s_loaded_voltage_cal.raw2);
    voltage->actual2 = get_textarea_value_or_default(ui_txtVoltageActualHigh, s_loaded_voltage_cal.actual2);
    ampere->raw1 = get_textarea_value_or_default(ui_txtAmpereRawLow, s_loaded_ampere_cal.raw1);
    ampere->actual1 = get_textarea_value_or_default(ui_txtAmpereActualLow, s_loaded_ampere_cal.actual1);
    ampere->raw2 = get_textarea_value_or_default(ui_txtAmpereRawHigh, s_loaded_ampere_cal.raw2);
    ampere->actual2 = get_textarea_value_or_default(ui_txtAmpereActualHigh, s_loaded_ampere_cal.actual2);
    before->rpm1 = get_textarea_value_or_default(ui_txtWindBeforeRpmLow, s_loaded_before_cal.rpm1);
    before->actual1 = get_textarea_value_or_default(ui_txtWindBeforeActualLow, s_loaded_before_cal.actual1);
    before->rpm2 = get_textarea_value_or_default(ui_txtWindBeforeRpmHigh, s_loaded_before_cal.rpm2);
    before->actual2 = get_textarea_value_or_default(ui_txtWindBeforeActualHigh, s_loaded_before_cal.actual2);
    after->rpm1 = get_textarea_value_or_default(ui_txtWindAfterRpmLow, s_loaded_after_cal.rpm1);
    after->actual1 = get_textarea_value_or_default(ui_txtWindAfterActualLow, s_loaded_after_cal.actual1);
    after->rpm2 = get_textarea_value_or_default(ui_txtWindAfterRpmHigh, s_loaded_after_cal.rpm2);
    after->actual2 = get_textarea_value_or_default(ui_txtWindAfterActualHigh, s_loaded_after_cal.actual2);

    if (!values_differ(voltage->raw1, voltage->raw2)) {
        SETTINGS_ERROR("Invalid voltage calibration: lower and upper raw voltage must be different");
        return false;
    }
    if (!values_differ(ampere->raw1, ampere->raw2)) {
        SETTINGS_ERROR("Invalid current calibration: lower and upper raw current must be different");
        return false;
    }
    if (!values_differ(before->rpm1, before->rpm2)) {
        SETTINGS_ERROR("Invalid wind before calibration: lower and upper fan RPM must be different");
        return false;
    }
    if (!values_differ(after->rpm1, after->rpm2)) {
        SETTINGS_ERROR("Invalid wind after calibration: lower and upper fan RPM must be different");
        return false;
    }

    return true;
}

static bool apply_and_save(void)
{
    sensor_cal_t voltage = {0};
    sensor_cal_t ampere = {0};
    pulse_wind_cal_t before = {0};
    pulse_wind_cal_t after = {0};

    if (!read_calibration_values(&voltage, &ampere, &before, &after)) {
        return false;
    }

    sensor_set_voltage_cal(&voltage);
    sensor_set_ampere_cal(&ampere);
    pulse_controller_set_wind_before_cal(&before);
    pulse_controller_set_wind_after_cal(&after);
    if (sensor_save_cal_nvs() != ESP_OK) {
        return false;
    }
    if (pulse_controller_save_nvs() != ESP_OK) {
        return false;
    }

    SETTINGS_INFO("Calibration applied and saved");
    return true;
}

static void on_save_clicked(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;

    if (apply_and_save()) {
        _ui_screen_change(&ui_MainMenu, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_MainMenu_screen_init);
    }
}

static void on_copy_voltage_clicked(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    copy_value_to_field(sensor_read_raw_voltage(), ui_txtVoltageRawLow, ui_txtVoltageRawHigh);
}

static void on_copy_ampere_clicked(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    copy_value_to_field(sensor_read_raw_ampere(), ui_txtAmpereRawLow, ui_txtAmpereRawHigh);
}

static void on_copy_wind_before_clicked(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    copy_value_to_field(pulse_controller_get_last_fan_rpm(), ui_txtWindBeforeRpmLow, ui_txtWindBeforeRpmHigh);
}

static void on_copy_wind_after_clicked(lv_event_t *e)
{
    if (lv_event_get_code(e) != LV_EVENT_CLICKED) return;
    copy_value_to_field(pulse_controller_get_last_fan_rpm(), ui_txtWindAfterRpmLow, ui_txtWindAfterRpmHigh);
}

/*———————————————————————————————————————Internal functions end——————————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

void settings_controller_on_screen_init(void)
{
    register_textarea(ui_txtVoltageRawLow);
    register_textarea(ui_txtVoltageActualLow);
    register_textarea(ui_txtVoltageRawHigh);
    register_textarea(ui_txtVoltageActualHigh);
    register_textarea(ui_txtAmpereRawLow);
    register_textarea(ui_txtAmpereActualLow);
    register_textarea(ui_txtAmpereRawHigh);
    register_textarea(ui_txtAmpereActualHigh);
    register_textarea(ui_txtWindBeforeRpmLow);
    register_textarea(ui_txtWindBeforeActualLow);
    register_textarea(ui_txtWindBeforeRpmHigh);
    register_textarea(ui_txtWindBeforeActualHigh);
    register_textarea(ui_txtWindAfterRpmLow);
    register_textarea(ui_txtWindAfterActualLow);
    register_textarea(ui_txtWindAfterRpmHigh);
    register_textarea(ui_txtWindAfterActualHigh);

    if (ui_Keyboard2) {
        lv_obj_add_event_cb(ui_Keyboard2, keyboard_event_cb, LV_EVENT_READY, NULL);
        lv_obj_add_event_cb(ui_Keyboard2, keyboard_event_cb, LV_EVENT_CANCEL, NULL);
        lv_obj_add_flag(ui_Keyboard2, LV_OBJ_FLAG_HIDDEN);
    }

    if (ui_Settings) {
        lv_obj_add_event_cb(ui_Settings, settings_screen_event_cb, LV_EVENT_CLICKED, NULL);
    }

    if (ui_btnSettingsSave) {
        lv_obj_add_event_cb(ui_btnSettingsSave, on_save_clicked, LV_EVENT_CLICKED, NULL);
    }
    if (ui_btnCopyVoltageRaw) {
        lv_obj_add_event_cb(ui_btnCopyVoltageRaw, on_copy_voltage_clicked, LV_EVENT_CLICKED, NULL);
    }
    if (ui_btnCopyAmpereRaw) {
        lv_obj_add_event_cb(ui_btnCopyAmpereRaw, on_copy_ampere_clicked, LV_EVENT_CLICKED, NULL);
    }
    if (ui_btnCopyWindBeforeRpm) {
        lv_obj_add_event_cb(ui_btnCopyWindBeforeRpm, on_copy_wind_before_clicked, LV_EVENT_CLICKED, NULL);
    }
    if (ui_btnCopyWindAfterRpm) {
        lv_obj_add_event_cb(ui_btnCopyWindAfterRpm, on_copy_wind_after_clicked, LV_EVENT_CLICKED, NULL);
    }

    if (ui_btnSettingsNext) {
        lv_obj_add_flag(ui_btnSettingsNext, LV_OBJ_FLAG_HIDDEN);
    }
    if (ui_btnSettingsBack) {
        lv_obj_add_flag(ui_btnSettingsBack, LV_OBJ_FLAG_HIDDEN);
    }

    load_wind_calibration_values();
    update_live_sensor_labels();
    update_fan_rpm_label();

    if (s_fan_rpm_timer) {
        lv_timer_delete(s_fan_rpm_timer);
    }
    s_fan_rpm_timer = lv_timer_create(fan_rpm_timer_cb, 500, NULL);

    SETTINGS_INFO("Settings controller initialized for wind calibration");
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/