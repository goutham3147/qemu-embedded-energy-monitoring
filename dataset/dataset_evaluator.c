#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#define TRIP_LIMIT_W 1500.0
#define RESET_LIMIT_W 1400.0
#define TRIP_DELAY_MS 6000U

int main(int argc, char *argv[])
{
    if (argc != 2)
    {
        printf("Usage: %s dataset_file\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");

    if (file == NULL)
    {
        perror("Cannot open dataset");
        return 1;
    }

    double timestamp, power, apparent, voltage;
    double previous_timestamp = 0.0;
    double energy_kwh = 0.0;
    double total_interval_ms = 0.0;
    double min_interval_ms = 1e12;
    double max_interval_ms = 0.0;
    double min_power = 1e12;
    double max_power = 0.0;

    uint32_t overload_elapsed_ms = 0;
    uint32_t records = 0;
    uint32_t overload_records = 0;
    uint32_t trip_count = 0;
    uint32_t relay_off_records = 0;

    int relay_on = 1;
    int latched = 0;

    while (fscanf(file, "%lf %lf %lf %lf",
                  &timestamp, &power, &apparent, &voltage) == 4)
    {
        uint32_t elapsed_ms = 0;

        if (records > 0)
        {
            double difference = (timestamp - previous_timestamp) * 1000.0;

            if (difference <= 0.0 || difference > 10000.0)
                continue;

            elapsed_ms = (uint32_t)(difference + 0.5);

            if (difference < min_interval_ms)
                min_interval_ms = difference;

            if (difference > max_interval_ms)
                max_interval_ms = difference;

            total_interval_ms += difference;
        }

        if (power < min_power)
            min_power = power;

        if (power > max_power)
            max_power = power;

        if (power > TRIP_LIMIT_W)
            overload_records++;

        if (!latched)
        {
            if (power > TRIP_LIMIT_W)
            {
                if (overload_elapsed_ms < TRIP_DELAY_MS)
                {
                    if (elapsed_ms >=
                        TRIP_DELAY_MS - overload_elapsed_ms)
                        overload_elapsed_ms = TRIP_DELAY_MS;
                    else
                        overload_elapsed_ms += elapsed_ms;
                }

                if (overload_elapsed_ms >= TRIP_DELAY_MS)
                {
                    latched = 1;
                    relay_on = 0;
                    trip_count++;
                }
                else
                {
                    relay_on = 1;
                }
            }
            else
            {
                overload_elapsed_ms = 0;
                relay_on = 1;
            }
        }

        if (relay_on && records > 0)
            energy_kwh += power * elapsed_ms / 3600000000.0;

        if (!relay_on)
            relay_off_records++;

        previous_timestamp = timestamp;
        records++;
    }

    fclose(file);

    printf("=== UK-DALE C DATASET EVALUATION ===\n");
    printf("Valid records: %u\n", records);
    printf("Overload records (>1500 W): %u\n", overload_records);
    printf("Protection trips: %u\n", trip_count);
    printf("Relay OFF records: %u\n", relay_off_records);
    printf("Minimum active power: %.2f W\n", min_power);
    printf("Maximum active power: %.2f W\n", max_power);

    if (records > 1)
    {
        printf("Average interval: %.2f ms\n",
               total_interval_ms / (records - 1));
        printf("Minimum interval: %.2f ms\n", min_interval_ms);
        printf("Maximum interval: %.2f ms\n", max_interval_ms);
    }

    printf("Final relay state: %s\n", relay_on ? "ON" : "OFF");
    printf("Protection latched: %s\n", latched ? "YES" : "NO");
    printf("Energy while relay ON: %.9f kWh\n", energy_kwh);

    return 0;
}
