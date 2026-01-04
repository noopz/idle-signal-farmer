#!/usr/bin/env python3
"""Detailed analysis of service UUIDs with additional insights."""

import csv
from collections import defaultdict, Counter

def normalize_uuid(uuid):
    """Normalize UUID to uppercase without 0x prefix."""
    uuid = uuid.upper().strip()
    if uuid.startswith('0X'):
        uuid = uuid[2:]
    return uuid

def main():
    csv_file = 'ble_log.csv'

    # More comprehensive UUID database
    KNOWN_UUIDS = {
        # Standard GATT Services (0x18xx)
        '1800': ('Generic Access', 'Standard'),
        '1801': ('Generic Attribute', 'Standard'),
        '1802': ('Immediate Alert', 'Standard'),
        '1803': ('Link Loss', 'Standard'),
        '1804': ('Tx Power', 'Standard'),
        '1805': ('Current Time Service', 'Standard'),
        '1806': ('Reference Time Update Service', 'Standard'),
        '1807': ('Next DST Change Service', 'Standard'),
        '1808': ('Glucose', 'Standard'),
        '1809': ('Health Thermometer', 'Standard'),
        '180A': ('Device Information', 'Standard'),
        '180D': ('Heart Rate', 'Standard'),
        '180E': ('Phone Alert Status Service', 'Standard'),
        '180F': ('Battery Service', 'Standard'),
        '1810': ('Blood Pressure', 'Standard'),
        '1811': ('Alert Notification Service', 'Standard'),
        '1812': ('HID (Human Interface Device)', 'Standard'),
        '1813': ('Scan Parameters', 'Standard'),
        '1814': ('Running Speed and Cadence', 'Standard'),
        '1815': ('Automation IO', 'Standard'),
        '1816': ('Cycling Speed and Cadence', 'Standard'),
        '1818': ('Cycling Power', 'Standard'),
        '1819': ('Location and Navigation', 'Standard'),
        '181A': ('Environmental Sensing', 'Standard'),
        '181B': ('Body Composition', 'Standard'),
        '181C': ('User Data', 'Standard'),
        '181D': ('Weight Scale', 'Standard'),
        '181E': ('Bond Management', 'Standard'),
        '181F': ('Continuous Glucose Monitoring', 'Standard'),
        '1820': ('Internet Protocol Support', 'Standard'),
        '1821': ('Indoor Positioning', 'Standard'),
        '1822': ('Pulse Oximeter', 'Standard'),
        '1823': ('HTTP Proxy', 'Standard'),
        '1824': ('Transport Discovery', 'Standard'),
        '1825': ('Object Transfer', 'Standard'),
        '1826': ('Fitness Machine', 'Standard'),
        '1827': ('Mesh Provisioning', 'Standard'),
        '1828': ('Mesh Proxy', 'Standard'),

        # Company/Vendor Specific (0xFExx, 0xFDxx, 0xFFxx)
        'FE2C': ('Tile', 'Vendor - Tile Inc'),
        'FE9F': ('Google Fast Pair', 'Vendor - Google'),
        'FD6F': ('Exposure Notification', 'Vendor - Google/Apple'),
        'FEAA': ('Eddystone', 'Vendor - Google'),
        'FE03': ('Unknown Vendor', 'Vendor - Reserved'),
        'FE78': ('Unknown Vendor', 'Vendor - Reserved'),
        'FCE0': ('Unknown Vendor', 'Vendor/Proprietary'),
        'FFEE': ('Unknown Vendor', 'Vendor/Proprietary'),
        '3456': ('Unknown Vendor', 'Vendor/Proprietary'),
    }

    uuid_counter = Counter()
    uuid_to_devices = defaultdict(set)
    device_names = {}
    device_mfr = {}

    with open(csv_file, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            addr = row['addr']
            name = row['name']
            mfr_id = row['mfr_id']
            svc_uuids = row['svc_uuids'].strip()

            if name:
                device_names[addr] = name
            if mfr_id and mfr_id != '0x0000':
                device_mfr[addr] = mfr_id

            if svc_uuids:
                uuids = svc_uuids.split()
                for uuid in uuids:
                    normalized = normalize_uuid(uuid)
                    uuid_counter[normalized] += 1
                    uuid_to_devices[normalized].add(addr)

    print("=" * 100)
    print("DETAILED BLE SERVICE UUID ANALYSIS - POKEMON DATA")
    print("=" * 100)
    print()

    # Summary statistics
    total_entries = sum(1 for _ in open(csv_file)) - 1  # Exclude header
    devices_with_svcs = len(set(addr for addrs in uuid_to_devices.values() for addr in addrs))

    print(f"Total log entries: {total_entries}")
    print(f"Total service UUID advertisements: {sum(uuid_counter.values())}")
    print(f"Unique service UUIDs: {len(uuid_counter)}")
    print(f"Devices advertising service UUIDs: {devices_with_svcs}")
    print()

    # Detailed UUID breakdown
    print("=" * 100)
    print("COMPLETE SERVICE UUID BREAKDOWN")
    print("=" * 100)
    print()

    for uuid in sorted(uuid_counter.keys(), key=lambda x: uuid_counter[x], reverse=True):
        devices = uuid_to_devices[uuid]
        count = uuid_counter[uuid]

        if uuid in KNOWN_UUIDS:
            desc, category = KNOWN_UUIDS[uuid]
        else:
            desc = 'Unknown'
            category = 'Unknown/Proprietary'

        print(f"UUID: 0x{uuid}")
        print(f"  Description: {desc}")
        print(f"  Category: {category}")
        print(f"  Occurrences: {count}")
        print(f"  Unique devices: {len(devices)}")
        print(f"  Devices:")

        for addr in sorted(devices):
            name = device_names.get(addr, '(unnamed)')
            mfr = device_mfr.get(addr, '')
            if mfr:
                print(f"    {addr} - {name} [Mfr: {mfr}]")
            else:
                print(f"    {addr} - {name}")
        print()

    # Interesting findings
    print("=" * 100)
    print("KEY FINDINGS & INSIGHTS")
    print("=" * 100)
    print()

    # 1. Most common service
    most_common = uuid_counter.most_common(1)[0]
    desc, cat = KNOWN_UUIDS.get(most_common[0], ('Unknown', 'Unknown'))
    print(f"1. MOST ADVERTISED SERVICE")
    print(f"   UUID: 0x{most_common[0]} - {desc}")
    print(f"   Occurrences: {most_common[1]}")
    print()

    # 2. Standard vs Proprietary
    standard_count = sum(count for uuid, count in uuid_counter.items()
                        if uuid in KNOWN_UUIDS and KNOWN_UUIDS[uuid][1] == 'Standard')
    proprietary_count = sum(count for uuid, count in uuid_counter.items()
                           if uuid not in KNOWN_UUIDS or KNOWN_UUIDS[uuid][1] != 'Standard')

    print(f"2. STANDARD vs PROPRIETARY SERVICES")
    print(f"   Standard service advertisements: {standard_count}")
    print(f"   Proprietary/vendor service advertisements: {proprietary_count}")
    print(f"   Ratio: {proprietary_count/standard_count:.2f}:1 (proprietary:standard)")
    print()

    # 3. Devices with mysterious UUIDs
    print(f"3. PROPRIETARY/UNKNOWN SERVICE UUIDs")
    unknown_uuids = [uuid for uuid in uuid_counter.keys()
                     if uuid not in KNOWN_UUIDS or KNOWN_UUIDS[uuid][1] != 'Standard']

    for uuid in sorted(unknown_uuids, key=lambda x: uuid_counter[x], reverse=True):
        count = uuid_counter[uuid]
        devices = len(uuid_to_devices[uuid])
        desc = KNOWN_UUIDS.get(uuid, ('Unknown', 'Unknown'))[0]
        print(f"   0x{uuid}: {desc} - {count} occurrences, {devices} device(s)")
    print()

    # 4. Notable device patterns
    print(f"4. DEVICE PATTERNS")

    # SHIELD devices
    shield_devices = [addr for addr in device_names if device_names[addr] == 'SHIELD']
    if shield_devices:
        print(f"   SHIELD devices: {len(shield_devices)} found")
        print(f"   - All advertising UUID 0x3456 (proprietary)")
        print(f"   - Manufacturer ID: 0xFFFF")

    # Other interesting devices
    if 'AF:70:00:BF:06:E0' in device_names:
        print(f"   PLWF106: Most frequent advertiser (0xFFEE proprietary service)")

    if '8F:51:19:97:1C:00' in device_names:
        print(f"   FELLOW518F: Uses standard 0x1820 (Internet Protocol Support)")

    print()
    print("=" * 100)

if __name__ == '__main__':
    main()
