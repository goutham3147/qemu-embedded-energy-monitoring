import socket

HOST = "127.0.0.1"
PORT = 5555

invalid_readings = [
    "230,6.1234,2000\n",  # More than 3 decimal places
    "230,6.,2000\n",      # Missing fractional digits
    "230,.522,2000\n",    # Missing whole-number part
    "230,-6.5,2000\n",    # Negative current
]

print("Starting invalid fractional-current tests...")

with socket.create_connection((HOST, PORT), timeout=10) as sock:
    reader = sock.makefile("r", encoding="utf-8", newline="\n")

    for message in invalid_readings:
        sock.sendall(message.encode())
        print(f"\nSent: {message.strip()}")

        response = reader.readline().strip()

        print("ARM Firmware:", response)

        if response.startswith("Invalid"):
            print("Test Result: PASS")
        else:
            print("Test Result: FAIL")

print("\nInvalid-input test completed.")
