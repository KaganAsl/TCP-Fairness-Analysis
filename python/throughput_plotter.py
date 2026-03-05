import sys
import pandas as pd
import matplotlib.pyplot as plt

csv_path = sys.argv[1]
out_path = sys.argv[2] if len(sys.argv) > 2 else None

plt.figure(figsize=(14, 8), dpi=100)

df = pd.read_csv(csv_path)

for flow, g in df.groupby("flow"):
    plt.plot(g["time_s"], g["rx_mbps_interval"], label=flow)

plt.xlabel("time_s")
plt.ylabel("rx_mbps_interval")
plt.legend()

if out_path:
    plt.savefig(out_path, dpi=300, bbox_inches="tight")
else:
    plt.show()
