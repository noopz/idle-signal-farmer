#!/usr/bin/env python3
"""
Analyze BLE log for device rarity classification.
"""

import csv
from collections import defaultdict, Counter
from typing import Dict, Set, Tuple

# Manufacturer ID mapping
MANUFACTURERS = {
    0x004C: "Apple",
    0x0075: "Samsung",
    0x0006: "Microsoft",
    0x00E0: "Google",
    0x001D: "Qualcomm",
    0x0087: "Garmin",
    0x0157: "Huawei",
    0x00D2: "Bose",
    0x038F: "Xiaomi",
    0x0310: "Fitbit",
    0x0499: "Ruuvi",
    0x0059: "Nordic Semiconductor",
    0x0046: "Sony",
}

# Standard/common service UUIDs (simplified)
STANDARD_UUIDS = {
    "1800", "1801", "1802", "1803", "1804", "1805", "1806", "1807", "1808", "1809",
    "180A", "180D", "180F", "1810", "1811", "1812", "1813", "1814", "1815", "1816",
    "1818", "1819", "181A", "181B", "181C", "181D", "181E", "181F", "1820",
    "FE2C", "FE9F", "FFEE", "FE78",  # Common vendor UUIDs
}

def parse_mfr_id(mfr_str: str) -> int:
    """Parse manufacturer ID from string."""
    if not mfr_str or mfr_str == "0x":
        return 0xFFFF
    try:
        return int(mfr_str, 16)
    except ValueError:
        return 0xFFFF

def has_custom_uuids(svc_uuids: str) -> bool:
    """Check if device has custom service UUIDs."""
    if not svc_uuids:
        return False

    uuids = svc_uuids.upper().split(",")
    for uuid in uuids:
        uuid = uuid.strip()
        # Check if it's a custom UUID (not in standard list)
        if uuid and uuid not in STANDARD_UUIDS:
            return True
    return False

def classify_rarity(device: Dict) -> Tuple[str, int]:
    """
    Classify device rarity.

    Returns: (rarity_name, rarity_score)
    """
    mfr_id = device["mfr_id"]
    has_name = bool(device["name"])
    has_custom = device["has_custom_uuids"]
    mfr_name = device["mfr_name"]

    # Major manufacturers (Apple, Samsung)
    is_major_mfr = mfr_id in [0x004C, 0x0075]

    # Known but not major (Google, Microsoft, etc.)
    is_known_mfr = mfr_id in MANUFACTURERS

    # LEGENDARY: Truly unique devices
    # - Medical devices (EKG in name)
    # - Custom hardware (SHIELD, FELLOW with custom UUID)
    # - Unknown manufacturer + custom UUID + name
    if "EKG" in device["name"].upper():
        return ("Legendary", 5)

    if device["name"] == "SHIELD" and has_custom:
        return ("Legendary", 5)

    if not is_known_mfr and has_custom and has_name:
        return ("Legendary", 5)

    # EPIC: Devices with both custom UUIDs AND names, or rare manufacturers
    if has_custom and has_name:
        return ("Epic", 4)

    if not is_known_mfr and has_name:
        return ("Epic", 4)

    # RARE: Devices with custom service UUIDs
    if has_custom:
        return ("Rare", 3)

    # UNCOMMON: Devices with names OR non-major manufacturers
    if has_name:
        return ("Uncommon", 2)

    if is_known_mfr and not is_major_mfr:
        return ("Uncommon", 2)

    # COMMON: Generic Apple/Samsung beacons without names
    return ("Common", 1)

