#!/usr/bin/env bash
set -euo pipefail

out="${1:-build/selfhost/Makefile}"
mkdir -p "$(dirname "$out")"
cc_cmd="${MYAOS_SELFHOST_CC:-mcc}"

tmp_sources="$(mktemp)"
tmp_kernel_c="$(mktemp)"
tmp_kernel_portable_c="$(mktemp)"
tmp_kernel_asm="$(mktemp)"
trap 'rm -f "$tmp_sources" "$tmp_kernel_c" "$tmp_kernel_portable_c" "$tmp_kernel_asm"' EXIT

source_var="SELFHOST_SOURCES"
if awk '/^SELFHOST_SOURCES :=/ && /PROGRAM_SOURCES/ { found = 1 } END { exit found ? 0 : 1 }' Makefile; then
  source_var="PROGRAM_SOURCES"
fi

awk -v source_var="$source_var" '
  $0 ~ "^" source_var " :=" { in_programs = 1; next }
  in_programs && NF == 0 { exit }
  in_programs {
    for (i = 1; i <= NF; i++) {
      if ($i ~ /^programs\/.*\.c$/) {
        print $i
      }
    }
  }
' Makefile > "$tmp_sources"

find kernel -type f -name '*.c' ! -path 'kernel/arch/portable/*' | sort > "$tmp_kernel_c"
find kernel/arch/portable -type f -name '*.c' | sort > "$tmp_kernel_portable_c"
find kernel/arch/x86_64 -maxdepth 1 -type f -name '*.asm' | sort > "$tmp_kernel_asm"

