#include <stdio.h>
#include <stdint.h>
int main(void)
{
    uint32_t a = 1;
    printf("stdint.h ok, sizeof(uint32_t)=%d\n", (int)sizeof(a));
#ifdef UINT64_MAX
    printf("UINT64_MAX defined\n");
#else
    printf("UINT64_MAX not defined\n");
#endif
    return 1;
}
