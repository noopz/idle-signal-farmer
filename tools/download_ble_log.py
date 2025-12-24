#!/usr/bin/env python3
"""
BLE Log Download Tool

Downloads BLE scan logs from the ESP32 device via serial.

Usage:
    # Download log to file:
    python download_ble_log.py --port /dev/cu.usbmodem2101 --output ble_log.csv

    # Show log stats only:
    python download_ble_log.py --port /dev/cu.usbmodem2101 --stats

    # Clear the log on device:
    python download_ble_log.py --port /dev/cu.usbmodem2101 --clear

    # Monitor mode - show live log entries:
    python download_ble_log.py --port /dev/cu.usbmodem2101 --monitor

Requirements:
    pip install pyserial
"""

import sys
import argparse
import time
from pathlib import Path
from datetime import datetime

try:
    import serial
    import serial.tools.list_ports
except ImportError:
    print("pyserial not found. Install with: pip install pyserial")
    sys.exit(1)


def list_ports():
    """List available serial ports."""
    ports = serial.tools.list_ports.comports()
    print("Available serial ports:")
    for port in ports:
        print(f"  {port.device} - {port.description}")


def send_command(ser, cmd: str, wait_for: str = None, timeout: int = 5) -> str:
    """Send a command and optionally wait for a response pattern."""
    # Clear any pending input
    ser.reset_input_buffer()

    # Send command
    ser.write(f"{cmd}\r\n".encode())

    if wait_for is None:
        time.sleep(0.5)
        return ser.read(ser.in_waiting).decode('utf-8', errors='replace')

    # Wait for response pattern
    buffer = ""
    start_time = time.time()

    while time.time() - start_time < timeout:
        if ser.in_waiting:
            data = ser.read(ser.in_waiting).decode('utf-8', errors='replace')
            buffer += data
            if wait_for in buffer:
                return buffer
        time.sleep(0.01)

    return buffer


def download_log(port: str, output: str, timeout: int = 60):
    """Download BLE log from device."""
    print(f"Connecting to {port}...")

    try:
        ser = serial.Serial(port, 115200, timeout=1)
    except serial.SerialException as e:
        print(f"Error opening port: {e}")
        sys.exit(1)

    # Give device time to settle
    time.sleep(0.5)
    ser.reset_input_buffer()

    print("Requesting log dump...")
    ser.write(b"log\r\n")

    # Capture until we see the end marker
    buffer = ""
    start_time = time.time()
    capturing = False
    start_marker = "========== BLE SCAN LOG START =========="
    end_marker = "========== BLE SCAN LOG END"

    try:
        while time.time() - start_time < timeout:
            if ser.in_waiting:
                data = ser.read(ser.in_waiting).decode('utf-8', errors='replace')
                buffer += data

                if not capturing and start_marker in buffer:
                    print("Receiving log data...")
                    capturing = True

                if end_marker in buffer:
                    print("Log received.")
                    break
            else:
                time.sleep(0.01)
        else:
            if not capturing:
                print("Timeout: No log data received. Is logging enabled?")
            else:
                print("Timeout: Log data incomplete.")
            ser.close()
            return False

    except KeyboardInterrupt:
        print("\nInterrupted")
        ser.close()
        return False

    ser.close()

    # Extract log content
    start_idx = buffer.find(start_marker)
    end_idx = buffer.find(end_marker)

    if start_idx == -1 or end_idx == -1:
        print("Error: Could not find log markers in output")
        return False

    # Extract just the log lines (skip the markers and header comments)
    log_content = buffer[start_idx + len(start_marker):end_idx].strip()

    # Count entries (non-comment, non-empty lines)
    lines = log_content.split('\n')
    data_lines = [l for l in lines if l.strip() and not l.strip().startswith('#')]

    # Write to file
    with open(output, 'w') as f:
        # Write CSV header (new format with appearance and service UUIDs)
        f.write("timestamp_ms,addr,addr_type,event_type,rssi,mfr_id,name,hash,appearance,svc_uuids,mfr_hex\n")
        for line in data_lines:
            f.write(line + '\n')

    print(f"Saved {len(data_lines)} entries to: {output}")
    return True


