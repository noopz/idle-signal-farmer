#!/usr/bin/env python3
"""
Highlight notable devices from the BLE log for game design inspiration.
"""

import csv
from collections import defaultdict, Counter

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
                    "mfr_hex": row['mfr_hex'][:40] if row['mfr_hex'] else "",
                }

    # Add sighting counts
    for hash_val, device in devices.items():
        device["sightings"] = hash_counts[hash_val]

    # Filter to interesting devices (named or rare)
    interesting = [d for d in devices.values() if d["name"] or d["mfr_name"] != "Apple"]

    # Sort by sightings
    interesting.sort(key=lambda d: d["sightings"], reverse=True)

    print()
    print("╔═══════════════════════════════════════════════════════════════════════════╗")
    print("║                        NOTABLE DEVICES DETECTED                           ║")
    print("╚═══════════════════════════════════════════════════════════════════════════╝")
    print()

    print(f"Total unique devices: {len(devices)}")
    print(f"Named or non-Apple devices: {len(interesting)}")
    print()
    print("─" * 79)
    print()

    # Group by category
    categories = {
        "Medical Devices": [],
        "Smart Home": [],
        "Consumer Electronics": [],
        "Unknown Custom Hardware": [],
        "Microsoft Devices": [],
        "Samsung Devices": [],
        "Other": [],
    }

    for device in interesting:
        name = device["name"].upper()
        mfr = device["mfr_name"]

        if "EKG" in name or "ECG" in name:
            categories["Medical Devices"].append(device)
        elif "SHIELD" in name or "FELLOW" in name:
            categories["Smart Home"].append(device)
        elif any(x in name for x in ["SNOOZ", "EMBER", "PLWF", "OLED"]):
            categories["Consumer Electronics"].append(device)
        elif device["has_custom_uuids"] and not device["name"]:
            categories["Unknown Custom Hardware"].append(device)
        elif mfr == "Microsoft":
            categories["Microsoft Devices"].append(device)
        elif mfr == "Samsung":
            categories["Samsung Devices"].append(device)
        else:
            categories["Other"].append(device)

    for category, devices_list in categories.items():
        if not devices_list:
            continue

        print(f"═══ {category} ═══")
        print()

        for device in devices_list[:10]:  # Top 10 per category
            name = device["name"] if device["name"] else "[Unnamed]"
            mfr = device["mfr_name"]
            sightings = device["sightings"]
            has_custom = "✓" if device["has_custom_uuids"] else " "
            uuid_info = device["svc_uuids"][:30] if device["svc_uuids"] else ""

            print(f"  {has_custom} {name:25s} ({mfr:12s}) {sightings:5,d} sightings")
            if uuid_info:
                print(f"      └─ UUIDs: {uuid_info}")

        print()

    # Highlight the REALLY interesting ones
    print()
    print("╔═══════════════════════════════════════════════════════════════════════════╗")
    print("║                    GAME DESIGN RECOMMENDATIONS                            ║")
    print("╚═══════════════════════════════════════════════════════════════════════════╝")
    print()

    recommendations = [
        {
            "device": "EKG-93-b3-44",
            "reason": "Medical device with 6,187 sightings - clearly from a hospital/clinic",
            "rarity": "Legendary",
            "reward": "30,000 ⟳ + 500 Φ + 60 ⚠ (first discovery)",
            "note": "Could grant permanent 'Medical Scanner' artifact (+5% all rewards)",
        },
        {
            "device": "SHIELD (2 variants)",
            "reason": "Custom hardware with UUID 0x3456 - mysterious!",
            "rarity": "Legendary",
            "reward": "30,000 ⟳ + 500 Φ + 60 ⚠ (first discovery)",
            "note": "Perfect 'hacker find' - unknown manufacturer + custom UUID",
        },
        {
            "device": "FELLOW518F",
            "reason": "Smart home device, 2,332 sightings - very stationary",
            "rarity": "Epic",
            "reward": "12,000 ⟳ + 200 Φ + 20 ⚠ (first discovery)",
            "note": "Example of location-based 'farming' - high repeat value",
        },
        {
            "device": "Ember Ceramic Mug",
            "reason": "Only 4 total sightings - genuinely rare in wild",
            "rarity": "Epic",
            "reward": "12,000 ⟳ + 200 Φ + 20 ⚠ (first discovery)",
            "note": "True rarity - make this a 'collector's item'",
        },
        {
            "device": "77\" OLED (Samsung TV)",
            "reason": "1,319 sightings - clearly a stationary TV",
            "rarity": "Uncommon",
            "reward": "900 ⟳ + 20 Φ (first discovery)",
            "note": "Good example of named consumer device",
        },
    ]

    for i, rec in enumerate(recommendations, 1):
        print(f"{i}. {rec['device']}")
        print(f"   Rarity: {rec['rarity']}")
        print(f"   Reason: {rec['reason']}")
        print(f"   Reward: {rec['reward']}")
        print(f"   Note:   {rec['note']}")
        print()

    print("─" * 79)
    print()
    print("KEY INSIGHTS:")
    print()
    print("  • Location matters - stationary devices (TV, smart home) have very high")
    print("    repeat counts, while mobile devices (phones) are more variable.")
    print()
    print("  • Medical devices (EKG) are EXTREMELY common in specific locations")
    print("    (hospital, clinic) but rare elsewhere - this creates location-based")
    print("    diversity in gameplay.")
    print()
    print("  • Unknown manufacturer + custom UUID = perfect 'legendary' criteria")
    print("    (SHIELD devices are excellent examples)")
    print()
    print("  • Apple dominance (91.9%) means non-Apple devices should feel special")
    print("    even if they're technically 'common' tier (e.g., Microsoft beacons)")
    print()

if __name__ == "__main__":
    main()
