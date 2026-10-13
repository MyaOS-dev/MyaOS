#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-.ovmf/OVMF_VARS.4m.fd}"
OVMF_VARS_TEMPLATE="${OVMF_VARS_TEMPLATE:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
MYAOS_MYAMAKE_TIMEOUT="${MYAOS_MYAMAKE_TIMEOUT:-360s}"
MYAOS_MYAMAKE_SKIP_BUILD="${MYAOS_MYAMAKE_SKIP_BUILD:-0}"
MYAOS_MYAMAKE_TARGET="${1:-${MYAOS_MYAMAKE_TARGET:-userspace-text}}"
MYAOS_MYAMAKE_MAKEFILE="${MYAOS_MYAMAKE_MAKEFILE:-/src/Makefile}"
MYAOS_MYAMAKE_DEBUG="${MYAOS_MYAMAKE_DEBUG:-1}"
MYAOS_MYAMAKE_DEBUG_CFLAGS="${MYAOS_MYAMAKE_DEBUG_CFLAGS:--O2}"
MYAOS_MYAMAKE_FORCE_REBUILD="${MYAOS_MYAMAKE_FORCE_REBUILD:-1}"
MYAOS_MYAMAKE_EXPECT_FAILURE="${MYAOS_MYAMAKE_EXPECT_FAILURE:-0}"
MYAOS_MYAMAKE_EXPORT_PATH="${MYAOS_MYAMAKE_EXPORT_PATH:-}"
MYAOS_MYAMAKE_EXPORT_OUT="${MYAOS_MYAMAKE_EXPORT_OUT:-}"
MYAOS_MYAMAKE_EXPORT_EXPECT_ELF="${MYAOS_MYAMAKE_EXPORT_EXPECT_ELF:-0}"
MYAOS_MYAMAKE_QEMU_ACCEL="${MYAOS_MYAMAKE_QEMU_ACCEL:-${MYAOS_QEMU_ACCEL:-auto}}"
MYAOS_MYAMAKE_SHELL_DEBUG="${MYAOS_MYAMAKE_SHELL_DEBUG:-0}"
MYAOS_MYAMAKE_EXTRA_DRIVE="${MYAOS_MYAMAKE_EXTRA_DRIVE:-}"
MYAOS_MYAMAKE_EXTRA_DRIVE_SOURCE="${MYAOS_MYAMAKE_EXTRA_DRIVE_SOURCE:-label:native-out}"
MYAOS_MYAMAKE_EXTRA_DRIVE_MODE="${MYAOS_MYAMAKE_EXTRA_DRIVE_MODE:-ahci}"
MYAOS_MYAMAKE_EXTRA_MOUNT_PATH="${MYAOS_MYAMAKE_EXTRA_MOUNT_PATH:-/out}"
MYAOS_MYAMAKE_EXTRA_MOUNT_FSTYPE="${MYAOS_MYAMAKE_EXTRA_MOUNT_FSTYPE:-myafs}"
MYAOS_MYAMAKE_EXPECT_LOG="${MYAOS_MYAMAKE_EXPECT_LOG:-}"
MYAOS_MYAMAKE_QEMU_MEM="${MYAOS_MYAMAKE_QEMU_MEM:-1536M}"

if [[ ! -f "$OVMF_CODE" ]]; then
  echo "missing OVMF code file: $OVMF_CODE" >&2
  exit 1
fi

