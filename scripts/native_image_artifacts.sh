#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

mode="${1:-compact}"
case "$mode" in
  compact|test|release) ;;
  *)
    echo "usage: $0 [compact|test|release]" >&2
    exit 2
    ;;
esac

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-.ovmf/OVMF_VARS.4m.fd}"
OVMF_VARS_TEMPLATE="${OVMF_VARS_TEMPLATE:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
workspace="build/native-out.myafs"
out_dir="build/native"
workspace_mib="${MYAOS_NATIVE_ARTIFACT_WORKSPACE_MIB:-512}"
target="native-image-artifacts"
expect_log="mydicp: exported /out/myaos-native.img ok|myaiso: cd /out/myaos-native-cd.iso ok"
qemu_timeout="${MYAOS_MYAMAKE_TIMEOUT:-7200s}"

if [[ "$mode" == "release" ]]; then
  workspace_mib="${MYAOS_NATIVE_ARTIFACT_WORKSPACE_MIB:-768}"
  target="native-image-artifacts-release"
  expect_log="myafat: esp file /out/myaos-native-release.img ok"
  qemu_timeout="${MYAOS_MYAMAKE_TIMEOUT:-7200s}"
fi

mkdir -p "$out_dir"
step_ms="$(date +%s%3N)"
./tools/myafs_driver/mkfs.myafs --format v2 -L native-out -s "$workspace_mib" "$workspace"
echo "NATIVE_ARTIFACT_STEP host-workspace-mkfs ms=$(($(date +%s%3N) - step_ms))"

start_ms="$(date +%s%3N)"
MYAOS_MYAMAKE_MAKEFILE=/src/RootMakefile \
MYAOS_MYAMAKE_TARGET="$target" \
MYAOS_MYAMAKE_EXTRA_DRIVE="$workspace" \
MYAOS_MYAMAKE_EXTRA_DRIVE_SOURCE="${MYAOS_MYAMAKE_EXTRA_DRIVE_SOURCE:-label:native-out}" \
MYAOS_MYAMAKE_EXTRA_MOUNT_PATH=/out \
MYAOS_MYAMAKE_EXTRA_MOUNT_FSTYPE=myafs \
MYAOS_MYAMAKE_EXPECT_LOG="$expect_log" \
MYAOS_MYAMAKE_QEMU_MEM="${MYAOS_MYAMAKE_QEMU_MEM:-2G}" \
MYAOS_MYAMAKE_TIMEOUT="$qemu_timeout" \
./scripts/myamake_selfhost_target.sh "$target"
end_ms="$(date +%s%3N)"
echo "NATIVE_ARTIFACT_STEP qemu-native-build ms=$((end_ms - start_ms))"

step_ms="$(date +%s%3N)"
./tools/myafs_driver/mkfs.myafs --extract "$workspace" /myaos-native.img "$out_dir/myaos-native.img"
./tools/myafs_driver/mkfs.myafs --extract "$workspace" /myaos-native-cd.iso "$out_dir/myaos-native-cd.iso"
./tools/myafs_driver/mkfs.myafs --extract-at "$out_dir/myaos-native.img" 68157440 /bin/mcc.elf "$out_dir/myaos-native-mcc.elf"
if [[ "$mode" == "release" ]]; then
  ./tools/myafs_driver/mkfs.myafs --extract "$workspace" /myaos-native-release.img "$out_dir/myaos-native-release.img"
fi
echo "NATIVE_ARTIFACT_STEP host-extract ms=$(($(date +%s%3N) - step_ms))"

step_ms="$(date +%s%3N)"
python3 - "$out_dir/myaos-native.img" "$out_dir/myaos-native-cd.iso" "$out_dir/myaos-native-mcc.elf" <<'PY'
import os
import sys

hdd, iso, native_mcc = sys.argv[1], sys.argv[2], sys.argv[3]

with open(hdd, "rb") as fh:
    first = fh.read(4096)
if len(first) < 1024:
    raise SystemExit(f"{hdd}: too small")
if first[510:512] != b"\x55\xaa":
    raise SystemExit(f"{hdd}: missing protective/boot MBR signature")
