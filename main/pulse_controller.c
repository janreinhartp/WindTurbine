/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "pulse_controller.h"
#include "bsp_pcnt.h"
#include "nvs_flash.h"
#include "nvs.h"
#include "esp_timer.h"
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/

/* Default configuration */
#define DEFAULT_WIND_FACTOR    0.01f   /* Fan RPM to wind speed conversion factor */
#define DEFAULT_RPM_PPR        1.0f    /* Pulses per revolution */
#define FAN_RPM_MULTIPLIER     1.0f    /* Fan RPM is used as measured */
#define GEN_RPM_MULTIPLIER     1.5f    /* Generator RPM = measured RPM x 1.5 */
#define DEFAULT_WIND_RPM_LOW   0.0f
#define DEFAULT_WIND_RPM_HIGH  100.0f

/* NVS namespace and keys */
#define NVS_NAMESPACE       "pulse_cfg"
#define NVS_KEY_FLOW_F      "flow_factor"
#define NVS_KEY_RPM_PPR     "rpm_ppr"
#define NVS_KEY_WIND_BEFORE "wind_before"
#define NVS_KEY_WIND_AFTER  "wind_after"
#define NVS_KEY_WB_RPM1     "wb_rpm1"
#define NVS_KEY_WB_ACT1     "wb_act1"
#define NVS_KEY_WB_RPM2     "wb_rpm2"
#define NVS_KEY_WB_ACT2     "wb_act2"
#define NVS_KEY_WA_RPM1     "wa_rpm1"
#define NVS_KEY_WA_ACT1     "wa_act1"
#define NVS_KEY_WA_RPM2     "wa_rpm2"
#define NVS_KEY_WA_ACT2     "wa_act2"
#define NVS_KEY_FAN_PPR     "fan_ppr"
#define NVS_KEY_GEN_PPR     "gen_ppr"

typedef struct {
    int unit_index;
    float ppr;
    float multiplier;   /* applied after the PPR conversion */
    float last_rpm;
    int64_t last_sample_us;
} rpm_channel_t;

static rpm_channel_t s_fan = {
    .unit_index = PCNT_FAN_UNIT,
    .ppr = DEFAULT_RPM_PPR,
    .multiplier = FAN_RPM_MULTIPLIER,
};
static rpm_channel_t s_gen = {
    .unit_index = PCNT_GEN_UNIT,
    .ppr = DEFAULT_RPM_PPR,
    .multiplier = GEN_RPM_MULTIPLIER,
};
static float s_wind_before_factor = DEFAULT_WIND_FACTOR;
static float s_wind_after_factor  = DEFAULT_WIND_FACTOR;
static pulse_wind_cal_t s_wind_before_cal = {
    .rpm1 = DEFAULT_WIND_RPM_LOW,
    .actual1 = 0.0f,
    .rpm2 = DEFAULT_WIND_RPM_HIGH,
    .actual2 = DEFAULT_WIND_RPM_HIGH * DEFAULT_WIND_FACTOR,
};
static pulse_wind_cal_t s_wind_after_cal = {
    .rpm1 = DEFAULT_WIND_RPM_LOW,
    .actual1 = 0.0f,
    .rpm2 = DEFAULT_WIND_RPM_HIGH,
    .actual2 = DEFAULT_WIND_RPM_HIGH * DEFAULT_WIND_FACTOR,
};
static float s_last_wind_before   = 0.0f;
static float s_last_wind_after    = 0.0f;

