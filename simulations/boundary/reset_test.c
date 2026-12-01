#include <stdio.h>
#include "protection.h"

int main(void)
{
    uint32_t test_power[] = {1450, 1400, 1399};

    printf("=== MANUAL RESET THRESHOLD TEST ===\n");
    printf("Reset threshold: %u W\n\n", RESET_LIMIT);

    for (int i = 0; i < 3; i++)
    {
        ProtectionState state = {0, 1, 6000};

        int reset_accepted = test_power[i] <= RESET_LIMIT;

        if (reset_accepted)
        {
            state.protection_latched = 0;
            state.relay_on = 1;
            state.overload_elapsed_ms = 0;
        }

        printf("Power: %u W | Reset: %s | Relay: %s | Latched: %s\n",
               test_power[i],
               reset_accepted ? "ACCEPTED" : "REJECTED",
               state.relay_on ? "ON" : "OFF",
               state.protection_latched ? "YES" : "NO");
    }

    return 0;
}
