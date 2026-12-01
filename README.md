# Virtual Energy Monitoring and Overload Protection System Using ARM Cortex-M3 Through QEMU Simulation

## 1. Project Overview

Energy monitoring and overload protection are important functions in modern electrical systems. Embedded controllers can perform these tasks by continuously processing electrical measurements and responding when the load exceeds a specified limit.

This project presents a software-based implementation and evaluation of an energy-monitoring and overload-protection system using an ARM Cortex-M3 processor emulated through QEMU.

The system uses a Python-based virtual sensor to generate voltage, current, and elapsed-time records. These records are transmitted to the emulated processor through a TCP-backed UART interface. Embedded C firmware processes the incoming data, calculates power and energy consumption, monitors overload conditions, and controls a virtual relay.

Beyond implementing the basic monitoring functions, the project evaluates the firmware through several experiments, including protection boundary testing, overload detection, manual recovery, UART input validation, dataset-based evaluation, code coverage analysis, and compiler optimization.

The main objective is to develop a reproducible environment for testing and evaluating embedded firmware without requiring physical sensors, a development board, or an actual relay circuit.

## 2. System Architecture

The system is built around four main components.

1. **Python Virtual Sensor:** Generates voltage, current, and elapsed-time records to represent electrical measurements.
2. **TCP-backed UART Interface:** Transfers the generated records to the emulated processor through `127.0.0.1:5555`.
3. **QEMU Emulator:** Provides the LM3S6965EVB platform with an ARM Cortex-M3 processor for executing the firmware.
4. **Embedded C Firmware:** Receives and validates the input, calculates power and energy, implements the overload-protection logic, and controls the virtual relay.

### Data Flow

```text
       Python Virtual Sensor
                 |
                 |
          TCP / UART
        127.0.0.1:5555
                 |
                 v
        QEMU LM3S6965EVB
          ARM Cortex-M3
                 |
                 v
        Embedded C Firmware
                 |
        +--------+---------+
        |        |         |
        v        v         v
     Input    Power     Energy
   Validation Calculation Accumulation
                 |
                 v
        Overload Protection
                 |
                 v
          Virtual Relay
                 |
                 v
         UART Monitoring
             Output
```

The firmware can also be inspected and debugged using GDB Multiarch through the QEMU debugging interface on port `1234`.

## 3. Overload Protection Policy

The firmware implements a simplified definite-time overload-protection policy with a hysteresis band and manual recovery.

The protection parameters are:

| Parameter | Value |
|---|---:|
| Overload threshold | 1500 W |
| Reset threshold | 1400 W |
| Overload delay | 6000 ms |
| Hysteresis band | 100 W |

### Protection Operation

- When the calculated power exceeds 1500 W, the overload timer starts.
- If the power remains above the threshold for 6000 ms, the protection system trips.
- When the power returns to 1500 W or below before the trip, the overload timer is cleared.
- Once a trip occurs, the protection state remains latched and the virtual relay stays OFF.
- Automatic recovery is not permitted.
- Manual recovery is accepted through the UART `RESET` command only when a valid measurement has been received and the latest calculated power is at or below 1400 W.

Energy accumulation takes place only while the virtual relay is ON.

The energy calculation uses:

\[
E_{\mathrm{kWh}} =
\frac{\sum P(W)\times \Delta t(ms)}
{3,600,000,000}
\]

where \(P\) represents calculated power and \(\Delta t\) represents the elapsed-time value supplied with each input record.

## 4. Repository Structure

The repository is organized to keep the firmware, simulation programs, evaluation code, and experimental results separate.

```text
qemu-embedded-energy-monitoring/
|
+-- firmware/
|   +-- main.c
|   +-- main_hysteresis_latch.c
|   +-- startup.s
|   +-- linker.ld
|   +-- Makefile
|   +-- baseline/
|       +-- main_before_extended.c
|
+-- python/
|   +-- sensor_sim.py
|   +-- overload_trip_test.py
|   +-- manual_reset_test.py
|
+-- simulations/
|   +-- boundary/
|   |   +-- protection.c
|   |   +-- protection.h
|   |   +-- boundary_test.c
|   |   +-- trip_test.c
|   |   +-- recovery_test.c
|   |   +-- reset_test.c
|   |
|   +-- input_validation/
|       +-- safe_parser.c
|       +-- length_test.c
|       +-- main_before_parser_fix.c
|
+-- dataset/
|   +-- dataset_evaluator.c
|   +-- python_reference.py
|   +-- dataset_evaluation_results.txt
|
+-- coverage/
|   +-- protection.c
|   +-- protection.h
|   +-- coverage_test.c
|   +-- protection.c.gcov
|
+-- optimization/
|   +-- Compiler-generated analysis reports
|   +-- Call-graph reports
|   +-- Stack-usage reports
|   +-- Linker map files
|   +-- stack_analysis_O2.txt
|   +-- stack_analysis_all_levels.txt
|
+-- results/
|   +-- overload_trip_results.txt
|   +-- manual_reset_results.txt
|   +-- experimental_summary.txt
|
+-- docs/
|
+-- .gitignore
+-- README.md
```

