import statistics
from pathlib import Path

import matplotlib
matplotlib.use("Agg")  # save to file, no window
import matplotlib.pyplot as plt
from matplotlib.ticker import ScalarFormatter

from analyze_latency import DEADLINE_US, percentile_95, read_latencies

FOLDER = Path("results/latency")
SIDES = [("server", "Controller: receive to decision", "#d6457a"),
         ("client", "Simulator: round trip", "#8e5aa8")]


def main():
    data = []
    for prefix, title, color in SIDES:
        files = sorted(FOLDER.glob(prefix + "_*.csv"))
        values = [v for f in files for v in read_latencies(f)]
        if not values:
            raise SystemExit(f"no files {prefix}_*.csv in {FOLDER}")
        data.append((title, color, len(files), values))

    deadline = DEADLINE_US / 1000
    limit = max(deadline, max(max(d[3]) for d in data) / 1000) * 1.08
    bins = [i * limit / 70 for i in range(71)]  # same bars in both panels

    figure, axes = plt.subplots(2, 1, figsize=(10, 7), sharex=True)
    for axis, (title, color, runs, values) in zip(axes, data):
        median = statistics.median(values) / 1000
        p95 = percentile_95(values) / 1000
        worst = max(values) / 1000
        missed = sum(1 for v in values if v > DEADLINE_US)

        print(title)
        print(f"  runs {runs}, messages {len(values)}")
        print(f"  median {median:.2f} ms, p95 {p95:.2f} ms, max {worst:.2f} ms")
        print(f"  over {deadline:.0f} ms: {missed}")

        axis.hist([v / 1000 for v in values], bins=bins, color=color,
                  edgecolor="white", linewidth=0.5)
        axis.set_yscale("log")  # so that rare slow cases stay visible
        axis.set_ylim(0.7, len(values) * 1.5)
        axis.yaxis.set_major_formatter(ScalarFormatter())
        axis.axvline(deadline, color="#c62828", linestyle="--", linewidth=1.5)
        axis.text(deadline, len(values), " 5 ms deadline", color="#c62828",
                  va="top", fontsize=9)
        axis.text(0.55, 0.72,
                  f"median  {median:.2f} ms\np95  {p95:.2f} ms\n"
                  f"max  {worst:.2f} ms\nover deadline  {missed} of {len(values)}",
                  transform=axis.transAxes, va="top", fontsize=10,
                  bbox=dict(boxstyle="round,pad=0.6", facecolor="#fdeef4",
                            edgecolor="none"))
        axis.set_title(title, loc="left", fontweight="bold")
        axis.set_ylabel("messages (log scale)")
        axis.spines[["top", "right"]].set_visible(False)
        axis.grid(axis="y", alpha=0.25)

    axes[-1].set_xlabel("latency (ms)")
    axes[-1].set_xlim(0, limit)
    figure.suptitle(f"Orbisafe latency on QNX 8.0 (QEMU), {data[0][2]} runs",
                    fontsize=14)
    figure.tight_layout()
    figure.savefig("results/latency_histogram.png", dpi=150)
    print("saved results/latency_histogram.png")


if __name__ == "__main__":
    main()