if [[ "$MYAOS_MYAMAKE_SKIP_BUILD" != "1" ]]; then
  make_args=(-j4)
  if [[ "$MYAOS_MYAMAKE_FORCE_REBUILD" == "1" ]]; then
    make_args+=(-B)
  fi
  if [[ "$MYAOS_MYAMAKE_DEBUG" == "1" ]]; then
    make "${make_args[@]}" MYAOS_DEBUG=1 DEBUG_CFLAGS="$MYAOS_MYAMAKE_DEBUG_CFLAGS" build/boot.img build/esp.img >/dev/null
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
log_safe_target="$(printf '%s' "$MYAOS_MYAMAKE_TARGET" | sed 's/[^A-Za-z0-9_.-]/_/g')"
log_safe_makefile="$(printf '%s' "$MYAOS_MYAMAKE_MAKEFILE" | sed 's/[^A-Za-z0-9_.-]/_/g')"
log_file="build/mcc/myamake_selfhost_${log_safe_makefile}_${log_safe_target}.log"
done_marker="MYAMAKE_AUTORUN_DONE_${log_safe_target}"
base_boot_img="build/mcc/myamake_selfhost.boot.base.img"
run_root_img="build/mcc/myamake_selfhost.root.img"
autorun_file="$(mktemp)"
restore_boot=0
qemu_accel_args=()
qemu_extra_drive_args=()

if [[ "$MYAOS_MYAMAKE_QEMU_ACCEL" == "auto" ]]; then
  if [[ -r /dev/kvm && -w /dev/kvm ]] &&
     qemu-system-x86_64 -accel help 2>/dev/null | awk '$1 == "kvm" { found = 1 } END { exit found ? 0 : 1 }'; then
    qemu_accel_args=(-accel kvm)
  fi
elif [[ "$MYAOS_MYAMAKE_QEMU_ACCEL" != "none" ]]; then
  qemu_accel_args=(-accel "$MYAOS_MYAMAKE_QEMU_ACCEL")
fi

if [[ -n "$MYAOS_MYAMAKE_EXTRA_DRIVE" ]]; then
  if [[ ! -f "$MYAOS_MYAMAKE_EXTRA_DRIVE" ]]; then
    echo "extra QEMU drive does not exist: $MYAOS_MYAMAKE_EXTRA_DRIVE" >&2
    exit 1
  fi
  case "$MYAOS_MYAMAKE_EXTRA_DRIVE_MODE" in
    nvme)
      qemu_extra_drive_args=(
        -drive if=none,id=myaos_native_out,file="$MYAOS_MYAMAKE_EXTRA_DRIVE",format=raw
        -device nvme,serial=myaosnativeout,drive=myaos_native_out
      )
      ;;
    nvme-ns)
      qemu_extra_drive_args=(
        -drive if=none,id=myaos_native_out,file="$MYAOS_MYAMAKE_EXTRA_DRIVE",format=raw
        -device nvme,id=myaos_native_nvme,serial=myaosnativeout
        -device nvme-ns,drive=myaos_native_out,bus=myaos_native_nvme
      )
      ;;
    ahci)
      qemu_extra_drive_args=(
        -device ich9-ahci,id=myaos_native_ahci
        -drive if=none,id=myaos_native_out,file="$MYAOS_MYAMAKE_EXTRA_DRIVE",format=raw
        -device ide-hd,drive=myaos_native_out,bus=myaos_native_ahci.0
      )
      ;;
    drive)
      qemu_extra_drive_args=(
        -drive file="$MYAOS_MYAMAKE_EXTRA_DRIVE",format=raw
      )
      ;;
    *)
      echo "unknown extra QEMU drive mode: $MYAOS_MYAMAKE_EXTRA_DRIVE_MODE" >&2
      exit 2
      ;;
  esac
fi

