import socket
import time

HOST = "127.0.0.1"
PORT = 5555
SAMPLE_INTERVAL_MS = 2000

readings = [
    (230, 2),  # 460 W - Normal
    (220, 3),  # 660 W - Normal
    (240, 5),  # 1200 W - Normal
    (230, 8),  # 1840 W - Overload
    (225, 4),  # 900 W - Normal
    (230, 1)   # 230 W - Normal
]

print("Connecting to QEMU UART...")

with socket.create_connection((HOST, PORT)) as sock:
    print("Connected to QEMU UART!")

    reader = sock.makefile("r", encoding="utf-8", newline="\n")

    for voltage, current in readings:
        message = f"{voltage},{current},{SAMPLE_INTERVAL_MS}\n"
        sock.sendall(message.encode())

        print(f"\nSent: {voltage} V, {current} A")

        while True:
            response = reader.readline()

            if not response:
                raise ConnectionError("QEMU connection closed")

            response = response.strip()

            if response.startswith("Voltage:") or response.startswith("Invalid"):
                print("ARM Firmware:", response)
                break

        time.sleep(2)

print("\nSimulation 4 overload test completed.")
