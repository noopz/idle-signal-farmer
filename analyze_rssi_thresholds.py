#!/usr/bin/env python3
"""Analyze RSSI distribution from BLE log for antenna upgrade thresholds."""

import csv
from collections import defaultdict

def analyze_rssi_distribution(csv_file):
    """Analyze RSSI values and calculate distribution."""

    rssi_values = []

    # Read CSV
    with open(csv_file, 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            try:
                rssi = int(row['rssi'])
                rssi_values.append(rssi)
            except (ValueError, KeyError):
                continue

    total_count = len(rssi_values)
    print(f"Total signals analyzed: {total_count:,}\n")

    # Define histogram buckets
    buckets = [
        (-40, -50),
        (-50, -60),
        (-60, -70),
        (-70, -80),
        (-80, -90),
        (-90, -100),
        (-100, -110),
    ]

    # Count values in each bucket
    bucket_counts = defaultdict(int)
    for rssi in rssi_values:
        for low, high in buckets:
            if high <= rssi < low:
                bucket_counts[(low, high)] += 1
                break

    # Calculate statistics
    print("=" * 70)
    print("RSSI DISTRIBUTION HISTOGRAM")
    print("=" * 70)
    print(f"{'Range (dBm)':<15} {'Count':<10} {'%':<8} {'Bar':<30}")
    print("-" * 70)

    for low, high in buckets:
        count = bucket_counts[(low, high)]
        percentage = (count / total_count * 100) if total_count > 0 else 0
        bar_length = int(percentage / 2)  # Scale to fit
        bar = '█' * bar_length
        print(f"{high} to {low:<6} {count:<10,} {percentage:>6.2f}%  {bar}")

    print("\n")

    # Calculate cumulative percentages (signals >= threshold)
    thresholds = [-40, -50, -60, -70, -80, -90, -100]

    print("=" * 70)
    print("CUMULATIVE PERCENTAGES (Signals >= Threshold)")
    print("=" * 70)
    print(f"{'Threshold':<15} {'Count >= Threshold':<20} {'Cumulative %':<15}")
    print("-" * 70)

    cumulative_stats = {}
    for threshold in thresholds:
        count_gte = sum(1 for rssi in rssi_values if rssi >= threshold)
        percentage = (count_gte / total_count * 100) if total_count > 0 else 0
        cumulative_stats[threshold] = percentage
        print(f">= {threshold} dBm{'':<6} {count_gte:<20,} {percentage:>6.2f}%")

    print("\n")

    # Calculate recommended antenna upgrade thresholds
    # Goal: Start at 10-20% visibility, progress to 80-90%
    # 8 antenna upgrade levels

    print("=" * 70)
    print("RECOMMENDED ANTENNA UPGRADE THRESHOLDS (8 Levels)")
    print("=" * 70)
    print("Goal: Players start seeing 10-20% of signals, upgrade to 80-90%\n")

    # Define specific thresholds based on cumulative data
    # We want roughly even progression from 10-15% to 85-90%
    thresholds_rssi = [-60, -65, -70, -75, -80, -85, -88, -92]

    print(f"{'Tier':<6} {'Upgrade Name':<25} {'RSSI Threshold':<18} {'Visibility %':<15} {'Range Description':<20}")
    print("-" * 100)

    tier_names = [
        "Squat",
        "Node",
        "Subnet",
        "Mesh",
        "Grid",
        "Nexus",
        "Lattice",
        "Omninet"
    ]

    upgrade_names = [
        "Coat Hanger Dipole",
        "Pringles Cantenna",
        "Yagi Array",
        "Helical Coil",
        "Coffee Can Waveguide",
        "Parabolic Dish",
        "Phased Array",
        "Full Spectrum Net"
    ]

    range_descriptions = [
        "Very close only",
        "Close proximity",
        "Room-scale",
        "Building-scale",
        "Block-scale",
        "District-scale",
        "City-scale",
        "Regional-scale"
    ]

    for i, threshold_rssi in enumerate(thresholds_rssi):
        # Calculate actual percentage at this threshold
        actual_count = sum(1 for rssi in rssi_values if rssi >= threshold_rssi)
        actual_pct = (actual_count / total_count * 100) if total_count > 0 else 0

        tier = tier_names[i]
        upgrade = upgrade_names[i]
        range_desc = range_descriptions[i]

        print(f"{tier:<6} {upgrade:<25} >= {threshold_rssi} dBm{'':<10} {actual_pct:>6.2f}%{'':<8} {range_desc:<20}")

    print("\n")

    # Summary statistics
    print("=" * 70)
    print("SUMMARY STATISTICS")
    print("=" * 70)

    sorted_rssi = sorted(rssi_values)
    min_rssi = min(rssi_values)
    max_rssi = max(rssi_values)
    avg_rssi = sum(rssi_values) / len(rssi_values)
    median_rssi = sorted_rssi[len(sorted_rssi) // 2]

    print(f"Strongest signal:  {max_rssi} dBm")
    print(f"Weakest signal:    {min_rssi} dBm")
    print(f"Average:           {avg_rssi:.1f} dBm")
    print(f"Median:            {median_rssi} dBm")

    # Count very close signals (proximity bonus territory)
    very_close = sum(1 for rssi in rssi_values if rssi >= -40)
    close = sum(1 for rssi in rssi_values if -50 <= rssi < -40)
    nearby = sum(1 for rssi in rssi_values if -60 <= rssi < -50)

    print(f"\nProximity breakdown:")
    print(f"  Very close (>= -40 dBm):  {very_close:,} ({very_close/total_count*100:.2f}%) - 3.0x multiplier")
    print(f"  Close (-50 to -40 dBm):   {close:,} ({close/total_count*100:.2f}%) - 2.5x multiplier")
    print(f"  Nearby (-60 to -50 dBm):  {nearby:,} ({nearby/total_count*100:.2f}%) - 2.0x multiplier")

if __name__ == '__main__':
    analyze_rssi_distribution('ble_log.csv')
