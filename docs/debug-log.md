# Debug log

## Fixed: silence was not detected
- Problem: the timeout was only checked when the next reading arrived.
  If the client stopped sending, the controller kept its last state.
- Fix: `TimerTimeout` limits `MsgReceive` to 200 ms.
- Check: `silence.csv` with `PAUSE_AT=9` passes.

## Fixed: `run-all-ipc.sh` could hang
- Problem: if the simulator exits before connecting, the controller never
  gets a disconnect, never exits, and `wait` blocks forever.
- Reproduced with `./simulator no_existe.csv` (the file does not exist).
- Fix: the script saves the controller PID and stops it with `kill` after
  each simulator run.
- Check: 18 of 18 pass on QNX; a broken copy of `t01_move.csv` gives
  `SOME TESTS FAILED` and exit code 1.

## Open: one slow round trip (23.6 ms)
- Seen once in QEMU without added load. Cause not confirmed;
  it did not repeat in the next run.