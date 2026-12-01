#ifndef PROTECTION_H
#define PROTECTION_H

#include <stdint.h>

#define OVERLOAD_LIMIT 1500U
#define RESET_LIMIT 1400U
#define OVERLOAD_DELAY_MS 6000U

typedef struct
{
    uint8_t relay_on;
    uint8_t protection_latched;
    uint32_t overload_elapsed_ms;
} ProtectionState;

void protection_update(ProtectionState *state,
                       uint32_t power,
                       uint32_t elapsed_ms);

#endif
