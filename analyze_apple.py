#!/usr/bin/env python3
"""
Analyze Apple Continuity Protocol devices from BLE log
"""

import csv
from collections import defaultdict, Counter
from datetime import datetime

# Apple Continuity Protocol message types
CONTINUITY_TYPES = {
    0x00: "Handoff",
    0x01: "Nearby Action",
    0x02: "Nearby Action (Siri)",
    0x05: "AirDrop",
    0x06: "HomeKit",
    0x07: "AirPods/Beats",
    0x08: "AirPlay Target",
    0x09: "AirPlay Source",
    0x0A: "Magic Switch",
    0x0B: "Tethering Target",
    0x0C: "Handoff (legacy)",
    0x0D: "Tethering Source",
    0x0E: "Nearby Info",
    0x0F: "Find My",
    0x10: "Nearby Info",
    0x12: "FindMy",
}

def parse_apple_devices(csv_file):
    """Parse Apple devices from CSV"""
    apple_devices = []

    with open(csv_file, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            if row['mfr_id'] == '0x004C':
                apple_devices.append(row)

    return apple_devices

def analyze_continuity_types(devices):
    """Analyze Continuity Protocol message types"""
    type_counts = Counter()
    type_examples = defaultdict(list)

    for device in devices:
        mfr_hex = device['mfr_hex']
        if len(mfr_hex) >= 2:
            # First byte is message type
            msg_type = int(mfr_hex[0:2], 16)
            type_counts[msg_type] += 1

            # Store example
            if len(type_examples[msg_type]) < 3:
                type_examples[msg_type].append({
                    'hex': mfr_hex,
                    'addr': device['addr'],
                    'rssi': device['rssi']
                })

    return type_counts, type_examples

def analyze_nearby_info_auth_tags(devices):
    """Extract auth tags from type 0x10 Nearby Info messages"""
    auth_tags = defaultdict(list)

    for device in devices:
        mfr_hex = device['mfr_hex']
        if len(mfr_hex) >= 2:
            msg_type = int(mfr_hex[0:2], 16)

            # Type 0x10 = Nearby Info
            if msg_type == 0x10:
                # Auth tag is bytes 5-7 (positions 10-15 in hex string)
                # Format: 10 [1byte len] [1byte flags] [2byte status] [3byte auth_tag] ...
                if len(mfr_hex) >= 16:
                    auth_tag = mfr_hex[10:16]
                    auth_tags[auth_tag].append({
                        'addr': device['addr'],
                        'timestamp': device['timestamp_ms'],
                        'rssi': device['rssi'],
                        'full_hex': mfr_hex
                    })

    return auth_tags

def analyze_mac_rotation(auth_tags):
    """Analyze MAC address rotation patterns"""
    rotation_analysis = []

    for auth_tag, occurrences in auth_tags.items():
        unique_macs = set(occ['addr'] for occ in occurrences)

        if len(unique_macs) > 1:
            # Calculate time span
            timestamps = [int(occ['timestamp']) for occ in occurrences]
            time_span_ms = max(timestamps) - min(timestamps)
            time_span_sec = time_span_ms / 1000

            rotation_analysis.append({
                'auth_tag': auth_tag,
                'unique_macs': len(unique_macs),
                'total_appearances': len(occurrences),
                'time_span_sec': time_span_sec,
                'macs': list(unique_macs),
                'occurrences': occurrences
            })

    # Sort by number of unique MACs
    rotation_analysis.sort(key=lambda x: x['unique_macs'], reverse=True)

    return rotation_analysis

def analyze_airpods(devices):
    """Find AirPods/Beats devices (type 0x07)"""
    airpods = []

    for device in devices:
        mfr_hex = device['mfr_hex']
        if len(mfr_hex) >= 2:
            msg_type = int(mfr_hex[0:2], 16)

            if msg_type == 0x07:
                airpods.append({
                    'addr': device['addr'],
                    'rssi': device['rssi'],
                    'timestamp': device['timestamp_ms'],
                    'full_hex': mfr_hex,
                    'name': device.get('name', '')
                })

    return airpods

def analyze_rssi(devices):
    """Analyze RSSI patterns"""
    rssi_values = [int(device['rssi']) for device in devices if device['rssi']]

    if not rssi_values:
        return None

    rssi_values.sort()

    return {
        'min': min(rssi_values),
        'max': max(rssi_values),
        'mean': sum(rssi_values) / len(rssi_values),
        'median': rssi_values[len(rssi_values) // 2],
        'distribution': {
            'very_strong (-50 or better)': len([r for r in rssi_values if r >= -50]),
            'strong (-70 to -50)': len([r for r in rssi_values if -70 <= r < -50]),
            'moderate (-90 to -70)': len([r for r in rssi_values if -90 <= r < -70]),
            'weak (-100 to -90)': len([r for r in rssi_values if -100 <= r < -90]),
            'very_weak (< -100)': len([r for r in rssi_values if r < -100])
        }
    }

def main():
    print("=" * 80)
    print("APPLE CONTINUITY PROTOCOL ANALYSIS")
    print("=" * 80)
    print()

    devices = parse_apple_devices('ble_log.csv')
    print(f"Total Apple devices (mfr_id=0x004C): {len(devices)}")
    print()

    # 1. Continuity message types
    print("=" * 80)
    print("1. APPLE CONTINUITY MESSAGE TYPES")
    print("=" * 80)
    type_counts, type_examples = analyze_continuity_types(devices)

    for msg_type in sorted(type_counts.keys()):
        type_name = CONTINUITY_TYPES.get(msg_type, f"Unknown (0x{msg_type:02X})")
        count = type_counts[msg_type]
        percentage = (count / len(devices)) * 100

        print(f"\nType 0x{msg_type:02X} - {type_name}: {count} occurrences ({percentage:.1f}%)")

        # Show examples
        for i, example in enumerate(type_examples[msg_type][:2], 1):
            print(f"  Example {i}: {example['hex']}")
            print(f"    MAC: {example['addr']}, RSSI: {example['rssi']} dBm")

    print()

    # 2. Nearby Info auth tags (type 0x10)
    print("=" * 80)
    print("2. NEARBY INFO (0x10) AUTH TAG ANALYSIS")
    print("=" * 80)
    auth_tags = analyze_nearby_info_auth_tags(devices)
    print(f"Total unique auth tags (bytes 5-7): {len(auth_tags)}")
    print()

    # Show most common auth tags
    auth_tag_counts = [(tag, len(occs)) for tag, occs in auth_tags.items()]
    auth_tag_counts.sort(key=lambda x: x[1], reverse=True)

    print("Top 10 most common auth tags:")
    for i, (tag, count) in enumerate(auth_tag_counts[:10], 1):
        unique_macs = len(set(occ['addr'] for occ in auth_tags[tag]))
        print(f"{i:2d}. Auth tag 0x{tag}: {count} appearances, {unique_macs} unique MAC(s)")

    print()

    # 3. MAC rotation patterns
    print("=" * 80)
    print("3. MAC ADDRESS ROTATION PATTERNS")
    print("=" * 80)
    rotation_analysis = analyze_mac_rotation(auth_tags)

    print(f"Auth tags with multiple MAC addresses: {len(rotation_analysis)}")
    print()

    if rotation_analysis:
        print("Top 10 devices by MAC rotation:")
        for i, device in enumerate(rotation_analysis[:10], 1):
            print(f"\n{i}. Auth tag 0x{device['auth_tag']}:")
            print(f"   Unique MACs: {device['unique_macs']}")
            print(f"   Total appearances: {device['total_appearances']}")
            print(f"   Time span: {device['time_span_sec']:.1f} seconds ({device['time_span_sec']/60:.1f} minutes)")

            if device['time_span_sec'] > 0:
                rotation_rate = device['unique_macs'] / (device['time_span_sec'] / 60)
                print(f"   Rotation rate: {rotation_rate:.2f} MACs/minute")

            print(f"   MACs: {', '.join(device['macs'][:5])}")
            if len(device['macs']) > 5:
                print(f"         ... and {len(device['macs']) - 5} more")

            # Show first and last occurrence
            occs = sorted(device['occurrences'], key=lambda x: int(x['timestamp']))
            print(f"   First seen: {occs[0]['addr']} at {occs[0]['timestamp']}ms")
            print(f"   Last seen:  {occs[-1]['addr']} at {occs[-1]['timestamp']}ms")

    print()

    # 4. AirPods/Beats
    print("=" * 80)
    print("4. AIRPODS/BEATS DEVICES (Type 0x07)")
    print("=" * 80)
    airpods = analyze_airpods(devices)
    print(f"Total AirPods/Beats devices found: {len(airpods)}")

    if airpods:
        print("\nAirPods/Beats details:")
        unique_airpods = {}
        for ap in airpods:
            if ap['full_hex'] not in unique_airpods:
                unique_airpods[ap['full_hex']] = []
            unique_airpods[ap['full_hex']].append(ap)

        for i, (hex_data, occurrences) in enumerate(unique_airpods.items(), 1):
            print(f"\n{i}. Device signature: {hex_data}")
            unique_macs = set(occ['addr'] for occ in occurrences)
            print(f"   Appearances: {len(occurrences)}")
            print(f"   Unique MACs: {len(unique_macs)}")
            print(f"   MACs: {', '.join(list(unique_macs)[:3])}")
            print(f"   RSSI range: {min(int(o['rssi']) for o in occurrences)} to {max(int(o['rssi']) for o in occurrences)} dBm")

            # Decode type 0x07 structure
            if len(hex_data) >= 6:
                print(f"   Data breakdown:")
                print(f"     Type: 0x{hex_data[0:2]}")
                print(f"     Length: 0x{hex_data[2:4]}")
                print(f"     Remaining: {hex_data[4:]}")

    print()

    # 5. RSSI analysis
    print("=" * 80)
    print("5. RSSI PATTERNS FOR APPLE DEVICES")
    print("=" * 80)
    rssi_stats = analyze_rssi(devices)

    if rssi_stats:
        print(f"RSSI Statistics:")
        print(f"  Minimum: {rssi_stats['min']} dBm")
        print(f"  Maximum: {rssi_stats['max']} dBm")
        print(f"  Mean: {rssi_stats['mean']:.1f} dBm")
        print(f"  Median: {rssi_stats['median']} dBm")
        print()
        print(f"RSSI Distribution:")
        for category, count in rssi_stats['distribution'].items():
            percentage = (count / len(devices)) * 100
            print(f"  {category}: {count} ({percentage:.1f}%)")

    print()

    # 6. Recommendations
    print("=" * 80)
    print("6. RECOMMENDATIONS FOR APPLE DEVICE FINGERPRINTING")
    print("=" * 80)

    recommendations = []

    # Analyze MAC rotation frequency
    if rotation_analysis:
        avg_rotation = sum(r['unique_macs'] for r in rotation_analysis) / len(rotation_analysis)
        max_rotation = max(r['unique_macs'] for r in rotation_analysis)

        recommendations.append(
            f"MAC ROTATION: Apple devices show significant MAC rotation. "
            f"Average {avg_rotation:.1f} unique MACs per auth tag, "
            f"max {max_rotation} MACs. Use auth tags for device tracking, not MAC addresses."
        )

    # Analyze message type diversity
    if len(type_counts) > 1:
        dominant_type = max(type_counts.items(), key=lambda x: x[1])
        dominant_pct = (dominant_type[1] / len(devices)) * 100
        type_name = CONTINUITY_TYPES.get(dominant_type[0], f"0x{dominant_type[0]:02X}")

        recommendations.append(
            f"MESSAGE TYPES: Type 0x{dominant_type[0]:02X} ({type_name}) dominates at {dominant_pct:.1f}%. "
            f"Found {len(type_counts)} different message types total. "
            f"Device behavior can be inferred from message type patterns."
        )

    # Auth tag analysis
    if auth_tags:
        single_mac_tags = sum(1 for tag, occs in auth_tags.items()
                             if len(set(occ['addr'] for occ in occs)) == 1)
        multi_mac_tags = len(auth_tags) - single_mac_tags

        recommendations.append(
            f"AUTH TAG STABILITY: {single_mac_tags} auth tags used consistent MAC addresses, "
            f"{multi_mac_tags} rotated MACs. Auth tags provide stable device identity "
            f"despite MAC randomization."
        )

    # RSSI patterns
    if rssi_stats:
        strong_devices = rssi_stats['distribution']['very_strong (-50 or better)']
        strong_pct = (strong_devices / len(devices)) * 100

        if strong_pct > 20:
            recommendations.append(
                f"PROXIMITY: {strong_pct:.1f}% of detections are very strong (≥-50 dBm), "
                f"indicating nearby Apple devices. Use RSSI for proximity filtering."
            )

        weak_devices = rssi_stats['distribution']['weak (-100 to -90)'] + \
                      rssi_stats['distribution']['very_weak (< -100)']
        weak_pct = (weak_devices / len(devices)) * 100

        if weak_pct > 20:
            recommendations.append(
                f"DISTANT DEVICES: {weak_pct:.1f}% of detections are weak (<-90 dBm). "
                f"Consider RSSI threshold filtering to focus on nearby devices."
            )

    # AirPods specific
    if airpods:
        airpods_pct = (len(airpods) / len(devices)) * 100
        recommendations.append(
            f"AIRPODS/BEATS: Detected {len(airpods)} AirPods/Beats messages ({airpods_pct:.1f}%). "
            f"Type 0x07 messages contain battery and case status information. "
            f"Parse additional bytes for detailed device state."
        )

    # General recommendations
    recommendations.extend([
        "FINGERPRINTING STRATEGY: Combine multiple signals: (1) Auth tag from type 0x10 messages, "
        "(2) Message type patterns over time, (3) Timing patterns of broadcasts, "
        "(4) RSSI stability/variance.",

        "MAC RANDOMIZATION MITIGATION: Apple rotates MACs frequently (15-minute intervals typical). "
        "Track devices using auth tags, not MAC addresses. Correlate auth tags with "
        "message timing and RSSI patterns.",

        "PRIVACY IMPLICATIONS: Auth tags may be device-unique and persistent. "
        "Verify if auth tags change across reboots or over extended time periods. "
        "Consider ethical implications of long-term tracking.",

        "DECODING IMPROVEMENTS: Parse full Continuity Protocol structure: "
        "(1) Message type, (2) Length, (3) Flags/Status, (4) Auth tag, (5) Payload. "
        "Different message types have different payloads worth analyzing.",

        "TEMPORAL PATTERNS: Analyze broadcast intervals and patterns. Apple devices "
        "adjust broadcast frequency based on activity state. Gaps in broadcasts may "
        "indicate device state changes."
    ])

    for i, rec in enumerate(recommendations, 1):
        print(f"\n{i}. {rec}")

    print()
    print("=" * 80)

if __name__ == '__main__':
    main()
