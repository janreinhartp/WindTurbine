// This file follows the generated UI naming style used by SquareLine Studio
// LVGL version: 9.2.2

#include "ui.h"
#include "settings_controller.h"

lv_obj_t * uic_btnSettingsBack;
lv_obj_t * uic_btnSettingsSave;
lv_obj_t * uic_btnSettingsNext;
lv_obj_t * uic_txtbSettingsCurrentValue;
lv_obj_t * uic_txtVoltageRawLow;
lv_obj_t * uic_txtVoltageActualLow;
lv_obj_t * uic_txtVoltageRawHigh;
lv_obj_t * uic_txtVoltageActualHigh;
lv_obj_t * uic_txtAmpereRawLow;
lv_obj_t * uic_txtAmpereActualLow;
lv_obj_t * uic_txtAmpereRawHigh;
lv_obj_t * uic_txtAmpereActualHigh;
lv_obj_t * uic_txtWindBeforeRpmLow;
lv_obj_t * uic_txtWindBeforeActualLow;
lv_obj_t * uic_txtWindBeforeRpmHigh;
lv_obj_t * uic_txtWindBeforeActualHigh;
lv_obj_t * uic_txtWindAfterRpmLow;
lv_obj_t * uic_txtWindAfterActualLow;
lv_obj_t * uic_txtWindAfterRpmHigh;
lv_obj_t * uic_txtWindAfterActualHigh;
lv_obj_t * uic_lblCurrentSettings;
lv_obj_t * uic_lblSettingsVoltage;
lv_obj_t * uic_lblSettingsAmpere;
lv_obj_t * uic_lblSettingsFanRpm;
lv_obj_t * uic_SettingsContainer;
lv_obj_t * uic_Settings;
lv_obj_t * ui_Settings = NULL;
lv_obj_t * ui_Label9 = NULL;
lv_obj_t * ui_lblSettingsVoltage = NULL;
lv_obj_t * ui_lblSettingsAmpere = NULL;
lv_obj_t * ui_lblSettingsFanRpm = NULL;
lv_obj_t * ui_SettingsContainer = NULL;
lv_obj_t * ui_lblCurrentSettings = NULL;
lv_obj_t * ui_txtbSettingsCurrentValue = NULL;
lv_obj_t * ui_txtVoltageRawLow = NULL;
lv_obj_t * ui_txtVoltageActualLow = NULL;
lv_obj_t * ui_txtVoltageRawHigh = NULL;
lv_obj_t * ui_txtVoltageActualHigh = NULL;
lv_obj_t * ui_txtAmpereRawLow = NULL;
lv_obj_t * ui_txtAmpereActualLow = NULL;
lv_obj_t * ui_txtAmpereRawHigh = NULL;
lv_obj_t * ui_txtAmpereActualHigh = NULL;
lv_obj_t * ui_txtWindBeforeRpmLow = NULL;
lv_obj_t * ui_txtWindBeforeActualLow = NULL;
lv_obj_t * ui_txtWindBeforeRpmHigh = NULL;
lv_obj_t * ui_txtWindBeforeActualHigh = NULL;
lv_obj_t * ui_txtWindAfterRpmLow = NULL;
lv_obj_t * ui_txtWindAfterActualLow = NULL;
lv_obj_t * ui_txtWindAfterRpmHigh = NULL;
lv_obj_t * ui_txtWindAfterActualHigh = NULL;
lv_obj_t * ui_Keyboard2 = NULL;
lv_obj_t * ui_btnSettingsNext = NULL;
lv_obj_t * ui_Label10 = NULL;
lv_obj_t * ui_btnCopyVoltageRaw = NULL;
lv_obj_t * ui_btnCopyAmpereRaw = NULL;
lv_obj_t * ui_btnCopyWindBeforeRpm = NULL;
lv_obj_t * ui_btnCopyWindAfterRpm = NULL;
lv_obj_t * ui_btnSettingsSave = NULL;
lv_obj_t * ui_Label7 = NULL;
lv_obj_t * ui_btnSettingsBack = NULL;
lv_obj_t * ui_Label11 = NULL;

