# VFS

The VFS layer normalizes paths, resolves mount points, and forwards operations to mounted filesystems through a common callback table.

## Mounts

- `/` -> MyaFS (standard/default)
- `/boot` -> FAT32 boot volume or demo FAT32 image
- `/ram` -> RAMFS
- `/mya` -> MyaFS compatibility mount
- `/dvc` and `/dev` -> virtual device view
- `/prc` and `/proc` -> virtual process view
- `/cfg` and `/sys` -> virtual system configuration view
- additional disks can be mounted at arbitrary mount points with `attach diskN /path`
  or by MyaFS label with `attach label:NAME /path myafs`

## Filesystem Detection

Disk probing currently identifies:

- `fat32`
- `ext2`
- `ext3`
- `ext4`
- `ntfs`
- MyaFS v2 superblocks

Mounted VFS backends:

- `fat32`
- `ext2`
- `ext3`
- `ext4`
- `ntfs`
- `ramfs`
- MyaFS

`ext*` write behavior is gated by internal safety level:

- level 0: read-only
- level 1: limited write support
- level 2: wider legacy write support

## Supported Operations

- directory listing
- file read
- file save
- range file size/read/write/truncate (`file_size`, `read_at`, `write_at`, `truncate`)
- create directory nodes
- create file nodes
- `remove`
- runtime attachment creation
- directory checks
- virtual kernel state files under `/dvc`/`/dev` and `/prc`/`/proc`
- global sync
- attachment enumeration

## Runtime Writeback Note

Firmware-loaded block images are copied into RAM before the kernel takes over. After `ExitBootServices`, filesystem writes can still update that runtime image, but flushing changes back through UEFI Block I/O is not guaranteed.

Current consequence:

- `fat32`, `ext*`, `ntfs`, and disk-backed MyaFS writes work during the active session
- persistence back to the original firmware-backed disk image is not guaranteed yet
- persistent writeback works for block backends that expose runtime writes, such as the AHCI extra-drive path used by the native `/out` artifact workspace
- `ramfs` is unaffected (intentionally volatile)
- in-memory MyaFS mounts are unaffected, and MyaFS v2.1 extent-backed files use range I/O for large persistent artifacts