def show_stats(port: str):
    """Show BLE log statistics."""
    print(f"Connecting to {port}...")

    try:
        ser = serial.Serial(port, 115200, timeout=1)
    except serial.SerialException as e:
        print(f"Error opening port: {e}")
        sys.exit(1)

    time.sleep(0.5)
    response = send_command(ser, "logstats", "Enabled:", timeout=5)
    ser.close()

    # Print the stats section
    if "=== BLE Log Stats ===" in response:
        start = response.find("=== BLE Log Stats ===")
        # Find end (double newline or next prompt)
        end = response.find("\n\n", start)
        if end == -1:
            end = len(response)
        print(response[start:end])
    else:
        print("Could not retrieve log stats")
        print("Response:", response[:500])


def clear_log(port: str):
    """Clear the BLE log on device."""
    print(f"Connecting to {port}...")

    try:
        ser = serial.Serial(port, 115200, timeout=1)
    except serial.SerialException as e:
        print(f"Error opening port: {e}")
        sys.exit(1)

    time.sleep(0.5)
    response = send_command(ser, "logclear", "Done!", timeout=5)
    ser.close()

    if "Done!" in response:
        print("Log cleared successfully")
    else:
        print("Clear command sent (check device)")


def monitor_log(port: str):
    """Monitor serial output for BLE log entries in real-time."""
    print(f"Connecting to {port}...")
    print("Monitoring for fingerprint log entries. Press Ctrl+C to exit.\n")

    try:
        ser = serial.Serial(port, 115200, timeout=0.1)
    except serial.SerialException as e:
        print(f"Error opening port: {e}")
        sys.exit(1)

    entry_count = 0

    try:
        buffer = ""
        while True:
            if ser.in_waiting:
                data = ser.read(ser.in_waiting).decode('utf-8', errors='replace')
                buffer += data

                # Process complete lines
                while '\n' in buffer:
                    line, buffer = buffer.split('\n', 1)
                    line = line.strip()

                    # Filter for interesting log lines
                    if "New creature!" in line or "fingerprint" in line.lower():
                        entry_count += 1
                        print(f"[{entry_count}] {line}")
                    elif "MfrHex:" in line:
                        print(f"      {line}")
            else:
                time.sleep(0.01)

    except KeyboardInterrupt:
        print(f"\nStopped. Saw {entry_count} entries.")
    finally:
        ser.close()


# Known BLE Service UUIDs (16-bit)
SERVICE_UUIDS = {
    0x1800: "Generic Access",
    0x1801: "Generic Attribute",
    0x1802: "Immediate Alert",
    0x1803: "Link Loss",
    0x1804: "Tx Power",
    0x1805: "Current Time",
    0x1806: "Reference Time",
    0x1807: "Next DST Change",
    0x1808: "Glucose",
    0x1809: "Health Thermometer",
    0x180A: "Device Information",
    0x180D: "Heart Rate",
    0x180E: "Phone Alert Status",
    0x180F: "Battery Service",
    0x1810: "Blood Pressure",
    0x1811: "Alert Notification",
    0x1812: "Human Interface Device",
    0x1813: "Scan Parameters",
    0x1814: "Running Speed",
    0x1815: "Automation IO",
    0x1816: "Cycling Speed",
    0x1818: "Cycling Power",
    0x1819: "Location and Navigation",
    0x181A: "Environmental Sensing",
    0x181B: "Body Composition",
    0x181C: "User Data",
    0x181D: "Weight Scale",
    0x181E: "Bond Management",
    0x181F: "CGM",
    0x1820: "Internet Protocol",
    0x1821: "Indoor Positioning",
    0x1822: "Pulse Oximeter",
    0x1823: "HTTP Proxy",
    0x1824: "Transport Discovery",
    0x1825: "Object Transfer",
    0x1826: "Fitness Machine",
    0x1827: "Mesh Provisioning",
    0x1828: "Mesh Proxy",
    0xFE9F: "Google Fast Pair",
    0xFD6F: "COVID Exposure Notification",
    0xFE2C: "Tile",
}