awk -v cc_cmd="$cc_cmd" '
BEGIN {
  print "# MyaOS native userspace build file for /bin/myamake.elf";
  print "# Bootstrap Makefile subset: variables, explicit targets, deps, commands.";
  print "# Only /tmp/mcc.elf may bootstrap from the image compiler.";
  print "BOOTSTRAP_CC = " cc_cmd;
  print "CC = /tmp/mcc.elf";
  print "LD = myald";
	  print "AS = myas";
  print "MAKE = myamake";
	  print "RM = del";
	  print "KCFLAGS = -DMYAOS_DEBUG=1";
	  print "OBJ = /tmp/myamake_obj.o";
	  print "ISO_DISK ?= auto";
	  print "ISO_OUT ?= /home/myaos.iso";
	  print "CD_ISO_OUT ?= /tmp/myaos-cd.iso";
	  print "NATIVE_ARTIFACT_DIR ?= /out";
	  print "NATIVE_BOOTX64 ?= /boot/EFI/BOOT/BOOTX64.EFI";
	  print "NATIVE_KERNEL ?= /tmp/kernel.elf";
	  print "NATIVE_ROOT_SOURCE ?= /";
	  print "NATIVE_STAGE_BIN ?= /tmp";
	  print "NATIVE_ROOT_PAYLOAD ?= /tmp/myaos-root.img";
	  print "NATIVE_ESP_BOOTSTRAP ?= /tmp/myaos-esp-root.img";
	  print "NATIVE_IMAGE_MIB ?= 128";
	  print "NATIVE_IMAGE_BYTES ?= 134217728";
	  print "NATIVE_EFI_START ?= 2048";
	  print "NATIVE_EFI_SECTORS ?= 131072";
	  print "NATIVE_ROOT_START ?= 133120";
	  print "NATIVE_ROOT_SECTORS ?= 128991";
	  print "NATIVE_ROOT_OFFSET ?= 68157440";
	  print "NATIVE_ROOT_LIMIT ?= 66043392";
	  print "NATIVE_RELEASE_IMAGE_BYTES ?= 1342177280";
	  print "NATIVE_RELEASE_EFI_START ?= 2048";
	  print "NATIVE_RELEASE_EFI_SECTORS ?= 1310720";
	  print "NATIVE_RELEASE_ROOT_START ?= 1314816";
	  print "NATIVE_RELEASE_ROOT_SECTORS ?= 1048576";
	  print "NATIVE_RELEASE_ROOT_OFFSET ?= 673185792";
	  print "NATIVE_RELEASE_ROOT_LIMIT ?= 536870912";
	  chunk_size = 8;
  print "";
}
{
  src = $0;
  base = src;
  sub(/^.*\//, "", base);
  sub(/\.c$/, "", base);
  dir = src;
  sub(/^programs\//, "", dir);
  sub(/\/[^\/]+$/, "", dir);
  target = "/tmp/" base ".elf";
  obj = "/tmp/" base ".o";
  if (base == "myamkfs") {
    special_myamkfs = 1;
    groups[dir] = groups[dir] " " target;
    native_stage = native_stage " " target;
    next;
  }
  if (base != "mcc") {
    groups[dir] = groups[dir] " " target;
    native_stage = native_stage " " target;
  } else {
    compiler = target;
  }
  entry_count++;
  targets[entry_count] = target;
  objs[entry_count] = obj;
  srcs[entry_count] = "/src/" src;
  n = entry_count;
}
END {
  print "all: selfhost";
  print "";
  print "selfhost: userspace compiler kernel-portable-c kernel";
  print "";
  print "smoke: /tmp/about.elf /tmp/say.elf /tmp/myald.elf /tmp/myamake.elf";
  print "";
  print "mcc: compiler";
  print "";
  print "mcc-hello: compiler /tmp/hello_stdio.elf";
  print "";
  print "/tmp/hello_stdio.elf: /src/programs/samples/hello_stdio.c";
  print "\t$(CC) $< -o $@";
  print "";
	  print "iso: hdd-iso";
	  print "";
	  print "hdd-iso: kernel native-stage";
	  print "\thotplug $(NATIVE_IMAGE_MIB) 512";
	  print "\tmyagpt init $(ISO_DISK) $(NATIVE_EFI_START) $(NATIVE_EFI_SECTORS) $(NATIVE_ROOT_START) $(NATIVE_ROOT_SECTORS) --force";
	  print "\tmyamkfs myafs populate-v2.1 $(NATIVE_ROOT_SOURCE) $(NATIVE_ROOT_PAYLOAD) $(NATIVE_ROOT_LIMIT) MyaRoot $(NATIVE_STAGE_BIN) --force";
	  print "\tmydiput disk $(ISO_DISK) $(NATIVE_ROOT_OFFSET) $(NATIVE_ROOT_PAYLOAD) --force";
	  print "\tmyamkfs bootfs build $(NATIVE_ESP_BOOTSTRAP) --force";
	  print "\tmyamkfs fat32 esp $(ISO_DISK) $(NATIVE_EFI_START) $(NATIVE_EFI_SECTORS) $(NATIVE_BOOTX64) $(NATIVE_KERNEL) $(NATIVE_ESP_BOOTSTRAP) --force";
	  print "\tmydicp verify $(ISO_DISK) $(NATIVE_IMAGE_BYTES) $(NATIVE_ROOT_OFFSET) --force";
	  print "";
	  print "iso-export: hdd-iso";
	  print "\tmydicp export $(ISO_DISK) $(NATIVE_IMAGE_BYTES) $(NATIVE_ROOT_OFFSET) $(ISO_OUT) --force";
	  print "";
	  print "cd-iso: native-stage";
	  print "\tmyamkfs iso9660 cd $(CD_ISO_OUT) $(NATIVE_ROOT_SOURCE) $(NATIVE_STAGE_BIN) $(NATIVE_BOOTX64) $(NATIVE_KERNEL) --force";
	  print "";
	  print "hdd-iso-native: kernel native-stage-compact";
	  print "\thotplug $(NATIVE_IMAGE_MIB) 512";
	  print "\tmyagpt init $(ISO_DISK) $(NATIVE_EFI_START) $(NATIVE_EFI_SECTORS) $(NATIVE_ROOT_START) $(NATIVE_ROOT_SECTORS) --force";
	  print "\tmyamkfs myafs populate-v2.1 $(NATIVE_ROOT_SOURCE) $(NATIVE_ROOT_PAYLOAD) $(NATIVE_ROOT_LIMIT) MyaRoot $(NATIVE_STAGE_BIN) --force";
	  print "\tmydiput disk $(ISO_DISK) $(NATIVE_ROOT_OFFSET) $(NATIVE_ROOT_PAYLOAD) --force";
	  print "\tmyamkfs bootfs build $(NATIVE_ESP_BOOTSTRAP) --force";
	  print "\tmyamkfs fat32 esp $(ISO_DISK) $(NATIVE_EFI_START) $(NATIVE_EFI_SECTORS) $(NATIVE_BOOTX64) $(NATIVE_KERNEL) $(NATIVE_ESP_BOOTSTRAP) --force";
	  print "\tmydicp verify $(ISO_DISK) $(NATIVE_IMAGE_BYTES) $(NATIVE_ROOT_OFFSET) --force";
	  print "";
	  print "cd-iso-native: kernel native-stage-compact";
	  print "\tmyamkfs iso9660 cd $(NATIVE_ARTIFACT_DIR)/myaos-native-cd.iso $(NATIVE_ROOT_SOURCE) $(NATIVE_STAGE_BIN) $(NATIVE_BOOTX64) $(NATIVE_KERNEL) --force";
	  print "";
	  print "native-artifacts-compact: hdd-iso-native cd-iso-native";
	  print "\tmkdir -p $(NATIVE_ARTIFACT_DIR)";
	  print "\tattached";
	  print "\tmydicp export $(ISO_DISK) $(NATIVE_IMAGE_BYTES) $(NATIVE_ROOT_OFFSET) $(NATIVE_ARTIFACT_DIR)/myaos-native.img --force";
	  print "";
	  print "native-artifacts-release: native-artifacts-compact";
	  print "\tmyagpt file $(NATIVE_ARTIFACT_DIR)/myaos-native-release.img $(NATIVE_RELEASE_IMAGE_BYTES) $(NATIVE_RELEASE_EFI_START) $(NATIVE_RELEASE_EFI_SECTORS) $(NATIVE_RELEASE_ROOT_START) $(NATIVE_RELEASE_ROOT_SECTORS) --force";
	  print "\tmydiput file $(NATIVE_ARTIFACT_DIR)/myaos-native-release.img $(NATIVE_RELEASE_ROOT_OFFSET) $(NATIVE_ROOT_PAYLOAD) --force";
	  print "\tmyamkfs bootfs build $(NATIVE_ESP_BOOTSTRAP) --force";
	  print "\tmyamkfs fat32 esp-file $(NATIVE_ARTIFACT_DIR)/myaos-native-release.img $(NATIVE_RELEASE_IMAGE_BYTES) $(NATIVE_RELEASE_EFI_START) $(NATIVE_RELEASE_EFI_SECTORS) $(NATIVE_BOOTX64) $(NATIVE_KERNEL) $(NATIVE_ESP_BOOTSTRAP) --force";
	  print "";
	  print "disk-diagnostics:";
	  print "\tdisks";
	  print "\tattached";
	  print "";
  order[1] = "system";
  order[2] = "fs";
  order[3] = "debug";
  order[4] = "text";
  order[5] = "ipc";
  order[6] = "net";
  userspace = "";
  for (oi = 1; oi <= 6; oi++) {
    d = order[oi];
    if (groups[d] != "") {
      userspace = userspace " userspace-" d;
    }
  }
  if (userspace != "") {
    print "userspace:" userspace;
    print "";
  }
  for (oi = 1; oi <= 6; oi++) {
    d = order[oi];
    if (groups[d] != "") {
      ndeps = split(groups[d], deps, /[ \t]+/);
      dep_count = 0;
      for (di = 1; di <= ndeps; di++) {
        if (deps[di] != "") {
          dep_count++;
          group_dep[dep_count] = deps[di];
        }
      }
      if (dep_count > chunk_size) {
        print "userspace-" d ":";
        chunk_count = 0;
        for (di = 1; di <= dep_count; di += chunk_size) {
          chunk = "userspace-" d "-" sprintf("%02u", chunk_count);
          print "\t$(MAKE) -f /src/Makefile " chunk;
          chunk_count++;
        }
        print "";
        chunk_count = 0;
        for (di = 1; di <= dep_count; di += chunk_size) {
          chunk = "userspace-" d "-" sprintf("%02u", chunk_count);
          printf "%s:", chunk;
          for (ci = 0; ci < chunk_size && di + ci <= dep_count; ci++) {
            printf " %s", group_dep[di + ci];
          }
          printf "\n\t@$(RM)";
          for (ci = 0; ci < chunk_size && di + ci <= dep_count; ci++) {
            printf " %s", group_dep[di + ci];
          }
          printf "\n\n";
          chunk_count++;
        }
      } else {
        print "userspace-" d ":" groups[d];
        printf "\t@$(RM)";
        for (di = 1; di <= dep_count; di++) {
          printf " %s", group_dep[di];
        }
        printf "\n\n";
      }
    }
  }
  if (compiler != "") {
    print "compiler: " compiler;
    print "";
  }
  if (special_myamkfs) {
    print "/tmp/myamkfs-main.o: /src/programs/system/myamkfs.c compiler";
    print "\t$(CC) -c $< -o $@";
    print "";
    print "/tmp/myamkfs-fat32.o: /src/programs/system/myamkfs/myafat.c compiler";
    print "\t$(CC) -c $< -o $@";
    print "";
    print "/tmp/myamkfs-rootfs.o: /src/programs/system/myamkfs/myarootfs.c compiler";
    print "\t$(CC) -c $< -o $@";
    print "";
    print "/tmp/myamkfs-bootfs.o: /src/programs/system/myamkfs/myabootfs.c compiler";
    print "\t$(CC) -c $< -o $@";
    print "";
    print "/tmp/myamkfs-iso9660.o: /src/programs/system/myamkfs/myaiso.c compiler";
    print "\t$(CC) -c $< -o $@";
    print "";
    print "/tmp/myamkfs.elf: /tmp/myamkfs-main.o /tmp/myamkfs-fat32.o /tmp/myamkfs-rootfs.o /tmp/myamkfs-bootfs.o /tmp/myamkfs-iso9660.o";
    print "\t$(LD) $^ -o $@";
    print "";
  }
  if (native_stage != "") {
    print "native-stage: compiler" native_stage;
    print "";
    print "native-stage-compact: compiler /tmp/myamkfs.elf /tmp/myagpt.elf /tmp/mydiput.elf /tmp/mydicp.elf";
    print "";
  }
  for (i = 1; i <= n; i++) {
    if (targets[i] == compiler) {
      print targets[i] ": " srcs[i];
      print "\t$(BOOTSTRAP_CC) -c $< -o $(OBJ)";
    } else {
      print targets[i] ": " srcs[i] " compiler";
      print "\t$(CC) -c $< -o $(OBJ)";
    }
    print "\t$(LD) $(OBJ) -o $@";
    print "";
  }
}
' "$tmp_sources" > "$out"

{
  kernel_c_objs=""
  kernel_c_groups=""
  kernel_c_group_objs=""
  kernel_c_index=0
  kernel_c_group_index=0
  kernel_c_chunk_size=8
  while IFS= read -r src; do
    obj="/home/kc$(printf '%03u' "$kernel_c_index").o"
    kernel_c_objs="${kernel_c_objs} ${obj}"
    kernel_c_group_objs="${kernel_c_group_objs} ${obj}"
    printf '%s: /src/%s\n' "$obj" "$src"
    printf '\t$(CC) $(KCFLAGS) -c $< -o $@\n'
    printf '\n'
    kernel_c_index=$((kernel_c_index + 1))
    if (( kernel_c_index % kernel_c_chunk_size == 0 )); then
      group="kernel-c-$(printf '%02u' "$kernel_c_group_index")"
      kernel_c_groups="${kernel_c_groups} ${group}"
      printf '%s:%s\n\n' "$group" "$kernel_c_group_objs"
      kernel_c_group_objs=""
      kernel_c_group_index=$((kernel_c_group_index + 1))
    fi
  done < "$tmp_kernel_c"
  if [[ -n "$kernel_c_group_objs" ]]; then
    group="kernel-c-$(printf '%02u' "$kernel_c_group_index")"
    kernel_c_groups="${kernel_c_groups} ${group}"
    printf '%s:%s\n\n' "$group" "$kernel_c_group_objs"
  fi

  portable_objs=""
  portable_index=0
  while IFS= read -r src; do
    obj="/home/kp$(printf '%03u' "$portable_index").o"
    portable_objs="${portable_objs} ${obj}"
    printf '%s: /src/%s\n' "$obj" "$src"
    printf '\t$(CC) -c $< -o $@\n'
    printf '\n'
    portable_index=$((portable_index + 1))
  done < "$tmp_kernel_portable_c"
  if [[ -n "$portable_objs" ]]; then
    printf 'kernel-portable-c: compiler%s\n\n' "$portable_objs"
  fi

  kernel_objs=""
  while IFS= read -r src; do
    base="${src##*/}"
    case "$base" in
      entry.asm) obj="/home/kentry.o" ;;
      interrupts.asm) obj="/home/kints.o" ;;
      apic_smp_trampoline.asm) obj="/home/kaptramp.o" ;;
      *) obj="/home/k${base%.asm}.o" ;;
    esac
    kernel_objs="${kernel_objs} ${obj}"
    printf '%s: /src/%s\n' "$obj" "$src"
    printf '\t$(AS) $< -o $@\n'
    printf '\n'
  done < "$tmp_kernel_asm"
  if [[ -n "$kernel_c_objs" ]]; then
    printf 'kernel-c: compiler%s\n\n' "$kernel_c_objs"
  fi
  if [[ -n "$kernel_objs" ]]; then
    printf 'kernel-asm:%s\n\n' "$kernel_objs"
  fi
  if [[ -n "$kernel_c_objs" || -n "$kernel_objs" ]]; then
    printf 'kernel-objects:'
    if [[ -n "$kernel_c_objs" ]]; then
      printf ' kernel-c'
    fi
    if [[ -n "$kernel_objs" ]]; then
      printf ' kernel-asm'
    fi
    printf '\n\n'
    printf 'kernel: /tmp/kernel.elf\n\n'
    printf '/tmp/kernel.elf: kernel-objects\n'
    printf '\t$(LD) --kernel -T /src/linker.ld%s%s -o $@\n\n' "$kernel_objs" "$kernel_c_objs"
    printf 'kernel-link-only:\n'
    printf '\t$(LD) --kernel -T /src/linker.ld%s%s -o /tmp/kernel.elf\n\n' "$kernel_objs" "$kernel_c_objs"
  fi
} >> "$out"
