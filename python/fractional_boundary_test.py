import socket
import time

HOST = "127.0.0.1"
PORT = 5555
SAMPLE_INTERVAL_MS = 2000

readings = [
    (230, "6.509", 1497),
    (230, "6.522", 1500),
    (230, "6.535", 1503),
]

print("Starting fractional-current boundary test...")

with socket.create_connection((HOST, PORT), timeout=10) as sock:
    reader = sock.makefile("r", encoding="utf-8", newline="\n")

    for voltage, current, expected_power in readings:
        message = f"{voltage},{current},{SAMPLE_INTERVAL_MS}\n"
        sock.sendall(message.encode())

        print(f"\nSent: {voltage} V, {current} A")
        print(f"Expected power: {expected_power} W")

        while True:
            response = reader.readline()

            if not response:
                raise ConnectionError("Firmware connection closed")

            response = response.strip()

            if response.startswith("Voltage:") or response.startswith("Invalid"):
                print("ARM Firmware:", response)

                if response.startswith("Voltage:"):
                    expected = f"Power: {expected_power} W"
                    if expected in response:
                        print("Test Result: PASS")
                    else:
                        print("Test Result: FAIL — power mismatch")
                else:
                    print("Test Result: FAIL — input rejected")

                break

        time.sleep(1)

print("\nFractional-current boundary test completed.")
