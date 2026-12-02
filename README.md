# vaxssh

A hobby project: an SSH server for OpenVMS 7.3 on VAX, ported from
[Dropbear](https://github.com/mkj/dropbear), developed on
[Open SIMH](https://github.com/open-simh/simh) with an AI coding agent driving the
emulator directly. Personal, open-source, no commercial use — see
[docs/handoff-memo.md](docs/handoff-memo.md) for the full background and plan.

## Layout

| Path | What |
| --- | --- |
| [`vaxctl/`](vaxctl/) | The harness: a daemon + CLI that boots, resets and drives the emulator, plus a read-only web monitor |
| [`dropbear/`](dropbear/) | Git submodule → a fork of Dropbear, branch `vms`: the actual SSH port. See `dropbear/vms/PORTING.md` |
| [`mv3900/mv3900.ini`](mv3900/mv3900.ini) | The MicroVAX 3900 machine configuration |
| [`vmsconf/`](vmsconf/) | Edited VMS `SYSTARTUP_VMS.COM`/`SYLOGIN.COM`, for GCC's system-wide setup |
| [`probes/`](probes/) | Small C programs that answered specific questions along the way (does DEC C support `long long`? does GCC's build mix cleanly with DEC C? which C library functions exist on VMS 7.3?), each with a `RESULTS.md` write-up |
| [`docs/handoff-memo.md`](docs/handoff-memo.md) | The original project brief: decisions, design and open questions |
| [`CLAUDE.md`](CLAUDE.md) | Working notes for an AI agent picking this project up: ground rules, hard-won facts, how to drive `vaxctl` |

## What's not here, and why

Not committed, and why — see [`.gitignore`](.gitignore) for the exact paths:

- **VMS install media and disk images** (`data/`, `iso/`, `mkisofs/`, `mv3900/disks/`,
  `mv3900/snapshots/`): Charles's own licensed media, multi-gigabyte, never redistributed.
- **Open SIMH** (`open-simh/`): an unmodified upstream clone. `CLAUDE.md` records the exact
  commit this project builds against; clone it yourself rather than vendoring it here.
- **The GCC-VMS kit** (`kits/`): GPL, so legally fine to vendor, but a 3.7 MB, 30-year-old
  binary archive — `probes/longlong/RESULTS.md` has the download URL and its sha256 instead.
- **Old `simh/simh` binaries** (`bin/`): built from a fork with a more restrictive licence
  than Open SIMH's; kept locally for reference only, never used.

## Quickstart

```bash
git clone --recurse-submodules https://github.com/CharlesGillanders/vaxssh.git
cd vaxssh
```

You'll also need Open SIMH built locally (see `CLAUDE.md`) and your own VMS 7.3 VAX
install media. Then:

```bash
vaxctl/vaxctl start      # boot the VAX (first boot: see CLAUDE.md)
vaxctl/vaxctl status     # daemon / simulator / console state, and the monitor URL
vaxctl/vaxctl run "SHOW SYSTEM"
```

`CLAUDE.md` has the full operational detail — stop/start, snapshots, file transfer, the
read-only web monitor, and the ground rules this project works under.
