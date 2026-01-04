#!/usr/bin/env python3
"""
Create visual charts for rarity distribution.
"""

import csv
from collections import defaultdict, Counter
from typing import Dict, Set, Tuple

# Reuse classification logic from analyze_rarity.py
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

STANDARD_UUIDS = {
    "1800", "1801", "1802", "1803", "1804", "1805", "1806", "1807", "1808", "1809",
    "180A", "180D", "180F", "1810", "1811", "1812", "1813", "1814", "1815", "1816",
    "1818", "1819", "181A", "181B", "181C", "181D", "181E", "181F", "1820",
    "FE2C", "FE9F", "FFEE", "FE78",
}

def parse_mfr_id(mfr_str: str) -> int:
    if not mfr_str or mfr_str == "0x":
        return 0xFFFF
    try:
        return int(mfr_str, 16)
    except ValueError:
        return 0xFFFF

def has_custom_uuids(svc_uuids: str) -> bool:
    if not svc_uuids:
        return False
    uuids = svc_uuids.upper().split(",")
    for uuid in uuids:
        uuid = uuid.strip()
        if uuid and uuid not in STANDARD_UUIDS:
            return True
    return False

def classify_rarity(device: Dict) -> Tuple[str, int]:
    mfr_id = device["mfr_id"]
    has_name = bool(device["name"])
    has_custom = device["has_custom_uuids"]

    is_major_mfr = mfr_id in [0x004C, 0x0075]
    is_known_mfr = mfr_id in MANUFACTURERS

    if "EKG" in device["name"].upper():
        return ("Legendary", 5)
    if device["name"] == "SHIELD" and has_custom:
        return ("Legendary", 5)
    if not is_known_mfr and has_custom and has_name:
        return ("Legendary", 5)
    if has_custom and has_name:
        return ("Epic", 4)
    if not is_known_mfr and has_name:
        return ("Epic", 4)
    if has_custom:
        return ("Rare", 3)
    if has_name:
        return ("Uncommon", 2)
    if is_known_mfr and not is_major_mfr:
        return ("Uncommon", 2)
    return ("Common", 1)

def draw_bar(value: int, max_value: int, width: int = 30) -> str:
    """Draw an ASCII bar chart."""
    filled = int((value / max_value) * width) if max_value > 0 else 0
    return "█" * filled + "░" * (width - filled)

