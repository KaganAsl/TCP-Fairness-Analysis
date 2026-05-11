import sys
import pandas as pd
import matplotlib.pyplot as plt

csv_path = sys.argv[1]
out_path = sys.argv[2] if len(sys.argv) > 2 else None

plt.figure(figsize=(14, 8), dpi=100)

df = pd.read_csv(csv_path)

for flow, g in df.groupby("flow"):
    plt.plot(g["time_s"], g["retx_count"], label=flow, alpha=0.8)

plt.xlabel("Time (s)")
plt.ylabel("Cumulative Retransmissions")
plt.title("TCP Retransmissions over Time")
plt.legend()
plt.grid(True, alpha=0.3)

if out_path:
    plt.savefig(out_path, dpi=300, bbox_inches="tight")
else:
    plt.show()
