#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

work="build/test-myafs-v21-large"
rm -rf "$work"
mkdir -p "$work"

./tools/myafs_driver/build.sh >/dev/null

python3 - "$work" <<'PY'
import os
import sys

root = sys.argv[1]
sizes = {
    "one.bin": 1,
    "limit.bin": 640 * 1024,
    "over-limit.bin": 640 * 1024 + 1,
    "over-posix-buffer.bin": 16 * 1024 * 1024 + 1,
    "artifact.bin": 128 * 1024 * 1024,
}
chunk = bytearray(1024 * 1024)
for name, size in sizes.items():
    path = os.path.join(root, name)
    remaining = size
    seed = len(name) & 0xFF
    with open(path, "wb") as fh:
        pos = 0
        while remaining:
            n = min(len(chunk), remaining)
            for i in range(n):
                chunk[i] = (seed + pos + i) & 0xFF
            fh.write(chunk[:n])
            pos += n
            remaining -= n
PY

{
  echo 'D|/out'
  for file in one.bin limit.bin over-limit.bin over-posix-buffer.bin artifact.bin; do
    echo "F|/out/$file|$work/$file"
  done
} > "$work/manifest"

./tools/myafs_driver/mkfs.myafs --format v2 -s 192 --seed-manifest "$work/manifest" "$work/disk.myafs"

python3 - "$work/disk.myafs" <<'PY'
import struct
import sys

image = sys.argv[1]
block = 4096
sb_off = 8 * block
with open(image, "rb") as fh:
    fh.seek(sb_off)
    sb = fh.read(264)
if sb[:7] != b"MYAFSB2":
    raise SystemExit("missing v2 superblock")
major, minor = struct.unpack_from("<HH", sb, 8)
feature_incompat = struct.unpack_from("<Q", sb, 224)[0]
data_start = struct.unpack_from("<Q", sb, 120)[0]
if (major, minor) != (2, 1):
    raise SystemExit(f"expected MyAFS v2.1, got v{major}.{minor}")
if (feature_incompat & 1) == 0:
    raise SystemExit("extent-data incompat feature is not set")
with open(image, "rb") as fh:
    fh.seek(data_start * block)
    state = fh.read(88)
if state[:7] != b"MYASTA2":
    raise SystemExit("missing v2 state table")
state_major, state_minor = struct.unpack_from("<HH", state, 8)
state_flags = struct.unpack_from("<I", state, 28)[0]
if (state_major, state_minor) != (2, 1):
    raise SystemExit(f"expected MyAFS state v2.1, got v{state_major}.{state_minor}")
if (state_flags & 1) == 0:
    raise SystemExit("extent state flag is not set")
PY

for file in one.bin limit.bin over-limit.bin over-posix-buffer.bin artifact.bin; do
  ./tools/myafs_driver/mkfs.myafs --extract "$work/disk.myafs" "/out/$file" "$work/$file.out"
  cmp "$work/$file" "$work/$file.out"
done

root_offset=65536
dd if=/dev/zero of="$work/partitioned.img" bs=64K count=1 status=none
dd if="$work/disk.myafs" of="$work/partitioned.img" bs=64K seek=1 conv=notrunc status=none
./tools/myafs_driver/mkfs.myafs --extract-at "$work/partitioned.img" "$root_offset" /out/artifact.bin "$work/artifact-at.out"
cmp "$work/artifact.bin" "$work/artifact-at.out"

python3 - "$work/v20-inline.myafs" "$work/v20-expected.txt" <<'PY'
import os
import struct
import sys

image, expected = sys.argv[1], sys.argv[2]
block = 4096
image_bytes = 4 * 1024 * 1024
data_start = 16
recovery_start = 900
state_header_bytes = 88
node_path_max = 128
node_data_max = 640 * 1024
node_record_bytes = 8 + node_path_max + node_data_max
payload = b"compat-v20-inline-ok\n"

with open(expected, "wb") as fh:
    fh.write(payload)

buf = bytearray(image_bytes)

def put_magic(off, text):
    raw = text.encode("ascii")
    buf[off:off + 8] = raw[:8].ljust(8, b"\0")

sb = 8 * block
put_magic(sb, "MYAFSB2")
struct.pack_into("<HHI", buf, sb + 8, 2, 0, 264)
struct.pack_into("<IIQ", buf, sb + 16, block, 0, image_bytes // block)
struct.pack_into("<QQ", buf, sb + 120, data_start, recovery_start)
buf[sb + 176:sb + 176 + 32] = b"v20-compat".ljust(32, b"\0")

state = data_start * block
put_magic(state, "MYASTA2")
struct.pack_into("<HHI", buf, state + 8, 2, 0, state_header_bytes)
struct.pack_into("<IIIIQ", buf, state + 16, 1, 1, node_record_bytes, 0, 1)

node = state + state_header_bytes
struct.pack_into("<BBHI", buf, node, 1, 0, 0, len(payload))
buf[node + 8:node + 8 + node_path_max] = b"/compat.txt".ljust(node_path_max, b"\0")
buf[node + 8 + node_path_max:node + 8 + node_path_max + len(payload)] = payload

with open(image, "wb") as fh:
    fh.write(buf)
PY

./tools/myafs_driver/mkfs.myafs --extract "$work/v20-inline.myafs" /compat.txt "$work/v20-out.txt"
cmp "$work/v20-expected.txt" "$work/v20-out.txt"

echo "myafs v2.1 large-file smoke: ok"