Compiled firmware binaries, temporary files, and other generated build artifacts are excluded from version control according to the repository's `.gitignore` configuration.

## 5. Software Requirements

The following software versions were used during development and testing.

| Software | Version |
|---|---|
| GNU Arm Embedded GCC | 14.2.1 |
| QEMU | 10.2.1 |
| Python | 3.14.4 |
| GDB Multiarch | 17.1 |
| Target platform | LM3S6965EVB |
| Processor | ARM Cortex-M3 |

The LM3S6965EVB board is emulated through QEMU. No physical energy sensor or relay is required.

## 6. Building the Firmware

Clone the repository and navigate to its firmware directory.

```bash
git clone <YOUR_GITHUB_REPOSITORY_URL>
cd qemu-embedded-energy-monitoring
cd firmware
```

Remove previous build outputs:

```bash
make clean
```

Compile the firmware:

```bash
make
```

A successful compilation generates the ARM firmware executable, `energy.elf`, along with compiler and linker analysis outputs.

## 7. Running the QEMU Simulation

### Step 1: Start QEMU

From the firmware directory, execute:

```bash
qemu-system-arm \
-M lm3s6965evb \
-kernel energy.elf \
-nographic \
-serial tcp:127.0.0.1:5555,server,nowait \
-S -gdb tcp::1234
```

This starts the LM3S6965EVB emulation with execution initially paused.

### Step 2: Connect GDB Multiarch

Open another terminal and execute:

```bash
cd qemu-embedded-energy-monitoring/firmware
gdb-multiarch energy.elf
```

Inside GDB, enter:

```gdb
target remote :1234
break main
continue
```

When execution reaches `main`, enter:

```gdb
continue
```

The firmware will now execute and wait for incoming UART data.

### Step 3: Run the Python Virtual Sensor

Open another terminal:

```bash
cd qemu-embedded-energy-monitoring/python
python3 sensor_sim.py
```

The Python program sends voltage, current, and elapsed-time records to the firmware. The firmware processes these records and returns monitoring information through the UART connection.

**Important:** The elapsed-time value is supplied by the test input. The Python script's `time.sleep()` controls the pacing of the test; it is not a measurement of physical sampling time.

## 8. Experimental Evaluation

Several experiments were conducted to examine the behavior and reliability of the firmware.

### 8.1 Protection Boundary Testing

The protection logic was tested around the configured overload threshold of 1500 W.

| Input Power | Observed Behaviour |
|---|---|
| 1499 W | Relay remains ON |
| 1500 W | Relay remains ON |
| 1501 W | Overload timer starts |

The results confirm that the protection logic distinguishes between power values below, at, and above the configured threshold.

### 8.2 Overload Trip Testing

The overload-trip experiment was performed through the actual QEMU UART interface.

The test used:

- Voltage: 230 V
- Current: 7 A
- Calculated power: 1610 W
- Elapsed interval per record: 2000 ms

The observed results were:

| Record | Overload Time | Relay | Protection Status |
|---|---:|---|---|
| 1 | 2000 ms | ON | OVERLOAD PENDING |
| 2 | 4000 ms | ON | OVERLOAD PENDING |
| 3 | 6000 ms | OFF | OVERLOAD LATCHED |

The firmware successfully switched the virtual relay OFF after the overload duration reached 6000 ms.

Energy accumulation also stopped after the relay tripped.

**Result: PASS**

Detailed output is available in `results/overload_trip_results.txt`.

### 8.3 Manual Reset Testing

After the overload trip, a safe measurement was supplied to check whether the firmware would automatically restore the relay.

The test used:

- Voltage: 230 V
- Current: 5 A
- Calculated power: 1150 W
- Reset threshold: 1400 W

The observed sequence was:

1. The relay remained OFF after the safe measurement.
2. The protection state remained OVERLOAD LATCHED.
3. The `RESET` command was transmitted through UART.
4. The firmware returned `MANUAL RESET ACCEPTED | Relay: ON`.

This confirms that the firmware requires an explicit manual reset after a protection trip.

**Result: PASS**

Detailed output is available in `results/manual_reset_results.txt`.

### 8.4 UART Input Validation

The firmware's UART input-handling logic was evaluated using valid and invalid input records.

The evaluation covered:

- Valid numeric records.
- Missing input fields.
- Numeric overflow.
- Oversized input lines.
- Recovery after an oversized input line.

The parser rejects malformed or out-of-range records and discards oversized lines until the next line terminator. A subsequent valid record can then be processed normally.

