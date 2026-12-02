# Mixed build: GNU C 2.7.1 compute module + DEC C program + DEC C RTL

Tested 2026-12-02 on the emulated MicroVAX 3900, OpenVMS VAX V7.3, Compaq C
V6.4-005, GNU C 2.7.1 (gcc-vms 2.3.0, see `../longlong/RESULTS.md`).

**Result: it works.** A GCC-compiled module doing 64-bit arithmetic, called from a
DEC C main program and linked against the DEC C RTL (DECC$SHR), produced output
identical to the host reference on all 9 tests (`expected.txt` vs `vax-output.txt`).

## Recipe

```
$ GCC U64OPS.C /OPTIMIZE                       ! pure-computation module, uses long long
$ CC MAIN.C                                    ! everything else, DEC C as normal
$ LINK MAIN, U64OPS, GNU_CC:[000000]GCCLIB/LIBRARY
```

No VAXCRTL. The link map (`mixed.map`) shows:

| From | What |
| --- | --- |
| `MAIN` (DEC C V6.4-005), `U64OPS` (GNU CC 2.7.1) | The two objects |
| `GCCLIB.OLB` | Only `L_LSHRDI3`, `L_UDIVDI3`, `L_UMODDI3`, `L_UDIV_W_SDIV` (64-bit helpers) and `GCCLIB` (VAX MACRO `_udivsi3`/`_umodsi3`/`_lshrsi3`), none of which call the C RTL |
| Shareable images | `DECC$SHR`, `LIBRTL`, `UVMTHRTL`, `CMA$TIS_SHR`: the normal DEC C set |
| Problems | No undefined or multiply-defined symbols |

## Interface rules (what made it work, and what would break it)

1. **Only 32-bit words cross the boundary.** DEC C can't declare `long long`, so
   64-bit values are passed as `u32[2]` (`[0]` = low word). Both compilers use the
   VAX CALLS standard, so plain `int`/`long`/pointer arguments are fine.
2. **GCC modules must be pure computation: no C RTL calls.** DEC C programs bind to
   the RTL through `DECC$`-prefixed entry points; GCC-compiled calls to e.g. `memcpy`
   or `printf` would look for VAXCRTL names and either fail to link or drag VAXCRTL
   in alongside DECC$SHR. Check every link map: GCCLIB modules other than the
   arithmetic helpers, or any VAXCRTL reference, means a module broke this rule.
   (GCC can also emit implicit `memcpy`/`memset` for large struct copies. Avoid struct
   assignment of big structs in GCC modules, or check the map.) *Not yet tested:
   what an RTL call from a GCC module actually does at link time.*
3. **External names: use all-lowercase in GCC modules.** gcc-vms uppercases
   lowercase names (matching DEC C's default `/NAMES=UPPERCASE`), but its
   default `/CASE_HACK` adds a hash suffix to mixed-case names, which DEC C callers
   wouldn't match. *Mixed-case behaviour not tested here.*
4. **Timing (constant-time crypto).** In the GCC module:
   - 64x64 and 32x32→64 multiply: inline `EMUL`, branch-free ✔
   - 64-bit add (`ADDL2`/`ADWC`) and left shift (`ASHQ`): inline ✔
   - 64-bit `>>`, `/`, `%`: calls to gcclib helpers; division is data-dependent ✘
   - 32-bit unsigned `/` and `%` by a variable: `_udivsi3`/`_umodsi3` branch on the
     divisor (`BLEQ` on divisor ≤ 1 / top bit set) ✘
   Keep division and variable right shifts out of secret-dependent code; prefer
   constant shift counts and multiply/add/mask formulations. Whether `EMUL` itself is
   constant-time on real VAX hardware is unknown (the emulator tells us nothing).

## Files

`u32.h` (shared interface), `u64ops.c` (GCC module), `main.c` (DEC C driver),
`expected.txt` (host gcc), `vax-output.txt`, `mixed.map` (VAX linker map).