def main():
    log_path = "ble_log.csv"

    # Track unique devices by hash
    devices = {}  # hash -> device info
    hash_counts = Counter()  # How many times each hash appears

    print("📡 Analyzing BLE log...\n")

    with open(log_path, 'r') as f:
        reader = csv.DictReader(f)

        for row in reader:
            hash_val = row['hash']
            if not hash_val:
                continue

            hash_counts[hash_val] += 1

            # Only store first occurrence of each hash
            if hash_val not in devices:
                mfr_id = parse_mfr_id(row['mfr_id'])
                mfr_name = MANUFACTURERS.get(mfr_id, "Unknown")

                devices[hash_val] = {
                    "hash": hash_val,
                    "name": row['name'],
                    "mfr_id": mfr_id,
                    "mfr_name": mfr_name,
                    "svc_uuids": row['svc_uuids'],
                    "has_custom_uuids": has_custom_uuids(row['svc_uuids']),
                    "addr": row['addr'],
                }

    # Classify all unique devices
    rarity_counts = Counter()
    devices_by_rarity = defaultdict(list)

    for hash_val, device in devices.items():
        rarity_name, rarity_score = classify_rarity(device)
        device["rarity"] = rarity_name
        device["rarity_score"] = rarity_score
        device["sightings"] = hash_counts[hash_val]

        rarity_counts[rarity_name] += 1
        devices_by_rarity[rarity_name].append(device)

    # Statistics
    total_unique = len(devices)
    total_advertisements = sum(hash_counts.values())

    print(f"📊 SUMMARY")
    print(f"{'='*60}")
    print(f"Total advertisements: {total_advertisements:,}")
    print(f"Unique devices (by hash): {total_unique:,}")
    print(f"Average sightings per device: {total_advertisements/total_unique:.1f}")
    print()

    # Rarity distribution
    print(f"🌟 RARITY DISTRIBUTION")
    print(f"{'='*60}")

    rarity_order = ["Common", "Uncommon", "Rare", "Epic", "Legendary"]
    for rarity in rarity_order:
        count = rarity_counts[rarity]
        pct = (count / total_unique * 100) if total_unique > 0 else 0
        stars = "★" * (rarity_order.index(rarity) + 1) + "☆" * (5 - rarity_order.index(rarity) - 1)
        print(f"{stars} {rarity:12s}: {count:4d} ({pct:5.1f}%)")

    print()

    # Manufacturer breakdown
    print(f"🏭 MANUFACTURER DISTRIBUTION (Top 10)")
    print(f"{'='*60}")

    mfr_counts = Counter()
    for device in devices.values():
        mfr_counts[device["mfr_name"]] += 1

    for mfr, count in mfr_counts.most_common(10):
        pct = (count / total_unique * 100)
        print(f"{mfr:25s}: {count:4d} ({pct:5.1f}%)")

    print()

    # Sample devices from each rarity tier
    print(f"📋 SAMPLE DEVICES BY RARITY")
    print(f"{'='*60}")

    for rarity in rarity_order:
        devices_in_tier = devices_by_rarity[rarity]
        if not devices_in_tier:
            continue

        stars = "★" * (rarity_order.index(rarity) + 1) + "☆" * (5 - rarity_order.index(rarity) - 1)
        print(f"\n{stars} {rarity.upper()} ({len(devices_in_tier)} devices)")
        print("-" * 60)

        # Show up to 5 examples
        for device in sorted(devices_in_tier, key=lambda d: d["sightings"], reverse=True)[:5]:
            name = device["name"] if device["name"] else "[No Name]"
            sightings = device["sightings"]
            mfr = device["mfr_name"]
            custom = "✓ Custom UUIDs" if device["has_custom_uuids"] else ""

            print(f"  • {name:20s} ({mfr:15s}) - {sightings:4d} sightings {custom}")

    print()

    # Reward recommendations
    print(f"💰 RECOMMENDED REWARD MULTIPLIERS")
    print(f"{'='*60}")

    # Base rewards (Cycles)
    base_rewards = {
        "Common": 2,
        "Uncommon": 15,
        "Rare": 50,
        "Epic": 200,
        "Legendary": 500,
    }

    # Ghost rewards (rare currency)
    ghost_rewards = {
        "Common": 0,
        "Uncommon": 1,
        "Rare": 3,
        "Epic": 10,
        "Legendary": 25,
    }

    # Exploit rewards (very rare currency)
    exploit_rewards = {
        "Common": 0,
        "Uncommon": 0,
        "Rare": 0,
        "Epic": 1,
        "Legendary": 3,
    }

    print("\nBase Cycles (⟳):")
    for rarity in rarity_order:
        stars = "★" * (rarity_order.index(rarity) + 1) + "☆" * (5 - rarity_order.index(rarity) - 1)
        cycles = base_rewards[rarity]
        print(f"  {stars} {rarity:12s}: {cycles:4d} ⟳")

    print("\nGhost Rewards (Φ) - for unique/rare devices:")
    for rarity in rarity_order:
        stars = "★" * (rarity_order.index(rarity) + 1) + "☆" * (5 - rarity_order.index(rarity) - 1)
        ghosts = ghost_rewards[rarity]
        if ghosts > 0:
            print(f"  {stars} {rarity:12s}: {ghosts:4d} Φ")

    print("\nExploit Rewards (⚠) - for devices with custom UUIDs:")
    for rarity in rarity_order:
        stars = "★" * (rarity_order.index(rarity) + 1) + "☆" * (5 - rarity_order.index(rarity) - 1)
        exploits = exploit_rewards[rarity]
        if exploits > 0:
            print(f"  {stars} {rarity:12s}: {exploits:4d} ⚠")

    print()
    print("📝 NOTES:")
    print("-" * 60)
    print("• First discovery bonus: 10x normal reward")
    print("• RSSI proximity multipliers:")
    print("    ≥ -40 dBm: 3.0x (RIGHT NEXT TO IT!)")
    print("    -50 dBm:  2.5x (Very close)")
    print("    -60 dBm:  2.0x (Close)")
    print("    -70 dBm:  1.5x (Nearby)")
    print("    -80 dBm:  1.0x (Normal)")
    print("    < -90 dBm: 0.5x (Weak signal)")
    print()
    print("• Based on analysis of {:,} advertisements".format(total_advertisements))
    print("  from {:,} unique devices".format(total_unique))
    print()

if __name__ == "__main__":
    main()
