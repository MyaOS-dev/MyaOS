#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-.ovmf/OVMF_VARS.4m.fd}"
OVMF_VARS_TEMPLATE="${OVMF_VARS_TEMPLATE:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
MYAOS_MYAMKFS_STAGE2_TIMEOUT="${MYAOS_MYAMKFS_STAGE2_TIMEOUT:-1800s}"
MYAOS_MYAMKFS_STAGE2_FORCE_REBUILD="${MYAOS_MYAMKFS_STAGE2_FORCE_REBUILD:-0}"
MYAOS_MYAMKFS_STAGE2_QEMU_ACCEL="${MYAOS_MYAMKFS_STAGE2_QEMU_ACCEL:-${MYAOS_QEMU_ACCEL:-auto}}"

if [[ ! -f "$OVMF_CODE" ]]; then
  echo "missing OVMF code file: $OVMF_CODE" >&2
  exit 1
fi

qemu_accel_args=()
if [[ "$MYAOS_MYAMKFS_STAGE2_QEMU_ACCEL" == "auto" ]]; then
  if [[ -r /dev/kvm && -w /dev/kvm ]] &&
     qemu-system-x86_64 -accel help 2>/dev/null | awk '$1 == "kvm" { found = 1 } END { exit found ? 0 : 1 }'; then
    qemu_accel_args=(-accel kvm)
  fi
elif [[ "$MYAOS_MYAMKFS_STAGE2_QEMU_ACCEL" != "none" ]]; then
  qemu_accel_args=(-accel "$MYAOS_MYAMKFS_STAGE2_QEMU_ACCEL")
fi

make_args=(-j4)
if [[ "$MYAOS_MYAMKFS_STAGE2_FORCE_REBUILD" == "1" ]]; then
  make_args+=(-B)
fi
make "${make_args[@]}" MYAOS_DEBUG=1 DEBUG_CFLAGS=-O2 build/boot.img build/esp.img >/dev/null

if [[ ! -f "$OVMF_VARS" ]]; then
  if [[ ! -f "$OVMF_VARS_TEMPLATE" ]]; then
    echo "missing OVMF vars file: $OVMF_VARS_TEMPLATE" >&2
    exit 1
  fi
  mkdir -p "$(dirname "$OVMF_VARS")"
  cp "$OVMF_VARS_TEMPLATE" "$OVMF_VARS"
fi

mkdir -p build/mcc
tmp_dir="$(mktemp -d)"
base_boot_img="build/mcc/myamkfs_stage2_smoke.boot.base.img"
log_file="build/mcc/myamkfs_stage2_smoke.log"
restore_boot=0

cleanup() {
  rm -rf "$tmp_dir"
  if [[ "$restore_boot" == "1" && -f "$base_boot_img" ]]; then
    cp "$base_boot_img" build/boot.img
  fi
}
trap cleanup EXIT

cp build/boot.img "$base_boot_img"
restore_boot=1

cat >"$tmp_dir/autorun.sh" <<'EOF_AUTORUN'
debug on
mcc /src/programs/system/mcc.c -o /tmp/mcc_self.elf
load /tmp/mcc_self.elf -c /src/programs/system/myamkfs.c -o /tmp/myamkfs-main.o
load /tmp/mcc_self.elf -c /src/programs/system/myamkfs/myafat.c -o /tmp/myamkfs-fat32.o
load /tmp/mcc_self.elf -c /src/programs/system/myamkfs/myarootfs.c -o /tmp/myamkfs-rootfs.o
load /tmp/mcc_self.elf -c /src/programs/system/myamkfs/myabootfs.c -o /tmp/myamkfs-bootfs.o
load /tmp/mcc_self.elf -c /src/programs/system/myamkfs/myaiso.c -o /tmp/myamkfs-iso9660.o
load /bin/myald.elf /tmp/myamkfs-main.o /tmp/myamkfs-fat32.o /tmp/myamkfs-rootfs.o /tmp/myamkfs-bootfs.o /tmp/myamkfs-iso9660.o -o /tmp/myamkfs_stage2.elf
load /tmp/myamkfs_stage2.elf myafs smoke
poweroff
EOF_AUTORUN

mcopy -o -i build/boot.img "$tmp_dir/autorun.sh" ::/autorun.sh
: > "$log_file"

qemu_rc=0
if timeout "$MYAOS_MYAMKFS_STAGE2_TIMEOUT" qemu-system-x86_64 \
  -machine q35 \
  "${qemu_accel_args[@]}" \
  -m 2G \
  -display none \
  -serial none \
  -debugcon "file:$log_file" \
  -global isa-debugcon.iobase=0xe9 \
  -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
  -drive if=pflash,format=raw,file="$OVMF_VARS" \
  -drive file=build/boot.img,format=raw \
  -drive file=build/esp.img,format=raw; then
  qemu_rc=0
else
  qemu_rc=$?
fi

if [[ "$qemu_rc" -ne 0 ]]; then
  echo "qemu failed for myamkfs stage2 smoke with rc=$qemu_rc" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ ! -s "$log_file" ]] ||
   ! rg -a -q "mcc: wrote /tmp/mcc_self\\.elf" "$log_file" ||
   ! rg -a -q "mcc: wrote /tmp/myamkfs-main\\.o" "$log_file" ||
   ! rg -a -q "mcc: wrote /tmp/myamkfs-fat32\\.o" "$log_file" ||
   ! rg -a -q "mcc: wrote /tmp/myamkfs-rootfs\\.o" "$log_file" ||
   ! rg -a -q "mcc: wrote /tmp/myamkfs-bootfs\\.o" "$log_file" ||
   ! rg -a -q "mcc: wrote /tmp/myamkfs-iso9660\\.o" "$log_file" ||
   ! rg -a -q "myald: wrote /tmp/myamkfs_stage2\\.elf" "$log_file" ||
   ! rg -a -q "myamkfs: smoke v2 v2.1 populate ok" "$log_file" ||
   ! rg -a -q "\\[debug\\] script exec: poweroff" "$log_file" ||
   rg -a -q "failed to start program|unknown command|wait failed|elf load failed|file not found or read denied|execution error|spawn failed|panic|\\[pf\\]" "$log_file"; then
  echo "myamkfs stage2 smoke failed" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

echo "myamkfs stage2 smoke: ok log=$log_file"
