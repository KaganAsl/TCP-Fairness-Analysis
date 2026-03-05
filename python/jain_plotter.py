import sys
import pandas as pd
import matplotlib.pyplot as plt

csv_path = sys.argv[1]
out_path = sys.argv[2] if len(sys.argv) > 2 else None

plt.figure(figsize=(14, 8), dpi=100)

df = pd.read_csv(csv_path)

g = df.groupby("time_s")["rx_mbps_interval"]
sum_x = g.sum()
sum_x2 = g.apply(lambda s: (s * s).sum())
n = g.count()

J = (sum_x * sum_x) / (n * sum_x2)
J_avg = J.mean()

plt.plot(J.index, J.values)
plt.axhline(J_avg, linestyle="--", label=f"average = {J_avg}")

plt.xlabel("time_s")
plt.ylabel("J")
plt.legend()

if out_path:
    plt.savefig(out_path, dpi=300, bbox_inches="tight")
else:
    plt.show()
