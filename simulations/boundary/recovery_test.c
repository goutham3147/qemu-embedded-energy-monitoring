#include <stdio.h>
#include "protection.h"

int main(void)
{
    ProtectionState state = {1, 0, 0};

    printf("=== RECOVERY AND LATCH TEST ===\n");

    protection_update(&state, 1501, 2000);
    printf("After overload | Timer: %u | Relay: %s\n",
           state.overload_elapsed_ms,
           state.relay_on ? "ON" : "OFF");

    protection_update(&state, 1200, 2000);
    printf("After normal reading | Timer: %u | Relay: %s\n",
           state.overload_elapsed_ms,
           state.relay_on ? "ON" : "OFF");

    protection_update(&state, 1501, 2000);
    protection_update(&state, 1501, 2000);
    protection_update(&state, 1501, 2000);

    printf("After trip | Timer: %u | Relay: %s | Latched: %s\n",
           state.overload_elapsed_ms,
           state.relay_on ? "ON" : "OFF",
           state.protection_latched ? "YES" : "NO");

    protection_update(&state, 1000, 2000);

    printf("After normal reading while latched | Relay: %s | Latched: %s\n",
           state.relay_on ? "ON" : "OFF",
           state.protection_latched ? "YES" : "NO");

    return 0;
}
