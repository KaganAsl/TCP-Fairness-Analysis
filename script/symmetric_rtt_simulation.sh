#!/usr/bin/env bash
set -e

PROGRAM="./ns3 run advanced-network-paper-symmetric_rtt_simulation --"

SIM_TIME=60
FLOW=5

FLOW_PER_CCAS=(1)
MTUS=(1500)
BDP_FACTORS=(2)
QUEUE_DISCS=("FifoQueueDisc" "PieQueueDisc" "FqCoDelQueueDisc")
ACCESS_RATES=("100Mbps")
ACCESS_DELAYS=("0.5ms")
CORE_RATES_MULTIPLIERS=(0.1 0.5)
CORE_RATE_DELAYS=("2.5ms")

for FLOW_PER_CCA in "${FLOW_PER_CCAS[@]}"; do
    for MTU in "${MTUS[@]}"; do
        for BDP_FACTOR in "${BDP_FACTORS[@]}"; do
            for QUEUE_DISC in "${QUEUE_DISCS[@]}"; do
                for ACCESS_RATE in "${ACCESS_RATES[@]}"; do
                    for ACCESS_DELAY in "${ACCESS_DELAYS[@]}"; do
                        for CORE_RATES_MULTIPLIER in "${CORE_RATES_MULTIPLIERS[@]}"; do
                            ACCESS_RATE_VALUE="${ACCESS_RATE%Mbps}"
                            RATE_UNIT="Mbps"
                            CORE_RATE_VALUE=$(awk -v a="$ACCESS_RATE_VALUE" -v f="$FLOW" -v fpa="$FLOW_PER_CCA" -v m="$CORE_RATES_MULTIPLIER" 'BEGIN { printf "%.0f", a * f * fpa * m}')
                            CORE_RATE="${CORE_RATE_VALUE}${RATE_UNIT}"
                            for CORE_RATE_DELAY in "${CORE_RATE_DELAYS[@]}"; do
                                FILE_NAME="time_${SIM_TIME}_fpa_${FLOW_PER_CCA}_mtu_${MTU}_bdp_${BDP_FACTOR}_qdisc_${QUEUE_DISC}_ar_${ACCESS_RATE}_ad_${ACCESS_DELAY}_cr_${CORE_RATE}_cd_${CORE_RATE_DELAY}"
                                $PROGRAM --sim-time=$SIM_TIME --flow-per-cca=$FLOW_PER_CCA --mtu=$MTU --bdp=$BDP_FACTOR --access-rate=$ACCESS_RATE --access-delay=$ACCESS_DELAY --core-rate=$CORE_RATE --core-delay=$CORE_RATE_DELAY --queue-disc=$QUEUE_DISC --file-name=$FILE_NAME
                            done
                        done
                    done
                done
            done
        done
    done
done