if first[512:520] != b"EFI PART":
    raise SystemExit(f"{hdd}: missing GPT header at LBA1")
if os.path.getsize(hdd) < 64 * 1024 * 1024:
    raise SystemExit(f"{hdd}: unexpectedly small")
root_start = (2048 + 131072) * 512
with open(hdd, "rb") as fh:
    fh.seek(root_start)
    root_inline = fh.read(8)
    fh.seek(root_start + 8 * 4096)
    root_v21 = fh.read(8)
if root_v21[:7] != b"MYAFSB2":
    raise SystemExit(f"{hdd}: native root is not a MyaFS v2.1 filesystem")

with open(iso, "rb") as fh:
    fh.seek(16 * 2048)
    boot_record = fh.read(7)
    fh.seek(17 * 2048)
    pvd = fh.read(7)
    fh.seek(22 * 2048)
    catalog = fh.read(128)
    fh.seek(24 * 2048)
    iso_root = fh.read(8)
if boot_record != b"\x00CD001\x01":
    raise SystemExit(f"{iso}: missing El Torito boot record")
if pvd != b"\x01CD001\x01":
    raise SystemExit(f"{iso}: missing ISO9660 primary volume descriptor")
if len(catalog) < 66 or catalog[0] != 1 or catalog[30:32] != b"\x55\xaa" or catalog[64:66] != b"\x91\xef":
    raise SystemExit(f"{iso}: missing El Torito catalog")
if not iso_root.startswith(b"MYAFS1"):
    raise SystemExit(f"{iso}: missing compact root payload")
if os.path.getsize(iso) < 2 * 1024 * 1024:
    raise SystemExit(f"{iso}: unexpectedly small")

with open(native_mcc, "rb") as fh:
    elf = fh.read(20)
if len(elf) < 20 or elf[:4] != b"\x7fELF" or elf[4:6] != b"\x02\x01":
    raise SystemExit(f"{native_mcc}: /bin/mcc.elf was not retained as an ELF64 file")
PY
echo "NATIVE_ARTIFACT_STEP host-validate ms=$(($(date +%s%3N) - step_ms))"

echo "native image artifacts: extracted hdd=$out_dir/myaos-native.img cd=$out_dir/myaos-native-cd.iso"
stat -c 'NATIVE_ARTIFACT_SIZE path=%n bytes=%s' "$out_dir/myaos-native.img" "$out_dir/myaos-native-cd.iso" "$out_dir/myaos-native-mcc.elf"

if [[ "$mode" == "release" ]]; then
  step_ms="$(date +%s%3N)"
  python3 - "$out_dir/myaos-native-release.img" <<'PY'
import os
import sys

img = sys.argv[1]
expected_size = 1280 * 1024 * 1024
efi_first = 2048
efi_sectors = 640 * 1024 * 1024 // 512
root_first = 1314816
root_sectors = 512 * 1024 * 1024 // 512

def le64(data):
    return int.from_bytes(data, "little")

size = os.path.getsize(img)
if size != expected_size:
    raise SystemExit(f"{img}: size {size}, expected {expected_size}")
