# DEC C on VAX: 64-bit integers and C99 features

Tested 2026-12-02 on the emulated MicroVAX 3900 (OpenVMS VAX V7.3) with
**Compaq C V6.4-005** (`__DECC_VER=60490005`), default qualifiers
(`/STANDARD=RELAXED`). Probe sources are in this directory; reproduce with
`vaxctl put` + `vaxctl run "CC x"`.

## 64-bit integers: not available

| Probe | Result |
| --- | --- |
| `long long` / `unsigned long long` | `%CC-E-NOLONGLONG, In this declaration, 64-bit integral types are not supported on this platform.` |
| `__int64` | Same `%CC-E-NOLONGLONG` |
| `1234567890123LL` literal | `%CC-W-INVALTOKEN` / `%CC-E-BADEXPR` |
| `<limits.h>` `LLONG_MAX` | Not defined |
| `<stdint.h>` | `%CC-F-NOINCLFILEF`, header doesn't exist |
| `<inttypes.h>` | Exists. On VAX `int64_t`/`uint64_t` are `struct { int __p1; int __p2; }` (real `__int64` only `#ifdef __ALPHA`); no arithmetic |
| Sizes | char 1, short 2, int 4, **long 4**, pointer 4 |

This confirms the memo's assumption "DEC C on VAX supports neither `long long`
nor `__int64`". The 64-bit work in Phase 1 (two-word types, e.g. SHA-256's length
counter, libtommath with 16-bit digits) is needed. TinySSH stays rejected.

Reference values for the arithmetic probe (`ll.c`), from the host, for when a
two-word `u64` implementation is tested on the VAX (also in `ll.expected`):

```
mul        12345677EDCBA988
add        13579BDF77777777
sub        EEEEEEEF9BE02467
shl13      68ACF13579BDE000
shr29      00000000091A2B3C
sar29      FFFFFFFFF6E5D4C3
div        00000100005B0020
mod        000000000000654F
neg        FEDCBA9876543211
xor        1317131064606467
```

## C99 features: mostly available

Compiled, linked and ran correctly with default qualifiers:

| Feature | Result |
| --- | --- |
| `//` comments | OK |
| Declarations after statements; `for (int i = 0; …)` | OK |
| Variadic macros (`__VA_ARGS__`) | OK |
| `<stdbool.h>` / `bool` | OK |
| `static inline` | OK |
| Designated initialisers (`.c = 3`, `[2] = 7`) | OK |
| Compound literals | OK |
| `__func__` | OK |
| Variable-length arrays | OK |
| `__STDC_VERSION__` | **Not defined** (`__STDC__` = 1), so don't gate on it |
| `snprintf` | **Compiles without any warning, then fails to link**: `%LINK-W-NUDFSYMS … SNPRINTF`. Not in the VMS 7.3 VAX C RTL. Needs a replacement in `vms/` (Dropbear uses it widely) |

So the planned C89 shims for the Dropbear port mainly need to cover **64-bit
integers** and **missing C RTL functions** (`snprintf` first; check `vsnprintf`,
`strlcpy`, `getaddrinfo`, etc. the same way). The C99 syntax mostly doesn't.

Caution: the snprintf case shows that calls to undeclared functions compile
silently by default. Build with warnings for implicit declarations enabled
(e.g. `/WARNINGS=ENABLE=(IMPLICITFUNC)`; exact message name unverified) so a
missing RTL function shows up at compile time and not as a link error.

`vms-inttypes.h` is an extract of the HP/Compaq header (from
`SYS$LIBRARY:DECC$RTLDEF.TLB`) for reference only. Don't commit it to a public repo.

## GNU C 2.7.1 (gcc-vms 2.3.0 kit): `long long` works

Tested 2026-12-02. Kit `kits/gcc-2.7.1/GCC-VMS-2_7_1.TAR` (Pat Rankin's VAX/VMS
build of gcc 2.7.1 + gas 2.6, 18-Nov-1995; from the vsm.com.au freeware mirror,
SHA-256 `e30cb783c799f794773e23840671fbf3e14b47df758ae81c02a10ea2c0523a32`;
unsigned third-party binaries). Installed privately in `DUA1:[GNU_CC]` on the
working disks (gone after `vaxctl reset`): upload `gcc/` with `.exe/.olb/.tlb`
binary and everything else ASCII, `@[.INCLUDE.VMS]VMS-HEADERS.COM` (~3 min),
`@DUA1:[GNU_CC]GCC_STARTUP.COM`, `GCC == "$GNU_CC:[000000]GCC.EXE"`. The kit's
IVP passes.

Build and link:

```
$ GCC LL.C
$ LINK LL, GNU_CC:[000000]GCCLIB/LIBRARY, SYS$LIBRARY:VAXCRTL/LIBRARY
```

| Probe | Result |
| --- | --- |
| `ll.c`: `long long` add/sub/mul/shift/arith-shift/div/mod/neg/xor/compare | **All 12 lines identical to the host reference** (`ll.vax-gcc271`) |
| `sizeof(long long)` | 8 (`long` is still 4) |
| `printf("%llx")`, `%lld` | **Not supported by VAXCRTL**: prints `lx` / `ld` literally |
| `__STDC_VERSION__` | 199409 (C89 + Amendment 1) |
| `LLONG_MAX` | Not defined in the kit's headers |

Code generation for 64-bit ops (`ops64.c`, `/OPTIMIZE /MACHINE_CODE`, see `ops64.gcc271.s`):

| Operation | Generated code |
| --- | --- |
| `a * b` (64x64) and `(u64)a * b` (32x32→64) | Inline `EMUL` + `MULL2`; the signed EMUL is corrected to unsigned with `EXTZV` of the sign bits: **no data-dependent branches** |
| `a + b` | Inline `ADDL2` + `ADWC` |
| `a << n` | Inline `ASHQ` |
| `a >> n` (unsigned) | Call `___lshrdi3` (gcclib) |
| `a / b`, `a % b` | Call `___udivdi3` / `___umoddi3` (gcclib), likely data-dependent timing; keep out of secret-dependent paths |

### What this means for the Dropbear port (to decide, not decided)

- gcc 2.7.1 removes the need for two-word 64-bit rewrites, and its multiply is
  branch-free, which is good for constant-time bignum and Poly1305-style code.
- But it links against **VAXCRTL**, the old C RTL, not the DEC C RTL (DECC$SHR) that
  `CC` uses. Socket, `select()`, PTD$ and file I/O behaviour would need re-checking
  under VAXCRTL, and mixing gcc objects with DEC C's RTL needs extra headers (a
  DECUS submission mentioned on comp.os.vms; not found).
- No C99 extras beyond gcc 2.7's GNU C extensions; `printf` can't format 64-bit
  values; it's an unmaintained 1995 compiler from unsigned binaries.
- A middle route: build only the crypto/bignum objects with gcc (pure computation,
  no RTL calls beyond memcpy-style helpers) and link them into a DEC C build. That
  would need testing that the calling conventions and gcclib helpers coexist with
  DECC$SHR.
