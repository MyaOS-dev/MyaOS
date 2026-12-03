#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-.ovmf/OVMF_VARS.4m.fd}"
OVMF_VARS_TEMPLATE="${OVMF_VARS_TEMPLATE:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
MYAOS_STAGE2_TIMEOUT="${MYAOS_STAGE2_TIMEOUT:-900s}"
MYAOS_STAGE2_INCLUDE_SELF="${MYAOS_STAGE2_INCLUDE_SELF:-0}"
MYAOS_STAGE2_DEBUG="${MYAOS_STAGE2_DEBUG:-1}"
MYAOS_STAGE2_DEBUG_CFLAGS="${MYAOS_STAGE2_DEBUG_CFLAGS:--O2}"
MYAOS_STAGE2_SKIP_BUILD="${MYAOS_STAGE2_SKIP_BUILD:-0}"
MYAOS_STAGE2_FORCE_REBUILD="${MYAOS_STAGE2_FORCE_REBUILD:-1}"
MYAOS_STAGE2_CHUNK_SIZE="${MYAOS_STAGE2_CHUNK_SIZE:-64}"
MYAOS_STAGE2_START="${MYAOS_STAGE2_START:-0}"
MYAOS_STAGE2_COUNT="${MYAOS_STAGE2_COUNT:-6}"
MYAOS_STAGE2_TRACE="${MYAOS_STAGE2_TRACE:-0}"
MYAOS_STAGE2_TRACE_SOURCE="${MYAOS_STAGE2_TRACE_SOURCE:-}"
MYAOS_STAGE2_BOOTSTRAP_TRACE="${MYAOS_STAGE2_BOOTSTRAP_TRACE:-0}"
MYAOS_STAGE2_QEMU_ACCEL="${MYAOS_STAGE2_QEMU_ACCEL:-${MYAOS_QEMU_ACCEL:-auto}}"
MYAOS_STAGE2_CLEAN_OUTPUTS="${MYAOS_STAGE2_CLEAN_OUTPUTS:-0}"
MYAOS_STAGE2_RESUME="${MYAOS_STAGE2_RESUME:-0}"
MYAOS_STAGE2_MAX_AUTORUN_BYTES="${MYAOS_STAGE2_MAX_AUTORUN_BYTES:-65535}"
MYAOS_STAGE2_OBJECT_SOURCES="${MYAOS_STAGE2_OBJECT_SOURCES:-programs/system/myamkfs.c}"

stage2_source_is_object_only() {
  case ",${MYAOS_STAGE2_OBJECT_SOURCES}," in
    *,"$1",*) return 0 ;;
  esac
  return 1
}

if [[ ! -f "$OVMF_CODE" ]]; then
  echo "missing OVMF code file: $OVMF_CODE" >&2
  exit 1
fi

if [[ "$MYAOS_STAGE2_SKIP_BUILD" != "1" ]]; then
  make_args=(-j4)
  if [[ "$MYAOS_STAGE2_FORCE_REBUILD" == "1" ]]; then
    make_args+=(-B)
  fi
  if [[ "$MYAOS_STAGE2_DEBUG" == "1" ]]; then
    make "${make_args[@]}" MYAOS_DEBUG=1 DEBUG_CFLAGS="$MYAOS_STAGE2_DEBUG_CFLAGS" build/boot.img build/esp.img >/dev/null
  else
    make "${make_args[@]}" build/boot.img build/esp.img >/dev/null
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
log_file="build/mcc/stage2_userspace_matrix.log"
results_file="build/mcc/stage2_userspace_matrix.tsv"
base_boot_img="build/mcc/stage2_userspace_matrix.boot.base.img"
declare -A completed_sources=()
if [[ "$MYAOS_STAGE2_RESUME" == "1" && -f "$results_file" ]]; then
  # A resumed run trusts only completed sources.  Failed or incomplete rows are
  # intentionally discarded so a successful retry becomes the single result.
  resume_results="$(mktemp "${results_file}.resume.XXXXXX")"
  awk -F '\t' 'NR == 1 { print; next } $2 == "ok" && !seen[$1]++ { print }' \
    "$results_file" > "$resume_results"
  mv "$resume_results" "$results_file"
  while IFS=$'\t' read -r source status output; do
    if [[ "$source" != "source" && "$status" == "ok" ]]; then
      completed_sources["$source"]=1
    fi
  done < "$results_file"
  echo "MCC_STAGE2_RESUME completed=${#completed_sources[@]} retrying_non_ok=1 results=$results_file"
else
  rm -f "$log_file" "$results_file"
  printf 'source\tstatus\toutput\n' > "$results_file"
fi
qemu_accel_args=()

if [[ "$MYAOS_STAGE2_QEMU_ACCEL" == "auto" ]]; then
  if [[ -r /dev/kvm && -w /dev/kvm ]] &&
     qemu-system-x86_64 -accel help 2>/dev/null | awk '$1 == "kvm" { found = 1 } END { exit found ? 0 : 1 }'; then
    qemu_accel_args=(-accel kvm)
  fi
