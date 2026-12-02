/* Compiled with DEC C on VAX (or host gcc for the reference); calls the GCC module. */
#include <stdio.h>
#include "u32.h"

static void show(const char *what, const u32 *v)
{
    printf("%-9s %08lX%08lX\n", what, (unsigned long)v[1], (unsigned long)v[0]);
}

int main(void)
{
    u32 a[2] = { 0x89ABCDEFUL, 0x01234567UL };
    u32 b[2] = { 0x12345678UL, 0x00000000UL };
    u32 c[2] = { 0xDEADBEEFUL, 0xFEEDFACEUL };
    u32 r[2], q[2], m[2];
    u32 acc[5] = { 0xFFFFFFFFUL, 0xFFFFFFFFUL, 0x00000001UL, 0x80000000UL, 0 };
    u32 big[4] = { 0xFFFFFFFFUL, 0x12345678UL, 0x9ABCDEF0UL, 0xFFFFFFFFUL };
    u32 carry;
    int i;

    u64mul(a, c, r);              show("mul", r);
    u64mul32(0xFFFFFFFFUL, 0xFFFFFFFFUL, r); show("mul32", r);
    u64mul32(0x80000001UL, 0x7FFFFFFFUL, r); show("mul32b", r);
    u64add(a, c, r);              show("add", r);
    u64shl(a, 13, r);             show("shl13", r);
    u64shr(c, 29, r);             show("shr29", r);
    u64divmod(c, b, q, m);        show("div", q); show("mod", m);
    carry = mpmuladd(acc, big, 4, 0xFEDCBA98UL);
    printf("mpmuladd  carry=%08lX r=", (unsigned long)carry);
    for (i = 4; i >= 0; i--) printf("%08lX", (unsigned long)acc[i]);
    printf("\n");
    return 1;
}
