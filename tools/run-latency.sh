#!/bin/sh
# Usage: sh run-latency.sh   (folder with controller, simulator, t06_oscillate.csv)
rm -f controller.log
i=1
while [ $i -le 15 ]; do
    LATENCY_CSV=server_$i.csv ./controller >> controller.log &
    sleep 1
    ./simulator t06_oscillate.csv --periodic client_$i.csv
    wait
    i=$((i+1))
done