elif [[ "$MYAOS_STAGE2_QEMU_ACCEL" != "none" ]]; then
  qemu_accel_args=(-accel "$MYAOS_STAGE2_QEMU_ACCEL")
fi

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

if [[ "$MYAOS_STAGE2_INCLUDE_SELF" == "1" && -n "$self_source" ]]; then
  sources+=("$self_source")
fi

if [[ "${#sources[@]}" -eq 0 ]]; then
  echo "no PROGRAM_SOURCES found in Makefile" >&2
  exit 1
fi

tmp_dir="$(mktemp -d)"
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

ok_count=0
fail_count=0
missing_count=0

total_count="${#sources[@]}"
if (( MYAOS_STAGE2_CHUNK_SIZE < 1 )); then
  echo "MYAOS_STAGE2_CHUNK_SIZE must be >= 1" >&2
  exit 1
fi
if (( MYAOS_STAGE2_MAX_AUTORUN_BYTES < 1 )); then
  echo "MYAOS_STAGE2_MAX_AUTORUN_BYTES must be >= 1" >&2
  exit 1
fi
if (( MYAOS_STAGE2_START < 0 || MYAOS_STAGE2_START > total_count )); then
  echo "MYAOS_STAGE2_START is out of range" >&2
  exit 1
fi

range_start="$MYAOS_STAGE2_START"
range_end="$total_count"
if (( MYAOS_STAGE2_COUNT > 0 && range_start + MYAOS_STAGE2_COUNT < range_end )); then
  range_end=$((range_start + MYAOS_STAGE2_COUNT))
fi

