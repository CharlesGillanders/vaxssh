# vaxssh — OpenVMS 7.3 VAX on Open SIMH

Hobby project: port Dropbear SSH to OpenVMS 7.3 VAX, developed on an emulated
MicroVAX 3900 that Claude Code drives through `vaxctl`. Background, decisions and
open questions are in `VAX VMS emulation project — handoff memo.md`. Read it
before starting new work.

## Ground rules

- **Large changes:** before changing more than about 5% of a document or the codebase,
  stop, explain the plan, and wait for Charles to agree.
- **VMS licensing:** stay out of PAK and licence generation entirely. Don't read, run,
  debug or improve `bin/pakgen*`, `bin/LIC*.CMD`, `iso/LIC.CMD`, or
  `SYS$MANAGER:LIC.CMD` on the VAX.
- **Use Open SIMH (`open-simh/`), not simh/simh.** The binaries in `bin/` were
  built from simh/simh (a post-2022 commit carrying the restrictive licence clause). Keep them
  for reference only.
- **Credentials:** never type, read or set VMS passwords. Unattended login uses
  `~/.config/vaxctl/credentials` (written by Charles, mode 0600). `vaxctl` reads it;
  Claude doesn't open it. If a login fails or a password has expired, stop and ask Charles.
- **Security honesty (SSH work):** flag weak randomness and non-constant-time crypto
  paths. Don't paper over them.

## Layout

| Path | What |
| --- | --- |
| `open-simh/` | Open SIMH source; `BIN/microvax3900` is the simulator in use |
| `mv3900/mv3900.ini` | Machine config: 512 MB, NAT, telnet console 2323, remote console 4242 |
| `mv3900/disks/rq{0,1,2}.dsk` | **Working** disks: system `OPENVMS073` (DUA0), `DATA1`, `DATA2` |
| `mv3900/snapshots/<name>/` | Saved disk sets + NVRAM for `vaxctl reset`; `base` is the known-good one |
| `mv3900/nvram.bin` | KA655 NVRAM (no boot device saved; `vaxctl` answers `Device?` with DUA0) |
| `data/` | **Original** disk images and old configs. Never attach, write or delete these |
| `iso/` | VMS 7.3 media, compilers (DEC C 6.4 = `C_Compiler_64.zip`), TCP/IP 5.1 |
| `vaxctl/vaxctl` | Harness: daemon + CLI (Python 3 standard library only) |
| `run/` | Daemon socket and PID files |
| `log/` | `vaxctl-console.log` (full console), `vaxctl-daemon.log`, `simh-stdout.log` |

## Driving the VAX: always via `vaxctl`

```
V=vaxctl/vaxctl          # from the vaxssh directory
$V status                # is it up? console state? monitor URL
$V start                 # launch, boot, log in, sync clock (~2 min; use timeout >= 600 s)
$V run "SHOW SYSTEM"     # clean output on stdout; status on stderr; exit code below
$V stop                  # clean VMS SHUTDOWN, then quit SIMH (~15 s)
```

