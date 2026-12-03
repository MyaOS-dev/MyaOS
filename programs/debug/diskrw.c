#include "../lib/myaos.h"
#include <stdint.h>

#define DISKRW_TEST_SIZE (2u * 1024u * 1024u)
#define DISKRW_OFFSET 4093u

static int bytes_eq(const uint8_t* a, const uint8_t* b, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

int program_main(int argc, char** argv) {
    const uint8_t pattern[] = {
        'm', 'y', 'a', '-', 'd', 'i', 's', 'k',
        'i', 'o', '-', 'o', 'k', 0x5a, 0xa5, 0x00,
        0xff, 0x10, 0x20, 0x30, 0x40
    };
    uint8_t back[sizeof(pattern)];
    uint32_t disk_id = 0u;
    uint32_t count = 0u;
    uint32_t written = 0u;
    uint32_t read = 0u;
    myaos_disk_info_t disks[8];
    (void)argc;
    (void)argv;

    if (mya_hotplug_ramdisk(DISKRW_TEST_SIZE, 512u, &disk_id) != 0) {
        mya_putln("diskrw: hotplug failed");
        return 1;
    }

    if (mya_disk_list(disks, 8u, &count) != 0 || count == 0u) {
        mya_putln("diskrw: disk list failed");
        return 1;
    }

    if (mya_disk_write(disk_id, DISKRW_OFFSET, pattern, (uint32_t)sizeof(pattern), &written) != 0 ||
        written != (uint32_t)sizeof(pattern)) {
        mya_putln("diskrw: write failed");
        return 1;
    }

    for (uint32_t i = 0u; i < (uint32_t)sizeof(back); i++) {
        back[i] = 0u;
    }

    if (mya_disk_read(disk_id, DISKRW_OFFSET, back, (uint32_t)sizeof(back), &read) != 0 ||
        read != (uint32_t)sizeof(back)) {
        mya_putln("diskrw: read failed");
        return 1;
    }

    if (!bytes_eq(pattern, back, (uint32_t)sizeof(pattern))) {
        mya_putln("diskrw: verify failed");
        return 1;
    }

    if (mya_disk_sync(disk_id) != 0) {
        mya_putln("diskrw: sync failed");
        return 1;
    }

    mya_puts("diskrw: ok disk");
    mya_put_u32(disk_id);
    mya_puts("\n");
    mya_proc_exit(0);
    return 0;
}
