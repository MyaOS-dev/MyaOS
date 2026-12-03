MYAOS_NATIVE ?= 0
ifeq ($(MYAOS_NATIVE),1)
BUILD := /tmp/build
else
BUILD := build
endif
EFI_BOOT := BOOTX64.EFI
KERNEL := kernel.elf
BOOT_IMAGE := boot.img
ESP_IMAGE := esp.img
ISO_IMAGE := myaos.iso
CD_ISO_IMAGE := myaos-cd.iso
ISO_BOOT_IMAGE := iso-hdd.img
ISO_EFI_IMAGE := iso-efi.img
ISO_BOOT_IMAGE_SIZE_MB ?= 1280
ISO_EFI_IMAGE_SIZE_MB ?= 640
ESP_IMAGE_SIZE_MB ?= 512
ISO_HDD_EFI_START_SECTOR := 2048
ISO_HDD_ROOT_START_SECTOR := 1314816
ISO_LABEL ?= MYAOS
ISO_ROOT := $(BUILD)/iso-root
DEBUG_LOG_DIR := docs/logs
QEMU_LOG := $(DEBUG_LOG_DIR)/qemu.log
OVMF_CODE := /usr/share/edk2/x64/OVMF_CODE.4m.fd
OVMF_VARS_TEMPLATE := /usr/share/edk2/x64/OVMF_VARS.4m.fd
OVMF_STATE_DIR := .ovmf
OVMF_VARS := $(OVMF_STATE_DIR)/OVMF_VARS.4m.fd
MYAOS_DEBUG ?= 0
ARCH ?= x86_64
MYAOS_DEMOS ?= 0

CC := clang
LD_KERNEL := ld.lld
LD_EFI := ld.bfd
NASM := nasm
OBJCOPY := objcopy
GDB := gdb
MCC_HOST ?= mcc
AR ?= ar
MKISOFS ?= mkisofs
SGDISK ?= sgdisk

KERNEL_INCLUDES := -Iinclude -Ikernel/core -Ikernel/dev -Ikernel/fs -Ikernel/gfx -Ikernel/mm -Ikernel/proc -Ikernel/net -Ikernel/arch/$(ARCH)
ifeq ($(MYAOS_DEBUG),1)
DEBUG_CFLAGS := -g3 -O0 -fno-omit-frame-pointer
else
DEBUG_CFLAGS := -O2
endif
CFLAGS_KERNEL := -target x86_64-elf -ffreestanding -fno-stack-protector -fpie -mno-red-zone -mcmodel=small -mstackrealign -Wall -Wextra $(DEBUG_CFLAGS) -DMYAOS_DEBUG=$(MYAOS_DEBUG) $(KERNEL_INCLUDES)
LDFLAGS_KERNEL := -nostdlib -z max-page-size=0x1000 -T linker.ld -pie

CFLAGS_EFI := -I/usr/include/efi -I/usr/include/efi/x86_64 -ffreestanding -fpic -fshort-wchar -fno-stack-protector -mno-red-zone -Wall -Wextra -DMYAOS_BOOT_DEBUG=$(MYAOS_DEBUG)
LDFLAGS_EFI := -nostdlib -shared -Bsymbolic -znocombreloc -m elf_x86_64 \
	-T /usr/lib/elf_x86_64_efi.lds \
	/usr/lib/crt0-efi-x86_64.o

CFLAGS_PROGRAM := -target x86_64-elf -ffreestanding -fpie -fno-stack-protector -mno-red-zone -mcmodel=small -Wall -Wextra $(DEBUG_CFLAGS) -DMYAOS_DEBUG=$(MYAOS_DEBUG) -Iinclude -Iprograms/lib
LDFLAGS_PROGRAM := -nostdlib -Wl,-T,programs/program.ld -Wl,-e,program_main -Wl,-pie
CFLAGS_SHARED := -target x86_64-elf -ffreestanding -fpic -fno-stack-protector -mno-red-zone -mcmodel=small -Wall -Wextra $(DEBUG_CFLAGS) -Iinclude
LDFLAGS_SHARED := -nostdlib -Wl,-shared -Wl,-e,0
CFLAGS_LIBC_SHARED := -target x86_64-elf -ffreestanding -fpic -fno-stack-protector -mno-red-zone -mcmodel=small -Wall -Wextra $(DEBUG_CFLAGS) -Iinclude -Iprograms/lib -Iprograms/libc/include
LDFLAGS_LIBC_SHARED := -nostdlib -Wl,-shared -Wl,-e,0 -Wl,-soname,libc.so

