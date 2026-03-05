import sys
import pandas as pd
import matplotlib.pyplot as plt

csv_path = sys.argv[1]
capacity_mbps = float(sys.argv[2])
out_path = sys.argv[3] if len(sys.argv) > 3 else None

plt.figure(figsize=(14, 8), dpi=100)

df = pd.read_csv(csv_path)

sum_x = df.groupby("time_s")["rx_mbps_interval"].sum()
U = sum_x / capacity_mbps

U_avg = U.mean()
print(f"average_utilization,{U_avg}")

plt.plot(U.index, U.values, label="utilization")
plt.axhline(U_avg, linestyle="--", label=f"average = {U_avg}", color='r', alpha=0.25)

plt.xlabel("time_s")
plt.ylabel("U")
plt.legend()

if out_path:
    plt.savefig(out_path, dpi=300, bbox_inches="tight")
else:
    plt.show()
