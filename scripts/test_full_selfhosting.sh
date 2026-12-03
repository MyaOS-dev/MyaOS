#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

stage2_timeout="${MYAOS_FULL_SELFHOST_STAGE2_TIMEOUT:-21600s}"
artifact_timeout="${MYAOS_FULL_SELFHOST_ARTIFACT_TIMEOUT:-7200s}"
results_file="build/mcc/full_selfhosting.tsv"
stage2_results="build/mcc/stage2_userspace_matrix.tsv"
stage2_log="build/mcc/stage2_userspace_matrix.log"
myamkfs_log="build/mcc/myamkfs_stage2_smoke.log"

mkdir -p build/mcc
printf 'check\tstatus\tdetail\n' > "$results_file"

command_source_count="$(awk '
  /^PROGRAM_SOURCES :=/ { on = 1; next }
  on && NF == 0 { exit }
  on {
    for (i = 1; i <= NF; i++) {
      if ($i ~ /^programs\/.*\.c$/ && $i != "programs/system/mcc.c") count++
    }
  }
  END { print count + 0 }
' Makefile)"
if [[ "$command_source_count" != "111" ]]; then
  echo "full selfhosting gate expected 111 non-mcc command sources, found $command_source_count" >&2
  exit 1
fi

start_ms="$(date +%s%3N)"
MYAOS_STAGE2_COUNT=0 \
MYAOS_STAGE2_CHUNK_SIZE="${MYAOS_FULL_SELFHOST_STAGE2_CHUNK_SIZE:-16}" \
MYAOS_STAGE2_MAX_AUTORUN_BYTES="${MYAOS_STAGE2_MAX_AUTORUN_BYTES:-65535}" \
MYAOS_STAGE2_TIMEOUT="$stage2_timeout" \
MYAOS_STAGE2_CLEAN_OUTPUTS=1 \
MYAOS_STAGE2_RESUME="${MYAOS_FULL_SELFHOST_STAGE2_RESUME:-0}" \
./scripts/mcc_stage2_userspace_matrix.sh
stage2_ms="$(($(date +%s%3N) - start_ms))"

stage2_ok="$(awk -F '\t' 'NR > 1 && $2 == "ok" { count++ } END { print count + 0 }' "$stage2_results")"
stage2_bad="$(awk -F '\t' 'NR > 1 && $2 != "ok" { count++ } END { print count + 0 }' "$stage2_results")"
if [[ "$stage2_ok" != "$command_source_count" || "$stage2_bad" != "0" ]]; then
  echo "full selfhosting stage2 matrix is incomplete: ok=$stage2_ok bad=$stage2_bad expected=$command_source_count" >&2
  exit 1
fi
printf 'stage2-command-sources\tok\tcount=%s duration_ms=%s results=%s log=%s\n' \
  "$stage2_ok" "$stage2_ms" "$stage2_results" "$stage2_log" >> "$results_file"

start_ms="$(date +%s%3N)"
MYAOS_MYAMKFS_STAGE2_TIMEOUT="${MYAOS_FULL_SELFHOST_MYAMKFS_TIMEOUT:-1800s}" \
MYAOS_MYAMKFS_STAGE2_FORCE_REBUILD=0 \
./scripts/test_myamkfs_stage2_smoke.sh
myamkfs_ms="$(($(date +%s%3N) - start_ms))"
for module in fat32 rootfs bootfs iso9660; do
  if ! rg -a -q "mcc: wrote /tmp/myamkfs-${module}\\.o" "$myamkfs_log"; then
    echo "full selfhosting gate is missing stage2 myamkfs module: $module" >&2
    exit 1
  fi
done
if ! rg -a -q "myald: wrote /tmp/myamkfs_stage2\\.elf" "$myamkfs_log" ||
   ! rg -a -q "myamkfs: smoke v2 v2.1 populate ok" "$myamkfs_log"; then
  echo "full selfhosting gate is missing linked/direct-population myamkfs evidence" >&2
  exit 1
fi
printf 'stage2-myamkfs-modules\tok\tcount=4 duration_ms=%s log=%s\n' \
  "$myamkfs_ms" "$myamkfs_log" >> "$results_file"

start_ms="$(date +%s%3N)"
MYAOS_MYAMAKE_SKIP_BUILD=1 \
MYAOS_MYAMAKE_TIMEOUT="$artifact_timeout" \
MYAOS_NATIVE_ARTIFACT_BOOT_SMOKE=1 \
./scripts/native_image_artifacts.sh test
artifact_ms="$(($(date +%s%3N) - start_ms))"
for artifact in myaos-native.img myaos-native-cd.iso; do
  if [[ ! -s "build/native/$artifact" ]]; then
    echo "full selfhosting gate did not extract build/native/$artifact" >&2
    exit 1
  fi
done
if [[ ! -s build/native/myaos-native-mcc.elf ]] ||
   ! od -An -tx1 -N4 build/native/myaos-native-mcc.elf | tr -d '[:space:]' | grep -qx '7f454c46'; then
  echo "full selfhosting gate did not retain an ELF /bin/mcc.elf from the native MyaFS v2.1 root" >&2
  exit 1
fi
for log in build/native/myaos-native-hdd-boot.log build/native/myaos-native-cd-boot.log; do
  if ! rg -a -q "myaos shell|\\[shell\\] main entry" "$log"; then
    echo "full selfhosting gate boot evidence missing from $log" >&2
    exit 1
  fi
done
printf 'native-hdd-cd-artifacts\tok\tduration_ms=%s hdd=build/native/myaos-native.img cd=build/native/myaos-native-cd.iso\n' \
  "$artifact_ms" >> "$results_file"

printf 'full-selfhosting\tok\tcommands=%s internal_modules=4 total_non_mcc=115\n' \
  "$command_source_count" >> "$results_file"
echo "full selfhosting: ok evidence=$results_file"