static void style_textarea(lv_obj_t *textarea)
{
    lv_obj_set_style_bg_color(textarea, lv_color_hex(0x141827), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(textarea, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(textarea, lv_color_hex(0x34495E), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(textarea, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(textarea, 6, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(textarea, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(textarea, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
}

static lv_obj_t *create_input_cell(lv_obj_t *parent, int32_t x, int32_t y)
{
    lv_obj_t *textarea = lv_textarea_create(parent);
    lv_obj_set_width(textarea, 118);
    lv_obj_set_height(textarea, 34);
    lv_obj_set_x(textarea, x);
    lv_obj_set_y(textarea, y);
    lv_obj_set_align(textarea, LV_ALIGN_TOP_LEFT);
    lv_textarea_set_one_line(textarea, true);
    lv_textarea_set_placeholder_text(textarea, "0.000");
    style_textarea(textarea);
    return textarea;
}

static void create_card_header(lv_obj_t *parent, const char *title, uint32_t color)
{
    lv_obj_t *title_label = lv_label_create(parent);
    lv_obj_set_x(title_label, 14);
    lv_obj_set_y(title_label, 10);
    lv_obj_set_align(title_label, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(title_label, title);
    lv_obj_set_style_text_color(title_label, lv_color_hex(color), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *low_label = lv_label_create(parent);
    lv_obj_set_x(low_label, 150);
    lv_obj_set_y(low_label, 14);
    lv_obj_set_align(low_label, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(low_label, "LOWER");
    lv_obj_set_style_text_color(low_label, lv_color_hex(0xB8C7D9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(low_label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *high_label = lv_label_create(parent);
    lv_obj_set_x(high_label, 278);
    lv_obj_set_y(high_label, 14);
    lv_obj_set_align(high_label, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(high_label, "UPPER");
    lv_obj_set_style_text_color(high_label, lv_color_hex(0xB8C7D9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(high_label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
}

static lv_obj_t *create_calibration_card(lv_obj_t *parent, int32_t x, int32_t y, const char *title, uint32_t color,
                                         const char *row1, const char *row2,
                                         lv_obj_t **row1_low, lv_obj_t **row1_high,
                                         lv_obj_t **row2_low, lv_obj_t **row2_high)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_width(card, 450);
    lv_obj_set_height(card, 170);
    lv_obj_set_x(card, x);
    lv_obj_set_y(card, y);
    lv_obj_set_align(card, LV_ALIGN_TOP_LEFT);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x101827), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(card, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(card, lv_color_hex(0x2D2D44), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(card, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(card, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(card, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

    create_card_header(card, title, color);

    lv_obj_t *row1_label = lv_label_create(card);
    lv_obj_set_x(row1_label, 14);
    lv_obj_set_y(row1_label, 60);
    lv_obj_set_align(row1_label, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(row1_label, row1);
    lv_obj_set_style_text_color(row1_label, lv_color_hex(0xDDE6EF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(row1_label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *row2_label = lv_label_create(card);
    lv_obj_set_x(row2_label, 14);
    lv_obj_set_y(row2_label, 108);
    lv_obj_set_align(row2_label, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(row2_label, row2);
    lv_obj_set_style_text_color(row2_label, lv_color_hex(0xDDE6EF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(row2_label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    *row1_low = create_input_cell(card, 148, 52);
    *row1_high = create_input_cell(card, 276, 52);
    *row2_low = create_input_cell(card, 148, 100);
    *row2_high = create_input_cell(card, 276, 100);

    return card;
}

static lv_obj_t *create_calibration_card_high_only(lv_obj_t *parent, int32_t x, int32_t y, const char *title, uint32_t color,
                                                    const char *row1, const char *row2,
                                                    lv_obj_t **row1_high, lv_obj_t **row2_high)
{
    lv_obj_t *card = lv_obj_create(parent);
    lv_obj_set_width(card, 450);
    lv_obj_set_height(card, 170);
    lv_obj_set_x(card, x);
    lv_obj_set_y(card, y);
    lv_obj_set_align(card, LV_ALIGN_TOP_LEFT);
    lv_obj_remove_flag(card, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(card, lv_color_hex(0x101827), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(card, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(card, lv_color_hex(0x2D2D44), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(card, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(card, 10, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(card, 8, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *title_label = lv_label_create(card);
    lv_obj_set_x(title_label, 14);
    lv_obj_set_y(title_label, 10);
    lv_obj_set_align(title_label, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(title_label, title);
    lv_obj_set_style_text_color(title_label, lv_color_hex(color), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(title_label, &lv_font_montserrat_18, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *high_col_label = lv_label_create(card);
    lv_obj_set_x(high_col_label, 278);
    lv_obj_set_y(high_col_label, 14);
    lv_obj_set_align(high_col_label, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(high_col_label, "UPPER");
    lv_obj_set_style_text_color(high_col_label, lv_color_hex(0xB8C7D9), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(high_col_label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *row1_label = lv_label_create(card);
    lv_obj_set_x(row1_label, 14);
    lv_obj_set_y(row1_label, 60);
    lv_obj_set_align(row1_label, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(row1_label, row1);
    lv_obj_set_style_text_color(row1_label, lv_color_hex(0xDDE6EF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(row1_label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    lv_obj_t *row2_label = lv_label_create(card);
    lv_obj_set_x(row2_label, 14);
    lv_obj_set_y(row2_label, 108);
    lv_obj_set_align(row2_label, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(row2_label, row2);
    lv_obj_set_style_text_color(row2_label, lv_color_hex(0xDDE6EF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(row2_label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    *row1_high = create_input_cell(card, 276, 52);
    *row2_high = create_input_cell(card, 276, 100);

    return card;
}

static void style_button(lv_obj_t *button, uint32_t accent_color)
{
    lv_obj_set_style_radius(button, 8, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(button, lv_color_hex(0x141827), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(button, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(button, lv_color_hex(accent_color), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_opa(button, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(button, 2, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_side(button, LV_BORDER_SIDE_LEFT, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_shadow_width(button, 0, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(button, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(button, &lv_font_montserrat_22, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(button, lv_color_hex(0x243247), LV_PART_MAIN | LV_STATE_PRESSED);
}

static lv_obj_t *create_copy_button(lv_obj_t *parent, int32_t x, int32_t y)
{
    lv_obj_t *button = lv_button_create(parent);
    lv_obj_set_width(button, 112);
    lv_obj_set_height(button, 30);
    lv_obj_set_x(button, x);
    lv_obj_set_y(button, y);
    lv_obj_set_align(button, LV_ALIGN_TOP_LEFT);
    lv_obj_remove_flag(button, LV_OBJ_FLAG_SCROLLABLE);
    style_button(button, 0x95A5A6);

    lv_obj_t *label = lv_label_create(button);
    lv_obj_set_align(label, LV_ALIGN_CENTER);
    lv_label_set_text(label, "COPY LIVE");
    lv_obj_set_style_text_font(label, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);

    return button;
}

void ui_event_btnSettingsSave(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_CLICKED) {
        _ui_screen_change(&ui_MainMenu, LV_SCR_LOAD_ANIM_FADE_ON, 500, 0, &ui_MainMenu_screen_init);
    }
}

void ui_Settings_screen_init(void)
{
    ui_Settings = lv_obj_create(NULL);
    lv_obj_set_style_bg_color(ui_Settings, lv_color_hex(0x0E0E1A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_Settings, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_scroll_dir(ui_Settings, LV_DIR_VER);
    lv_obj_set_scrollbar_mode(ui_Settings, LV_SCROLLBAR_MODE_AUTO);
    lv_obj_set_style_pad_top(ui_Settings, 18, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_bottom(ui_Settings, 100, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_Label9 = lv_label_create(ui_Settings);
    lv_obj_set_x(ui_Label9, 28);
    lv_obj_set_y(ui_Label9, 18);
    lv_obj_set_align(ui_Label9, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(ui_Label9, "CALIBRATION");
    lv_obj_set_style_text_font(ui_Label9, &lv_font_montserrat_34, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_Label9, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblSettingsVoltage = lv_label_create(ui_Settings);
    lv_obj_set_x(ui_lblSettingsVoltage, 360);
    lv_obj_set_y(ui_lblSettingsVoltage, 24);
    lv_obj_set_align(ui_lblSettingsVoltage, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(ui_lblSettingsVoltage, "Raw V: --");
    lv_obj_set_style_text_font(ui_lblSettingsVoltage, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_lblSettingsVoltage, lv_color_hex(0xF60707), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblSettingsAmpere = lv_label_create(ui_Settings);
    lv_obj_set_x(ui_lblSettingsAmpere, 560);
    lv_obj_set_y(ui_lblSettingsAmpere, 24);
    lv_obj_set_align(ui_lblSettingsAmpere, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(ui_lblSettingsAmpere, "Raw A: --");
    lv_obj_set_style_text_font(ui_lblSettingsAmpere, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_lblSettingsAmpere, lv_color_hex(0x4D7DD3), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblSettingsFanRpm = lv_label_create(ui_Settings);
    lv_obj_set_x(ui_lblSettingsFanRpm, 760);
    lv_obj_set_y(ui_lblSettingsFanRpm, 24);
    lv_obj_set_align(ui_lblSettingsFanRpm, LV_ALIGN_TOP_LEFT);
    lv_label_set_text(ui_lblSettingsFanRpm, "Fan RPM: --");
    lv_obj_set_style_text_font(ui_lblSettingsFanRpm, &lv_font_montserrat_14, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_lblSettingsFanRpm, lv_color_hex(0xF3E913), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_SettingsContainer = lv_obj_create(ui_Settings);
    lv_obj_remove_style_all(ui_SettingsContainer);
    lv_obj_set_width(ui_SettingsContainer, 940);
    lv_obj_set_height(ui_SettingsContainer, 390);
    lv_obj_set_x(ui_SettingsContainer, 42);
    lv_obj_set_y(ui_SettingsContainer, 72);
    lv_obj_set_align(ui_SettingsContainer, LV_ALIGN_TOP_LEFT);
    lv_obj_remove_flag(ui_SettingsContainer, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);

    ui_lblCurrentSettings = lv_label_create(ui_SettingsContainer);
    lv_obj_add_flag(ui_lblCurrentSettings, LV_OBJ_FLAG_HIDDEN);
    lv_label_set_text(ui_lblCurrentSettings, "CALIBRATION");

    create_calibration_card(ui_SettingsContainer, 0, 0, "VOLTAGE", 0xF60707,
                            "RAW", "ACTUAL",
                            &ui_txtVoltageRawLow, &ui_txtVoltageRawHigh,
                            &ui_txtVoltageActualLow, &ui_txtVoltageActualHigh);
    ui_btnCopyVoltageRaw = create_copy_button(ui_SettingsContainer, 330, 10);

    create_calibration_card(ui_SettingsContainer, 470, 0, "CURRENT", 0x4D7DD3,
                            "RAW", "ACTUAL",
                            &ui_txtAmpereRawLow, &ui_txtAmpereRawHigh,
                            &ui_txtAmpereActualLow, &ui_txtAmpereActualHigh);
    ui_btnCopyAmpereRaw = create_copy_button(ui_SettingsContainer, 800, 10);

    create_calibration_card_high_only(ui_SettingsContainer, 0, 188, "WIND BEFORE", 0xF3E913,
                            "FAN RPM", "ACTUAL WIND",
                            &ui_txtWindBeforeRpmHigh,
                            &ui_txtWindBeforeActualHigh);
    ui_txtWindBeforeRpmLow = NULL;
    ui_txtWindBeforeActualLow = NULL;
    ui_btnCopyWindBeforeRpm = create_copy_button(ui_SettingsContainer, 330, 198);

    create_calibration_card_high_only(ui_SettingsContainer, 470, 188, "WIND AFTER", 0x27AE60,
                            "FAN RPM", "ACTUAL WIND",
                            &ui_txtWindAfterRpmHigh,
                            &ui_txtWindAfterActualHigh);
    ui_txtWindAfterRpmLow = NULL;
    ui_txtWindAfterActualLow = NULL;
    ui_btnCopyWindAfterRpm = create_copy_button(ui_SettingsContainer, 800, 198);

    ui_txtbSettingsCurrentValue = ui_txtVoltageRawLow;

    ui_Keyboard2 = lv_keyboard_create(ui_Settings);
    lv_keyboard_set_mode(ui_Keyboard2, LV_KEYBOARD_MODE_NUMBER);
    lv_obj_set_width(ui_Keyboard2, 520);
    lv_obj_set_height(ui_Keyboard2, 150);
    lv_obj_set_x(ui_Keyboard2, 40);
    lv_obj_set_y(ui_Keyboard2, 490);
    lv_obj_set_align(ui_Keyboard2, LV_ALIGN_TOP_LEFT);
    /* Don't link textarea at creation — keyboard is immediately hidden by the controller;
     * linking here triggers scroll_to_view on the focused textarea before it is hidden. */

    ui_btnSettingsSave = lv_button_create(ui_Settings);
    lv_obj_set_width(ui_btnSettingsSave, 170);
    lv_obj_set_height(ui_btnSettingsSave, 52);
    lv_obj_set_x(ui_btnSettingsSave, 790);
    lv_obj_set_y(ui_btnSettingsSave, 540);
    lv_obj_set_align(ui_btnSettingsSave, LV_ALIGN_TOP_LEFT);
    lv_obj_add_flag(ui_btnSettingsSave, LV_OBJ_FLAG_SCROLL_ON_FOCUS);
    lv_obj_remove_flag(ui_btnSettingsSave, LV_OBJ_FLAG_SCROLLABLE);
    style_button(ui_btnSettingsSave, 0x2ECC71);

    ui_Label7 = lv_label_create(ui_btnSettingsSave);
    lv_obj_set_align(ui_Label7, LV_ALIGN_CENTER);
    lv_label_set_text(ui_Label7, "SAVE");

    ui_btnSettingsNext = lv_button_create(ui_Settings);
    lv_obj_add_flag(ui_btnSettingsNext, LV_OBJ_FLAG_HIDDEN);
    ui_Label10 = lv_label_create(ui_btnSettingsNext);
    lv_label_set_text(ui_Label10, "NEXT");

    ui_btnSettingsBack = lv_button_create(ui_Settings);
    lv_obj_add_flag(ui_btnSettingsBack, LV_OBJ_FLAG_HIDDEN);
    ui_Label11 = lv_label_create(ui_btnSettingsBack);
    lv_label_set_text(ui_Label11, "BACK");

    uic_Settings = ui_Settings;
    uic_lblSettingsVoltage = ui_lblSettingsVoltage;
    uic_lblSettingsAmpere = ui_lblSettingsAmpere;
    uic_lblSettingsFanRpm = ui_lblSettingsFanRpm;
    uic_SettingsContainer = ui_SettingsContainer;
    uic_lblCurrentSettings = ui_lblCurrentSettings;
    uic_txtbSettingsCurrentValue = ui_txtbSettingsCurrentValue;
    uic_txtVoltageRawLow = ui_txtVoltageRawLow;
    uic_txtVoltageActualLow = ui_txtVoltageActualLow;
    uic_txtVoltageRawHigh = ui_txtVoltageRawHigh;
    uic_txtVoltageActualHigh = ui_txtVoltageActualHigh;
    uic_txtAmpereRawLow = ui_txtAmpereRawLow;
    uic_txtAmpereActualLow = ui_txtAmpereActualLow;
    uic_txtAmpereRawHigh = ui_txtAmpereRawHigh;
    uic_txtAmpereActualHigh = ui_txtAmpereActualHigh;
    uic_txtWindBeforeRpmLow = ui_txtWindBeforeRpmLow;
    uic_txtWindBeforeActualLow = ui_txtWindBeforeActualLow;
    uic_txtWindBeforeRpmHigh = ui_txtWindBeforeRpmHigh;
    uic_txtWindBeforeActualHigh = ui_txtWindBeforeActualHigh;
    uic_txtWindAfterRpmLow = ui_txtWindAfterRpmLow;
    uic_txtWindAfterActualLow = ui_txtWindAfterActualLow;
    uic_txtWindAfterRpmHigh = ui_txtWindAfterRpmHigh;
    uic_txtWindAfterActualHigh = ui_txtWindAfterActualHigh;
    uic_btnSettingsNext = ui_btnSettingsNext;
    uic_btnSettingsSave = ui_btnSettingsSave;
    uic_btnSettingsBack = ui_btnSettingsBack;

    settings_controller_on_screen_init();
}

void ui_Settings_screen_destroy(void)
{
    if(ui_Settings) lv_obj_del(ui_Settings);

    uic_Settings = NULL;
    ui_Settings = NULL;
    ui_Label9 = NULL;
    uic_lblSettingsVoltage = NULL;
    ui_lblSettingsVoltage = NULL;
    uic_lblSettingsAmpere = NULL;
    ui_lblSettingsAmpere = NULL;
    uic_lblSettingsFanRpm = NULL;
    ui_lblSettingsFanRpm = NULL;
    uic_SettingsContainer = NULL;
    ui_SettingsContainer = NULL;
    uic_lblCurrentSettings = NULL;
    ui_lblCurrentSettings = NULL;
    uic_txtbSettingsCurrentValue = NULL;
    ui_txtbSettingsCurrentValue = NULL;
    uic_txtVoltageRawLow = NULL;
    ui_txtVoltageRawLow = NULL;
    uic_txtVoltageActualLow = NULL;
    ui_txtVoltageActualLow = NULL;
    uic_txtVoltageRawHigh = NULL;
    ui_txtVoltageRawHigh = NULL;
    uic_txtVoltageActualHigh = NULL;
    ui_txtVoltageActualHigh = NULL;
    uic_txtAmpereRawLow = NULL;
    ui_txtAmpereRawLow = NULL;
    uic_txtAmpereActualLow = NULL;
    ui_txtAmpereActualLow = NULL;
    uic_txtAmpereRawHigh = NULL;
    ui_txtAmpereRawHigh = NULL;
    uic_txtAmpereActualHigh = NULL;
    ui_txtAmpereActualHigh = NULL;
    uic_txtWindBeforeRpmLow = NULL;
    ui_txtWindBeforeRpmLow = NULL;
    uic_txtWindBeforeActualLow = NULL;
    ui_txtWindBeforeActualLow = NULL;
    uic_txtWindBeforeRpmHigh = NULL;
    ui_txtWindBeforeRpmHigh = NULL;
    uic_txtWindBeforeActualHigh = NULL;
    ui_txtWindBeforeActualHigh = NULL;
    uic_txtWindAfterRpmLow = NULL;
    ui_txtWindAfterRpmLow = NULL;
    uic_txtWindAfterActualLow = NULL;
    ui_txtWindAfterActualLow = NULL;
    uic_txtWindAfterRpmHigh = NULL;
    ui_txtWindAfterRpmHigh = NULL;
    uic_txtWindAfterActualHigh = NULL;
    ui_txtWindAfterActualHigh = NULL;
    ui_Keyboard2 = NULL;
    uic_btnSettingsNext = NULL;
    ui_btnSettingsNext = NULL;
    ui_Label10 = NULL;
    ui_btnCopyVoltageRaw = NULL;
    ui_btnCopyAmpereRaw = NULL;
    ui_btnCopyWindBeforeRpm = NULL;
    ui_btnCopyWindAfterRpm = NULL;
    uic_btnSettingsSave = NULL;
    ui_btnSettingsSave = NULL;
    ui_Label7 = NULL;
    uic_btnSettingsBack = NULL;
    ui_btnSettingsBack = NULL;
    ui_Label11 = NULL;
}