chunk_start="$range_start"
while (( chunk_start < range_end )); do
  chunk_end=$((chunk_start + MYAOS_STAGE2_CHUNK_SIZE))
  if (( chunk_end > range_end )); then
    chunk_end="$range_end"
  fi

  autorun_file="$tmp_dir/autorun_${chunk_start}_${chunk_end}.sh"
  chunk_log="build/mcc/stage2_userspace_matrix.${chunk_start}_${chunk_end}.log"
  chunk_esp_img="$tmp_dir/esp_${chunk_start}_${chunk_end}.img"
  chunk_started_ms="$(date +%s%3N)"
  chunk_indices=()
  for ((idx = chunk_start; idx < chunk_end; idx++)); do
    if [[ -z "${completed_sources[${sources[$idx]}]+present}" ]]; then
      chunk_indices+=("$idx")
    fi
  done
  if (( ${#chunk_indices[@]} == 0 )); then
    echo "MCC_STAGE2_CHUNK_SKIP start=$chunk_start end=$chunk_end reason=already-ok"
    chunk_start="$chunk_end"
    continue
  fi
  echo "MCC_STAGE2_CHUNK start=$chunk_start end=$chunk_end sources=$((chunk_end - chunk_start))"
  cp "$base_boot_img" build/boot.img
  cp build/esp.img "$chunk_esp_img"
  {
    printf 'debug on\n'
    if [[ "$MYAOS_STAGE2_BOOTSTRAP_TRACE" == "1" ]]; then
      printf 'mcc --trace /src/programs/system/mcc.c -o /tmp/mcc_self.elf\n'
    else
      printf 'mcc /src/programs/system/mcc.c -o /tmp/mcc_self.elf\n'
    fi
    for idx in "${chunk_indices[@]}"; do
      out_base="st2$(printf '%03u' "$idx")"
      out_suffix="elf"
      compile_flag=""
      if stage2_source_is_object_only "${sources[$idx]}"; then
        out_suffix="o"
        compile_flag="-c "
      fi
      trace_this=0
      trace_args=""
      if [[ "$MYAOS_STAGE2_TRACE" == "1" || "${sources[$idx]}" == "$MYAOS_STAGE2_TRACE_SOURCE" ]]; then
        trace_this=1
        trace_args="--trace"
        if [[ "${MYAOS_STAGE2_TRACE_VERBOSE:-0}" == "1" ]]; then
          trace_args="$trace_args --trace-verbose"
        fi
      fi
      if [[ "$trace_this" == "1" ]]; then
        printf 'load /tmp/mcc_self.elf %s %s/src/%s -o /tmp/%s.%s\n' "$trace_args" "$compile_flag" "${sources[$idx]}" "$out_base" "$out_suffix"
      else
        printf 'load /tmp/mcc_self.elf %s/src/%s -o /tmp/%s.%s\n' "$compile_flag" "${sources[$idx]}" "$out_base" "$out_suffix"
      fi
      if [[ "$MYAOS_STAGE2_CLEAN_OUTPUTS" == "1" ]]; then
        printf 'del /tmp/%s.%s\n' "$out_base" "$out_suffix"
      fi
    done
    printf 'poweroff\n'
  } > "$autorun_file"
  autorun_size="$(wc -c < "$autorun_file")"
  if (( autorun_size > MYAOS_STAGE2_MAX_AUTORUN_BYTES )); then
    echo "stage2 autorun for chunk ${chunk_start}-${chunk_end} is ${autorun_size} bytes; reduce MYAOS_STAGE2_CHUNK_SIZE below ${MYAOS_STAGE2_CHUNK_SIZE}" >&2
    echo "hint: MyaOS shell currently reads autorun scripts through a 64KiB buffer" >&2
    exit 1
  fi
  mcopy -o -i build/boot.img "$autorun_file" ::/autorun.sh
  : > "$chunk_log"

  qemu_rc=0
  if timeout "$MYAOS_STAGE2_TIMEOUT" qemu-system-x86_64 \
    -machine q35 \
    "${qemu_accel_args[@]}" \
    -m 1536M \
    -display none \
    -serial none \
    -debugcon "file:$chunk_log" \
    -global isa-debugcon.iobase=0xe9 \
    -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
    -drive if=pflash,format=raw,file="$OVMF_VARS" \
    -drive file=build/boot.img,format=raw \
    -drive file="$chunk_esp_img",format=raw; then
    qemu_rc=0
  else
    qemu_rc=$?
  fi

  if [[ "$qemu_rc" -ne 0 && "$qemu_rc" -ne 124 ]]; then
    echo "qemu failed for chunk ${chunk_start}-${chunk_end} with rc=$qemu_rc" >&2
    [[ -f "$chunk_log" ]] && tail -n 200 "$chunk_log" >&2
    exit 1
  fi
  if [[ ! -s "$chunk_log" ]]; then
    echo "runtime log was not produced or is empty for chunk ${chunk_start}-${chunk_end}" >&2
    echo "hint: this test needs a MYAOS_DEBUG=1 image; leave MYAOS_STAGE2_FORCE_REBUILD=1 unless build flags are already correct" >&2
    exit 1
  fi

  {
    printf '\n[MCC_STAGE2_MATRIX_CHUNK start=%u end=%u]\n' "$chunk_start" "$chunk_end"
    cat "$chunk_log"
  } >> "$log_file"

  if ! rg -a -q "mcc: wrote /tmp/mcc_self\\.elf" "$chunk_log"; then
    echo "stage2 bootstrap compiler was not produced for chunk ${chunk_start}-${chunk_end}" >&2
    strings "$chunk_log" | tail -n 200 >&2
    for idx in "${chunk_indices[@]}"; do
      printf '%s\tmissing\t/tmp/mcc_self.elf\n' "${sources[$idx]}" >> "$results_file"
      missing_count=$((missing_count + 1))
    done
    chunk_start="$chunk_end"
    continue
  fi

  for ((idx = chunk_start; idx < chunk_end; idx++)); do
    src="${sources[$idx]}"
    out_base="st2$(printf '%03u' "$idx")"
    out_suffix="elf"
    compile_flag=""
    if stage2_source_is_object_only "$src"; then
      out_suffix="o"
      compile_flag="-c "
    fi
    out_path="/tmp/${out_base}.${out_suffix}"
    trace_this=0
    trace_args=""
    if [[ "$MYAOS_STAGE2_TRACE" == "1" || "$src" == "$MYAOS_STAGE2_TRACE_SOURCE" ]]; then
      trace_this=1
      trace_args="--trace"
      if [[ "${MYAOS_STAGE2_TRACE_VERBOSE:-0}" == "1" ]]; then
        trace_args="$trace_args --trace-verbose"
      fi
    fi
    if [[ "$trace_this" == "1" ]]; then
      cmd="load /tmp/mcc_self.elf ${trace_args} ${compile_flag}/src/${src} -o ${out_path}"
    else
      cmd="load /tmp/mcc_self.elf ${compile_flag}/src/${src} -o ${out_path}"
    fi
    if rg -a -q "\\[debug\\] script exec: ${cmd}" "$chunk_log"; then
      if rg -a -q "mcc: wrote ${out_path}" "$chunk_log"; then
        printf '%s\tok\t%s\n' "$src" "$out_path" >> "$results_file"
        completed_sources["$src"]=1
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

  echo "MCC_STAGE2_CHUNK_DONE start=$chunk_start end=$chunk_end ok=$ok_count fail=$fail_count missing=$missing_count duration_ms=$(($(date +%s%3N) - chunk_started_ms))"

  chunk_start="$chunk_end"
done

printf 'mcc stage2 userspace matrix: ok=%u fail=%u missing=%u range=%u..%u total=%u log=%s results=%s\n' \
  "$ok_count" "$fail_count" "$missing_count" "$range_start" "$range_end" "$total_count" "$log_file" "$results_file"

if (( missing_count > 0 )); then
  exit 2
fi
if (( fail_count > 0 )); then
  exit 1
fi
