 
import socket
import time

HOST = "127.0.0.1"
PORT = 5555
SAMPLE_INTERVAL_MS = 2000

readings = [
    (230, 7),
    (230, 7),
    (230, 7),
]

print("Starting overload trip test...")

with socket.create_connection((HOST, PORT)) as sock:
    reader = sock.makefile("r", encoding="utf-8", newline="\n")

    for voltage, current in readings:
        message = f"{voltage},{current},{SAMPLE_INTERVAL_MS}\n"
        sock.sendall(message.encode())

        print(f"\nSent: {voltage} V, {current} A")

        while True:
            response = reader.readline()

            if not response:
                raise ConnectionError("Firmware connection closed")

            response = response.strip()

            if response.startswith("Voltage:") or response.startswith("Invalid"):
                print("ARM Firmware:", response)
                break

        time.sleep(2)

print("\nOverload trip test completed.")

