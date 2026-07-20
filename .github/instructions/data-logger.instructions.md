---
applyTo: "main/data_logger.c,main/include/data_logger.h"
---

# Data Logger Conventions — Wind Turbine Simulator

## File Format
- Mount point: `/sdcard`
- Path: `/sdcard/YYYY-MM-DD-log.csv`
- New file created each day (date change triggers rotation)
- Header written once per file on creation

## Required CSV Header (Wind Turbine)
```
Timestamp,Voltage(V),Current(A),Power(W),FanRPM,GeneratorRPM,WindSpeed_Before(m/s),WindSpeed_After(m/s)
```

## Row Format
```
2026-07-19 14:30:05,23.456,2.123,49.861,850.0,430.0,5.20,4.85
```

## Rules
- Timestamp from DS3231 via `ds3231_get_time()` — format `YYYY-MM-DD HH:MM:SS`
- Skip row if `voltage < 0` or `current < 0`
- Write from **core 1 only** (task is pinned via `xTaskCreatePinnedToCore`)
- Use `fprintf()` into a `FILE*` — do not use `esp_vfs_fat` directly
- Call `fflush()` after each row to reduce data loss on power-off
- Task period: 1000 ms; priority: 5

## Sensor Reads for Logging
```c
float voltage     = sensor_read_voltage();
float ampere      = sensor_read_ampere();
float power       = voltage * ampere;
float fan_rpm     = pulse_controller_read_fan_rpm();
float gen_rpm     = pulse_controller_read_gen_rpm();
float wind_before = pulse_controller_read_wind_before();
float wind_after  = pulse_controller_read_wind_after();
```

## SD Card State
Check `sd_is_mounted()` before writing — log to serial only if SD unavailable.