expected_link_count() {
  if [[ ! -f build/selfhost/Makefile ]]; then
    echo 0
    return
  fi
  awk -v target="$MYAOS_MYAMAKE_TARGET" '
    /^[^[:space:]#][^:]*:/ {
      split($0, parts, ":")
      rule_target = parts[1]
      gsub(/^[ \t]+|[ \t]+$/, "", rule_target)
      rule_deps[rule_target] = parts[2]
      current_rule = rule_target
      next
    }
    /^[ \t]+/ && current_rule != "" {
      cmd = $0
      sub(/^[ \t]+/, "", cmd)
      sub(/[ \t]+#.*$/, "", cmd)
      while (cmd ~ /^[@-]/) {
        cmd = substr(cmd, 2)
      }
      n = split(cmd, words, /[ \t]+/)
      if (n >= 1 && (words[1] == "myas" || words[1] == "$(AS)")) {
        rule_tool[current_rule] = "as"
      }
      if (n >= 4 && (words[1] == "myamake" || words[1] == "$(MAKE)") && words[2] == "-f" && words[3] == "/src/Makefile") {
        rule_cmd_deps[current_rule] = rule_cmd_deps[current_rule] " " words[4]
      }
      next
    }
    function count_links(t, deps, n, i, dep, total) {
      if (t ~ /^\/(tmp|home)\/.*\.elf$/) {
        return 1
      }
      if (!(t in rule_deps) || seen[t]) {
        return 0
      }
      seen[t] = 1
      total = 0
      n = split(rule_deps[t], deps, /[ \t]+/)
      for (i = 1; i <= n; i++) {
        dep = deps[i]
        if (dep == "") {
          continue
        }
        total += count_links(dep)
      }
      n = split(rule_cmd_deps[t], deps, /[ \t]+/)
      for (i = 1; i <= n; i++) {
        dep = deps[i]
        if (dep == "") {
          continue
        }
        total += count_links(dep)
      }
      return total
    }
    END {
      print count_links(target)
    }
  ' build/selfhost/Makefile
}

expected_asm_object_count() {
  if [[ ! -f build/selfhost/Makefile ]]; then
    echo 0
    return
  fi
  awk -v target="$MYAOS_MYAMAKE_TARGET" '
    /^[^[:space:]#][^:]*:/ {
      split($0, parts, ":")
      rule_target = parts[1]
      gsub(/^[ \t]+|[ \t]+$/, "", rule_target)
      rule_deps[rule_target] = parts[2]
      current_rule = rule_target
      next
    }
    /^[ \t]+/ && current_rule != "" {
      cmd = $0
      sub(/^[ \t]+/, "", cmd)
      sub(/[ \t]+#.*$/, "", cmd)
      while (cmd ~ /^[@-]/) {
        cmd = substr(cmd, 2)
      }
      n = split(cmd, words, /[ \t]+/)
      if (n >= 1 && (words[1] == "myas" || words[1] == "$(AS)")) {
        rule_tool[current_rule] = "as"
        rule_as_count[current_rule]++
      }
      if (n >= 4 && (words[1] == "myamake" || words[1] == "$(MAKE)") && words[2] == "-f" && words[3] == "/src/Makefile") {
        rule_cmd_deps[current_rule] = rule_cmd_deps[current_rule] " " words[4]
      }
      next
    }
    function count_objects(t, deps, n, i, dep, total) {
      if (!(t in rule_deps) || seen[t]) {
        return 0
      }
      seen[t] = 1
      total = rule_as_count[t] + 0
      n = split(rule_deps[t], deps, /[ \t]+/)
      for (i = 1; i <= n; i++) {
        dep = deps[i]
        if (dep == "") {
          continue
        }
        total += count_objects(dep)
      }
      n = split(rule_cmd_deps[t], deps, /[ \t]+/)
      for (i = 1; i <= n; i++) {
        dep = deps[i]
        if (dep == "") {
          continue
        }
        total += count_objects(dep)
      }
      return total
    }
    END {
      print count_objects(target)
    }
  ' build/selfhost/Makefile
}

expected_c_object_count() {
  if [[ ! -f build/selfhost/Makefile ]]; then
    echo 0
    return
  fi
  awk -v target="$MYAOS_MYAMAKE_TARGET" '
    /^[^[:space:]#][^:]*:/ {
      split($0, parts, ":")
      rule_target = parts[1]
      gsub(/^[ \t]+|[ \t]+$/, "", rule_target)
      rule_deps[rule_target] = parts[2]
      current_rule = rule_target
      next
    }
    /^[ \t]+/ && current_rule != "" {
      cmd = $0
      sub(/^[ \t]+/, "", cmd)
      sub(/[ \t]+#.*$/, "", cmd)
      while (cmd ~ /^[@-]/) {
        cmd = substr(cmd, 2)
      }
      n = split(cmd, words, /[ \t]+/)
      if (n >= 1 && (words[1] == "mcc" || words[1] == "$(CC)")) {
        rule_tool[current_rule] = "cc"
        rule_cc_count[current_rule]++
      }
      if (n >= 4 && (words[1] == "myamake" || words[1] == "$(MAKE)") && words[2] == "-f" && words[3] == "/src/Makefile") {
        rule_cmd_deps[current_rule] = rule_cmd_deps[current_rule] " " words[4]
      }
      next
    }
    function count_objects(t, deps, n, i, dep, total) {
      if (!(t in rule_deps) || seen[t]) {
        return 0
      }
      seen[t] = 1
      total = rule_cc_count[t] + 0
      n = split(rule_deps[t], deps, /[ \t]+/)
      for (i = 1; i <= n; i++) {
        dep = deps[i]
        if (dep == "") {
          continue
        }
        total += count_objects(dep)
      }
      n = split(rule_cmd_deps[t], deps, /[ \t]+/)
      for (i = 1; i <= n; i++) {
        dep = deps[i]
        if (dep == "") {
          continue
        }
        total += count_objects(dep)
      }
      return total
    }
    END {
      print count_objects(target)
    }
  ' build/selfhost/Makefile
}

cleanup() {
  rm -f "$autorun_file"
  if [[ "$restore_boot" == "1" && -f "$base_boot_img" ]]; then
    cp "$base_boot_img" build/boot.img
  fi
}
trap cleanup EXIT

cp build/boot.img "$base_boot_img"
restore_boot=1
cp build/esp.img "$run_root_img"

{
  if [[ "$MYAOS_MYAMAKE_SHELL_DEBUG" == "1" ]]; then
    printf 'debug on\n'
  fi
  if [[ -n "$MYAOS_MYAMAKE_EXTRA_DRIVE" ]]; then
    printf 'attach %s %s %s\n' \
      "$MYAOS_MYAMAKE_EXTRA_DRIVE_SOURCE" \
      "$MYAOS_MYAMAKE_EXTRA_MOUNT_PATH" \
      "$MYAOS_MYAMAKE_EXTRA_MOUNT_FSTYPE"
  fi
  printf 'myamake -f %s %s\n' "$MYAOS_MYAMAKE_MAKEFILE" "$MYAOS_MYAMAKE_TARGET"
  printf 'echo %s\n' "$done_marker"
  if [[ -n "$MYAOS_MYAMAKE_EXPORT_PATH" ]]; then
    printf 'dumphex %s\n' "$MYAOS_MYAMAKE_EXPORT_PATH"
  fi
  printf 'poweroff\n'
} > "$autorun_file"
mcopy -o -i build/boot.img "$autorun_file" ::/autorun.sh
: > "$log_file"

qemu_rc=0
if timeout "$MYAOS_MYAMAKE_TIMEOUT" qemu-system-x86_64 \
  "${qemu_accel_args[@]}" \
  -machine q35 \
  -m "$MYAOS_MYAMAKE_QEMU_MEM" \
  -display none \
  -serial none \
  -debugcon "file:$log_file" \
  -global isa-debugcon.iobase=0xe9 \
  -drive if=pflash,format=raw,readonly=on,file="$OVMF_CODE" \
  -drive if=pflash,format=raw,file="$OVMF_VARS" \
  -drive file=build/boot.img,format=raw \
  -drive file="$run_root_img",format=raw \
  "${qemu_extra_drive_args[@]}"; then
  qemu_rc=0
else
  qemu_rc=$?
fi

if [[ "$qemu_rc" -ne 0 ]]; then
  echo "qemu failed for myamake target $MYAOS_MYAMAKE_TARGET with rc=$qemu_rc" >&2
  [[ -f "$log_file" ]] && tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ ! -s "$log_file" ]]; then
  echo "runtime log was not produced or is empty for myamake target $MYAOS_MYAMAKE_TARGET" >&2
  echo "hint: this test needs a MYAOS_DEBUG=1 image; leave MYAOS_MYAMAKE_FORCE_REBUILD=1 unless build flags are already correct" >&2
  exit 1
fi
if ! rg -a -F -q "$done_marker" "$log_file"; then
  echo "myamake target $MYAOS_MYAMAKE_TARGET did not finish autorun" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if ! rg -a -q "myamake: target ${MYAOS_MYAMAKE_TARGET}" "$log_file"; then
  echo "myamake target marker missing for $MYAOS_MYAMAKE_TARGET" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ "$MYAOS_MYAMAKE_EXPECT_FAILURE" == "1" ]]; then
  if ! rg -a -q "myamake: command exit=|warning: script command returned non-zero status" "$log_file"; then
    echo "myamake target $MYAOS_MYAMAKE_TARGET was expected to fail but did not" >&2
    tail -n 200 "$log_file" >&2
    exit 1
  fi
