/*————————————————————————————————————————Header file declaration————————————————————————————————————————*/
#include "sensor.h"
#include "bsp_ina219.h"
#include "nvs_flash.h"
#include "nvs.h"
#include <string.h>
/*——————————————————————————————————————Header file declaration end——————————————————————————————————————*/

/*——————————————————————————————————————————Variable declaration—————————————————————————————————————————*/

/* Default voltage calibration (2-point) */
#define V_RAW_REF_LOW    0.0f
#define V_REF_LOW        0.0f
#define V_RAW_REF_HIGH   33.0f
#define V_REF_HIGH       32.0f

/* Default ampere calibration (2-point) */
#define A_RAW_REF_LOW    0.0f
#define A_REF_LOW        0.0f
#define A_RAW_REF_HIGH   3.2f
#define A_REF_HIGH       3.2f

/* NVS namespace and keys */
#define NVS_NAMESPACE    "sensor_cal"
#define NVS_KEY_V_RAW1   "v_raw1"
#define NVS_KEY_V_ACT1   "v_act1"
#define NVS_KEY_V_RAW2   "v_raw2"
#define NVS_KEY_V_ACT2   "v_act2"
#define NVS_KEY_A_RAW1   "a_raw1"
#define NVS_KEY_A_ACT1   "a_act1"
#define NVS_KEY_A_RAW2   "a_raw2"
#define NVS_KEY_A_ACT2   "a_act2"

static sensor_cal_t s_voltage_cal;
static sensor_cal_t s_ampere_cal;

/* EMA (Exponential Moving Average) filter state */
/* alpha=0.2: new = 0.2*sample + 0.8*prev  — smooths noise while staying responsive */
#define SENSOR_EMA_ALPHA        0.2f
#define SENSOR_EMA_UNINITIALIZED -999.0f

/* Display scale factors, applied after calibration (thesis setup — not a traceable reference) */
#define SENSOR_VOLTAGE_MULTIPLIER 1.5f
#define SENSOR_CURRENT_MULTIPLIER 10.0f

/* Current dead-band: readings below this magnitude are clamped to 0 to suppress idle noise */
#define SENSOR_CURRENT_DEADBAND 0.001f   /* 1 mA — keeps low-load readings visible while filtering jitter */

static float s_ema_voltage = SENSOR_EMA_UNINITIALIZED;
static float s_ema_current = SENSOR_EMA_UNINITIALIZED;
static float s_last_raw_voltage = 0.0f;
static float s_last_raw_current = 0.0f;

/* Filtered readings produced by the most recent sensor_sample().
 * Start negative so consumers treat them as invalid until the first sample. */
static float s_last_voltage = -1.0f;
static float s_last_current = -1.0f;

/*————————————————————————————————————————Variable declaration end———————————————————————————————————————*/

/*—————————————————————————————————————————Internal functions————————————————————————————————————————————*/

/**
 * @brief Apply 2-point linear calibration: actual = slope * raw + offset
 */
static float apply_calibration(float raw, const sensor_cal_t *cal)
{
    float denom = cal->raw2 - cal->raw1;
    if (denom == 0.0f) {
        /* Avoid divide by zero — return raw value */
        return raw;
    }
    float slope  = (cal->actual2 - cal->actual1) / denom;
    float offset = cal->actual1 - slope * cal->raw1;
    return slope * raw + offset;
}

static void load_defaults(void)
{
    s_voltage_cal.raw1    = V_RAW_REF_LOW;
    s_voltage_cal.actual1 = V_REF_LOW;
    s_voltage_cal.raw2    = V_RAW_REF_HIGH;
    s_voltage_cal.actual2 = V_REF_HIGH;

    s_ampere_cal.raw1    = A_RAW_REF_LOW;
    s_ampere_cal.actual1 = A_REF_LOW;
    s_ampere_cal.raw2    = A_RAW_REF_HIGH;
    s_ampere_cal.actual2 = A_REF_HIGH;
}

/*———————————————————————————————————————Internal functions end——————————————————————————————————————————*/

