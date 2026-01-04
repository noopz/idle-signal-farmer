#!/usr/bin/env python3
"""
Visualize MAC rotation patterns in Apple devices
"""

import csv
from collections import defaultdict

def main():
    print("=" * 80)
    print("MAC ROTATION TIMELINE VISUALIZATION")
    print("=" * 80)
    print()

    # Read CSV
    devices = []
    with open('ble_log.csv', 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            if row['mfr_id'] == '0x004C':
                devices.append(row)

    # Group by auth tag
    by_auth_tag = defaultdict(list)
    for device in devices:
        mfr_hex = device['mfr_hex']
        if len(mfr_hex) >= 16:
            auth_tag = mfr_hex[10:16]
            by_auth_tag[auth_tag].append(device)

    # Find devices with multiple MACs
    multi_mac_devices = []
    for auth_tag, messages in by_auth_tag.items():
        unique_macs = set(msg['addr'] for msg in messages)
        if len(unique_macs) > 1:
            multi_mac_devices.append((auth_tag, messages, unique_macs))

    # Sort by number of unique MACs
    multi_mac_devices.sort(key=lambda x: len(x[2]), reverse=True)

    print(f"Found {len(multi_mac_devices)} devices with MAC rotation\n")

    for auth_tag, messages, unique_macs in multi_mac_devices:
        print("=" * 80)
        print(f"Device Auth Tag: 0x{auth_tag.upper()}")
        print("=" * 80)
        print(f"Unique MACs: {len(unique_macs)}")

        # Assign colors to MACs
        mac_list = sorted(unique_macs)
        mac_colors = {}
        colors = ['█', '▓', '▒', '░']
        for i, mac in enumerate(mac_list):
            mac_colors[mac] = colors[i % len(colors)]
            print(f"  {mac_colors[mac]} = {mac}")

        print()

        # Sort messages by timestamp
        sorted_msgs = sorted(messages, key=lambda x: int(x['timestamp_ms']))

        # Get time range
        start_time = int(sorted_msgs[0]['timestamp_ms'])
        end_time = int(sorted_msgs[-1]['timestamp_ms'])
        duration = end_time - start_time

        print(f"Time range: {start_time}ms to {end_time}ms ({duration/1000:.1f}s)")
        print()

        # Create timeline visualization
        timeline_width = 70
        print("Timeline (each char = 1 message):")
        print()

        # Group messages into time buckets for visualization
        bucket_size = max(1, duration // timeline_width)

        timeline = []
        current_mac = None
        mac_changes = 0

        for msg in sorted_msgs:
            mac = msg['addr']
            if mac != current_mac:
                if current_mac is not None:
                    mac_changes += 1
                current_mac = mac

            timeline.append(mac_colors[mac])

        # Print timeline in chunks
        chunk_size = 70
        for i in range(0, len(timeline), chunk_size):
            chunk = timeline[i:i+chunk_size]
            time_offset = (int(sorted_msgs[i]['timestamp_ms']) - start_time) / 1000
            print(f"{time_offset:6.1f}s: {''.join(chunk)}")

        print()
        print(f"Total MAC changes: {mac_changes}")
        print(f"Messages: {len(messages)}")

        # Show rotation statistics
        rotation_intervals = []
        last_mac = None
        last_time = None

        for msg in sorted_msgs:
            mac = msg['addr']
            time = int(msg['timestamp_ms'])

            if last_mac is not None and mac != last_mac:
                interval = (time - last_time) / 1000
                rotation_intervals.append(interval)

            last_mac = mac
            last_time = time

        if rotation_intervals:
            print(f"\nRotation interval stats:")
            print(f"  Min: {min(rotation_intervals):.1f}s")
            print(f"  Max: {max(rotation_intervals):.1f}s")
            print(f"  Avg: {sum(rotation_intervals)/len(rotation_intervals):.1f}s")

            # Show distribution
            fast = sum(1 for x in rotation_intervals if x < 1)
            medium = sum(1 for x in rotation_intervals if 1 <= x < 10)
            slow = sum(1 for x in rotation_intervals if x >= 10)

            print(f"\n  Fast (<1s): {fast}")
            print(f"  Medium (1-10s): {medium}")
            print(f"  Slow (≥10s): {slow}")

        print()

    # Overall statistics
    print("=" * 80)
    print("OVERALL MAC ROTATION STATISTICS")
    print("=" * 80)
    print()

    total_devices = len(by_auth_tag)
    rotating_devices = len(multi_mac_devices)
    stable_devices = total_devices - rotating_devices

    print(f"Total unique devices: {total_devices}")
    print(f"Devices with MAC rotation: {rotating_devices} ({rotating_devices/total_devices*100:.1f}%)")
    print(f"Devices with stable MACs: {stable_devices} ({stable_devices/total_devices*100:.1f}%)")
    print()

    print("MAC rotation is a privacy feature in iOS/macOS that:")
    print("  • Changes MAC addresses to prevent tracking")
    print("  • Typically rotates every 15 minutes (per Apple documentation)")
    print("  • Can rotate faster during active discovery/pairing")
    print("  • Auth tags (bytes 5-7) remain stable across rotations")
    print()
    print("Key finding: Despite MAC rotation, the auth tag provides a")
    print("persistent identifier for device tracking.")
    print()

if __name__ == '__main__':
    main()