elif rg -a -q "myamake: command exit=|myamake: .*failed|myamake: missing dependency|\\[pf\\]|execution error|kernel panic|panic:" "$log_file"; then
  echo "myamake target $MYAOS_MYAMAKE_TARGET failed" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ -n "$MYAOS_MYAMAKE_EXPECT_LOG" ]] &&
   ! rg -a -q "$MYAOS_MYAMAKE_EXPECT_LOG" "$log_file"; then
  echo "myamake target $MYAOS_MYAMAKE_TARGET missing expected log: $MYAOS_MYAMAKE_EXPECT_LOG" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ -n "$MYAOS_MYAMAKE_EXPORT_PATH" ]]; then
  if ! rg -a -F -q "MYAHEX begin path=$MYAOS_MYAMAKE_EXPORT_PATH" "$log_file" ||
     ! rg -a -F -q "MYAHEX end path=$MYAOS_MYAMAKE_EXPORT_PATH" "$log_file"; then
    echo "myamake target $MYAOS_MYAMAKE_TARGET did not export $MYAOS_MYAMAKE_EXPORT_PATH" >&2
    tail -n 200 "$log_file" >&2
    exit 1
  fi
  if rg -a -q "dumphex: failed|sh: unknown command: dumphex|sh: spawn failed" "$log_file"; then
    echo "myamake target $MYAOS_MYAMAKE_TARGET export failed for $MYAOS_MYAMAKE_EXPORT_PATH" >&2
    tail -n 200 "$log_file" >&2
    exit 1
  fi
  if [[ -n "$MYAOS_MYAMAKE_EXPORT_OUT" ]]; then
    python3 - "$log_file" "$MYAOS_MYAMAKE_EXPORT_OUT" "$MYAOS_MYAMAKE_EXPORT_PATH" <<'PY'
