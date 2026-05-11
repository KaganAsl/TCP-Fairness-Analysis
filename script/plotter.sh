#!/bin/bash

if [ $# -ne 2 ]; then
    echo "Usage: $0 <base_filename>"
    exit 1
fi

BASE_NAME="$1"
SAVE_DIR="$2"

FILE_NAME="${BASE_NAME##*/}"

CWND_FILE="${BASE_NAME}_cwnd.csv"
THROUGHPUT_FILE="${BASE_NAME}_throughput.csv"
RTT_FILE="${BASE_NAME}_rtt.csv"
RETX_FILE="${BASE_NAME}_retx.csv"
DROP_FILE="${BASE_NAME}_drop.csv"
CR=$(echo "${BASE_NAME}" | sed -n 's/.*cr_\([0-9.]*\)Mbps.*/\1/p')

PLOTTER_DIR="contrib/advanced_network_paper/python"

if [ ! -f "$CWND_FILE" ]; then
    echo "Error: $CWND_FILE not found"
    exit 1
fi

if [ ! -f "$THROUGHPUT_FILE" ]; then
    echo "Error: $THROUGHPUT_FILE not found"
    exit 1
fi

if [ ! -f "$RTT_FILE" ]; then
    echo "Error: $RTT_FILE not found"
    exit 1
fi

if [ ! -f "$RETX_FILE" ]; then
    echo "Error: $RETX_FILE not found"
    exit 1
fi

if [ ! -f "$DROP_FILE" ]; then
    echo "Error: $DROP_FILE not found"
    exit 1
fi

python3 "$PLOTTER_DIR/average_throughput.py" "$THROUGHPUT_FILE" "$CR"
python3 "$PLOTTER_DIR/cwnd_plotter.py" "$CWND_FILE" "$SAVE_DIR/${FILE_NAME}_cwnd.png"
python3 "$PLOTTER_DIR/throughput_plotter.py" "$THROUGHPUT_FILE" "$SAVE_DIR/${FILE_NAME}_tx.png"
python3 "$PLOTTER_DIR/total_receive_plotter.py" "$THROUGHPUT_FILE" "$SAVE_DIR/${FILE_NAME}_total_tx.png"
python3 "$PLOTTER_DIR/jain_plotter.py" "$THROUGHPUT_FILE" "$SAVE_DIR/${FILE_NAME}_jain.png"
python3 "$PLOTTER_DIR/util_plotter.py" "$THROUGHPUT_FILE" "$CR" "$SAVE_DIR/${FILE_NAME}_util.png"
python3 "$PLOTTER_DIR/rtt_plotter.py" "$RTT_FILE" "$SAVE_DIR/${FILE_NAME}_rtt.png"
python3 "$PLOTTER_DIR/retx_plotter.py" "$RETX_FILE" "$SAVE_DIR/${FILE_NAME}_retx.png"
python3 "$PLOTTER_DIR/drop_plotter.py" "$DROP_FILE" "$SAVE_DIR/${FILE_NAME}_drop.png"