# Known GAP Appearance values
APPEARANCES = {
    0x0000: "Unknown",
    0x0040: "Phone",
    0x0080: "Computer",
    0x00C0: "Watch",
    0x00C1: "Sports Watch",
    0x0100: "Clock",
    0x0140: "Display",
    0x0180: "Remote Control",
    0x01C0: "Eye-glasses",
    0x0200: "Tag",
    0x0240: "Keyring",
    0x0280: "Media Player",
    0x02C0: "Barcode Scanner",
    0x0300: "Thermometer",
    0x0301: "Ear Thermometer",
    0x0340: "Heart Rate Sensor",
    0x0341: "Heart Rate Belt",
    0x0380: "Blood Pressure",
    0x0381: "Blood Pressure Arm",
    0x0382: "Blood Pressure Wrist",
    0x03C0: "HID",
    0x03C1: "Keyboard",
    0x03C2: "Mouse",
    0x03C3: "Joystick",
    0x03C4: "Gamepad",
    0x03C5: "Digitizer Tablet",
    0x03C6: "Card Reader",
    0x03C7: "Digital Pen",
    0x03C8: "Barcode Scanner",
    0x0440: "Glucose Meter",
    0x0480: "Running Walking Sensor",
    0x04C0: "Cycling",
    0x0540: "Pulse Oximeter",
    0x0580: "Weight Scale",
    0x05C0: "Outdoor Sports",
}


def analyze_log(input_file: str):
    """Analyze a downloaded log file."""
    if not Path(input_file).exists():
        print(f"Error: File not found: {input_file}")
        return

    with open(input_file, 'r') as f:
        lines = f.readlines()

    # Skip header
    data_lines = [l.strip() for l in lines[1:] if l.strip()]

    if not data_lines:
        print("No data entries found")
        return

    # Parse entries
    mfr_ids = {}
    devices = {}
    rssi_values = []
    appearances = {}
    service_uuids = {}

    for line in data_lines:
        parts = line.split(',')
        if len(parts) >= 6:
            addr = parts[1]
            rssi = int(parts[4]) if parts[4].lstrip('-').isdigit() else 0
            mfr_id = parts[5]
            name = parts[6] if len(parts) > 6 else ""
            hash_val = parts[7] if len(parts) > 7 else ""
            appearance = parts[8] if len(parts) > 8 else ""
            svc_uuids = parts[9] if len(parts) > 9 else ""

            mfr_ids[mfr_id] = mfr_ids.get(mfr_id, 0) + 1

            if hash_val:
                if hash_val not in devices:
                    devices[hash_val] = {'count': 0, 'name': name, 'mfr': mfr_id,
                                         'appearance': appearance, 'svc_uuids': svc_uuids}
                devices[hash_val]['count'] += 1

            rssi_values.append(rssi)

            # Track appearances
            if appearance and appearance != "":
                appearances[appearance] = appearances.get(appearance, 0) + 1

            # Track service UUIDs
            if svc_uuids:
                for uuid in svc_uuids.split():
                    if uuid:
                        service_uuids[uuid] = service_uuids.get(uuid, 0) + 1

    print(f"\n=== Log Analysis ===")
    print(f"Total entries: {len(data_lines)}")
    print(f"Unique devices (by hash): {len(devices)}")
    print(f"RSSI range: {min(rssi_values)} to {max(rssi_values)} dBm")

    print(f"\n=== Manufacturer IDs ===")
    for mfr, count in sorted(mfr_ids.items(), key=lambda x: -x[1])[:10]:
        label = "Apple" if mfr == "0x004C" else "Samsung" if mfr == "0x0075" else ""
        print(f"  {mfr}: {count} entries {label}")

    if appearances:
        print(f"\n=== GAP Appearances (Device Types) ===")
        for app, count in sorted(appearances.items(), key=lambda x: -x[1])[:10]:
            try:
                app_int = int(app, 16)
                label = APPEARANCES.get(app_int, "Unknown")
            except:
                label = ""
            print(f"  {app}: {count} entries - {label}")

    if service_uuids:
        print(f"\n=== Service UUIDs ===")
        for uuid, count in sorted(service_uuids.items(), key=lambda x: -x[1])[:15]:
            try:
                uuid_int = int(uuid, 16)
                label = SERVICE_UUIDS.get(uuid_int, "Unknown")
            except:
                label = ""
            print(f"  0x{uuid}: {count} entries - {label}")

    print(f"\n=== Top Devices ===")
    for hash_val, info in sorted(devices.items(), key=lambda x: -x[1]['count'])[:10]:
        name = info['name'] or "(unnamed)"
        extra = ""
        if info.get('svc_uuids'):
            # Decode first service UUID
            first_uuid = info['svc_uuids'].split()[0] if info['svc_uuids'] else ""
            if first_uuid:
                try:
                    uuid_int = int(first_uuid, 16)
                    svc_name = SERVICE_UUIDS.get(uuid_int, "")
                    if svc_name:
                        extra = f" [{svc_name}]"
                except:
                    pass
        print(f"  {hash_val[:16]}: {info['count']} sightings - {name}{extra}")


