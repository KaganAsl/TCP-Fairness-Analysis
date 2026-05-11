# TCP Fairness Analysis

An ns-3 simulation for simulating and comparing TCP congestion control algorithms under various network conditions.

## Requirements

- ns-3 v3.37 (Higher version uses `WestwoodPlus` instead of `Westwood`. If you want to use higher version you should change this from code.)
- Python 3 with `matplotlib` and `pandas` (for plotting only)
- CMake

## Installation

Clone this repository into the `contrib/` directory of your ns-3 installation:

```bash
git clone <repo-url> <ns-3-root>/contrib/<folder-name>
```

Then configure and build ns-3 from the ns-3 root directory:

```bash
./ns3 configure --enable-examples
./ns3 build
```

## Running Simulations

All commands must be run from the **ns-3 root directory**.

### Run directly with ns3

```bash
./ns3 run advanced-network-paper-symmetric_rtt_simulation -- \
  --sim-time=60 \
  --flow-per-cca=1 \
  --mtu=1500 \
  --bdp=2 \
  --access-rate=100Mbps \
  --access-delay=0.5ms \
  --core-rate=50Mbps \
  --core-delay=2.5ms \
  --queue-disc=FifoQueueDisc \
  --file-name=my_result
```

### Available simulations

| Executable name | Description |
|---|---|
| `advanced-network-paper-symmetric_rtt_simulation` | Symmetric RTT |
| `advanced-network-paper-symmetric_rtt_ecn_simulation` | Same topology with ECN support |

Rest of the simulations are only for testing purposes.

### Simulation parameters

| Parameter | Description | Default |
|---|---|---|
| `--sim-time` | Simulation duration in seconds | `10.0` |
| `--flow-per-cca` | Number of flows per CCA | `1` |
| `--mtu` | MTU in bytes | `1500` |
| `--bdp` | Queue size as a multiple of BDP | `1.0` |
| `--access-rate` | Access link rate (e.g. `100Mbps`) | `10Mbps` |
| `--access-delay` | Access link delay (e.g. `0.5ms`) | `1ms` |
| `--core-rate` | Core/bottleneck link rate | `50Mbps` |
| `--core-delay` | Core link delay | `20ms` |
| `--queue-disc` | Queue discipline | `FifoQueueDisc` |
| `--file-name` | Output file name (without extension) | `result` |
| `--ecn` | Enable ECN (ECN simulation only) | `false` |

Supported queue disciplines: `FifoQueueDisc`, `PieQueueDisc`, `FqCoDelQueueDisc`.

### Using the helper scripts

The scripts in `script/` must also be run from the ns-3 root directory.

Run a single simulation with preset parameters:
```bash
bash contrib/advanced_network_paper/script/simulation.sh
```

Run a parameter sweep over queue disciplines and core rate multipliers:
```bash
bash contrib/advanced_network_paper/script/symmetric_rtt_simulation.sh
```

Run the ECN simulation:
```bash
bash contrib/advanced_network_paper/script/ecn_simulation.sh
```

## Plotting Results

After a simulation completes, results are saved as CSV files in `contrib/advanced_network_paper/result/`. Use `plotter.sh` to generate plots:

```bash
bash contrib/advanced_network_paper/script/plotter.sh \
  contrib/advanced_network_paper/result/symmetric/<file-name> \
  <output-directory>
```

This generates the following PNG plots:

- `_cwnd.png` — Congestion window over time
- `_tx.png` — Per-flow throughput over time
- `_total_tx.png` — Total bytes received
- `_jain.png` — Jain's fairness index
- `_util.png` — Link utilization
- `_rtt.png` — Round-trip time over time
- `_retx.png` — Retransmissions over time
- `_drop.png` — Packet drops over time
