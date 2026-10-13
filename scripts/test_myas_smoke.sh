#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-.ovmf/OVMF_VARS.4m.fd}"
OVMF_VARS_TEMPLATE="${OVMF_VARS_TEMPLATE:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
MYAOS_MYAS_TIMEOUT="${MYAOS_MYAS_TIMEOUT:-240s}"
MYAOS_MYAS_FORCE_REBUILD="${MYAOS_MYAS_FORCE_REBUILD:-1}"

if [[ ! -f "$OVMF_CODE" ]]; then
  echo "missing OVMF code file: $OVMF_CODE" >&2
  exit 1
fi

make_args=(-j4)
if [[ "$MYAOS_MYAS_FORCE_REBUILD" == "1" ]]; then
  make_args+=(-B)
fi
make "${make_args[@]}" MYAOS_DEBUG=1 build/boot.img build/esp.img >/dev/null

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
base_boot_img="build/mcc/myas_smoke.boot.base.img"
log_file="build/mcc/myas_smoke.log"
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

cat >"$tmp_dir/myas_smoke.asm" <<'ASM'
BITS 64
GLOBAL program_main
SECTION .text
program_main:
    call helper
    ret
helper:
    xor rax, rax
    ret
SECTION .data
entry_ptr:
    dq program_main
ASM

cat >"$tmp_dir/autorun.sh" <<'EOF_AUTORUN'
debug on
myas /boot/entry.asm -o /tmp/entry_asm.o
myas /boot/interrupts.asm -o /tmp/interrupts_asm.o
myas /boot/apic_smp_trampoline.asm -o /tmp/aptramp.o
myas /boot/atomic.asm -o /tmp/atomic.o
myas /boot/myas_smoke.asm -o /tmp/myas_smoke.o
myald /tmp/myas_smoke.o -o /tmp/myas_smoke.elf
load /tmp/myas_smoke.elf
poweroff
EOF_AUTORUN

mcopy -o -i build/boot.img kernel/arch/x86_64/entry.asm ::/entry.asm
mcopy -o -i build/boot.img kernel/arch/x86_64/interrupts.asm ::/interrupts.asm
mcopy -o -i build/boot.img kernel/arch/x86_64/apic_smp_trampoline.asm ::/apic_smp_trampoline.asm
mcopy -o -i build/boot.img kernel/arch/x86_64/atomic.asm ::/atomic.asm
mcopy -o -i build/boot.img "$tmp_dir/myas_smoke.asm" ::/myas_smoke.asm
mcopy -o -i build/boot.img "$tmp_dir/autorun.sh" ::/autorun.sh
: > "$log_file"

qemu_rc=0
if timeout "$MYAOS_MYAS_TIMEOUT" qemu-system-x86_64 \
  -machine q35 \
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
  echo "qemu failed for myas smoke with rc=$qemu_rc" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ ! -s "$log_file" ]]; then
  echo "myas smoke log was not produced" >&2
  exit 1
fi
if ! rg -a -q "\\[debug\\] script exec: poweroff" "$log_file"; then
  echo "myas smoke did not finish autorun" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "myas: wrote /tmp/myas_smoke\\.o" "$log_file"; then
  echo "myas did not emit the smoke object" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "myas: wrote /tmp/entry_asm\\.o" "$log_file"; then
  echo "myas did not emit the kernel entry object" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "myas: wrote /tmp/interrupts_asm\\.o" "$log_file"; then
  echo "myas did not emit the kernel interrupts object" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "myas: wrote /tmp/aptramp\\.o" "$log_file"; then
  echo "myas did not emit the AP trampoline object" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "myas: wrote /tmp/atomic\\.o" "$log_file"; then
  echo "myas did not emit the kernel atomic object" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "myald: wrote /tmp/myas_smoke\\.elf" "$log_file"; then
  echo "myald did not link the myas object" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if rg -a -q "unsupported|failed to start program|unknown command|wait failed|elf load failed|file not found or read denied|execution error|spawn failed|panic|\\[pf\\]" "$log_file"; then
  echo "myas smoke failed" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

echo "myas smoke: ok log=$log_file"
