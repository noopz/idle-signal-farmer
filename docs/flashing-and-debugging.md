# Flashing and Debugging on macOS (Apple Silicon)

This guide covers flashing the ESP32-S3 from an Apple Silicon Mac using Docker for builds and minimal native tools for flashing.

## The Problem

Docker Desktop for macOS does not support USB passthrough. The `make flash` command won't work because the container can't access the USB device. We need native tools for flashing and monitoring.

## Hardware

- **Board**: Waveshare ESP32-S3-Touch-LCD-2.8
- **USB**: Native USB-JTAG/CDC (no external USB-serial chip)
- **Connection**: USB-C cable to Mac

## Prerequisites

### 1. Install uv (if not already installed)

```bash
brew install uv
```

That's it. We'll use `uvx` to run Python tools without global installation.

### 2. Serial monitor

`screen` is pre-installed on macOS. Alternatively:

```bash
# For a better experience
brew install minicom
```

## Connecting the Device

### 1. Plug in the USB cable

Connect the ESP32-S3 to your Mac via USB-C.

### 2. Identify the serial port

```bash
# List serial ports
ls /dev/cu.usb*

# Or more detailed
ls -la /dev/cu.*
```

Typical port names:
- `/dev/cu.usbmodem*` - Native USB CDC (most likely for ESP32-S3)
- `/dev/cu.usbserial-*` - External USB-serial chip
- `/dev/cu.SLAB_USBtoUART` - CP2102 chip

If no port appears:
1. Try a different USB cable (some are charge-only)
2. Try a different USB port
3. Check System Information → USB to see if device is recognized

### 3. Enter download mode (if needed)

Most ESP32-S3 boards auto-reset into download mode. If flashing fails:

1. Hold the **BOOT** button
2. Press and release **RESET**
3. Release **BOOT**
4. Try flashing again

## Building

Build using Docker (produces binaries in `build/` directory):

```bash
# Standard GCC build
make build

# Or explicitly to build-gcc/
make build-gcc
```

## Flashing

### Basic flash command

```bash
# Replace /dev/cu.usbmodem* with your actual port
uvx esptool --chip esp32s3 --port /dev/cu.usbmodem14101 \
    --baud 460800 \
    write_flash \
    --flash_mode dio \
    --flash_freq 80m \
    --flash_size 16MB \
    0x0 build/bootloader/bootloader.bin \
    0x10000 build/ble_pokemon.bin \
    0x8000 build/partition_table/partition-table.bin
```

### Using the project flash script

The project includes a `flash.sh` script:

```bash
# Auto-detect port
./flash.sh

# Or specify port
./flash.sh /dev/cu.usbmodem14101
```

### Expected output

```
esptool.py v4.x
Serial port /dev/cu.usbmodem14101
Connecting....
Chip is ESP32-S3
...
Writing at 0x00010000... (100 %)
Hash of data verified.

Leaving...
Hard resetting via RTS pin...
```

## Monitoring Serial Output

### Using screen

```bash
# Connect (115200 baud is ESP-IDF default)
screen /dev/cu.usbmodem14101 115200

# To exit: Ctrl-A, then K, then Y
```

### Using minicom

```bash
minicom -D /dev/cu.usbmodem14101 -b 115200
# To exit: Ctrl-A, then X
```

### Using Python

```bash
python3 -m serial.tools.miniterm /dev/cu.usbmodem14101 115200
# To exit: Ctrl-]
```

## Debugging

### Reading crash logs

When ESP32 crashes, it prints a backtrace like:

```
Guru Meditation Error: Core  0 panic'ed (LoadProhibited)
Backtrace: 0x42008abc:0x3fc96540 0x4200a123:0x3fc96560 ...
```

Decode with addr2line (in Docker):

```bash
docker compose run --rm idf xtensa-esp32s3-elf-addr2line \
    -e /project/build/ble_pokemon.elf \
    -f 0x42008abc 0x4200a123
```

### Erase flash (factory reset)

If the device is in a bad state:

```bash
uvx esptool --chip esp32s3 --port /dev/cu.usbmodem14101 erase_flash
```

Then reflash.

### Check flash contents

```bash
# Read flash ID and size
uvx esptool --chip esp32s3 --port /dev/cu.usbmodem14101 flash_id
```

## Troubleshooting

### "Port doesn't exist"

1. Unplug and replug the device
2. Check `ls /dev/cu.usb*`
3. Try entering download mode manually (BOOT + RESET)

### "Permission denied"

```bash
# Check current user is in dialout group (usually not needed on macOS)
# On macOS, USB serial ports are typically accessible without special permissions
```

### "Failed to connect"

1. Try lower baud rate: `--baud 115200`
2. Enter download mode manually
3. Try a different USB cable
4. Try a different USB port (avoid hubs)

### "Flash verification failed"

1. Try `--baud 115200` (slower but more reliable)
2. Check USB cable quality
3. Erase flash first, then reflash

### Device boots but nothing on serial

1. Verify baud rate is 115200
2. Check you're using the correct port
3. Press RESET button to see boot messages

## Quick Reference

```bash
# Build
make build

# Find port
ls /dev/cu.usb*

# Flash (using script)
./flash.sh

# Flash (manual)
uvx esptool --chip esp32s3 --port /dev/cu.usbmodem14101 \
    --baud 460800 write_flash \
    0x0 build/bootloader/bootloader.bin \
    0x10000 build/ble_pokemon.bin \
    0x8000 build/partition_table/partition-table.bin

# Monitor
screen /dev/cu.usbmodem14101 115200

# Decode crash
docker compose run --rm idf xtensa-esp32s3-elf-addr2line \
    -e /project/build/ble_pokemon.elf -f <addresses>

# Full erase
uvx esptool --chip esp32s3 --port /dev/cu.usbmodem14101 erase_flash
```
