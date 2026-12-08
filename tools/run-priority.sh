#!/bin/sh
# Usage: on -p 23 sh run-priority.sh   (higher than the load, so it keeps running)
run() {
    prio=$1
    label=$2
    rm -f prio_$label.log
    i=1
    while [ $i -le 5 ]; do
        LATENCY_CSV=prio_server_${label}_$i.csv on -p $prio ./controller >> prio_$label.log &
        sleep 1
        on -p 15 ./load 5 &
        on -p 15 ./load 5 &
        on -p $prio ./simulator t06_oscillate.csv --periodic prio_client_${label}_$i.csv
        wait
        i=$((i+1))
    done
}

echo "--- same priority as the load (15)"
run 15 normal
echo "--- real-time priority (22, SCHED_FIFO)"
run 22f high