def main():
    log_path = "ble_log.csv"

    devices = {}
    hash_counts = Counter()

    with open(log_path, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            hash_val = row['hash']
            if not hash_val:
                continue

            hash_counts[hash_val] += 1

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
                }

    # Classify devices
    rarity_counts = Counter()
    devices_by_rarity = defaultdict(list)

    for hash_val, device in devices.items():
        rarity_name, rarity_score = classify_rarity(device)
        device["rarity"] = rarity_name
        device["sightings"] = hash_counts[hash_val]

        rarity_counts[rarity_name] += 1
        devices_by_rarity[rarity_name].append(device)

    total_unique = len(devices)

    print()
    print("╔═══════════════════════════════════════════════════════════╗")
    print("║         RARITY DISTRIBUTION VISUALIZATION                ║")
    print("╚═══════════════════════════════════════════════════════════╝")
    print()

    # Rarity bar chart
    rarity_order = ["Common", "Uncommon", "Rare", "Epic", "Legendary"]
    max_count = max(rarity_counts.values())

    for rarity in rarity_order:
        count = rarity_counts[rarity]
        pct = (count / total_unique * 100) if total_unique > 0 else 0
        stars = "★" * (rarity_order.index(rarity) + 1) + "☆" * (5 - rarity_order.index(rarity) - 1)
        bar = draw_bar(count, max_count, 40)

        print(f"{stars} {rarity:12s} {bar} {count:3d} ({pct:5.1f}%)")

    print()
    print("─" * 63)
    print()

    # Expected hourly earnings
    print("╔═══════════════════════════════════════════════════════════╗")
    print("║         EXPECTED HOURLY EARNINGS (FIRST HOUR)            ║")
    print("╚═══════════════════════════════════════════════════════════╝")
    print()

    # Assumptions
    devices_per_hour = 50
    new_per_hour = 5

    # Calculate expected distribution
    common_pct = rarity_counts["Common"] / total_unique
    uncommon_pct = rarity_counts["Uncommon"] / total_unique
    rare_pct = rarity_counts["Rare"] / total_unique
    epic_pct = rarity_counts["Epic"] / total_unique
    legendary_pct = rarity_counts["Legendary"] / total_unique

    # Base rewards (adjusted 3x)
    rewards = {
        "Common": {"cycles": 6, "ghosts": 0, "exploits": 0},
        "Uncommon": {"cycles": 45, "ghosts": 1, "exploits": 0},
        "Rare": {"cycles": 150, "ghosts": 3, "exploits": 0},
        "Epic": {"cycles": 600, "ghosts": 10, "exploits": 1},
        "Legendary": {"cycles": 1500, "ghosts": 25, "exploits": 3},
    }

    first_discovery_mult = 20
    repeat_reward_pct = 0.25  # 25% for subsequent sightings

    print(f"Assumptions:")
    print(f"  • Scanning ~{devices_per_hour} devices/hour in busy area")
    print(f"  • ~{new_per_hour} new discoveries/hour")
    print(f"  • ~{devices_per_hour - new_per_hour} repeat sightings/hour")
    print()

    total_cycles = 0
    total_ghosts = 0
    total_exploits = 0

    print("Expected new discoveries (first time bonus = 20x):")
    print()

    for rarity in rarity_order:
        pct = rarity_counts[rarity] / total_unique
        expected_new = new_per_hour * pct
        rew = rewards[rarity]

        cycles_new = expected_new * rew["cycles"] * first_discovery_mult
        ghosts_new = expected_new * rew["ghosts"] * first_discovery_mult
        exploits_new = expected_new * rew["exploits"] * first_discovery_mult

        total_cycles += cycles_new
        total_ghosts += ghosts_new
        total_exploits += exploits_new

        stars = "★" * (rarity_order.index(rarity) + 1) + "☆" * (5 - rarity_order.index(rarity) - 1)
        print(f"  {stars} {rarity:12s}: {expected_new:4.1f} × {rew['cycles']:4d} × 20 = {cycles_new:7.0f} ⟳")

    print()
    print("Expected repeat sightings (25% of base):")
    print()

    repeats = devices_per_hour - new_per_hour

    for rarity in rarity_order:
        pct = rarity_counts[rarity] / total_unique
        expected_repeats = repeats * pct
        rew = rewards[rarity]

        cycles_repeat = expected_repeats * rew["cycles"] * repeat_reward_pct
        ghosts_repeat = expected_repeats * rew["ghosts"] * repeat_reward_pct
        exploits_repeat = expected_repeats * rew["exploits"] * repeat_reward_pct

        total_cycles += cycles_repeat
        total_ghosts += ghosts_repeat
        total_exploits += exploits_repeat

        stars = "★" * (rarity_order.index(rarity) + 1) + "☆" * (5 - rarity_order.index(rarity) - 1)
        print(f"  {stars} {rarity:12s}: {expected_repeats:4.1f} × {rew['cycles']:4d} × 0.25 = {cycles_repeat:6.0f} ⟳")

    print()
    print("─" * 63)
    print()
    print(f"  TOTAL EXPECTED (per hour): {total_cycles:,.0f} ⟳, {total_ghosts:.0f} Φ, {total_exploits:.0f} ⚠")
    print()
    print(f"  Time to Tier 2 (10,000 ⟳): {10000 / total_cycles:.1f} hours")
    print()

    # Legendary spotlight
    print()
    print("╔═══════════════════════════════════════════════════════════╗")
    print("║         LEGENDARY DEVICE SPOTLIGHT                       ║")
    print("╚═══════════════════════════════════════════════════════════╝")
    print()

    legendary_devices = devices_by_rarity["Legendary"]
    for device in sorted(legendary_devices, key=lambda d: d["sightings"], reverse=True):
        name = device["name"] if device["name"] else "[No Name]"
        sightings = device["sightings"]
        mfr = device["mfr_name"]
        has_custom = "✓ Custom UUIDs" if device["has_custom_uuids"] else ""

        print(f"★★★★★ {name}")
        print(f"  Manufacturer: {mfr}")
        print(f"  Sightings: {sightings:,}")
        print(f"  Features: {has_custom}")
        print()

        # Calculate first discovery reward
        rew = rewards["Legendary"]
        cycles = rew["cycles"] * first_discovery_mult
        ghosts = rew["ghosts"] * first_discovery_mult
        exploits = rew["exploits"] * first_discovery_mult

        print(f"  First discovery reward (base):")
        print(f"    {cycles:,} ⟳  +  {ghosts} Φ  +  {exploits} ⚠")
        print()

        # With proximity bonus
        cycles_prox = cycles * 2.5  # Assume -50 dBm (very close)
        ghosts_prox = ghosts * 2.5
        exploits_prox = exploits * 2.5

        print(f"  With proximity bonus (2.5x at -50 dBm):")
        print(f"    {cycles_prox:,.0f} ⟳  +  {ghosts_prox:.0f} Φ  +  {exploits_prox:.0f} ⚠")
        print()
        print("─" * 63)
        print()

if __name__ == "__main__":
    main()
