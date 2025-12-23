#!/usr/bin/env python3
"""
Screenshot capture and decode for ESP32 display.

Usage:
    # Capture live from serial port:
    python decode_screenshot.py --port /dev/cu.usbmodem2101 --output screenshot.png

    # Decode from saved log file:
    python decode_screenshot.py --file serial_log.txt --output screenshot.png

    # Monitor serial and auto-save screenshots:
    python decode_screenshot.py --port /dev/cu.usbmodem2101 --monitor

Requirements:
    pip install pyserial Pillow
"""

import sys
import re
import argparse
import time
from pathlib import Path
from datetime import datetime

try:
    from PIL import Image
except ImportError:
    print("Pillow not found. Install with: pip install Pillow")
    sys.exit(1)

try:
    import serial
    import serial.tools.list_ports
    HAS_SERIAL = True
except ImportError:
    HAS_SERIAL = False


def rgb565_to_rgb888(rgb565: int) -> tuple:
    """Convert RGB565 to RGB888 (with R/B swap for LVGL BGR565 format)."""
    # LVGL uses BGR565 internally, so blue is in high bits
    b = ((rgb565 >> 11) & 0x1F) << 3
    g = ((rgb565 >> 5) & 0x3F) << 2
    r = (rgb565 & 0x1F) << 3
    return (r, g, b)


def decode_screenshot_data(content: str, output_file: str) -> bool:
    """Decode screenshot from captured data."""
    start_marker = "===SCREENSHOT_HEX_START==="
    end_marker = "===SCREENSHOT_HEX_END==="

    start_idx = content.find(start_marker)
    if start_idx == -1:
        return False

    end_idx = content.find(end_marker, start_idx)
    if end_idx == -1:
        return False

    data_section = content[start_idx + len(start_marker):end_idx]

    # Parse width and height
    width_match = re.search(r'WIDTH:(\d+)', data_section)
    height_match = re.search(r'HEIGHT:(\d+)', data_section)

    if not width_match or not height_match:
        print("Error: Could not find WIDTH/HEIGHT in data")
        return False

    width = int(width_match.group(1))
    height = int(height_match.group(1))
    print(f"Image dimensions: {width}x{height}")

    # Find DATA: marker and extract hex lines
    data_start = data_section.find("DATA:")
    if data_start == -1:
        print("Error: Could not find DATA: marker")
        return False

    hex_data = data_section[data_start + 5:]

    # Parse hex lines
    pixels = []
    for line in hex_data.strip().split('\n'):
        line = line.strip()
        if not line or not all(c in '0123456789ABCDEFabcdef' for c in line):
            continue

        for i in range(0, len(line), 4):
            if i + 4 <= len(line):
                try:
                    rgb565 = int(line[i:i+4], 16)
                    pixels.append(rgb565_to_rgb888(rgb565))
                except ValueError:
                    pass

    expected_pixels = width * height
    print(f"Parsed {len(pixels)} pixels (expected {expected_pixels})")

    if len(pixels) < expected_pixels:
        pixels.extend([(0, 0, 0)] * (expected_pixels - len(pixels)))
    elif len(pixels) > expected_pixels:
        pixels = pixels[:expected_pixels]

    img = Image.new('RGB', (width, height))
    img.putdata(pixels)
    img.save(output_file)
    print(f"Saved: {output_file}")
    return True


def list_ports():
    """List available serial ports."""
    if not HAS_SERIAL:
        print("pyserial not installed. Install with: pip install pyserial")
        return

    ports = serial.tools.list_ports.comports()
    print("Available serial ports:")
    for port in ports:
        print(f"  {port.device} - {port.description}")


def capture_from_serial(port: str, output: str, timeout: int = 30):
    """Capture screenshot directly from serial port."""
    if not HAS_SERIAL:
        print("pyserial not installed. Install with: pip install pyserial")
        sys.exit(1)

    print(f"Connecting to {port}...")
    try:
        ser = serial.Serial(port, 115200, timeout=1)
    except serial.SerialException as e:
        print(f"Error opening port: {e}")
        sys.exit(1)

    print(f"Connected. Waiting for screenshot data (timeout: {timeout}s)...")
    print("Trigger screenshot_capture_hex() on the device.")
    print()

    buffer = ""
    start_time = time.time()
    capturing = False

    try:
        while time.time() - start_time < timeout:
            if ser.in_waiting:
                data = ser.read(ser.in_waiting).decode('utf-8', errors='replace')
                buffer += data

                # Print non-screenshot data
                if not capturing:
                    # Check if screenshot is starting
                    if "===SCREENSHOT_HEX_START===" in buffer:
                        print("\n[Capturing screenshot data...]")
                        capturing = True
                    else:
                        # Print regular log output
                        while '\n' in buffer:
                            line, buffer = buffer.split('\n', 1)
                            print(line)

                # Check if screenshot is complete
                if "===SCREENSHOT_HEX_END===" in buffer:
                    print("[Screenshot data received]")
                    if decode_screenshot_data(buffer, output):
                        print(f"\nScreenshot saved to: {output}")
                    else:
                        print("\nFailed to decode screenshot")
                    break
            else:
                time.sleep(0.01)
        else:
            print(f"\nTimeout waiting for screenshot data")

    except KeyboardInterrupt:
        print("\nInterrupted")
    finally:
        ser.close()


