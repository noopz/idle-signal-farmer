#!/usr/bin/env python3
"""Analyze SHIELD device appearance patterns in timeline."""

import csv
from collections import defaultdict
from datetime import timedelta

def main():
    csv_file = 'ble_log.csv'

    shield_events = []
    uuid_3456_devices = set()

    with open(csv_file, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            name = row['name']
            svc_uuids = row['svc_uuids'].strip()
            addr = row['addr']
            timestamp_ms = int(row['timestamp_ms'])

            # Track all devices with UUID 0x3456
            if '3456' in svc_uuids.upper():
                uuid_3456_devices.add(addr)
                shield_events.append({
                    'timestamp_ms': timestamp_ms,
                    'addr': addr,
                    'name': name,
                    'rssi': row['rssi'],
                    'mfr_id': row['mfr_id'],
                    'svc_uuids': svc_uuids
                })

    # Sort by timestamp
    shield_events.sort(key=lambda x: x['timestamp_ms'])

    print("=" * 100)
    print("SHIELD DEVICE (UUID 0x3456) TIMELINE ANALYSIS")
    print("=" * 100)
    print()

    print(f"Total SHIELD/0x3456 device advertisements: {len(shield_events)}")
    print(f"Unique SHIELD devices: {len(uuid_3456_devices)}")
    print()

    if shield_events:
        first_seen = shield_events[0]['timestamp_ms']
        last_seen = shield_events[-1]['timestamp_ms']
        duration_ms = last_seen - first_seen
        duration_sec = duration_ms / 1000.0

        print(f"First SHIELD advertisement: {first_seen} ms")
        print(f"Last SHIELD advertisement: {last_seen} ms")
        print(f"Total capture duration: {duration_sec:.1f} seconds ({duration_sec/60:.1f} minutes)")
        print()

        # Show first and last few events
        print("FIRST 10 SHIELD ADVERTISEMENTS:")
        print("-" * 100)
        for i, event in enumerate(shield_events[:10], 1):
            t = event['timestamp_ms']
            print(f"{i:2d}. [{t:7d}ms] {event['addr']} - {event['name']:<10} RSSI: {event['rssi']:>4} dBm")

        print()
        print("LAST 10 SHIELD ADVERTISEMENTS:")
        print("-" * 100)
        for i, event in enumerate(shield_events[-10:], len(shield_events)-9):
            t = event['timestamp_ms']
            print(f"{i:2d}. [{t:7d}ms] {event['addr']} - {event['name']:<10} RSSI: {event['rssi']:>4} dBm")

        print()
        print("=" * 100)
        print("SHIELD DEVICE FIRST APPEARANCE")
        print("=" * 100)
        print()

        # Track first appearance of each device
        first_appearances = {}
        for event in shield_events:
            addr = event['addr']
            if addr not in first_appearances:
                first_appearances[addr] = event

        for addr in sorted(first_appearances.keys()):
            event = first_appearances[addr]
            print(f"{addr} - {event['name']:<10} first seen at {event['timestamp_ms']:7d} ms (RSSI: {event['rssi']} dBm)")

        print()
        print("=" * 100)
        print("SHIELD DEVICE STATISTICS PER ADDRESS")
        print("=" * 100)
        print()

        # Per-device stats
        device_stats = defaultdict(lambda: {'count': 0, 'rssi_values': [], 'name': '(unnamed)'})

        for event in shield_events:
            addr = event['addr']
            device_stats[addr]['count'] += 1
            device_stats[addr]['rssi_values'].append(int(event['rssi']))
            if event['name']:
                device_stats[addr]['name'] = event['name']

        print(f"{'Address':<20} {'Name':<12} {'Count':<8} {'Avg RSSI':<12} {'RSSI Range'}")
        print("-" * 100)

        for addr in sorted(device_stats.keys()):
            stats = device_stats[addr]
            avg_rssi = sum(stats['rssi_values']) / len(stats['rssi_values'])
            min_rssi = min(stats['rssi_values'])
            max_rssi = max(stats['rssi_values'])
            print(f"{addr:<20} {stats['name']:<12} {stats['count']:<8} "
                  f"{avg_rssi:>6.1f} dBm    {min_rssi} to {max_rssi} dBm")

        print()
        print("=" * 100)

if __name__ == '__main__':
    main()
