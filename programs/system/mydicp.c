#include "../lib/myaos.h"
#include <stdint.h>

#define MYDICP_SECTOR_SIZE 512u
#define MYDICP_COPY_CHUNK 32768u
#define MYDICP_PROGRESS_BYTES (16ull * 1024ull * 1024ull)
#define MYDICP_SMOKE_BYTES (16ull * 1024ull * 1024ull)
#define MYDICP_SMOKE_ROOT_OFFSET 4096u

static uint8_t g_copy[MYDICP_COPY_CHUNK];
static uint8_t g_sector[MYDICP_SECTOR_SIZE];

static void usage(void) {
    mya_putln("usage: mydicp smoke");
    mya_putln("       mydicp verify DISK|auto BYTES ROOT_OFFSET --force");
    mya_putln("       mydicp export DISK|auto BYTES ROOT_OFFSET PATH --force");
    mya_putln("       mydicp write DISK|auto BYTES ROOT_OFFSET TARGET_DISK --interactive");
    mya_putln("       mydicp write-ask DISK|auto BYTES ROOT_OFFSET --interactive");
}

static int mem_eq(const uint8_t* a, const uint8_t* b, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

static void mem_zero(uint8_t* data, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        data[i] = 0u;
    }
}

static void put_size_u64(uint64_t value) {
    if (value <= 0xffffffffull) {
        mya_put_u32((uint32_t)value);
    } else {
        mya_puts(">=4GiB");
    }
}

static int parse_u32_arg(const char* text, uint32_t* out) {
    uint64_t value;

    if (!out || mya_strto_u64(text, &value) != 0 || value > 0xffffffffull) {
        return -1;
    }
    *out = (uint32_t)value;
    return 0;
}

static int parse_u64_arg(const char* text, uint64_t* out) {
    if (!out || mya_strto_u64(text, out) != 0) {
        return -1;
    }
    return 0;
}

static int disk_info_for_id(uint32_t disk_id, myaos_disk_info_t* out) {
    myaos_disk_info_t disks[8];
    uint32_t count = 0u;

    if (!out || mya_disk_list(disks, 8u, &count) != 0) {
        return -1;
    }
    for (uint32_t i = 0u; i < count; i++) {
        if (disks[i].id == disk_id) {
            *out = disks[i];
            return 0;
        }
    }
    return -1;
}

static int disk_read_exact(uint32_t disk_id, uint64_t offset, uint8_t* data, uint32_t size) {
    uint32_t got = 0u;

    if (mya_disk_read(disk_id, offset, data, size, &got) != 0 || got != size) {
        return -1;
    }
    return 0;
}

static int disk_write_exact(uint32_t disk_id, uint64_t offset, const uint8_t* data, uint32_t size) {
    uint32_t written = 0u;

    if (mya_disk_write(disk_id, offset, data, size, &written) != 0 || written != size) {
        return -1;
    }
    return 0;
}

static int disk_has_image_markers(uint32_t disk_id, uint64_t root_offset) {
    if (disk_read_exact(disk_id, 510u, g_sector, 2u) != 0 ||
        g_sector[0] != 0x55u || g_sector[1] != 0xaau) {
        return 0;
    }
    if (disk_read_exact(disk_id, MYDICP_SECTOR_SIZE, g_sector, MYDICP_SECTOR_SIZE) != 0 ||
        !mem_eq(g_sector, (const uint8_t*)"EFI PART", 8u)) {
        return 0;
    }
    if (disk_read_exact(disk_id, root_offset, g_sector, 8u) != 0 ||
        !mem_eq(g_sector, (const uint8_t*)"MYAFS1", 6u)) {
        return 0;
    }
    return 1;
}

static int select_auto_image_disk(uint64_t bytes, uint64_t root_offset, uint32_t* out_disk_id) {
    myaos_disk_info_t disks[8];
    uint32_t count = 0u;
    uint32_t found = 0u;
    uint32_t best = MYAOS_INVALID_DISK_ID;

    if (!out_disk_id || mya_disk_list(disks, 8u, &count) != 0) {
        return -1;
    }
    for (uint32_t i = 0u; i < count; i++) {
        if (disks[i].read_only || disks[i].is_boot ||
            disks[i].block_size != MYDICP_SECTOR_SIZE ||
            disks[i].size_bytes < bytes ||
            root_offset + 8u > disks[i].size_bytes ||
            !disk_has_image_markers(disks[i].id, root_offset)) {
            continue;
        }
        if (!found || disks[i].id > best) {
            best = disks[i].id;
            found = 1u;
        }
    }
    if (!found) {
        return -1;
    }
    *out_disk_id = best;
    return 0;
}

