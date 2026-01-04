#!/usr/bin/env python3
"""
Additional BLE analysis - RSSI distribution and temporal patterns
"""

import csv
from collections import defaultdict, Counter

def additional_analysis(filename):
    # Data structures
    rssi_values = []
    addr_types = Counter()
    event_types = Counter()
    devices_by_addr_type = defaultdict(set)

    # Temporal analysis - entries per time bucket (e.g., per 10 seconds)
    time_buckets = defaultdict(int)

    with open(filename, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            rssi = int(row['rssi'])
            rssi_values.append(rssi)

            addr_type = row['addr_type']
            addr_types[addr_type] += 1
            devices_by_addr_type[addr_type].add(row['hash'])

            event_type = row['event_type']
            event_types[event_type] += 1

            # Time bucket (10 second buckets)
            timestamp = int(row['timestamp_ms'])
            bucket = (timestamp // 10000) * 10  # 10 second buckets in seconds
            time_buckets[bucket] += 1

    # RSSI statistics
    avg_rssi = sum(rssi_values) / len(rssi_values)
    min_rssi = min(rssi_values)
    max_rssi = max(rssi_values)

    # RSSI ranges
    rssi_ranges = {
        'Immediate (<-50 dBm)': sum(1 for r in rssi_values if r > -50),
        'Near (-50 to -70 dBm)': sum(1 for r in rssi_values if -70 <= r <= -50),
        'Far (-70 to -90 dBm)': sum(1 for r in rssi_values if -90 <= r <= -70),
        'Very Far (>-90 dBm)': sum(1 for r in rssi_values if r < -90),
    }

    print("\n" + "=" * 80)
    print("ADDITIONAL BLE ANALYSIS")
    print("=" * 80)
    print()

    # RSSI Analysis
    print("SIGNAL STRENGTH (RSSI) ANALYSIS")
    print("-" * 80)
    print(f"   Average RSSI: {avg_rssi:.2f} dBm")
    print(f"   Range: {min_rssi} to {max_rssi} dBm")
    print()
    print("   Distance distribution (by RSSI):")
    for range_name, count in rssi_ranges.items():
        pct = (count / len(rssi_values)) * 100
        print(f"      {range_name:25s}: {count:4d} entries ({pct:5.2f}%)")
    print()

    # Address type analysis
    print("ADDRESS TYPE BREAKDOWN")
    print("-" * 80)
    addr_type_names = {
        '0': 'Public',
        '1': 'Random'
    }
    for addr_type, count in sorted(addr_types.items()):
        type_name = addr_type_names.get(addr_type, 'Unknown')
        unique_devices = len(devices_by_addr_type[addr_type])
        pct = (count / sum(addr_types.values())) * 100
        print(f"   Type {addr_type} ({type_name:8s}): {count:4d} entries ({pct:5.2f}%), {unique_devices} unique devices")
    print()

    # Event type analysis
    print("EVENT TYPE BREAKDOWN")
    print("-" * 80)
    for event_type, count in sorted(event_types.items()):
        pct = (count / sum(event_types.values())) * 100
        print(f"   Event Type {event_type}: {count:4d} entries ({pct:5.2f}%)")
    print()

    # Temporal analysis
    print("TEMPORAL ACTIVITY PATTERN")
    print("-" * 80)
    sorted_buckets = sorted(time_buckets.items())
    if sorted_buckets:
        max_activity = max(time_buckets.values())
        min_activity = min(time_buckets.values())
        avg_activity = sum(time_buckets.values()) / len(time_buckets)

        print(f"   Number of 10-second intervals: {len(time_buckets)}")
        print(f"   Average entries per interval: {avg_activity:.2f}")
        print(f"   Peak activity: {max_activity} entries in a 10-second interval")
        print(f"   Minimum activity: {min_activity} entries in a 10-second interval")
        print()

        # Show high-activity periods
        high_activity = [(t, c) for t, c in sorted_buckets if c >= avg_activity * 1.5]
        if high_activity:
            print(f"   High-activity periods (>1.5x average):")
            for timestamp, count in high_activity[:5]:
                print(f"      t={timestamp:5d}s: {count:3d} entries")

    print()
    print("=" * 80)

if __name__ == '__main__':
    additional_analysis('ble_log.csv')
