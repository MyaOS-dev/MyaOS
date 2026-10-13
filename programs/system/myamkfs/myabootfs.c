#include "../lib/myaos.h"
#include <stdint.h>

static const uint8_t g_payload[] =
    "MYAFS1\n"
    "LABEL|MyaRoot\n"
    "NODE|D|/|\n"
    "NODE|D|/bin|\n"
    "NODE|D|/cmd|\n"
    "NODE|D|/home|\n"
    "NODE|D|/var|\n";

static void usage(void) {
    mya_putln("usage: myabootfs smoke");
    mya_putln("       myabootfs build PATH --force");
}

static int mem_eq(const uint8_t* a, const uint8_t* b, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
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

static int posix_read_exact(int32_t fd, uint8_t* data, uint32_t size) {
    uint32_t done = 0u;

    while (done < size) {
        uint32_t got = 0u;
        if (mya_posix_read(fd, data + done, size - done, &got) != 0 || got == 0u) {
            return -1;
        }
        done += got;
    }
    return 0;
}

static int file_read_at(int32_t fd, uint64_t offset, uint8_t* data, uint32_t size) {
    uint64_t next = 0u;

    if (mya_posix_lseek(fd, (int64_t)offset, MYAOS_POSIX_SEEK_SET, &next) != 0 || next != offset) {
        return -1;
    }
    return posix_read_exact(fd, data, size);
}

static int write_bootfs(const char* path) {
    int32_t fd = -1;
    uint32_t size = (uint32_t)(sizeof(g_payload) - 1u);

    if (!path) {
        return -1;
    }
    if (mya_posix_open(path, MYAOS_POSIX_O_WRONLY | MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC, &fd) != 0 || fd < 0) {
        return -1;
    }
    if (posix_write_exact(fd, g_payload, size) != 0 || mya_posix_close(fd) != 0) {
        return -1;
    }
    return 0;
}

static int run_build(int argc, char** argv) {
    if (argc != 4 || !mya_streq(argv[3], "--force")) {
        usage();
        return 1;
    }
    if (write_bootfs(argv[2]) != 0) {
        mya_putln("myabootfs: build failed");
        return 1;
    }
    mya_puts("myabootfs: build ");
    mya_puts(argv[2]);
    mya_puts(" ok bytes=");
    mya_put_u32((uint32_t)(sizeof(g_payload) - 1u));
    mya_putln("");
    return 0;
}

static int run_smoke(void) {
    int32_t fd = -1;
    uint8_t magic[8];

    if (write_bootfs("/tmp/myabootfs-smoke.img") != 0 ||
        mya_posix_open("/tmp/myabootfs-smoke.img", MYAOS_POSIX_O_RDONLY, &fd) != 0 ||
        fd < 0 ||
        file_read_at(fd, 0u, magic, 8u) != 0 ||
        !mem_eq(magic, (const uint8_t*)"MYAFS1", 6u)) {
        if (fd >= 0) {
            (void)mya_posix_close(fd);
        }
        mya_putln("myabootfs: smoke failed");
        return 1;
    }
    (void)mya_posix_close(fd);
    mya_putln("myabootfs: smoke ok");
    return 0;
}

int myamkfs_bootfs_main(int argc, char** argv) {
    if (argc == 2 && mya_streq(argv[1], "smoke")) {
        return run_smoke();
    }
    if (argc >= 2 && mya_streq(argv[1], "build")) {
        return run_build(argc, argv);
    }
    usage();
    return 1;
}
