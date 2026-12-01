#include "protection.h"

void protection_update(ProtectionState *state,
                       uint32_t power,
                       uint32_t elapsed_ms)
{
    if (!state->protection_latched)
    {
        if (power > OVERLOAD_LIMIT)
        {
            if (state->overload_elapsed_ms < OVERLOAD_DELAY_MS)
            {
                if (elapsed_ms >=
                    OVERLOAD_DELAY_MS - state->overload_elapsed_ms)
                {
                    state->overload_elapsed_ms = OVERLOAD_DELAY_MS;
                }
                else
                {
                    state->overload_elapsed_ms += elapsed_ms;
                }
            }

            if (state->overload_elapsed_ms >= OVERLOAD_DELAY_MS)
            {
                state->protection_latched = 1;
                state->relay_on = 0;
            }
            else
            {
                state->relay_on = 1;
            }
        }
        else
        {
            state->overload_elapsed_ms = 0;
            state->relay_on = 1;
        }
    }
}