def monitor_serial(port: str):
    """Monitor serial and auto-save any screenshots."""
    if not HAS_SERIAL:
        print("pyserial not installed. Install with: pip install pyserial")
        sys.exit(1)

    print(f"Monitoring {port} for screenshots...")
    print("Press Enter to capture screenshot, Ctrl+C to exit")
    print()

    try:
        ser = serial.Serial(port, 115200, timeout=0.1)
    except serial.SerialException as e:
        print(f"Error opening port: {e}")
        sys.exit(1)

    buffer = ""
    screenshot_count = 0

    # Set up non-blocking stdin
    import select
    import tty
    import termios
    old_settings = termios.tcgetattr(sys.stdin)

    try:
        tty.setcbreak(sys.stdin.fileno())

        while True:
            # Check for user input (Enter key to trigger screenshot)
            if select.select([sys.stdin], [], [], 0)[0]:
                ch = sys.stdin.read(1)
                if ch == '\n' or ch == '\r':
                    print("[Sending screenshot command...]")
                    ser.write(b"ss\r\n")

            if ser.in_waiting:
                data = ser.read(ser.in_waiting).decode('utf-8', errors='replace')
                buffer += data

                # Check for complete screenshots
                while "===SCREENSHOT_HEX_END===" in buffer:
                    timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
                    output = f"screenshot_{timestamp}.png"

                    if decode_screenshot_data(buffer, output):
                        screenshot_count += 1
                        print(f"[Screenshot #{screenshot_count} saved: {output}]")

                    # Remove processed screenshot from buffer
                    end_idx = buffer.find("===SCREENSHOT_HEX_END===")
                    buffer = buffer[end_idx + len("===SCREENSHOT_HEX_END==="):]

                # Print non-screenshot lines
                while '\n' in buffer and "===SCREENSHOT_HEX_START===" not in buffer:
                    line, buffer = buffer.split('\n', 1)
                    print(line)

                # Prevent buffer from growing too large
                if len(buffer) > 1000000 and "===SCREENSHOT_HEX_START===" not in buffer:
                    buffer = buffer[-10000:]
            else:
                time.sleep(0.01)

    except KeyboardInterrupt:
        print(f"\nExiting. Captured {screenshot_count} screenshots.")
    finally:
        termios.tcsetattr(sys.stdin, termios.TCSADRAIN, old_settings)
        ser.close()


def main():
    parser = argparse.ArgumentParser(
        description="Capture and decode ESP32 display screenshots",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # List available serial ports
  python decode_screenshot.py --list

  # Capture one screenshot from serial
  python decode_screenshot.py --port /dev/cu.usbmodem2101 --output screenshot.png

  # Monitor and auto-save screenshots
  python decode_screenshot.py --port /dev/cu.usbmodem2101 --monitor

  # Decode from saved log file
  python decode_screenshot.py --file log.txt --output screenshot.png
"""
    )

    parser.add_argument('--list', action='store_true', help='List available serial ports')
    parser.add_argument('--port', '-p', help='Serial port (e.g., /dev/cu.usbmodem2101)')
    parser.add_argument('--file', '-f', help='Input log file to decode')
    parser.add_argument('--output', '-o', default='screenshot.png', help='Output image file')
    parser.add_argument('--monitor', '-m', action='store_true', help='Monitor mode - auto-save screenshots')
    parser.add_argument('--timeout', '-t', type=int, default=30, help='Timeout in seconds (default: 30)')

    args = parser.parse_args()

    if args.list:
        list_ports()
        return

    if args.file:
        # Decode from file
        if not Path(args.file).exists():
            print(f"Error: File not found: {args.file}")
            sys.exit(1)
        with open(args.file, 'r', errors='replace') as f:
            content = f.read()
        if not decode_screenshot_data(content, args.output):
            print("Failed to decode screenshot from file")
            sys.exit(1)

    elif args.port:
        if args.monitor:
            monitor_serial(args.port)
        else:
            capture_from_serial(args.port, args.output, args.timeout)

    else:
        parser.print_help()
        print("\nError: Must specify --port or --file")
        sys.exit(1)


if __name__ == "__main__":
    main()
