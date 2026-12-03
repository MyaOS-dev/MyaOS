# MyaOS

MyaOS is an experimental x86_64 OS with a native syscall ABI, manifest-driven command model, package manager, kernel modularity, and Linux userspace compatibility through the `load` shell builtin.

## Product Direction (Kept)

The following are first-class and intentionally preserved:

- stable syscall ABI (`include/myaos/syscall.h`)
- ABI freeze policy for v1.x (`docs/ABI.md`)
- `/cmd/*.cmd` command manifests
- `load` Linux ELF execution path
- `winrun` staged PE32+ x64 console compatibility (see `docs/WINDOWS_COMPAT.md`)
- native MyaOS userspace commands and libraries
- package system (`pkg`, repository index, ABI gate)
- modular kernel + loadable module hooks
- baseline CLI contract (`/bin/sh`, `/bin/ls`, `/bin/cat`, `/bin/pkg`)

## Current Status

- subsystem rollout status: `docs/SUBSYSTEM_STATUS.md`
- Linux compatibility matrix: `docs/LINUX_COMPAT_MATRIX.md`
- Windows compatibility gates: `docs/WINDOWS_COMPAT.md`
- Approximate cross-OS compatibility readiness: `docs/compat.md`
- troubleshooting and diagnostics workflow: `docs/TROUBLESHOOTING.md` and `docs/DIAGNOSTICS.md`

## Build

```bash
make
```

Run:

```bash
make run
```

Debug boot:

```bash
make debug
```

## Tests

Smoke:

```bash
./scripts/test_smoke.sh
```

Runtime regression (QEMU):

```bash
./scripts/test_runtime.sh
```

Extended regression gate:

```bash
./scripts/test_regression.sh
```

Baseline compatibility gate:

```bash
./scripts/test_baseline.sh
```

Windows x64 foundation and ABI freeze gates:

```bash
make test-abi-freeze
make test-winrun
```

Stress suite (QEMU):

```bash
./scripts/test_stress.sh
```

## Docs Index

- `docs/ARCHITECTURE.md`
- `docs/ABI.md`
- `docs/SYSCALLS.md`
- `docs/SYSCALLS_OFFICIAL.md`
- `docs/COMPATIBILITY.md`
- `docs/SUBSYSTEM_STATUS.md`
- `docs/LINUX_COMPAT_MATRIX.md`
- `docs/WINDOWS_COMPAT.md`
- `docs/DIAGNOSTICS.md`
- `docs/USER.md`
- `docs/PACKAGES.md`
- `docs/MODULES.md`
