/* 32-bit word type shared by the GCC module and the DEC C caller.
   The interface passes only 32-bit words (DEC C on VAX has no 64-bit type). */
#ifndef U32_H
#define U32_H
#if defined(__x86_64__) || defined(__LP64__)
typedef unsigned int u32;
#else
typedef unsigned long u32;
#endif
/* 64-bit values cross the boundary as u32[2], little-endian words: [0]=low, [1]=high. */
void u64mul(const u32 *a, const u32 *b, u32 *r);          /* r = a*b mod 2^64 */
void u64mul32(u32 a, u32 b, u32 *r);                      /* r = a*b (full 64) */
void u64add(const u32 *a, const u32 *b, u32 *r);
void u64shl(const u32 *a, int n, u32 *r);
void u64shr(const u32 *a, int n, u32 *r);
void u64divmod(const u32 *a, const u32 *b, u32 *q, u32 *m);
u32  mpmuladd(u32 *r, const u32 *a, int n, u32 w);       /* r[0..n-1] += a*w; returns carry */
#endif
