/* How does GCC 2.7.1 implement 64-bit ops on VAX? Inspect /MACHINE_CODE. */
typedef unsigned long long u64;
u64 mul64(u64 a, u64 b)  { return a * b; }
u64 mul32x32(unsigned long a, unsigned long b) { return (u64)a * b; }
u64 add64(u64 a, u64 b)  { return a + b; }
u64 shl64(u64 a, int n)  { return a << n; }
u64 shr64(u64 a, int n)  { return a >> n; }
u64 div64(u64 a, u64 b)  { return a / b; }
u64 mod64(u64 a, u64 b)  { return a % b; }
