/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "bsp_pcnt.h"
#include "driver/pulse_cnt.h"
#include "driver/gpio.h"
#include "freertos/FreeRTOS.h"
#include "freertos/portmacro.h"
#include <stdbool.h>
#include <stdint.h>
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
static pcnt_unit_handle_t s_rpm_units[PCNT_UNIT_COUNT] = {NULL};
static volatile uint32_t s_gpio_edge_counts[PCNT_UNIT_COUNT] = {0};
static bool s_gpio_isr_service_installed = false;
static portMUX_TYPE s_gpio_edge_mux = portMUX_INITIALIZER_UNLOCKED;
/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

static void IRAM_ATTR rpm_gpio_isr_handler(void *arg)
{
    int unit_index = (int)(intptr_t)arg;
    if (unit_index < 0 || unit_index >= PCNT_UNIT_COUNT) return;

    portENTER_CRITICAL_ISR(&s_gpio_edge_mux);
    s_gpio_edge_counts[unit_index]++;
    portEXIT_CRITICAL_ISR(&s_gpio_edge_mux);
}

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t pcnt_sensor_init(int gpio_num, int unit_index)
{
    if (unit_index < 0 || unit_index >= PCNT_UNIT_COUNT) {
        PCNT_ERROR("Invalid PCNT unit index: %d", unit_index);
        return ESP_ERR_INVALID_ARG;
    }

    PCNT_INFO("Initializing PCNT unit %d for RPM on GPIO%d", unit_index, gpio_num);

    /* Configure PCNT unit */
    pcnt_unit_config_t unit_config = {
        .high_limit = 10000,
        .low_limit  = -1,
    };
    esp_err_t err = pcnt_new_unit(&unit_config, &s_rpm_units[unit_index]);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to create PCNT unit: %s", esp_err_to_name(err));
        return err;
    }

    /* Configure PCNT channel for RPM */
    pcnt_chan_config_t chan_config = {
        .edge_gpio_num  = gpio_num,
        .level_gpio_num = -1,  /* No level GPIO */
    };
    pcnt_channel_handle_t chan = NULL;
    err = pcnt_new_channel(s_rpm_units[unit_index], &chan_config, &chan);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to create PCNT channel: %s", esp_err_to_name(err));
        return err;
    }

    /* Count on rising edge, ignore falling edge */
    err = pcnt_channel_set_edge_action(chan,
                                        PCNT_CHANNEL_EDGE_ACTION_INCREASE,
                                        PCNT_CHANNEL_EDGE_ACTION_HOLD);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to set edge action: %s", esp_err_to_name(err));
        return err;
    }

    /* Configure glitch filter (1us) to reject noise */
    pcnt_glitch_filter_config_t filter_config = {
        .max_glitch_ns = 1000,
    };
    err = pcnt_unit_set_glitch_filter(s_rpm_units[unit_index], &filter_config);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to set glitch filter: %s", esp_err_to_name(err));
        return err;
    }

    /* Enable and start the unit */
    err = pcnt_unit_enable(s_rpm_units[unit_index]);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to enable PCNT unit: %s", esp_err_to_name(err));
        return err;
    }

    err = pcnt_unit_clear_count(s_rpm_units[unit_index]);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to clear PCNT count: %s", esp_err_to_name(err));
        return err;
    }

    err = pcnt_unit_start(s_rpm_units[unit_index]);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to start PCNT unit: %s", esp_err_to_name(err));
        return err;
    }

    /* Install GPIO interrupt service once, then attach rising-edge callback per RPM pin. */
    if (!s_gpio_isr_service_installed) {
        err = gpio_install_isr_service(0);
        if (err != ESP_OK && err != ESP_ERR_INVALID_STATE) {
            PCNT_ERROR("Failed to install GPIO ISR service: %s", esp_err_to_name(err));
            return err;
        }
        s_gpio_isr_service_installed = true;
    }

    err = gpio_set_intr_type(gpio_num, GPIO_INTR_POSEDGE);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to set GPIO interrupt type: %s", esp_err_to_name(err));
        return err;
    }
    err = gpio_isr_handler_add(gpio_num, rpm_gpio_isr_handler, (void *)(intptr_t)unit_index);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to add GPIO ISR handler: %s", esp_err_to_name(err));
        return err;
    }

    PCNT_INFO("PCNT unit %d initialized for RPM on GPIO%d", unit_index, gpio_num);
    return ESP_OK;
}

int pcnt_get_rpm_count(int unit_index)
{
    if (unit_index < 0 || unit_index >= PCNT_UNIT_COUNT || s_rpm_units[unit_index] == NULL) {
        PCNT_ERROR("Invalid PCNT unit index for get count: %d", unit_index);
        return 0;
    }

    int count = 0;
    esp_err_t err = pcnt_unit_get_count(s_rpm_units[unit_index], &count);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to get count: %s", esp_err_to_name(err));
        return 0;
    }
    PCNT_DEBUG("RPM pulse count unit %d: %d", unit_index, count);
    return count;
}

void pcnt_clear_rpm(int unit_index)
{
    if (unit_index < 0 || unit_index >= PCNT_UNIT_COUNT || s_rpm_units[unit_index] == NULL) {
        PCNT_ERROR("Invalid PCNT unit index for clear: %d", unit_index);
        return;
    }

    pcnt_unit_clear_count(s_rpm_units[unit_index]);
}

uint32_t pcnt_take_gpio_edge_count(int unit_index)
{
    if (unit_index < 0 || unit_index >= PCNT_UNIT_COUNT) {
        PCNT_ERROR("Invalid PCNT unit index for edge count: %d", unit_index);
        return 0;
    }

    uint32_t count = 0;
    portENTER_CRITICAL(&s_gpio_edge_mux);
    count = s_gpio_edge_counts[unit_index];
    s_gpio_edge_counts[unit_index] = 0;
    portEXIT_CRITICAL(&s_gpio_edge_mux);
    return count;
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
