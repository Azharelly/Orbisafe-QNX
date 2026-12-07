    #!/bin/sh
    # Usage: sh run-all.sh   (inside the folder with ./runner and the t*.csv files)
failed=0
for f in t*.csv; do
    ./runner "$f" || failed=1
done
if [ "$failed" -eq 1 ]; then
    echo "SOME TESTS FAILED"
    exit 1
fi
echo "ALL TESTS PASSED"
exit 0