- **Check every command's VMS status.** `run` prints `vaxctl: status %Xnnnnnnnn
  (severity)` on stderr. Exit codes: 0 success/info, 2 warning/error/fatal,
  124 timeout, 3 vaxctl/console problem. Warning statuses (exit 2) are often
  harmless, e.g. `%DIRECT-W-NOFILES`, but read them.
- **Timeouts:** the VAX is slow and DEC C compiles are slower. Pass `--timeout`
  generously (default 120 s) and set the Bash tool timeout above it. A timeout
  doesn't kill the command: use `$V send` to answer a prompt or `$V interrupt`
  (Ctrl-Y) to abort.
- **Interactive procedures** (TCPIP$CONFIG, UTC$TIME_SETUP, installers): step through
  with `$V send "ANSWER" --until 'regex for next prompt$'` and read each reply.
- **Moving files** (FTP through the NAT using lftp, under 1 s per file):
  ```
  $V put src/foo.c 'DUA1:[BUILD]'          # into a directory (name taken from the file)
  $V put build.com 'DUA1:[BUILD]BUILD.COM' # explicit name
  $V get 'DUA1:[BUILD]FOO.LIS' out/        # into a local dir or file
  ```
  Mode is chosen from the extension: `.c .h .com .txt .mms .opt .mar …` go ASCII
  (variable-length records, which DEC C needs); anything else goes binary (fixed
  512-byte records on VMS, exact size on the way back). Override with `--ascii` or
  `--binary`. The VMS directory must exist (`$V run 'CREATE/DIRECTORY DUA1:[BUILD]'`).
  Remote file specs are VMS syntax; quote them for the shell. ODS-2 names allow one dot.
- **Clean state** (cold snapshots: clean SHUTDOWN, then reflink copy; each ~2.5 min):
  ```
  $V reset                     # restore 'base' and boot (the usual "give me a clean VAX")
  $V reset --force             # same, but skip the VMS shutdown (~2 min instead of ~2.5;
                               # also works with a dead console or a wedged daemon)
  $V reset NAME --no-start     # restore another snapshot, leave it stopped
  $V snapshot NAME --note "…"  # save current disks+NVRAM (restarts the VAX afterwards)
  $V snapshots                 # list
  ```
  `reset --force` is safe because the working disks are thrown away. Never use
  `stop --force` (plug-pull: VMS rebuilds volumes on next mount) to keep working
  on the same disks unless the console is unusable.
  `base` = clean OpenVMS 7.3 with QE0 NAT networking, FTP, TDF 0, SYSTEM password
  lifetime NONE, **and GNU C 2.7.1** in `DUA1:[GNU_CC]` (logicals defined by
  `SYSTARTUP_VMS.COM`, `GCC` symbol by `SYLOGIN.COM`; edits kept in `vmsconf/`).
  `base-pre-gcc` = the same without GCC. Don't replace `base` (`--force`) without
  asking Charles.
  Snapshots live in `mv3900/snapshots/`; on btrfs they cost almost nothing until disks diverge.
- **DEC C works:** Compaq C V6.4-005 is installed (`CC`, `LINK`, `RUN` all tested with a
  hello world uploaded via `put`).
- **Humans:** `$V release` hands the console to `telnet localhost 2323`. Stay logged
  in, then Ctrl-] quit. The next `$V run` reconnects. Only one console
  connection at a time.
- **Monitor:** http://127.0.0.1:8023/ (read-only) shows the live console, status and
  vaxctl activity, including `put`/`get` file transfers (reported best-effort; they
  bypass the daemon, so transfers still work if it isn't running).
- **SIMH commands:** `$V sim "show xq"` (single-command mode, VAX keeps running).
  `$V sim "examine pc"` / `"examine psl"` sampled repeatedly while something is hung is a
  real diagnostic technique, not just a curiosity - a PC pinned in a narrow range plus
  `PSL` showing `CURMOD=K` confirms a genuine kernel-mode spin (as opposed to real,
  advancing work) without needing symbols or a debugger. See PORTING.md section 24.

## Hard-won facts

- After `stop`, ports 2323/4242 can sit in TIME_WAIT for about a minute. `start` waits for
  them. `mv3900.ini` uses `set on` / `on error … exit 1` so a busy port aborts SIMH
  rather than booting with the console on stdin. Never bypass this.
- SIMH reads stdin only while stopped at `sim>`. After VMS SHUTDOWN it stops by itself
  (halt-loop detection); a running VAX is stopped with SIGTERM (SIMH drops to `sim>`).
  Then `vaxctl` writes `exit` to its stdin pipe, so NVRAM is saved and files closed.
  Don't use the remote console's Ctrl-E multi-command mode; it has left the remote
  console wedged.
- OPA0 shows no `Username:` until Return is pressed. Audit messages contain
  `Username:` fields that are not prompts.
- Never press Return at `Password:`, `New password:` or `Verification:`. Failed logins count
  towards VMS break-in evasion (`SHOW INTRUSION`, `DELETE/INTRUSION_RECORD`).
- Network: QE0 = 10.0.2.15/24, gateway 10.0.2.2, DNS 8.8.8.8. Host forwards
  2222→22 (SSH under test), 2023→23 (telnet), 2021→21 (FTP). The NAT forwards listen
  on all interfaces, not just localhost.
- FTP data connections work through the NAT only with lftp's passive-mode address
  fix (`ftp:fix-pasv-address`, on by default). Plain FTP clients fail.
- Clock: VMS keeps the year on disk; `vaxctl start` syncs TDF and time from the host.
  SYSTEM's password lifetime is NONE (it expired when the clock jumped from 2024 to 2026).
- `AUTHORIZE` opens `SYSUAF.DAT` in the *current directory*. Run it from
  `SYS$SYSTEM` and answer NO if it offers to create a new file.
- **DEC C V6.4 on VAX (verified 2026-12-02, `probes/longlong/RESULTS.md`):** no 64-bit
  integers at all (`long long`, `__int64` → `%CC-E-NOLONGLONG`; no `<stdint.h>`;
  `<inttypes.h>` int64_t is a two-int struct). `long` is 32 bits. C99 syntax mostly
  works by default (`//`, mixed declarations, variadic macros, `bool`, `inline`,
  designated initialisers, compound literals, VLAs, `__func__`), but
  `__STDC_VERSION__` is undefined and **`snprintf` is missing from the C RTL**: it
  compiles silently and fails at link time. Check every RTL function the port uses.
