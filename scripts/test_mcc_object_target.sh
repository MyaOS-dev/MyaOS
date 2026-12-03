#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

src="${1:-programs/system/say.c}"
out="${2:-/tmp/mcc_object.o}"

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-.ovmf/OVMF_VARS.4m.fd}"
OVMF_VARS_TEMPLATE="${OVMF_VARS_TEMPLATE:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
MYAOS_MCC_OBJECT_TIMEOUT="${MYAOS_MCC_OBJECT_TIMEOUT:-420s}"
MYAOS_MCC_OBJECT_SKIP_BUILD="${MYAOS_MCC_OBJECT_SKIP_BUILD:-0}"
MYAOS_MCC_OBJECT_FORCE_REBUILD="${MYAOS_MCC_OBJECT_FORCE_REBUILD:-1}"

if [[ "$src" != programs/*.c ]]; then
  echo "source must be a programs/*.c path: $src" >&2
  exit 1
fi
if [[ ! -f "$src" ]]; then
  echo "missing source: $src" >&2
  exit 1
fi
if [[ "$out" != /tmp/*.o && "$out" != /home/*.o ]]; then
  echo "output must be /tmp/*.o or /home/*.o: $out" >&2
  exit 1
fi
if [[ ! -f "$OVMF_CODE" ]]; then
  echo "missing OVMF code file: $OVMF_CODE" >&2
  exit 1
fi

if [[ "$MYAOS_MCC_OBJECT_SKIP_BUILD" != "1" ]]; then
  make_args=(-j4)
  if [[ "$MYAOS_MCC_OBJECT_FORCE_REBUILD" == "1" ]]; then
    make_args+=(-B)
  fi
  make "${make_args[@]}" MYAOS_DEBUG=1 DEBUG_CFLAGS=-O2 build/boot.img build/esp.img >/dev/null
fi

if [[ ! -f "$OVMF_VARS" ]]; then
  if [[ ! -f "$OVMF_VARS_TEMPLATE" ]]; then
    echo "missing OVMF vars file: $OVMF_VARS_TEMPLATE" >&2
    exit 1
  fi
  mkdir -p "$(dirname "$OVMF_VARS")"
  cp "$OVMF_VARS_TEMPLATE" "$OVMF_VARS"
fi

mkdir -p build/mcc
safe_src="$(printf '%s' "$src" | sed 's/[^A-Za-z0-9_.-]/_/g')"
log_file="build/mcc/mcc_object_${safe_src}.log"
base_boot_img="build/mcc/mcc_object.boot.base.img"
tmp_dir="$(mktemp -d)"
restore_boot=0

cleanup() {
  if [[ "$restore_boot" == "1" && -f "$base_boot_img" ]]; then
    cp "$base_boot_img" build/boot.img
  fi
}
trap cleanup EXIT

cp build/boot.img "$base_boot_img"
restore_boot=1

cat >"$tmp_dir/autorun.sh" <<EOF_AUTORUN
debug on
mcc -c /src/$src -o $out
poweroff
EOF_AUTORUN

mcopy -o -i build/boot.img "$tmp_dir/autorun.sh" ::/autorun.sh
: > "$log_file"

qemu_rc=0
if timeout "$MYAOS_MCC_OBJECT_TIMEOUT" qemu-system-x86_64 \
  -machine q35 \
  -m 1536M \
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
  echo "qemu failed for mcc object target with rc=$qemu_rc" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ ! -s "$log_file" ]]; then
  echo "mcc object target log was not produced" >&2
  exit 1
fi
if ! rg -a -q "mcc: wrote ${out//./\\.}" "$log_file"; then
  echo "mcc did not write object output" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "\\[debug\\] pid [0-9]+ exit=0" "$log_file"; then
  echo "mcc object target did not exit cleanly" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "\\[debug\\] script exec: poweroff" "$log_file"; then
  echo "mcc object target did not finish autorun" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if rg -a -q "failed to start program|unknown command|wait failed|elf load failed|file not found or read denied|execution error|spawn failed|panic|\\[pf\\]" "$log_file"; then
  echo "mcc object target failed" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

echo "mcc object target: ok src=$src out=$out log=$log_file"
