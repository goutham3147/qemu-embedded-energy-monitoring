#include <stdio.h>
#include <string.h>

int main(void)
{
    char buffer[48];
    const char *valid = "230,2,2000";
    char oversized[80];

    memset(oversized, '9', sizeof(oversized) - 1);
    oversized[sizeof(oversized) - 1] = '\0';

    printf("=== INPUT LENGTH TEST ===\n");
    printf("Buffer capacity: 48 bytes\n");
    printf("Valid input length: %zu bytes\n", strlen(valid));
    printf("Oversized input length: %zu bytes\n", strlen(oversized));
    printf("Valid input fits: %s\n",
           strlen(valid) < sizeof(buffer) ? "YES" : "NO");
    printf("Oversized input exceeds buffer: %s\n",
           strlen(oversized) >= sizeof(buffer) ? "YES" : "NO");

    return 0;
}
