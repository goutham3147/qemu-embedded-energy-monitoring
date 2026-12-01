from pathlib import Path

TRIP_LIMIT = 1500.0
TRIP_DELAY_MS = 6000

records = []

for line in Path("house1_mains_sample.dat").read_text().splitlines():
    fields = line.split()
    if len(fields) != 4:
        continue
    try:
        records.append(tuple(map(float, fields)))
    except ValueError:
        continue

previous_timestamp = None
overload_elapsed_ms = 0
relay_on = True
latched = False

energy_kwh = 0.0
overload_records = 0
trip_count = 0
relay_off_records = 0
accepted_records = 0
trip_record = None

for timestamp, power, apparent, voltage in records:
    elapsed_ms = 0

    if previous_timestamp is not None:
        difference = (timestamp - previous_timestamp) * 1000.0

        if difference <= 0 or difference > 10000:
            continue

        elapsed_ms = int(difference + 0.5)

    if power > TRIP_LIMIT:
        overload_records += 1

    if not latched:
        if power > TRIP_LIMIT:
            if overload_elapsed_ms < TRIP_DELAY_MS:
                if elapsed_ms >= TRIP_DELAY_MS - overload_elapsed_ms:
                    overload_elapsed_ms = TRIP_DELAY_MS
                else:
                    overload_elapsed_ms += elapsed_ms

            if overload_elapsed_ms >= TRIP_DELAY_MS:
                latched = True
                relay_on = False
                trip_count += 1
                trip_record = accepted_records + 1
            else:
                relay_on = True
        else:
            overload_elapsed_ms = 0
            relay_on = True

    if relay_on and accepted_records > 0:
        energy_kwh += power * elapsed_ms / 3600000000.0

    if not relay_on:
        relay_off_records += 1

    previous_timestamp = timestamp
    accepted_records += 1

print("=== PYTHON REFERENCE EVALUATION ===")
print("Valid records:", accepted_records)
print("Overload records (>1500 W):", overload_records)
print("Protection trips:", trip_count)
print("Trip record:", trip_record)
print("Relay OFF records:", relay_off_records)
print("Final relay state:", "ON" if relay_on else "OFF")
print("Protection latched:", "YES" if latched else "NO")
print(f"Energy while relay ON: {energy_kwh:.9f} kWh")
