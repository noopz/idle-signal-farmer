#!/usr/bin/env python3
"""
BLE Log Analysis Script
Analyzes ble_log.csv for device diversity statistics
"""

import csv
from collections import defaultdict, Counter
from datetime import datetime

def analyze_ble_log(filename):
    # Data structures
    all_entries = []
    unique_devices = set()
    manufacturer_counts = Counter()
    named_devices = 0
    unnamed_devices = 0
    device_names = defaultdict(list)
    hash_counts = Counter()
    timestamps = []

    # Device type patterns
    device_patterns = {
        'Apple Device': [],
        'Samsung Device': [],
        'TV/Display': [],
        'Fellow Products': [],
        'EKG/Medical': [],
        'Robot/Vacuum': [],
        'Other Named': []
    }

    # Read and process CSV
    with open(filename, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            all_entries.append(row)

            # Extract fields
            timestamp = int(row['timestamp_ms'])
            device_hash = row['hash']
            mfr_id = row['mfr_id']
            name = row['name']

            timestamps.append(timestamp)
            unique_devices.add(device_hash)
            hash_counts[device_hash] += 1

            # Manufacturer tracking
            if mfr_id:
                manufacturer_counts[mfr_id] += 1

            # Named vs unnamed
            if name:
                named_devices += 1
            else:
                unnamed_devices += 1

            # Device name tracking
            if name:
                device_names[name].append(device_hash)

            # Categorize device types by name patterns
            if name:
                name_lower = name.lower()
                if 'fellow' in name_lower:
                    device_patterns['Fellow Products'].append((name, device_hash))
                elif 'ekg' in name_lower:
                    device_patterns['EKG/Medical'].append((name, device_hash))
                elif 'oled' in name_lower or 'tv' in name_lower:
                    device_patterns['TV/Display'].append((name, device_hash))
                elif 'jet bot' in name_lower or 'robot' in name_lower or 'vacuum' in name_lower or 'bespoke' in name_lower:
                    device_patterns['Robot/Vacuum'].append((name, device_hash))
                else:
                    device_patterns['Other Named'].append((name, device_hash))

            # Categorize by manufacturer
            if mfr_id == '0x004C':
                device_patterns['Apple Device'].append((name if name else 'Unnamed', device_hash))
            elif mfr_id == '0x0075':
                device_patterns['Samsung Device'].append((name if name else 'Unnamed', device_hash))

    # Calculate statistics
    total_entries = len(all_entries)
    total_unique = len(unique_devices)

    # Time range
    min_time = min(timestamps)
    max_time = max(timestamps)
    duration_ms = max_time - min_time
    duration_sec = duration_ms / 1000
    duration_min = duration_sec / 60

    # Single vs multiple sightings
    seen_once = sum(1 for count in hash_counts.values() if count == 1)
    seen_multiple = sum(1 for count in hash_counts.values() if count > 1)

    # Manufacturer breakdown
    mfr_names = {
        '0x004C': 'Apple',
        '0x0075': 'Samsung',
        '0x06E0': 'Polycom',
        '0x0000': 'Unknown/None',
        '0xFFFF': 'Reserved/Test'
    }

    # Print report
    print("=" * 80)
    print("BLE DEVICE DIVERSITY ANALYSIS REPORT")
    print("=" * 80)
    print()

    # 1. Total entries and unique devices
    print("1. OVERALL STATISTICS")
    print("-" * 80)
    print(f"   Total log entries: {total_entries:,}")
    print(f"   Unique devices (by hash): {total_unique}")
    print()

    # 2. Manufacturer breakdown
    print("2. MANUFACTURER ID BREAKDOWN")
    print("-" * 80)
    for mfr_id, count in manufacturer_counts.most_common():
        mfr_name = mfr_names.get(mfr_id, 'Unknown')
        percentage = (count / total_entries) * 100
        print(f"   {mfr_id:8s} ({mfr_name:15s}): {count:6,} entries ({percentage:5.2f}%)")
    print()

    # 3. Named vs unnamed
    print("3. NAMED VS UNNAMED DEVICES")
    print("-" * 80)
    named_pct = (named_devices / total_entries) * 100
    unnamed_pct = (unnamed_devices / total_entries) * 100
    print(f"   Named device entries: {named_devices:,} ({named_pct:.2f}%)")
    print(f"   Unnamed device entries: {unnamed_devices:,} ({unnamed_pct:.2f}%)")
    print()

    # 4. Device types by name patterns
    print("4. DEVICE TYPES IDENTIFIED BY NAME PATTERNS")
    print("-" * 80)
    for category, devices in device_patterns.items():
        if devices:
            unique_in_category = len(set(d[1] for d in devices))
            total_in_category = len(devices)
            print(f"   {category:20s}: {unique_in_category:3d} unique devices, {total_in_category:4,} entries")
            # Show some examples
            unique_names = list(set(d[0] for d in devices))[:3]
            if unique_names:
                print(f"                          Examples: {', '.join(unique_names)}")
    print()

    # 5. Most frequently seen devices (top 10)
    print("5. MOST FREQUENTLY SEEN DEVICES (TOP 10)")
    print("-" * 80)
    print(f"   {'Rank':<6} {'Count':<8} {'Hash':<18} {'Name':<30}")
    print("   " + "-" * 78)

    # Get device names for top devices
    hash_to_name = {}
    for row in all_entries:
        h = row['hash']
        n = row['name']
        if n and h not in hash_to_name:
            hash_to_name[h] = n

    for rank, (device_hash, count) in enumerate(hash_counts.most_common(10), 1):
        name = hash_to_name.get(device_hash, '(unnamed)')
        print(f"   {rank:<6} {count:<8} {device_hash:<18} {name:<30}")
    print()

    # 6. Devices seen once vs multiple times
    print("6. DEVICE SIGHTING FREQUENCY")
    print("-" * 80)
    once_pct = (seen_once / total_unique) * 100
    multiple_pct = (seen_multiple / total_unique) * 100
    print(f"   Devices seen only once: {seen_once} ({once_pct:.2f}% of unique devices)")
    print(f"   Devices seen multiple times: {seen_multiple} ({multiple_pct:.2f}% of unique devices)")
    print()

    # Frequency distribution
    freq_dist = Counter(hash_counts.values())
    print("   Sighting frequency distribution:")
    for freq in sorted(freq_dist.keys())[:10]:  # Show first 10 frequencies
        num_devices = freq_dist[freq]
        print(f"      {freq:4d} sightings: {num_devices:3d} devices")
    if len(freq_dist) > 10:
        remaining = sum(freq_dist[f] for f in sorted(freq_dist.keys())[10:])
        print(f"      {'...':<4s}            {remaining:3d} devices with 11+ sightings")
    print()

    # 7. Time range
    print("7. CAPTURE SESSION TIME RANGE")
    print("-" * 80)
    print(f"   First timestamp: {min_time:,} ms")
    print(f"   Last timestamp:  {max_time:,} ms")
    print(f"   Duration: {duration_ms:,} ms ({duration_sec:.2f} seconds / {duration_min:.2f} minutes)")
    print(f"   Average entries per second: {total_entries / duration_sec:.2f}")
    print()

    # Additional insights
    print("8. ADDITIONAL INSIGHTS")
    print("-" * 80)

    # Most common device names
    print("   Most common device names:")
    name_counts = Counter()
    for row in all_entries:
        if row['name']:
            name_counts[row['name']] += 1

    for name, count in name_counts.most_common(5):
        unique_hashes = len(set(row['hash'] for row in all_entries if row['name'] == name))
        print(f"      {name:30s}: {count:4,} entries, {unique_hashes} unique device(s)")

    print()
    print("=" * 80)

if __name__ == '__main__':
    analyze_ble_log('ble_log.csv')
