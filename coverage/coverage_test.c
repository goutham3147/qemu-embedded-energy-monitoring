#include <stdio.h>
#include "protection.h"

static int passed = 0;
static int failed = 0;

void check(const char *name, int condition)
{
    if (condition)
    {
        printf("PASS: %s\n", name);
        passed++;
    }
    else
    {
        printf("FAIL: %s\n", name);
        failed++;
    }
}

int main(void)
{
    ProtectionState state = {1, 0, 0};

    protection_update(&state, 1200, 1000);
    check("Normal power keeps relay ON",
          state.relay_on == 1 && state.protection_latched == 0);

    protection_update(&state, 1500, 1000);
    check("1500 W boundary does not trip",
          state.relay_on == 1 && state.overload_elapsed_ms == 0);

    protection_update(&state, 1501, 2000);
    check("First overload interval accumulates",
          state.overload_elapsed_ms == 2000 && state.relay_on == 1);

    protection_update(&state, 1501, 2000);
    check("Second overload interval accumulates",
          state.overload_elapsed_ms == 4000 && state.relay_on == 1);

    protection_update(&state, 1501, 2000);
    check("Six-second overload trips relay",
          state.relay_on == 0 &&
          state.protection_latched == 1 &&
          state.overload_elapsed_ms == 6000);

    protection_update(&state, 500, 2000);
    check("Latched relay remains OFF at normal power",
          state.relay_on == 0 && state.protection_latched == 1);

    state = (ProtectionState){1, 0, 4000};
    protection_update(&state, 1000, 2000);
    check("Normal power resets overload timer",
          state.overload_elapsed_ms == 0 && state.relay_on == 1);

    state = (ProtectionState){1, 0, 5000};
    protection_update(&state, 1501, 2000);
    check("Timer saturates at trip delay",
          state.overload_elapsed_ms == 6000 &&
          state.protection_latched == 1 &&
          state.relay_on == 0);
    state = (ProtectionState){1, 0, 6000};

    protection_update(&state, 1501, 1000);

    check("Already-expired overload timer triggers latch",
          state.overload_elapsed_ms == 6000 &&
          state.protection_latched == 1 &&
          state.relay_on == 0);
    printf("\nPassed: %d\nFailed: %d\n", passed, failed);

    return failed ? 1 : 0;
}
