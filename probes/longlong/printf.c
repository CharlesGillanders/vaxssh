/* Does the C RTL printf understand %lld / %llx? */
#include <stdio.h>
int main(void)
{
    unsigned long long v = ((unsigned long long)0x01234567 << 32) | 0x89ABCDEFUL;
    printf("llx=[%llx] lld=[%lld]\n", v, -(long long)1234567890123LL);
    return 1;
}
