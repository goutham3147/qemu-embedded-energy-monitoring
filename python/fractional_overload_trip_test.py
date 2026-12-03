import socket

HOST = "127.0.0.1"
PORT = 5555

message = "230,13.043,6000\n"

print("Starting fractional-current overload trip test...")

with socket.create_connection((HOST, PORT), timeout=10) as sock:
    reader = sock.makefile("r", encoding="utf-8", newline="\n")

    sock.sendall(message.encode())
    print("Sent: 230 V, 13.043 A, 6000 ms")

    while True:
        response = reader.readline()

        if not response:
            raise ConnectionError("Firmware connection closed")

        response = response.strip()

        if response.startswith("Voltage:") or response.startswith("Invalid"):
            print("ARM Firmware:", response)

            if "Power: 3000 W" in response and "Relay: OFF" in response:
                print("\nTest Result: PASS — overload trip confirmed")
            else:
                print("\nTest Result: CHECK REQUIRED")

            break

print("Overload trip test completed.")
