#!/bin/sh
failed=0
pid=0
start_controller() {
    ./controller "$@" > /dev/null &
    pid=$!
    sleep 1
}
stop_controller() {
    kill $pid 2>/dev/null
    wait $pid 2>/dev/null
}
for f in t*.csv; do
    start_controller
    ./simulator "$f" || failed=1
    stop_controller
done

start_controller 8 3
./simulator deadline_t08.csv --periodic || failed=1
stop_controller

start_controller
PAUSE_AT=9 ./simulator silence.csv || failed=1
stop_controller

if [ "$failed" -eq 0 ]; then
    echo "ALL TESTS PASSED"
else
    echo "SOME TESTS FAILED"
fi
exit $failed