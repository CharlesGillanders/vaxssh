/* Compiled with GNU C 2.7.1 on VAX (or host gcc for the reference).
   Pure computation: no C RTL calls, so it doesn't care which RTL it is linked with. */
#include "u32.h"
typedef unsigned long long u64;

static u64 ld(const u32 *p) { return ((u64)p[1] << 32) | p[0]; }
static void st(u32 *p, u64 v) { p[0] = (u32)v; p[1] = (u32)(v >> 32); }

void u64mul(const u32 *a, const u32 *b, u32 *r) { st(r, ld(a) * ld(b)); }
void u64mul32(u32 a, u32 b, u32 *r)             { st(r, (u64)a * b); }
void u64add(const u32 *a, const u32 *b, u32 *r) { st(r, ld(a) + ld(b)); }
void u64shl(const u32 *a, int n, u32 *r)        { st(r, ld(a) << n); }
void u64shr(const u32 *a, int n, u32 *r)        { st(r, ld(a) >> n); }
void u64divmod(const u32 *a, const u32 *b, u32 *q, u32 *m)
{
    u64 x = ld(a), y = ld(b);
    st(q, x / y);
    st(m, x % y);
}
u32 mpmuladd(u32 *r, const u32 *a, int n, u32 w)
{
    u64 carry = 0;
    int i;
    for (i = 0; i < n; i++) {
        u64 t = (u64)a[i] * w + r[i] + carry;
        r[i] = (u32)t;
        carry = t >> 32;
    }
    return (u32)carry;
}
