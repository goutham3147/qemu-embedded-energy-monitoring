#!/usr/bin/env python3

import sys

OVERLOAD_LIMIT = 1500
RESET_LIMIT = 1400
ACCUMULATOR_TRIP = 9_000_000

accumulator = 0
latest_power = 0
relay_on = 1
latched = 0
have_valid_sample = 0


def process_sample(power, elapsed_ms):
    global accumulator, latest_power
    global relay_on, latched, have_valid_sample

    latest_power = power
    have_valid_sample = 1

    if latched:
        return

    # Independent signed-deviation calculation.
    deviation = power - OVERLOAD_LIMIT
    accumulator = max(0, accumulator + deviation * elapsed_ms)

    if accumulator >= ACCUMULATOR_TRIP:
        latched = 1
        relay_on = 0
    else:
        relay_on = 1


def process_reset():
    global accumulator, relay_on, latched

    if latched and have_valid_sample and latest_power <= RESET_LIMIT:
        accumulator = 0
        latched = 0
        relay_on = 1


def print_state():
    print(
        f"{accumulator},{latest_power},{relay_on},"
        f"{latched},{have_valid_sample}"
    )


for line in sys.stdin:
    fields = line.split()

    if not fields:
        continue

    if fields[0] == "S" and len(fields) == 3:
        process_sample(int(fields[1]), int(fields[2]))
    elif fields[0] == "R" and len(fields) == 1:
        process_reset()
    else:
        raise ValueError(f"Invalid command: {line.strip()}")

    print_state()