/*—————————————————————————————————————————Functional function———————————————————————————————————————————*/

esp_err_t sensor_init(void)
{
    /* Load default calibration values */
    load_defaults();

    /* Reset EMA filter state */
    s_ema_voltage = SENSOR_EMA_UNINITIALIZED;
    s_ema_current = SENSOR_EMA_UNINITIALIZED;

    /* Initialize INA219 hardware */
    esp_err_t err = ina219_init();
    if (err != ESP_OK) {
        SENSOR_ERROR("INA219 init failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Try to load calibration from NVS (non-fatal if missing) */
    esp_err_t nvs_err = sensor_load_cal_nvs();
    if (nvs_err == ESP_OK) {
        SENSOR_INFO("Calibration loaded from NVS");
    } else {
        SENSOR_INFO("Using default calibration values");
    }

    SENSOR_INFO("Sensor module initialized");
    SENSOR_INFO("V cal: raw[%.3f->%.3f] actual[%.3f->%.3f]",
                s_voltage_cal.raw1, s_voltage_cal.raw2,
                s_voltage_cal.actual1, s_voltage_cal.actual2);
    SENSOR_INFO("A cal: raw[%.3f->%.3f] actual[%.3f->%.3f]",
                s_ampere_cal.raw1, s_ampere_cal.raw2,
                s_ampere_cal.actual1, s_ampere_cal.actual2);
    return ESP_OK;
}

void sensor_sample(void)
{
    /* Voltage: read, calibrate, filter. Negative = INA219 error (passed through). */
    float raw_v = ina219_read_bus_voltage();
    if (raw_v < 0.0f) {
        s_last_voltage = raw_v;
    } else {
        s_last_raw_voltage = raw_v;
        float calibrated = apply_calibration(raw_v, &s_voltage_cal) * SENSOR_VOLTAGE_MULTIPLIER;
        /* EMA filter — seed on first valid reading */
        if (s_ema_voltage == SENSOR_EMA_UNINITIALIZED) {
            s_ema_voltage = calibrated;
        } else {
            s_ema_voltage = SENSOR_EMA_ALPHA * calibrated + (1.0f - SENSOR_EMA_ALPHA) * s_ema_voltage;
        }
        s_last_voltage = s_ema_voltage;
    }

    /* Current: read, calibrate, filter, dead-band. */
    float raw_a = ina219_read_current();
    if (raw_a < 0.0f) {
        s_last_current = raw_a;
    } else {
        s_last_raw_current = raw_a;
        float calibrated = apply_calibration(raw_a, &s_ampere_cal) * SENSOR_CURRENT_MULTIPLIER;
        /* EMA filter — seed on first valid reading */
        if (s_ema_current == SENSOR_EMA_UNINITIALIZED) {
            s_ema_current = calibrated;
        } else {
            s_ema_current = SENSOR_EMA_ALPHA * calibrated + (1.0f - SENSOR_EMA_ALPHA) * s_ema_current;
        }
        /* Dead-band: clamp near-zero current noise to 0 */
        if (s_ema_current > -SENSOR_CURRENT_DEADBAND && s_ema_current < SENSOR_CURRENT_DEADBAND) {
            s_ema_current = 0.0f;
        }
        s_last_current = s_ema_current;
    }
}

float sensor_read_voltage(void)
{
    /* Cached result of the last sensor_sample(); does not touch I2C or the filter. */
    return s_last_voltage;
}

float sensor_read_ampere(void)
{
    /* Cached result of the last sensor_sample(); does not touch I2C or the filter. */
    return s_last_current;
}

float sensor_read_raw_voltage(void)
{
    /* Return the value cached by the last sensor_sample() call.
     * Avoids a live I2C read inside lv_timer_handler() (settings live-value labels). */
    return s_last_raw_voltage;
}

float sensor_read_raw_ampere(void)
{
    return s_last_raw_current;
}

void sensor_get_voltage_cal(sensor_cal_t *cal)
{
    if (cal) {
        memcpy(cal, &s_voltage_cal, sizeof(sensor_cal_t));
    }
}

void sensor_set_voltage_cal(const sensor_cal_t *cal)
{
    if (cal) {
        memcpy(&s_voltage_cal, cal, sizeof(sensor_cal_t));
        SENSOR_INFO("Voltage cal updated: raw[%.3f->%.3f] actual[%.3f->%.3f]",
                    cal->raw1, cal->raw2, cal->actual1, cal->actual2);
    }
}

void sensor_get_ampere_cal(sensor_cal_t *cal)
{
    if (cal) {
        memcpy(cal, &s_ampere_cal, sizeof(sensor_cal_t));
    }
}

void sensor_set_ampere_cal(const sensor_cal_t *cal)
{
    if (cal) {
        memcpy(&s_ampere_cal, cal, sizeof(sensor_cal_t));
        SENSOR_INFO("Ampere cal updated: raw[%.3f->%.3f] actual[%.3f->%.3f]",
                    cal->raw1, cal->raw2, cal->actual1, cal->actual2);
    }
}

esp_err_t sensor_save_cal_nvs(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READWRITE, &handle);
    if (err != ESP_OK) {
        SENSOR_ERROR("NVS open failed: %s", esp_err_to_name(err));
        return err;
    }

    /* Store as blobs — voltage calibration */
    err = nvs_set_blob(handle, NVS_KEY_V_RAW1, &s_voltage_cal.raw1, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_V_ACT1, &s_voltage_cal.actual1, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_V_RAW2, &s_voltage_cal.raw2, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_V_ACT2, &s_voltage_cal.actual2, sizeof(float));
    if (err != ESP_OK) goto cleanup;

    /* Ampere calibration */
    err = nvs_set_blob(handle, NVS_KEY_A_RAW1, &s_ampere_cal.raw1, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_A_ACT1, &s_ampere_cal.actual1, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_A_RAW2, &s_ampere_cal.raw2, sizeof(float));
    if (err != ESP_OK) goto cleanup;
    err = nvs_set_blob(handle, NVS_KEY_A_ACT2, &s_ampere_cal.actual2, sizeof(float));
    if (err != ESP_OK) goto cleanup;

    err = nvs_commit(handle);
    if (err == ESP_OK) {
        SENSOR_INFO("Calibration saved to NVS");
    }

cleanup:
    nvs_close(handle);
    if (err != ESP_OK) {
        SENSOR_ERROR("NVS save failed: %s", esp_err_to_name(err));
    }
    return err;
}

esp_err_t sensor_load_cal_nvs(void)
{
    nvs_handle_t handle;
    esp_err_t err = nvs_open(NVS_NAMESPACE, NVS_READONLY, &handle);
    if (err != ESP_OK) {
        return err;  /* Not an error if no NVS data yet */
    }

    size_t len = sizeof(float);

    /* Load voltage calibration */
    err = nvs_get_blob(handle, NVS_KEY_V_RAW1, &s_voltage_cal.raw1, &len);
    if (err != ESP_OK) goto cleanup;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_V_ACT1, &s_voltage_cal.actual1, &len);
    if (err != ESP_OK) goto cleanup;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_V_RAW2, &s_voltage_cal.raw2, &len);
    if (err != ESP_OK) goto cleanup;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_V_ACT2, &s_voltage_cal.actual2, &len);
    if (err != ESP_OK) goto cleanup;

    /* Load ampere calibration */
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_A_RAW1, &s_ampere_cal.raw1, &len);
    if (err != ESP_OK) goto cleanup;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_A_ACT1, &s_ampere_cal.actual1, &len);
    if (err != ESP_OK) goto cleanup;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_A_RAW2, &s_ampere_cal.raw2, &len);
    if (err != ESP_OK) goto cleanup;
    len = sizeof(float);
    err = nvs_get_blob(handle, NVS_KEY_A_ACT2, &s_ampere_cal.actual2, &len);

cleanup:
    nvs_close(handle);
    return err;
}

/*———————————————————————————————————————Functional function end—————————————————————————————————————————*/
