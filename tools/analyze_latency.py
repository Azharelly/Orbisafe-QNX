import csv
import math
import sys
import statistics

DEADLINE_US = 5000  #5ms

def read_latencies(path):
    with open(path, newline="") as file:
        return [int(row["latency_us"]) for row in csv.DictReader(file)]

def percentile_95(values):
    ordered = sorted(values)
    position = math.ceil(0.95 * len(ordered))
    return ordered[position - 1]

def main():
    if len(sys.argv) != 2:
        sys.exit("usage: python analyze_latency.py <latency.csv>")

    values = read_latencies(sys.argv[1])
    if not values:
        sys.exit("no measurements in file")

    missed = sum(1 for value in values if value > DEADLINE_US)

    print("count :", len(values))
    print("min   :", min(values), "us")
    print("mean  :", round(sum(values) / len(values)), "us")
    print("median:", statistics.median(values), "us")
    print("max   :", max(values), "us")
    print("p95   :", percentile_95(values), "us")
    print("over", DEADLINE_US, "us:", missed)


if __name__ == "__main__":
    main()