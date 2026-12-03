#include <stdint.h>

#define SYSCTL_RCGC1 (*(volatile uint32_t *)0x400FE104)
#define SYSCTL_RCGC2 (*(volatile uint32_t *)0x400FE108)

#define GPIOA_DIR    (*(volatile uint32_t *)0x40004400)
#define GPIOA_AFSEL  (*(volatile uint32_t *)0x40004420)
#define GPIOA_DEN    (*(volatile uint32_t *)0x4000451C)
#define GPIOA_PCTL   (*(volatile uint32_t *)0x4000452C)

#define UART0_DR     (*(volatile uint32_t *)0x4000C000)
#define UART0_FR     (*(volatile uint32_t *)0x4000C018)
#define UART0_IBRD   (*(volatile uint32_t *)0x4000C024)
#define UART0_FBRD   (*(volatile uint32_t *)0x4000C028)
#define UART0_LCRH   (*(volatile uint32_t *)0x4000C02C)
#define UART0_CTL    (*(volatile uint32_t *)0x4000C030)

#define FAN_ON_LIMIT  30U
#define FAN_OFF_LIMIT 27U

static uint8_t fan_on = 0;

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

void process_temperature(uint32_t temperature)
{
    if (!fan_on && temperature >= FAN_ON_LIMIT)
        fan_on = 1;
    else if (fan_on && temperature <= FAN_OFF_LIMIT)
        fan_on = 0;

    uart_send_string("Temperature: ");
    uart_send_number(temperature);
    uart_send_string(" C | FAN_STATE=");
    uart_send_string(fan_on ? "ON" : "OFF");
    uart_send_string("\r\n");
}

int main(void)
{
    uart_init();

    uart_send_string("TEMPERATURE MONITOR STARTED\r\n");
    uart_send_string("Waiting for temperature readings...\r\n");

    while (1)
    {
        uint32_t temperature = 0;
        uint32_t digit;
        int valid = 1;
        int digits = 0;
        char c;

        while (1)
        {
            c = uart_receive_char();

            if (c == '\r')
                continue;

            if (c == '\n')
                break;

            if (c < '0' || c > '9' || digits >= 3)
            {
                valid = 0;
                continue;
            }

            digit = (uint32_t)(c - '0');
            temperature = temperature * 10U + digit;
            digits++;
        }

        if (valid && digits > 0 && temperature <= 100U)
            process_temperature(temperature);
        else
            uart_send_string("INVALID TEMPERATURE INPUT\r\n");
    }
}
