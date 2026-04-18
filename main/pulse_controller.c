/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "pulse_controller.h"
#include "bsp_pcnt.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_timer.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/

/* Default configuration */
#define DEFAULT_WIND_FLOW_FACTOR    0.1f    /* RPM to wind flow conversion factor */
#define DEFAULT_RPM_PPR             1.0f    /* Pulses per revolution */

/* NVS namespace and keys */
#define NVS_NAMESPACE   "pulse_cfg"
#define NVS_KEY_FLOW_F  "flow_factor"
#define NVS_KEY_RPM_PPR "rpm_ppr"

static float s_wind_flow_factor = DEFAULT_WIND_FLOW_FACTOR;
static float s_rpm_ppr          = DEFAULT_RPM_PPR;
static float s_last_rpm         = 0.0f;
static float s_last_wind_flow   = 0.0f;
static int64_t s_last_sample_us = 0;

/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t pulse_controller_init(void)
{
    /* Initialize PCNT hardware */
    esp_err_t err = pcnt_sensor_init();
    if (err != ESP_OK) {
        PULSE_ERROR("PCNT init failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Try to load configuration from NVS */
    esp_err_t nvs_err = pulse_controller_load_nvs();
    if (nvs_err == ESP_OK) {
        PULSE_INFO("Pulse config loaded from NVS");
    } else {
        PULSE_INFO("Using default pulse config");
    }

    s_last_sample_us = esp_timer_get_time();

    PULSE_INFO("Pulse controller initialized (flow_factor=%.3f, ppr=%.1f)",
               s_wind_flow_factor, s_rpm_ppr);
    return ESP_OK;
}

float pulse_controller_read_rpm(void)
{
    int64_t now_us = esp_timer_get_time();
    int64_t elapsed_us = now_us - s_last_sample_us;

    /* Guard against zero or negative elapsed time */
    if (elapsed_us <= 0) {
        return s_last_rpm;
    }

    int count = pcnt_get_rpm_count();
    pcnt_clear_rpm();
    s_last_sample_us = now_us;

    float elapsed_sec = (float)elapsed_us / 1000000.0f;

    /* RPM = (pulses / ppr) / elapsed_sec * 60 */
    if (s_rpm_ppr > 0.0f) {
        s_last_rpm = ((float)count / s_rpm_ppr) / elapsed_sec * 60.0f;
    } else {
        s_last_rpm = 0.0f;
    }

    /* Derive wind flow from RPM */
    s_last_wind_flow = s_last_rpm * s_wind_flow_factor;

    PULSE_DEBUG("RPM=%.1f, WindFlow=%.3f (count=%d, elapsed=%.3fs)",
                s_last_rpm, s_last_wind_flow, count, elapsed_sec);
    return s_last_rpm;
}

float pulse_controller_read_wind_flow(void)
{
    /* Returns the wind flow calculated during the last read_rpm() call */
    return s_last_wind_flow;
}

float pulse_controller_get_flow_factor(void)
{
    return s_wind_flow_factor;
}

void pulse_controller_set_flow_factor(float factor)
{
    s_wind_flow_factor = factor;
    PULSE_INFO("Wind flow factor set to %.3f", factor);
}

float pulse_controller_get_rpm_ppr(void)
{
    return s_rpm_ppr;
}

void pulse_controller_set_rpm_ppr(float ppr)
{
    if (ppr > 0.0f) {
        s_rpm_ppr = ppr;
        PULSE_INFO("RPM PPR set to %.1f", ppr);
    }
}

esp_err_t pulse_controller_save_nvs(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        PULSE_ERROR("NVS open failed: %s", esp_err_to_name(err));
        return err;
    }

    err = nvs_set_blob(handle, NVS_KEY_FLOW_F, &s_wind_flow_factor, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_RPM_PPR, &s_rpm_ppr, sizeof(float));
    if (err != ESP_OK) goto cleanup;

    err = nvs_commit(handle);
    if (err == ESP_OK) {
        PULSE_INFO("Pulse config saved to NVS");
    }

cleanup:
    nvs_close(handle);
    if (err != ESP_OK) {
        PULSE_ERROR("NVS save failed: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t pulse_controller_load_nvs(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        return err;
    }

    size_t len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_FLOW_F, &s_wind_flow_factor, &len);
    if (err != ESP_OK) goto cleanup;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_RPM_PPR, &s_rpm_ppr, &len);

cleanup:
    nvs_close(handle);
    return err;
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
