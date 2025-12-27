# BLE Pokemon Collector

Handheld device that passively scans for Bluetooth devices, fingerprints them, and collects them like Pokemon.

## Structure

```text
main/                   # Application entry point
  main.c                # Init and serial command handling
  hardware_config.h     # Pin assignments for Waveshare ESP32-S3-Touch-LCD-2.8
  lv_conf.h             # LVGL configuration
components/
  ble_scanner/          # BLE passive scanning and advertisement parsing
  fingerprint/          # Device fingerprinting (hash from BLE features)
  creature_storage/     # NVS persistence for collected creatures
  catch_queue/          # Queue for new device discoveries
  display/              # LVGL UI (screens, touch, rendering)
  signal_farmer/        # Idle game that runs on device
  audio/                # PCM5101 DAC audio feedback
  sdcard/               # SD card support
  ble_log/              # CSV logging to SD card
docs/                   # Detailed design docs
```

## Commands

- `make build` - Build project (Docker + ESP-IDF)
- `./flash.sh` - Flash to device (runs outside Docker)
- `make monitor` - Serial monitor
- `make menuconfig` - ESP-IDF config menu
- `make shell` - Interactive shell for toolchain (addr2line, idf.py, etc.)
- `make clean` - Full clean

**ALWAYS use `uv` instead of `python`** for running Python scripts.

## Serial Commands

Type these in monitor (no prefix):

- `ss` / `screenshot` - Capture display to SD card
- `clear` / `reset` - Clear all collected creatures
- `stats` - Show BLE scan statistics
- `log` / `dump` - Dump BLE log from SD card

## Architecture

- **Passive scanning only** - No connections, device doesn't know it's being scanned
- **Fingerprinting** - SHA-256 hash of stable BLE features (manufacturer data, UUIDs, name)
- **Rarity 1-5 stars** - Based on fingerprint uniqueness
- **LVGL UI** - Screens: splash → list → detail, catch overlay for new discoveries

## Gotchas

- Display is ST7789 240x320 via SPI, touch is CST328 via I2C
- LVGL config is in `main/lv_conf.h`, not component level
- BLE and WiFi share radio - coexistence settings matter for scan reliability

## Documentation

- @docs/DESIGN.md - Full design document with UI mockups
- @docs/SIGNAL_FARMER_DESIGN.md - Idle game design
- @components/display/README.md - Display component docs