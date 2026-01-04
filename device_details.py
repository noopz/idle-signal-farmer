#!/usr/bin/env python3
"""
Device-specific details from BLE log
"""

import csv
from collections import defaultdict

def device_details(filename):
    # Group all data by device hash
    devices = defaultdict(lambda: {
        'addresses': set(),
        'names': set(),
        'mfr_ids': set(),
        'count': 0,
        'rssi_values': [],
        'mfr_hex': set()
    })

    with open(filename, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            h = row['hash']
            devices[h]['addresses'].add(row['addr'])
            if row['name']:
                devices[h]['names'].add(row['name'])
            if row['mfr_id']:
                devices[h]['mfr_ids'].add(row['mfr_id'])
            devices[h]['count'] += 1
            devices[h]['rssi_values'].append(int(row['rssi']))
            if row['mfr_hex']:
                devices[h]['mfr_hex'].add(row['mfr_hex'])

    print("\n" + "=" * 80)
    print("UNIQUE DEVICE PROFILES")
    print("=" * 80)
    print()

    # Sort by frequency
    sorted_devices = sorted(devices.items(), key=lambda x: x[1]['count'], reverse=True)

    # Show details for top 15 devices
    print("TOP 15 MOST ACTIVE DEVICES")
    print("-" * 80)

    for i, (device_hash, data) in enumerate(sorted_devices[:15], 1):
        avg_rssi = sum(data['rssi_values']) / len(data['rssi_values'])
        min_rssi = min(data['rssi_values'])
        max_rssi = max(data['rssi_values'])

        name = list(data['names'])[0] if data['names'] else '(unnamed)'
        mfr_id = list(data['mfr_ids'])[0] if data['mfr_ids'] else 'None'
        num_addrs = len(data['addresses'])

        print(f"\n{i}. Hash: {device_hash}")
        print(f"   Name: {name}")
        print(f"   Manufacturer ID: {mfr_id}")
        print(f"   Sightings: {data['count']}")
        print(f"   RSSI: avg={avg_rssi:.1f}, range=[{min_rssi}, {max_rssi}] dBm")
        print(f"   MAC addresses seen: {num_addrs}")
        if num_addrs <= 3:
            for addr in sorted(data['addresses']):
                print(f"      - {addr}")
        if len(data['names']) > 1:
            print(f"   Multiple names: {', '.join(sorted(data['names']))}")

    # Devices with multiple MAC addresses
    print("\n" + "=" * 80)
    print("DEVICES WITH MULTIPLE MAC ADDRESSES")
    print("-" * 80)
    multi_mac = [(h, d) for h, d in devices.items() if len(d['addresses']) > 1]
    if multi_mac:
        for device_hash, data in sorted(multi_mac, key=lambda x: len(x[1]['addresses']), reverse=True):
            name = list(data['names'])[0] if data['names'] else '(unnamed)'
            print(f"\n   {name} ({device_hash})")
            print(f"   {len(data['addresses'])} MAC addresses:")
            for addr in sorted(data['addresses']):
                print(f"      - {addr}")
    else:
        print("   None found - all devices have unique hash-to-MAC mappings")

    # Devices with multiple names
    print("\n" + "=" * 80)
    print("DEVICES WITH MULTIPLE NAMES (possible name changes)")
    print("-" * 80)
    multi_name = [(h, d) for h, d in devices.items() if len(d['names']) > 1]
    if multi_name:
        for device_hash, data in multi_name:
            print(f"\n   Hash: {device_hash}")
            print(f"   Names: {', '.join(sorted(data['names']))}")
            print(f"   Sightings: {data['count']}")
    else:
        print("   None found - devices maintain consistent names")

    print("\n" + "=" * 80)

if __name__ == '__main__':
    device_details('ble_log.csv')
