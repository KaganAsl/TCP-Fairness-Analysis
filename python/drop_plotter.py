import sys
import pandas as pd
import matplotlib.pyplot as plt

csv_path = sys.argv[1]
out_path = sys.argv[2] if len(sys.argv) > 2 else None

fig, (ax1, ax2) = plt.subplots(2, 1, figsize=(14, 10), dpi=100)

df = pd.read_csv(csv_path)

for queue, g in df.groupby("queue"):
    ax1.plot(g["time_s"], g["drop_count"], label=f"{queue} (packets)", alpha=0.8)
    ax2.plot(g["time_s"], g["drop_bytes"] / 1024, label=f"{queue} (KB)", alpha=0.8)

ax1.set_xlabel("Time (s)")
ax1.set_ylabel("Cumulative Dropped Packets")
ax1.set_title("Queue Drops over Time (Packets)")
ax1.legend()
ax1.grid(True, alpha=0.3)

ax2.set_xlabel("Time (s)")
ax2.set_ylabel("Cumulative Dropped (KB)")
ax2.set_title("Queue Drops over Time (Bytes)")
ax2.legend()
ax2.grid(True, alpha=0.3)

plt.tight_layout()

if out_path:
    plt.savefig(out_path, dpi=300, bbox_inches="tight")
else:
    plt.show()
