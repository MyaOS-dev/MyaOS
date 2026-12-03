#!/usr/bin/env bash
set -euo pipefail

ROOT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$ROOT_DIR"

OVMF_CODE="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
OVMF_VARS="${OVMF_VARS:-.ovmf/OVMF_VARS.4m.fd}"
OVMF_VARS_TEMPLATE="${OVMF_VARS_TEMPLATE:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
MYAOS_RUNTIME_TIMEOUT="${MYAOS_RUNTIME_TIMEOUT:-600s}"

if [[ ! -f "$OVMF_CODE" ]]; then
  echo "missing OVMF code file: $OVMF_CODE" >&2
  exit 1
fi

make clean >/dev/null
make -j4 MYAOS_DEBUG=1 >/dev/null

if [[ ! -f "$OVMF_VARS" ]]; then
  if [[ ! -f "$OVMF_VARS_TEMPLATE" ]]; then
    echo "missing OVMF vars file: $OVMF_VARS" >&2
    exit 1
  fi
  mkdir -p "$(dirname "$OVMF_VARS")"
  cp "$OVMF_VARS_TEMPLATE" "$OVMF_VARS"
fi

tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT

cat >"$tmp_dir/mcc_hello.c" <<'EOF'
#include <stdio.h>

int add(int a, int b) {
    return a + b;
}

int main(void) {
    int v = add(20, 22);
    if (v == 42) {
        printf("mcc runtime ok\n");
        return 0;
    }
    return 1;
}
EOF

cat >"$tmp_dir/mcc_ptrlit.c" <<'EOF'
#include "../lib/myaos.h"

int program_main(int argc, char** argv) {
    const char* text = "ptrlit-ok";
    (void)argc;
    (void)argv;

    mya_puts("ptrlit=");
    mya_putln(text);
    return 0;
}
EOF

cat >"$tmp_dir/mcc_u64cmp.c" <<'EOF'
#include "../lib/myaos.h"
#include <stdint.h>

int program_main(int argc, char** argv) {
    uint64_t four_gib = 4ULL * 1024ULL * 1024ULL * 1024ULL;
    uint64_t below = four_gib - 4096ULL;
    uint64_t above = four_gib + 4096ULL;
    (void)argc;
    (void)argv;

    if (below < four_gib && four_gib <= above && above > four_gib && four_gib >= below) {
        mya_putln("u64cmp-ok");
        return 0;
    }
    mya_putln("u64cmp-fail");
    return 1;
}
EOF

cat >"$tmp_dir/mcc_struct_array.c" <<'EOF'
#include "../lib/myaos.h"
#include <stdint.h>

typedef struct {
    uint8_t magic[8];
    uint16_t version;
} header_t;

