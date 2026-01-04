#!/usr/bin/env python3
"""
Identify the most interesting devices for tracking/gaming purposes
"""

import csv
from collections import defaultdict
import statistics

MANUFACTURERS = {
    '0x004C': 'Apple',
    '0x0075': 'Samsung',
    '0x0000': 'Unknown/Generic',
    '0xFFFF': 'Reserved',
    '0x06E0': 'Google/Alphabet',
}

def analyze_interesting_devices():
    records = []
    with open('ble_log.csv', 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            try:
                row['rssi'] = int(row['rssi'])
                row['timestamp_ms'] = int(row['timestamp_ms'])
                records.append(row)
            except (ValueError, KeyError):
                continue

    # Group by device
    by_device = defaultdict(list)
    for r in records:
        by_device[r['addr']].append(r)

    print("\n" + "=" * 80)
    print("MOST INTERESTING DEVICES FOR PROXIMITY TRACKING")
    print("=" * 80)

    # 1. Best candidates for proximity tracking (close + stable)
    print("\n1. BEST FOR PROXIMITY DETECTION (Close + Stable Signal)")
    print("-" * 80)
    candidates = []
    for addr, device_records in by_device.items():
        if len(device_records) < 10:
            continue

        rssi_vals = [r['rssi'] for r in device_records]
        mean_rssi = statistics.mean(rssi_vals)
        stdev_rssi = statistics.stdev(rssi_vals)
        max_rssi = max(rssi_vals)

        # Good proximity candidates: close and stable
        if mean_rssi > -80 and stdev_rssi < 6:
            name = next((r['name'] for r in device_records if r['name']), '<unnamed>')
            mfr = next((r['mfr_id'] for r in device_records), 'Unknown')

            candidates.append({
                'addr': addr,
                'name': name,
                'mfr': MANUFACTURERS.get(mfr, mfr),
                'samples': len(device_records),
                'mean_rssi': mean_rssi,
                'max_rssi': max_rssi,
                'stdev': stdev_rssi,
                'quality_score': mean_rssi + (100 - stdev_rssi * 10)  # Combined metric
            })

    candidates.sort(key=lambda x: x['quality_score'], reverse=True)

    for i, dev in enumerate(candidates[:10], 1):
        print(f"\n  {i}. {dev['name']} ({dev['addr']})")
        print(f"     Manufacturer: {dev['mfr']}")
        print(f"     Samples: {dev['samples']}, Best RSSI: {dev['max_rssi']} dBm")
        print(f"     Mean: {dev['mean_rssi']:.1f} dBm, Std Dev: {dev['stdev']:.1f} dBm")
        print(f"     Quality Score: {dev['quality_score']:.1f}/100")

    # 2. Most active devices (frequent sightings)
    print("\n\n2. MOST ACTIVE DEVICES (Frequent Beacons)")
    print("-" * 80)
    active_devices = []
    for addr, device_records in by_device.items():
        name = next((r['name'] for r in device_records if r['name']), '<unnamed>')
        mfr = next((r['mfr_id'] for r in device_records), 'Unknown')
        rssi_vals = [r['rssi'] for r in device_records]

        active_devices.append({
            'addr': addr,
            'name': name,
            'mfr': MANUFACTURERS.get(mfr, mfr),
            'samples': len(device_records),
            'mean_rssi': statistics.mean(rssi_vals),
        })

    active_devices.sort(key=lambda x: x['samples'], reverse=True)

    for i, dev in enumerate(active_devices[:10], 1):
        print(f"\n  {i}. {dev['name']} ({dev['addr']})")
        print(f"     Manufacturer: {dev['mfr']}")
        print(f"     Sightings: {dev['samples']}, Mean RSSI: {dev['mean_rssi']:.1f} dBm")

    # 3. Mobile devices (high variability = movement)
    print("\n\n3. POTENTIALLY MOBILE DEVICES (High RSSI Variability)")
    print("-" * 80)
    mobile_devices = []
    for addr, device_records in by_device.items():
        if len(device_records) < 10:
            continue

        name = next((r['name'] for r in device_records if r['name']), '<unnamed>')
        mfr = next((r['mfr_id'] for r in device_records), 'Unknown')
        rssi_vals = [r['rssi'] for r in device_records]

        stdev_rssi = statistics.stdev(rssi_vals)
        if stdev_rssi > 5:  # High variability
            mobile_devices.append({
                'addr': addr,
                'name': name,
                'mfr': MANUFACTURERS.get(mfr, mfr),
                'samples': len(device_records),
                'stdev': stdev_rssi,
                'range': max(rssi_vals) - min(rssi_vals),
                'mean_rssi': statistics.mean(rssi_vals),
            })

    mobile_devices.sort(key=lambda x: x['stdev'], reverse=True)

    for i, dev in enumerate(mobile_devices[:10], 1):
        print(f"\n  {i}. {dev['name']} ({dev['addr']})")
        print(f"     Manufacturer: {dev['mfr']}")
        print(f"     Samples: {dev['samples']}, Mean RSSI: {dev['mean_rssi']:.1f} dBm")
        print(f"     Std Dev: {dev['stdev']:.1f} dBm, Range: {dev['range']} dBm")
        print(f"     Movement pattern: Likely moving/portable device")

    # 4. Stationary beacons (low variability)
    print("\n\n4. STATIONARY BEACONS (Very Stable Signal)")
    print("-" * 80)
    stationary = []
    for addr, device_records in by_device.items():
        if len(device_records) < 10:
            continue

        name = next((r['name'] for r in device_records if r['name']), '<unnamed>')
        mfr = next((r['mfr_id'] for r in device_records), 'Unknown')
        rssi_vals = [r['rssi'] for r in device_records]

        stdev_rssi = statistics.stdev(rssi_vals)
        if stdev_rssi < 3:  # Very stable
            stationary.append({
                'addr': addr,
                'name': name,
                'mfr': MANUFACTURERS.get(mfr, mfr),
                'samples': len(device_records),
                'stdev': stdev_rssi,
                'mean_rssi': statistics.mean(rssi_vals),
            })

    stationary.sort(key=lambda x: x['stdev'])

    for i, dev in enumerate(stationary[:10], 1):
        print(f"\n  {i}. {dev['name']} ({dev['addr']})")
        print(f"     Manufacturer: {dev['mfr']}")
        print(f"     Samples: {dev['samples']}, Mean RSSI: {dev['mean_rssi']:.1f} dBm")
        print(f"     Std Dev: {dev['stdev']:.1f} dBm (very stable)")
        print(f"     Movement pattern: Likely stationary/fixed location")

    # 5. Devices with identifying names (good for user recognition)
    print("\n\n5. DEVICES WITH MEANINGFUL NAMES (Easy to Identify)")
    print("-" * 80)
    named_devices = []
    for addr, device_records in by_device.items():
        name = next((r['name'] for r in device_records if r['name']), '')
        if not name or len(name) < 3:
            continue

        mfr = next((r['mfr_id'] for r in device_records), 'Unknown')
        rssi_vals = [r['rssi'] for r in device_records]

        named_devices.append({
            'addr': addr,
            'name': name,
            'mfr': MANUFACTURERS.get(mfr, mfr),
            'samples': len(device_records),
            'mean_rssi': statistics.mean(rssi_vals),
            'max_rssi': max(rssi_vals),
        })

    named_devices.sort(key=lambda x: x['samples'], reverse=True)

    for i, dev in enumerate(named_devices[:15], 1):
        print(f"\n  {i}. {dev['name']}")
        print(f"     Address: {dev['addr']}")
        print(f"     Manufacturer: {dev['mfr']}")
        print(f"     Samples: {dev['samples']}, Best RSSI: {dev['max_rssi']} dBm")

    print("\n" + "=" * 80)
    print("\nRECOMMENDATIONS FOR POKEMON-STYLE TRACKING:")
    print("-" * 80)
    print("""
  For a Pokemon-style BLE game, consider:

  1. Use PROXIMITY QUALITY devices as "rare spawns"
     - These are close, stable, and detectable
     - Good for triggering encounters when user is nearby

  2. Use MOBILE devices as "roaming Pokemon"
     - High variability indicates movement
     - Creates dynamic gameplay as they appear/disappear

  3. Use STATIONARY beacons as "fixed locations"
     - Gyms, PokeStops, or quest markers
     - Players know they'll always be there

  4. Filter by RSSI thresholds:
     - Immediate encounter: RSSI > -60 dBm (< 3m away)
     - Nearby indicator:    RSSI > -75 dBm (< 10m away)
     - Long range radar:    RSSI > -85 dBm (< 20m away)

  5. Use device NAMES for theming:
     - "FELLOW518F" could be a coffee-themed creature
     - "Bespoke Jet Bot V" could be a robot-type
     - "77\" OLED" could be a tech/electric-type
     - "SHIELD" could be a defensive-type

  6. Track RSSI changes for gameplay:
     - Approaching devices (RSSI increasing) = "it's getting closer!"
     - Receding devices (RSSI decreasing) = "it's running away!"
     - Use this for "tracking" mini-game mechanics
    """)
    print("=" * 80)

if __name__ == '__main__':
    analyze_interesting_devices()
