#!/usr/bin/env python3
"""
Detailed hex analysis of Apple Continuity Protocol messages
"""

import csv
from collections import defaultdict

def parse_nearby_info_message(hex_data):
    """Parse type 0x10 Nearby Info message structure"""
    if len(hex_data) < 2:
        return None

    result = {
        'raw': hex_data,
        'type': hex_data[0:2],
    }

    if len(hex_data) >= 4:
        result['length'] = hex_data[2:4]

    if len(hex_data) >= 6:
        result['flags'] = hex_data[4:6]

    if len(hex_data) >= 10:
        result['status'] = hex_data[6:10]

    if len(hex_data) >= 16:
        result['auth_tag'] = hex_data[10:16]

    if len(hex_data) > 16:
        result['payload'] = hex_data[16:]

    return result

def main():
    print("=" * 80)
    print("DETAILED HEX ANALYSIS OF APPLE CONTINUITY MESSAGES")
    print("=" * 80)
    print()

    # Read CSV
    devices = []
    with open('ble_log.csv', 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            if row['mfr_id'] == '0x004C':
                devices.append(row)

    print(f"Analyzing {len(devices)} Apple device messages\n")

    # Group by auth tag
    by_auth_tag = defaultdict(list)

    for device in devices:
        parsed = parse_nearby_info_message(device['mfr_hex'])
        if parsed and 'auth_tag' in parsed:
            by_auth_tag[parsed['auth_tag']].append({
                'parsed': parsed,
                'device': device
            })

    print("=" * 80)
    print("MESSAGE STRUCTURE BREAKDOWN")
    print("=" * 80)
    print()
    print("Nearby Info (0x10) message format:")
    print("  Byte 0:      Message Type (0x10)")
    print("  Byte 1:      Length")
    print("  Byte 2:      Flags")
    print("  Bytes 3-4:   Status (2 bytes)")
    print("  Bytes 5-7:   Auth Tag (3 bytes) - device identifier")
    print("  Bytes 8+:    Payload (varies)")
    print()

    # Show examples from each unique auth tag
    print("=" * 80)
    print("DETAILED EXAMPLES BY AUTH TAG")
    print("=" * 80)
    print()

    # Sort by frequency
    auth_tags_sorted = sorted(by_auth_tag.items(), key=lambda x: len(x[1]), reverse=True)

    for i, (auth_tag, messages) in enumerate(auth_tags_sorted[:10], 1):
        print(f"\n{'-'*80}")
        print(f"Device {i}: Auth Tag 0x{auth_tag.upper()}")
        print(f"{'-'*80}")

        # Get unique MACs
        unique_macs = set(msg['device']['addr'] for msg in messages)
        print(f"Appearances: {len(messages)}")
        print(f"Unique MACs: {len(unique_macs)}")
        print(f"MACs: {', '.join(sorted(unique_macs))}")

        # Show unique message variations
        unique_messages = {}
        for msg in messages:
            hex_key = msg['parsed']['raw']
            if hex_key not in unique_messages:
                unique_messages[hex_key] = {
                    'count': 0,
                    'parsed': msg['parsed'],
                    'first_mac': msg['device']['addr'],
                    'rssi_values': []
                }
            unique_messages[hex_key]['count'] += 1
            unique_messages[hex_key]['rssi_values'].append(int(msg['device']['rssi']))

        print(f"\nUnique message variants: {len(unique_messages)}")

        for j, (hex_data, info) in enumerate(sorted(unique_messages.items(), key=lambda x: x[1]['count'], reverse=True)[:3], 1):
            parsed = info['parsed']
            print(f"\n  Variant {j} (appeared {info['count']} times):")
            print(f"    Full hex: {parsed['raw']}")
            print(f"    Breakdown:")
            print(f"      Type:     0x{parsed['type']} (Nearby Info)")
            print(f"      Length:   0x{parsed.get('length', 'N/A')}")
            print(f"      Flags:    0x{parsed.get('flags', 'N/A')}")
            print(f"      Status:   0x{parsed.get('status', 'N/A')}")
            print(f"      Auth Tag: 0x{parsed.get('auth_tag', 'N/A').upper()} ← Device ID")

            if 'payload' in parsed and parsed['payload']:
                print(f"      Payload:  {parsed['payload']} ({len(parsed['payload'])//2} bytes)")

            avg_rssi = sum(info['rssi_values']) / len(info['rssi_values'])
            print(f"    RSSI: {min(info['rssi_values'])} to {max(info['rssi_values'])} dBm (avg: {avg_rssi:.1f})")
            print(f"    Example MAC: {info['first_mac']}")

    # Analyze payload patterns
    print("\n")
    print("=" * 80)
    print("PAYLOAD PATTERN ANALYSIS")
    print("=" * 80)
    print()

    payload_lengths = defaultdict(int)
    payload_examples = defaultdict(list)

    for device in devices:
        parsed = parse_nearby_info_message(device['mfr_hex'])
        if parsed and 'payload' in parsed:
            payload = parsed['payload']
            payload_len = len(payload) // 2  # Convert hex chars to bytes
            payload_lengths[payload_len] += 1

            if len(payload_examples[payload_len]) < 3:
                payload_examples[payload_len].append({
                    'hex': payload,
                    'full': parsed['raw'],
                    'auth_tag': parsed.get('auth_tag', 'N/A')
                })

    print("Payload length distribution:")
    for length in sorted(payload_lengths.keys()):
        count = payload_lengths[length]
        pct = (count / len(devices)) * 100
        print(f"  {length} bytes: {count} messages ({pct:.1f}%)")

        if length in payload_examples and payload_examples[length]:
            print(f"    Examples:")
            for ex in payload_examples[length][:2]:
                print(f"      {ex['hex']} (auth_tag: 0x{ex['auth_tag']})")

    # Time-based MAC rotation analysis
    print("\n")
    print("=" * 80)
    print("MAC ROTATION TIMING ANALYSIS")
    print("=" * 80)
    print()

    for i, (auth_tag, messages) in enumerate(auth_tags_sorted[:5], 1):
        unique_macs = set(msg['device']['addr'] for msg in messages)

        if len(unique_macs) > 1:
            print(f"\nDevice {i}: Auth Tag 0x{auth_tag.upper()}")

            # Sort by timestamp
            sorted_msgs = sorted(messages, key=lambda x: int(x['device']['timestamp_ms']))

            # Track MAC changes
            mac_timeline = []
            current_mac = None

            for msg in sorted_msgs:
                mac = msg['device']['addr']
                ts = int(msg['device']['timestamp_ms'])

                if mac != current_mac:
                    mac_timeline.append({
                        'mac': mac,
                        'timestamp': ts,
                        'hex': msg['parsed']['raw']
                    })
                    current_mac = mac

            print(f"  MAC rotation events: {len(mac_timeline) - 1}")
            print(f"  Timeline:")

            for j, event in enumerate(mac_timeline):
                ts_sec = event['timestamp'] / 1000
                print(f"    {j+1}. At {ts_sec:.1f}s: MAC {event['mac']}")
                print(f"       Hex: {event['hex']}")

                if j > 0:
                    time_diff = (event['timestamp'] - mac_timeline[j-1]['timestamp']) / 1000
                    print(f"       (Δt = {time_diff:.1f}s from previous MAC)")

    print("\n" + "=" * 80)

if __name__ == '__main__':
    main()