KERNEL_C_SOURCES := $(sort \
	$(wildcard kernel/core/*.c) \
	$(wildcard kernel/dev/*.c) \
	$(wildcard kernel/fs/*.c) \
	$(wildcard kernel/gfx/*.c) \
	$(wildcard kernel/mm/*.c) \
	$(wildcard kernel/net/*.c) \
	$(wildcard kernel/modules/*.c) \
	$(wildcard kernel/proc/*.c) \
	$(wildcard kernel/arch/$(ARCH)/*.c))

ifeq ($(ARCH),x86_64)
KERNEL_ASM_SOURCES := kernel/arch/x86_64/entry.asm kernel/arch/x86_64/interrupts.asm kernel/arch/x86_64/apic_smp_trampoline.asm kernel/arch/x86_64/atomic.asm
KERNEL_ASM_OBJECTS := $(BUILD)/kernel/arch/x86_64/entry_asm.o $(BUILD)/kernel/arch/x86_64/interrupts_asm.o $(BUILD)/kernel/arch/x86_64/apic_smp_trampoline_asm.o $(BUILD)/kernel/arch/x86_64/atomic_asm.o
else
KERNEL_ASM_SOURCES := kernel/arch/x86_64/entry.asm
KERNEL_ASM_OBJECTS := $(BUILD)/kernel/arch/x86_64/entry_asm.o
endif
KERNEL_C_OBJECTS := $(patsubst %.c,$(BUILD)/%.o,$(KERNEL_C_SOURCES))
KERNEL_OBJECTS := $(KERNEL_C_OBJECTS) $(KERNEL_ASM_OBJECTS)

PROGRAM_SOURCES := \
	programs/system/about.c \
	programs/system/add.c \
	programs/system/sh.c \
	programs/system/mcc.c \
	programs/system/myald.c \
	programs/system/myamake.c \
	programs/system/myas.c \
	programs/system/myagpt.c \
	programs/system/myamkfs.c \
	programs/system/mydiput.c \
	programs/system/mydicp.c \
	programs/system/dbg.c \
	programs/system/cls.c \
	programs/system/color.c \
	programs/system/say.c \
	programs/system/start.c \
	programs/system/enable.c \
	programs/system/disable.c \
	programs/system/svcboot.c \
	programs/system/pathinfo.c \
	programs/system/chooseres.c \
	programs/system/which.c \
	programs/system/status.c \
	programs/system/stop.c \
	programs/system/restart.c \
	programs/system/poweroff.c \
	programs/system/pause.c \
	programs/system/ok.c \
	programs/system/fail.c \
	programs/system/log.c \
	programs/system/edit.c \
	programs/system/nano.c \
	programs/system/backup.c \
	programs/system/restore.c \
	programs/system/syscfg.c \
	programs/system/whoami.c \
	programs/system/login.c \
	programs/system/abi.c \
	programs/system/pkg.c \
	programs/system/man.c \
	programs/system/modctl.c \
	programs/system/hotplug.c \
	programs/system/winrun.c \
	programs/system/uname.c \
	programs/system/uptime.c \
	programs/system/chmod.c \
	programs/system/chown.c \
	programs/system/kill.c \
	programs/system/sudo.c \
	programs/system/fsck.c \
	programs/fs/list.c \
	programs/fs/show.c \
	programs/fs/dumphex.c \
	programs/fs/del.c \
	programs/fs/mkfolder.c \
	programs/fs/attach.c \
	programs/fs/newfile.c \
	programs/fs/save.c \
	programs/fs/whereami.c \
	programs/fs/attached.c \
	programs/fs/find.c \
	programs/fs/df.c \
	programs/fs/du.c \
	programs/debug/disks.c \
	programs/debug/diskrw.c \
	programs/debug/cpuburn.c \
	programs/debug/limitcheck.c \
	programs/debug/meminfo.c \
	programs/debug/notifycheck.c \
	programs/debug/sched.c \
	programs/debug/schedcheck.c \
	programs/debug/seccheck.c \
	programs/debug/tasks.c \
	programs/debug/proctree.c \
	programs/debug/devls.c \
	programs/debug/fbinfo.c \
	programs/debug/bmpview.c \
	programs/debug/gfxdemo.c \
	programs/debug/netstat.c \
	programs/debug/swapstat.c \
	programs/debug/swapcheck.c \
	programs/debug/posixcheck.c \
	programs/debug/dlcheck.c \
	programs/debug/p0check.c \
	programs/debug/clonecheck.c \
	programs/debug/rescpu.c \
	programs/text/count.c \
	programs/text/less.c \
	programs/text/findtext.c \
	programs/text/firstlines.c \
	programs/ipc/notify.c \
	programs/ipc/notifypoll.c \
	programs/ipc/notifywait.c \
	programs/ipc/msgsend.c \
	programs/ipc/msgrecv.c \
	programs/ipc/pipecheck.c \
	programs/ipc/shmcheck.c \
	programs/ipc/sockcheck.c \
	programs/ipc/tcpchk.c \
	programs/ipc/threadcheck.c \
	programs/net/netsend.c \
	programs/net/netrecv.c \
	programs/net/tcpsend.c \
	programs/net/tcprecv.c \
	programs/net/udp4send.c \
	programs/net/ping.c \
	programs/net/nslookup.c \
	programs/net/curl.c \
	programs/net/ssh.c \
	programs/net/ip.c \
	programs/net/route.c \
	programs/net/wifi.c

DEMO_PROGRAM_SOURCES := \
	programs/cate.c

ifeq ($(MYAOS_DEMOS),1)
PROGRAM_SOURCES += $(DEMO_PROGRAM_SOURCES)
endif

PROGRAM_BINS := $(patsubst programs/%.c,$(BUILD)/programs/%.elf,$(PROGRAM_SOURCES))
MYAMKFS_MODULE_SOURCES := \
	programs/system/myamkfs/myafat.c \
	programs/system/myamkfs/myarootfs.c \
	programs/system/myamkfs/myabootfs.c \
	programs/system/myamkfs/myaiso.c
MYAMKFS_OBJECTS := $(patsubst programs/%.c,$(BUILD)/programs/%.o,programs/system/myamkfs.c $(MYAMKFS_MODULE_SOURCES))
LIB_SHARED_SOURCES := $(sort $(wildcard programs/shared/*.c))
LIB_SHARED_BINS := $(patsubst programs/shared/%.c,$(BUILD)/lib/%.so,$(LIB_SHARED_SOURCES))
LIBC_SOURCES := $(sort $(wildcard programs/libc/src/*.c))
LIBC_RUNTIME_SOURCES := $(filter-out programs/libc/src/crt1.c programs/libc/src/libc_import.c,$(LIBC_SOURCES))
LIBC_OBJECTS := $(patsubst programs/libc/src/%.c,$(BUILD)/programs/libc/src/%.o,$(LIBC_RUNTIME_SOURCES))
LIBC_SO := $(BUILD)/lib/libc.so
LIB_BINS := $(LIB_SHARED_BINS) $(LIBC_SO)
PROGRAM_MANIFESTS := $(sort $(wildcard programs/cmd/*.cmd))
PROGRAM_ASSETS := $(sort $(filter-out programs/assets/runtime-lib programs/assets/runtime-glibc,$(wildcard programs/assets/*)))
PROGRAM_RUNTIME_LIBS := $(sort $(wildcard programs/assets/runtime-lib/*))
PROGRAM_RUNTIME_GLIBC_LD := $(sort $(wildcard programs/assets/runtime-glibc/lib64/*))
PROGRAM_RUNTIME_GLIBC_LIBS := $(sort $(wildcard programs/assets/runtime-glibc/usr/lib/*))
AUTORUN_SCRIPT := programs/autorun.sh
SELFHOST_MAKEFILE := $(BUILD)/selfhost/Makefile
SELFHOST_SOURCES := $(PROGRAM_SOURCES)
SELFHOST_EXTRA_SOURCES := $(MYAMKFS_MODULE_SOURCES)
SELFHOST_SAMPLE_SOURCES := programs/samples/hello_stdio.c
SELFHOST_KERNEL_C := $(sort $(KERNEL_C_SOURCES) $(wildcard kernel/arch/portable/*.c))
SELFHOST_KERNEL_ASM := $(sort $(wildcard kernel/arch/x86_64/*.asm))
SELFHOST_KERNEL_HEADERS := \
	$(sort $(wildcard kernel/arch/portable/*.h)) \
	$(sort $(wildcard kernel/arch/$(ARCH)/*.h)) \
	$(sort $(wildcard kernel/core/*.h)) \
	$(sort $(wildcard kernel/dev/*.h)) \
	$(sort $(wildcard kernel/fs/*.h)) \
	$(sort $(wildcard kernel/gfx/*.h)) \
	$(sort $(wildcard kernel/mm/*.h)) \
	$(sort $(wildcard kernel/net/*.h)) \
	$(sort $(wildcard kernel/proc/*.h))
SELFHOST_KERNEL_ASSET_HEADERS := $(filter-out kernel/arch/portable/%,$(SELFHOST_KERNEL_HEADERS))
SELFHOST_ASSET_HEADERS := \
	$(sort $(wildcard include/myaos/*.h)) \
	$(sort $(wildcard include/myafs/*.h))
SELFHOST_HEADERS := \
	$(sort $(wildcard include/myaos/*.h)) \
	$(sort $(wildcard include/myafs/*.h)) \
	$(sort $(wildcard programs/lib/*.h)) \
	$(sort $(wildcard programs/lib/sys/*.h)) \
	$(sort $(wildcard programs/libc/include/*.h)) \
	programs/program.ld
MYAFS_MKFS := tools/myafs_driver/mkfs.myafs
MYAFS_SEED_MANIFEST := $(BUILD)/myafs.seed
MCC_RUNTIME_STAMP := $(BUILD)/mcc/runtime/.stamp
MCC_RUNTIME_DIR := $(BUILD)/mcc/runtime
MCC_RUNTIME_CRT1 := $(MCC_RUNTIME_DIR)/crt1.o
MCC_RUNTIME_IMPORT := $(MCC_RUNTIME_DIR)/libc_import.o
MCC_RUNTIME_CORE_OBJS := \
	$(MCC_RUNTIME_DIR)/stdio.o \
	$(MCC_RUNTIME_DIR)/stdlib.o \
	$(MCC_RUNTIME_DIR)/string.o
MCC_RUNTIME_PIC_OBJS := \
	$(MCC_RUNTIME_DIR)/stdio_pic.o \
	$(MCC_RUNTIME_DIR)/stdlib_pic.o \
	$(MCC_RUNTIME_DIR)/string_pic.o
MCC_RUNTIME_LIBA := $(MCC_RUNTIME_DIR)/libc.a
MCC_RUNTIME_SO := $(MCC_RUNTIME_DIR)/libc.so
MCC_RUNTIME_CFLAGS := -target x86_64-elf -ffreestanding -fno-stack-protector -mno-red-zone -mcmodel=small -Wall -Wextra $(DEBUG_CFLAGS) -Iinclude -Iprograms/lib -Iprograms/libc/include
MCC_RUNTIME_PIC_CFLAGS := $(MCC_RUNTIME_CFLAGS) -fpic
MCC_SDK_TEXT_ASSETS := \
	$(BUILD)/assets/myaos.h \
	$(BUILD)/assets/libc.h \
	$(BUILD)/assets/netutil.h \
	$(BUILD)/assets/dynload.h \
	$(BUILD)/assets/myaos_syscall.h \
	$(BUILD)/assets/stdarg.h \
	$(BUILD)/assets/stddef.h \
	$(BUILD)/assets/stdint.h \
	$(BUILD)/assets/stdio.h \
	$(BUILD)/assets/stdlib.h \
	$(BUILD)/assets/string.h \
	$(BUILD)/assets/mcc_program.ld
MCC_SDK_BIN_ASSETS := \
	$(BUILD)/assets/mcc_crt1.o \
	$(BUILD)/assets/mcc_libmyaos.a \
	$(BUILD)/assets/mcc_libc.so

ifeq ($(MYAOS_NATIVE),1)

CC := mcc
LD := myald
LD_KERNEL := myald
NASM := myas
RM := del
NATIVE_MAKE ?= myamake
NATIVE_MAKEFILE ?= /src/Makefile
CFLAGS_KERNEL := -DMYAOS_DEBUG=$(MYAOS_DEBUG)
CFLAGS_PROGRAM :=
NATIVE_KERNEL_PORTABLE_C := $(sort $(wildcard kernel/arch/portable/*.c))
NATIVE_KERNEL_PORTABLE_OBJECTS := $(patsubst %.c,$(BUILD)/%.o,$(NATIVE_KERNEL_PORTABLE_C))

all:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) all

selfhost:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) selfhost

userspace:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) userspace

compiler:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) compiler

kernel-portable-c:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) kernel-portable-c

kernel:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) kernel

mcc:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) mcc

mcc-hello:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) mcc-hello

smoke:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) smoke

test:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) smoke

test-regression:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) smoke

clean:
	$(RM) -rf $(BUILD)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/kernel/%.o: kernel/%.c Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS_KERNEL) -c $< -o $@

$(BUILD)/kernel/arch/x86_64/entry_asm.o: kernel/arch/x86_64/entry.asm Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(NASM) $< -o $@

$(BUILD)/kernel/arch/x86_64/interrupts_asm.o: kernel/arch/x86_64/interrupts.asm Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(NASM) $< -o $@

$(BUILD)/kernel/arch/x86_64/apic_smp_trampoline_asm.o: kernel/arch/x86_64/apic_smp_trampoline.asm Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(NASM) $< -o $@

$(BUILD)/kernel/arch/x86_64/atomic_asm.o: kernel/arch/x86_64/atomic.asm Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(NASM) $< -o $@

$(BUILD)/$(KERNEL): $(KERNEL_OBJECTS) linker.ld Makefile | $(BUILD)
	$(LD_KERNEL) --kernel -T linker.ld $(KERNEL_OBJECTS) -o $@

$(BUILD)/programs/%.o: programs/%.c programs/lib/myaos.h programs/program.ld include/myaos/syscall.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS_PROGRAM) -c $< -o $@

$(BUILD)/programs/%.elf: $(BUILD)/programs/%.o programs/program.ld Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(LD) $< -o $@

$(BUILD)/hello_stdio.elf: programs/samples/hello_stdio.c Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $< -o $@

iso:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) iso

hdd-iso:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) hdd-iso

cd-iso:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) cd-iso

native-image-artifacts:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) native-artifacts-compact

test-native-image-artifacts:
	echo "make test-native-image-artifacts: host QEMU harness does not work inside MyaOS"
	false

native-image-artifacts-release:
	$(NATIVE_MAKE) -f $(NATIVE_MAKEFILE) native-artifacts-release

run:
	echo "make run: QEMU launch is a Linux host target and does not work inside MyaOS"
	false

debug:
	echo "make debug: QEMU/GDB launch is a Linux host target and does not work inside MyaOS"
	false

debug-shell:
	echo "make debug-shell: QEMU/GDB launch is a Linux host target and does not work inside MyaOS"
	false

gdb-shell:
	echo "make gdb-shell: GDB launch is a Linux host target and does not work inside MyaOS"
	false

test-runtime:
	echo "make test-runtime: host QEMU harness does not work inside MyaOS"
	false

test-mcc-matrix:
	echo "make test-mcc-matrix: host QEMU harness does not work inside MyaOS"
	false

test-mcc-stage2:
	echo "make test-mcc-stage2: host QEMU harness does not work inside MyaOS"
	false

test-mcc-stage2-full:
	echo "make test-mcc-stage2-full: host QEMU harness does not work inside MyaOS"
	false

test-full-selfhosting:
	echo "make test-full-selfhosting: host QEMU harness does not work inside MyaOS"
	false

test-myamake-selfhost:
	echo "make test-myamake-selfhost: host QEMU harness does not work inside MyaOS"
	false

test-myamake-selfhost-all:
	echo "make test-myamake-selfhost-all: host QEMU harness does not work inside MyaOS"
	false

test-myamake-root-smoke:
	echo "make test-myamake-root-smoke: host QEMU harness does not work inside MyaOS"
	false

test-myamake-root-disabled:
	echo "make test-myamake-root-disabled: host QEMU harness does not work inside MyaOS"
	false

test-myamake-root-cd-iso:
	echo "make test-myamake-root-cd-iso: host QEMU harness does not work inside MyaOS"
	false

test-myamake-root-iso:
	echo "make test-myamake-root-iso: host QEMU harness does not work inside MyaOS"
	false

test-myamake-root-mcc-hello:
	echo "make test-myamake-root-mcc-hello: host QEMU harness does not work inside MyaOS"
	false

test-myamake-kernel-artifact:
	echo "make test-myamake-kernel-artifact: host QEMU/export harness does not work inside MyaOS"
	false

test-myas-smoke:
	echo "make test-myas-smoke: host QEMU harness does not work inside MyaOS"
	false

test-myagpt-smoke:
	echo "make test-myagpt-smoke: host QEMU harness does not work inside MyaOS"
	false

test-myagpt-stage2-smoke:
	echo "make test-myagpt-stage2-smoke: host QEMU harness does not work inside MyaOS"
	false

test-myamkfs-core-smoke:
	echo "make test-myamkfs-core-smoke: host QEMU harness does not work inside MyaOS"
	false

test-myamkfs-iso9660-smoke:
	echo "make test-myamkfs-iso9660-smoke: host QEMU harness does not work inside MyaOS"
	false

test-myamkfs-fat32-stage2-smoke:
	echo "make test-myamkfs-fat32-stage2-smoke: host QEMU harness does not work inside MyaOS"
	false

test-myamkfs-stage2-smoke:
	echo "make test-myamkfs-stage2-smoke: host QEMU harness does not work inside MyaOS"
	false

test-image-tools-stage2-smoke:
	echo "make test-image-tools-stage2-smoke: host QEMU harness does not work inside MyaOS"
	false

test-disk-raw:
	echo "make test-disk-raw: host QEMU harness does not work inside MyaOS"
	false

test-stress:
	echo "make test-stress: host QEMU harness does not work inside MyaOS"
	false

myafs-driver:
	echo "make myafs-driver: Linux host driver build does not work inside MyaOS"
	false

install-mkfs-myafs:
	echo "make install-mkfs-myafs: Linux host install target does not work inside MyaOS"
	false

myafs-host-kmod:
	echo "make myafs-host-kmod: Linux kernel module target does not work inside MyaOS"
	false

myafs-host-dkms-install:
	echo "make myafs-host-dkms-install: DKMS is Linux-only and does not work inside MyaOS"
	false

myafs-host-dkms-remove:
	echo "make myafs-host-dkms-remove: DKMS is Linux-only and does not work inside MyaOS"
	false

.PHONY: all selfhost userspace compiler kernel-portable-c kernel mcc mcc-hello smoke test test-regression clean iso cd-iso hdd-iso native-image-artifacts test-native-image-artifacts native-image-artifacts-release run debug debug-shell gdb-shell test-runtime test-mcc-matrix test-mcc-stage2 test-mcc-stage2-full test-full-selfhosting test-myamake-selfhost test-myamake-selfhost-all test-myamake-root-smoke test-myamake-root-disabled test-myamake-root-cd-iso test-myamake-root-iso test-myamake-root-mcc-hello test-myamake-kernel-artifact test-myas-smoke test-myagpt-smoke test-myagpt-stage2-smoke test-myamkfs-core-smoke test-myamkfs-iso9660-smoke test-myamkfs-fat32-stage2-smoke test-myamkfs-stage2-smoke test-image-tools-stage2-smoke test-disk-raw test-myafs-v21-large test-stress myafs-driver install-mkfs-myafs myafs-host-kmod myafs-host-dkms-install myafs-host-dkms-remove

else

all: $(BUILD)/$(EFI_BOOT) $(BUILD)/$(KERNEL) $(PROGRAM_BINS) $(LIB_BINS) $(BUILD)/$(BOOT_IMAGE) $(BUILD)/$(ESP_IMAGE)

iso: $(BUILD)/$(ISO_IMAGE)

cd-iso: $(BUILD)/$(CD_ISO_IMAGE)

hdd-iso: $(BUILD)/$(ISO_BOOT_IMAGE)

$(BUILD):
	mkdir -p $(BUILD)

$(BUILD)/kernel/%.o: kernel/%.c Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS_KERNEL) -c $< -o $@

$(BUILD)/kernel/arch/x86_64/entry_asm.o: kernel/arch/x86_64/entry.asm Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/kernel/arch/x86_64/interrupts_asm.o: kernel/arch/x86_64/interrupts.asm Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/kernel/arch/x86_64/apic_smp_trampoline_asm.o: kernel/arch/x86_64/apic_smp_trampoline.asm Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/kernel/arch/x86_64/atomic_asm.o: kernel/arch/x86_64/atomic.asm Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(NASM) -f elf64 $< -o $@

$(BUILD)/$(KERNEL): $(KERNEL_OBJECTS) linker.ld Makefile | $(BUILD)
	$(LD_KERNEL) $(LDFLAGS_KERNEL) $(KERNEL_OBJECTS) -o $@

$(BUILD)/boot/boot.o: boot/boot.c kernel/core/boot.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS_EFI) -DEFI_FUNCTION_WRAPPER -c $< -o $@

$(BUILD)/boot/boot.so: $(BUILD)/boot/boot.o Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(LD_EFI) $(LDFLAGS_EFI) \
		$(BUILD)/boot/boot.o \
		-L /usr/lib -lefi -lgnuefi \
		-o $@

$(BUILD)/$(EFI_BOOT): $(BUILD)/boot/boot.so Makefile | $(BUILD)
	$(OBJCOPY) \
		-j .text \
		-j .sdata \
		-j .data \
		-j .dynamic \
		-j .dynsym \
		-j .rel \
		-j .rela \
		-j .reloc \
		-O efi-app-x86_64 \
		$< $@

$(BUILD)/programs/%.elf: programs/%.c programs/lib/myaos.h programs/program.ld include/myaos/syscall.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS_PROGRAM) $(LDFLAGS_PROGRAM) $< -o $@

$(BUILD)/programs/%.o: programs/%.c programs/lib/myaos.h programs/program.ld include/myaos/syscall.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS_PROGRAM) -c $< -o $@

$(BUILD)/programs/system/myamkfs.elf: $(MYAMKFS_OBJECTS) programs/program.ld Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS_PROGRAM) $(LDFLAGS_PROGRAM) $(MYAMKFS_OBJECTS) -o $@

$(BUILD)/lib/%.so: programs/shared/%.c Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS_SHARED) $(LDFLAGS_SHARED) $< -o $@

$(BUILD)/programs/libc/src/%.o: programs/libc/src/%.c Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS_LIBC_SHARED) -c $< -o $@

$(LIBC_SO): $(LIBC_OBJECTS) Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(CFLAGS_LIBC_SHARED) $(LDFLAGS_LIBC_SHARED) $(LIBC_OBJECTS) -o $@

$(MCC_RUNTIME_DIR)/%.o: programs/libc/src/%.c Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(MCC_RUNTIME_CFLAGS) -c $< -o $@

$(MCC_RUNTIME_DIR)/%_pic.o: programs/libc/src/%.c Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) $(MCC_RUNTIME_PIC_CFLAGS) -c $< -o $@

$(MCC_RUNTIME_LIBA): $(MCC_RUNTIME_IMPORT) $(MCC_RUNTIME_CORE_OBJS) Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(AR) rcs $@ $(MCC_RUNTIME_IMPORT) $(MCC_RUNTIME_CORE_OBJS)

$(MCC_RUNTIME_SO): $(MCC_RUNTIME_PIC_OBJS) Makefile | $(BUILD)
	mkdir -p $(dir $@)
	$(CC) -target x86_64-elf -nostdlib -Wl,-shared -Wl,-e,0 -Wl,-soname,libc.so $(MCC_RUNTIME_PIC_OBJS) -o $@

$(MCC_RUNTIME_STAMP): programs/samples/hello_stdio.c $(wildcard programs/libc/include/*.h) $(wildcard programs/libc/src/*.c) programs/lib/myaos.h programs/lib/posix_compat.h programs/lib/libc.h $(MCC_RUNTIME_CRT1) $(MCC_RUNTIME_LIBA) $(MCC_RUNTIME_SO) Makefile | $(BUILD)
	mkdir -p $(BUILD)/mcc
	$(CC) $(CFLAGS_PROGRAM) -Iprograms/libc/include -c programs/samples/hello_stdio.c -o $(BUILD)/mcc/runtime_probe.o
	touch $@

$(BUILD)/assets/stdio.h: programs/libc/include/stdio.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/stdarg.h: programs/libc/include/stdarg.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/stddef.h: programs/libc/include/stddef.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/stdint.h: programs/libc/include/stdint.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/stdlib.h: programs/libc/include/stdlib.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/string.h: programs/libc/include/string.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/myaos.h: programs/lib/myaos.h include/myaos/syscall.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/libc.h: programs/lib/libc.h programs/lib/myaos.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/netutil.h: programs/lib/netutil.h programs/lib/myaos.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/dynload.h: programs/lib/dynload.h programs/lib/myaos.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/myaos_syscall.h: include/myaos/syscall.h Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/mcc_program.ld: programs/program.ld Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $< $@

$(BUILD)/assets/mcc_crt1.o: $(MCC_RUNTIME_STAMP) Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $(MCC_RUNTIME_CRT1) $@

$(BUILD)/assets/mcc_libmyaos.a: $(MCC_RUNTIME_STAMP) Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $(MCC_RUNTIME_LIBA) $@

$(BUILD)/assets/mcc_libc.so: $(MCC_RUNTIME_STAMP) Makefile | $(BUILD)
	mkdir -p $(dir $@)
	cp $(MCC_RUNTIME_SO) $@

$(SELFHOST_MAKEFILE): Makefile scripts/gen_selfhost_makefile.sh | $(BUILD)
	bash scripts/gen_selfhost_makefile.sh $@

$(MYAFS_MKFS): tools/myafs_driver/build.sh $(wildcard tools/myafs_driver/*.c) $(wildcard tools/myafs_driver/*.h) include/myafs/ondisk.h
	./tools/myafs_driver/build.sh

$(MYAFS_SEED_MANIFEST): $(PROGRAM_BINS) $(LIB_BINS) $(PROGRAM_MANIFESTS) $(PROGRAM_ASSETS) $(PROGRAM_RUNTIME_LIBS) $(PROGRAM_RUNTIME_GLIBC_LD) $(PROGRAM_RUNTIME_GLIBC_LIBS) $(MCC_SDK_TEXT_ASSETS) $(MCC_SDK_BIN_ASSETS) $(AUTORUN_SCRIPT) $(SELFHOST_MAKEFILE) $(SELFHOST_SOURCES) $(SELFHOST_EXTRA_SOURCES) $(SELFHOST_SAMPLE_SOURCES) $(SELFHOST_KERNEL_C) $(SELFHOST_KERNEL_ASM) $(SELFHOST_KERNEL_HEADERS) $(SELFHOST_HEADERS) Makefile linker.ld | $(BUILD)
	rm -f $@
	printf "# MyaFS seed manifest\n" > $@
	printf "D|/bin\nD|/lib\nD|/lib64\nD|/usr\nD|/usr/lib\nD|/usr/lib64\nD|/cmd\nD|/assets\nD|/assets/myaos\nD|/assets/myafs\nD|/home\nD|/var\nD|/var/log\n" >> $@
	printf "D|/src\nD|/src/include\nD|/src/include/myaos\nD|/src/include/myafs\nD|/src/kernel\nD|/src/kernel/arch\nD|/src/kernel/arch/portable\nD|/src/kernel/arch/x86_64\nD|/src/kernel/core\nD|/src/kernel/dev\nD|/src/kernel/fs\nD|/src/kernel/gfx\nD|/src/kernel/mm\nD|/src/kernel/modules\nD|/src/kernel/net\nD|/src/kernel/proc\nD|/src/programs\nD|/src/programs/system\nD|/src/programs/system/myamkfs\nD|/src/programs/fs\nD|/src/programs/debug\nD|/src/programs/text\nD|/src/programs/ipc\nD|/src/programs/net\nD|/src/programs/samples\nD|/src/programs/lib\nD|/src/programs/lib/sys\nD|/src/programs/libc\nD|/src/programs/libc/include\n" >> $@
	printf "F|/autorun.sh|%s\n" "$(AUTORUN_SCRIPT)" >> $@
	for prog in $(PROGRAM_BINS); do printf "F|/bin/%s|%s\n" "$$(basename $$prog)" "$$prog" >> $@; done
	printf "F|/bin/sh|%s\n" "$(BUILD)/programs/system/sh.elf" >> $@
	printf "F|/bin/ls|%s\n" "$(BUILD)/programs/fs/list.elf" >> $@
	printf "F|/bin/cat|%s\n" "$(BUILD)/programs/fs/show.elf" >> $@
	printf "F|/bin/pkg|%s\n" "$(BUILD)/programs/system/pkg.elf" >> $@
	if [ -f programs/assets/busybox ]; then printf "F|/bin/busybox|programs/assets/busybox\n" >> $@; fi
	for lib in $(LIB_BINS); do printf "F|/lib/%s|%s\n" "$$(basename $$lib)" "$$lib" >> $@; done
	for rlib in $(PROGRAM_RUNTIME_LIBS); do printf "F|/lib/%s|%s\n" "$$(basename $$rlib)" "$$rlib" >> $@; done
	for rlib in $(PROGRAM_RUNTIME_GLIBC_LD); do printf "F|/lib64/%s|%s\n" "$$(basename $$rlib)" "$$rlib" >> $@; done
	for rlib in $(PROGRAM_RUNTIME_GLIBC_LIBS); do printf "F|/usr/lib64/%s|%s\n" "$$(basename $$rlib)" "$$rlib" >> $@; done
	for rlib in $(PROGRAM_RUNTIME_GLIBC_LIBS); do printf "F|/lib64/%s|%s\n" "$$(basename $$rlib)" "$$rlib" >> $@; done
	for manifest in $(PROGRAM_MANIFESTS); do printf "F|/cmd/%s|%s\n" "$$(basename $$manifest)" "$$manifest" >> $@; done
	for sdk in $(MCC_SDK_TEXT_ASSETS) $(MCC_SDK_BIN_ASSETS); do printf "F|/assets/%s|%s\n" "$$(basename $$sdk)" "$$sdk" >> $@; done
	for header in $(SELFHOST_ASSET_HEADERS); do printf "F|/assets/%s|%s\n" "$${header#include/}" "$$header" >> $@; done
	for header in $(SELFHOST_KERNEL_ASSET_HEADERS); do printf "F|/assets/%s|%s\n" "$$(basename $$header)" "$$header" >> $@; done
	for asset in $(PROGRAM_ASSETS); do printf "F|/assets/%s|%s\n" "$$(basename $$asset)" "$$asset" >> $@; done
	printf "F|/src/Makefile|%s\n" "$(SELFHOST_MAKEFILE)" >> $@
	printf "F|/src/RootMakefile|Makefile\n" >> $@
	printf "F|/src/linker.ld|linker.ld\n" >> $@
	for src in $(SELFHOST_SOURCES); do printf "F|/src/%s|%s\n" "$$src" "$$src" >> $@; done
	for src in $(SELFHOST_EXTRA_SOURCES); do printf "F|/src/%s|%s\n" "$$src" "$$src" >> $@; done
	for src in $(SELFHOST_SAMPLE_SOURCES); do printf "F|/src/%s|%s\n" "$$src" "$$src" >> $@; done
	for src in $(SELFHOST_KERNEL_C); do printf "F|/src/%s|%s\n" "$$src" "$$src" >> $@; done
	for src in $(SELFHOST_KERNEL_ASM); do printf "F|/src/%s|%s\n" "$$src" "$$src" >> $@; done
	for header in $(SELFHOST_KERNEL_HEADERS); do printf "F|/src/%s|%s\n" "$$header" "$$header" >> $@; done
	for header in $(SELFHOST_HEADERS); do printf "F|/src/%s|%s\n" "$$header" "$$header" >> $@; done

$(BUILD)/$(BOOT_IMAGE): $(BUILD)/$(EFI_BOOT) $(BUILD)/$(KERNEL) | $(BUILD)
	rm -f $@
	dd if=/dev/zero of=$@ bs=1M count=64
	mkfs.fat -F 32 $@
	mmd -i $@ ::/EFI
	mmd -i $@ ::/EFI/BOOT
	mcopy -i $@ $(BUILD)/$(EFI_BOOT) ::/EFI/BOOT/BOOTX64.EFI
	mcopy -i $@ $(BUILD)/$(KERNEL) ::/kernel.elf
	mcopy -i $@ $(BUILD)/$(KERNEL) ::/EFI/BOOT/kernel.elf

$(BUILD)/$(ESP_IMAGE): $(MYAFS_MKFS) $(MYAFS_SEED_MANIFEST) | $(BUILD)
	rm -f $@
	$(MYAFS_MKFS) --format v2 -L MyaRoot -s $(ESP_IMAGE_SIZE_MB) --seed-manifest $(MYAFS_SEED_MANIFEST) $@

$(BUILD)/$(ISO_EFI_IMAGE): $(BUILD)/$(EFI_BOOT) $(BUILD)/$(KERNEL) $(BUILD)/$(ESP_IMAGE) Makefile | $(BUILD)
	rm -f $@
	dd if=/dev/zero of=$@ bs=1M count=$(ISO_EFI_IMAGE_SIZE_MB)
	mkfs.fat -F 32 $@
	mmd -i $@ ::/EFI
	mmd -i $@ ::/EFI/BOOT
	mcopy -i $@ $(BUILD)/$(EFI_BOOT) ::/EFI/BOOT/BOOTX64.EFI
	mcopy -i $@ $(BUILD)/$(KERNEL) ::/kernel.elf
	mcopy -i $@ $(BUILD)/$(KERNEL) ::/EFI/BOOT/kernel.elf
	mcopy -i $@ $(BUILD)/$(ESP_IMAGE) ::/esp.img

$(BUILD)/$(ISO_BOOT_IMAGE): $(BUILD)/$(ISO_EFI_IMAGE) $(BUILD)/$(ESP_IMAGE) Makefile | $(BUILD)
	@command -v $(SGDISK) >/dev/null || { echo "$(SGDISK) is required for make iso" >&2; exit 1; }
	rm -f $@
	dd if=/dev/zero of=$@ bs=1M count=$(ISO_BOOT_IMAGE_SIZE_MB)
	$(SGDISK) -o -n 1:$(ISO_HDD_EFI_START_SECTOR):+$(ISO_EFI_IMAGE_SIZE_MB)M -t 1:EF00 -c 1:MYAOS_EFI -n 2:$(ISO_HDD_ROOT_START_SECTOR):+$(ESP_IMAGE_SIZE_MB)M -t 2:8300 -c 2:MYAOS_ROOT $@
	dd if=$(BUILD)/$(ISO_EFI_IMAGE) of=$@ bs=512 seek=$(ISO_HDD_EFI_START_SECTOR) conv=notrunc
	dd if=$(BUILD)/$(ESP_IMAGE) of=$@ bs=512 seek=$(ISO_HDD_ROOT_START_SECTOR) conv=notrunc

$(BUILD)/$(ISO_IMAGE): $(BUILD)/$(ISO_BOOT_IMAGE) Makefile | $(BUILD)
	cp $(BUILD)/$(ISO_BOOT_IMAGE) $@

$(BUILD)/$(CD_ISO_IMAGE): $(BUILD)/$(ISO_EFI_IMAGE) $(BUILD)/$(ESP_IMAGE) $(BUILD)/$(EFI_BOOT) $(BUILD)/$(KERNEL) Makefile | $(BUILD)
	@command -v $(MKISOFS) >/dev/null || { echo "$(MKISOFS) is required for make iso (install genisoimage or cdrtools)" >&2; exit 1; }
	mkdir -p $(ISO_ROOT)/EFI/BOOT $(ISO_ROOT)/boot
	rm -f $(ISO_ROOT)/boot/$(ISO_EFI_IMAGE) $(ISO_ROOT)/kernel.elf $(ISO_ROOT)/esp.img $(ISO_ROOT)/EFI/BOOT/BOOTX64.EFI $(ISO_ROOT)/EFI/BOOT/kernel.elf
	cp $(BUILD)/$(ISO_EFI_IMAGE) $(ISO_ROOT)/boot/$(ISO_EFI_IMAGE)
	cp $(BUILD)/$(EFI_BOOT) $(ISO_ROOT)/EFI/BOOT/BOOTX64.EFI
	cp $(BUILD)/$(KERNEL) $(ISO_ROOT)/kernel.elf
	cp $(BUILD)/$(KERNEL) $(ISO_ROOT)/EFI/BOOT/kernel.elf
	cp $(BUILD)/$(ESP_IMAGE) $(ISO_ROOT)/esp.img
	rm -f $@
	$(MKISOFS) -quiet -R -J -V "$(ISO_LABEL)" -eltorito-platform efi -b boot/$(ISO_EFI_IMAGE) -c boot.catalog -no-emul-boot -o $@ $(ISO_ROOT)
	@if command -v isohybrid >/dev/null; then isohybrid --uefi $@ >/dev/null 2>&1 || echo "isohybrid: skipped; EFI El Torito ISO remains bootable"; fi

run: all $(OVMF_VARS)
	qemu-system-x86_64 \
		-machine q35 \
		-m 1G \
		-drive if=pflash,format=raw,readonly=on,file=$(OVMF_CODE) \
		-drive if=pflash,format=raw,file=$(OVMF_VARS) \
		-drive file=$(BUILD)/$(BOOT_IMAGE),format=raw \
		-drive file=$(BUILD)/$(ESP_IMAGE),format=raw

debug: all $(OVMF_VARS) | $(DEBUG_LOG_DIR)
	qemu-system-x86_64 \
		-machine q35 \
		-m 1G \
		-no-reboot \
		-no-shutdown \
		-debugcon stdio \
		-global isa-debugcon.iobase=0xe9 \
		-d int,cpu_reset,guest_errors \
		-D $(QEMU_LOG) \
		-drive if=pflash,format=raw,readonly=on,file=$(OVMF_CODE) \
		-drive if=pflash,format=raw,file=$(OVMF_VARS) \
		-drive file=$(BUILD)/$(BOOT_IMAGE),format=raw \
		-drive file=$(BUILD)/$(ESP_IMAGE),format=raw

debug-shell: all $(OVMF_VARS) | $(DEBUG_LOG_DIR)
	qemu-system-x86_64 \
		-machine q35 \
		-m 1G \
		-no-reboot \
		-no-shutdown \
		-debugcon stdio \
		-global isa-debugcon.iobase=0xe9 \
		-d int,cpu_reset,guest_errors \
		-D $(QEMU_LOG) \
		-s -S \
		-drive if=pflash,format=raw,readonly=on,file=$(OVMF_CODE) \
		-drive if=pflash,format=raw,file=$(OVMF_VARS) \
		-drive file=$(BUILD)/$(BOOT_IMAGE),format=raw \
		-drive file=$(BUILD)/$(ESP_IMAGE),format=raw

gdb-shell: $(BUILD)/$(KERNEL)
	$(GDB) -x scripts/shell-debug.gdb

test: all
	./scripts/test_smoke.sh

test-runtime: all $(OVMF_VARS)
	./scripts/test_runtime.sh

test-winrun:
	bash scripts/test_winrun.sh

test-abi-freeze:
	bash scripts/test_abi_freeze.sh

test-mcc-matrix: all $(OVMF_VARS)
	./scripts/mcc_userspace_matrix.sh

test-mcc-stage2: $(OVMF_VARS)
	./scripts/mcc_stage2_userspace_matrix.sh

test-mcc-stage2-full: $(OVMF_VARS)
	MYAOS_STAGE2_COUNT=0 \
	MYAOS_STAGE2_CHUNK_SIZE=$${MYAOS_STAGE2_CHUNK_SIZE:-128} \
	MYAOS_STAGE2_MAX_AUTORUN_BYTES=$${MYAOS_STAGE2_MAX_AUTORUN_BYTES:-65535} \
	MYAOS_STAGE2_TIMEOUT=$${MYAOS_STAGE2_TIMEOUT:-21600s} \
	./scripts/mcc_stage2_userspace_matrix.sh

test-full-selfhosting: $(OVMF_VARS) myafs-driver
	./scripts/test_full_selfhosting.sh

test-myamake-selfhost: $(OVMF_VARS)
	./scripts/myamake_selfhost_target.sh

test-myamake-selfhost-all: $(OVMF_VARS)
	MYAOS_MYAMAKE_TARGET=all \
	MYAOS_MYAMAKE_TIMEOUT=$${MYAOS_MYAMAKE_TIMEOUT:-21600s} \
	./scripts/myamake_selfhost_target.sh all

test-myamake-root-smoke: $(OVMF_VARS)
	MYAOS_MYAMAKE_MAKEFILE=/src/RootMakefile \
	MYAOS_MYAMAKE_TARGET=smoke \
	./scripts/myamake_selfhost_target.sh smoke

test-myamake-root-disabled: $(OVMF_VARS)
	MYAOS_MYAMAKE_MAKEFILE=/src/RootMakefile \
	MYAOS_MYAMAKE_TARGET=run \
	MYAOS_MYAMAKE_EXPECT_FAILURE=1 \
	./scripts/myamake_selfhost_target.sh run

native-image-artifacts: $(OVMF_VARS) myafs-driver
	./scripts/native_image_artifacts.sh compact

test-native-image-artifacts: $(OVMF_VARS) myafs-driver
	./scripts/native_image_artifacts.sh test

native-image-artifacts-release: $(OVMF_VARS) myafs-driver
	./scripts/native_image_artifacts.sh release

test-myamake-root-cd-iso: $(OVMF_VARS)
	MYAOS_MYAMAKE_MAKEFILE=/src/RootMakefile \
	MYAOS_MYAMAKE_TARGET=cd-iso \
	MYAOS_MYAMAKE_EXPECT_LOG="myaiso: cd /tmp/myaos-cd.iso ok" \
	MYAOS_MYAMAKE_QEMU_MEM=$${MYAOS_MYAMAKE_QEMU_MEM:-2G} \
	MYAOS_MYAMAKE_TIMEOUT=$${MYAOS_MYAMAKE_TIMEOUT:-1800s} \
	./scripts/myamake_selfhost_target.sh cd-iso

test-myamake-root-iso: $(OVMF_VARS)
	MYAOS_MYAMAKE_MAKEFILE=/src/RootMakefile \
	MYAOS_MYAMAKE_TARGET=iso \
	MYAOS_MYAMAKE_EXPECT_LOG="mydicp: verified disk[0-9]+ ok" \
	MYAOS_MYAMAKE_QEMU_MEM=$${MYAOS_MYAMAKE_QEMU_MEM:-2G} \
	MYAOS_MYAMAKE_TIMEOUT=$${MYAOS_MYAMAKE_TIMEOUT:-1800s} \
	./scripts/myamake_selfhost_target.sh iso

test-myamake-root-mcc-hello: $(OVMF_VARS)
	MYAOS_MYAMAKE_MAKEFILE=/src/RootMakefile \
	MYAOS_MYAMAKE_TARGET=mcc-hello \
	./scripts/myamake_selfhost_target.sh mcc-hello

test-myamake-kernel-artifact: $(BUILD)/$(BOOT_IMAGE) $(BUILD)/$(ESP_IMAGE) $(OVMF_VARS)
	MYAOS_MYAMAKE_TARGET=kernel \
	MYAOS_MYAMAKE_FORCE_REBUILD=0 \
	MYAOS_MYAMAKE_EXPORT_PATH=/tmp/kernel.elf \
	MYAOS_MYAMAKE_EXPORT_OUT=$(BUILD)/mcc/native_kernel.elf \
	MYAOS_MYAMAKE_EXPORT_EXPECT_ELF=1 \
	MYAOS_MYAMAKE_TIMEOUT=1800s \
	./scripts/myamake_selfhost_target.sh kernel

test-myas-smoke: $(OVMF_VARS)
	./scripts/test_myas_smoke.sh

test-myagpt-smoke: $(OVMF_VARS)
	./scripts/test_myagpt_smoke.sh

test-myagpt-stage2-smoke: $(OVMF_VARS)
	./scripts/test_myagpt_stage2_smoke.sh

test-myamkfs-core-smoke: $(OVMF_VARS)
	./scripts/test_myafat_smoke.sh

test-myamkfs-iso9660-smoke: $(OVMF_VARS)
	./scripts/test_myaiso_smoke.sh

test-myamkfs-fat32-stage2-smoke: $(OVMF_VARS)
	./scripts/test_myafat_stage2_smoke.sh

test-myamkfs-stage2-smoke: $(OVMF_VARS)
	./scripts/test_myamkfs_stage2_smoke.sh

test-image-tools-stage2-smoke: $(OVMF_VARS)
	./scripts/test_image_tools_stage2_smoke.sh

test-disk-raw: $(OVMF_VARS)
	./scripts/test_disk_raw.sh

test-myafs-v21-large: myafs-driver
	./scripts/test_myafs_v21_large.sh

test-regression: all
	./scripts/test_regression.sh

test-stress: all $(OVMF_VARS)
	./scripts/test_stress.sh

mcc:
	$(MCC_HOST) --version

mcc-hello:
	$(MCC_HOST) programs/samples/hello_stdio.c -o $(BUILD)/hello_stdio.elf

myafs-driver:
	./tools/myafs_driver/build.sh

install-mkfs-myafs: myafs-driver
	install -Dm755 tools/myafs_driver/mkfs.myafs /usr/local/sbin/mkfs.myafs

myafs-host-kmod:
	$(MAKE) -C tools/myafs_host_linux

myafs-host-dkms-install:
	tools/myafs_host_linux/dkms-install.sh

myafs-host-dkms-remove:
	tools/myafs_host_linux/dkms-remove.sh

clean:
	rm -rf $(BUILD)
	rm -f tools/myafs_driver/myafsdrv tools/myafs_driver/myafsdrv.exe
	rm -f tools/myafs_driver/mkfs.myafs tools/myafs_driver/mkfs.myafs.exe
	$(MAKE) -C tools/myafs_host_linux clean || true

.PHONY: all iso cd-iso hdd-iso native-image-artifacts test-native-image-artifacts native-image-artifacts-release run debug debug-shell gdb-shell test test-runtime test-winrun test-abi-freeze test-mcc-matrix test-mcc-stage2 test-mcc-stage2-full test-full-selfhosting test-myamake-selfhost test-myamake-selfhost-all test-myamake-root-smoke test-myamake-root-disabled test-myamake-root-cd-iso test-myamake-root-iso test-myamake-root-mcc-hello test-myamake-kernel-artifact test-myas-smoke test-myagpt-smoke test-myagpt-stage2-smoke test-myamkfs-core-smoke test-myamkfs-iso9660-smoke test-myamkfs-fat32-stage2-smoke test-myamkfs-stage2-smoke test-image-tools-stage2-smoke test-disk-raw test-myafs-v21-large test-regression test-stress mcc mcc-hello myafs-driver install-mkfs-myafs myafs-host-kmod myafs-host-dkms-install myafs-host-dkms-remove clean
$(OVMF_VARS):
	mkdir -p $(dir $@)
	cp $(OVMF_VARS_TEMPLATE) $@

$(DEBUG_LOG_DIR):
	mkdir -p $@

debug debug-shell gdb-shell: MYAOS_DEBUG=1

endif
