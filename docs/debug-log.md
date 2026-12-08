# Debug log

## Fixed: silence was not detected
- Problem: the timeout was only checked when the next reading arrived.
  If the client stopped sending, the controller kept its last state.
- Fix: `TimerTimeout` limits `MsgReceive` to 200 ms.
- Check: `silence.csv` with `PAUSE_AT=9` passes.

## Open: `run-all-ipc.sh` can hang
- If the simulator cannot connect, the controller never exits and `wait` blocks.

## Open: one slow round trip (23.6 ms)
- Seen once in QEMU without added load. Cause not confirmed;
  it did not repeat in the next run.