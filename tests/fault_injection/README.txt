# Fault-Injection and Stack-Painting Evidence

## Experiment identification

The archived fault-injection and stack-painting results correspond to:
- Repository revision: 5c03f1f
- Firmware source: firmware/main.c
- Original experiment toolchain: QEMU 8.2.2
- Original compiler: arm-none-eabi-gcc 13.2.1
- Original environment: Ubuntu 24.04

The archived results were NOT generated using QEMU 10.2.1 or GCC 14.2.1.
Those are the versions available in the current development environment.
Do not attribute the archived results to the newer toolchain.

## Files

- qrun.py: launches QEMU and exchanges UART input/output over TCP.
- suite.py: defines the ten input sequences used for functional testing.
- golden.py: runs the reference firmware twice and checks determinism.
- spec.py: performs 16 specification-derived checks on golden results.
- mutants.py: builds and evaluates 22 source-code mutants (M01-M22).
- mutants_src/: archived mutated source files.
- stackpaint.py: QMP-based RAM inspection helper for stack-painting analysis.
- startup_paint.s: alternate reset handler that paints RAM with 0xA5A5A5A5.
- golden.json: archived reference-run results.
- mutation_results.json: archived mutation-testing results.
- stack_dynamic.json: archived stack measurement results.

## Repository layout

The scripts use paths relative to this directory and the repository root.
The firmware source and linker files are located in firmware/, not fw/.

## Requirements

- Python 3
- arm-none-eabi-gcc
- qemu-system-arm
- QEMU LM3S6965EVB machine support

## Build reference firmware

From the repository root:

    mkdir -p tests/fault_injection/work

    arm-none-eabi-gcc \
        -mcpu=cortex-m3 -mthumb -O2 -g \
        -ffreestanding -fno-builtin -nostdlib \
        -T firmware/linker.ld \
        firmware/startup.s firmware/main.c \
        -Wl,--build-id=none -lgcc \
        -o tests/fault_injection/work/energy.elf

## Reproduce functional and mutation tests

Run from the repository root:

    cd tests/fault_injection

    python3 golden.py
    python3 spec.py
    python3 mutants.py

The reproduction scripts write separate files:
- golden_reproduced.json
- mutation_results_reproduced.json

The archived golden.json and mutation_results.json files are retained
as the original experiment evidence and are not overwritten.

The mutation runner creates its build products under mutants_work/.

## Stack-painting notes

startup_paint.s is an alternate startup implementation. It must be linked
instead of firmware/startup.s when creating a stack-painted firmware image.

stackpaint.py provides a QEMU QMP memory-dump measurement helper. It is
not a standalone command-line test runner. The archived stack_dynamic.json
is retained as the reported measurement evidence.

The stack-painting measurement should be independently rerun and checked
before claiming that the complete stack-painting procedure has been
reproduced on another environment.

## Evidence and interpretation

The archived JSON files preserve the outputs associated with the original
experiment environment. Reproduction using a different compiler or QEMU
version constitutes a separate run and should be reported separately.

QEMU simulation results do not establish physical-hardware timing,
electrical protection performance, or hardware safety certification.
