# Orbisafe-QNX
Distance-based safety controller for robots on QNX 8.0. It decides MOVE / SLOW / STOP
from distance readings, rejects invalid input, and enters SAFE MODE when something is
wrong, until a valid recovery. It detects sensor silence and missed deadlines, and
QNX HAM restarts it if it crashes.

## Features 
- MOVE / SLOW / STOP with 5 cm hysteresis (thresholds 30 and 70 cm)
- Input validation (2 to 400 cm); invalid readings never drive a decision
- SAFE MODE on 200 ms timeout or 3 consecutive deadline misses (5 ms)
- Recovery needs 5 valid readings and an explicit RESET
- Controller and simulator as two processes with native QNX message passing
- HAM restarts the controller if it dies; it comes back in SAFE MODE
- Automated CSV scenarios and a seeded fault generator

## QNX connection
| QNX feature | Where | Used for |
|---|---|---|
| `name_attach`, `MsgReceive`, `MsgReply`, `MsgError` | `src/controller_main.cpp` | Server |
| `name_open`, `MsgSend` | `src/simulator_main.cpp` | Client, reconnects after a restart |
| `_PULSE_CODE_DISCONNECT` | `src/controller_main.cpp` | Controller exits when the client leaves |
| `TimerTimeout` | `src/controller_main.cpp` | Detects 200 ms of silence |
| `slog2_register`, `slog2f` | `src/transition_log.cpp` | State transition log |
| HAM (`ham_attach`, `ham_condition`, `ham_action_restart`) | `src/ham_watch.cpp` | Restarts the controller if it dies |
| `on -p` priorities | `tools/run-priority.sh` | Priority experiment under load |
| `tracelogger` | `docs/trace-messages.txt` | Kernel trace of the message passing |

## Requirements
- QNX SDP 8.0 (non-commercial license), toolchain GCC 12.2.0 (`q++ -Vgcc_ntox86_64`)
- Target: QNX 8.0 x86_64 on QEMU
- Host: Windows 11 x64
- For unit tests on the PC: g++ with C++14
- To regenerate scenarios and plots: Python 3 with matplotlib

## Build and run
Load the SDP environment first (`qnxsdp-env.bat` on Windows), then from the repo root:

```
mkdir build
q++ -Vgcc_ntox86_64 -o build/runner src/runner_main.cpp src/scenario.cpp src/decision.cpp src/validator.cpp src/controller.cpp src/transition_log.cpp -lslog2
q++ -Vgcc_ntox86_64 -o build/controller src/controller_main.cpp src/request_handler.cpp src/decision.cpp src/validator.cpp src/controller.cpp src/transition_log.cpp -lslog2
q++ -Vgcc_ntox86_64 -o build/simulator src/simulator_main.cpp src/scenario.cpp src/decision.cpp src/validator.cpp src/controller.cpp src/transition_log.cpp -lslog2
q++ -Vgcc_ntox86_64 -o build/ham_watch src/ham_watch.cpp -lham
q++ -Vgcc_ntox86_64 -o build/load tools/load.cpp
```

## Run on the target
Copy the binaries, `tools/*.sh` and all CSV files (`scenarios/` and `scenarios/ipc/`)
to `/tmp` on the target. On Windows, `tools\deploy.bat <file>` copies one file.

```
cd /tmp
chmod +x runner controller simulator ham_watch load
sh run-all.sh
sh run-all-ipc.sh
slog2info -b orbisafe
```

`run-all.sh` uses one process. `run-all-ipc.sh` uses two processes and also checks
deadline misses and client silence. Both exit with code 1 if any scenario fails.

### HAM restart

Copy these files from the SDP (`$QNX_TARGET/x86_64/`) to `/tmp` on the target:
`usr/sbin/ham`, `usr/sbin/hamctrl` and `usr/lib/libham.so.2`.

```
cd /tmp
chmod +x ham hamctrl ham_watch controller simulator
export LD_LIBRARY_PATH=/tmp
/tmp/ham -f /tmp/ham.log &
./ham_watch
KILL_AT=10 ./simulator ham_restart.csv
/tmp/hamctrl -stop
slay controller
```

Stop HAM before running `run-all-ipc.sh`. The controller exits when its client
disconnects, so HAM also restarts it at that point.

## PC tests

On Windows, from the repo root:

```
tools\build-pc.bat
tools\run-all.bat
tools\build-tests.bat
test_transitions.exe
g++ -std=c++14 -Isrc tests\test_decision.cpp src\decision.cpp -o test_decision.exe
test_decision.exe
g++ -std=c++14 -Isrc tests\test_validator.cpp src\validator.cpp -o test_validator.exe
test_validator.exe
```

## Results (QEMU)
| Measurement (15 runs, 840 messages) | Median | p95 | Max | Over 5 ms |
|---|---|---|---|---|
| Controller: receive to decision | 0.14 ms | 0.24 ms | 2.54 ms | 0 |
| Simulator: round trip | 0.67 ms | 1.03 ms | 5.34 ms | 1 |

![Latency histogram](results/latency_histogram.png)

Round trip under CPU load (280 messages per case):

| Priority | Median | p95 | Max | Over 5 ms |
|---|---|---|---|---|
| Same as load (15) | 5.02 ms | 11.11 ms | 15.26 ms | 146 |
| 22, FIFO | 0.43 ms | 1.37 ms | 7.28 ms | 5 |

Periodic run of 1000 cycles at 50 ms, two runs: drift 11 ms and 1 ms, worst wake-up
delay 59.1 ms and 29.8 ms.

## Test hooks (testing only)
- `./controller <from> <count>`: delays `<count>` messages by 10 ms, starting at `<from>`
- `PAUSE_AT=<n> ./simulator ...`: 500 ms of silence before message n
- `KILL_AT=<n> ./simulator ...`: kills the controller before message n

## Limitations
- Experimental prototype
- Simulated sensor, tested only on QEMU
- HAM restarts the controller process only, not after a full system failure
- Only state changes are logged; ignored readings and RESET orders leave no trace
- A non-numeric time value in a scenario CSV ends the program

## Repository layout
- `src/` source code
- `tests/` unit tests
- `scenarios/` CSV test scenarios
- `tools/` build, run and analysis scripts
- `docs/` requirements, transition table, message format, debug log
- `results/` latency measurements

## License
MIT
