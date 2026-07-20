---
applyTo: "main/pulse_controller.c,main/include/pulse_controller.h,peripheral/bsp_pcnt/**"
---

# Pulse Controller Conventions — Wind Turbine RPM & Wind Speed

## Two PCNT Channels

| Channel | GPIO | Variable | NVS PPR Key |
|---------|------|----------|-------------|
| A (Unit 0) | **GPIO 2** | Fan Motor RPM | `fan_ppr` |
| B (Unit 1) | **GPIO 3** | Generator RPM | `gen_ppr` |

## Public API (pulse_controller.h)
```c
esp_err_t pulse_controller_init(void);

float pulse_controller_read_fan_rpm(void);
float pulse_controller_read_gen_rpm(void);
float pulse_controller_read_wind_before(void);   // fan_rpm * wind_cal_before_factor
float pulse_controller_read_wind_after(void);    // fan_rpm * wind_cal_after_factor

void pulse_controller_set_fan_ppr(float ppr);
void pulse_controller_set_gen_ppr(float ppr);
void pulse_controller_set_wind_before_factor(float f);
void pulse_controller_set_wind_after_factor(float f);

float pulse_controller_get_wind_before_factor(void);
float pulse_controller_get_wind_after_factor(void);
float pulse_controller_get_fan_ppr(void);
float pulse_controller_get_gen_ppr(void);

esp_err_t pulse_controller_save_nvs(void);
esp_err_t pulse_controller_load_nvs(void);
```

## RPM Calculation
```c
// Same formula for both channels:
RPM = (pulses / ppr) / elapsed_sec * 60.0f
// Use esp_timer_get_time() for elapsed_sec (returns µs — divide by 1e6)
```

## Wind Speed Derivation
Wind speed is NOT directly measured — it is derived from Fan Motor RPM:
```c
wind_before = fan_rpm * wind_cal_before_factor;  // upstream of generator
wind_after  = fan_rpm * wind_cal_after_factor;   // downstream of generator
```
Default factors: `0.01f` (adjust via calibration UI and NVS).

## NVS Namespace: `"pulse_cfg"`
Keys: `fan_ppr`, `gen_ppr`, `wind_before`, `wind_after`  
(Legacy key `flow_factor` may exist on existing devices — load it as fallback for `wind_before`.)

## PCNT Configuration
- Rising-edge counting, 1 µs glitch filter
- High limit: 10000, low limit: -1
- Clear count after each RPM sample with `pcnt_clear_rpm(unit)`

## bsp_pcnt Extension
The BSP currently supports one unit. To add a second:
- Pass `unit_index` (0 or 1) to `pcnt_sensor_init(gpio, unit_index)`
- Store two `pcnt_unit_handle_t` handles in static array
- `pcnt_get_rpm_count(unit_index)` and `pcnt_clear_rpm(unit_index)` select by index
