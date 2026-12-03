#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-.ovmf/OVMF_VARS.4m.fd}"
OVMF_VARS_TEMPLATE="${OVMF_VARS_TEMPLATE:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
MYAOS_MYAFAT_TIMEOUT="${MYAOS_MYAFAT_TIMEOUT:-300s}"
MYAOS_MYAFAT_FORCE_REBUILD="${MYAOS_MYAFAT_FORCE_REBUILD:-1}"
MYAOS_MYAFAT_QEMU_ACCEL="${MYAOS_MYAFAT_QEMU_ACCEL:-${MYAOS_QEMU_ACCEL:-auto}}"

if [[ ! -f "$OVMF_CODE" ]]; then
  echo "missing OVMF code file: $OVMF_CODE" >&2
  exit 1
fi

qemu_accel_args=()
if [[ "$MYAOS_MYAFAT_QEMU_ACCEL" == "auto" ]]; then
  if [[ -r /dev/kvm && -w /dev/kvm ]] &&
     qemu-system-x86_64 -accel help 2>/dev/null | awk '$1 == "kvm" { found = 1 } END { exit found ? 0 : 1 }'; then
    qemu_accel_args=(-accel kvm)
  fi
elif [[ "$MYAOS_MYAFAT_QEMU_ACCEL" != "none" ]]; then
  qemu_accel_args=(-accel "$MYAOS_MYAFAT_QEMU_ACCEL")
fi

make_args=(-j4)
if [[ "$MYAOS_MYAFAT_FORCE_REBUILD" == "1" ]]; then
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
base_boot_img="build/mcc/myafat_smoke.boot.base.img"
log_file="build/mcc/myafat_smoke.log"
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
load /bin/myamkfs.elf smoke
load /bin/myamkfs.elf rootfs smoke
load /bin/myamkfs.elf bootfs smoke
load /bin/myamkfs.elf fat32 smoke
poweroff
EOF_AUTORUN

mcopy -o -i build/boot.img "$tmp_dir/autorun.sh" ::/autorun.sh
: > "$log_file"

qemu_rc=0
if timeout "$MYAOS_MYAFAT_TIMEOUT" qemu-system-x86_64 \
  -machine q35 \
  "${qemu_accel_args[@]}" \
  -m 1G \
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
  echo "qemu failed for myafat smoke with rc=$qemu_rc" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ ! -s "$log_file" ]]; then
  echo "myafat smoke log was not produced" >&2
  exit 1
fi
if ! rg -a -q "myafat: smoke disk[0-9]+ ok" "$log_file"; then
  echo "myafat smoke did not verify FAT32 layout" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "myamkfs: smoke v2 v2.1 populate ok" "$log_file"; then
  echo "myamkfs core smoke did not validate MyAFS v2 and v2.1" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "myarootfs: smoke ok" "$log_file"; then
  echo "myamkfs core smoke did not create the root payload" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "myabootfs: smoke ok" "$log_file"; then
  echo "myamkfs core smoke did not create the bootstrap payload" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "\\[debug\\] script exec: poweroff" "$log_file"; then
  echo "myafat smoke did not finish autorun" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if rg -a -q "failed to start program|unknown command|wait failed|elf load failed|file not found or read denied|execution error|spawn failed|panic|\\[pf\\]" "$log_file"; then
  echo "myafat smoke failed" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

echo "myamkfs core smoke: ok log=$log_file"