static int bytes_eq(const uint8_t* a, const uint8_t* b, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

int program_main(int argc, char** argv) {
    header_t hdr;
    (void)argc;
    (void)argv;

    hdr.magic[0] = 'M';
    hdr.magic[1] = 'Y';
    hdr.magic[2] = 'A';
    hdr.magic[3] = 'F';
    hdr.magic[4] = 'S';
    hdr.magic[5] = 'B';
    hdr.magic[6] = '2';
    hdr.magic[7] = '\0';
    hdr.version = 2u;

    if (bytes_eq(hdr.magic, (const uint8_t*)"MYAFSB2", 7u) &&
        bytes_eq((const uint8_t*)hdr.magic, (const uint8_t*)"MYAFSB2", 7u) &&
        hdr.version == 2u) {
        mya_putln("struct-array-decay-ok");
        return 0;
    }
    mya_putln("struct-array-decay-fail");
    return 1;
}
EOF

cat >"$tmp_dir/autorun.sh" <<'EOF'
debug on
debug bad && load /bin/fail.elf
debug bad || load /bin/about.elf
debug on || load /bin/fail.elf
load /bin/ok.elf && load /bin/about.elf
load /bin/less.elf /boot/autorun.sh --keys=jfkbGgq
load /bin/about.elf where
load /bin/about.elf debug
load /bin/meminfo.elf
load /bin/tasks.elf
load /bin/p0check.elf
load /bin/whoami.elf
load /bin/abi.elf
load /bin/seccheck.elf
mcc /boot/mcc_sched.c -o /tmp/mcc_sched.elf
load /tmp/mcc_sched.elf
mcc /boot/mcc_hello.c -o /tmp/mcc_hello.elf
load /tmp/mcc_hello.elf
mcc /boot/mcc_ptrlit.c -o /tmp/mcc_ptrlit.elf
load /tmp/mcc_ptrlit.elf
mcc /boot/mcc_u64cmp.c -o /tmp/mcc_u64cmp.elf
load /tmp/mcc_u64cmp.elf
mcc /boot/mcc_struct_array.c -o /tmp/mcc_struct_array.elf
load /tmp/mcc_struct_array.elf
mcc /boot/mcc_about.c -o /tmp/mcc_about.elf
load /tmp/mcc_about.elf where
load /tmp/mcc_about.elf debug
mcc /boot/mcc_ok.c -o /tmp/mcc_ok.elf
load /tmp/mcc_ok.elf
mcc /boot/mcc_whoami.c -o /tmp/mcc_whoami.elf
load /tmp/mcc_whoami.elf
mcc /boot/mcc_login.c -o /tmp/mcc_login.elf
load /tmp/mcc_login.elf root
mcc /boot/mcc_abi.c -o /tmp/mcc_abi.elf
load /tmp/mcc_abi.elf
mcc /boot/mcc_kill.c -o /tmp/mcc_kill.elf
mcc /boot/mcc_uname.c -o /tmp/mcc_uname.elf
load /tmp/mcc_uname.elf
mcc /boot/mcc_cls.c -o /tmp/mcc_cls.elf
load /tmp/mcc_cls.elf
mcc /boot/mcc_say.c -o /tmp/mcc_say.elf
load /tmp/mcc_say.elf alpha beta
mcc /boot/mcc_pause.c -o /tmp/mcc_pause.elf
load /tmp/mcc_pause.elf 2
mcc /boot/mcc_poweroff.c -o /tmp/mcc_poweroff.elf
mcc /boot/mcc_restart.c -o /tmp/mcc_restart.elf
mcc /boot/mcc_mkfolder.c -o /tmp/mcc_mkfolder.elf
mcc /boot/mcc_whereami.c -o /tmp/mcc_whereami.elf
load /tmp/mcc_whereami.elf
mcc /boot/mcc_newfile.c -o /tmp/mcc_newfile.elf
mcc /boot/mcc_del.c -o /tmp/mcc_del.elf
mcc /boot/mcc_save.c -o /tmp/mcc_save.elf
mcc /boot/mcc_show.c -o /tmp/mcc_show.elf
mcc /boot/mcc_notify.c -o /tmp/mcc_notify.elf
mcc /boot/mcc_notifypoll.c -o /tmp/mcc_notifypoll.elf
mcc /boot/mcc_notifywait.c -o /tmp/mcc_notifywait.elf
load /tmp/mcc_newfile.elf /tmp/mcc_file.txt
ls /tmp
load /tmp/mcc_del.elf /tmp/mcc_file.txt
load /tmp/mcc_save.elf /tmp/mcc_saved.txt hello world
load /tmp/mcc_show.elf /tmp/mcc_saved.txt
poweroff
EOF

mcopy -o -i build/boot.img "$tmp_dir/autorun.sh" ::/autorun.sh
mcopy -o -i build/boot.img "$tmp_dir/mcc_hello.c" ::/mcc_hello.c
mcopy -o -i build/boot.img "$tmp_dir/mcc_ptrlit.c" ::/mcc_ptrlit.c
mcopy -o -i build/boot.img "$tmp_dir/mcc_u64cmp.c" ::/mcc_u64cmp.c
mcopy -o -i build/boot.img "$tmp_dir/mcc_struct_array.c" ::/mcc_struct_array.c
mcopy -o -i build/boot.img programs/system/about.c ::/mcc_about.c
mcopy -o -i build/boot.img programs/system/ok.c ::/mcc_ok.c
mcopy -o -i build/boot.img programs/system/whoami.c ::/mcc_whoami.c
mcopy -o -i build/boot.img programs/system/login.c ::/mcc_login.c
mcopy -o -i build/boot.img programs/system/abi.c ::/mcc_abi.c
mcopy -o -i build/boot.img programs/debug/sched.c ::/mcc_sched.c
mcopy -o -i build/boot.img programs/system/kill.c ::/mcc_kill.c
mcopy -o -i build/boot.img programs/system/uname.c ::/mcc_uname.c
mcopy -o -i build/boot.img programs/system/cls.c ::/mcc_cls.c
mcopy -o -i build/boot.img programs/system/say.c ::/mcc_say.c
mcopy -o -i build/boot.img programs/system/pause.c ::/mcc_pause.c
mcopy -o -i build/boot.img programs/system/poweroff.c ::/mcc_poweroff.c
mcopy -o -i build/boot.img programs/system/restart.c ::/mcc_restart.c
mcopy -o -i build/boot.img programs/fs/mkfolder.c ::/mcc_mkfolder.c
mcopy -o -i build/boot.img programs/fs/whereami.c ::/mcc_whereami.c
mcopy -o -i build/boot.img programs/fs/newfile.c ::/mcc_newfile.c
mcopy -o -i build/boot.img programs/fs/del.c ::/mcc_del.c
mcopy -o -i build/boot.img programs/fs/save.c ::/mcc_save.c
mcopy -o -i build/boot.img programs/fs/show.c ::/mcc_show.c
mcopy -o -i build/boot.img programs/ipc/notify.c ::/mcc_notify.c
mcopy -o -i build/boot.img programs/ipc/notifypoll.c ::/mcc_notifypoll.c
mcopy -o -i build/boot.img programs/ipc/notifywait.c ::/mcc_notifywait.c

log_file="$tmp_dir/qemu-runtime.log"
qemu_rc=0
if timeout "$MYAOS_RUNTIME_TIMEOUT" qemu-system-x86_64 \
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

if [[ "$qemu_rc" -ne 0 && "$qemu_rc" -ne 124 ]]; then
  echo "qemu runtime failed with rc=$qemu_rc" >&2
  [[ -f "$log_file" ]] && tail -n 200 "$log_file" >&2
  exit 1
fi

if [[ ! -f "$log_file" ]]; then
  echo "runtime log was not produced" >&2
  exit 1
fi

required_cmds=(
  "debug bad && load /bin/fail.elf"
  "debug bad || load /bin/about.elf"
  "debug on || load /bin/fail.elf"
  "load /bin/ok.elf && load /bin/about.elf"
  "load /bin/less.elf /boot/autorun.sh --keys=jfkbGgq"
  "load /bin/about.elf where"
  "load /bin/about.elf debug"
  "load /bin/meminfo.elf"
  "load /bin/tasks.elf"
  "load /bin/p0check.elf"
  "load /bin/whoami.elf"
  "load /bin/abi.elf"
  "load /bin/seccheck.elf"
  "mcc /boot/mcc_sched.c -o /tmp/mcc_sched.elf"
  "load /tmp/mcc_sched.elf"
  "mcc /boot/mcc_hello.c -o /tmp/mcc_hello.elf"
  "load /tmp/mcc_hello.elf"
  "mcc /boot/mcc_ptrlit.c -o /tmp/mcc_ptrlit.elf"
  "load /tmp/mcc_ptrlit.elf"
  "mcc /boot/mcc_u64cmp.c -o /tmp/mcc_u64cmp.elf"
  "load /tmp/mcc_u64cmp.elf"
  "mcc /boot/mcc_struct_array.c -o /tmp/mcc_struct_array.elf"
  "load /tmp/mcc_struct_array.elf"
  "mcc /boot/mcc_about.c -o /tmp/mcc_about.elf"
  "load /tmp/mcc_about.elf where"
  "load /tmp/mcc_about.elf debug"
  "mcc /boot/mcc_ok.c -o /tmp/mcc_ok.elf"
  "load /tmp/mcc_ok.elf"
  "mcc /boot/mcc_whoami.c -o /tmp/mcc_whoami.elf"
  "load /tmp/mcc_whoami.elf"
  "mcc /boot/mcc_login.c -o /tmp/mcc_login.elf"
  "load /tmp/mcc_login.elf root"
  "mcc /boot/mcc_abi.c -o /tmp/mcc_abi.elf"
  "load /tmp/mcc_abi.elf"
  "mcc /boot/mcc_kill.c -o /tmp/mcc_kill.elf"
  "mcc /boot/mcc_uname.c -o /tmp/mcc_uname.elf"
  "load /tmp/mcc_uname.elf"
  "mcc /boot/mcc_cls.c -o /tmp/mcc_cls.elf"
  "load /tmp/mcc_cls.elf"
  "mcc /boot/mcc_say.c -o /tmp/mcc_say.elf"
  "load /tmp/mcc_say.elf alpha beta"
  "mcc /boot/mcc_pause.c -o /tmp/mcc_pause.elf"
  "load /tmp/mcc_pause.elf 2"
  "mcc /boot/mcc_poweroff.c -o /tmp/mcc_poweroff.elf"
  "mcc /boot/mcc_restart.c -o /tmp/mcc_restart.elf"
  "mcc /boot/mcc_mkfolder.c -o /tmp/mcc_mkfolder.elf"
  "mcc /boot/mcc_whereami.c -o /tmp/mcc_whereami.elf"
  "load /tmp/mcc_whereami.elf"
  "mcc /boot/mcc_newfile.c -o /tmp/mcc_newfile.elf"
  "mcc /boot/mcc_del.c -o /tmp/mcc_del.elf"
  "mcc /boot/mcc_save.c -o /tmp/mcc_save.elf"
  "mcc /boot/mcc_show.c -o /tmp/mcc_show.elf"
  "mcc /boot/mcc_notify.c -o /tmp/mcc_notify.elf"
  "mcc /boot/mcc_notifypoll.c -o /tmp/mcc_notifypoll.elf"
  "mcc /boot/mcc_notifywait.c -o /tmp/mcc_notifywait.elf"
  "load /tmp/mcc_newfile.elf /tmp/mcc_file.txt"
  "load /tmp/mcc_del.elf /tmp/mcc_file.txt"
  "load /tmp/mcc_save.elf /tmp/mcc_saved.txt hello world"
  "load /tmp/mcc_show.elf /tmp/mcc_saved.txt"
)

for cmd in "${required_cmds[@]}"; do
  if ! rg -q "\\[debug\\] script exec: ${cmd}" "$log_file"; then
    echo "runtime command was not executed: ${cmd}" >&2
    tail -n 200 "$log_file" >&2
    exit 1
  fi
done

if rg -q "failed to start program|unknown command|wait failed|elf load failed|file not found or read denied|execution error|spawn failed" "$log_file"; then
  echo "runtime command dispatch failed" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc runtime ok" "$log_file"; then
  echo "native mcc output was not observed" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_ptrlit\\.elf" "$log_file" ||
   ! rg -q "^Y*ptrlit=ptrlit-ok$" "$log_file"; then
  echo "native mcc did not compile and run pointer string literal regression" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_u64cmp\\.elf" "$log_file" ||
   ! rg -q "^Y*u64cmp-ok$" "$log_file"; then
  echo "native mcc did not compile and run 64-bit comparison regression" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_struct_array\\.elf" "$log_file" ||
   ! rg -q "^Y*struct-array-decay-ok$" "$log_file"; then
  echo "native mcc did not compile and run struct array decay regression" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

where_about_count="$(rg -c "where: programs in /bin" "$log_file" || echo 0)"
debug_about_count="$(rg -c "debug: use checks: seccheck, schedcheck, p0check" "$log_file" || echo 0)"
if ! rg -q "mcc: wrote /tmp/mcc_about\\.elf" "$log_file" ||
   [[ "$where_about_count" -lt 2 ]] ||
   [[ "$debug_about_count" -lt 2 ]]; then
  echo "native mcc did not compile and run programs/system/about.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_ok\\.elf" "$log_file"; then
  echo "native mcc did not compile programs/system/ok.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_whoami\\.elf" "$log_file"; then
  echo "native mcc did not compile programs/system/whoami.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

uid_line_count="$(rg -c "uid=0" "$log_file" || echo 0)"
if [[ "$uid_line_count" -lt 2 ]]; then
  echo "compiled whoami output was not observed" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_login\\.elf" "$log_file" || ! rg -q "login: uid=0" "$log_file"; then
  echo "native mcc did not compile and run programs/system/login.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_abi\\.elf" "$log_file" ||
   ! rg -q "abi_compile=11500" "$log_file" ||
   ! rg -q "abi_runtime=11500" "$log_file"; then
  echo "native mcc did not compile and run programs/system/abi.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_sched\\.elf" "$log_file" ||
   ! rg -q "timer_hz: " "$log_file" ||
   ! rg -q "timer_ticks: " "$log_file" ||
   ! rg -q "process_count: " "$log_file" ||
   ! rg -q "current_pid: " "$log_file"; then
  echo "native mcc did not compile and run programs/debug/sched.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_kill\\.elf" "$log_file"; then
  echo "native mcc did not compile programs/system/kill.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_uname\\.elf" "$log_file" || ! rg -q "MyaOS x86_64" "$log_file"; then
  echo "native mcc did not compile and run programs/system/uname.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_cls\\.elf" "$log_file"; then
  echo "native mcc did not compile programs/system/cls.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_say\\.elf" "$log_file" || ! rg -q "alpha beta" "$log_file"; then
  echo "native mcc did not compile and run programs/system/say.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_pause\\.elf" "$log_file"; then
  echo "native mcc did not compile programs/system/pause.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_poweroff\\.elf" "$log_file" ||
   ! rg -q "mcc: wrote /tmp/mcc_restart\\.elf" "$log_file"; then
  echo "native mcc did not compile programs/system/poweroff.c + restart.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_mkfolder\\.elf" "$log_file"; then
  echo "native mcc did not compile programs/fs/mkfolder.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_whereami\\.elf" "$log_file" ||
   ! rg -q "^Y*/$" "$log_file"; then
  echo "native mcc did not compile and run programs/fs/whereami.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_newfile\\.elf" "$log_file" ||
   ! rg -q "mcc: wrote /tmp/mcc_del\\.elf" "$log_file" ||
   ! rg -q "mcc_file\\.txt 0" "$log_file"; then
  echo "native mcc did not compile and run programs/fs/newfile.c + del.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_save\\.elf" "$log_file" ||
   ! rg -q "mcc: wrote /tmp/mcc_show\\.elf" "$log_file" ||
   ! rg -q "^Y*hello world$" "$log_file"; then
  echo "native mcc did not compile and run programs/fs/save.c + show.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if ! rg -q "mcc: wrote /tmp/mcc_notify\\.elf" "$log_file" ||
   ! rg -q "mcc: wrote /tmp/mcc_notifypoll\\.elf" "$log_file" ||
   ! rg -q "mcc: wrote /tmp/mcc_notifywait\\.elf" "$log_file"; then
  echo "native mcc did not compile programs/ipc/notify*.c" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if rg -q "\\[debug\\] pid [0-9]+ exit=-?[1-9][0-9]*" "$log_file"; then
  echo "runtime command exited with non-zero code" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

fail_spawn_count="$(rg -c "\\[debug\\] spawn /bin/fail\\.elf argc=" "$log_file" || echo 0)"
about_spawn_count="$(rg -c "\\[debug\\] spawn /bin/about\\.elf argc=" "$log_file" || echo 0)"
ok_spawn_count="$(rg -c "\\[debug\\] spawn /bin/ok\\.elf argc=" "$log_file" || echo 0)"

if [[ "$fail_spawn_count" != "0" ]]; then
  echo "runtime shell exit-code control failed: fail.elf should have been skipped" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ "$about_spawn_count" != "4" ]]; then
  echo "runtime shell exit-code control failed: about.elf spawn count is $about_spawn_count, expected 4" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi
if [[ "$ok_spawn_count" != "1" ]]; then
  echo "runtime shell exit-code control failed: ok.elf spawn count is $ok_spawn_count, expected 1" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

if rg -q "PANIC|vector=" "$log_file"; then
  echo "panic markers found in runtime log" >&2
  tail -n 200 "$log_file" >&2
  exit 1
fi

echo "runtime tests passed"