static int resolve_source_disk(const char* text, uint64_t bytes, uint64_t root_offset, uint32_t* out_disk_id) {
    if (!text || !out_disk_id || bytes == 0u || root_offset + 8u > bytes) {
        return -1;
    }
    if (mya_streq(text, "auto")) {
        return select_auto_image_disk(bytes, root_offset, out_disk_id);
    }
    if (parse_u32_arg(text, out_disk_id) != 0) {
        return -1;
    }
    return disk_has_image_markers(*out_disk_id, root_offset) ? 0 : -1;
}

static int posix_write_exact(int32_t fd, const uint8_t* data, uint32_t size) {
    uint32_t done = 0u;

    while (done < size) {
        uint32_t written = 0u;
        if (mya_posix_write(fd, data + done, size - done, &written) != 0 || written == 0u) {
            return -1;
        }
        done += written;
    }
    return 0;
}

static int copy_disk_to_file(uint32_t disk_id, uint64_t bytes, const char* path) {
    int32_t fd = -1;
    uint64_t offset = 0u;
    uint64_t next_progress = MYDICP_PROGRESS_BYTES;
    uint64_t start_ticks = mya_time_ticks();

    if (!path || bytes == 0u) {
        return -1;
    }
    if (mya_posix_open(path, MYAOS_POSIX_O_WRONLY | MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC, &fd) != 0 || fd < 0) {
        mya_putln("mydicp: export open failed");
        return -1;
    }
    while (offset < bytes) {
        uint32_t chunk = MYDICP_COPY_CHUNK;
        if ((uint64_t)chunk > bytes - offset) {
            chunk = (uint32_t)(bytes - offset);
        }
        if (disk_read_exact(disk_id, offset, g_copy, chunk) != 0 ||
            posix_write_exact(fd, g_copy, chunk) != 0) {
            (void)mya_posix_close(fd);
            mya_putln("mydicp: export copy failed");
            return -1;
        }
        offset += (uint64_t)chunk;
        if (offset >= next_progress) {
            mya_puts("mydicp: export progress bytes=");
            put_size_u64(offset);
            mya_putln("");
            while (next_progress <= offset) {
                next_progress += MYDICP_PROGRESS_BYTES;
            }
        }
    }
    if (mya_posix_close(fd) != 0) {
        mya_putln("mydicp: export close failed");
        return -1;
    }
    mya_puts("mydicp: export copied ms=");
    {
        uint32_t freq = mya_time_freq();
        uint64_t elapsed = mya_time_ticks() - start_ticks;
        if (freq == 0u) {
            freq = 1u;
        }
        put_size_u64((elapsed * 1000u) / (uint64_t)freq);
    }
    mya_putln("");
    return 0;
}

static int copy_disk_to_disk(uint32_t source_id, uint32_t target_id, uint64_t bytes) {
    uint64_t offset = 0u;

    while (offset < bytes) {
        uint32_t chunk = MYDICP_COPY_CHUNK;
        if ((uint64_t)chunk > bytes - offset) {
            chunk = (uint32_t)(bytes - offset);
        }
        if (disk_read_exact(source_id, offset, g_copy, chunk) != 0 ||
            disk_write_exact(target_id, offset, g_copy, chunk) != 0) {
            return -1;
        }
        offset += (uint64_t)chunk;
    }
    return mya_disk_sync(target_id);
}

static int target_disk_is_safe(uint32_t target_id, uint32_t source_id, uint64_t bytes) {
    myaos_disk_info_t disk;

    if (disk_info_for_id(target_id, &disk) != 0) {
        return 0;
    }
    if (disk.id == source_id || disk.read_only || disk.is_boot ||
        disk.block_size != MYDICP_SECTOR_SIZE ||
        disk.size_bytes < bytes) {
        return 0;
    }
    return 1;
}

