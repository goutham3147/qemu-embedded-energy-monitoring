import socket
import sys
import re

HOST = "127.0.0.1"
PORT = 5555
INTERVAL_MS = 2000
VOLTAGE = 250

if len(sys.argv) != 2 or sys.argv[1] not in ("demand", "downstream"):
    print("Usage: python3 plant_simulator.py demand|downstream")
    sys.exit(1)

topology = sys.argv[1]
load_demand = 3000
relay_state = "ON"


def receive_line(reader):
    line = reader.readline()
    if not line:
        raise RuntimeError("QEMU UART connection closed")
    text = line.decode(errors="replace").strip()
    if text:
        print("FIRMWARE:", text)
    return text


def send_sample(reader, writer, demand):
    global relay_state

    if topology == "downstream" and relay_state == "OFF":
        measured_power = 0
    else:
        measured_power = demand

    current = measured_power // VOLTAGE

    print(
        f"\nPLANT: Demand={demand} W | "
        f"Measured={measured_power} W | "
        f"Relay feedback before sample={relay_state}"
    )

    writer.write(
        f"{VOLTAGE},{current},{INTERVAL_MS}\n".encode()
    )
    writer.flush()

    while True:
        response = receive_line(reader)

        match = re.search(r"RELAY_STATE=(ON|OFF)", response)

        if match:
            relay_state = match.group(1)
            print("PLANT: Updated relay feedback =", relay_state)
            return


def send_reset(reader, writer):
    print("\nPLANT: Sending manual RESET")
    writer.write(b"RESET\n")
    writer.flush()

    while True:
        response = receive_line(reader)

        if "RESET ACCEPTED" in response or \
           "RESET REJECTED" in response or \
           "RESET NOT REQUIRED" in response:
            if "RESET ACCEPTED" in response:
                global relay_state
                relay_state = "ON"
            return response


def main():
    global load_demand

    print("CLOSED-LOOP PLANT SIMULATION")
    print("Measurement topology:", topology)

    with socket.create_connection((HOST, PORT), timeout=10) as sock:
        sock.settimeout(10)

        reader = sock.makefile("rb")
        writer = sock.makefile("wb")

        print("\nConnected to firmware UART.")
        print("Sending sensor samples...")


        print("\n--- PHASE 1: OVERLOAD AND TRIP ---")

        for sample in range(1, 4):
            print(f"\nOVERLOAD SAMPLE {sample}")
            send_sample(reader, writer, load_demand)

        if relay_state != "OFF":
            raise RuntimeError("Expected relay to trip after three samples")

        print("\n--- PHASE 2: RESET TEST ---")

        if topology == "demand":
            print("Load demand remains 3000 W.")
            send_reset(reader, writer)

            print("\n--- PHASE 3: SAFE LOAD RECOVERY ---")
            load_demand = 1000
            send_sample(reader, writer, load_demand)
            send_reset(reader, writer)

        else:
            print("Load demand remains 3000 W despite relay being OFF.")
            send_sample(reader, writer, load_demand)
            reset_result = send_reset(reader, writer)

            if "RESET ACCEPTED" not in reset_result:
                raise RuntimeError("Expected unsafe downstream RESET acceptance")

            print("\\n--- PHASE 3: OVERLOAD AFTER UNSAFE RESET ---")
            print("Demand remains 3000 W after relay is switched ON.")

            for sample in range(1, 4):
                print(f"\\nPOST-RESET OVERLOAD SAMPLE {sample}")
                send_sample(reader, writer, load_demand)

            if relay_state != "OFF":
                raise RuntimeError("Expected protection to trip again after three samples")

            print(
                "\\nRESULT: Persistent 3000 W demand was detected again "
                "and the relay tripped OFF."
            )

        print("\nEXPERIMENT COMPLETED")
        print("Topology:", topology)
        print("Final relay state:", relay_state)


if __name__ == "__main__":
    main()