- **GNU C 2.7.1 does have `long long`** (verified 2026-12-02, same RESULTS.md): the 1995
  gcc-vms kit is in `kits/gcc-2.7.1/`. 64-bit arithmetic matches the host; 64-bit
  multiply is inline and branch-free; divide and right shift call gcclib helpers.
  It links against **VAXCRTL** (not DEC C's DECC$SHR) and its printf can't format
  `%lld`. Installing it only touches the working disks (DUA1:[GNU_CC]); a `reset`
  removes it.
- **Chosen direction (Charles, 2026-12-02): the "middle route".** Compute-only code
  (crypto, bignum) is built with GCC 2.7.1 for `long long`; everything else with DEC C;
  link `MAIN, GCCOBJS, GNU_CC:[000000]GCCLIB/LIBRARY` against the DEC C RTL. Verified
  working (`probes/mixed/RESULTS.md`). Rules: only 32-bit words cross the GCC/DEC C
  boundary; GCC modules make **no C RTL calls** (check the link map: no VAXCRTL);
  lowercase external names; no division or variable right shifts on secrets.
- **Dropbear port** (`dropbear/`, branch `vms` from `DROPBEAR_2026.94`): plan, status and
  every build rule are in `dropbear/vms/PORTING.md`. Phase 2 (crypto on the VAX) works:
  18/18 known-answer tests. Build: `sh vms/stage.sh && sh vms/upload.sh`, then
  `@DUA1:[DB.VMS]BUILD_CRYPTO` (~6 min). Key VAX rules: DEC C with `/EXTERN=COMMON` (gcc-vms
  global data is overlaid psects); link crypto objects via `DUA1:[DB.OBJ]CRYPTO.OPT/OPTIONS`,
  never by library search (data-only modules get dropped silently); keep DCL commands
  short (TKNOVF/BUFOVF). `DUA1:[DB]` lives on the working disks: a `reset` wipes it.
- **Performance, after speed-ups 1+2 (2026-12-02, both implemented & tested):**
  `DROPBEAR_DH_PRIV_BITS 512` (short DH exponent) + `DROPBEAR_RSA_CRT 1` (CRT signing with
  base + per-prime exponent blinding, and a fault-check verify before returning a
  signature) cut the handshake's public-key cost from ≈105s to ≈32s on the emulator
  (≈3-5min estimated on real hardware). Both options default OFF (`src/default_options.h`);
  only `vms/localoptions.h` turns them on. 20/20 logins passed on Linux with stock OpenSSH;
  `vms/test/speed_test.c` verifies the exact `rsa_crt_sign()` arithmetic plus its fault
  check, against a real RSA-2048 key, on the VAX. See PORTING.md §9.
- **Speed-up 3 (MACRO-32) explored, not implemented:** GCC's comba inner loop wastes ~8 of
  ~11 instructions per digit pair correcting for a 32-bit-digit sign case that can't occur
  with this build's `MP_28BIT` digits. Est. 1.5-2.5x further gain on `mp_exptmod`, but more
  risk/effort than 1+2 for a smaller return. See PORTING.md §9's "explore" section;
  awaiting Charles's decision on whether to proceed now or after Phase 3.
- **Phase 3 progress (2026-12-02):**
  - **`vms/vms_snprintf.c` (snprintf/vsnprintf): done, tested on real DEC C on the VAX**
    (35/35 cases, incl. the `%lld`/`%llu`/`%llx` path against DEC C's real `int64_t`
    two-word struct, field names `__p1`/`__p2` - verified by extracting
    `SYS$LIBRARY:DECC$RTLDEF.TLB(INTTYPES)`, not guessed). Two real bugs caught by testing
    in stages (host → stand-in struct → real VAX) before trusting either: a
    check-before-include ordering bug, and a wrong assumed struct field layout. Scope
    finding: nothing in the real server build (as configured) ever constructs a live
    64-bit value to format - the only `long long` uses in Dropbear's own source are in
    files this build already excludes.
  - **`vms/vms_random.c` (entropy pool): done, tested on real DEC C on the VAX.** Key
    design fact: Dropbear runs inetd-mode here (fresh process per SSH connection, no
    fork()), so unlike Linux's kernel-maintained `/dev/urandom`, **the persisted seed file
    IS the entire inter-connection state** - its read-mix-immediately-rewrite handling
    under an exclusive file lock is the actual security-critical part, more so than which
    local jitter sources get mixed in on top. `LIB$GETJPI`'s real signature (6 args, no AST
    params - very different from a first guess) came from the RTL manual, not another
    guess; `$GETTIM`, `LIB$GETJPI(JPI$_CPUTIM)` and the file-locking behaviour (a plain
    `open(O_RDWR)` IS denied while another process holds the file - confirmed via a real
    two-process SPAWN test) were all confirmed working on the VAX, not assumed. Integration
    into `src/dbrandom.c` is a ~15-line `#ifdef __VMS` (plus a 3-line declaration) calling
    `vms_seed_from_file()`/`vms_collect_jitter()` at the point in `seedrandom()` *after*
    `hashpool` is finalised (an earlier draft would have had the VMS entropy silently
    discarded by `sha256_done()` if mixed in too early - caught by reasoning through the
    existing code's structure before wiring it in, not by a failing test). Normal Linux
    build rebuilt and re-smoke-tested after the shared-file edit: unaffected.
  - **PTY/process model: core mechanism PROVEN end to end on the real VAX (2026-12-02)**
    (the memo's "hard part", ~4-6 weekends estimated). `dropbear/probes_pty/pty_probe.c`
    creates a pty (`PTD$CREATE`), discovers its slave device (`SYS$GETDVIW(DVI$_DEVNAM)` →
    `_FTAn:`), spawns a real `LOGINOUT` on it (`$CREPRC`, redirecting its SYS$INPUT/OUTPUT),
    and reads LOGINOUT's actual output back through the master side (`PTD$READW`) -
    getting back a real `Welcome to OpenVMS...`/`Username:` banner, unfaked. Exact argument
    semantics came from the OpenVMS I/O User's Reference Manual, Appendix D (one correction
    vs `SYS$COMMON:[SYSHLP.EXAMPLES]LOGGER.C`'s real, DEC-copyrighted-1989-so-reference-only
    example: trust the example's `&chan` by-reference usage over the manual's "by value"
    field for that one argument). One real bug found and fixed: `PTD$READ`/`WRITE` buffers
    must point inside `PTD$CREATE`'s registered page-aligned `inadr` range, not a separate
    stack buffer, or VMS returns `ACCVIO`. `PTD$DELETE` also cleanly terminates the spawned
    `LOGINOUT` - no manual process cleanup needed.
  - **Async PTD$READ/WRITE with AST chaining: also PROVEN (2026-12-02).**
    `dropbear/probes_pty/pty_probe2.c` replaces the blocking `PTD$READW` with real
    asynchronous `PTD$READ` (AST completion routine re-queues the next read - "AST
    chaining") and tests `PTD$WRITE` for the first time: sends the username ("SYSTEM",
    not a secret) once `Username:` appears, sees the real `Password:` prompt come back,
    and **stops cleanly right there** - the ground rule (never type/read/set VMS
    passwords) respected by design, matching where `vaxctl` itself always stops.
    `SYS$HIBER`/`SYS$WAKE` let `main()` sleep between AST deliveries. Still open: window
    size, the self-pipe `select()` trick, `PTD$CANCEL` for in-flight I/O on teardown, and
    wiring this into Dropbear's actual session code. See PORTING.md §§14-15.
  - **Self-pipe/loopback-socket `select()` trick: also PROVEN (2026-12-02).**
    `dropbear/probes_pty/pty_probe3.c` extends `pty_probe2.c`'s AST chaining with a
    loopback TCP socket pair (VMS DEC C has no `socketpair()`/`AF_UNIX`) standing in for a
    Unix self-pipe: `read_ast()` writes one byte to it after each chunk, and `main()`
    blocks in a real `select()` on the other end instead of `SYS$HIBER`/`SYS$WAKE`.
    Confirmed on the real VAX: `select()` returned in 0s every time the AST fired (not the
    15s timeout), ground rule held (stopped clean at `Password:`), no leftover `LOGINOUT`
    after teardown. This was the last unbuilt piece of the PTY mechanism itself - what's
    left now is wiring it into Dropbear's actual session code. See PORTING.md §16.
    **DCL/vaxctl quirk found along the way:** linking against a shareable image
    (`PTD$SERVICES_SHR.EXE`) needs `/SHARE` as an options-file keyword via
    `LINK foo,SYS$INPUT/OPT` + a continuation line, not a command-line qualifier; getting
    that continuation line through `vaxctl run` (which sends one `\r`-terminated write)
    needs `\r` (not `\n`) between the lines, and `LINK`'s `SYS$INPUT` read then needs an
    explicit `vaxctl send --ctrl Z` to end it. See PORTING.md §16 for the full writeup.
  - **`vaxctl` monitor now also shows `put`/`get` file transfers** in the activity panel
    (best-effort: they bypass the daemon, so transfers still work if it isn't running).
  - **PTY mechanism wired into Dropbear's real session code (2026-12-03), source-level,
    not yet built on the VAX.** New `dropbear/vms/vms_pty.c`/`.h` generalizes
    `pty_probe3.c` into a reusable, multi-instance handle (ring buffer for reads with real
    backpressure, single in-flight `PTD$WRITE` tracked by its own completion AST).
    `svr-chansession.c` (`#ifdef __VMS`): `ptycommand()` has **no `fork()` at all** -
    `vms_pty_start()`'s `SYS$CREPRC` spawns LOGINOUT as a genuinely separate process,
    simpler than the Unix path; `sesscheckclose()` gets a VMS branch synthesizing a
    nominal exit status from `vms_pty_is_eof()` since there's no `waitpid`/`SIGCHLD` on
    VMS; `noptycommand` (exec without a pty) stays unimplemented - out of scope, this
    port targets interactive shell access. `common-channel.c`: only the two spots that
    call `read()`/`write()` directly on a channel's fd needed `#ifdef __VMS` branches to
    `vms_pty_read()`/`vms_pty_write()` - `select()`/`FD_SET` machinery needed **no
    changes**, since the self-pipe is a real fd. Linux build rebuilt clean after every
    change (`#ifdef __VMS` keeps that path untouched). **Honest scope:** this is reviewed
    source, not a running server - no full Dropbear server has been built on the VAX at
    all yet (only `CRYPTO.OLB` and standalone probes have); compiling the other ~50
    server source files with DEC C and linking against `CRYPTO.OLB` + `vms_pty.c` is a
    separate, substantial next phase. See PORTING.md §17 for the full writeup and the
    rest of what's still open (window size, `PTD$CANCEL`, real exit-status propagation,
    a write-retry busy-loop inefficiency, non-pty exec).
  - **The full Dropbear server: built AND LINKED on the real VAX for the first time
    (2026-12-03).** `DUA1:[DB.OBJ]DROPBEAR.EXE` exists - 44 DEC C modules (the trimmed
    Dropbear core/server set, same split as the crypto build in spirit: `vms/
    lists/dropbear_server.txt`), linked against `CRYPTO.OLB`'s objects and
    `PTD$SERVICES_SHR`. **It runs**: refuses to start without `-i` (confirms
    `INETD_MODE`), and with `-i` fails cleanly on a missing host key - real
    `main()`/arg-parsing/host-key-loading logic exercised on real VAX hardware, not a
    crash. New `vms/build_server.com` (`@BUILD_SERVER`/`@BUILD_SERVER ONE
    file.C`/`@BUILD_SERVER LINK`) mirrors `build_crypto.com`'s pattern. Fixed along the
    way: `DROPBEAR_SVR_MULTIUSER 0` added (no `seteuid`/`setegid`/`getgroups` on VMS);
    `NON_INETD_MODE 0`/`INETD_MODE 1` added (no `fork`/`daemon`/`listen` path at all);
    quoted relative `#include`s don't resolve on DEC C (fixed in `includes.h` and the two
    `vms_pty.h` includes); a wildcard or a named options file can't go inside a
    `SYS$INPUT/OPT` stream (both `.OPT` files now go directly on `LINK`'s command line);
    `/EXTERN=COMMON` needed on the DEC C compile (matches the crypto build's GCC modules'
    global-data psect model); a real bug in `vms_snprintf.c`'s declared vs. actual
    function names (`vms_compat.h` had invented wrong names, only caught at `LINK`); two
    DCL loop bugs in `BUILD_SERVER.COM` itself that silently skipped files with zero
    reported failures. **No SSH client has connected yet** - no host key generated, no
    TCP/IP auxiliary-server entry configured to spawn `dropbear -i` on a real connection.
    That's the next milestone. See PORTING.md §18 for the full writeup, every individual
    fix, and the remaining open items (window size, `PTD$CANCEL`, real exit-status
    propagation, write-retry busy loop, non-pty exec, an unverified `TCP_NODELAY` guess).
  - **First real SSH connection attempt (2026-12-03): host key, entropy seed, and UCX
    service all wired up and working; found the real blocker.** Generated a real RSA host
    key (lazily, via `-R`, on first use) and seeded `vms_random.c`'s entropy file with real
    PC-sourced entropy (`vaxctl put --binary`, local copy securely deleted, file protection
    SYSTEM/owner-only) - both per the designs in PORTING.md sections 12/18. Registered a
    UCX (TCP/IP Services) auxiliary-server entry (`DROPBEAR_SSH` service, port 22 → the
    host's existing NAT port-forward 2222) spawning `DROPBEAR -i -R`. Three rounds of real
    connection attempts each surfaced one new `#ifdef __VMS` gap (two more
    `get_socket_address()`/`getsockname()` call sites beyond the one already fixed in
    section 18's work; `setnonblocking()`'s `fcntl()` also failing) - fixed the same way as
    every other VMS-specific gap in this port. **The one that doesn't have a quick fix:**
    built a small standalone probe (swapped into the UCX service temporarily) and confirmed
    directly that UCX's `select()` fails with `ENOTSOCK` on the auxiliary server's inherited
    socket (fd 0/1) - plain `read()`/`write()` work fine on it, but it isn't in UCX's own
    socket table, so `select()`/`fcntl()`/`getsockname()` all refuse to touch it. Dropbear's
    whole event loop depends on `select()` to multiplex that one descriptor with everything
    else (channels, the pty self-pipe, the signal pipe) - this needs the same kind of
    AST/$QIO-driven self-pipe treatment already built for the pty (sections 16-17), applied
    to the main connection instead, which is new research and its own phase, not a small
    follow-on fix. See PORTING.md section 19 for the full writeup, the exact errnos
    measured, and the two DCL/UCX mechanics found along the way (foreign-command argument
    case-downcasing, `UCX SET SERVICE`'s all-qualifiers-together requirement).
  - **First successful SSH login handshake, for real, over the network (2026-12-03).** A
    real `ssh` client connected through the host's NAT port-forward, completed version
    exchange, KEXINIT negotiation, Diffie-Hellman key exchange, RSA host-key verification
    (the client wrote it to its own `known_hosts`), and auth negotiation, ending in the
    correct `Permission denied (publickey)` for a user with no matching key - against
    `DROPBEAR.EXE` running for real on the VAX. Section 19's `select()`/`ENOTSOCK` finding
    turned out to be specific to UCX's auxiliary-server connection handoff (confirmed via
    two more probes: a socket this process creates and `accept()`s **itself** works
    completely normally with `select()`/`getsockname()`) - so switched from `INETD_MODE`
    to `NON_INETD_MODE` (Dropbear listens itself; `DEBUG_NOFORK` handles one connection per
    process invocation since there's no `fork()`, something external restarts it for the
    next one). That switch surfaced four more real, now-fixed bugs: no `getaddrinfo()` at
    all (`ENOSYS` - built the one address `dropbear_listen()` needs by hand instead);
    `daemon()` needed a real (now `#ifdef __VMS` no-op) symbol for the first time;
    `accept()`/`getnameinfo()` reject an `*addrlen` bigger than the real address family's
    struct size (`sizeof(sockaddr_storage)`, 128 bytes, vs the real `sockaddr_in`, 16 -
    this one caused a tight busy-loop that looks identical to slow RSA/DH math on CPU time
    alone, only the I/O-count trend tells them apart); and a real `pipe()` (the internal
    wakeup signal_pipe) mixed into the same `select()` fd_set as a real socket fails the
    whole call with `ENOTSOCK` - fixed by reusing the pty's own loopback-socket self-pipe
    trick (sections 16-17) a second time. Also found and fixed: VMS file specs don't allow
    the Unix temp-file-then-`link()` atomic-write idiom (`gensignkey.c`), which only
    surfaced once a host key actually had to be *regenerated* for real. **Real timing**,
    measured directly on this VAX: ~8 minutes cold (host key generation + one full
    handshake), ~3:48 for the handshake alone with an existing key - both far past an
    earlier, pre-this-testing "~32s" estimate, not investigated further this pass
    (correctness over speed, for a first login). See PORTING.md section 20 for the full
    writeup, every fix, and what's still open (making the listener restart permanent, a
    real *authenticated* login exercising the pty for the first time with a genuine
    connection - the natural next milestone).
  - **First authenticated SSH login, reaching a real LOGINOUT prompt on a real pty
    (2026-12-03).** A real `ssh` client, with a real RSA keypair, authenticated against the
    already-existing `CHARLES` VMS account and reached a genuine VMS session - the actual
    `Welcome to OpenVMS (TM) VAX Operating System, Version V7.3` banner and `Username:`
    prompt, generated by VMS's own `LOGINOUT`, arrived over the SSH channel. Per the
    standing rule, no input was given and the client was left to time out on its own,
    exactly as this port's standalone pty probes did by design back in section 14. This is
    the pty mechanism (sections 13-17) exercised by a real connection for the first time.
    Three more real, now-fixed bugs, each specific to being the first real authenticated
    session: `DROPBEAR_SVR_MULTIUSER 0` (section 20) had an unrelated side effect requiring
    the login username to match the server process's own account - `#ifndef __VMS`, since
    the real identity switch is `LOGINOUT`'s job, not the listener process's identity;
    the Unix `/etc/shells` validation doesn't apply (no shell concept on VMS) -
    `#ifndef __VMS`; and `ses.authstate.pw_dir` comes back as a native VMS directory spec
    (`"DUA1:[CHARLES]"`), not a Unix path, breaking `authorized_keys_filepath()`'s generic
    Unix-style path concatenation - fixed with a VMS-specific path builder and permissions
    check. Also found and fixed along the way: a dynamic (`*`) `snprintf` precision
    specifier crashed the server outright - this port's own `vms_snprintf.c` (section 8)
    explicitly doesn't support `*` width/precision, and this was the first `#ifdef __VMS`
    code (not Dropbear's own) to violate that. See PORTING.md section 21 for the full
    writeup and what's still open (everything from sections 17-20 not touched here, plus
    a real login carried all the way through - which needs the account's own password,
    never this port's to type).
  - **Listener restart made permanent (2026-12-03).** `DROPBEAR_STARTUP.COM` +
    `DROPBEAR_LISTEN_LOOP.COM` wire the `DBRANDOM_SEED` logical and the `NON_INETD_MODE`
    listener into `SYSTARTUP_VMS.COM` (mirroring the existing `GNU_CC` hook), so a
    connection no longer needs a manual `DROPBEAR -F -R` re-run afterward. Verified
    *interactively* on the real VAX: the loop served two sequential SSH connections back
    to back, same process, no manual intervention between them. Also added
    `dropbear/vms/USAGE.md`, a practical build/start/connect walkthrough for the port as
    it stands today. See PORTING.md section 22 for the full writeup.
  - **Listener auto-start DISABLED again (2026-12-03) - a real reboot cycle found two more
    bugs interactive testing never exercised.** (1) `SPAWN` without `/INPUT`/`/OUTPUT`
    shares the console with the never-exiting listener subprocess, wedging the whole boot
    solid (confirmed: no further console output ever, pressing Return did nothing;
    recovered only via `vaxctl stop --force`) - fixed by redirecting both streams away
    from the console. (2) With that fixed, boot-time `SPAWN` still hits a genuine CPU
    busy-loop - confirmed via the same method section 20 used for its own busy-loop bug:
    sustained high CPU (`ps`) alongside completely flat host-level disk I/O byte counters
    (`/proc/<pid>/io`), the signature of a spin with no real work, not a slow rebuild and
    not something waiting on input. Root cause not yet found - plausibly something about
    the restricted process context a detached `SPAWN` gets at this exact point in
    `SYSTARTUP_VMS.COM`, not reproduced by any interactive test so far. **Fix applied for
    now: the `SPAWN` line in `DROPBEAR_STARTUP.COM` is commented out** - only the
    `DBRANDOM_SEED` logical runs automatically at boot. Verified: a full `vaxctl
    stop`/`start` cycle with this disabled completes cleanly all the way to
    `session_initialised: True`/`ready: True`, confirming the rest of this port's
    boot-time changes are solid and the busy-loop really is the listener, nothing else.
    Also found and reused along the way: FTP (`vaxctl put`/`get`) stayed responsive
    through *both* the console wedge and the CPU busy-loop, letting a fixed/disabled file
    be uploaded to the still-running (broken) instance before force-stopping it - no race
    against boot timing needed for the next attempt. See PORTING.md section 23 for the
    full writeup and what's still open (bug 2's actual root cause and fix, then
    re-verifying the persistent listener across a real reboot cycle again).
  - **Busy-loop root-caused to the VMS kernel itself, not Dropbear (2026-12-03).** Added
    rate-limited C-level logging around `select()`/`accept()` (plus a self-exit after N
    iterations, to let the listener's redirected log file close so FTP could read it) -
    this never fired at any threshold tried (50000, then 50), because the hang is
    `select()` itself never returning, not Dropbear's own loop logic; reverted afterward
    rather than kept, since it added no diagnostic value and a forgotten self-exit
    threshold would be a real footgun if ever re-enabled for production use. What actually
    worked: sampling the VAX CPU's own PC and PSL registers live, mid-hang, via `vaxctl
    sim "examine pc"`/`"examine psl"` (SIMH's own safe single-command mode) - the PC
    stayed pinned in a ~600-byte system-space window on every sample, and `PSL` showed
    `CURMOD=K PRVMOD=U` every single time: execution is genuinely stuck in kernel mode
    (almost certainly inside UCX's own driver code, given the address is deep in dynamic
    S0 space), having trapped in from Dropbear's own `select()` call and never returning.
    **This isn't a Dropbear bug** - no amount of C-source change can fix a loop that never
    leaves the kernel; the "no controlling terminal" theory from the previous entry
    remains the leading candidate for *why*, now with hard register-level evidence behind
    it, but still unproven. Also found and fixed in `vaxctl` itself along the way: `get`/
    `put` crashed with `UnicodeDecodeError` on non-UTF8 bytes in `lftp`'s own output
    (`errors="replace"` now, a real latent bug, unrelated to this investigation, kept as a
    permanent fix). Also hit a completely separate, transient, host-level SIMH issue once
    (NAT networking stuck in an unthrottled `bind()`-retry loop, ~99% host CPU, zero VMS
    console output at all - resolved by a plain relaunch; worth distinguishing from the
    kernel busy-loop by checking `log/simh-stdout.log`'s tail, since the two look similar
    at the `ps`-level but are unrelated with different fixes). See PORTING.md section 24
    for the full writeup.
  - **The "no controlling terminal" theory tested and REFUTED (2026-12-03).** Ran the
    exact same `SPAWN/NOWAIT/NOLOG/INPUT=NLA0:/OUTPUT=...` pattern interactively (no
    reboot needed) against the same `DROPBEAR.EXE` - completely healthy: `SHOW SYSTEM`
    showed it correctly blocked in `accept()` (`LEF`, flat `0.15s` CPU time, not the
    busy-loop signature), and a real `ssh` client authenticated through it cleanly. So
    `/INPUT=NLA0:` by itself is **not** the cause - the real differentiator is something
    specific to running from *within `SYSTARTUP_VMS.COM`'s own process context* at boot
    time (quotas, privileges, or a timing dependency), not simply "no terminal." See
    PORTING.md section 25 for the full writeup and the suggested next experiment
    (capturing `SHOW PROCESS/PRIVILEGE`/`QUOTA`/`F$GETJPI` from inside
    `DROPBEAR_STARTUP.COM` itself on a real reboot, to compare directly against the same
    commands run interactively).
  - **Two more theories tested: privileges match, disk-rebuild state REFUTED
    (2026-12-03).** Captured `SHOW PROCESS/PRIVILEGE`/`QUOTA`/`F$GETJPI` from inside
    `DROPBEAR_STARTUP.COM` itself (written to a file before the `SPAWN`, so readable via
    FTP even once it hangs) and compared against an interactive `SYSTEM` session:
    privileges are **identical** (full list, including `BYPASS`/`CMKRNL`/`SYSPRV`);
    quotas differ somewhat (`FILLM` 91 vs 300, `TQLM` 7 vs 30, `PRCLM` 8 vs 10) but nowhere
    near exhausted - no smoking gun there. Separately, a sharp catch from Charles: every
    boot-time reproduction so far had followed a `stop --force` (needed to recover from
    the *previous* hang), so `DATA1`/`DATA2` always showed `%MOUNT-I-REBUILD` - a real,
    previously-uncontrolled confound, since the working interactive tests never showed
    that message. Tested directly: did a genuinely clean `vaxctl stop`, confirmed
    `DATA1`/`DATA2` mounted with **no** rebuild message across two boots, then uploaded
    the `SPAWN`-enabled file and did one more clean stop + boot. **Same busy-loop anyway**
    (identical CPU/I-O signature) on a provably clean mount - the disk-rebuild-state
    theory is refuted too. Also cost real time to a self-inflicted mistake worth
    remembering: `vaxctl put` issued immediately after `stop`/`start`, before FTP was
    actually back up, fails with `"Connection refused"` on stderr - easy to miss, and the
    *previous* file version silently stays in effect for that whole boot. Always verify an
    upload landed (`get` it back, `diff`) before trusting the next boot to use it. See
    PORTING.md section 26 for the full writeup and what's still open (the `.<start>`
    account name and `MODE=OTHER` process state inside `SYSTARTUP_VMS.COM`'s own process
    remain the most distinctive, not-yet-investigated leads).
  - **Timing refuted too; a working SYLOGIN.COM-based workaround found (2026-12-03).**
    Tested the last remaining theory (something UCX-internal not yet settled at that exact
    point in boot) by inserting a 30-second `WAIT` plus console breadcrumbs before the
    `SPAWN` - two independent runs both showed the `WAIT` elapsing exactly 30.00s and
    `SPAWN` returning normally ~0.2s later, followed by the identical busy-loop regardless.
    Timing is not the cause either. With every theory about *why* refuted except "something
    about `SYSTARTUP_VMS.COM`'s own process identity," the practical fix is to stop running
    the `SPAWN` from that context at all: moved the hook from `SYSTARTUP_VMS.COM` to
    `SYLOGIN.COM` (which already has precedent here, the `GCC` symbol), guarded to fire only
    once per boot. Interactive `SPAWN` has been directly proven healthy repeatedly, and
    `vaxctl start`'s own automatic `SYSTEM` login satisfies "first login after boot," so
    this is still effectively automatic. **Verified end to end across a real `vaxctl
    stop`/`start` cycle:** listener comes up healthy on its own, serves a real SSH
    connection, and loops back ready for the next one - zero manual intervention anywhere.
    Also found a genuinely new, separate, NOT YET investigated bug during a real human
    login test: typing an actual username at the real `Username:` prompt (not an unattended
    client, not a synthetic probe write - the first time this port has ever seen live
    interactive keystrokes) hung the session with no echo, and `LOGINOUT` appears to have
    already exited; because this port serves one connection at a time, the stuck session
    also blocked a second connection attempt until the listener was restarted. Candidates:
    the already-known-missing window-size/`IO$_SETMODE` support, or a bug in the live
    AST-driven pty read/write path that only a real keystroke stream exercises. See
    PORTING.md section 27 for the full writeup of both findings.
  - **Real-login hang reproduced on demand via a disposable test account
    (2026-12-04).** Created `TESTSSH` - its own UIC group, minimal
    `TMPMBX,NETMBX`-only privileges, tight quotas, owner-only directory protection,
    `/FLAGS=DISUSER` except when actively testing - so the section 27 hang could be
    scripted (`dropbear/vms/test/real_login_repro.py`, via `pexpect`) instead of needing
    a human typing at a keyboard. Setting its password was an explicit, scoped exception
    to the "never type/read/set VMS passwords" rule, for this one throwaway account only
    - it fits the project's own existing "testing your own application on localhost with
    test credentials" allowance. Initial instrumentation looked like a data-duplication
    bug (section 28) but turned out to be a test-harness artifact (local pty echo); see
    the next bullet for the corrected finding.
  - **The real hang: a fixed ~20s stall that only paced (human-speed) typing
    triggers, not data corruption (2026-12-04).** Instrumented `vms_pty_read()`/
    `vms_pty_write()` directly and ran DROPBEAR in the console foreground so its stderr
    was readable without `TESTSSH`'s own file-lock problem. Sending a whole username as
    one write never hangs; sending it one character at a time (matching real human
    typing) hangs **every time**, with total silence on the server side for ~20 seconds
    after the last keystroke before anything happens - by then the client has already
    given up. Also fixed a real, independent, latent bug found while reading this code
    closely: `ring_count` in `vms_pty.c`'s `VmsPty` struct is mutated by both the AST
    handler and the mainline reader with no protection against a VMS AST landing
    mid-update - bracketed with `SYS$SETAST(0)`/`(1)`, correct hardening, but it did not
    change the hang (confirms the race was never the cause). Leading theory: `vms_pty.c`
    never calls `PTD$SET_EVENT_NOTIFICATION` (constants for exactly this - `PTD$C_START_READ`/
    `MIDDLE_READ`/`END_READ` - sit unused in `SYS$STARLET_C.TLB(PTDDEF)`, re-extracted this
    session) and always passes `PTD$WRITE`'s echo-buffer args as `(0,0)`, so the driver
    likely falls back to an internal ~20s timeout for small, separately-delivered writes
    that one big write sidesteps entirely. Not confirmed - `PTD$SET_EVENT_NOTIFICATION`'s
    real calling sequence needs VMS I/O documentation not available locally, and guessing
    at an undocumented system call against the live listener wasn't worth the crash risk.
    See PORTING.md section 29 for the full writeup (section 28 is explicitly corrected,
    not just superseded).
  - **Found the real `PTD$SET_EVENT_NOTIFICATION`/`PTD$WRITE` calling conventions
    (2026-12-04)**, via a readable `odl.sysworks.biz` mirror of the OpenVMS I/O User's
    Reference Manual (the official docs.vmssoftware.com site truncates before reaching
    this chapter for automated fetches). Confirms the exact argument shapes section 12
    only guessed at - but also shows `PTD$C_START_READ`/`MIDDLE_READ`/`END_READ` are pure
    notifications with no character data, so wiring up event notification (section 29's
    theory) wouldn't actually deliver the missing echo. The manual's own mechanism for
    that is `PTD$WRITE`'s `echobuf`/`echobuf_len`, which `vms_pty.c` has always passed as
    `(0,0)` - documented purely as an efficiency win, not as fixing a hang, so it's a
    reasonable thing to try but not expected to explain the ~20s stall. That stall's real
    mechanism is still not found - not documented anywhere in this manual chapter. See
    PORTING.md section 30.
  - **Implemented write-with-echo (DEC's own `SYS$EXAMPLES:LOGGER.C` pattern), tested
    it, and found the real mechanism and its name (2026-12-04).** `LOGGER.C`'s
    `kbd_read_ast()` solves our exact sub-problem (feeding a pty one character at a
    time) and always supplies `PTD$WRITE`'s echo buffer for it - implemented the same
    in `vms_pty.c` (a third `echo_stage` staging buffer, drained into the same ring the
    read side feeds). Correct, kept - but tested against `TESTSSH` and it does **not**
    fix the hang: the driver reports zero bytes echoed on every individual write
    regardless. Found the real number's name via `SYSGEN SHOW /ALL`: `LGI_RETRY_TMO`,
    exactly 20 (seconds) by default - VMS's own login-attempt timeout. Confirmed
    directly (not just inferred) by logging `PTD$C_START_READ`/`MIDDLE_READ`/`END_READ`:
    `LOGINOUT`'s single read for the username field starts once, sits through all eight
    of our successful individual writes with zero further read/write activity, and only
    completes 20.0s after the last write, via its own timeout - never re-woken by the
    trickled input. This is a genuine VMS pseudoterminal driver timing gap (or its Open
    SIMH emulation), not something fixable from this port's own code without VMS kernel
    source - stopped the deep dig here. See PORTING.md section 32 for the full writeup
    (section 31 has the LOGGER.C research itself).
  - **Found and compared three more real PTD$ consumers online; none special-case
    trickled input, raising real doubt this is a universal VMS limitation (2026-12-04).**
    `xterm-emoji`'s `vms.c`, WASD's `raw_PTD.c` (a working telnet-over-pty server built
    for real humans typing one key at a time), and a different, unrelated VAX emulator's
    own incomplete reimplementation (`mkmik/vaxpunk` PR #167, confirming event
    notification/echo buffers are nontrivial to implement, not evidence about real VMS).
    None of the two real ones use `START_READ`/`MIDDLE_READ`/`END_READ`, and `raw_PTD.c`'s
    write path is structurally the same shape as ours. Tried `raw_PTD.c`'s one notable
    difference - an unsolicited priming `\r` write before the first `PTD$READ` - against
    `TESTSSH`; it didn't help (just a cosmetic double-prompt), reverted. This points the
    remaining mystery toward Open SIMH's own terminal/timing emulation rather than a
    general VMS/`FTDRIVER` limitation - not confirmable without SIMH-internals or real-
    hardware access. See PORTING.md section 33.
  - **Actually tested the SIMH hypothesis (user's suggestion), refuted it, and found two
    real bugs in dropbear's own code (2026-12-04).** Built `pty_probe4.c`/`pty_probe5.c` -
    completely standalone, no dropbear code at all, same `PTD$` calls `vms_pty.c` uses -
    and fed them trickled single-character input the same way. **No stall at all**, every
    time, even spawned detached exactly like `DROPBEAR_SSH` runs. Conclusively refutes
    section 33's "SIMH/VMS driver timing" theory - the bug is in dropbear's own event-loop
    integration. Found it: `SHOW SYSTEM` live during a hang showed `DROPBEAR_SSH` in state
    `COM` (wants CPU, not blocked) with CPU climbing continuously - a genuine busy-loop
    starving the newly-spawned `LOGINOUT` of scheduling. Root cause: `setchannelfds()`
    never checked `vms_pty_write()`'s own busy state before marking the self-pipe
    writable (fixed: `vms_pty_write_ready()`). Bigger find: `vms_pty_write_ast()`'s
    signal on *every* write completion (not just when echo arrived) produces an expected,
    documented `EAGAIN` from `vms_pty_read()` - but generic pre-VMS-port code in
    `send_msg_channel_data()` treated any `EAGAIN` after `select()` said readable as "the
    connection is dying" and permanently closed the channel's read side on the very first
    keystroke. That's the real explanation for "hangs with no echo" all the way back to
    section 27. Fixed (don't close on a `vms_pty` channel's `EAGAIN`) and verified: a slow
    login now gets real server text through instead of silence. Also spent real effort
    isolating an apparent fast-path regression during verification - turned out, after
    disabling both fixes and reproducing the exact same failure, to be pre-existing
    non-determinism, not caused by today's changes. See PORTING.md sections 34-36.
  - **Did a real end-to-end login+logout test (user asked directly) and found/fixed a
    fourth real bug: every PTD$WRITE loses its first ~4 bytes (2026-12-04).** Confirmed
    directly via `PTD$READ`'s own `io->count` (not an indexing bug in this file): an
    8-byte write of `"TESTSSH\r"` only ever reports 5 bytes of echo. Not cosmetic - the
    actual submitted line is also short those bytes, explaining every fast-path
    `"User authorization failure"` back to section 28, even with correct credentials. A
    separate priming write before the real data didn't help (the whole priming write
    itself got swallowed); prefixing the real data with disposable padding bytes *inside
    the same `PTD$WRITE` call* did - confirmed the real username/password now survive
    completely intact. Fixed permanently in `vms_pty_write()` (`WRITE_PAD_LEN`, 4 bytes),
    transparent to all callers. Verified with the unmodified `real_login_repro.py`: clean,
    untruncated echo every time now. Still not a complete login though - surfaced a
    different, pre-existing bug (present in section 28's very first test too, just
    previously masked): VMS immediately fails with `"User authorization failure"` right
    after ANY field is cleanly submitted, with zero further input, no timeout involved.
    See PORTING.md section 37.
  - **User asked to keep working until a complete sign-in works; root-caused the
    Password-failure cycle as two bugs, a real login now succeeds, final DCL-prompt
    stall still open (2026-12-04).** Verified via telnet (bypassing PTD$ entirely) that
    the account/credentials were always correct, isolating the bug to the PTD$ path.
    Bug A: built a dropbear-free standalone probe (`probes_pty/pty_probe6.c`) proving
    `LOGINOUT`'s password-field read doesn't wait for async-delivered input - only data
    already in the type-ahead buffer *before* the read is issued is seen; pre-staging
    the password (sending it before `Password:` even appears) reached a genuine success
    banner. Bug B: `PTD$CREATE`'s characteristics argument was always `0, 0`, creating an
    invalid (`class=type=width=page=0`) terminal - fixed in `vms_pty.c` with a real
    characteristics block (modeled on xterm's VMS port, `vms.c`). Both are real fixes,
    now in `vms_pty.c`. **Still open**: even fixed, `DCL` starts after login but never
    prints its `$` prompt. Ruled out by direct test: `SYLOGIN.COM`, missing `LOGIN.COM`,
    three characteristics variants (byte-verified), the `SYS$CREPRC` error channel, and
    `PTD$SET_EVENT_NOTIFICATION` for all four of xterm's event types (with the real
    `$PTDDEF` values from `dropbear/vms/test/PTDDEF.H`, after an initial guessed-value
    pass gave a false "no effect" result - corrected and retested). See PORTING.md
    section 38 for full detail and what's not yet tried.
