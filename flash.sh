#!/bin/bash
# Flash ESP32-S3 using uvx esptool
# Usage: ./flash.sh [port]

set -e

# Auto-detect port if not specified
if [ -n "$1" ]; then
    PORT="$1"
else
    # Look for common ESP32-S3 port patterns
    PORT=$(ls /dev/cu.usbmodem* 2>/dev/null | head -1 || \
           ls /dev/cu.usbserial* 2>/dev/null | head -1 || \
           ls /dev/cu.SLAB_USBtoUART 2>/dev/null | head -1 || \
           echo "")

    if [ -z "$PORT" ]; then
        echo "Error: No USB serial port found"
        echo "Available ports:"
        ls /dev/cu.* 2>/dev/null || echo "  (none)"
        echo ""
        echo "Make sure the device is connected and try:"
        echo "  ./flash.sh /dev/cu.your-port-here"
        exit 1
    fi
    echo "Auto-detected port: $PORT"
fi

# Check build exists
if [ ! -f "build/ble_pokemon.bin" ]; then
    echo "Error: build/ble_pokemon.bin not found"
    echo "Run 'make build' first"
    exit 1
fi

echo "Flashing to $PORT..."
echo ""

uvx --quiet esptool --chip esp32s3 --port "$PORT" \
    --baud 460800 \
    write-flash \
    --flash-mode dio \
    --flash-freq 80m \
    --flash-size 16MB \
    0x0 build/bootloader/bootloader.bin \
    0x10000 build/ble_pokemon.bin \
    0x8000 build/partition_table/partition-table.bin

echo ""
echo "Flash complete!"
echo ""
echo "To monitor serial output:"
echo "  screen $PORT 115200"
echo ""
echo "To exit screen: Ctrl-A, then K, then Y"
