// This file follows the generated UI naming style used by SquareLine Studio
// LVGL version: 9.2.2

#include "ui.h"
#include "gauges_controller.h"

lv_obj_t * uic_RecentData;
lv_obj_t * uic_tblRecentData;
lv_obj_t * ui_RecentData = NULL;
lv_obj_t * ui_lblRecentTitle = NULL;
lv_obj_t * ui_btnRecentChart = NULL;
lv_obj_t * ui_LabelRecentChart = NULL;
lv_obj_t * ui_btnRecentBack = NULL;
lv_obj_t * ui_LabelRecentBack = NULL;
lv_obj_t * ui_tblRecentData = NULL;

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

void ui_event_btnRecentChart(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_CLICKED) {
        _ui_screen_change(&ui_Data, LV_SCR_LOAD_ANIM_FADE_ON, 200, 0, &ui_Data_screen_init);
    }
}

void ui_event_btnRecentBack(lv_event_t * e)
{
    lv_event_code_t event_code = lv_event_get_code(e);

    if(event_code == LV_EVENT_CLICKED) {
        _ui_screen_change(&ui_MainMenu, LV_SCR_LOAD_ANIM_FADE_ON, 200, 0, &ui_MainMenu_screen_init);
    }
}

void ui_RecentData_screen_init(void)
{
    ui_RecentData = lv_obj_create(NULL);
    lv_obj_remove_flag(ui_RecentData, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_set_style_bg_color(ui_RecentData, lv_color_hex(0x0E0E1A), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_RecentData, 255, LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_lblRecentTitle = lv_label_create(ui_RecentData);
    lv_obj_set_width(ui_lblRecentTitle, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_lblRecentTitle, LV_SIZE_CONTENT);
    lv_obj_set_x(ui_lblRecentTitle, -260);
    lv_obj_set_y(ui_lblRecentTitle, -254);
    lv_obj_set_align(ui_lblRecentTitle, LV_ALIGN_CENTER);
    lv_label_set_text(ui_lblRecentTitle, "RECENT DATA");
    lv_obj_set_style_text_font(ui_lblRecentTitle, &lv_font_montserrat_42, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_lblRecentTitle, lv_color_hex(0xFFFFFF), LV_PART_MAIN | LV_STATE_DEFAULT);

    ui_btnRecentChart = lv_button_create(ui_RecentData);
    lv_obj_set_width(ui_btnRecentChart, 190);
    lv_obj_set_height(ui_btnRecentChart, 58);
    lv_obj_set_x(ui_btnRecentChart, 185);
    lv_obj_set_y(ui_btnRecentChart, -250);
    lv_obj_set_align(ui_btnRecentChart, LV_ALIGN_CENTER);
    lv_obj_remove_flag(ui_btnRecentChart, LV_OBJ_FLAG_SCROLLABLE);
    style_button(ui_btnRecentChart, 0x4D7DD3);

    ui_LabelRecentChart = lv_label_create(ui_btnRecentChart);
    lv_obj_set_width(ui_LabelRecentChart, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_LabelRecentChart, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_LabelRecentChart, LV_ALIGN_CENTER);
    lv_label_set_text(ui_LabelRecentChart, "CHART");

    ui_btnRecentBack = lv_button_create(ui_RecentData);
    lv_obj_set_width(ui_btnRecentBack, 190);
    lv_obj_set_height(ui_btnRecentBack, 58);
    lv_obj_set_x(ui_btnRecentBack, 405);
    lv_obj_set_y(ui_btnRecentBack, -250);
    lv_obj_set_align(ui_btnRecentBack, LV_ALIGN_CENTER);
    lv_obj_remove_flag(ui_btnRecentBack, LV_OBJ_FLAG_SCROLLABLE);
    style_button(ui_btnRecentBack, 0xD34D4D);

    ui_LabelRecentBack = lv_label_create(ui_btnRecentBack);
    lv_obj_set_width(ui_LabelRecentBack, LV_SIZE_CONTENT);
    lv_obj_set_height(ui_LabelRecentBack, LV_SIZE_CONTENT);
    lv_obj_set_align(ui_LabelRecentBack, LV_ALIGN_CENTER);
    lv_label_set_text(ui_LabelRecentBack, "BACK");

    ui_tblRecentData = lv_table_create(ui_RecentData);
    lv_obj_set_width(ui_tblRecentData, 940);
    lv_obj_set_height(ui_tblRecentData, 465);
    lv_obj_set_x(ui_tblRecentData, 0);
    lv_obj_set_y(ui_tblRecentData, 20);
    lv_obj_set_align(ui_tblRecentData, LV_ALIGN_CENTER);
    lv_obj_add_flag(ui_tblRecentData, LV_OBJ_FLAG_SCROLLABLE);
    lv_table_set_column_count(ui_tblRecentData, 8);
    lv_table_set_row_count(ui_tblRecentData, 51);
    lv_table_set_column_width(ui_tblRecentData, 0, 165);
    lv_table_set_column_width(ui_tblRecentData, 1, 90);
    lv_table_set_column_width(ui_tblRecentData, 2, 90);
    lv_table_set_column_width(ui_tblRecentData, 3, 90);
    lv_table_set_column_width(ui_tblRecentData, 4, 110);
    lv_table_set_column_width(ui_tblRecentData, 5, 110);
    lv_table_set_column_width(ui_tblRecentData, 6, 125);
    lv_table_set_column_width(ui_tblRecentData, 7, 125);
    lv_table_set_cell_value(ui_tblRecentData, 0, 0, "Time");
    lv_table_set_cell_value(ui_tblRecentData, 0, 1, "V");
    lv_table_set_cell_value(ui_tblRecentData, 0, 2, "A");
    lv_table_set_cell_value(ui_tblRecentData, 0, 3, "W");
    lv_table_set_cell_value(ui_tblRecentData, 0, 4, "Fan RPM");
    lv_table_set_cell_value(ui_tblRecentData, 0, 5, "Gen RPM");
    lv_table_set_cell_value(ui_tblRecentData, 0, 6, "Wind In");
    lv_table_set_cell_value(ui_tblRecentData, 0, 7, "Wind Out");
    lv_obj_set_style_bg_color(ui_tblRecentData, lv_color_hex(0x141827), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_tblRecentData, 255, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_tblRecentData, lv_color_hex(0x2D2D44), LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_tblRecentData, 1, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_radius(ui_tblRecentData, 6, LV_PART_MAIN | LV_STATE_DEFAULT);
    lv_obj_set_style_pad_all(ui_tblRecentData, 4, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_text_color(ui_tblRecentData, lv_color_hex(0xFFFFFF), LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_text_font(ui_tblRecentData, &lv_font_montserrat_14, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_color(ui_tblRecentData, lv_color_hex(0x1D2638), LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_bg_opa(ui_tblRecentData, 255, LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_border_color(ui_tblRecentData, lv_color_hex(0x2D2D44), LV_PART_ITEMS | LV_STATE_DEFAULT);
    lv_obj_set_style_border_width(ui_tblRecentData, 1, LV_PART_ITEMS | LV_STATE_DEFAULT);

    lv_obj_add_event_cb(ui_btnRecentChart, ui_event_btnRecentChart, LV_EVENT_ALL, NULL);
    lv_obj_add_event_cb(ui_btnRecentBack, ui_event_btnRecentBack, LV_EVENT_ALL, NULL);

    uic_RecentData = ui_RecentData;
    uic_tblRecentData = ui_tblRecentData;

    gauges_controller_refresh_recent_table();
}

void ui_RecentData_screen_destroy(void)
{
    if(ui_RecentData) lv_obj_del(ui_RecentData);

    uic_RecentData = NULL;
    ui_RecentData = NULL;
    ui_lblRecentTitle = NULL;
    ui_btnRecentChart = NULL;
    ui_LabelRecentChart = NULL;
    ui_btnRecentBack = NULL;
    ui_LabelRecentBack = NULL;
    uic_tblRecentData = NULL;
    ui_tblRecentData = NULL;
}
