# Wind Turbine Simulator

Real-time wind turbine monitoring system built on the **Elecrow CrowPanel 7.0" HMI** (ESP32-P4) with a dark-themed LVGL touch UI, live sensor gauges, data charting, SD card logging, and 2-point sensor calibration.

## Features

- **Live Gauges** — Voltage, current, power, Fan RPM, Generator RPM, and wind speed displayed as animated arc gauges
- **Dual RPM Channels** — Fan Motor RPM (GPIO 2) and Generator RPM (GPIO 3) measured independently via PCNT
- **Wind Speed Calculation** — Upstream and downstream wind speed derived from Fan Motor RPM with separate calibration factors
- **Data Charts** — Real-time line chart with 4 series (voltage, current, Fan RPM, Generator RPM)
- **SD Card Logging** — Daily CSV log files (`YYYY-MM-DD-log.csv`) with automatic date rotation and DS3231 timestamps
- **RTC Timekeeping** — DS3231 battery-backed RTC with automatic compile-time fallback
- **Sensor Calibration** — 2-point linear calibration for voltage and current; separate wind speed calibration factors for before/after generator; stored in NVS flash
- **Settings UI** — Live raw readings, calibration editor, and RPM pulse-per-revolution config for both channels

## Hardware

| Component | Details |
|-----------|---------|
| **MCU** | ESP32-P4 (dual-core RISC-V) |
| **Display** | 7.0" 1024×600 MIPI-DSI (EK79007), GT911 capacitive touch |
| **Power Sensor** | INA219 (I2C 0x40) — 32V / 3.2A, 0.1Ω shunt |
| **RTC** | DS3231 (I2C 0x68) |
| **Fan Motor RPM** | Hall-effect on **GPIO 2** (PCNT unit 0, rising-edge) |
| **Generator RPM** | Hall-effect on **GPIO 3** (PCNT unit 1, rising-edge) |
| **SD Card** | 1-wire SDIO (CMD=44, CLK=43, D0=39) |
| **I2C Bus** | SDA=45, SCL=46, 400 kHz |
| **Backlight** | GPIO 31 (LEDC PWM, 30 kHz) |

## Project Structure

```
├── main/
│   ├── main.c                  # App entry, system init
│   ├── sensor.c                # INA219 reads + NVS calibration
│   ├── gauges_controller.c     # Gauge/chart update task
│   ├── data_logger.c           # SD card CSV logging task
│   ├── pulse_controller.c      # PCNT RPM measurement
│   ├── settings_controller.c   # Calibration settings UI logic
│   ├── include/                # Header files
│   └── ui/                     # LVGL UI screens (SquareLine Studio)
├── peripheral/
│   ├── bsp_display/            # MIPI-DSI + LVGL port
│   ├── bsp_i2c/                # I2C bus driver
│   ├── bsp_ina219/             # INA219 power monitor driver
│   ├── bsp_ds3231/             # DS3231 RTC driver
│   ├── bsp_sd/                 # SD card (SDMMC) driver
│   ├── bsp_pcnt/               # Pulse counter driver
│   ├── bsp_illuminate/         # Backlight control
│   └── bsp_extra/              # GPIO extras (LED)
├── partitions.csv              # Partition table (factory + 2×OTA)
├── sdkconfig                   # ESP-IDF project config
└── CMakeLists.txt              # Top-level build file
```

## Prerequisites

- [ESP-IDF v5.4.x](https://docs.espressif.com/projects/esp-idf/en/v5.4.3/esp32p4/get-started/index.html)
- Target: `esp32p4`

## Build & Flash

```bash
idf.py set-target esp32p4
idf.py build
idf.py -p COMx flash monitor
```

Or use the **ESP-IDF VS Code extension** (recommended):
1. Set target to ESP32-P4
2. Build → Flash → Monitor

## Dependencies

Managed automatically by the IDF Component Manager (`idf_component.yml`):

| Component | Version |
|-----------|---------|
| `espressif/esp_lcd_ek79007` | ^1.0.2 |
| `espressif/esp_lvgl_port` | ^2.6.0 |
| `espressif/esp_lcd_touch_gt911` | ^1.1.3 |
| `lvgl/lvgl` | 9.2.2 |

## SD Card Log Format

Logs are written to `/sdcard/YYYY-MM-DD-log.csv` with the following columns:

```
Timestamp,Voltage(V),Current(A),Power(W),FanRPM,GeneratorRPM,WindSpeed_Before(m/s),WindSpeed_After(m/s)
2026-07-19 14:30:05,23.456,2.123,49.861,850.0,430.0,5.20,4.85
```

A new file is created each day automatically. Timestamps are provided by the DS3231 RTC.

## License

This project is provided as-is for educational and prototyping purposes.
