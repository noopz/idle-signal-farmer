#!/usr/bin/env python3
"""
RSSI Analysis Script for BLE Log Data
Analyzes signal strength patterns from ble_log.csv
"""

import csv
import statistics
from collections import defaultdict
from datetime import datetime

# Manufacturer ID mapping
MANUFACTURERS = {
    '0x004C': 'Apple',
    '0x0075': 'Samsung',
    '0x0000': 'Unknown/Generic',
    '0xFFFF': 'Reserved',
    '0x06E0': 'Google/Alphabet',
}

def parse_csv(filename):
    """Parse the BLE log CSV file"""
    records = []
    with open(filename, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            try:
                row['rssi'] = int(row['rssi'])
                row['timestamp_ms'] = int(row['timestamp_ms'])
                records.append(row)
            except (ValueError, KeyError):
                continue
    return records

def analyze_overall_rssi(records):
    """Analyze overall RSSI distribution"""
    rssi_values = [r['rssi'] for r in records]

    return {
        'count': len(rssi_values),
        'min': min(rssi_values),
        'max': max(rssi_values),
        'mean': statistics.mean(rssi_values),
        'median': statistics.median(rssi_values),
        'stdev': statistics.stdev(rssi_values) if len(rssi_values) > 1 else 0,
    }

def analyze_by_manufacturer(records):
    """Analyze RSSI patterns by manufacturer"""
    by_mfr = defaultdict(list)

    for r in records:
        mfr_id = r['mfr_id']
        by_mfr[mfr_id].append(r['rssi'])

    results = {}
    for mfr_id, rssi_list in by_mfr.items():
        mfr_name = MANUFACTURERS.get(mfr_id, mfr_id)
        results[mfr_name] = {
            'count': len(rssi_list),
            'min': min(rssi_list),
            'max': max(rssi_list),
            'mean': statistics.mean(rssi_list),
            'median': statistics.median(rssi_list),
            'stdev': statistics.stdev(rssi_list) if len(rssi_list) > 1 else 0,
        }

    return results

def analyze_per_device_consistency(records):
    """Analyze RSSI consistency per unique device (by address)"""
    by_device = defaultdict(list)

    for r in records:
        addr = r['addr']
        by_device[addr].append(r['rssi'])

    # Calculate variability metrics
    device_stats = []
    for addr, rssi_list in by_device.items():
        if len(rssi_list) < 2:
            continue

        # Find device name and manufacturer
        name = ''
        mfr_id = ''
        for r in records:
            if r['addr'] == addr and r['name']:
                name = r['name']
                mfr_id = r['mfr_id']
                break

        device_stats.append({
            'addr': addr,
            'name': name,
            'mfr_id': mfr_id,
            'count': len(rssi_list),
            'min': min(rssi_list),
            'max': max(rssi_list),
            'mean': statistics.mean(rssi_list),
            'median': statistics.median(rssi_list),
            'stdev': statistics.stdev(rssi_list),
            'range': max(rssi_list) - min(rssi_list),
        })

    # Sort by standard deviation (most variable first)
    device_stats.sort(key=lambda x: x['stdev'], reverse=True)

    return device_stats

def classify_proximity(records):
    """Classify devices by proximity based on RSSI"""
    nearby = []  # RSSI > -60
    medium = []  # -60 to -75
    far = []     # -75 to -85
    very_far = [] # < -85

    # Group by device address and get best RSSI
    device_best_rssi = {}
    device_info = {}

    for r in records:
        addr = r['addr']
        rssi = r['rssi']

        if addr not in device_best_rssi or rssi > device_best_rssi[addr]:
            device_best_rssi[addr] = rssi
            device_info[addr] = {
                'name': r['name'],
                'mfr_id': r['mfr_id'],
                'addr': addr,
            }

    for addr, best_rssi in device_best_rssi.items():
        info = device_info[addr].copy()
        info['best_rssi'] = best_rssi

        if best_rssi > -60:
            nearby.append(info)
        elif best_rssi > -75:
            medium.append(info)
        elif best_rssi > -85:
            far.append(info)
        else:
            very_far.append(info)

    return {
        'nearby': sorted(nearby, key=lambda x: x['best_rssi'], reverse=True),
        'medium': sorted(medium, key=lambda x: x['best_rssi'], reverse=True),
        'far': sorted(far, key=lambda x: x['best_rssi'], reverse=True),
        'very_far': sorted(very_far, key=lambda x: x['best_rssi'], reverse=True),
    }

def analyze_rssi_by_device_type(records):
    """Correlate RSSI with device type/name patterns"""
    # Group by device name patterns
    by_name_pattern = defaultdict(list)

    for r in records:
        name = r['name'].strip()
        if not name:
            name = '<unnamed>'

        # Extract pattern (e.g., brand/model)
        pattern = name.split()[0] if name != '<unnamed>' else '<unnamed>'
        by_name_pattern[pattern].append(r['rssi'])

    results = {}
    for pattern, rssi_list in by_name_pattern.items():
        if len(rssi_list) < 5:  # Skip rare patterns
            continue

        results[pattern] = {
            'count': len(rssi_list),
            'mean': statistics.mean(rssi_list),
            'median': statistics.median(rssi_list),
            'min': min(rssi_list),
            'max': max(rssi_list),
        }

    return dict(sorted(results.items(), key=lambda x: x[1]['mean'], reverse=True))

def analyze_temporal_patterns(records):
    """Analyze RSSI changes over time for devices"""
    # Sort records by timestamp
    records_sorted = sorted(records, key=lambda x: x['timestamp_ms'])

    # Track RSSI trends per device
    device_timeline = defaultdict(list)

    for r in records_sorted:
        addr = r['addr']
        device_timeline[addr].append({
            'time': r['timestamp_ms'],
            'rssi': r['rssi'],
        })

    # Analyze trends
    trends = []
    for addr, timeline in device_timeline.items():
        if len(timeline) < 5:
            continue

        # Get device info
        name = ''
        for r in records:
            if r['addr'] == addr and r['name']:
                name = r['name']
                break

        # Calculate simple trend (first vs last)
        first_rssi = statistics.mean([t['rssi'] for t in timeline[:3]])
        last_rssi = statistics.mean([t['rssi'] for t in timeline[-3:]])
        change = last_rssi - first_rssi

        trends.append({
            'addr': addr,
            'name': name,
            'samples': len(timeline),
            'first_rssi': first_rssi,
            'last_rssi': last_rssi,
            'change': change,
            'direction': 'approaching' if change > 0 else 'receding' if change < 0 else 'stable',
        })

    # Sort by magnitude of change
    trends.sort(key=lambda x: abs(x['change']), reverse=True)

    return trends

def main():
    print("=" * 80)
    print("BLE RSSI ANALYSIS REPORT")
    print("=" * 80)
    print()

    records = parse_csv('ble_log.csv')
    print(f"Loaded {len(records)} BLE records")
    print()

    # 1. Overall RSSI Distribution
    print("=" * 80)
    print("1. OVERALL RSSI DISTRIBUTION")
    print("=" * 80)
    overall = analyze_overall_rssi(records)
    print(f"  Total Samples: {overall['count']}")
    print(f"  Min RSSI:      {overall['min']} dBm")
    print(f"  Max RSSI:      {overall['max']} dBm")
    print(f"  Mean RSSI:     {overall['mean']:.2f} dBm")
    print(f"  Median RSSI:   {overall['median']} dBm")
    print(f"  Std Dev:       {overall['stdev']:.2f} dBm")
    print()

    # 2. RSSI by Manufacturer
    print("=" * 80)
    print("2. RSSI BY MANUFACTURER")
    print("=" * 80)
    by_mfr = analyze_by_manufacturer(records)
    for mfr_name, stats in sorted(by_mfr.items(), key=lambda x: x[1]['count'], reverse=True):
        print(f"\n  {mfr_name}:")
        print(f"    Samples: {stats['count']}")
        print(f"    Mean:    {stats['mean']:.2f} dBm")
        print(f"    Median:  {stats['median']} dBm")
        print(f"    Range:   {stats['min']} to {stats['max']} dBm")
        print(f"    Std Dev: {stats['stdev']:.2f} dBm")
    print()

    # 3. Per-Device Consistency
    print("=" * 80)
    print("3. RSSI CONSISTENCY PER DEVICE (Top 15 Most Variable)")
    print("=" * 80)
    device_stats = analyze_per_device_consistency(records)
    print(f"\n  Total unique devices: {len(device_stats)}")
    print(f"\n  Most Variable Devices:")
    for i, dev in enumerate(device_stats[:15], 1):
        mfr_name = MANUFACTURERS.get(dev['mfr_id'], dev['mfr_id'])
        name_display = dev['name'] if dev['name'] else '<unnamed>'
        print(f"\n  {i}. {name_display} ({dev['addr']})")
        print(f"     Manufacturer: {mfr_name}")
        print(f"     Samples: {dev['count']}")
        print(f"     Mean: {dev['mean']:.2f} dBm, Range: {dev['min']} to {dev['max']} dBm")
        print(f"     Std Dev: {dev['stdev']:.2f} dBm (variability)")

    # Show most stable devices
    print(f"\n  Most Stable Devices:")
    stable_devices = [d for d in device_stats if d['count'] >= 5]
    stable_devices.sort(key=lambda x: x['stdev'])
    for i, dev in enumerate(stable_devices[:10], 1):
        mfr_name = MANUFACTURERS.get(dev['mfr_id'], dev['mfr_id'])
        name_display = dev['name'] if dev['name'] else '<unnamed>'
        print(f"\n  {i}. {name_display} ({dev['addr']})")
        print(f"     Manufacturer: {mfr_name}")
        print(f"     Samples: {dev['count']}")
        print(f"     Mean: {dev['mean']:.2f} dBm, Range: {dev['min']} to {dev['max']} dBm")
        print(f"     Std Dev: {dev['stdev']:.2f} dBm (very stable)")
    print()

    # 4. Proximity Classification
    print("=" * 80)
    print("4. DEVICE PROXIMITY CLASSIFICATION")
    print("=" * 80)
    proximity = classify_proximity(records)

    print(f"\n  VERY CLOSE (RSSI > -60 dBm): {len(proximity['nearby'])} devices")
    for dev in proximity['nearby'][:10]:
        mfr_name = MANUFACTURERS.get(dev['mfr_id'], dev['mfr_id'])
        name_display = dev['name'] if dev['name'] else '<unnamed>'
        print(f"    - {name_display}: {dev['best_rssi']} dBm ({mfr_name})")

    print(f"\n  MEDIUM RANGE (-60 to -75 dBm): {len(proximity['medium'])} devices")
    for dev in proximity['medium'][:10]:
        mfr_name = MANUFACTURERS.get(dev['mfr_id'], dev['mfr_id'])
        name_display = dev['name'] if dev['name'] else '<unnamed>'
        print(f"    - {name_display}: {dev['best_rssi']} dBm ({mfr_name})")

    print(f"\n  FAR RANGE (-75 to -85 dBm): {len(proximity['far'])} devices")
    for dev in proximity['far'][:10]:
        mfr_name = MANUFACTURERS.get(dev['mfr_id'], dev['mfr_id'])
        name_display = dev['name'] if dev['name'] else '<unnamed>'
        print(f"    - {name_display}: {dev['best_rssi']} dBm ({mfr_name})")

    print(f"\n  VERY FAR (RSSI < -85 dBm): {len(proximity['very_far'])} devices")
    for dev in proximity['very_far'][:10]:
        mfr_name = MANUFACTURERS.get(dev['mfr_id'], dev['mfr_id'])
        name_display = dev['name'] if dev['name'] else '<unnamed>'
        print(f"    - {name_display}: {dev['best_rssi']} dBm ({mfr_name})")
    print()

    # 5. RSSI by Device Type
    print("=" * 80)
    print("5. RSSI CORRELATION WITH DEVICE TYPE/NAME")
    print("=" * 80)
    by_type = analyze_rssi_by_device_type(records)
    print("\n  Device types sorted by average signal strength:")
    for i, (pattern, stats) in enumerate(by_type.items(), 1):
        print(f"\n  {i}. {pattern}:")
        print(f"     Samples: {stats['count']}")
        print(f"     Mean RSSI: {stats['mean']:.2f} dBm")
        print(f"     Range: {stats['min']} to {stats['max']} dBm")
    print()

    # 6. Temporal Patterns
    print("=" * 80)
    print("6. TIME-BASED RSSI PATTERNS")
    print("=" * 80)
    trends = analyze_temporal_patterns(records)

    print("\n  Devices with Significant Movement (Top 15):")
    for i, trend in enumerate(trends[:15], 1):
        name_display = trend['name'] if trend['name'] else '<unnamed>'
        direction_emoji = "→" if trend['direction'] == 'approaching' else "←" if trend['direction'] == 'receding' else "="
        print(f"\n  {i}. {name_display} ({trend['addr']})")
        print(f"     Samples: {trend['samples']}")
        print(f"     First RSSI: {trend['first_rssi']:.2f} dBm")
        print(f"     Last RSSI:  {trend['last_rssi']:.2f} dBm")
        print(f"     Change: {trend['change']:+.2f} dBm ({trend['direction']}) {direction_emoji}")
    print()

    # 7. Recommendations
    print("=" * 80)
    print("7. RECOMMENDATIONS FOR RSSI-BASED FILTERING")
    print("=" * 80)
    print("""
  PROXIMITY THRESHOLDS:
  - Immediate vicinity (< 1m):   RSSI > -50 dBm
  - Very close (1-3m):            RSSI > -60 dBm  [RECOMMENDED for nearby detection]
  - Close (3-5m):                 RSSI > -70 dBm
  - Medium range (5-10m):         RSSI > -80 dBm
  - Far (10-20m):                 RSSI > -90 dBm
  - Very far/weak signal:         RSSI < -90 dBm  [Consider filtering out]

  FILTERING STRATEGIES:
  1. For proximity detection: Use RSSI > -65 dBm threshold
     - This captures very close devices reliably
     - Reduces false positives from distant devices

  2. For general device discovery: Use RSSI > -85 dBm
     - Balances range vs signal quality
     - Filters out very weak/unreliable signals

  3. For stable tracking: Use devices with Std Dev < 5 dBm
     - Indicates consistent signal (stationary or stable path)
     - More reliable for distance estimation

  4. For mobile device detection: Use devices with Std Dev > 8 dBm
     - High variability suggests movement
     - Useful for tracking approaching/receding devices

  5. Manufacturer-specific considerations:
     - Apple devices: Often show lower RSSI due to privacy randomization
     - Samsung devices: Generally consistent signal patterns
     - Generic/Unknown: Higher variability, less reliable

  6. Time-based filtering:
     - Use moving average over 3-5 samples to smooth noise
     - Track RSSI trends to detect approaching devices
     - Set timeout for devices not seen in >30 seconds

  SIGNAL QUALITY INDICATORS:
  - Excellent: RSSI > -60 dBm AND Std Dev < 3 dBm
  - Good:      RSSI > -70 dBm AND Std Dev < 5 dBm
  - Fair:      RSSI > -80 dBm AND Std Dev < 8 dBm
  - Poor:      RSSI < -80 dBm OR Std Dev > 10 dBm
    """)
    print("=" * 80)

if __name__ == '__main__':
    main()
