/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "bsp_pcnt.h"
#include "driver/pulse_cnt.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/
static pcnt_unit_handle_t s_rpm_unit = NULL;
/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t pcnt_sensor_init(void)
{
    PCNT_INFO("Initializing PCNT for RPM on GPIO%d", PCNT_RPM_GPIO);

    /* Configure PCNT unit */
    pcnt_unit_config_t unit_config = {
        .high_limit = 10000,
        .low_limit  = -1,
    };
    esp_err_t err = pcnt_new_unit(&unit_config, &s_rpm_unit);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to create PCNT unit: %s", esp_err_to_name(err));
        return err;
    }

    /* Configure PCNT channel for RPM */
    pcnt_chan_config_t chan_config = {
        .edge_gpio_num  = PCNT_RPM_GPIO,
        .level_gpio_num = -1,  /* No level GPIO */
    };
    pcnt_channel_handle_t chan = NULL;
    err = pcnt_new_channel(s_rpm_unit, &chan_config, &chan);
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
    err = pcnt_unit_set_glitch_filter(s_rpm_unit, &filter_config);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to set glitch filter: %s", esp_err_to_name(err));
        return err;
    }

    /* Enable and start the unit */
    err = pcnt_unit_enable(s_rpm_unit);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to enable PCNT unit: %s", esp_err_to_name(err));
        return err;
    }

    err = pcnt_unit_clear_count(s_rpm_unit);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to clear PCNT count: %s", esp_err_to_name(err));
        return err;
    }

    err = pcnt_unit_start(s_rpm_unit);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to start PCNT unit: %s", esp_err_to_name(err));
        return err;
    }

    PCNT_INFO("PCNT initialized for RPM on GPIO%d", PCNT_RPM_GPIO);
    return ESP_OK;
}

int pcnt_get_rpm_count(void)
{
    int count = 0;
    esp_err_t err = pcnt_unit_get_count(s_rpm_unit, &count);
    if (err != ESP_OK) {
        PCNT_ERROR("Failed to get count: %s", esp_err_to_name(err));
        return 0;
    }
    PCNT_DEBUG("RPM pulse count: %d", count);
    return count;
}

void pcnt_clear_rpm(void)
{
    pcnt_unit_clear_count(s_rpm_unit);
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
