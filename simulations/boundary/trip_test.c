#include <stdio.h>
#include "protection.h"

int main(void)
{
    ProtectionState state = {1, 0, 0};

    printf("=== 6-SECOND OVERLOAD TRIP TEST ===\n");

    for (int i = 1; i <= 3; i++)
    {
        protection_update(&state, 1501, 2000);

        printf("Sample %d | Power: 1501 W | Timer: %u ms | Relay: %s | Latched: %s\n",
               i,
               state.overload_elapsed_ms,
               state.relay_on ? "ON" : "OFF",
               state.protection_latched ? "YES" : "NO");
    }

    return 0;
}
