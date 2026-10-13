#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root_dir"

ovmf_code="${OVMF_CODE:-/usr/share/edk2/x64/OVMF_CODE.4m.fd}"
ovmf_vars="${OVMF_VARS:-.ovmf/OVMF_VARS.4m.fd}"
ovmf_vars_template="${OVMF_VARS_TEMPLATE:-/usr/share/edk2/x64/OVMF_VARS.4m.fd}"
timeout_value="${MYAOS_WINRUN_TIMEOUT:-120s}"
cc="${MINGW64_CC:-x86_64-w64-mingw32-gcc}"

for tool in "$cc" qemu-system-x86_64 mcopy timeout; do
    command -v "$tool" >/dev/null || { echo "test-winrun: missing tool: $tool" >&2; exit 1; }
done
[[ -f "$ovmf_code" ]] || { echo "test-winrun: missing OVMF code: $ovmf_code" >&2; exit 1; }
[[ -f "$ovmf_vars_template" ]] || { echo "test-winrun: missing OVMF vars: $ovmf_vars_template" >&2; exit 1; }

tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT

"$cc" -Os -shared -nostdlib tests/windows/winrun_helper.c tests/windows/winrun_helper.def \
    -Wl,--entry,DllMain -Wl,--out-implib,"$tmp_dir/libhelper.a" -o "$tmp_dir/helper.dll"
"$cc" -shared -nostdlib tests/windows/winrun_forward.c tests/windows/winrun_forward.def \
    -Wl,--entry,DllMain -o "$tmp_dir/forward.dll"
"$cc" -Os -s tests/windows/winrun_child.c -o "$tmp_dir/winrun_child.exe"
"$cc" -Os -s tests/windows/winrun_gate.c "$tmp_dir/libhelper.a" -lbcrypt -lsynchronization -o "$tmp_dir/winrun_gate.exe"
make clean >/dev/null
make -j4 build/esp.img >/dev/null
make -j4 -B MYAOS_DEBUG=1 build/boot.img >/dev/null
if [[ -f "$ovmf_vars" ]]; then
    cp "$ovmf_vars" "$tmp_dir/OVMF_VARS.fd"
else
    cp "$ovmf_vars_template" "$tmp_dir/OVMF_VARS.fd"
fi

printf '%s\n' \
    'winrun --winver=7-sp1 --dll-override=helper.dll=/boot/helper.dll --trace=loader /boot/winrun_gate.exe' \
    'poweroff' > "$tmp_dir/autorun.sh"

mcopy -o -i build/boot.img "$tmp_dir/winrun_gate.exe" ::/winrun_gate.exe
mcopy -o -i build/boot.img "$tmp_dir/helper.dll" ::/helper.dll
mcopy -o -i build/boot.img "$tmp_dir/forward.dll" ::/forward.dll
mcopy -o -i build/boot.img "$tmp_dir/winrun_child.exe" ::/winrun_child.exe
mcopy -o -i build/boot.img "$tmp_dir/autorun.sh" ::/autorun.sh

log_file="$tmp_dir/qemu.log"
qemu_rc=0
if timeout "$timeout_value" qemu-system-x86_64 \
    -machine q35 \
    -cpu max \
    -m 1G \
    -display none \
    -serial none \
    -debugcon "file:$log_file" \
    -global isa-debugcon.iobase=0xe9 \
    -drive if=pflash,format=raw,readonly=on,file="$ovmf_code" \
    -drive if=pflash,format=raw,file="$tmp_dir/OVMF_VARS.fd" \
    -drive file=build/boot.img,format=raw \
    -drive file=build/esp.img,format=raw; then
    qemu_rc=0
else
    qemu_rc=$?
fi

if [[ "$qemu_rc" -ne 0 && "$qemu_rc" -ne 124 ]]; then
    echo "test-winrun: QEMU failed with rc=$qemu_rc" >&2
    tail -n 160 "$log_file" >&2 || true
    exit 1
fi

grep -Fq 'winrun: profile=7-sp1 arch=x64' "$log_file" || {
    echo "test-winrun: selected profile was not reported" >&2
    tail -n 160 "$log_file" >&2
    exit 1
}
grep -Fq 'winrun: loaded helper.dll from /boot/helper.dll' "$log_file" || {
    echo "test-winrun: private DLL override was not loaded" >&2
    tail -n 160 "$log_file" >&2
    exit 1
}
grep -Fq 'winrun: loaded forward.dll from /boot/forward.dll' "$log_file" || {
    echo "test-winrun: forwarding DLL was not loaded" >&2
    tail -n 160 "$log_file" >&2
    exit 1
}
grep -Fq 'WINRUN_CHILD_OK' "$log_file" || {
    echo "test-winrun: child Windows process failed" >&2
    tail -n 160 "$log_file" >&2
    exit 1
}
grep -Fq 'WINRUN_GATE_OK' "$log_file" || {
    echo "test-winrun: Windows fixture failed" >&2
    tail -n 160 "$log_file" >&2
    exit 1
}

echo "test-winrun: passed"