with open(img, "rb") as fh:
    mbr = fh.read(512)
    gpt = fh.read(512)
    entries = fh.read(256)
    fh.seek((size // 512 - 1) * 512)
    backup = fh.read(512)
    fh.seek(root_first * 512)
    root_inline = fh.read(8)
    fh.seek(root_first * 512 + 8 * 4096)
    root_v21 = fh.read(8)
if mbr[510:512] != b"\x55\xaa":
    raise SystemExit(f"{img}: missing MBR signature")
if gpt[:8] != b"EFI PART" or backup[:8] != b"EFI PART":
    raise SystemExit(f"{img}: missing GPT header")
if le64(entries[32:40]) != efi_first or le64(entries[40:48]) != efi_first + efi_sectors - 1:
    raise SystemExit(f"{img}: unexpected EFI partition bounds")
if le64(entries[128 + 32:128 + 40]) != root_first or le64(entries[128 + 40:128 + 48]) != root_first + root_sectors - 1:
    raise SystemExit(f"{img}: unexpected root partition bounds")
if root_v21[:7] != b"MYAFSB2":
    raise SystemExit(f"{img}: release root is not a MyaFS v2.1 filesystem")
PY
  echo "NATIVE_ARTIFACT_STEP release-validate ms=$(($(date +%s%3N) - step_ms))"
  stat -c 'NATIVE_ARTIFACT_SIZE path=%n bytes=%s' "$out_dir/myaos-native-release.img"
fi

if [[ "$mode" == "test" && "${MYAOS_NATIVE_ARTIFACT_BOOT_SMOKE:-1}" == "1" ]]; then
  if [[ ! -f "$OVMF_CODE" ]]; then
    echo "missing OVMF code file: $OVMF_CODE" >&2
    exit 1
  fi
  if [[ ! -f "$OVMF_VARS" ]]; then
    if [[ ! -f "$OVMF_VARS_TEMPLATE" ]]; then
      echo "missing OVMF vars file: $OVMF_VARS_TEMPLATE" >&2
      exit 1
    fi
    mkdir -p "$(dirname "$OVMF_VARS")"
    cp "$OVMF_VARS_TEMPLATE" "$OVMF_VARS"
  fi
  boot_timeout="${MYAOS_NATIVE_ARTIFACT_BOOT_TIMEOUT:-180}"
  boot_timeout="${boot_timeout%s}"
  if [[ -z "$boot_timeout" || ! "$boot_timeout" =~ ^[0-9]+$ ]]; then
    boot_timeout=180
  fi
  boot_artifact() {
    local kind="$1"
    local image="$2"
    local boot_log="$out_dir/myaos-native-${kind}-boot.log"
    local boot_vars
    local qemu_pid
    local boot_ok=0
    local deadline
    local step_ms

    boot_vars="$(mktemp "${TMPDIR:-/tmp}/myaos-native-${kind}-vars.XXXXXX.fd")"
    cp "$OVMF_VARS" "$boot_vars"
    : > "$boot_log"
    step_ms="$(date +%s%3N)"
    if [[ "$kind" == "hdd" ]]; then
      qemu-system-x86_64 \
        -machine q35 \
        -m "${MYAOS_NATIVE_ARTIFACT_BOOT_MEM:-1G}" \
        -display none \
        -serial none \
        -debugcon "file:$boot_log" \
        -global isa-debugcon.iobase=0xe9 \
        -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
        -drive if=pflash,format=raw,file="$boot_vars" \
        -drive file="$image",format=raw &
    else
      qemu-system-x86_64 \
        -machine q35 \
        -m "${MYAOS_NATIVE_ARTIFACT_BOOT_MEM:-1G}" \
        -display none \
        -serial none \
        -debugcon "file:$boot_log" \
        -global isa-debugcon.iobase=0xe9 \
        -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
        -drive if=pflash,format=raw,file="$boot_vars" \
        -drive file="$image",media=cdrom,readonly=on &
    fi
    qemu_pid=$!
    deadline=$((SECONDS + boot_timeout))
    while kill -0 "$qemu_pid" 2>/dev/null; do
      if rg -a -q "myaos shell|\\[shell\\] main entry" "$boot_log"; then
        boot_ok=1
        kill "$qemu_pid" 2>/dev/null || true
        wait "$qemu_pid" 2>/dev/null || true
        break
      fi
      if (( SECONDS >= deadline )); then
        kill "$qemu_pid" 2>/dev/null || true
        wait "$qemu_pid" 2>/dev/null || true
        break
      fi
      sleep 1
    done
    if [[ "$boot_ok" != "1" ]]; then
      wait "$qemu_pid" 2>/dev/null || true
      rm -f "$boot_vars"
      echo "native $kind artifact boot smoke did not reach shell" >&2
      tail -n 200 "$boot_log" >&2
      exit 1
    fi
    rm -f "$boot_vars"
    echo "NATIVE_ARTIFACT_STEP boot-smoke-${kind} ms=$(($(date +%s%3N) - step_ms))"
    echo "native $kind artifact boot smoke: ok log=$boot_log"
  }

  boot_artifact hdd "$out_dir/myaos-native.img"
  boot_artifact cd "$out_dir/myaos-native-cd.iso"
fi
