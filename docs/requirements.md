# Requirements and tests

## Requirements

| ID | Requirement | Verified by |
|---|---|---|
| R01 | Classify valid readings as MOVE, SLOW or STOP | T01-T03 |
| R02 | Reject invalid readings | T05, T10 |
| R03 | Enter SAFE MODE on timeout | T04, T13 |
| R04 | Block movement in SAFE MODE | T04, T05 |
| R05 | Recovery needs 5 valid readings and RESET | T07 |
| R06 | Explicit transition table | `test_transitions.cpp` |
| R07 | Hysteresis around thresholds | T06 |
| R08 | Periodic execution at 50 ms | 1000-cycle run |
| R09 | Measure latency | 15 runs |
| R10 | Safe mode after 3 consecutive deadline misses | T08 |
| R11 | Reproducible fault injection | T09, T13 |
| R12 | Log every state transition | All scenarios |
| R13 | One command runs the suite and returns an exit code | `run-all.sh`, `run-all-ipc.sh` |
| R14 | Build and run on QNX 8.0 | All scenarios |
| R17 | Two processes with native QNX messages | T11 |
| R19 | Compare priorities under CPU load | `run-priority.sh` |
| R21 | Log with slogger2 | `slog2info` |
| R22 | HAM restarts the controller | T12 |
| R23 | Kernel trace of message passing | `trace-messages.txt` |

## Tests

| ID | What it checks | Scenario or script | Expected |
|---|---|---|---|
| T01 | Far distance | `t01_move.csv` | MOVE |
| T02 | Near obstacle | `t02_slow.csv` | SLOW |
| T03 | Very close obstacle | `t03_stop.csv` | STOP |
| T04 | No readings | `t04_timeout.csv`, `t04_boundary.csv` | SAFE MODE only past the timeout |
| T05 | Invalid distance | `t05_invalid.csv` | Rejected as INVALID |
| T06 | Readings near a threshold | `t06_oscillate.csv`, `t06_relax.csv` | No flapping |
| T07 | Recovery | `t07_recover.csv`, `t07_no_reset.csv`, `t07_interrupted.csv` | Leaves SAFE MODE only with both conditions |
| T08 | Late processing | `ipc/deadline_t08.csv` | SAFE MODE after 3 misses |
| T09 | Reproducibility | `generate_scenarios.py`, `t09_*.csv` | Same seed, same files |
| T10 | Not a number | `t10_not_number.csv` | INVALID, no crash |
| T11 | One and two processes | `run-all.sh`, `run-all-ipc.sh` | Same decisions |
| T12 | Controller crash | `ipc/ham_restart.csv` | Restarted by HAM |
| T13 | Client stops sending | `ipc/silence.csv` | SAFE MODE |