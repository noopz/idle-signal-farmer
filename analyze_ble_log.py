#!/usr/bin/env python3
"""Comprehensive BLE log analysis for new format with service UUIDs and appearance."""

import csv
from collections import defaultdict, Counter
from datetime import datetime

# Service UUID decoder (based on Bluetooth SIG assigned numbers)
SERVICE_UUIDS = {
    '1800': 'Generic Access',
    '1801': 'Generic Attribute',
    '1802': 'Immediate Alert',
    '1803': 'Link Loss',
    '1804': 'Tx Power',
    '1805': 'Current Time',
    '1806': 'Reference Time Update',
    '1807': 'Next DST Change',
    '1808': 'Glucose',
    '1809': 'Health Thermometer',
    '180A': 'Device Information',
    '180D': 'Heart Rate',
    '180E': 'Phone Alert Status',
    '180F': 'Battery Service',
    '1810': 'Blood Pressure',
    '1811': 'Alert Notification',
    '1812': 'Human Interface Device (HID)',
    '1813': 'Scan Parameters',
    '1814': 'Running Speed and Cadence',
    '1815': 'Automation IO',
    '1816': 'Cycling Speed and Cadence',
    '1818': 'Cycling Power',
    '1819': 'Location and Navigation',
    '181A': 'Environmental Sensing',
    '181B': 'Body Composition',
    '181C': 'User Data',
    '181D': 'Weight Scale',
    '181E': 'Bond Management',
    '181F': 'Continuous Glucose Monitoring',
    '1820': 'Internet Protocol Support',
    '1821': 'Indoor Positioning',
    '1822': 'Pulse Oximeter',
    '1823': 'HTTP Proxy',
    '1824': 'Transport Discovery',
    '1825': 'Object Transfer',
    '1826': 'Fitness Machine',
    '1827': 'Mesh Provisioning',
    '1828': 'Mesh Proxy',
    '1829': 'Reconnection Configuration',
    'FE9F': 'Google Fast Pair',
    'FD6F': 'COVID-19 Exposure Notification',
    'FFEE': 'Custom/Proprietary',
    'FFF0': 'Custom/Nordic UART',
}

# Appearance values decoder (GAP)
APPEARANCE_VALUES = {
    '0000': 'Unknown',
    '0040': 'Generic Phone',
    '0080': 'Generic Computer',
    '00C0': 'Generic Watch',
    '00C1': 'Sports Watch',
    '0140': 'Generic Clock',
    '0180': 'Generic Display',
    '01C0': 'Generic Remote Control',
    '0200': 'Generic Eye-glasses',
    '0240': 'Generic Tag',
    '0280': 'Generic Keyring',
    '02C0': 'Generic Media Player',
    '0300': 'Generic Barcode Scanner',
    '0340': 'Generic Thermometer',
    '0341': 'Thermometer: Ear',
    '0380': 'Generic Heart Rate Sensor',
    '0381': 'Heart Rate Sensor: Belt',
    '03C0': 'Generic Blood Pressure',
    '03C1': 'Blood Pressure: Arm',
    '03C2': 'Blood Pressure: Wrist',
    '0400': 'Generic Human Interface Device (HID)',
    '03C0': 'Generic Keyboard',
    '03C1': 'Keyboard',
    '03C2': 'Mouse',
    '03C3': 'Joystick',
    '03C4': 'Gamepad',
    '0440': 'Generic Glucose Meter',
    '0480': 'Generic Running/Walking Sensor',
    '0481': 'Running/Walking Sensor: In-Shoe',
    '0482': 'Running/Walking Sensor: On-Shoe',
    '0483': 'Running/Walking Sensor: On-Hip',
    '04C0': 'Generic Cycling',
    '04C1': 'Cycling Computer',
    '04C2': 'Speed Sensor',
    '04C3': 'Cadence Sensor',
    '04C4': 'Power Sensor',
    '04C5': 'Speed and Cadence Sensor',
    '0500': 'Generic Pulse Oximeter',
    '0540': 'Generic Weight Scale',
    '0580': 'Generic Personal Mobility',
    '05C0': 'Generic Continuous Glucose Monitor',
    '0600': 'Generic Insulin Pump',
    '0640': 'Generic Medication Delivery',
    '0680': 'Generic Outdoor Sports Activity',
    '0C40': 'Generic Light Fixtures',
}

