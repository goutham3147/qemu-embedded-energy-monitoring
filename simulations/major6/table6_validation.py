OVERLOAD_LIMIT = 1500
RESET_LIMIT = 1400
SAMPLE_INTERVAL_MS = 2000
OVERLOAD_DELAY_MS = 6000
ACCUMULATOR_TRIP = 9_000_000

sequences = {
    "One 1503 W sample between normal samples":
        [1000, 1503, 1000],

    "Alternating 1501 W and 1499 W (8 samples)":
        [1501, 1499] * 4,

    "Four 1503 W samples, then 1300 W":
        [1503, 1503, 1503, 1503, 1300],

    "Alternating 3000 W and 1400 W (8 samples)":
        [3000, 1400] * 4,
}

def evaluate_baseline(samples):
    relay = 1
    changes = 0

    for power in samples:
        new_relay = 0 if power > OVERLOAD_LIMIT else 1
        if new_relay != relay:
            changes += 1
        relay = new_relay

    return changes, relay

def evaluate_revised(samples):
    relay = 1
    changes = 0
    elapsed = 0
    latched = False

    for power in samples:
        if not latched:
            if power > OVERLOAD_LIMIT:
                elapsed += SAMPLE_INTERVAL_MS
                if elapsed >= OVERLOAD_DELAY_MS:
                    latched = True
                    relay = 0
            else:
                elapsed = 0
                relay = 1

            # Count only actual relay-state transitions.
            # The initial state is ON.
            if latched and relay == 0:
                changes += 1

    return changes, relay

def evaluate_integrating(samples):
    relay = 1
    changes = 0
    accumulator = 0
    latched = False

    for power in samples:
        if not latched:
            accumulator += (
                (power - OVERLOAD_LIMIT) * SAMPLE_INTERVAL_MS
            )
            accumulator = max(0, accumulator)

            if accumulator >= ACCUMULATOR_TRIP:
                latched = True
                relay = 0
                changes += 1

    return changes, relay

def state(value):
    return "ON" if value == 1 else "OFF (latched)"

expected = [
    (2, 1, 0, 1, 0, 1),
    (8, 1, 0, 1, 0, 1),
    (2, 1, 1, 0, 0, 1),
    (8, 1, 0, 1, 1, 0),
]

print("TABLE 6 VALIDATION")
print("Sample interval:", SAMPLE_INTERVAL_MS, "ms")
print("Overload threshold:", OVERLOAD_LIMIT, "W")
print("Definite-time delay:", OVERLOAD_DELAY_MS, "ms")
print("Integrating trip threshold:", ACCUMULATOR_TRIP, "W.ms")
print("=" * 90)

results = []

for index, (name, samples) in enumerate(sequences.items()):
    b = evaluate_baseline(samples)
    r = evaluate_revised(samples)
    i = evaluate_integrating(samples)

    result = (b[0], b[1], r[0], r[1], i[0], i[1])
    results.append(result)

    print("\n", name)
    print("Samples:", samples)
    print("Baseline:   ", b[0], "changes |", state(b[1]))
    print("Revised:    ", r[0], "changes |", state(r[1]))
    print("Integrating:", i[0], "changes |", state(i[1]))

print("\n" + "=" * 90)

if results == expected:
    print("PASS: All four Table 6 rows match the expected results.")
else:
    print("FAIL: Results do not match the expected Table 6 values.")
    print("Actual:  ", results)
    print("Expected:", expected)
    raise SystemExit(1)

print("PASS: All policies evaluated with 2000 ms per sample.")
