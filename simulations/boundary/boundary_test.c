#include <stdio.h>
#include "protection.h"

int main(void)
{
    uint32_t test_power[] = {1499, 1500, 1501};

    printf("=== EXACT OVERLOAD BOUNDARY TEST ===\n");
    printf("Trip threshold: %u W\n\n", OVERLOAD_LIMIT);

    for (int i = 0; i < 3; i++)
    {
        ProtectionState state = {1, 0, 0};

        protection_update(&state, test_power[i], 2000);

        printf("Power: %u W | Relay: %s | Timer: %u ms | Latched: %s\n",
               test_power[i],
               state.relay_on ? "ON" : "OFF",
               state.overload_elapsed_ms,
               state.protection_latched ? "YES" : "NO");
    }

    return 0;
}
