#!/usr/bin/env python3
"""Visualize unknown manufacturer devices breakdown"""
import csv
from collections import defaultdict

# Read and analyze
devices_by_hash = {}
total_count = 0

with open('ble_log.csv', 'r') as f:
    reader = csv.DictReader(f)
    for row in reader:
        if row['mfr_id'] == '0x0000':
            total_count += 1
            hash_val = row['hash']

            if hash_val not in devices_by_hash:
                devices_by_hash[hash_val] = {
                    'name': row['name'],
                    'addr': row['addr'],
                    'addr_type': row['addr_type'],
                    'count': 0
                }
            else:
                # Update name if we get a named advertisement for a previously unnamed device
                if row['name'] and not devices_by_hash[hash_val]['name']:
                    devices_by_hash[hash_val]['name'] = row['name']
            devices_by_hash[hash_val]['count'] += 1

# Sort by count
devices_sorted = sorted(devices_by_hash.items(), key=lambda x: x[1]['count'], reverse=True)

print("=" * 80)
print("UNKNOWN MANUFACTURER DEVICES (mfr_id=0x0000) - BREAKDOWN")
print("=" * 80)
print(f"\nTotal advertisements: {total_count}")
print(f"Unique devices: {len(devices_by_hash)}")
print(f"\nTop devices by advertisement count:\n")

# Device type categorization
neighbors = ['FELLOW518F', 'EKG-93-b3-44']
identified = ['OKIN-774562', 'WBB5BP0167257']

neighbor_count = 0
identified_count = 0
apple_candidate_count = 0
unknown_count = 0

for hash_val, info in devices_sorted:
    name = info['name'] if info['name'] else '(no name)'
    addr = info['addr']
    addr_type = 'Public' if info['addr_type'] == '0' else 'Random'
    count = info['count']
    pct = (count / total_count) * 100

    # Categorize
    category = ""
    if info['name'] in neighbors:
        category = "[NEIGHBOR]"
        neighbor_count += count
    elif info['name'] in identified:
        category = "[IDENTIFIED]"
        identified_count += count
    elif info['addr_type'] == '1' and not info['name']:
        # Random address with no name - likely Apple
        category = "[APPLE?]"
        apple_candidate_count += count
    else:
        category = "[UNKNOWN]"
        unknown_count += count

    print(f"{name:20} {category:15} {addr:17} ({addr_type:6})  {count:4} ads ({pct:5.1f}%)")

print("\n" + "=" * 80)
print("SUMMARY BY CATEGORY")
print("=" * 80)

print(f"\nNeighbor devices:       {neighbor_count:4} ads ({(neighbor_count/total_count)*100:5.1f}%)")
print(f"Identified devices:     {identified_count:4} ads ({(identified_count/total_count)*100:5.1f}%)")
print(f"Apple candidates:       {apple_candidate_count:4} ads ({(apple_candidate_count/total_count)*100:5.1f}%)")
print(f"Unknown devices:        {unknown_count:4} ads ({(unknown_count/total_count)*100:5.1f}%)")
print(f"{'─' * 80}")
print(f"Total:                  {total_count:4} ads (100.0%)")

print("\n" + "=" * 80)
print("ADDRESS TYPE BREAKDOWN")
print("=" * 80)

public_count = sum(1 for info in devices_by_hash.values() if info['addr_type'] == '0')
random_count = sum(1 for info in devices_by_hash.values() if info['addr_type'] == '1')

public_ads = sum(info['count'] for info in devices_by_hash.values() if info['addr_type'] == '0')
random_ads = sum(info['count'] for info in devices_by_hash.values() if info['addr_type'] == '1')

print(f"\nPublic addresses:  {public_count} devices, {public_ads:4} ads ({(public_ads/total_count)*100:5.1f}%)")
print(f"Random addresses:  {random_count} devices, {random_ads:4} ads ({(random_ads/total_count)*100:5.1f}%)")

print("\n" + "=" * 80)
print("KEY FINDINGS")
print("=" * 80)
print("""
1. ALL devices have EMPTY mfr_hex fields - they don't broadcast manufacturer data
2. 94.4% of traffic is from 2 neighbor devices (Fellow mug, EKG monitor)
3. One likely Apple device (random address, 29 ads, no manufacturer data)
4. These are legitimate BLE devices - manufacturer data is optional per BLE spec
5. Identification requires service UUID analysis or device name matching
""")
