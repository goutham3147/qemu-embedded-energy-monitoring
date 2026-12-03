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

#define SYST_CSR      (*(volatile uint32_t *)0xE000E010)
#define SYST_RVR      (*(volatile uint32_t *)0xE000E014)
#define SYST_CVR      (*(volatile uint32_t *)0xE000E018)

#define BUFFER_SIZE 48U
#define OVERLOAD_LIMIT 1500U
#define RESET_LIMIT 1400U
#define ACCUMULATOR_TRIP 9000000U
#define SYSTICK_RELOAD 11999U

static volatile uint64_t energy_wms = 0;
static volatile uint32_t overload_accumulator = 0;

static volatile uint8_t relay_on = 1;
static volatile uint8_t protection_latched = 0;
static volatile uint8_t have_valid_sample = 0;
static volatile uint8_t trip_report_pending = 0;

static volatile uint32_t latest_power = 0;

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

void systick_init(void)
{
    SYST_CSR = 0;
    SYST_RVR = SYSTICK_RELOAD;
    SYST_CVR = 0;
    SYST_CSR = 7U;
}

int uart_try_receive_char(char *received)
{
    if (UART0_FR & (1U << 4))
        return 0;

    *received = (char)(UART0_DR & 0xFFU);
    return 1;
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

/* Called by the Cortex-M3 SysTick exception every 1 ms. */
void SysTick_Handler(void)
{
    uint32_t power;

    if (!have_valid_sample)
        return;

    power = latest_power;

    if (relay_on && !protection_latched)
        energy_wms += power;

    if (protection_latched)
        return;

    if (power > OVERLOAD_LIMIT)
    {
        uint32_t excess = power - OVERLOAD_LIMIT;

        if (excess >= ACCUMULATOR_TRIP - overload_accumulator)
            overload_accumulator = ACCUMULATOR_TRIP;
        else
            overload_accumulator += excess;
    }
    else
    {
        uint32_t reduction = OVERLOAD_LIMIT - power;

        if (reduction >= overload_accumulator)
            overload_accumulator = 0;
        else
            overload_accumulator -= reduction;
    }

    if (overload_accumulator >= ACCUMULATOR_TRIP)
    {
        protection_latched = 1;
        relay_on = 0;
        trip_report_pending = 1;
    }
}

static uint32_t irq_save(void)
{
    uint32_t state;

    __asm volatile(
        "mrs %0, primask\n"
        "cpsid i"
        : "=r"(state)
        :
        : "memory"
    );

    return state;
}

static void irq_restore(uint32_t state)
{
    __asm volatile(
        "msr primask, %0"
        :
        : "r"(state)
        : "memory"
    );
}

static void report_trip_if_pending(void)
{
    uint32_t state = irq_save();
    uint8_t pending = trip_report_pending;
    trip_report_pending = 0;
    irq_restore(state);

    if (pending)
        uart_send_string(
            "\r\nOVERLOAD TRIPPED | SysTick protection latched | Relay: OFF\r\n"
        );
}

static void report_status(void)
{
    uint32_t state = irq_save();

    uint32_t power = latest_power;
    uint32_t accumulator = overload_accumulator;
    uint8_t relay = relay_on;
    uint8_t latched = protection_latched;
    uint64_t energy = energy_wms;

    irq_restore(state);

    uart_send_string("STATUS | Power: ");
    uart_send_number(power);
    uart_send_string(" W | Accumulator: ");
    uart_send_number(accumulator);
    uart_send_string(" W.ms | Relay: ");

    uart_send_string(relay ? "ON" : "OFF");
    uart_send_string(" | Protection: ");
    uart_send_string(latched ? "LATCHED" : "NORMAL");

    uart_send_string(" | Energy: ");
    send_energy(energy);
    uart_send_string(" kWh\r\n");
}

static void process_line(char *buffer, int index)
{
    if (index == 5 &&
        buffer[0] == 'R' &&
        buffer[1] == 'E' &&
        buffer[2] == 'S' &&
        buffer[3] == 'E' &&
        buffer[4] == 'T')
    {
        uint32_t state = irq_save();

        if (protection_latched &&
            have_valid_sample &&
            latest_power <= RESET_LIMIT)
        {
            protection_latched = 0;
            relay_on = 1;
            overload_accumulator = 0;
            trip_report_pending = 0;

            irq_restore(state);

            uart_send_string(
                "MANUAL RESET ACCEPTED | Relay: ON\r\n"
            );
        }
        else if (protection_latched)
        {
            irq_restore(state);

            uart_send_string(
                "RESET REJECTED | Power must be <= 1400 W\r\n"
            );
        }
        else
        {
            irq_restore(state);

            uart_send_string(
                "RESET NOT REQUIRED | Relay is not latched\r\n"
            );
        }

        return;
    }

    if (index == 6 &&
        buffer[0] == 'S' &&
        buffer[1] == 'T' &&
        buffer[2] == 'A' &&
        buffer[3] == 'T' &&
        buffer[4] == 'U' &&
        buffer[5] == 'S')
    {
        report_status();
        return;
    }

    uint32_t voltage = 0;
    uint32_t current = 0;
    uint32_t sender_elapsed_ms = 0;

    int i = 0;

    int valid =
        parse_field(buffer, &i, &voltage, ',') &&
        parse_field(buffer, &i, &current, ',') &&
        parse_field(buffer, &i, &sender_elapsed_ms, '\0') &&
        buffer[i] == '\0';

    if (!valid ||
        voltage > 1000U ||
        current > 1000U ||
        sender_elapsed_ms == 0U ||
        sender_elapsed_ms > 60000U)
    {
        uart_send_string(
            "Invalid input. Use voltage,current,time_ms\r\n"
        );
        return;
    }

    uint32_t power = voltage * current;

    uint32_t state = irq_save();
    latest_power = power;
    have_valid_sample = 1;
    irq_restore(state);

    uart_send_string("Voltage: ");
    uart_send_number(voltage);

    uart_send_string(" V | Current: ");
    uart_send_number(current);

    uart_send_string(" A | Power: ");
    uart_send_number(power);

    uart_send_string(" W | Sender dt ignored: ");
    uart_send_number(sender_elapsed_ms);
    uart_send_string(" ms | ");

    report_status();
}

int main(void)
{
    uart_init();

    /* Explicit initialization because startup.s does not initialize .data/.bss. */
    energy_wms = 0;
    overload_accumulator = 0;
    relay_on = 1;
    protection_latched = 0;
    have_valid_sample = 0;
    trip_report_pending = 0;
    latest_power = 0;

    systick_init();

    char buffer[BUFFER_SIZE];
    int index = 0;
    int discard_line = 0;

    uart_send_string(
        "\r\nENERGY MONITORING SYSTEM - SYSTICK PROTECTION\r\n"
    );

    uart_send_string("SysTick interval: 1 ms\r\n");
    uart_send_string("SysTick reload: 11999\r\n");
    uart_send_string("Overload reference: 1500 W\r\n");
    uart_send_string("Accumulator trip threshold: 9000000 W.ms\r\n");
    uart_send_string("Reset threshold: 1400 W\r\n");
    uart_send_string("Sender elapsed_ms is ignored for timing\r\n");
    uart_send_string("Commands: RESET, STATUS\r\n");
    uart_send_string("Waiting for sensor readings...\r\n");

    while (1)
    {
        report_trip_if_pending();

        char c;

        if (!uart_try_receive_char(&c))
            continue;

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
            process_line(buffer, index);
            index = 0;
            continue;
        }

        if (index < BUFFER_SIZE - 1U)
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
