import socket
import time

HOST = "127.0.0.1"
PORT = 5555

def read_response(reader):
    while True:
        response = reader.readline()
        if not response:
            raise ConnectionError("Firmware connection closed")

        response = response.strip()
        if response:
            print("ARM Firmware:", response)

            if response.startswith("Voltage:") or response.startswith("MANUAL RESET") or response.startswith("RESET"):
                return response

print("Starting manual reset test...")

with socket.create_connection((HOST, PORT)) as sock:
    reader = sock.makefile("r", encoding="utf-8", newline="\n")

    # First, provide a safe reading (230 x 5 = 1150 W).
    sock.sendall(b"230,5,2000\n")
    print("\nSent safe reading: 230 V, 5 A")

    response = read_response(reader)
    time.sleep(1)

    # Then request manual reset.
    sock.sendall(b"RESET\n")
    print("\nSent command: RESET")

    response = read_response(reader)

    if response.startswith("MANUAL RESET ACCEPTED"):
        print("\nTest Result: PASS")
    else:
        print("\nTest Result: CHECK REQUIRED")

print("Manual reset test completed.")

