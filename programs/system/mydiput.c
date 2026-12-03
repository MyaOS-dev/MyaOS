#include "../lib/myaos.h"
#include <stdint.h>

#define MYDIPUT_SECTOR_SIZE 512u
#define MYDIPUT_COPY_CHUNK 32768u
#define MYDIPUT_PROGRESS_BYTES (1024ull * 1024ull)
#define MYDIPUT_SMOKE_BYTES (1024ull * 1024ull)

static uint8_t g_copy[MYDIPUT_COPY_CHUNK];
static uint8_t g_sector[MYDIPUT_SECTOR_SIZE];

static void usage(void) {
    mya_putln("usage: mydiput smoke");
    mya_putln("       mydiput disk DISK|auto OFFSET SOURCE --force");
    mya_putln("       mydiput file IMAGE OFFSET SOURCE --force");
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

static int disk_has_gpt(uint32_t disk_id) {
    if (disk_read_exact(disk_id, MYDIPUT_SECTOR_SIZE, g_sector, MYDIPUT_SECTOR_SIZE) != 0) {
        return 0;
    }
    return mem_eq(g_sector, (const uint8_t*)"EFI PART", 8u);
}

static int select_auto_image_disk(uint64_t required_bytes, uint32_t* out_disk_id) {
    myaos_disk_info_t disks[8];
    uint32_t count = 0u;
    uint32_t found = 0u;
    uint32_t best = MYAOS_INVALID_DISK_ID;

    if (!out_disk_id || mya_disk_list(disks, 8u, &count) != 0) {
        return -1;
    }
    for (uint32_t i = 0u; i < count; i++) {
        if (disks[i].read_only || disks[i].is_boot ||
            disks[i].block_size != MYDIPUT_SECTOR_SIZE ||
            disks[i].size_bytes < required_bytes ||
            !disk_has_gpt(disks[i].id)) {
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

static int resolve_disk_arg(const char* text, uint64_t offset, uint64_t bytes, uint32_t* out_disk_id) {
    if (!text || !out_disk_id || bytes == 0u || offset + bytes <= offset) {
        return -1;
    }
    if (mya_streq(text, "auto")) {
        return select_auto_image_disk(offset + bytes, out_disk_id);
    }
    return parse_u32_arg(text, out_disk_id);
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

static int posix_read_some(int32_t fd, uint8_t* data, uint32_t want, uint32_t* out_got) {
    uint32_t got = 0u;

    if (!out_got || mya_posix_read(fd, data, want, &got) != 0) {
        return -1;
    }
    *out_got = got;
    return 0;
}

static int file_read_at(int32_t fd, uint64_t offset, uint8_t* data, uint32_t size) {
    uint64_t next = 0u;
    uint32_t got = 0u;

    if (mya_posix_lseek(fd, (int64_t)offset, MYAOS_POSIX_SEEK_SET, &next) != 0 || next != offset ||
        mya_posix_read(fd, data, size, &got) != 0 || got != size) {
        return -1;
    }
    return 0;
}

static int source_size(const char* path, uint64_t* out_size) {
    int32_t fd = -1;
    myaos_posix_stat_t st;

    if (!path || !out_size) {
        return -1;
    }
    if (mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) {
        return -1;
    }
    if (mya_posix_fstat(fd, &st) != 0) {
        (void)mya_posix_close(fd);
        return -1;
    }
    (void)mya_posix_close(fd);
    *out_size = st.size;
    return st.size == 0u ? -1 : 0;
}

static int put_file_to_disk(uint32_t disk_id, uint64_t offset, const char* source, uint64_t* out_bytes) {
    int32_t fd = -1;
    uint64_t pos = 0u;
    uint64_t size = 0u;

    if (!source || !out_bytes || source_size(source, &size) != 0) {
        return -1;
    }
    if (mya_posix_open(source, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) {
        return -1;
    }
    while (pos < size) {
        uint32_t got = 0u;
        uint32_t want = MYDIPUT_COPY_CHUNK;
        if ((uint64_t)want > size - pos) {
            want = (uint32_t)(size - pos);
        }
        if (posix_read_some(fd, g_copy, want, &got) != 0 || got == 0u ||
            disk_write_exact(disk_id, offset + pos, g_copy, got) != 0) {
            (void)mya_posix_close(fd);
            return -1;
        }
        pos += (uint64_t)got;
    }
    (void)mya_posix_close(fd);
    if (mya_disk_sync(disk_id) != 0) {
        return -1;
    }
    *out_bytes = size;
    return 0;
}

static int put_file_to_file(const char* image, uint64_t offset, const char* source, uint64_t* out_bytes) {
    int32_t image_fd = -1;
    int32_t source_fd = -1;
    uint64_t pos = 0u;
    uint64_t size = 0u;
    uint64_t next = 0u;
    uint64_t next_progress = MYDIPUT_PROGRESS_BYTES;
    uint64_t start_ticks = mya_time_ticks();

    if (!image || !source || !out_bytes || source_size(source, &size) != 0) {
        return -1;
    }
    if (mya_posix_open(image, MYAOS_POSIX_O_RDWR, &image_fd) != 0 || image_fd < 0) {
        return -1;
    }
    if (mya_posix_open(source, MYAOS_POSIX_O_RDONLY, &source_fd) != 0 || source_fd < 0) {
        (void)mya_posix_close(image_fd);
        return -1;
    }
    if (mya_posix_lseek(image_fd, (int64_t)offset, MYAOS_POSIX_SEEK_SET, &next) != 0 || next != offset) {
        (void)mya_posix_close(source_fd);
        (void)mya_posix_close(image_fd);
        return -1;
    }
    while (pos < size) {
        uint32_t got = 0u;
        uint32_t want = MYDIPUT_COPY_CHUNK;
        if ((uint64_t)want > size - pos) {
            want = (uint32_t)(size - pos);
        }
        if (posix_read_some(source_fd, g_copy, want, &got) != 0 || got == 0u ||
            posix_write_exact(image_fd, g_copy, got) != 0) {
            (void)mya_posix_close(source_fd);
            (void)mya_posix_close(image_fd);
            return -1;
        }
        pos += (uint64_t)got;
        if (pos >= next_progress) {
            mya_puts("mydiput: file progress bytes=");
            put_size_u64(pos);
            mya_putln("");
            while (next_progress <= pos) {
                next_progress += MYDIPUT_PROGRESS_BYTES;
            }
        }
    }
    if (mya_posix_close(source_fd) != 0 || mya_posix_close(image_fd) != 0) {
        return -1;
    }
    mya_puts("mydiput: file copied ms=");
    {
        uint32_t freq = mya_time_freq();
        uint64_t elapsed = mya_time_ticks() - start_ticks;
        if (freq == 0u) {
            freq = 1u;
        }
        put_size_u64((elapsed * 1000u) / (uint64_t)freq);
    }
    mya_putln("");
    *out_bytes = size;
    return 0;
}

static int write_source_file(const char* path) {
    int32_t fd = -1;
    static const uint8_t payload[] = "MYA-DISKPUT-SMOKE\n";

    if (mya_posix_open(path, MYAOS_POSIX_O_WRONLY | MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC, &fd) != 0 || fd < 0) {
        return -1;
    }
    if (posix_write_exact(fd, payload, (uint32_t)(sizeof(payload) - 1u)) != 0 || mya_posix_close(fd) != 0) {
        return -1;
    }
    return 0;
}

static int run_disk(int argc, char** argv) {
    uint32_t disk_id;
    uint64_t offset;
    uint64_t bytes = 0u;
    uint64_t size = 0u;

    if (argc != 6 || !mya_streq(argv[5], "--force")) {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[3], &offset) != 0 ||
        source_size(argv[4], &size) != 0 ||
        resolve_disk_arg(argv[2], offset, size, &disk_id) != 0 ||
        put_file_to_disk(disk_id, offset, argv[4], &bytes) != 0) {
        mya_putln("mydiput: disk put failed");
        return 1;
    }
    mya_puts("mydiput: disk");
    mya_put_u32(disk_id);
    mya_puts(" put ok bytes=");
    put_size_u64(bytes);
    mya_putln("");
    return 0;
}

static int run_file(int argc, char** argv) {
    uint64_t offset;
    uint64_t bytes = 0u;

    if (argc != 6 || !mya_streq(argv[5], "--force")) {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[3], &offset) != 0 ||
        put_file_to_file(argv[2], offset, argv[4], &bytes) != 0) {
        mya_putln("mydiput: file put failed");
        return 1;
    }
    mya_puts("mydiput: file ");
    mya_puts(argv[2]);
    mya_puts(" put ok bytes=");
    put_size_u64(bytes);
    mya_putln("");
    return 0;
}

static int run_smoke(void) {
    uint32_t disk_id = MYAOS_INVALID_DISK_ID;
    int32_t fd = -1;
    uint64_t bytes = 0u;

    if (write_source_file("/tmp/mydiput-src.bin") != 0 ||
        mya_hotplug_ramdisk(MYDIPUT_SMOKE_BYTES, MYDIPUT_SECTOR_SIZE, &disk_id) != 0) {
        mya_putln("mydiput: smoke setup failed");
        return 1;
    }
    mem_zero(g_sector, MYDIPUT_SECTOR_SIZE);
    g_sector[0] = 'E';
    g_sector[1] = 'F';
    g_sector[2] = 'I';
    g_sector[3] = ' ';
    g_sector[4] = 'P';
    g_sector[5] = 'A';
    g_sector[6] = 'R';
    g_sector[7] = 'T';
    if (disk_write_exact(disk_id, MYDIPUT_SECTOR_SIZE, g_sector, MYDIPUT_SECTOR_SIZE) != 0 ||
        put_file_to_disk(disk_id, 4096u, "/tmp/mydiput-src.bin", &bytes) != 0 ||
        disk_read_exact(disk_id, 4096u, g_sector, 16u) != 0 ||
        !mem_eq(g_sector, (const uint8_t*)"MYA-DISKPUT-SM", 14u)) {
        mya_putln("mydiput: smoke disk failed");
        return 1;
    }
    if (mya_posix_open("/tmp/mydiput-img.bin", MYAOS_POSIX_O_RDWR | MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC, &fd) != 0 ||
        fd < 0 ||
        mya_posix_close(fd) != 0 ||
        put_file_to_file("/tmp/mydiput-img.bin", 4096u, "/tmp/mydiput-src.bin", &bytes) != 0 ||
        mya_posix_open("/tmp/mydiput-img.bin", MYAOS_POSIX_O_RDONLY, &fd) != 0 ||
        fd < 0 ||
        file_read_at(fd, 4096u, g_sector, 16u) != 0 ||
        !mem_eq(g_sector, (const uint8_t*)"MYA-DISKPUT-SM", 14u)) {
        if (fd >= 0) {
            (void)mya_posix_close(fd);
        }
        mya_putln("mydiput: smoke file failed");
        return 1;
    }
    (void)mya_posix_close(fd);
    mya_putln("mydiput: smoke ok");
    return 0;
}

int program_main(int argc, char** argv) {
    if (argc == 2 && mya_streq(argv[1], "smoke")) {
        return run_smoke();
    }
    if (argc >= 2 && mya_streq(argv[1], "disk")) {
        return run_disk(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "file")) {
        return run_file(argc, argv);
    }
    usage();
    return 1;
}
