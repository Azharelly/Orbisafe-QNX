#!/bin/sh
failed=0
for f in t*.csv; do
    ./controller > /dev/null &
    sleep 1
    ./simulator "$f" || failed=1
    wait
done
if [ "$failed" -eq 0 ]; then
    echo "ALL TESTS PASSED"
else
    echo "SOME TESTS FAILED"
fi
exit $failed