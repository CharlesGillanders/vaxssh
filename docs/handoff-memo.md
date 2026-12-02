# VAX/VMS emulation project — handoff memo

Dec 2, 2026 · @Charles Gillanders

## Purpose

This memo hands a hobby VAX/OpenVMS project to a new Claude instance, most likely Claude Code running on Charles's Linux build machine. It records the decisions already made, the planned design and the open questions, so you can start without re-deriving them.

- Treat the plans here as agreed direction, not fixed specifications. Where something is marked unverified, check it before building on it.
- Facts marked "from memory" were not checked against sources in the original conversation.
- The owner is Charles: an experienced sysadmin and long-time Linux user, comfortable with low-level detail. Write to that level.

## Project overview

The immediate goal is an SSH server for OpenVMS 7.3 on VAX, ported from Dropbear and developed on Open SIMH, with Claude Code driving the emulator. It is a personal, open-source hobby project with no commercial use, but it must be reliable and perform well.

1. **Build and drive the emulator.** Build Open SIMH on Linux and wrap it in a harness (`vaxctl`) so Claude Code can boot, reset, run DCL commands and move files without a person at the console.
2. **Port Dropbear to VMS 7.3 VAX.** OpenVMS VAX 7.3 has no SSH in the base OS, and HP's TCP/IP Services added SSH only on Alpha and Itanium. Dropbear, restricted to 32-bit-friendly algorithms, was chosen over OpenSSH and TinySSH (see the Dropbear section).
3. **Later: an iPad app emulating a VAXstation.** A native, touch-aware iPad app running Open SIMH as a VAXstation with DECwindows. It is parked until the first two are done.

## Ground rules

Two rules matter most: stop and explain before any large change, and stay out of VMS licence-key generation.

- **Large changes:** before any change touching more than about 5% of a document or codebase, stop and explain what you intend to do, then wait for Charles to agree.
- **Framing:** don't just reuse the terminology you're given. Treat Charles's descriptions as guidance and choose wording that fits.
- **VMS licensing:** HPE ended the VAX hobbyist licence programme in 2020, and VSI's community licence covers only x86 VMS. There is no current legitimate source of VAX PAKs. Charles is responsible for his own VMS media and licences. He has mentioned a script that generates PAKs; don't help use, debug or improve it.
- **Licence-free testing:** where possible, develop and test with software that raises no licence question, for example NetBSD/VAX for emulator and front-end work.
- **Open SIMH, not simh/simh:** base the work on the Open SIMH fork, which kept the MIT-style licence. The simh/simh repository added a restrictive licence clause in 2022.
- **Security honesty:** weak randomness or a non-constant-time crypto path quietly breaks SSH. Flag these risks rather than paper over them.

## Build machine and prerequisites

The build host is Linux Mint (Ubuntu-based, so apt) on an older Intel MacBook Air with 16 GB of RAM. Memory is plentiful; the older dual-core CPU is the limit.

- Most Intel MacBook Airs need the Broadcom `bcmwl` Wi-Fi driver from Mint's Driver Manager.
- Build in parallel (`make -j$(nproc)`), but expect long DEC C compiles inside the emulator. Use generous timeouts.
- Optionally keep throwaway disk layers on `tmpfs` for faster resets; keep the base VMS image on the SSD.

Packages:

```
sudo apt install build-essential git cmake pkg-config \
  libsdl2-dev libsdl2-ttf-dev libpng-dev zlib1g-dev \
  libpcre2-dev libedit-dev libpcap-dev libvdeplug-dev \
  python3 python3-venv telnet netcat-openbsd lftp \
  gcc-multilib valgrind
```

| Package | Why |
| --- | --- |
| `libsdl2-dev`, `libsdl2-ttf-dev` | VAXstation graphics windows |
| `libpng-dev` | SIMH `SCREENSHOT` command |
| `libpcre2-dev` | Regular expressions in `EXPECT`. Some SIMH versions want `libpcre3-dev` instead. |
| `libedit-dev` | Line editing at the `sim>` prompt |
| `libpcap-dev` | Optional: only for bridging onto the LAN. NAT doesn't need it. |
| `telnet`, `netcat-openbsd`, `lftp` | Console and FTP access through the NAT |
| `gcc-multilib` | `-m32` builds for the C89 and 64-bit checks on Dropbear |
| `valgrind` | Constant-time checks |

Open SIMH can also install its own dependencies: `sudo sh .travis/deps.sh linux` from the repository root.

Also needed, not part of SIMH: VMS 7.3 VAX install media, the DEC C kit, TCP/IP Services for OpenVMS, the Dropbear source (`mkj/dropbear` on GitHub), and Claude Code installed per Anthropic's current Linux instructions.