**Result: PASS**

The parser-related test programs are available under `simulations/input_validation/`.

### 8.5 UK-DALE Dataset Evaluation

A sample of UK-DALE energy-monitoring data was evaluated using a host-based C program and an independent Python reference implementation.

The evaluation produced the following results:

| Metric | Result |
|---|---:|
| Valid records | 30,810 |
| Overload records | 496 |
| Protection trips | 1 |
| Trip record | 1,734 |
| Relay-OFF records | 29,077 |
| Minimum power | 115.60 W |
| Maximum power | 3,136.25 W |
| Mean power | 282.76 W |
| Average sampling interval | 1002.91 ms |
| Energy while relay ON | 0.159034632 kWh |

The C evaluator and independent Python reference produced matching results.

The dataset evaluation was performed offline on the host system. The complete dataset was not replayed through QEMU or physical hardware.

Since the virtual relay remains latched OFF after the first trip, the reported energy represents energy accumulated while the relay was ON under the implemented protection policy. It should not be interpreted as the total household energy consumption.

The original UK-DALE dataset is not redistributed in this repository. Researchers should obtain the data separately from its original source and follow its licensing and attribution requirements.

### 8.6 Code Coverage Evaluation

The shared protection module was evaluated using GCC coverage instrumentation.

The results were:

| Metric | Result |
|---|---:|
| Tests passed | 9/9 |
| Executable lines covered | 15/15 |
| Line coverage | 100% |
| Branches executed | 10/10 |
| Branch outcomes | 10/10 |

The reported coverage applies specifically to the shared protection module. It does not represent 100% coverage of the complete firmware or UART parser.

### 8.7 Compiler Optimization Evaluation

The firmware was compiled and evaluated using six compiler optimization levels.

The resulting memory-section sizes were:

| Optimization | Text (bytes) | Data (bytes) | BSS (bytes) | Total (bytes) |
|---|---:|---:|---:|---:|
| O0 | 3196 | 1 | 20 | 3217 |
| O1 | 2780 | 1 | 24 | 2805 |
| O2 | 2864 | 1 | 24 | 2889 |
| O3 | 3780 | 1 | 24 | 3805 |
| Os | 2488 | 1 | 24 | 2513 |
| Og | 2684 | 1 | 24 | 2709 |

The `-Os` optimization level produced the smallest text section at 2488 bytes.

Compared with `-O0`, this represents an approximate text-section reduction of 22.2%.

All six optimization builds passed the same QEMU UART functional test sequence.

### 8.8 Stack-Usage Analysis

Compiler-generated stack-usage reports and call-graph analysis were used to estimate stack requirements.

The deepest identified synchronous call chain was:

```text
main()
  |
  +-- send_energy()
        |
        +-- __aeabi_uldivmod()
              |
              +-- __udivmoddi4()
```

The estimated stack requirements were:

| Optimization | Estimated Stack (bytes) |
|---|---:|
| O0 | 216 |
| O1 | 168 |
| O2 | 152 |
| O3 | 168 |
| Os | 152 |
| Og | 144 |

The lowest estimated stack requirement was observed with `-Og`.

These values are static estimates based on compiler reports and call-chain analysis. They are not runtime-measured maximum stack consumption and do not include every possible interrupt, exception, startup, or execution path.

## 9. Reproducibility and Project Scope

The repository contains the firmware source, Python simulation scripts, host-side test programs, and experimental reports needed to examine the implementation.

The experiments are divided into separate evaluation activities:

- QEMU-based UART firmware simulation.
- Host-side protection boundary and recovery testing.
- UART parser input validation.
- Offline dataset evaluation.
- Protection-module code coverage analysis.
- Compiler optimization and stack-usage analysis.

These activities use different testing environments and should not be treated as one combined hardware experiment.

The project is intended as a software-based embedded firmware evaluation framework.

The protection algorithm is a simplified definite-time policy. It is not claimed to comply with IEC circuit-breaker standards and does not implement inverse-time protection characteristics.

The electrical model calculates power using voltage multiplied by current. It does not model power factor, phase angle, waveform sampling, or the distinction between real and apparent AC power.

QEMU is used for functional firmware emulation. It is not used to claim cycle-accurate processor timing or physical hardware validation.

## 10. Data and Code Availability

The repository provides the Embedded C firmware, Python virtual sensor, UART test scripts, host-side evaluation programs, coverage information, optimization analysis, and experimental result records.

The UK-DALE dataset is obtained separately from its original source and is not included or redistributed here.

Repository URL: **[Add your GitHub repository URL after publishing]**

## 11. Acknowledgement

The authors acknowledge the contributors of the UK-DALE dataset for making energy-monitoring data available for research and evaluation.

## 12. License

The source-code license will be specified separately.

The UK-DALE dataset remains subject to its original licensing, attribution, and usage conditions.
