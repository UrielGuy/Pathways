#!/usr/bin/env python3
"""
SCS Servo ID Assigner

Continuously polls for a servo with WATCH_ID on the configured port.
When found, assigns the next incremental ID, reads it back to confirm,
then prints the result and advances the counter.
"""

import argparse
import time
import sys

try:
    from scservo_sdk import PortHandler, protocol_packet_handler
    from scservo_sdk.scservo_def import COMM_SUCCESS
except ImportError:
    sys.exit("Feetech SDK not found. Install with: pip install ftservo-python-sdk")

# ── Configuration ─────────────────────────────────────────────
PORT      = "COM3"
BAUDRATE  = 1_000_000   # Default for SCS0009; adjust if needed (500000, 115200, …)
WATCH_ID  = 1           # Servo ID to watch for
POLL_S    = 0.5         # Seconds between polls when no servo is found
# ─────────────────────────────────────────────────────────────

parser = argparse.ArgumentParser(description="Assign incremental IDs to SCS servos detected on COM3.")
parser.add_argument("start_id", type=int, help="First ID to assign (increments after each success)")
args = parser.parse_args()

# SCS0009 EEPROM control table
ADDR_ID   = 5    # 1-byte ID register
ADDR_LOCK = 48   # 0 = unlock EEPROM, 1 = lock

next_id = args.start_id

port = PortHandler(PORT)
pkt  = protocol_packet_handler(port, 1)  # protocol_end=1 for SCS series

if not port.openPort():
    sys.exit(f"Cannot open {PORT}")
if not port.setBaudRate(BAUDRATE):
    sys.exit(f"Cannot set baud rate to {BAUDRATE}")

print(f"Monitoring {PORT} at {BAUDRATE} baud — waiting for servo ID {WATCH_ID} …")
print(f"IDs will be assigned starting from {args.start_id}")
print("Press Ctrl+C to quit.\n")

try:
    while True:
        _, comm, _ = pkt.ping(WATCH_ID)

        if comm != COMM_SUCCESS:
            time.sleep(POLL_S)
            continue

        target = next_id
        print(f"Found servo ID {WATCH_ID} → writing new ID {target} …")

        pkt.write1ByteTxRx(WATCH_ID, ADDR_LOCK, 0)   # unlock EEPROM

        comm, _ = pkt.write1ByteTxRx(WATCH_ID, ADDR_ID, target)

        pkt.write1ByteTxRx(WATCH_ID, ADDR_LOCK, 1)   # re-lock EEPROM

        if comm != COMM_SUCCESS:
            print(f"  Write failed (err={comm}), will retry on next detection.\n")
            time.sleep(POLL_S)
            continue

        time.sleep(0.1)   # let EEPROM write settle before readback

        val, comm, _ = pkt.read1ByteTxRx(target, ADDR_ID)
        if comm == COMM_SUCCESS and val == target:
            print(f"  Confirmed: servo ID is now {val}\n")
            next_id += 1
        else:
            print(f"  Readback failed (comm={comm}, got={val}), will retry.\n")

        time.sleep(POLL_S)

except KeyboardInterrupt:
    print("\nStopped.")
finally:
    port.closePort()
