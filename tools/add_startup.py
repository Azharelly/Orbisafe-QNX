"""One-off helper: make every scenario start like the real controller.

The controller starts in SAFE_MODE. To leave it, a scenario needs 5 valid
readings and a RESET. This script adds that startup sequence at the top of
every scenarios/*.csv and shifts the original rows by OFFSET ms.
Run it once, from the repo root:  python tools/add_startup.py
"""
import pathlib

OFFSET = 250
PREFIX = [
    "0,100,VALID,SAFE_MODE",
    "50,100,VALID,SAFE_MODE",
    "100,100,VALID,SAFE_MODE",
    "150,100,VALID,SAFE_MODE",
    "200,100,VALID,SAFE_MODE",
    "225,,RESET,SAFE_MODE",
]

for path in sorted(pathlib.Path("scenarios").glob("*.csv")):
    lines = path.read_text().splitlines()
    header, rows = lines[0], lines[1:]
    if rows and rows[0] == PREFIX[0]:
        print("skip (already done):", path.name)
        continue
    out = [header] + PREFIX
    for row in rows:
        time_ms, rest = row.split(",", 1)
        out.append(str(int(time_ms) + OFFSET) + "," + rest)
    path.write_text("\n".join(out) + "\n")
    print("updated:", path.name)