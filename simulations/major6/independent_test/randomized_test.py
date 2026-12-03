#!/usr/bin/env python3

import random
import subprocess
import sys
from pathlib import Path

BASE = Path(__file__).resolve().parent
HARNESS = BASE / "protection_harness"
REFERENCE = BASE / "reference_model.py"

rng = random.Random(20261201)
commands = []

# Deliberate repeated trip and recovery cycles.
for _ in range(10):
    commands.extend([
        "S 3000 6000",
        "S 1000 1",
        "R",
    ])

# Reset rejection followed by acceptance at the exact boundary.
commands.extend([
    "S 3000 6000",
    "S 1450 1",
    "R",
    "S 1400 1",
    "R",
])

# Boundary-focused and randomized operations.
power_values = [
    0, 1000, 1399, 1400, 1401,
    1499, 1500, 1501, 1502, 3000, 5000
]

for i in range(10000):
    if i % 5 == 0:
        power = rng.choice(power_values)
    else:
        power = rng.randint(0, 5000)

    elapsed = rng.randint(0, 10000)

    if rng.random() < 0.12:
        commands.append("R")
    else:
        commands.append(f"S {power} {elapsed}")

input_data = "\n".join(commands) + "\n"

(BASE / "randomized_input.txt").write_text(input_data)

c_result = subprocess.run(
    [str(HARNESS)],
    input=input_data,
    text=True,
    capture_output=True,
    check=True
)

python_result = subprocess.run(
    [sys.executable, str(REFERENCE)],
    input=input_data,
    text=True,
    capture_output=True,
    check=True
)

c_lines = c_result.stdout.splitlines()
python_lines = python_result.stdout.splitlines()

(BASE / "randomized_c_output.txt").write_text(c_result.stdout)
(BASE / "randomized_python_output.txt").write_text(
    python_result.stdout
)

print("===== RANDOMIZED DIFFERENTIAL TEST =====")
print(f"Random seed: 20261201")
print(f"Operations tested: {len(commands)}")
print(f"C states produced: {len(c_lines)}")
print(f"Python states produced: {len(python_lines)}")

if len(c_lines) != len(python_lines):
    print("FAIL: Output lengths differ")
    sys.exit(1)

for index, (c_state, py_state) in enumerate(
    zip(c_lines, python_lines), start=1
):
    if c_state != py_state:
        print(f"FAIL: Mismatch at operation {index}")
        print(f"C:      {c_state}")
        print(f"Python: {py_state}")
        print(f"Command: {commands[index - 1]}")
        sys.exit(1)

print("PASS: All intermediate states match")
print("PASS: No differential mismatches detected")
