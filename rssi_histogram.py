#!/usr/bin/env python3
"""
Create ASCII histogram of RSSI distribution
"""

import csv
from collections import Counter

def create_histogram():
    # Read RSSI values
    rssi_values = []
    with open('ble_log.csv', 'r') as f:
        reader = csv.DictReader(f)
        for row in reader:
            try:
                rssi_values.append(int(row['rssi']))
            except (ValueError, KeyError):
                continue

    # Create bins
    bins = {}
    for rssi in rssi_values:
        # Round to nearest 5
        bin_val = (rssi // 5) * 5
        bins[bin_val] = bins.get(bin_val, 0) + 1

    # Sort bins
    sorted_bins = sorted(bins.items())

    # Print histogram
    print("\n" + "=" * 80)
    print("RSSI DISTRIBUTION HISTOGRAM")
    print("=" * 80)
    print()

    max_count = max(bins.values())
    scale = 60 / max_count  # Scale to fit 60 chars

    for bin_val, count in sorted_bins:
        bar_length = int(count * scale)
        bar = '█' * bar_length
        percentage = (count / len(rssi_values)) * 100
        print(f"  {bin_val:4d} dBm | {bar} {count:4d} ({percentage:5.1f}%)")

    print()
    print(f"  Total samples: {len(rssi_values)}")
    print("=" * 80)

if __name__ == '__main__':
    create_histogram()
