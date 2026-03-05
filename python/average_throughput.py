import sys
import pandas as pd

csv_path = sys.argv[1]
core_rate = float(sys.argv[2]) if len(sys.argv) > 2 else None
expected_throughput = core_rate / 5
df = pd.read_csv(csv_path)

for flow, g in df.groupby("flow"):
    avg_mbps = g["rx_mbps_interval"].mean()

    if expected_throughput is not None:
        delta = avg_mbps - expected_throughput
        print(f"{flow},{avg_mbps},{delta}")
    else:
        print(f"{flow},{avg_mbps}")