static void print_writable_targets(uint32_t source_id, uint64_t bytes) {
    myaos_disk_info_t disks[8];
    uint32_t count = 0u;

    if (mya_disk_list(disks, 8u, &count) != 0) {
        return;
    }
    mya_putln("mydicp: writable targets:");
    for (uint32_t i = 0u; i < count; i++) {
        if (!target_disk_is_safe(disks[i].id, source_id, bytes)) {
            continue;
        }
        mya_puts("mydicp: disk");
        mya_put_u32(disks[i].id);
        mya_puts(" size=");
        put_size_u64(disks[i].size_bytes);
        mya_putln("");
    }
}

static int read_line(char* out, uint32_t out_size) {
    uint32_t pos = 0u;

    if (!out || out_size == 0u) {
        return -1;
    }
    while (pos + 1u < out_size) {
        int ch = mya_console_readchar();
        if (ch == 0) {
            uint32_t events = 0u;
            (void)mya_input_wait(10u, &events);
            continue;
        }
        if (ch == '\n' || ch == '\r') {
            break;
        }
        out[pos++] = (char)ch;
    }
    out[pos] = '\0';
    return 0;
}

static int confirm_target(uint32_t target_id) {
    char answer[8];

    mya_puts("mydicp: type yes to overwrite disk");
    mya_put_u32(target_id);
    mya_putln("");
    if (read_line(answer, sizeof(answer)) != 0 || !mya_streq(answer, "yes")) {
        mya_putln("mydicp: write cancelled");
        return -1;
    }
    return 0;
}

static int ask_target(uint32_t source_id, uint64_t bytes, uint32_t* out_target_id) {
    char line[16];
    uint32_t target_id;

    if (!out_target_id) {
        return -1;
    }
    print_writable_targets(source_id, bytes);
    mya_puts("mydicp: target disk id: ");
    if (read_line(line, sizeof(line)) != 0 || parse_u32_arg(line, &target_id) != 0) {
        mya_putln("mydicp: bad target disk id");
        return -1;
    }
    if (!target_disk_is_safe(target_id, source_id, bytes)) {
        mya_putln("mydicp: selected disk is not safe");
        return -1;
    }
    *out_target_id = target_id;
    return 0;
}

static int run_verify(int argc, char** argv) {
    uint32_t disk_id;
    uint64_t bytes;
    uint64_t root_offset;

    if (argc != 6 || !mya_streq(argv[5], "--force")) {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[3], &bytes) != 0 ||
        parse_u64_arg(argv[4], &root_offset) != 0 ||
        resolve_source_disk(argv[2], bytes, root_offset, &disk_id) != 0) {
        mya_putln("mydicp: verify failed");
        return 1;
    }
    mya_puts("mydicp: verified disk");
    mya_put_u32(disk_id);
    mya_puts(" ok bytes=");
    put_size_u64(bytes);
    mya_putln("");
    return 0;
}

static int run_export(int argc, char** argv) {
    uint32_t disk_id;
    uint64_t bytes;
    uint64_t root_offset;

    if (argc != 7 || !mya_streq(argv[6], "--force")) {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[3], &bytes) != 0 ||
        parse_u64_arg(argv[4], &root_offset) != 0 ||
        resolve_source_disk(argv[2], bytes, root_offset, &disk_id) != 0) {
        mya_putln("mydicp: bad export arguments");
        return 1;
    }
    if (copy_disk_to_file(disk_id, bytes, argv[5]) != 0) {
        mya_putln("mydicp: export failed");
        return 1;
    }
    mya_puts("mydicp: exported ");
    mya_puts(argv[5]);
    mya_puts(" ok bytes=");
    put_size_u64(bytes);
    mya_puts(" disk");
    mya_put_u32(disk_id);
    mya_putln("");
    return 0;
}

