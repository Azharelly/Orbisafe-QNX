import statistics
from pathlib import Path

from analyze_latency import DEADLINE_US, percentile_95, read_latencies

FOLDER = Path("results/priority")
CASES = [("normal", "same priority as load"), ("high", "priority 22 FIFO")]
SIDES = [("client", "round trip"), ("server", "receive to decision")]


def main():
    for side, side_name in SIDES:
        print(side_name)
        for label, case_name in CASES:
            files = FOLDER.glob(f"prio_{side}_{label}_*.csv")
            values = [v for f in sorted(files) for v in read_latencies(f)]
            if not values:
                raise SystemExit(f"no files for {side} {label}")
            missed = sum(1 for v in values if v > DEADLINE_US)
            print(f"  {case_name:22} n={len(values)} "
                  f"median={statistics.median(values) / 1000:.2f} ms "
                  f"p95={percentile_95(values) / 1000:.2f} ms "
                  f"max={max(values) / 1000:.2f} ms over5ms={missed}")


if __name__ == "__main__":
    main()