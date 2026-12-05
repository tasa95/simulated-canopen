#!/usr/bin/env bash
# End-to-end smoke test of the example on a (virtual) CAN interface.
#
#   1. start the simulated node (example binary) on CAN_IFACE
#   2. check that it sends its boot-up frame (0x700 + node ID, data 00)
#   3. send the SDO request expected by the example (0x600 + node ID)
#   4. check the SDO response on 0x580 + node ID and the example exit code
#
# Usage: scripts/e2e_smoke.sh [example_binary] [can_iface]
# Requires: an UP CAN interface (see "sudo make vcan-up") and can-utils.
set -euo pipefail

EXAMPLE_BIN="${1:-build/simulated_canopen_example}"
CAN_IFACE="${2:-vcan0}"
NODE_ID=0x10
TIMEOUT_S=15

REQ_ID=$(printf '%03X' $((0x600 + NODE_ID)))
RESP_ID=$(printf '%03X' $((0x580 + NODE_ID)))
BOOT_ID=$(printf '%03X' $((0x700 + NODE_ID)))
SDO_REQUEST="2F00100000000000"
SDO_RESPONSE="60 00 10 00 00 00 00 00"

WORK_DIR=$(mktemp -d)
pids=()
cleanup() {
    for pid in "${pids[@]}"; do kill "$pid" 2>/dev/null || true; done
    rm -rf "$WORK_DIR"
}
trap cleanup EXIT

fail() { echo "E2E FAILED: $*" >&2; exit 1; }

[ -x "$EXAMPLE_BIN" ] || fail "example binary not found: $EXAMPLE_BIN (run 'make' first)"
ip link show "$CAN_IFACE" >/dev/null 2>&1 || fail "CAN interface $CAN_IFACE does not exist (run 'sudo make vcan-up')"

# Record the boot-up frame and the SDO response (one frame each)
timeout "$TIMEOUT_S" candump -n 1 -L "$CAN_IFACE,$BOOT_ID:7FF" > "$WORK_DIR/boot.log" &
pids+=($!)
boot_dump=$!
timeout "$TIMEOUT_S" candump -n 1 -L "$CAN_IFACE,$RESP_ID:7FF" > "$WORK_DIR/resp.log" &
pids+=($!)
resp_dump=$!
sleep 0.5

echo "Starting $EXAMPLE_BIN on $CAN_IFACE"
timeout "$TIMEOUT_S" "$EXAMPLE_BIN" "$CAN_IFACE" > "$WORK_DIR/example.log" 2>&1 &
pids+=($!)
example=$!

wait "$boot_dump" || fail "no boot-up frame on $BOOT_ID"
grep -q "$BOOT_ID#00" "$WORK_DIR/boot.log" || fail "unexpected boot-up frame: $(cat "$WORK_DIR/boot.log")"
echo "OK  boot-up frame:  $(cat "$WORK_DIR/boot.log")"

echo "Sending SDO request $REQ_ID#$SDO_REQUEST"
cansend "$CAN_IFACE" "$REQ_ID#$SDO_REQUEST"

wait "$resp_dump" || fail "no SDO response on $RESP_ID"
grep -q "$RESP_ID#${SDO_RESPONSE// /}" "$WORK_DIR/resp.log" || fail "unexpected SDO response: $(cat "$WORK_DIR/resp.log")"
echo "OK  SDO response:   $(cat "$WORK_DIR/resp.log")"

if ! wait "$example"; then
    cat "$WORK_DIR/example.log" >&2
    fail "example exited with an error"
fi
echo "OK  example exited successfully"
echo "E2E PASSED"
