# Toolchain Bootstrap

This document tracks the staged path to an in-MyaOS C toolchain.

## Status

1. Kernel POSIX-fd base (`open/close/read/write/lseek/fstat/dup2/poll`): implemented.
2. User compatibility layer (`posix_compat.h`, `unistd.h`, `fcntl.h`, `poll.h`, `sys/stat.h`): started.
3. Compiler bootstrap: started with host-side TCC bootstrap script (`tools/toolchain/bootstrap_tcc_host.sh`).
4. Host-side `mcc` frontend: implemented (`mcc`), including MyaOS `crt1` and mini `libc` with `stdio` (`printf`), `string`, and `stdlib`.
5. In-system `mcc` compiler: implemented (`/bin/mcc.elf`) as native MCC1 compiler path (no `tcc` passthrough mode).
6. In-system compiler/debug entrypoints: `/bin/cc.elf` (legacy frontend wrapper) and `/bin/dbg.elf` (debug dispatcher).
7. In-system object linker: started with `/bin/myald.elf`, which links native
   `mcc -c` ET_REL objects into runnable MyaOS ELF files.
8. In-system Makefile runner: started with `/bin/myamake.elf`, which parses a
   bootstrap Makefile subset and runs `mcc -c` plus `myald` commands inside
   MyaOS.
9. Root image self-host seed: `/src/Makefile`, full userspace sources,
   selected userspace headers, libc headers, and `program.ld` are seeded into
   MyaFS so MyaOS can rebuild selected userspace programs from source with
   native `myamake`.
10. Host boot packaging: `make iso` produces USB-writeable `build/myaos.iso`;
    `make cd-iso` produces El Torito `build/myaos-cd.iso`.
11. Full in-OS toolchain breadth (`cc/as/ld/ar/make`, package flow): planned.

## Scope of Current POSIX-fd Base

- Regular-file descriptors only.
- Backed by VFS paths, with per-process descriptor state and seek offset.
- Poll support is basic and file-oriented.

## Next Work (Short-Term)

1. Add `isatty`, `ioctl` stubs and improve poll semantics.
2. Extend mini libc beyond current baseline (`stdio/string/stdlib`) with more POSIX coverage.
3. Bring up TCC as a hosted package and use `/bin/cc`/`mcc` as default frontend inside MyaOS.
4. Grow `myald` toward library linking and grow `myamake` toward timestamp
   checks, pattern rules, repo manifests, then add `ar`/`as` equivalents or
   package prebuilt tools.

## `mcc` Quick Start

Build a standard C `main()` program for MyaOS:

```bash
mcc programs/samples/hello_stdio.c -o build/hello_stdio.elf
```

This compiles for `x86_64-elf`, links with `program_main` entry via `crt1`, and provides `printf` from the bundled mini `libc`.

Inside MyaOS shell (native MCC0 path):

```bash
mcc hello.c -o hello.elf
```

`mcc` runs only in native MCC1 mode.

Minimal object-link flow inside MyaOS:

```bash
mcc -c hello.c -o hello.o
myald hello.o -o hello.elf
load hello.elf
```

Minimal build-driver shortcut inside MyaOS:

```bash
myamake hello.c -o hello.elf
```

Makefile mode reads `Makefile`/`MyaMakefile`, or a file passed with `-f`.
Supported bootstrap syntax includes variables, `target: deps...`, command
lines, `$(NAME)`, `$@`, `$<`, and `$^`:

```make
CC = mcc
LD = myald

all: hello.elf

hello.o: hello.c
	$(CC) -c $< -o $@

hello.elf: hello.o
	$(LD) $^ -o $@
```

```bash
myamake -f Makefile all
load hello.elf
```

The root MyaFS image also seeds `/src/Makefile` plus the full userspace source
set and headers needed by the generated bootstrap rules. The current confirmed
in-system target is still the smoke set (`about`, `say`, `myald`, `myamake`);
`programs/system/mcc.c` is present under `/src` and has a generated
`compiler` target, but native `mcc` self-compile is not confirmed yet.

Inside MyaOS:

```bash
myamake -f /src/Makefile smoke
load /tmp/say.elf selfhost-ok
```

## Boot Images

`make iso` builds `build/myaos.iso` as a USB-writeable GPT disk image with a
protective MBR, an EFI System Partition, and a MyaFS root image. This is the
image to write to a USB stick for UEFI machines such as the ThinkPad X250. On
2026-09-13, this USB boot path was user-confirmed on real hardware after the
QEMU boot checks.

`make cd-iso` builds `build/myaos-cd.iso`, a true ISO9660/El Torito image for
CD-style boot paths and VM CD-ROM testing. `make hdd-iso` leaves the raw
intermediate disk image at `build/iso-hdd.img`.

Inside MyaOS, `/src/RootMakefile` delegates `iso` and `hdd-iso` to the native
`/src/Makefile`, where `myamake` orchestrates small image tools instead of one
monolithic disk builder. `hotplug` creates the compact RAM disk, `myagpt`
writes the GPT layout, `myamkfs rootfs` serializes the root payload,
`mydiput` places payloads into disk/file offsets, `myamkfs bootfs` creates
the tiny ESP fallback root image, `myamkfs fat32` formats/populates the FAT32
ESP, and `mydicp` verifies or exports the finished HDD image.

`myamkfs` is the native filesystem builder. Its `myafs v2` subcommand creates
a canonical MyaFS v2.0 inline-data image, while `myafs v2.1` creates an
extent-ready MyaFS v2.1 image and `myafs populate-v2.1 SOURCE OUTPUT LIMIT
LABEL [OVERLAY_BIN] --force` writes an extent-backed filesystem directly from
a source tree,
`fat32` formats or populates FAT32 volumes, `rootfs` and `bootfs` make the
MyaFS payloads used by the current boot layout, and `iso9660` creates ISO media.
The implementation remains split into internal object modules, but MyaOS
exposes only `/bin/myamkfs.elf`; the former standalone `myafat`, `myarootfs`,
`myabootfs`, and `myaiso` programs and command manifests were removed.

Native `cd-iso` delegates to `myamkfs iso9660 cd` with the native root source,
fresh `/tmp` ELF overlay, bootloader, and rebuilt kernel. It creates an
ISO9660/El Torito image with a UEFI boot entry, FAT EFI boot image, and compact
root payload. Persistent native artifacts use the mounted MyaFS
v2.1 `/out` workspace; safe writes to real disks belong to `mydicp
write`/`write-ask`, which require an explicit interactive confirmation.

`myamkfs rootfs build SOURCE_DIR OUTPUT LIMIT --force` serializes a staged
directory tree into a root MyaFS payload with `/` as its image root. The older
`rootfs build OUTPUT LIMIT --force` form remains compatible and uses `/` as
`SOURCE_DIR`. `myamkfs rootfs inspect PAYLOAD` streams that payload and checks
its MyaFS header, label, node records, absolute paths, file hex data, and
terminating NUL before it is written into a disk image.
