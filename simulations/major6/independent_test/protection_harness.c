#include <stdio.h>
#include <stdint.h>

#define OVERLOAD_LIMIT 1500U
#define RESET_LIMIT 1400U
#define ACCUMULATOR_TRIP 9000000ULL

typedef struct
{
    uint64_t accumulator;
    uint32_t latest_power;
    uint8_t relay_on;
    uint8_t latched;
    uint8_t have_valid_sample;
} ProtectionState;

static ProtectionState state = {0, 0, 1, 0, 0};

static void process_sample(uint32_t power, uint32_t elapsed_ms)
{
    uint64_t change;

    state.latest_power = power;
    state.have_valid_sample = 1;

    if (!state.latched)
    {
        if (power > OVERLOAD_LIMIT)
        {
            change = (uint64_t)(power - OVERLOAD_LIMIT) * elapsed_ms;
            state.accumulator += change;
        }
        else
        {
            change = (uint64_t)(OVERLOAD_LIMIT - power) * elapsed_ms;

            if (change >= state.accumulator)
                state.accumulator = 0;
            else
                state.accumulator -= change;
        }

        if (state.accumulator >= ACCUMULATOR_TRIP)
        {
            state.latched = 1;
            state.relay_on = 0;
        }
        else
        {
            state.relay_on = 1;
        }
    }
}

static void process_reset(void)
{
    if (state.latched &&
        state.have_valid_sample &&
        state.latest_power <= RESET_LIMIT)
    {
        state.latched = 0;
        state.relay_on = 1;
        state.accumulator = 0;
    }
}

static void print_state(void)
{
    printf("%llu,%u,%u,%u,%u\n",
           (unsigned long long)state.accumulator,
           state.latest_power,
           state.relay_on,
           state.latched,
           state.have_valid_sample);
}

int main(void)
{
    char command;
    uint32_t power, elapsed_ms;

    while (scanf(" %c", &command) == 1)
    {
        if (command == 'S')
        {
            if (scanf("%u %u", &power, &elapsed_ms) != 2)
                return 1;

            process_sample(power, elapsed_ms);
        }
        else if (command == 'R')
        {
            process_reset();
        }
        else
        {
            return 1;
        }

        print_state();
    }

    return 0;
}
