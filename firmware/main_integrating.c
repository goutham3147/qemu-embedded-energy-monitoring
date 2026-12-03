
#include <limits.h>
#include <stdint.h>

#define SYSCTL_RCGC1  (*(volatile uint32_t *)0x400FE104)
#define SYSCTL_RCGC2  (*(volatile uint32_t *)0x400FE108)

#define GPIOA_DIR     (*(volatile uint32_t *)0x40004400)
#define GPIOA_AFSEL   (*(volatile uint32_t *)0x40004420)
#define GPIOA_DEN     (*(volatile uint32_t *)0x4000451C)
#define GPIOA_PCTL    (*(volatile uint32_t *)0x4000452C)

#define UART0_DR      (*(volatile uint32_t *)0x4000C000)
#define UART0_FR      (*(volatile uint32_t *)0x4000C018)
#define UART0_IBRD    (*(volatile uint32_t *)0x4000C024)
#define UART0_FBRD    (*(volatile uint32_t *)0x4000C028)
#define UART0_LCRH    (*(volatile uint32_t *)0x4000C02C)
#define UART0_CTL     (*(volatile uint32_t *)0x4000C030)

#define BUFFER_SIZE 48U
#define OVERLOAD_LIMIT 1500U
#define RESET_LIMIT 1400U
#define ACCUMULATOR_TRIP 9000000ULL

static uint64_t energy_wms = 0;
static uint64_t overload_accumulator = 0;

static uint8_t relay_on = 1;
static uint8_t protection_latched = 0;
static uint8_t have_valid_sample = 0;

static uint32_t latest_power = 0;

void uart_init(void)
{
    SYSCTL_RCGC1 |= (1U << 0);
    SYSCTL_RCGC2 |= (1U << 0);

    for (volatile int i = 0; i < 1000; i++);

    GPIOA_AFSEL |= 0x03;
    GPIOA_DEN   |= 0x03;
    GPIOA_DIR   |= 0x02;
    GPIOA_PCTL   = (GPIOA_PCTL & ~0xFFU) | 0x11U;

    UART0_CTL = 0;
    UART0_IBRD = 6;
    UART0_FBRD = 33;
    UART0_LCRH = 0x70;
    UART0_CTL = 0x301;
}

char uart_receive_char(void)
{
    while (UART0_FR & (1U << 4));
    return (char)(UART0_DR & 0xFF);
}

void uart_send_char(char c)
{
    while (UART0_FR & (1U << 5));
    UART0_DR = (uint32_t)c;
}

void uart_send_string(const char *str)
{
    while (*str)
        uart_send_char(*str++);
}

void uart_send_number(uint32_t num)
{
    char buffer[10];
    int i = 0;

    if (num == 0)
    {
        uart_send_char('0');
        return;
    }

    while (num > 0)
    {
        buffer[i++] = '0' + (num % 10U);
        num /= 10U;
    }

    while (i > 0)
        uart_send_char(buffer[--i]);
}

void uart_send_u64(uint64_t num)
{
    char buffer[20];
    int i = 0;

    if (num == 0)
    {
        uart_send_char('0');
        return;
    }

    while (num > 0)
    {
        buffer[i++] = '0' + (char)(num % 10ULL);
        num /= 10ULL;
    }

    while (i > 0)
        uart_send_char(buffer[--i]);
}

int parse_field(const char *buffer, int *index,
                uint32_t *value, char delimiter)
{
    uint32_t result = 0;
    int digits = 0;

    while (buffer[*index] >= '0' && buffer[*index] <= '9')
    {
        uint32_t digit =
            (uint32_t)(buffer[*index] - '0');

        if (result > (UINT32_MAX - digit) / 10U)
            return 0;

        result = result * 10U + digit;
        (*index)++;
        digits++;
    }

    if (digits == 0 || buffer[*index] != delimiter)
        return 0;

    if (delimiter != '\0')
        (*index)++;

    *value = result;
    return 1;
}

/* Parse current in amperes with up to three decimal places.
   Store the result as integer milliamps. */
int parse_current_milliamps(const char *buffer, int *index,
                            uint32_t *value)
{
    uint32_t whole = 0;
    uint32_t fraction = 0;
    uint32_t scale = 100;
    int digits = 0;
    int fractional_digits = 0;

    while (buffer[*index] >= '0' && buffer[*index] <= '9')
    {
        uint32_t digit = (uint32_t)(buffer[*index] - '0');

        if (whole > (1000U - digit) / 10U)
            return 0;

        whole = whole * 10U + digit;
        (*index)++;
        digits++;
    }

    if (digits == 0)
        return 0;

    if (buffer[*index] == '.')
    {
        (*index)++;

        while (buffer[*index] >= '0' && buffer[*index] <= '9')
        {
            if (fractional_digits >= 3)
                return 0;

            fraction +=
                (uint32_t)(buffer[*index] - '0') * scale;

            scale /= 10U;
            fractional_digits++;
            (*index)++;
        }

        if (fractional_digits == 0)
            return 0;
    }

    if (buffer[*index] != ',')
        return 0;

    (*index)++;

    if (whole > 1000U ||
        (whole == 1000U && fraction > 0U))
        return 0;

    *value = whole * 1000U + fraction;
    return 1;
}

void uart_send_current(uint32_t milliamps)
{
    uart_send_number(milliamps / 1000U);
    uart_send_char('.');

    uint32_t fraction = milliamps % 1000U;

    uart_send_char('0' + (fraction / 100U));
    uart_send_char('0' + ((fraction / 10U) % 10U));
    uart_send_char('0' + (fraction % 10U));
}

