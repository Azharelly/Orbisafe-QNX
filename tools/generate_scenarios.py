import random
import sys
from pathlib import Path

PERIOD_MS = 50
BAD_VALUES = ["-5", "0", "1", "401", "999", "abc", ""]


class Scenario:
    def __init__(self):
        self.rows = ["time_ms,distance_cm,expected_reading,expected_state"]
        self.time = 0
        # Startup: five valid readings and RESET, still in SAFE_MODE
        for _ in range(5):
            self.add(100, "SAFE_MODE")
        self.rows.append("225,,RESET,SAFE_MODE")

    def add(self, value, state, reading="VALID"):
        self.rows.append(f"{self.time},{value},{reading},{state}")
        self.time += PERIOD_MS

    def lose(self, count):
        self.time += count * PERIOD_MS


def obstacle(rng):
    s = Scenario()
    for low, high, state in [(90, 400, "MOVE"), (40, 65, "SLOW"),
                             (2, 25, "STOP"), (90, 400, "MOVE")]:
        for _ in range(5):
            s.add(rng.randint(low, high), state)
    return s


def oscillation(rng):
    s = Scenario()
    s.add(50, "SLOW")
    for _ in range(15):
        s.add(rng.randint(66, 75), "SLOW")
    s.add(20, "STOP")
    for _ in range(15):
        s.add(rng.randint(26, 35), "STOP")
    return s


def invalid(rng):
    s = Scenario()
    for _ in range(4):
        s.add(rng.randint(90, 400), "MOVE")
        for _ in range(rng.randint(1, 3)):  # short run: ignored
            s.add(rng.choice(BAD_VALUES), "MOVE", "INVALID")
    s.add(rng.randint(90, 400), "MOVE")
    for i in range(5):  # long run: the fifth one is past the timeout
        state = "MOVE" if i < 4 else "SAFE_MODE"
        s.add(rng.choice(BAD_VALUES), state, "INVALID")
    return s


def loss(rng):
    s = Scenario()
    for _ in range(5):
        s.add(rng.randint(90, 400), "MOVE")
        s.lose(rng.randint(1, 3))  # up to 200 ms between readings
    s.add(rng.randint(90, 400), "MOVE")
    s.lose(rng.randint(5, 10))  # long silence
    s.add(rng.randint(90, 400), "SAFE_MODE")
    return s

def long_run(rng):
    s = Scenario()
    for _ in range(1000):
        s.add(rng.randint(90, 400), "MOVE")
    return s

def main():
    if len(sys.argv) != 3:
        sys.exit("usage: python generate_scenarios.py <seed> <folder>")
    seed = int(sys.argv[1])
    folder = Path(sys.argv[2])
    folder.mkdir(parents=True, exist_ok=True)

    builds = [(obstacle, "t09"), (oscillation, "t09"), (invalid, "t09"), (loss, "t09"), (long_run, "r08")]
    for build, prefix in builds:
        rng = random.Random(f"{seed}-{build.__name__}")
        path = folder / f"{prefix}_{build.__name__}.csv"
        path.write_text("\n".join(build(rng).rows) + "\n", newline="\n")
        print("written", path)


if __name__ == "__main__":
    main()