static int run_write(int argc, char** argv) {
    uint32_t source_id;
    uint32_t target_id;
    uint64_t bytes;
    uint64_t root_offset;

    if (argc != 7 || !mya_streq(argv[6], "--interactive")) {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[3], &bytes) != 0 ||
        parse_u64_arg(argv[4], &root_offset) != 0 ||
        resolve_source_disk(argv[2], bytes, root_offset, &source_id) != 0 ||
        parse_u32_arg(argv[5], &target_id) != 0) {
        mya_putln("mydicp: bad write arguments");
        return 1;
    }
    if (!target_disk_is_safe(target_id, source_id, bytes) ||
        confirm_target(target_id) != 0 ||
        copy_disk_to_disk(source_id, target_id, bytes) != 0) {
        mya_putln("mydicp: write failed");
        return 1;
    }
    mya_puts("mydicp: wrote disk");
    mya_put_u32(target_id);
    mya_puts(" ok bytes=");
    put_size_u64(bytes);
    mya_putln("");
    return 0;
}

static int run_write_ask(int argc, char** argv) {
    uint32_t source_id;
    uint32_t target_id;
    uint64_t bytes;
    uint64_t root_offset;

    if (argc != 6 || !mya_streq(argv[5], "--interactive")) {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[3], &bytes) != 0 ||
        parse_u64_arg(argv[4], &root_offset) != 0 ||
        resolve_source_disk(argv[2], bytes, root_offset, &source_id) != 0 ||
        ask_target(source_id, bytes, &target_id) != 0 ||
        confirm_target(target_id) != 0 ||
        copy_disk_to_disk(source_id, target_id, bytes) != 0) {
        mya_putln("mydicp: write failed");
        return 1;
    }
    mya_puts("mydicp: wrote disk");
    mya_put_u32(target_id);
    mya_puts(" ok bytes=");
    put_size_u64(bytes);
    mya_putln("");
    return 0;
}

static int run_smoke(void) {
    uint32_t disk_id = MYAOS_INVALID_DISK_ID;
    uint32_t resolved = MYAOS_INVALID_DISK_ID;

    if (mya_hotplug_ramdisk(MYDICP_SMOKE_BYTES, MYDICP_SECTOR_SIZE, &disk_id) != 0) {
        mya_putln("mydicp: smoke hotplug failed");
        return 1;
    }
    mem_zero(g_sector, MYDICP_SECTOR_SIZE);
    g_sector[510u] = 0x55u;
    g_sector[511u] = 0xaau;
    if (disk_write_exact(disk_id, 0u, g_sector, MYDICP_SECTOR_SIZE) != 0) {
        mya_putln("mydicp: smoke mbr failed");
        return 1;
    }
    mem_zero(g_sector, MYDICP_SECTOR_SIZE);
    g_sector[0] = 'E';
    g_sector[1] = 'F';
    g_sector[2] = 'I';
    g_sector[3] = ' ';
    g_sector[4] = 'P';
    g_sector[5] = 'A';
    g_sector[6] = 'R';
    g_sector[7] = 'T';
    if (disk_write_exact(disk_id, MYDICP_SECTOR_SIZE, g_sector, MYDICP_SECTOR_SIZE) != 0) {
        mya_putln("mydicp: smoke gpt failed");
        return 1;
    }
    mem_zero(g_sector, MYDICP_SECTOR_SIZE);
    g_sector[0] = 'M';
    g_sector[1] = 'Y';
    g_sector[2] = 'A';
    g_sector[3] = 'F';
    g_sector[4] = 'S';
    g_sector[5] = '1';
    if (disk_write_exact(disk_id, MYDICP_SMOKE_ROOT_OFFSET, g_sector, MYDICP_SECTOR_SIZE) != 0 ||
        mya_disk_sync(disk_id) != 0 ||
        resolve_source_disk("auto", MYDICP_SMOKE_BYTES, MYDICP_SMOKE_ROOT_OFFSET, &resolved) != 0 ||
        resolved != disk_id ||
        copy_disk_to_file(disk_id, MYDICP_SMOKE_BYTES, "/tmp/mydicp-smoke.img") != 0) {
        mya_putln("mydicp: smoke verify/export failed");
        return 1;
    }
    mya_puts("mydicp: smoke disk");
    mya_put_u32(disk_id);
    mya_putln(" ok");
    return 0;
}

int program_main(int argc, char** argv) {
    if (argc == 2 && mya_streq(argv[1], "smoke")) {
        return run_smoke();
    }
    if (argc >= 2 && mya_streq(argv[1], "verify")) {
        return run_verify(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "export")) {
        return run_export(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "write")) {
        return run_write(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "write-ask")) {
        return run_write_ask(argc, argv);
    }
    usage();
    return 1;
}