# Manufacturer IDs
MANUFACTURER_IDS = {
    '0x004C': 'Apple',
    '0x0075': 'Samsung',
    '0x0006': 'Microsoft',
    '0x00E0': 'Google',
    '0x0087': 'Garmin',
    '0x02E5': 'Fitbit',
    '0x0157': 'Xiaomi',
    '0x0000': 'Unknown/Not Set',
    '0x06E0': 'Shenzhen Jingxun',
    '0xFFFF': 'Reserved/Custom',
}

def decode_service_uuid(uuid_str):
    """Decode a service UUID."""
    if not uuid_str:
        return None
    uuid_upper = uuid_str.upper()
    return SERVICE_UUIDS.get(uuid_upper, f'Unknown ({uuid_upper})')

def decode_appearance(app_str):
    """Decode an appearance value."""
    if not app_str:
        return None
    app_upper = app_str.upper()
    return APPEARANCE_VALUES.get(app_upper, f'Unknown ({app_upper})')

def main():
    csv_file = 'ble_log.csv'

    # Data structures
    all_entries = []
    devices_by_hash = defaultdict(list)
    mfr_counts = Counter()
    service_uuid_counts = Counter()
    appearance_counts = Counter()
    devices_with_services = defaultdict(set)
    devices_with_appearance = {}
    unknown_devices = defaultdict(lambda: {'names': set(), 'services': set(), 'appearances': set()})

    # Read CSV
    with open(csv_file, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            all_entries.append(row)

            # Track by hash
            hash_val = row['hash']
            devices_by_hash[hash_val].append(row)

            # Manufacturer
            mfr_id = row['mfr_id']
            mfr_counts[mfr_id] += 1

            # Service UUIDs
            svc_uuids = row['svc_uuids'].strip()
            if svc_uuids:
                # Split multiple UUIDs if comma-separated
                for uuid in svc_uuids.split(','):
                    uuid = uuid.strip()
                    if uuid:
                        service_uuid_counts[uuid] += 1
                        devices_with_services[hash_val].add(uuid)

            # Appearance
            appearance = row['appearance'].strip()
            if appearance:
                appearance_counts[appearance] += 1
                devices_with_appearance[hash_val] = appearance

            # Track unknown devices
            if mfr_id == '0x0000':
                name = row['name'].strip()
                if name:
                    unknown_devices[hash_val]['names'].add(name)
                if svc_uuids:
                    for uuid in svc_uuids.split(','):
                        uuid = uuid.strip()
                        if uuid:
                            unknown_devices[hash_val]['services'].add(uuid)
                if appearance:
                    unknown_devices[hash_val]['appearances'].add(appearance)

    # === ANALYSIS ===

    print("=" * 80)
    print("BLE LOG COMPREHENSIVE ANALYSIS")
    print("=" * 80)
    print()

    # 1. Basic Stats
    print("1. BASIC STATISTICS")
    print("-" * 80)
    print(f"Total entries: {len(all_entries):,}")
    print(f"Unique devices (by hash): {len(devices_by_hash):,}")

    # Calculate capture duration
    timestamps = [int(row['timestamp_ms']) for row in all_entries]
    duration_ms = max(timestamps) - min(timestamps)
    duration_sec = duration_ms / 1000
    duration_min = duration_sec / 60
    print(f"Capture duration: {duration_ms:,} ms ({duration_sec:.1f} sec, {duration_min:.2f} min)")
    print(f"First timestamp: {min(timestamps)} ms")
    print(f"Last timestamp: {max(timestamps)} ms")
    print()

    # 2. Manufacturer Breakdown
    print("2. MANUFACTURER BREAKDOWN")
    print("-" * 80)
    for mfr_id, count in mfr_counts.most_common():
        mfr_name = MANUFACTURER_IDS.get(mfr_id, f'Unknown Manufacturer')
        percentage = (count / len(all_entries)) * 100
        print(f"{mfr_id:8} ({mfr_name:25}): {count:5} entries ({percentage:5.1f}%)")
    print()

    # 3. Service UUIDs Found
    print("3. SERVICE UUIDs FOUND")
    print("-" * 80)
    if service_uuid_counts:
        print(f"Total unique service UUIDs: {len(service_uuid_counts)}")
        print()
        for uuid, count in sorted(service_uuid_counts.items(), key=lambda x: x[1], reverse=True):
            decoded = decode_service_uuid(uuid)
            devices_count = sum(1 for d in devices_with_services.values() if uuid in d)
            print(f"  {uuid:6} - {decoded:40} | {count:4} occurrences, {devices_count:3} devices")
        print()

        # Show which devices have which services
        print("Devices with Service UUIDs:")
        print()
        devices_with_svc_list = [(h, svc) for h, svc in devices_with_services.items() if svc]
        devices_with_svc_list.sort(key=lambda x: len(x[1]), reverse=True)

        for hash_val, services in devices_with_svc_list[:20]:  # Top 20
            # Get device name
            name = next((row['name'] for row in devices_by_hash[hash_val] if row['name']), 'Unnamed')
            mfr = next((row['mfr_id'] for row in devices_by_hash[hash_val]), 'Unknown')
            mfr_name = MANUFACTURER_IDS.get(mfr, 'Unknown')

            print(f"  {hash_val[:16]:16} | {name:20} | {mfr_name:15}")
            for svc in sorted(services):
                print(f"      └─ {svc}: {decode_service_uuid(svc)}")
            print()
    else:
        print("No service UUIDs found in the log.")
        print()

    # 4. Appearance Values
    print("4. APPEARANCE VALUES")
    print("-" * 80)
    if appearance_counts:
        print(f"Total devices with appearance: {len(devices_with_appearance)}")
        print()
        for app, count in sorted(appearance_counts.items(), key=lambda x: x[1], reverse=True):
            decoded = decode_appearance(app)
            print(f"  {app:6} - {decoded:40} | {count:4} occurrences")
        print()

        # Show devices with appearance
        print("Devices with Appearance Values:")
        print()
        for hash_val, appearance in list(devices_with_appearance.items())[:20]:  # Top 20
            name = next((row['name'] for row in devices_by_hash[hash_val] if row['name']), 'Unnamed')
            mfr = next((row['mfr_id'] for row in devices_by_hash[hash_val]), 'Unknown')
            mfr_name = MANUFACTURER_IDS.get(mfr, 'Unknown')
            decoded = decode_appearance(appearance)
            print(f"  {hash_val[:16]:16} | {name:20} | {mfr_name:15} | {appearance} ({decoded})")
        print()
    else:
        print("No appearance values found in the log.")
        print()

    # 5. Unknown Devices Deep Dive
    print("5. UNKNOWN (0x0000) DEVICES DEEP DIVE")
    print("-" * 80)
    if unknown_devices:
        print(f"Total unknown devices: {len(unknown_devices)}")
        print()
        for hash_val, info in sorted(unknown_devices.items(), key=lambda x: len(x[1]['services']), reverse=True):
            names = ', '.join(info['names']) if info['names'] else 'Unnamed'
            print(f"Device: {hash_val[:16]} - {names}")

            if info['services']:
                print(f"  Services:")
                for svc in sorted(info['services']):
                    print(f"    └─ {svc}: {decode_service_uuid(svc)}")
            else:
                print(f"  Services: None")

            if info['appearances']:
                print(f"  Appearances:")
                for app in info['appearances']:
                    print(f"    └─ {app}: {decode_appearance(app)}")
            else:
                print(f"  Appearances: None")

            # Count sightings
            sightings = len(devices_by_hash[hash_val])
            print(f"  Sightings: {sightings}")
            print()
    else:
        print("No unknown (0x0000) devices found.")
        print()

    # 6. Top Devices by Sightings
    print("6. TOP DEVICES BY SIGHTINGS")
    print("-" * 80)
    device_sightings = [(hash_val, len(entries)) for hash_val, entries in devices_by_hash.items()]
    device_sightings.sort(key=lambda x: x[1], reverse=True)

    print(f"{'Hash':16} | {'Name':20} | {'Manufacturer':15} | {'Sightings':10} | Services")
    print("-" * 120)
    for hash_val, count in device_sightings[:25]:  # Top 25
        name = next((row['name'] for row in devices_by_hash[hash_val] if row['name']), 'Unnamed')
        mfr = next((row['mfr_id'] for row in devices_by_hash[hash_val]), 'Unknown')
        mfr_name = MANUFACTURER_IDS.get(mfr, 'Unknown')
        services = devices_with_services.get(hash_val, set())
        svc_str = ', '.join(sorted(services)[:3]) if services else 'None'
        if len(services) > 3:
            svc_str += f' +{len(services)-3} more'

        print(f"{hash_val[:16]:16} | {name[:20]:20} | {mfr_name[:15]:15} | {count:10} | {svc_str}")
    print()

    # 7. Key Insights
    print("7. KEY INSIGHTS AND RECOMMENDATIONS")
    print("-" * 80)
    print()

    # Insight 1: Service UUID coverage
    devices_with_svc_count = len([d for d in devices_with_services.values() if d])
    svc_coverage = (devices_with_svc_count / len(devices_by_hash)) * 100
    print(f"✓ Service UUID Coverage: {devices_with_svc_count}/{len(devices_by_hash)} devices ({svc_coverage:.1f}%)")
    if svc_coverage < 50:
        print(f"  ⚠ Low coverage - most devices not advertising service UUIDs")
    print()

    # Insight 2: Appearance coverage
    app_coverage = (len(devices_with_appearance) / len(devices_by_hash)) * 100
    print(f"✓ Appearance Coverage: {len(devices_with_appearance)}/{len(devices_by_hash)} devices ({app_coverage:.1f}%)")
    if app_coverage < 20:
        print(f"  ⚠ Very low coverage - most devices not advertising appearance")
    print()

    # Insight 3: Manufacturer identification
    unknown_mfr_count = mfr_counts.get('0x0000', 0)
    unknown_pct = (unknown_mfr_count / len(all_entries)) * 100
    print(f"✓ Unknown Manufacturer: {unknown_mfr_count}/{len(all_entries)} entries ({unknown_pct:.1f}%)")
    if unknown_pct > 20:
        print(f"  ⚠ High percentage of unknown manufacturers")
    print()

    # Insight 4: Most common services
    if service_uuid_counts:
        top_service = service_uuid_counts.most_common(1)[0]
        print(f"✓ Most Common Service: {top_service[0]} ({decode_service_uuid(top_service[0])}) - {top_service[1]} occurrences")
        print()

    # Insight 5: Device variety
    print(f"✓ Device Variety: {len(devices_by_hash)} unique devices across {len(all_entries)} entries")
    avg_sightings = len(all_entries) / len(devices_by_hash)
    print(f"  Average sightings per device: {avg_sightings:.1f}")
    print()

    # Recommendations
    print("RECOMMENDATIONS:")
    print()
    if svc_coverage < 50:
        print("  1. Consider filtering for devices with service UUIDs for better identification")
    if unknown_pct > 20:
        print("  2. Cross-reference unknown devices by name and service UUIDs for identification")
    if app_coverage < 20:
        print("  3. Appearance values rarely used - rely more on service UUIDs for device type")

    # Specific service insights
    if 'FFEE' in service_uuid_counts:
        print("  4. Custom/proprietary service (FFEE) detected - likely custom devices")
    if 'FE9F' in service_uuid_counts:
        print("  5. Google Fast Pair devices detected - Android-compatible accessories")
    if '180F' in service_uuid_counts:
        print("  6. Battery Service devices detected - likely wireless peripherals")
    if '1812' in service_uuid_counts:
        print("  7. HID devices detected - keyboards, mice, game controllers")

    print()
    print("=" * 80)

if __name__ == '__main__':
    main()
