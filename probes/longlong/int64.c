/* The DEC-specific __int64 spelling. */
#include <stdio.h>
int main(void)
{
    __int64 v = 1;
    v <<= 40;
    printf("sizeof(__int64)=%d hi=%lu\n", (int)sizeof(v), (unsigned long)(v >> 32));
    return 1;
}
