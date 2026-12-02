/* Does 'long long' compile, and is it really 64 bits with correct arithmetic? */
#include <stdio.h>
typedef unsigned long long u64;
typedef long long s64;
static void show(const char *what, u64 v)
{
    printf("%-10s %08lX%08lX\n", what, (unsigned long)(v >> 32), (unsigned long)(v & 0xFFFFFFFFUL));
}
int main(void)
{
    volatile unsigned long a = 0xFFFFFFFFUL, b = 0x12345678UL;
    u64 x = (u64)a * b;                 /* 32x32 -> 64 */
    u64 y = ((u64)0x01234567 << 32) | 0x89ABCDEFUL;
    s64 n = -(s64)y;
    printf("sizeof(long long)=%d\n", (int)sizeof(s64));
    show("mul", x);
    show("add", x + y);
    show("sub", y - x);
    show("shl13", y << 13);
    show("shr29", y >> 29);
    show("sar29", (u64)(n >> 29));
    show("div", y / 0x12345UL);
    show("mod", y % 0x12345UL);
    show("neg", (u64)n);
    show("xor", x ^ y);
    printf("cmp %d %d\n", (int)(x > y), (int)(n < 0));
    return 1;
}
