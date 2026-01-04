#!/usr/bin/env python3
import csv
from collections import defaultdict

# Read the CSV file
devices_by_hash = {}
devices_by_name = defaultdict(list)
mfr_hex_samples = {}
addr_type_stats = defaultdict(int)
total_count = 0

with open('ble_log.csv', 'r') as f:
    reader = csv.DictReader(f)
    for row in reader:
        if row['mfr_id'] == '0x0000':
            total_count += 1
            hash_val = row['hash']
            name = row['name']
            addr = row['addr']
            mfr_hex = row['mfr_hex']
            addr_type = row['addr_type']

            # Track address type
            addr_type_stats[addr_type] += 1

            # Store unique devices by hash
            if hash_val not in devices_by_hash:
                devices_by_hash[hash_val] = {
                    'name': name,
                    'addr': addr,
                    'mfr_hex': mfr_hex,
                    'addr_type': addr_type,
                    'count': 0
                }
            devices_by_hash[hash_val]['count'] += 1

            # Group by name
            if name:
                devices_by_name[name].append(hash_val)

            # Store sample mfr_hex values
            if mfr_hex and hash_val not in mfr_hex_samples:
                mfr_hex_samples[hash_val] = mfr_hex

print(f"Total entries with mfr_id=0x0000: {total_count}")
print(f"Total unique devices (by hash): {len(devices_by_hash)}\n")

print("=" * 80)
print("1. ALL UNIQUE DEVICES BY HASH")
print("=" * 80)
for hash_val, info in sorted(devices_by_hash.items(), key=lambda x: x[1]['count'], reverse=True):
    name = info['name'] if info['name'] else '(no name)'
    addr = info['addr']
    mfr_hex = info['mfr_hex'] if info['mfr_hex'] else '(empty)'
    addr_type = info['addr_type']
    count = info['count']
    print(f"\nHash: {hash_val}")
    print(f"  Name: {name}")
    print(f"  MAC: {addr}")
    print(f"  Addr Type: {addr_type}")
    print(f"  MFR Hex: {mfr_hex}")
    print(f"  Occurrences: {count}")

print("\n" + "=" * 80)
print("2. MFR_HEX FIELD ANALYSIS")
print("=" * 80)
empty_count = sum(1 for info in devices_by_hash.values() if not info['mfr_hex'])
with_data_count = sum(1 for info in devices_by_hash.values() if info['mfr_hex'])
print(f"Devices with empty mfr_hex: {empty_count}")
print(f"Devices with mfr_hex data: {with_data_count}")

if mfr_hex_samples:
    print("\nSample mfr_hex values:")
    for hash_val, mfr_hex in list(mfr_hex_samples.items())[:10]:
        name = devices_by_hash[hash_val]['name'] or '(no name)'
        print(f"  {name}: {mfr_hex}")

print("\n" + "=" * 80)
print("3. DEVICES GROUPED BY NAME PATTERNS")
print("=" * 80)
for name in sorted(devices_by_name.keys()):
    unique_hashes = set(devices_by_name[name])
    print(f"\nName: {name}")
    print(f"  Unique devices: {len(unique_hashes)}")
    for hash_val in unique_hashes:
        addr = devices_by_hash[hash_val]['addr']
        count = devices_by_hash[hash_val]['count']
        print(f"    - MAC: {addr}, Occurrences: {count}")

print("\n" + "=" * 80)
print("4. ADDRESS TYPE ANALYSIS")
print("=" * 80)
for addr_type, count in sorted(addr_type_stats.items()):
    percentage = (count / total_count) * 100
    addr_type_name = {
        '0': 'Public',
        '1': 'Random',
    }.get(addr_type, f'Unknown ({addr_type})')
    print(f"Address Type {addr_type} ({addr_type_name}): {count} ({percentage:.1f}%)")

print("\n" + "=" * 80)
print("5. POTENTIAL APPLE DEVICES")
print("=" * 80)
print("(Looking for devices with random addresses, common Apple naming patterns)")
potential_apple = []
for hash_val, info in devices_by_hash.items():
    addr_type = info['addr_type']
    name = info['name']
    addr = info['addr']

    # Apple devices often use:
    # - Random addresses (addr_type=1)
    # - No manufacturer ID but proprietary data
    # - Certain MAC prefixes or patterns

    is_random = addr_type == '1'
    has_name = bool(name)

    # Check for specific known devices (from user note)
    is_neighbor = name in ['FELLOW518F', 'EKG-93-b3-44', 'Ember Ceramic Mug']

    # Check MAC address patterns - Apple often uses locally administered addresses
    # (second hex digit has bit 2 set: 2,3,6,7,A,B,E,F)
    mac_parts = addr.split(':')
    if mac_parts:
        second_char = mac_parts[0][1].upper()
        is_local = second_char in '23679ABEF'
    else:
        is_local = False

    if is_random and not is_neighbor:
        potential_apple.append({
            'hash': hash_val,
            'name': name or '(no name)',
            'addr': addr,
            'is_local': is_local,
            'count': info['count']
        })

print(f"Found {len(potential_apple)} potential Apple devices (random address, not known neighbors):")
for device in sorted(potential_apple, key=lambda x: x['count'], reverse=True):
    print(f"\n  {device['name']}")
    print(f"    MAC: {device['addr']} (Local admin: {device['is_local']})")
    print(f"    Hash: {device['hash']}")
    print(f"    Occurrences: {device['count']}")

print("\n" + "=" * 80)
print("6. NEIGHBOR DEVICES IDENTIFICATION")
print("=" * 80)
neighbor_names = ['FELLOW518F', 'EKG-93-b3-44', 'Ember Ceramic Mug']
for name in neighbor_names:
    if name in devices_by_name:
        print(f"\n{name}:")
        for hash_val in devices_by_name[name]:
            info = devices_by_hash[hash_val]
            print(f"  MAC: {info['addr']}")
            print(f"  Addr Type: {info['addr_type']} ({'Public' if info['addr_type']=='0' else 'Random'})")
            print(f"  MFR Hex: {info['mfr_hex'] if info['mfr_hex'] else '(empty)'}")
            print(f"  Occurrences: {info['count']}")