def main():
    parser = argparse.ArgumentParser(
        description="Download and analyze BLE scan logs from ESP32",
        formatter_class=argparse.RawDescriptionHelpFormatter,
        epilog="""
Examples:
  # List available serial ports
  python download_ble_log.py --list

  # Download log to CSV file
  python download_ble_log.py --port /dev/cu.usbmodem2101 --output ble_log.csv

  # Show log statistics
  python download_ble_log.py --port /dev/cu.usbmodem2101 --stats

  # Clear log on device
  python download_ble_log.py --port /dev/cu.usbmodem2101 --clear

  # Monitor live entries
  python download_ble_log.py --port /dev/cu.usbmodem2101 --monitor

  # Analyze downloaded log
  python download_ble_log.py --analyze ble_log.csv
"""
    )

    parser.add_argument('--list', action='store_true', help='List available serial ports')
    parser.add_argument('--port', '-p', help='Serial port (e.g., /dev/cu.usbmodem2101)')
    parser.add_argument('--output', '-o', help='Output CSV file for log download')
    parser.add_argument('--stats', '-s', action='store_true', help='Show log statistics')
    parser.add_argument('--clear', '-c', action='store_true', help='Clear log on device')
    parser.add_argument('--monitor', '-m', action='store_true', help='Monitor live log entries')
    parser.add_argument('--analyze', '-a', help='Analyze a downloaded log file')
    parser.add_argument('--timeout', '-t', type=int, default=60, help='Timeout in seconds (default: 60)')

    args = parser.parse_args()

    if args.list:
        list_ports()
        return

    if args.analyze:
        analyze_log(args.analyze)
        return

    if not args.port:
        parser.print_help()
        print("\nError: Must specify --port for device operations")
        sys.exit(1)

    if args.stats:
        show_stats(args.port)
    elif args.clear:
        clear_log(args.port)
    elif args.monitor:
        monitor_log(args.port)
    elif args.output:
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        output = args.output if args.output else f"ble_log_{timestamp}.csv"
        download_log(args.port, output, args.timeout)
    else:
        # Default: download with auto-generated filename
        timestamp = datetime.now().strftime("%Y%m%d_%H%M%S")
        download_log(args.port, f"ble_log_{timestamp}.csv", args.timeout)


if __name__ == "__main__":
    main()
