#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-.ovmf/OVMF_VARS.4m.fd}"
OVMF_VARS_TEMPLATE="${OVMF_VARS_TEMPLATE:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
MYAOS_MCC_TIMEOUT="${MYAOS_MCC_TIMEOUT:-120s}"
MYAOS_MCC_INCLUDE_SELF="${MYAOS_MCC_INCLUDE_SELF:-0}"
MYAOS_MCC_DEBUG="${MYAOS_MCC_DEBUG:-1}"
MYAOS_MCC_DEBUG_CFLAGS="${MYAOS_MCC_DEBUG_CFLAGS:--O2}"
MYAOS_MCC_SKIP_BUILD="${MYAOS_MCC_SKIP_BUILD:-0}"
MYAOS_MCC_CHUNK_SIZE="${MYAOS_MCC_CHUNK_SIZE:-6}"
MYAOS_MCC_START="${MYAOS_MCC_START:-0}"
MYAOS_MCC_COUNT="${MYAOS_MCC_COUNT:-0}"

if [[ ! -f "$OVMF_CODE" ]]; then
  echo "missing OVMF code file: $OVMF_CODE" >&2
  exit 1
fi

if [[ "$MYAOS_MCC_SKIP_BUILD" != "1" ]]; then
  if [[ "$MYAOS_MCC_DEBUG" == "1" ]]; then
    make clean >/dev/null
    make -j4 MYAOS_DEBUG=1 DEBUG_CFLAGS="$MYAOS_MCC_DEBUG_CFLAGS" >/dev/null
  else
    make -j4 >/dev/null
  fi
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
log_file="build/mcc/userspace_matrix.log"
results_file="build/mcc/userspace_matrix.tsv"
base_boot_img="build/mcc/userspace_matrix.boot.base.img"
rm -f "$log_file" "$results_file"

mapfile -t all_sources < <(
  awk '
    /^PROGRAM_SOURCES :=/ { in_programs = 1; next }
    in_programs && NF == 0 { exit }
    in_programs {
      for (i = 1; i <= NF; i++) {
        if ($i ~ /^programs\/.*\.c$/) {
          print $i
        }
      }
    }
  ' Makefile
)

sources=()
self_source=""
for src in "${all_sources[@]}"; do
  if [[ "$src" == "programs/system/mcc.c" ]]; then
    self_source="$src"
    continue
  fi
  sources+=("$src")
done

if [[ "$MYAOS_MCC_INCLUDE_SELF" == "1" && -n "$self_source" ]]; then
  sources+=("$self_source")
fi

if [[ "${#sources[@]}" -eq 0 ]]; then
  echo "no PROGRAM_SOURCES found in Makefile" >&2
  exit 1
fi

tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT
cp build/boot.img "$base_boot_img"

ok_count=0
fail_count=0
missing_count=0
printf 'source\tstatus\toutput\n' > "$results_file"

total_count="${#sources[@]}"
if (( MYAOS_MCC_CHUNK_SIZE < 1 )); then
  echo "MYAOS_MCC_CHUNK_SIZE must be >= 1" >&2
  exit 1
fi
if (( MYAOS_MCC_START < 0 || MYAOS_MCC_START > total_count )); then
  echo "MYAOS_MCC_START is out of range" >&2
  exit 1
fi

range_start="$MYAOS_MCC_START"
range_end="$total_count"
if (( MYAOS_MCC_COUNT > 0 && range_start + MYAOS_MCC_COUNT < range_end )); then
  range_end=$((range_start + MYAOS_MCC_COUNT))
fi

chunk_start="$range_start"
while (( chunk_start < range_end )); do
  chunk_end=$((chunk_start + MYAOS_MCC_CHUNK_SIZE))
  if (( chunk_end > range_end )); then
    chunk_end="$range_end"
  fi

  autorun_file="$tmp_dir/autorun_${chunk_start}_${chunk_end}.sh"
  chunk_log="build/mcc/userspace_matrix.${chunk_start}_${chunk_end}.log"
  cp "$base_boot_img" build/boot.img
  {
    printf 'debug on\n'
    for ((idx = chunk_start; idx < chunk_end; idx++)); do
      base="mcc$(printf '%03u' "$idx")"
      printf 'mcc /boot/%s.c -o /tmp/%s.elf\n' "$base" "$base"
    done
    printf 'poweroff\n'
  } > "$autorun_file"
  mcopy -o -i build/boot.img "$autorun_file" ::/autorun.sh

  for ((idx = chunk_start; idx < chunk_end; idx++)); do
    src="${sources[$idx]}"
    if [[ ! -f "$src" ]]; then
      echo "missing source: $src" >&2
      exit 1
    fi
    base="mcc$(printf '%03u' "$idx")"
    mcopy -o -i build/boot.img "$src" "::/${base}.c"
  done

  qemu_rc=0
  if timeout "$MYAOS_MCC_TIMEOUT" qemu-system-x86_64 \
    -machine q35 \
    -m 1G \
    -display none \
    -serial none \
    -debugcon "file:$chunk_log" \
    -global isa-debugcon.iobase=0xe9 \
    -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
    -drive if=pflash,format=raw,file="$OVMF_VARS" \
    -drive file=build/boot.img,format=raw \
    -drive file=build/esp.img,format=raw; then
    qemu_rc=0
  else
    qemu_rc=$?
  fi

  if [[ "$qemu_rc" -ne 0 && "$qemu_rc" -ne 124 ]]; then
    echo "qemu failed for chunk ${chunk_start}-${chunk_end} with rc=$qemu_rc" >&2
    [[ -f "$chunk_log" ]] && tail -n 200 "$chunk_log" >&2
    exit 1
  fi
  if [[ ! -f "$chunk_log" ]]; then
    echo "runtime log was not produced for chunk ${chunk_start}-${chunk_end}" >&2
    exit 1
  fi

  {
    printf '\n[MCC_MATRIX_CHUNK start=%u end=%u]\n' "$chunk_start" "$chunk_end"
    cat "$chunk_log"
  } >> "$log_file"

  for ((idx = chunk_start; idx < chunk_end; idx++)); do
    src="${sources[$idx]}"
    base="mcc$(printf '%03u' "$idx")"
    boot_src="/boot/${base}.c"
    out_path="/tmp/${base}.elf"
    cmd="mcc ${boot_src} -o ${out_path}"
    if rg -a -q "\\[debug\\] script exec: ${cmd}" "$chunk_log"; then
      if rg -a -q "mcc: wrote .*${base}\\.elf" "$chunk_log"; then
        printf '%s\tok\t%s\n' "$src" "$out_path" >> "$results_file"
        ok_count=$((ok_count + 1))
      else
        printf '%s\tfail\t%s\n' "$src" "$out_path" >> "$results_file"
        fail_count=$((fail_count + 1))
      fi
    else
      printf '%s\tmissing\t%s\n' "$src" "$out_path" >> "$results_file"
      missing_count=$((missing_count + 1))
    fi
  done

  chunk_start="$chunk_end"
done

printf 'mcc userspace matrix: ok=%u fail=%u missing=%u log=%s results=%s\n' \
  "$ok_count" "$fail_count" "$missing_count" "$log_file" "$results_file"

if (( missing_count > 0 )); then
  exit 2
fi
if (( fail_count > 0 )); then
  exit 1
fi