/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t pulse_controller_init(void)
{
    /* Initialize PCNT hardware */
    esp_err_t err = pcnt_sensor_init(PCNT_FAN_RPM_GPIO, PCNT_FAN_UNIT);
    if (err != ESP_OK) {
        PULSE_ERROR("Fan PCNT init failed: %s", esp_err_to_name(err));
        return err;
    }

    err = pcnt_sensor_init(PCNT_GEN_RPM_GPIO, PCNT_GEN_UNIT);
    if (err != ESP_OK) {
        PULSE_ERROR("Generator PCNT init failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Try to load configuration from NVS */
    esp_err_t nvs_err = pulse_controller_load_nvs();
    if (nvs_err == ESP_OK) {
        PULSE_INFO("Pulse config loaded from NVS");
    } else {
        PULSE_INFO("Using default pulse config");
    }

    int64_t now_us = esp_timer_get_time();
    s_fan.last_sample_us = now_us;
    s_gen.last_sample_us = now_us;

    PULSE_INFO("Pulse controller initialized (fan_gpio=%d, gen_gpio=%d, fan_ppr=%.1f, gen_ppr=%.1f, gen_mult=%.2f, wind_before=%.3f, wind_after=%.3f)",
               PCNT_FAN_RPM_GPIO, PCNT_GEN_RPM_GPIO, s_fan.ppr, s_gen.ppr, s_gen.multiplier,
               s_wind_before_factor, s_wind_after_factor);
    return ESP_OK;
}

static float sample_rpm_channel(rpm_channel_t *channel)
{
    int64_t now_us = esp_timer_get_time();
    int64_t elapsed_us = now_us - channel->last_sample_us;

    /* Guard against zero or negative elapsed time */
    if (elapsed_us <= 0) {
        return channel->last_rpm;
    }

    int count = pcnt_get_rpm_count(channel->unit_index);
    uint32_t gpio_edges = pcnt_take_gpio_edge_count(channel->unit_index);
    pcnt_clear_rpm(channel->unit_index);
    channel->last_sample_us = now_us;

    float elapsed_sec = (float)elapsed_us / 1000000.0f;

    /* RPM = (pulses / ppr) / elapsed_sec * 60 * multiplier */
    if (channel->ppr > 0.0f) {
        channel->last_rpm = ((float)count / channel->ppr) / elapsed_sec * 60.0f * channel->multiplier;
    } else {
        channel->last_rpm = 0.0f;
    }

    PULSE_DEBUG("Unit %d RPM=%.1f (count=%d, elapsed=%.3fs)",
                channel->unit_index, channel->last_rpm, count, elapsed_sec);

    if (gpio_edges > 0) {
        PULSE_INFO("RPM sensor trigger unit=%d edges=%lu pcnt_count=%d rpm=%.1f",
                   channel->unit_index, (unsigned long)gpio_edges, count, channel->last_rpm);
    }
    return channel->last_rpm;
}

static float wind_cal_to_factor(const pulse_wind_cal_t *cal)
{
    float delta_rpm = cal->rpm2 - cal->rpm1;
    if (delta_rpm == 0.0f) return DEFAULT_WIND_FACTOR;
    return (cal->actual2 - cal->actual1) / delta_rpm;
}

static float apply_wind_cal(float fan_rpm, const pulse_wind_cal_t *cal)
{
    float slope = wind_cal_to_factor(cal);
    float offset = cal->actual1 - (slope * cal->rpm1);
    return (slope * fan_rpm) + offset;
}

static void set_wind_cal_from_factor(pulse_wind_cal_t *cal, float factor)
{
    cal->rpm1 = DEFAULT_WIND_RPM_LOW;
    cal->actual1 = 0.0f;
    cal->rpm2 = DEFAULT_WIND_RPM_HIGH;
    cal->actual2 = DEFAULT_WIND_RPM_HIGH * factor;
}

float pulse_controller_read_fan_rpm(void)
{
    float fan_rpm = sample_rpm_channel(&s_fan);
    s_last_wind_before = apply_wind_cal(fan_rpm, &s_wind_before_cal);
    s_last_wind_after = apply_wind_cal(fan_rpm, &s_wind_after_cal);
    return fan_rpm;
}

float pulse_controller_get_last_fan_rpm(void)
{
    return s_fan.last_rpm;
}

float pulse_controller_get_last_gen_rpm(void)
{
    return s_gen.last_rpm;
}

float pulse_controller_read_gen_rpm(void)
{
    return sample_rpm_channel(&s_gen);
}

float pulse_controller_read_wind_before(void)
{
    return s_last_wind_before;
}

float pulse_controller_read_wind_after(void)
{
    return s_last_wind_after;
}

float pulse_controller_read_rpm(void)
{
    return pulse_controller_read_gen_rpm();
}

float pulse_controller_read_wind_flow(void)
{
    return pulse_controller_read_wind_before();
}

float pulse_controller_get_wind_before_factor(void)
{
    return wind_cal_to_factor(&s_wind_before_cal);
}

float pulse_controller_get_wind_after_factor(void)
{
    return wind_cal_to_factor(&s_wind_after_cal);
}

void pulse_controller_set_wind_before_factor(float factor)
{
    s_wind_before_factor = factor;
    set_wind_cal_from_factor(&s_wind_before_cal, factor);
    PULSE_INFO("Wind before factor set to %.3f", factor);
}

void pulse_controller_set_wind_after_factor(float factor)
{
    s_wind_after_factor = factor;
    set_wind_cal_from_factor(&s_wind_after_cal, factor);
    PULSE_INFO("Wind after factor set to %.3f", factor);
}

void pulse_controller_get_wind_before_cal(pulse_wind_cal_t *cal)
{
    if (cal) *cal = s_wind_before_cal;
}

void pulse_controller_get_wind_after_cal(pulse_wind_cal_t *cal)
{
    if (cal) *cal = s_wind_after_cal;
}

void pulse_controller_set_wind_before_cal(const pulse_wind_cal_t *cal)
{
    if (cal == NULL || cal->rpm1 == cal->rpm2) return;
    s_wind_before_cal = *cal;
    s_wind_before_factor = wind_cal_to_factor(&s_wind_before_cal);
    PULSE_INFO("Wind before calibration set (rpm1=%.1f actual1=%.2f rpm2=%.1f actual2=%.2f)",
               cal->rpm1, cal->actual1, cal->rpm2, cal->actual2);
}

void pulse_controller_set_wind_after_cal(const pulse_wind_cal_t *cal)
{
    if (cal == NULL || cal->rpm1 == cal->rpm2) return;
    s_wind_after_cal = *cal;
    s_wind_after_factor = wind_cal_to_factor(&s_wind_after_cal);
    PULSE_INFO("Wind after calibration set (rpm1=%.1f actual1=%.2f rpm2=%.1f actual2=%.2f)",
               cal->rpm1, cal->actual1, cal->rpm2, cal->actual2);
}

float pulse_controller_get_fan_ppr(void)
{
    return s_fan.ppr;
}

float pulse_controller_get_gen_ppr(void)
{
    return s_gen.ppr;
}

void pulse_controller_set_fan_ppr(float ppr)
{
    if (ppr > 0.0f) {
        s_fan.ppr = ppr;
        PULSE_INFO("Fan RPM PPR set to %.1f", ppr);
    }
}

void pulse_controller_set_gen_ppr(float ppr)
{
    if (ppr > 0.0f) {
        s_gen.ppr = ppr;
        PULSE_INFO("Generator RPM PPR set to %.1f", ppr);
    }
}

float pulse_controller_get_flow_factor(void)
{
    return pulse_controller_get_wind_before_factor();
}

void pulse_controller_set_flow_factor(float factor)
{
    pulse_controller_set_wind_before_factor(factor);
}

float pulse_controller_get_rpm_ppr(void)
{
    return pulse_controller_get_gen_ppr();
}

void pulse_controller_set_rpm_ppr(float ppr)
{
    pulse_controller_set_gen_ppr(ppr);
}

esp_err_t pulse_controller_save_nvs(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        PULSE_ERROR("NVS open failed: %s", esp_err_to_name(err));
        return err;
    }

    s_wind_before_factor = wind_cal_to_factor(&s_wind_before_cal);
    s_wind_after_factor = wind_cal_to_factor(&s_wind_after_cal);

    err = nvs_set_blob(handle, NVS_KEY_WIND_BEFORE, &s_wind_before_factor, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_WIND_AFTER, &s_wind_after_factor, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_WB_RPM1, &s_wind_before_cal.rpm1, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_WB_ACT1, &s_wind_before_cal.actual1, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_WB_RPM2, &s_wind_before_cal.rpm2, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_WB_ACT2, &s_wind_before_cal.actual2, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_WA_RPM1, &s_wind_after_cal.rpm1, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_WA_ACT1, &s_wind_after_cal.actual1, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_WA_RPM2, &s_wind_after_cal.rpm2, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_WA_ACT2, &s_wind_after_cal.actual2, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_FAN_PPR, &s_fan.ppr, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_GEN_PPR, &s_gen.ppr, sizeof(float));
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

    esp_err_t final_err = ESP_OK;
    size_t len = sizeof(float);

    err = nvs_get_blob(handle, NVS_KEY_WIND_BEFORE, &s_wind_before_factor, &len);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        len = sizeof(float);
        err = nvs_get_blob(handle, NVS_KEY_FLOW_F, &s_wind_before_factor, &len);
    }
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;
    set_wind_cal_from_factor(&s_wind_before_cal, s_wind_before_factor);

    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_WIND_AFTER, &s_wind_after_factor, &len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;
    set_wind_cal_from_factor(&s_wind_after_cal, s_wind_after_factor);

    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_WB_RPM1, &s_wind_before_cal.rpm1, &len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_WB_ACT1, &s_wind_before_cal.actual1, &len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_WB_RPM2, &s_wind_before_cal.rpm2, &len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_WB_ACT2, &s_wind_before_cal.actual2, &len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;

    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_WA_RPM1, &s_wind_after_cal.rpm1, &len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_WA_ACT1, &s_wind_after_cal.actual1, &len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_WA_RPM2, &s_wind_after_cal.rpm2, &len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_WA_ACT2, &s_wind_after_cal.actual2, &len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;

    s_wind_before_factor = wind_cal_to_factor(&s_wind_before_cal);
    s_wind_after_factor = wind_cal_to_factor(&s_wind_after_cal);

    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_FAN_PPR, &s_fan.ppr, &len);
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;

    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_GEN_PPR, &s_gen.ppr, &len);
    if (err == ESP_ERR_NVS_NOT_FOUND) {
        len = sizeof(float);
        err = nvs_get_blob(handle, NVS_KEY_RPM_PPR, &s_gen.ppr, &len);
    }
    if (err != ESP_OK && err != ESP_ERR_NVS_NOT_FOUND) final_err = err;

    nvs_close(handle);
    return final_err;
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