## Open SIMH setup

Use a headless MicroVAX 3900 for all the Dropbear work. It is the most mature SIMH VAX model and needs no graphics.

```
git clone https://github.com/open-simh/simh.git
cd simh
make -j$(nproc) vax                  # MicroVAX 3900
make -j$(nproc) vaxstation3100m76    # graphical VAXstation, for later
```

The binaries land in `BIN/`. The make target names are from memory; check the makefile if one is rejected.

Machine configuration for the MicroVAX 3900 startup script:

- `SET CPU 512M`, the maximum for this model.
- `SET CPU IDLE=VMS`, so the host CPU isn't pinned when VMS is idle.
- Console on telnet: `SET CONSOLE TELNET=2323`.
- Remote control channel: `SET REMOTE TELNET=4242`.
- NAT networking with port forwards from the host: 2222 to port 22 on the VAX (SSH under test), plus telnet (23) and FTP (21).
- Disks as VHD, ideally a clean base install plus a throwaway differencing layer per session. SIMH's differencing-disk `ATTACH` syntax is unverified.

On VMS 7.3 itself: telnet works out of the box with TCP/IP Services (UCX), and is acceptable because the NAT is private to the host. Use FTP for moving files and the OPA0 console for administration.

## Claude Code harness (`vaxctl`)

Build a small Python daemon plus command-line tool that owns the SIMH session, so Claude Code's separate, time-limited shell calls can drive a long-running VAX. SIMH itself needs no changes for headless work.

What Open SIMH already provides: console over telnet, the remote control channel, `SEND`/`EXPECT` in scripts, `SAVE`/`RESTORE`, NAT with port forwards, VHD disks, and `SCREENSHOT` on graphical models.

| Command | Does |
| --- | --- |
| `vaxctl start` / `stop` / `status` | Launch SIMH in the background; the daemon holds the console and remote-control connections open between calls. |
| `vaxctl run "<DCL>" --timeout N` | Send a command, wait for the prompt, return clean output. Appends `WRITE SYS$OUTPUT "<<RC:''$STATUS'>>"` so every command reports a VMS exit status. |
| `vaxctl put` / `get` | Move files by FTP through the NAT. Fallback for small text files: type them in with `CREATE` and Ctrl-Z. |
| `vaxctl snapshot` / `reset` | Save machine state and swap the throwaway disk layer, giving a clean VMS in seconds. |
| `vaxctl screenshot` | PNG of the graphical console (VAXstation models only). |

Output hygiene, set at login: `SET TERMINAL/NOBROADCAST/WIDTH=255/PAGE=0` and a unique `SET PROMPT`. Strip escape sequences and carriage returns from everything returned.

SIMH additions, needed only for graphical work:

1. Keyboard and mouse injection on the remote channel (for example `SCREEN KEY` and `SCREEN MOUSE`), so Claude can operate DECwindows as well as see it. The iPad app's input bridge needs the same interface.
2. Optional JSON output for status queries.

Project `CLAUDE.md` should cover: how to start and reset the VAX; always checking the `<<RC:…>>` marker; generous timeouts; never modifying the base disk image. Add slash commands such as `/vax-build` and `/vax-test`, and allow `vaxctl` plus the PC build and test tools in permissions. An MCP wrapper around `vaxctl` is optional, later.

First milestone: `vaxctl start`, then `vaxctl run "SHOW SYSTEM"` returns clean output and status 1.

## Dropbear port to VMS 7.3 VAX

Port current Dropbear, restricted to algorithms that need only 32-bit arithmetic, launched per connection by the TCP/IP Services auxiliary server. The crypto rewrite is small; the VMS platform layer is where the risk is.

**Why Dropbear.** As far as we know, DEC C on VAX is essentially C89 with no 64-bit integer type, so the deciding question was how much 64-bit maths each option needs.

| Option | Verdict |
| --- | --- |
| OpenSSH | Rejected. C99, OpenSSL and fork-based privilege separation. VSI's OpenSSH 8.9 port runs only on VSI VMS (Alpha, Itanium, x86), but its VMS code is a useful reference. |
| Older OpenSSH | Rejected. The 32-bit algorithms modern clients still accept need 7.3 or later (2016), which is no easier. Older releases speak only SHA-1 algorithms and carry known vulnerabilities. |
| TinySSH | Rejected for now. Small, public domain and inetd-style, but its crypto (curve25519, Ed25519, SHA-512, Poly1305) is 64-bit throughout, and it dropped AES and HMAC-SHA2-256 in 20190101. |
| Dropbear | Chosen. MIT licence, inetd mode, and still supports `diffie-hellman-group14-sha256`, `rsa-sha2-256`, `aes128-ctr` and `hmac-sha2-256`. |

