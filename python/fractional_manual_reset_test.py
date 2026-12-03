import socket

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

            if response.startswith("Voltage:") or response.startswith(
                "MANUAL RESET"
            ) or response.startswith("RESET"):
                return response

print("Starting fractional-current manual reset test...")

with socket.create_connection((HOST, PORT), timeout=10) as sock:
    reader = sock.makefile("r", encoding="utf-8", newline="\n")

    # Safe reading: 230 x 5.000 = 1150 W
    sock.sendall(b"230,5.000,2000\n")
    print("\nSent safe reading: 230 V, 5.000 A")

    safe_response = read_response(reader)

    # Request manual reset
    sock.sendall(b"RESET\n")
    print("\nSent command: RESET")

    reset_response = read_response(reader)

    if (
        "Power: 1150 W" in safe_response
        and reset_response.startswith("MANUAL RESET ACCEPTED")
    ):
        print("\nTest Result: PASS")
    else:
        print("\nTest Result: CHECK REQUIRED")

print("Manual reset test completed.")
