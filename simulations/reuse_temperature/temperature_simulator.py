import socket

HOST = "127.0.0.1"
PORT = 5555

tests = [
    (25, "OFF"),
    (30, "ON"),
    (32, "ON"),
    (28, "ON"),
    (27, "OFF"),
]

print("TEMPERATURE MONITORING TEST")
print("---------------------------")

try:
    with socket.create_connection((HOST, PORT), timeout=5) as sock:
        sock.settimeout(5)

        reader = sock.makefile("r", encoding="utf-8")
        writer = sock.makefile("w", encoding="utf-8")

        passed = 0

        for temperature, expected in tests:
            writer.write(f"{temperature}\n")
            writer.flush()

            response = reader.readline()

            if not response:
                raise RuntimeError("No response received from firmware")

            response = response.strip()
            print(f"Input: {temperature} C | Firmware: {response}")

            actual = response.split("FAN_STATE=")[-1]

            if actual == expected:
                passed += 1
                print("Result: PASS")
            else:
                print(f"Result: FAIL (Expected FAN_STATE={expected})")

        print("---------------------------")
        print(f"Tests passed: {passed}/{len(tests)}")

        if passed == len(tests):
            print("ALL TEMPERATURE TESTS PASSED")
        else:
            raise SystemExit("Some temperature tests failed")

except Exception as error:
    print(f"ERROR: {error}")
    raise SystemExit(1)
