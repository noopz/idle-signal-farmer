#!/usr/bin/env python3
"""
Analyze the flags field in Apple Continuity Protocol messages
"""

import csv
from collections import defaultdict, Counter

def parse_flags_byte(flags_hex):
    """Parse flags byte into individual bits"""
    flags = int(flags_hex, 16)

    return {
        'raw': flags_hex,
        'decimal': flags,
        'binary': f'{flags:08b}',
        'bit_0': (flags >> 0) & 1,  # LSB
        'bit_1': (flags >> 1) & 1,
        'bit_2': (flags >> 2) & 1,
        'bit_3': (flags >> 3) & 1,
        'bit_4': (flags >> 4) & 1,
        'bit_5': (flags >> 5) & 1,
        'bit_6': (flags >> 6) & 1,
        'bit_7': (flags >> 7) & 1,  # MSB
    }

def main():
    print("=" * 80)
    print("APPLE CONTINUITY PROTOCOL - FLAGS FIELD ANALYSIS")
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

    # Parse all messages
    flag_values = Counter()
    flags_by_auth_tag = defaultdict(list)

    for device in devices:
        mfr_hex = device['mfr_hex']
        if len(mfr_hex) >= 6:
            flags_hex = mfr_hex[4:6]
            auth_tag = mfr_hex[10:16] if len(mfr_hex) >= 16 else 'N/A'

            flag_values[flags_hex] += 1
            flags_by_auth_tag[auth_tag].append({
                'flags': flags_hex,
                'full_hex': mfr_hex,
                'addr': device['addr']
            })

    # Show flag distribution
    print("=" * 80)
    print("FLAGS VALUE DISTRIBUTION")
    print("=" * 80)
    print()

    print(f"Found {len(flag_values)} unique flag values:\n")

    for flags_hex, count in flag_values.most_common():
        pct = (count / len(devices)) * 100
        parsed = parse_flags_byte(flags_hex)

        print(f"0x{flags_hex} (0b{parsed['binary']}, {parsed['decimal']:3d}): {count:3d} messages ({pct:5.1f}%)")

        # Decode likely meaning
        meanings = []
        if parsed['bit_0']:
            meanings.append("WiFi On")
        if parsed['bit_1']:
            meanings.append("WiFi Connected")
        if parsed['bit_2']:
            meanings.append("Activity Level Bit 0")
        if parsed['bit_3']:
            meanings.append("Activity Level Bit 1")
        if parsed['bit_4']:
            meanings.append("Nearby Action")
        if parsed['bit_5']:
            meanings.append("Watch Locked")
        if parsed['bit_6']:
            meanings.append("AutoHotspot")
        if parsed['bit_7']:
            meanings.append("Reserved/Unknown")

        if meanings:
            print(f"     Likely: {', '.join(meanings)}")

    # Analyze flag changes per device
    print("\n")
    print("=" * 80)
    print("FLAG CHANGES BY DEVICE")
    print("=" * 80)
    print()

    for auth_tag, messages in sorted(flags_by_auth_tag.items(), key=lambda x: len(x[1]), reverse=True)[:10]:
        unique_flags = set(msg['flags'] for msg in messages)

        if len(unique_flags) > 1:
            print(f"Auth Tag 0x{auth_tag}: {len(unique_flags)} different flag values")

            for flags_hex in sorted(unique_flags):
                count = sum(1 for msg in messages if msg['flags'] == flags_hex)
                parsed = parse_flags_byte(flags_hex)
                print(f"  0x{flags_hex} (0b{parsed['binary']}): {count} times")

            # Show examples
            print(f"  Examples:")
            for msg in messages[:3]:
                print(f"    {msg['full_hex']} (MAC: {msg['addr']})")
            print()

    # Bit-level analysis
    print("=" * 80)
    print("BIT-LEVEL ANALYSIS")
    print("=" * 80)
    print()

    bit_counts = defaultdict(int)
    total = 0

    for device in devices:
        mfr_hex = device['mfr_hex']
        if len(mfr_hex) >= 6:
            flags_hex = mfr_hex[4:6]
            parsed = parse_flags_byte(flags_hex)

            for i in range(8):
                if parsed[f'bit_{i}']:
                    bit_counts[i] += 1

            total += 1

    print("Bit position frequency (bit 0 = LSB, bit 7 = MSB):\n")

    for i in range(8):
        count = bit_counts[i]
        pct = (count / total) * 100
        bar = '█' * int(pct / 2)
        print(f"Bit {i}: {count:3d}/{total} ({pct:5.1f}%) {bar}")

    # Status field analysis
    print("\n")
    print("=" * 80)
    print("STATUS FIELD ANALYSIS (Bytes 3-4)")
    print("=" * 80)
    print()

    status_values = Counter()

    for device in devices:
        mfr_hex = device['mfr_hex']
        if len(mfr_hex) >= 10:
            status = mfr_hex[6:10]
            status_values[status] += 1

    print(f"Found {len(status_values)} unique status values:\n")

    for status, count in status_values.most_common(15):
        pct = (count / len(devices)) * 100
        status_int = int(status, 16)
        print(f"0x{status} ({status_int:5d}): {count:3d} messages ({pct:5.1f}%)")

    # Combined flags + status analysis
    print("\n")
    print("=" * 80)
    print("COMBINED FLAGS + STATUS PATTERNS")
    print("=" * 80)
    print()

    combined = Counter()

    for device in devices:
        mfr_hex = device['mfr_hex']
        if len(mfr_hex) >= 10:
            flags_status = mfr_hex[4:10]  # Flags (1 byte) + Status (2 bytes)
            combined[flags_status] += 1

    print(f"Found {len(combined)} unique flags+status combinations:\n")
    print("Top 15 combinations:")

    for combo, count in combined.most_common(15):
        pct = (count / len(devices)) * 100
        flags = combo[0:2]
        status = combo[2:6]

        parsed_flags = parse_flags_byte(flags)

        print(f"{combo}: {count:3d} messages ({pct:5.1f}%)")
        print(f"  Flags: 0x{flags} (0b{parsed_flags['binary']}), Status: 0x{status}")

    print("\n" + "=" * 80)

if __name__ == '__main__':
    main()
