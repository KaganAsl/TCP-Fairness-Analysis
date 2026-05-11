#!/usr/bin/env bash
set -e

PROGRAM="./ns3 run advanced-network-paper-symmetric_rtt_ecn_simulation --"

SIM_TIME=10
FLOW=5

FLOW_PER_CCA=1
MTU=1500
BDP_FACTOR=0.1
QUEUE_DISC="FqCoDelQueueDisc"
ECN=true
ACCESS_RATE="10Mbps"
ACCESS_DELAY="5ms"
CORE_RATES_MULTIPLIER=0.1
CORE_RATE_DELAY="25ms"

ACCESS_RATE_VALUE="${ACCESS_RATE%Mbps}"
RATE_UNIT="Mbps"
CORE_RATE_VALUE=$(awk -v a="$ACCESS_RATE_VALUE" -v f="$FLOW" -v fpa="$FLOW_PER_CCA" -v m="$CORE_RATES_MULTIPLIER" 'BEGIN { printf "%.0f", a * f * fpa * m}')
CORE_RATE="${CORE_RATE_VALUE}${RATE_UNIT}"

fileName="time_${SIM_TIME}_fpa_${FLOW_PER_CCA}_mtu_${MTU}_bdp_${BDP_FACTOR}_qdisc_${QUEUE_DISC}_ecn_${ECN}_ar_${ACCESS_RATE}_ad_${ACCESS_DELAY}_cr_${CORE_RATE}_cd_${CORE_RATE_DELAY}"

$PROGRAM --sim-time=$SIM_TIME --flow-per-cca=$FLOW_PER_CCA --mtu=$MTU --bdp=$BDP_FACTOR --access-rate=$ACCESS_RATE --access-delay=$ACCESS_DELAY --core-rate=$CORE_RATE --core-delay=$CORE_RATE_DELAY --queue-disc=$QUEUE_DISC --ecn=$ECN --file-name=$fileName
