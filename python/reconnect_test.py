import socket
import time

HOST = "127.0.0.1"
PORT = 5555
RETRY_INTERVAL = 2
SAMPLE_INTERVAL = 2
SAMPLE = b"230,5,2000\n"

connection_attempts = 0
successful_sessions = 0
successful_responses = 0
successful_reconnections = 0

print("Starting automatic UART reconnection test...")
print("Measurement: 230 V, 5 A (1150 W)")
print("Press Ctrl+C to stop.\n")

try:
    while True:
        sock = None
        reader = None

        try:
            connection_attempts += 1
            print(f"Connecting to QEMU UART (attempt {connection_attempts})...")

            sock = socket.create_connection(
                (HOST, PORT), timeout=5
            )
            sock.settimeout(5)

            print("TCP connection established.")

            reader = sock.makefile("rb")
            session_confirmed = False

            while True:
                sock.sendall(SAMPLE)
                response = reader.readline()

                if not response:
                    raise ConnectionError("QEMU connection closed")

                message = response.decode(
                    "utf-8", errors="replace"
                ).strip()

                if not message.startswith("Voltage:"):
                    raise ConnectionError(
                        f"Unexpected firmware response: {message}"
                    )

                if not session_confirmed:
                    successful_sessions += 1
                    session_confirmed = True

                    if successful_sessions == 1:
                        print("INITIAL FIRMWARE RESPONSE CONFIRMED")
                    else:
                        successful_reconnections += 1
                        print("AUTOMATIC RECONNECTION CONFIRMED")

                successful_responses += 1
                print("ARM Firmware:", message)

                time.sleep(SAMPLE_INTERVAL)

        except (OSError, ConnectionError, socket.timeout) as error:
            print(f"CONNECTION LOST / NOT READY: {error}")
            print(f"Retrying in {RETRY_INTERVAL} seconds...\n")

        finally:
            if reader is not None:
                reader.close()
            if sock is not None:
                sock.close()

        time.sleep(RETRY_INTERVAL)

except KeyboardInterrupt:
    print("\nTest interrupted by user.")

finally:
    print("\n========== TEST SUMMARY ==========")
    print("Connection attempts:", connection_attempts)
    print("Successful firmware sessions:", successful_sessions)
    print("Valid firmware responses:", successful_responses)
    print("Successful reconnections:", successful_reconnections)

    if successful_sessions >= 2 and successful_reconnections >= 1:
        print("FINAL RESULT: PASS")
    else:
        print("FINAL RESULT: INCOMPLETE")
    print("==================================")
