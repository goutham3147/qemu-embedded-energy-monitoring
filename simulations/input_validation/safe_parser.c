#include <stdint.h>
#include <stdio.h>
#include <limits.h>

int parse_field(const char *buffer, int *index,
                uint32_t *value, char delimiter)
{
    uint32_t result = 0;
    int digits = 0;

    while (buffer[*index] >= '0' && buffer[*index] <= '9')
    {
        uint32_t digit = (uint32_t)(buffer[*index] - '0');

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

int parse_record(const char *buffer,
                 uint32_t *voltage,
                 uint32_t *current,
                 uint32_t *elapsed_ms)
{
    int index = 0;

    if (!parse_field(buffer, &index, voltage, ','))
        return 0;

    if (!parse_field(buffer, &index, current, ','))
        return 0;

    if (!parse_field(buffer, &index, elapsed_ms, '\0'))
        return 0;

    return buffer[index] == '\0' &&
           *voltage <= 1000U &&
           *current <= 1000U &&
           *elapsed_ms > 0U &&
           *elapsed_ms <= 60000U;
}

int main(void)
{
    const char *tests[] = {
        "230,2,2000",
        "220,3,2000",
        "230,,2000",
        "230,abc,2000",
        "-230,2,2000",
        "230,2",
        "230,2,2000,5",
        "4294967296,2,2000",
        "1001,2,2000",
        "230,2,0",
        "230,2,60001"
    };

    printf("=== ROBUST INPUT PARSER TEST ===\n\n");

    for (unsigned int i = 0; i < sizeof(tests) / sizeof(tests[0]); i++)
    {
        uint32_t v = 0, c = 0, t = 0;

        int valid = parse_record(tests[i], &v, &c, &t);

        printf("%-20s | %s\n",
               tests[i],
               valid ? "ACCEPTED" : "REJECTED");
    }

    return 0;
}