import re
import sys

log_path, out_path, wanted_path = sys.argv[1], sys.argv[2], sys.argv[3]
with open(log_path, "rb") as fh:
    text = fh.read().decode("latin1", "ignore")

in_block = False
size = None
chunks = []
ended = False
for line in text.splitlines():
    if not in_block:
        marker = f"MYAHEX begin path={wanted_path}"
        idx = line.find(marker)
        if idx < 0:
            continue
        m = re.search(r"size=([0-9]+)", line[idx:])
        if not m:
            raise SystemExit(f"missing MYAHEX size for {wanted_path}")
        size = int(m.group(1))
        in_block = True
        chunks = []
        continue

    data_idx = line.find("MYAHEX data ")
    if data_idx >= 0:
        m = re.match(r"([0-9a-fA-F]+)", line[data_idx + len("MYAHEX data "):])
        if not m:
            raise SystemExit("bad MYAHEX data line")
        chunks.append(m.group(1))
        continue

    end_marker = f"MYAHEX end path={wanted_path}"
    end_idx = line.find(end_marker)
    if end_idx >= 0:
        m = re.search(r"bytes=([0-9]+)", line[end_idx:])
        if not m:
            raise SystemExit(f"missing MYAHEX end size for {wanted_path}")
        if size is not None and int(m.group(1)) != size:
            raise SystemExit(f"MYAHEX size mismatch begin={size} end={m.group(1)}")
        ended = True
        break

