#!/usr/bin/env bash
set -euo pipefail

root_dir="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$root_dir"

tmp_dir="$(mktemp -d)"
trap 'rm -rf "$tmp_dir"' EXIT

awk '
    match($0, /^[[:space:]]*(MYAOS_SYS_[A-Z0-9_]+)[[:space:]]*=[[:space:]]*([0-9]+),/, field) {
        if ((field[2] + 0) <= 124) print field[2], field[1]
    }
' include/myaos/syscall.h > "$tmp_dir/syscalls.lock"

diff -u tests/abi/syscalls-v1.17.lock "$tmp_dir/syscalls.lock"
${CC:-cc} -std=c11 -Wall -Wextra -Werror -Iinclude -fsyntax-only tests/abi/windows_abi_layout.c

echo "test-abi-freeze: passed"
