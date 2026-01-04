#!/usr/bin/env python3
"""
Analyze BLE fingerprinting quality from ble_log.csv
"""

import csv
from collections import defaultdict
from typing import Dict, Set, List, Tuple

def analyze_fingerprints(csv_file: str):
    # Data structures for analysis
    mac_to_hashes = defaultdict(set)  # MAC -> set of hashes seen
    mac_to_names = defaultdict(set)   # MAC -> set of names seen
    hash_to_macs = defaultdict(set)   # hash -> set of MACs seen
    hash_to_names = defaultdict(set)  # hash -> set of names seen
    name_to_hashes = defaultdict(set) # name -> set of hashes seen
    name_to_macs = defaultdict(set)   # name -> set of MACs seen

    # Track all records for each MAC
    mac_records = defaultdict(list)

    total_records = 0
    records_with_name = 0
    records_with_hash = 0

    # Read the CSV
    with open(csv_file, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            total_records += 1

            mac = row['addr']
            name = row['name'].strip() if row['name'] else None
            hash_val = row['hash'].strip() if row['hash'] else None

            if name:
                records_with_name += 1
            if hash_val:
                records_with_hash += 1

            # Track MAC -> hash mapping
            if hash_val:
                mac_to_hashes[mac].add(hash_val)
                hash_to_macs[hash_val].add(mac)

            # Track MAC -> name mapping
            if name:
                mac_to_names[mac].add(name)
                name_to_macs[name].add(mac)

            # Track hash -> name mapping
            if hash_val and name:
                hash_to_names[hash_val].add(name)
                name_to_hashes[name].add(hash_val)

            # Store full record
            mac_records[mac].append({
                'timestamp': row['timestamp_ms'],
                'name': name,
                'hash': hash_val,
                'rssi': row['rssi'],
                'mfr_id': row['mfr_id']
            })

    print("=" * 80)
    print("BLE FINGERPRINTING QUALITY ANALYSIS")
    print("=" * 80)
    print(f"\nTotal records: {total_records}")
    print(f"Records with name: {records_with_name}")
    print(f"Records with hash: {records_with_hash}")
    print(f"Unique MAC addresses: {len(mac_to_hashes)}")
    print(f"Unique hashes: {len(hash_to_macs)}")
    print(f"Unique names: {len(name_to_hashes)}")

    print("\n" + "=" * 80)
    print("1. HASH STABILITY - Same devices should have same hash")
    print("=" * 80)

    # Find MACs with multiple hashes (instability)
    unstable_macs = [(mac, hashes) for mac, hashes in mac_to_hashes.items() if len(hashes) > 1]
    unstable_macs.sort(key=lambda x: len(x[1]), reverse=True)

    print(f"\nMACs with multiple hashes: {len(unstable_macs)}/{len(mac_to_hashes)}")

    if unstable_macs:
        print("\nMost unstable devices (by MAC):")
        for mac, hashes in unstable_macs[:10]:
            names = mac_to_names.get(mac, set())
            name_str = f" (names: {', '.join(names)})" if names else " (no name)"
            print(f"  {mac}{name_str}")
            print(f"    {len(hashes)} different hashes: {', '.join(list(hashes)[:3])}...")

            # Show sample records
            records = mac_records[mac]
            print(f"    Sample of {len(records)} records:")
            for i, rec in enumerate(records[:5]):
                print(f"      [{i+1}] t={rec['timestamp']:>10}, name='{rec['name'] or '(none)':20}', hash={rec['hash']}")

    print("\n" + "=" * 80)
    print("2. HASH COLLISIONS - Different devices should have different hashes")
    print("=" * 80)

    # Find hashes shared by multiple MACs (collisions)
    collision_hashes = [(h, macs) for h, macs in hash_to_macs.items() if len(macs) > 1]
    collision_hashes.sort(key=lambda x: len(x[1]), reverse=True)

    print(f"\nHashes shared by multiple MACs: {len(collision_hashes)}/{len(hash_to_macs)}")

    if collision_hashes:
        print("\nWorst hash collisions:")
        for hash_val, macs in collision_hashes[:10]:
            names = hash_to_names.get(hash_val, set())
            print(f"\n  Hash {hash_val}:")
            print(f"    Used by {len(macs)} different MACs")
            print(f"    Names seen: {', '.join(names) if names else '(none)'}")
            print(f"    MACs: {', '.join(list(macs)[:5])}...")

    print("\n" + "=" * 80)
    print("3. NAMED DEVICE CONSISTENCY - Each named device should have consistent hash")
    print("=" * 80)

    # Check each named device for hash consistency
    inconsistent_names = [(name, hashes) for name, hashes in name_to_hashes.items() if len(hashes) > 1]
    inconsistent_names.sort(key=lambda x: len(x[1]), reverse=True)

    print(f"\nNamed devices with multiple hashes: {len(inconsistent_names)}/{len(name_to_hashes)}")

    if inconsistent_names:
        print("\nInconsistent named devices:")
        for name, hashes in inconsistent_names:
            macs = name_to_macs.get(name, set())
            print(f"\n  '{name}':")
            print(f"    {len(hashes)} different hashes")
            print(f"    {len(macs)} different MACs: {', '.join(list(macs)[:3])}...")
            print(f"    Hashes: {', '.join(list(hashes))}")

            # Show records for this name
            for mac in list(macs)[:3]:
                records = [r for r in mac_records[mac] if r['name'] == name]
                if records:
                    print(f"    MAC {mac}: {len(records)} records")
                    for i, rec in enumerate(records[:2]):
                        print(f"      [{i+1}] hash={rec['hash']}")
    else:
        print("\n✓ All named devices have consistent hashes!")

    print("\n" + "=" * 80)
    print("4. DUPLICATE DEVICES - Same physical device with different hashes")
    print("=" * 80)

    # Devices with same name but multiple MACs could be duplicates
    duplicate_candidates = [(name, macs) for name, macs in name_to_macs.items() if len(macs) > 1]
    duplicate_candidates.sort(key=lambda x: len(x[1]), reverse=True)

    print(f"\nNamed devices appearing with multiple MACs: {len(duplicate_candidates)}")

    if duplicate_candidates:
        print("\nPotential duplicates (same name, different MACs):")
        for name, macs in duplicate_candidates[:10]:
            hashes = name_to_hashes.get(name, set())
            print(f"\n  '{name}':")
            print(f"    Appears on {len(macs)} different MACs")
            print(f"    Uses {len(hashes)} different hash(es): {', '.join(hashes)}")
            for mac in list(macs)[:5]:
                records = [r for r in mac_records[mac] if r['name'] == name]
                hash_counts = defaultdict(int)
                for r in records:
                    if r['hash']:
                        hash_counts[r['hash']] += 1
                print(f"    MAC {mac}: {len(records)} records, hashes: {dict(hash_counts)}")

    print("\n" + "=" * 80)
    print("5. HASH AMBIGUITY - Same hash with different names")
    print("=" * 80)

    # Find hashes that map to multiple different names
    ambiguous_hashes = [(h, names) for h, names in hash_to_names.items() if len(names) > 1]
    ambiguous_hashes.sort(key=lambda x: len(x[1]), reverse=True)

    print(f"\nHashes with multiple names: {len(ambiguous_hashes)}/{len(hash_to_names)}")

    if ambiguous_hashes:
        print("\nAmbiguous hashes:")
        for hash_val, names in ambiguous_hashes[:10]:
            macs = hash_to_macs.get(hash_val, set())
            print(f"\n  Hash {hash_val}:")
            print(f"    {len(names)} different names: {', '.join(names)}")
            print(f"    {len(macs)} different MACs: {', '.join(list(macs)[:3])}...")

    print("\n" + "=" * 80)
    print("6. FINGERPRINT QUALITY SCORE")
    print("=" * 80)

    # Calculate quality metrics
    stable_macs = len([m for m in mac_to_hashes.values() if len(m) == 1])
    stability_score = (stable_macs / len(mac_to_hashes) * 100) if mac_to_hashes else 0

    collision_free_hashes = len([h for h in hash_to_macs.values() if len(h) == 1])
    uniqueness_score = (collision_free_hashes / len(hash_to_macs) * 100) if hash_to_macs else 0

    consistent_names = len([n for n in name_to_hashes.values() if len(n) == 1])
    consistency_score = (consistent_names / len(name_to_hashes) * 100) if name_to_hashes else 0

    unambiguous_hashes = len([h for h in hash_to_names.values() if len(h) == 1])
    clarity_score = (unambiguous_hashes / len(hash_to_names) * 100) if hash_to_names else 0

    overall_score = (stability_score + uniqueness_score + consistency_score + clarity_score) / 4

    print(f"\nStability Score: {stability_score:.1f}%")
    print(f"  ({stable_macs}/{len(mac_to_hashes)} MACs have consistent hash)")

    print(f"\nUniqueness Score: {uniqueness_score:.1f}%")
    print(f"  ({collision_free_hashes}/{len(hash_to_macs)} hashes are collision-free)")

    print(f"\nConsistency Score: {consistency_score:.1f}%")
    print(f"  ({consistent_names}/{len(name_to_hashes)} named devices have consistent hash)")

    print(f"\nClarity Score: {clarity_score:.1f}%")
    print(f"  ({unambiguous_hashes}/{len(hash_to_names)} hashes map to single name)")

    print(f"\n{'─' * 40}")
    print(f"OVERALL QUALITY SCORE: {overall_score:.1f}%")
    print(f"{'─' * 40}")

    if overall_score >= 90:
        print("\n✓ EXCELLENT - Fingerprinting is working very well")
    elif overall_score >= 75:
        print("\n⚠ GOOD - Fingerprinting is mostly working, minor issues")
    elif overall_score >= 50:
        print("\n⚠ FAIR - Fingerprinting has significant issues")
    else:
        print("\n✗ POOR - Fingerprinting algorithm needs major improvements")

    print("\n" + "=" * 80)
    print("SUMMARY OF ISSUES")
    print("=" * 80)

    issues = []

    if unstable_macs:
        issues.append(f"- {len(unstable_macs)} MACs have unstable hashes (same device, different fingerprints)")

    if collision_hashes:
        issues.append(f"- {len(collision_hashes)} hash collisions (different devices, same fingerprint)")

    if inconsistent_names:
        issues.append(f"- {len(inconsistent_names)} named devices have inconsistent hashes")

    if ambiguous_hashes:
        issues.append(f"- {len(ambiguous_hashes)} hashes map to multiple device names")

    if issues:
        print("\nProblems found:")
        for issue in issues:
            print(issue)
    else:
        print("\n✓ No major issues found!")

    print("\n" + "=" * 80)

if __name__ == "__main__":
    analyze_fingerprints("ble_log.csv")
