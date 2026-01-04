#!/usr/bin/env python3
"""Analyze service UUIDs from BLE log CSV file."""

import csv
from collections import defaultdict, Counter

# Known standard UUIDs
KNOWN_UUIDS = {
    '1800': 'Generic Access',
    '1801': 'Generic Attribute',
    '180D': 'Heart Rate',
    '180F': 'Battery Service',
    '1812': 'HID (Human Interface Device)',
    '1820': 'Internet Protocol Support',
    'FE9F': 'Google Fast Pair',
    'FD6F': 'Exposure Notification',
    'FEAA': 'Eddystone',
    'FE2C': 'Tile',
    '180A': 'Device Information',
    '1805': 'Current Time Service',
    '1816': 'Cycling Speed and Cadence',
    '181C': 'User Data',
    '181D': 'Weight Scale',
    'FFEE': 'Unknown Proprietary (FFEE)',
    '3456': 'Unknown Proprietary (3456)',
}

def normalize_uuid(uuid):
    """Normalize UUID to uppercase without 0x prefix."""
    uuid = uuid.upper().strip()
    if uuid.startswith('0X'):
        uuid = uuid[2:]
    return uuid

def main():
    csv_file = 'ble_log.csv'

    # Track all service UUIDs and their occurrences
    uuid_counter = Counter()
    # Track which devices advertise which UUIDs
    uuid_to_devices = defaultdict(set)
    # Track device info (addr -> name)
    device_names = {}

    with open(csv_file, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            addr = row['addr']
            name = row['name']
            svc_uuids = row['svc_uuids'].strip()

            # Store device name if present
            if name:
                device_names[addr] = name

            # Parse service UUIDs (space-separated)
            if svc_uuids:
                uuids = svc_uuids.split()
                for uuid in uuids:
                    normalized = normalize_uuid(uuid)
                    uuid_counter[normalized] += 1
                    uuid_to_devices[normalized].add(addr)

    print("=" * 80)
    print("BLE SERVICE UUID ANALYSIS")
    print("=" * 80)
    print()

    # 1. List all unique service UUIDs with occurrence counts
    print("1. ALL UNIQUE SERVICE UUIDs (sorted by occurrence count)")
    print("-" * 80)
    print(f"{'UUID':<10} {'Occurrences':<15} {'Description':<40}")
    print("-" * 80)

    for uuid, count in uuid_counter.most_common():
        desc = KNOWN_UUIDS.get(uuid, 'Unknown/Proprietary')
        print(f"{uuid:<10} {count:<15} {desc:<40}")

    print()
    print(f"Total unique service UUIDs: {len(uuid_counter)}")
    print(f"Total service UUID advertisements: {sum(uuid_counter.values())}")
    print()

    # 2. Known standard UUIDs breakdown
    print("=" * 80)
    print("2. KNOWN STANDARD SERVICE UUIDs FOUND")
    print("-" * 80)

    found_standard = []
    for uuid in uuid_counter.keys():
        if uuid in KNOWN_UUIDS and not KNOWN_UUIDS[uuid].startswith('Unknown'):
            found_standard.append(uuid)

    if found_standard:
        for uuid in sorted(found_standard):
            count = uuid_counter[uuid]
            desc = KNOWN_UUIDS[uuid]
            print(f"0x{uuid}: {desc} ({count} occurrences)")
    else:
        print("No known standard service UUIDs found.")

    print()

    # 3. Show which devices have each service UUID
    print("=" * 80)
    print("3. DEVICES ADVERTISING EACH SERVICE UUID")
    print("-" * 80)

    for uuid in sorted(uuid_counter.keys(), key=lambda x: uuid_counter[x], reverse=True):
        devices = uuid_to_devices[uuid]
        desc = KNOWN_UUIDS.get(uuid, 'Unknown/Proprietary')
        print()
        print(f"UUID 0x{uuid} - {desc}")
        print(f"  Occurrences: {uuid_counter[uuid]}")
        print(f"  Unique devices: {len(devices)}")
        print(f"  Devices:")

        for addr in sorted(devices):
            name = device_names.get(addr, '(no name)')
            print(f"    - {addr} [{name}]")

    print()
    print("=" * 80)
    print("4. SUMMARY & INTERESTING FINDINGS")
    print("-" * 80)

    # Identify proprietary/unknown UUIDs
    unknown_uuids = []
    for uuid in uuid_counter.keys():
        if uuid not in KNOWN_UUIDS or KNOWN_UUIDS[uuid].startswith('Unknown'):
            unknown_uuids.append(uuid)

    print(f"\nTotal proprietary/unknown UUIDs: {len(unknown_uuids)}")
    if unknown_uuids:
        print("\nProprietary/Unknown service UUIDs:")
        for uuid in sorted(unknown_uuids):
            count = uuid_counter[uuid]
            devices = len(uuid_to_devices[uuid])
            print(f"  0x{uuid}: {count} occurrences across {devices} device(s)")

    print()
    print("Analysis complete!")
    print("=" * 80)

if __name__ == '__main__':
    main()