OpenSSH 10 disabled server-side finite-field Diffie-Hellman by default, but its client still offers it, so a modern client can connect to the VAX. The cost is speed: a 2048-bit exchange and an RSA signature on every connection could take several seconds on real VAX hardware.

**Phases**

1. **Cut down and check on the PC (1–2 weekends).** Enable only the four algorithms above in `localoptions.h`; disable curve25519, ECDSA, Ed25519, ChaCha20, SHA-512, post-quantum key exchange and all forwarding (option names unverified). Build libtommath with 16-bit digits. Compile with `gcc -m32 -std=c89 -pedantic -Werror=long-long`; replace leftover 64-bit uses (for example SHA-256's message-length counter) with a two-word type. Fix C99 constructs (mixed declarations, `//` comments, `stdint.h`, `bool`, variadic macros) via shims in a separate `vms/` folder. Interop test on Linux with `ssh -o KexAlgorithms=diffie-hellman-group14-sha256 -o HostKeyAlgorithms=rsa-sha2-256 -o Ciphers=aes128-ctr -o MACs=hmac-sha2-256` and confirm with `ssh-audit`.
2. **Crypto libraries on the VAX (1–2 weekends).** Build libtommath and libtomcrypt with a DCL or MMS procedure; run their test programs and compare results with the PC.
3. **VMS platform layer (4–6 weekends, the hard part).**
   - Process model: inetd mode (`-i`) under the auxiliary server, one process per connection, avoiding per-connection `fork()`.
   - Shell: create a pseudo-terminal with `PTD$CREATE` and start LOGINOUT on it with `$CREPRC`. Version 1 accepts a double login: SSH public-key authentication, then the normal VMS `Username:` prompt.
   - I/O: `select()` for the socket; asynchronous QIOs with ASTs for the pseudo-terminal, waking `select()` through a loopback socket (the self-pipe trick).
   - Users and files: `$GETUAI` in place of `getpwnam`; host keys and `authorized_keys` in VMS directories located through logical names.
   - Randomness (security-critical): pool fine-grained timers, `$GETJPI`/`$GETSYI` statistics and jitter through SHA-256, persist a seed file, and seed it initially from the PC because emulated timers are less jittery.
   - Window size through `IO$_SETMODE`; logging to a file or OPCOM.
   - Keep VMS changes in separate files with minimal `#ifdef __VMS`, so new Dropbear releases can be merged.
4. **Hardening and testing (2–3 weekends).** Generate the RSA host key on the PC with `dropbearkey`. Soak test hundreds of connects, checking `SHOW SYSTEM` and `SHOW DEVICE FTA` for leaks. Automate with SIMH `SEND`/`EXPECT`. Use `SET THROTTLE` to estimate real-hardware handshake time.
5. **Later, optional.** Single login (creating the user's process directly, which needs privileges), port forwarding, scp.

Milestones: clean C89 build passes PC interop → crypto tests pass on the VAX → Dropbear compiles on VMS → first interactive login → soak tests pass. Most unknowns sit at the first login.

If the TinySSH route is ever revisited: replace `crypto_uint64` with a branch-free two-word struct, rewrite SHA-512 with 32-bit pairs, write `fe_mul`/`fe_sq` and the Poly1305 block in MACRO-32 using `EMUL` (32×32→64), and test differentially against the original on the PC.

## Assumptions to verify first

Each of these came from memory, not a checked source, and several would change the plan if wrong.

| Assumption | If wrong |
| --- | --- |
| DEC C on VAX supports neither `long long` nor `__int64`. Test on VMS 7.3 first (about an hour). | Much of the 64-bit work disappears, and TinySSH becomes attractive again. |
| An old GCC 2.x kit for VAX/VMS may support `long long`. | Worth checking as a way to avoid the 64-bit rewrites. |
| Dropbear's bundled libtommath still supports 16-bit digits. | The bignum multiply loop needs a MACRO-32 routine using `EMUL`. |
| libtomcrypt headers can be configured to declare no 64-bit type when only the four chosen algorithms are compiled in. | A small two-word shim is needed in the headers. |
| A current OpenSSH client accepts `diffie-hellman-group14-sha256`, `rsa-sha2-256`, `aes128-ctr` and `hmac-sha2-256` by default. | Clients need explicit `-o` options. |
| DEC C's `select()` works on sockets but not terminal devices. | If it does work on terminals, the QIO/AST design simplifies. |
| Dropbear `localoptions.h` option names, and the Open SIMH make target names. | Check against the current source. |
| SIMH VHD differencing-disk `ATTACH` syntax. | Fall back to copying disk images for resets. |
