# Plan: Wind Turbine Simulator — ESP32-P4

Port the WaterTurbine reference project to a Wind Turbine Simulator on the CrowPanel ESP32-P4 HMI. Reads voltage/ampere via INA219, Fan Motor RPM via GPIO2, Generator RPM via GPIO3, calculates power (V×A), and derives two wind speeds from Fan Motor RPM with separate before/after generator calibration factors. Displays live data on LVGL gauges/charts, logs CSV to built-in SD card with DS3231 RTC timestamps. All calibration persisted in NVS. Clean RTOS architecture, `ESP_LOG`-based logging, no delays.

---

## Phase 1: Project Scaffolding & Peripheral Drivers

1. **Rename project** — In root `CMakeLists.txt`: `project(Lesson18_LVGL_LED)` → `project(WindTurbine)`
2. **Port `bsp_ina219`** — Create `peripheral/bsp_ina219/` from WaterTurbine. INA219 @ 0x40, 32V bus, ±320mV shunt, 0.1Ω. Functions: `ina219_init()`, `ina219_read_bus_voltage()`, `ina219_read_current()`
3. **Port `bsp_ds3231`** — Create `peripheral/bsp_ds3231/`. DS3231 @ 0x68. Struct `ds3231_time_t`. Functions: `ds3231_init()`, `ds3231_get_time()`, `ds3231_set_time()` *(parallel with 2)*
4. **Port `bsp_sd`** — Create `peripheral/bsp_sd/`. SD card 1-wire SDIO (CMD=GPIO44, CLK=GPIO43, D0=GPIO39). Mount at `/sdcard` *(parallel with 2-3)*
5. **Port `bsp_pcnt`** — Create/extend `peripheral/bsp_pcnt/`. Dual PCNT channels: GPIO2 for Fan Motor RPM, GPIO3 for Generator RPM *(parallel with 2-4)*

## Phase 2: Application Logic Modules

6. **`sensor.c/h`** — INA219 wrapper with 2-point linear calibration (`sensor_cal_t`). NVS persistence for calibration. API: `sensor_init()`, `sensor_read_voltage()`, `sensor_read_ampere()`, set/save/load calibration *(depends on 2)*
7. **`pulse_controller.c/h`** — RPM from PCNT: `RPM = (count / period / ppr) × 60`. Wind speed before/after generator: `wind = fan_rpm × factor`. Fan PPR, generator PPR, and both wind factors are NVS-persisted *(depends on 5)*
8. **`gauges_controller.c/h`** — RTOS task (prio 2, 8KB stack, 1s period). Reads all sensors, updates 5 gauge arcs + value labels + chart (4 series) + RTC time, all inside `lvgl_port_lock/unlock` *(depends on 6-7)*
9. **`data_logger.c/h`** — RTOS task (prio 5, 8KB stack, core 1, 1s). CSV logging to `/sdcard/YYYY-MM-DD-log.csv`. Header: `Timestamp,Voltage(V),Current(A),Power(W),FanRPM,GeneratorRPM,WindSpeed_Before(m/s),WindSpeed_After(m/s)`. Auto-rotates at midnight. Skips invalid readings *(depends on 6-7)*
10. **`settings_controller.c/h`** — 12-page calibration UI (4 voltage + 4 ampere + wind before factor + wind after factor + fan PPR + generator PPR). Numeric keyboard, live raw readings, BACK/NEXT/SAVE, immediate NVS persist *(depends on 6-7)*

## Phase 3: Integration

11. **Update `main/main.c`** — Full boot sequence: LDOs → NVS → I2C → Touch → LCD/LVGL → Backlight → INA219 → PCNT → DS3231 → SD → UI → start gauges_task → start data_logger. Non-critical errors collected and displayed on Main Menu *(depends on all above)*
12. **Update `main/CMakeLists.txt`** — Add `bsp_ina219 bsp_pcnt bsp_ds3231 bsp_sd nvs_flash` to REQUIRES
13. **Update `main/include/main.h`** — Add includes for new modules

## Phase 4: UI Label Updates *(parallel with Phase 2-3)*

14. **Update `gauges_controller.c` runtime labels** — Retitle existing generated widgets without hand-editing SquareLine coordinates: RPM → Generator RPM, WaterFlow → Wind Before
15. **Update data card runtime labels** — Show Fan/Generator RPM and Wind Before/After values

---

## Files

### Create (22 files):
- `peripheral/bsp_ina219/{bsp_ina219.c, include/bsp_ina219.h, CMakeLists.txt}`
- `peripheral/bsp_ds3231/{bsp_ds3231.c, include/bsp_ds3231.h, CMakeLists.txt}`
- `peripheral/bsp_sd/{bsp_sd.c, include/bsp_sd.h, CMakeLists.txt}`
- `peripheral/bsp_pcnt/{bsp_pcnt.c, include/bsp_pcnt.h, CMakeLists.txt}`
- `main/{sensor.c, pulse_controller.c, gauges_controller.c, data_logger.c, settings_controller.c}`
- `main/include/{sensor.h, pulse_controller.h, gauges_controller.h, data_logger.h, settings_controller.h}`

### Modify (6 files):
- `CMakeLists.txt` — project name
- `main/CMakeLists.txt` — REQUIRES
- `main/main.c` — full init + task startup
- `main/include/main.h` — new includes
- `main/ui/ui_Gauges.c` — label rename
- `main/ui/ui_Data.c` — label rename

---

## RTOS Task Summary

| Task | Priority | Stack | Core | Period | Purpose |
|------|----------|-------|------|--------|---------|
| `gauges_task` | 2 | 8192 | Any | 1000ms | Read sensors → update LVGL |
| `data_logger` | 5 | 8192 | 1 | 1000ms | CSV logging to SD card |
| LVGL tick | managed by `esp_lvgl_port` | — | — | — | Rendering |

## Logging Tags

| Module | Tag |
|--------|-----|
| main.c | "MAIN" |
| sensor.c | "SENSOR" |
| pulse_controller.c | "PULSE" |
| gauges_controller.c | "GAUGES" |
| data_logger.c | "DATA_LOG" |
| settings_controller.c | "SETTINGS" |
| bsp_ina219 | "INA219" |
| bsp_ds3231 | "DS3231" |
| bsp_sd | "SD" |
| bsp_pcnt | "PCNT" |

## Decisions

- Wind speed **derived from Fan Motor RPM** (`wind = fan_rpm × factor`), not a separate sensor
- GPIO2 is Fan Motor RPM; GPIO3 is Generator RPM
- Data precision: V/A/Power = 3 decimal places, RPM = 1dp, wind speed = 2dp
- Generated UI coordinates are not hand-edited; runtime labels/values are managed in controllers unless SquareLine is regenerated
- 12 calibration pages: 4 voltage + 4 ampere + wind before/after factors + fan/gen PPR
- All logging via `ESP_LOG*` with per-module tags

## Verification

1. `idf.py build` compiles clean (no warnings)
2. `idf.py flash monitor` — all init logs show `ESP_OK`
3. I2C scan: INA219 (0x40), DS3231 (0x68), GT911 (0x5D) detected
4. Gauges screen: 5 gauges update at 1s with correct decimal precision
5. Data screen: chart scrolls, metric labels update
6. Settings: navigate all 10 pages, save calibration, verify survives reboot
7. SD card: `/sdcard/YYYY-MM-DD-log.csv` has correct CSV + timestamps
8. Serial monitor: `ESP_LOG` output per module tag
9. No `vTaskDelay()` abuse — periodic tasks use `vTaskDelayUntil()`
10. Stable heap over 10+ minutes (no memory leaks)