void send_energy(uint64_t energy)
{
    uint64_t micro_kwh = (energy + 1800ULL) / 3600ULL;

    uint32_t whole =
        (uint32_t)(micro_kwh / 1000000ULL);

    uint32_t fraction =
        (uint32_t)(micro_kwh % 1000000ULL);

    uart_send_number(whole);
    uart_send_char('.');

    uint32_t divisor = 100000U;

    while (divisor > 0)
    {
        uart_send_char(
            '0' + (fraction / divisor) % 10U
        );

        divisor /= 10U;
    }
}

void update_protection(uint32_t power, uint32_t elapsed_ms)
{
    uint64_t change;

    if (power > OVERLOAD_LIMIT)
    {
        change =
            (uint64_t)(power - OVERLOAD_LIMIT) * elapsed_ms;

        overload_accumulator += change;
    }
    else
    {
        change =
            (uint64_t)(OVERLOAD_LIMIT - power) * elapsed_ms;

        if (change >= overload_accumulator)
            overload_accumulator = 0;
        else
            overload_accumulator -= change;
    }

    if (overload_accumulator >= ACCUMULATOR_TRIP)
    {
        protection_latched = 1;
        relay_on = 0;

        uart_send_string(
            "OVERLOAD TRIPPED | Protection latched\r\n"
        );
    }
    else
    {
        relay_on = 1;
    }
}

int main(void)
{
    uart_init();

    char buffer[BUFFER_SIZE];
    int index = 0;
    int discard_line = 0;

    uart_send_string(
        "\r\nENERGY MONITORING SYSTEM - INTEGRATING PROTECTION\r\n"
    );

    uart_send_string("Overload reference: 1500 W\r\n");
    uart_send_string("Accumulator trip threshold: 9000000 W.ms\r\n");
    uart_send_string("Reset threshold: 1400 W\r\n");
    uart_send_string("Accumulator starts at zero\r\n");
    uart_send_string("Send RESET for manual recovery\r\n");
    uart_send_string("Waiting for sensor readings...\r\n");

    while (1)
    {
        char c = uart_receive_char();

        if (discard_line)
        {
            if (c == '\n')
            {
                discard_line = 0;
                index = 0;
            }

            continue;
        }

        if (c == '\r')
            continue;

        if (c == '\n')
        {
            buffer[index] = '\0';

            if (index == 5 &&
                buffer[0] == 'R' &&
                buffer[1] == 'E' &&
                buffer[2] == 'S' &&
                buffer[3] == 'E' &&
                buffer[4] == 'T')
            {
                if (protection_latched &&
                    have_valid_sample &&
                    latest_power <= RESET_LIMIT)
                {
                    protection_latched = 0;
                    relay_on = 1;

                    /* Start a fresh protection cycle. */
                    overload_accumulator = 0;

                    uart_send_string(
                        "MANUAL RESET ACCEPTED | Relay: ON\r\n"
                    );
                }
                else if (protection_latched)
                {
                    uart_send_string(
                        "RESET REJECTED | Power must be <= 1400 W\r\n"
                    );
                }
                else
                {
                    uart_send_string(
                        "RESET NOT REQUIRED | Relay is not latched\r\n"
                    );
                }
            }
            else
            {
                uint32_t voltage = 0;
                uint32_t current_ma = 0;
                uint32_t elapsed_ms = 0;

                int i = 0;

                int valid =
                    parse_field(buffer, &i, &voltage, ',') &&
                    parse_current_milliamps(buffer, &i, &current_ma) &&
                    parse_field(buffer, &i, &elapsed_ms, '\0') &&
                    buffer[i] == '\0';

                if (valid &&
                    voltage <= 1000U &&
                    current_ma <= 1000000U &&
                    elapsed_ms > 0U &&
                    elapsed_ms <= 60000U)
                {
                    uint32_t power =
                        (uint32_t)(((uint64_t)voltage * current_ma + 500ULL)
                                   / 1000ULL);

                    latest_power = power;
                    have_valid_sample = 1;

                    if (!protection_latched)
                    {
                        update_protection(power, elapsed_ms);
                    }

                    if (relay_on)
                    {
                        energy_wms +=
                            (uint64_t)power * elapsed_ms;
                    }

                    uart_send_string("Voltage: ");
                    uart_send_number(voltage);

                    uart_send_string(" V | Current: ");
                    uart_send_current(current_ma);

                    uart_send_string(" A | Power: ");
                    uart_send_number(power);

                    uart_send_string(" W | Accumulator: ");
                    uart_send_u64(overload_accumulator);

                    uart_send_string(" W.ms | ");

                    if (protection_latched)
                    {
                        uart_send_string(
                            "Relay: OFF | Status: OVERLOAD LATCHED"
                        );
                    }
                    else if (power > OVERLOAD_LIMIT)
                    {
                        uart_send_string(
                            "Relay: ON | Status: OVERLOAD INTEGRATING"
                        );
                    }
                    else if (overload_accumulator > 0)
                    {
                        uart_send_string(
                            "Relay: ON | Status: ACCUMULATOR DRAINING"
                        );
                    }
                    else
                    {
                        uart_send_string(
                            "Relay: ON | Status: NORMAL"
                        );
                    }

                    uart_send_string(" | Energy: ");
                    send_energy(energy_wms);
                    uart_send_string(" kWh\r\n");
                }
                else
                {
                    uart_send_string(
                        "Invalid input. Use voltage,current,time_ms\r\n"
                    );
                }
            }

            index = 0;
        }
        else if (index < BUFFER_SIZE - 1U)
        {
            buffer[index++] = c;
        }
        else
        {
            index = 0;
            discard_line = 1;

            uart_send_string(
                "Input too long; line discarded\r\n"
            );
        }
    }
}