if not ended or size is None:
    raise SystemExit(f"MYAHEX block not found for {wanted_path}")

hex_text = "".join(chunks)
if len(hex_text) != size * 2:
    raise SystemExit(f"MYAHEX hex length mismatch got={len(hex_text)} expected={size * 2}")
data = bytes.fromhex(hex_text)
if len(data) != size:
    raise SystemExit(f"MYAHEX decoded size mismatch got={len(data)} expected={size}")

with open(out_path, "wb") as fh:
    fh.write(data)
PY
    if [[ "$MYAOS_MYAMAKE_EXPORT_EXPECT_ELF" == "1" ]]; then
      python3 - "$MYAOS_MYAMAKE_EXPORT_OUT" <<'PY'
import struct
import sys

path = sys.argv[1]
with open(path, "rb") as fh:
    data = fh.read(64)
if len(data) < 64 or data[:4] != b"\x7fELF":
    raise SystemExit(f"{path}: missing ELF64 magic")
if data[4] != 2 or data[5] != 1:
    raise SystemExit(f"{path}: expected little-endian ELF64")
e_type, e_machine = struct.unpack_from("<HH", data, 16)
if e_type != 2 or e_machine != 62:
    raise SystemExit(f"{path}: expected x86_64 ET_EXEC, got type={e_type} machine={e_machine}")
PY
    fi
  fi
fi

linked_count="$(rg -a -c "(myald: wrote|mcc: wrote) /(tmp|home)/.*\\.elf" "$log_file" || true)"
object_count="$(rg -a -c "mcc: wrote /(tmp|home)/.*\\.(o|elf)" "$log_file" || true)"
asm_object_count="$(rg -a -c "myas: wrote /(tmp|home)/.*\\.o" "$log_file" || true)"
linked_count="${linked_count:-0}"
object_count="${object_count:-0}"
asm_object_count="${asm_object_count:-0}"
expected_links="$(expected_link_count)"
if [[ "$MYAOS_MYAMAKE_EXPECT_FAILURE" != "1" && "$expected_links" =~ ^[0-9]+$ ]] && [[ "$expected_links" -gt 0 ]] && [[ "$linked_count" -ne "$expected_links" ]]; then
  echo "myamake target $MYAOS_MYAMAKE_TARGET linked $linked_count ELF files, expected $expected_links" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
expected_asm_objects="$(expected_asm_object_count)"
if [[ "$MYAOS_MYAMAKE_EXPECT_FAILURE" != "1" && "$expected_asm_objects" =~ ^[0-9]+$ ]] && [[ "$expected_asm_objects" -gt 0 ]] && [[ "$asm_object_count" -ne "$expected_asm_objects" ]]; then
  echo "myamake target $MYAOS_MYAMAKE_TARGET assembled $asm_object_count objects, expected $expected_asm_objects" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
expected_c_objects="$(expected_c_object_count)"
if [[ "$MYAOS_MYAMAKE_EXPECT_FAILURE" != "1" && "$expected_c_objects" =~ ^[0-9]+$ ]] && [[ "$expected_c_objects" -gt 0 ]] && [[ "$object_count" -ne "$expected_c_objects" ]]; then
  echo "myamake target $MYAOS_MYAMAKE_TARGET compiled $object_count C objects, expected $expected_c_objects" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ "$MYAOS_MYAMAKE_EXPECT_FAILURE" == "1" ]]; then
  echo "myamake selfhost target $MYAOS_MYAMAKE_TARGET: expected failure ok log=$log_file"
elif [[ -n "$MYAOS_MYAMAKE_EXPORT_OUT" ]]; then
  echo "myamake selfhost target $MYAOS_MYAMAKE_TARGET: ok objects=$object_count asm_objects=$asm_object_count linked=$linked_count export=$MYAOS_MYAMAKE_EXPORT_OUT log=$log_file"
else
  echo "myamake selfhost target $MYAOS_MYAMAKE_TARGET: ok objects=$object_count asm_objects=$asm_object_count linked=$linked_count log=$log_file"
fi
