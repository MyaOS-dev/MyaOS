#include "../lib/myaos.h"
#include <stdint.h>

#define MYAGPT_SECTOR_SIZE 512u
#define MYAGPT_ENTRY_SIZE 128u
#define MYAGPT_ENTRY_COUNT 128u
#define MYAGPT_ARRAY_SECTORS 32u
#define MYAGPT_ARRAY_BYTES (MYAGPT_ENTRY_SIZE * MYAGPT_ENTRY_COUNT)
#define MYAGPT_HEADER_SIZE 92u
#define MYAGPT_SMOKE_SIZE (16ull * 1024ull * 1024ull)

static uint8_t g_sector[MYAGPT_SECTOR_SIZE];
static uint8_t g_partitions[MYAGPT_ARRAY_BYTES];

static void usage(void) {
    mya_putln("usage: myagpt smoke");
    mya_putln("       myagpt init DISK|auto EFI_START EFI_SECTORS ROOT_START ROOT_SECTORS --force");
    mya_putln("       myagpt file PATH IMAGE_BYTES EFI_START EFI_SECTORS ROOT_START ROOT_SECTORS --force");
}

static void mem_zero(uint8_t* data, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        data[i] = 0u;
    }
}

static void write_le16(uint8_t* data, uint16_t value) {
    data[0] = (uint8_t)(value & 0xffu);
    data[1] = (uint8_t)((value >> 8u) & 0xffu);
}

static void write_le32(uint8_t* data, uint32_t value) {
    data[0] = (uint8_t)(value & 0xffu);
    data[1] = (uint8_t)((value >> 8u) & 0xffu);
    data[2] = (uint8_t)((value >> 16u) & 0xffu);
    data[3] = (uint8_t)((value >> 24u) & 0xffu);
}

static void write_le64(uint8_t* data, uint64_t value) {
    for (uint32_t i = 0u; i < 8u; i++) {
        data[i] = (uint8_t)((value >> (i * 8u)) & 0xffu);
    }
}

static uint32_t read_le32(const uint8_t* data) {
    return (uint32_t)data[0] |
           ((uint32_t)data[1] << 8u) |
           ((uint32_t)data[2] << 16u) |
           ((uint32_t)data[3] << 24u);
}

static uint64_t read_le64(const uint8_t* data) {
    uint64_t value = 0u;
    for (uint32_t i = 0u; i < 8u; i++) {
        value |= ((uint64_t)data[i]) << (i * 8u);
    }
    return value;
}

static uint32_t crc32_bytes(const uint8_t* data, uint32_t size) {
    uint32_t crc = 0xffffffffu;

    for (uint32_t i = 0u; i < size; i++) {
        crc ^= (uint32_t)data[i];
        for (uint32_t bit = 0u; bit < 8u; bit++) {
            if (crc & 1u) {
                crc = (crc >> 1u) ^ 0xedb88320u;
            } else {
                crc >>= 1u;
            }
        }
    }

    return ~crc;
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

static int fs_name_is_unknown(const char* fs_name) {
    if (!fs_name || !fs_name[0]) {
        return 1;
    }
    return mya_streq(fs_name, "unknown");
}

static int disk_can_be_gpt_target(const myaos_disk_info_t* disk, uint64_t required_sectors) {
    if (!disk || disk->read_only || disk->is_boot || disk->block_size != MYAGPT_SECTOR_SIZE) {
        return 0;
    }
    if (!fs_name_is_unknown(disk->fs_name)) {
        return 0;
    }
    if (disk->size_bytes / (uint64_t)MYAGPT_SECTOR_SIZE < required_sectors) {
        return 0;
    }
    return 1;
}

static int select_auto_gpt_target(uint64_t required_sectors, uint32_t* out_disk_id) {
    myaos_disk_info_t disks[8];
    uint32_t count = 0u;
    uint32_t found = 0u;
    uint32_t best = MYAOS_INVALID_DISK_ID;

    if (!out_disk_id || mya_disk_list(disks, 8u, &count) != 0) {
        return -1;
    }
    for (uint32_t i = 0u; i < count; i++) {
        if (!disk_can_be_gpt_target(&disks[i], required_sectors)) {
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

static int resolve_disk_arg(const char* text, uint64_t required_sectors, uint32_t* out_disk_id) {
    if (!text || !out_disk_id) {
        return -1;
    }
    if (mya_streq(text, "auto")) {
        return select_auto_gpt_target(required_sectors, out_disk_id);
    }
    return parse_u32_arg(text, out_disk_id);
}

static int disk_write_exact(uint32_t disk_id, uint64_t lba, const uint8_t* data, uint32_t size) {
    uint32_t written = 0u;
    uint64_t offset = lba * (uint64_t)MYAGPT_SECTOR_SIZE;

    if (mya_disk_write(disk_id, offset, data, size, &written) != 0 || written != size) {
        return -1;
    }
    return 0;
}

static int disk_read_exact(uint32_t disk_id, uint64_t lba, uint8_t* data, uint32_t size) {
    uint32_t read = 0u;
    uint64_t offset = lba * (uint64_t)MYAGPT_SECTOR_SIZE;

    if (mya_disk_read(disk_id, offset, data, size, &read) != 0 || read != size) {
        return -1;
    }
    return 0;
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

static int file_write_at(int32_t fd, uint64_t offset, const uint8_t* data, uint32_t size) {
    uint64_t next = 0u;

    if (mya_posix_lseek(fd, (int64_t)offset, MYAOS_POSIX_SEEK_SET, &next) != 0 || next != offset) {
        return -1;
    }
    return posix_write_exact(fd, data, size);
}

static int file_write_lba(int32_t fd, uint64_t lba, const uint8_t* data) {
    return file_write_at(fd, lba * (uint64_t)MYAGPT_SECTOR_SIZE, data, MYAGPT_SECTOR_SIZE);
}

static int file_read_lba(int32_t fd, uint64_t lba, uint8_t* data) {
    return file_read_at(fd, lba * (uint64_t)MYAGPT_SECTOR_SIZE, data, MYAGPT_SECTOR_SIZE);
}

static void guid_efi_type(uint8_t* out) {
    out[0] = 0x28u; out[1] = 0x73u; out[2] = 0x2au; out[3] = 0xc1u;
    out[4] = 0x1fu; out[5] = 0xf8u; out[6] = 0xd2u; out[7] = 0x11u;
    out[8] = 0xbau; out[9] = 0x4bu; out[10] = 0x00u; out[11] = 0xa0u;
    out[12] = 0xc9u; out[13] = 0x3eu; out[14] = 0xc9u; out[15] = 0x3bu;
}

static void guid_linux_type(uint8_t* out) {
    out[0] = 0xafu; out[1] = 0x3du; out[2] = 0xc6u; out[3] = 0x0fu;
    out[4] = 0x83u; out[5] = 0x84u; out[6] = 0x72u; out[7] = 0x47u;
    out[8] = 0x8eu; out[9] = 0x79u; out[10] = 0x3du; out[11] = 0x69u;
    out[12] = 0xd8u; out[13] = 0x47u; out[14] = 0x7du; out[15] = 0xe4u;
}

static void guid_myaos(uint8_t* out, uint8_t id) {
    out[0] = 0x4fu; out[1] = 0x41u; out[2] = 0x59u; out[3] = 0x4du;
    out[4] = 0x00u; out[5] = 0x53u; out[6] = 0x01u; out[7] = id;
    out[8] = 0x80u; out[9] = 0x00u; out[10] = 0x00u; out[11] = 0x00u;
    out[12] = 0x00u; out[13] = 0x00u; out[14] = 0x00u; out[15] = id;
}

static void write_utf16_name(uint8_t* entry, const char* name) {
    uint32_t pos = 56u;

    for (uint32_t i = 0u; i < 36u; i++) {
        uint16_t ch = 0u;
        if (name && name[i]) {
            ch = (uint16_t)(uint8_t)name[i];
        }
        write_le16(entry + pos, ch);
        pos += 2u;
        if (ch == 0u) {
            break;
        }
    }
}

static void write_partition_entry(
    uint32_t index,
    uint8_t type_kind,
    uint64_t first_lba,
    uint64_t last_lba,
    const char* name
) {
    uint8_t* entry = g_partitions + index * MYAGPT_ENTRY_SIZE;

    mem_zero(entry, MYAGPT_ENTRY_SIZE);
    if (type_kind == 1u) {
        guid_efi_type(entry);
    } else {
        guid_linux_type(entry);
    }
    guid_myaos(entry + 16u, (uint8_t)(index + 1u));
    write_le64(entry + 32u, first_lba);
    write_le64(entry + 40u, last_lba);
    write_le64(entry + 48u, 0u);
    write_utf16_name(entry, name);
}

static void write_protective_mbr(uint64_t total_lbas) {
    uint32_t size = 0xffffffffu;

    mem_zero(g_sector, MYAGPT_SECTOR_SIZE);
    if (total_lbas > 1u && total_lbas - 1u < 0xffffffffull) {
        size = (uint32_t)(total_lbas - 1u);
    }
    g_sector[446u] = 0x00u;
    g_sector[447u] = 0xffu;
    g_sector[448u] = 0xffu;
    g_sector[449u] = 0xffu;
    g_sector[450u] = 0xeeu;
    g_sector[451u] = 0xffu;
    g_sector[452u] = 0xffu;
    g_sector[453u] = 0xffu;
    write_le32(g_sector + 454u, 1u);
    write_le32(g_sector + 458u, size);
    g_sector[510u] = 0x55u;
    g_sector[511u] = 0xaau;
}

static void write_header(
    uint64_t current_lba,
    uint64_t backup_lba,
    uint64_t first_usable,
    uint64_t last_usable,
    uint64_t entries_lba,
    uint32_t entries_crc
) {
    uint32_t header_crc;

    mem_zero(g_sector, MYAGPT_SECTOR_SIZE);
    g_sector[0] = 'E'; g_sector[1] = 'F'; g_sector[2] = 'I'; g_sector[3] = ' ';
    g_sector[4] = 'P'; g_sector[5] = 'A'; g_sector[6] = 'R'; g_sector[7] = 'T';
    write_le32(g_sector + 8u, 0x00010000u);
    write_le32(g_sector + 12u, MYAGPT_HEADER_SIZE);
    write_le32(g_sector + 16u, 0u);
    write_le32(g_sector + 20u, 0u);
    write_le64(g_sector + 24u, current_lba);
    write_le64(g_sector + 32u, backup_lba);
    write_le64(g_sector + 40u, first_usable);
    write_le64(g_sector + 48u, last_usable);
    guid_myaos(g_sector + 56u, 0x44u);
    write_le64(g_sector + 72u, entries_lba);
    write_le32(g_sector + 80u, MYAGPT_ENTRY_COUNT);
    write_le32(g_sector + 84u, MYAGPT_ENTRY_SIZE);
    write_le32(g_sector + 88u, entries_crc);
    header_crc = crc32_bytes(g_sector, MYAGPT_HEADER_SIZE);
    write_le32(g_sector + 16u, header_crc);
}

static int write_partition_array(uint32_t disk_id, uint64_t start_lba) {
    for (uint32_t i = 0u; i < MYAGPT_ARRAY_SECTORS; i++) {
        if (disk_write_exact(disk_id, start_lba + i, g_partitions + i * MYAGPT_SECTOR_SIZE, MYAGPT_SECTOR_SIZE) != 0) {
            return -1;
        }
    }
    return 0;
}

static int write_partition_array_file(int32_t fd, uint64_t start_lba) {
    for (uint32_t i = 0u; i < MYAGPT_ARRAY_SECTORS; i++) {
        if (file_write_lba(fd, start_lba + i, g_partitions + i * MYAGPT_SECTOR_SIZE) != 0) {
            return -1;
        }
    }
    return 0;
}

static int verify_header(uint32_t disk_id, uint64_t lba, uint32_t entries_crc) {
    uint32_t stored_crc;
    uint32_t calc_crc;

    if (disk_read_exact(disk_id, lba, g_sector, MYAGPT_SECTOR_SIZE) != 0) {
        return -1;
    }
    if (g_sector[0] != 'E' || g_sector[1] != 'F' || g_sector[2] != 'I' || g_sector[3] != ' ' ||
        g_sector[4] != 'P' || g_sector[5] != 'A' || g_sector[6] != 'R' || g_sector[7] != 'T') {
        return -1;
    }
    if (read_le32(g_sector + 12u) != MYAGPT_HEADER_SIZE ||
        read_le32(g_sector + 80u) != MYAGPT_ENTRY_COUNT ||
        read_le32(g_sector + 84u) != MYAGPT_ENTRY_SIZE ||
        read_le32(g_sector + 88u) != entries_crc) {
        return -1;
    }
    stored_crc = read_le32(g_sector + 16u);
    write_le32(g_sector + 16u, 0u);
    calc_crc = crc32_bytes(g_sector, MYAGPT_HEADER_SIZE);
    write_le32(g_sector + 16u, stored_crc);
    return stored_crc == calc_crc ? 0 : -1;
}

static int verify_header_file(int32_t fd, uint64_t lba, uint32_t entries_crc) {
    uint32_t stored_crc;
    uint32_t calc_crc;

    if (file_read_lba(fd, lba, g_sector) != 0) {
        return -1;
    }
    if (g_sector[0] != 'E' || g_sector[1] != 'F' || g_sector[2] != 'I' || g_sector[3] != ' ' ||
        g_sector[4] != 'P' || g_sector[5] != 'A' || g_sector[6] != 'R' || g_sector[7] != 'T') {
        return -1;
    }
    if (read_le32(g_sector + 12u) != MYAGPT_HEADER_SIZE ||
        read_le32(g_sector + 80u) != MYAGPT_ENTRY_COUNT ||
        read_le32(g_sector + 84u) != MYAGPT_ENTRY_SIZE ||
        read_le32(g_sector + 88u) != entries_crc) {
        return -1;
    }
    stored_crc = read_le32(g_sector + 16u);
    write_le32(g_sector + 16u, 0u);
    calc_crc = crc32_bytes(g_sector, MYAGPT_HEADER_SIZE);
    write_le32(g_sector + 16u, stored_crc);
    return stored_crc == calc_crc ? 0 : -1;
}

static int verify_layout(uint32_t disk_id, uint64_t backup_header_lba, uint32_t entries_crc) {
    uint32_t primary_crc;

    for (uint32_t i = 0u; i < MYAGPT_ARRAY_SECTORS; i++) {
        if (disk_read_exact(disk_id, 2ull + i, g_partitions + i * MYAGPT_SECTOR_SIZE, MYAGPT_SECTOR_SIZE) != 0) {
            return -1;
        }
    }
    primary_crc = crc32_bytes(g_partitions, MYAGPT_ARRAY_BYTES);
    if (primary_crc != entries_crc) {
        return -1;
    }
    if (read_le64(g_partitions + 32u) == 0u || read_le64(g_partitions + MYAGPT_ENTRY_SIZE + 32u) == 0u) {
        return -1;
    }
    if (verify_header(disk_id, 1u, entries_crc) != 0 ||
        verify_header(disk_id, backup_header_lba, entries_crc) != 0) {
        return -1;
    }
    return 0;
}

static int verify_layout_file(int32_t fd, uint64_t backup_header_lba, uint32_t entries_crc) {
    uint32_t primary_crc;

    for (uint32_t i = 0u; i < MYAGPT_ARRAY_SECTORS; i++) {
        if (file_read_lba(fd, 2ull + i, g_partitions + i * MYAGPT_SECTOR_SIZE) != 0) {
            return -1;
        }
    }
    primary_crc = crc32_bytes(g_partitions, MYAGPT_ARRAY_BYTES);
    if (primary_crc != entries_crc) {
        return -1;
    }
    if (read_le64(g_partitions + 32u) == 0u || read_le64(g_partitions + MYAGPT_ENTRY_SIZE + 32u) == 0u) {
        return -1;
    }
    if (verify_header_file(fd, 1u, entries_crc) != 0 ||
        verify_header_file(fd, backup_header_lba, entries_crc) != 0) {
        return -1;
    }
    return 0;
}

static int write_gpt_layout(
    uint32_t disk_id,
    uint64_t efi_start,
    uint64_t efi_count,
    uint64_t root_start,
    uint64_t root_count
) {
    myaos_disk_info_t info;
    uint64_t total_lbas;
    uint64_t last_lba;
    uint64_t first_usable;
    uint64_t last_usable;
    uint64_t backup_entries_lba;
    uint64_t efi_last;
    uint64_t root_last;
    uint32_t entries_crc;

    if (disk_info_for_id(disk_id, &info) != 0 || info.block_size != MYAGPT_SECTOR_SIZE || info.read_only) {
        return -1;
    }
    total_lbas = info.size_bytes / (uint64_t)MYAGPT_SECTOR_SIZE;
    if (total_lbas < 4096u) {
        return -1;
    }
    last_lba = total_lbas - 1u;
    first_usable = 2u + MYAGPT_ARRAY_SECTORS;
    if (last_lba <= MYAGPT_ARRAY_SECTORS + 1u) {
        return -1;
    }
    last_usable = last_lba - MYAGPT_ARRAY_SECTORS - 1u;
    backup_entries_lba = last_lba - MYAGPT_ARRAY_SECTORS;
    if (efi_count == 0u || root_count == 0u ||
        efi_start + efi_count <= efi_start ||
        root_start + root_count <= root_start) {
        return -1;
    }
    efi_last = efi_start + efi_count - 1u;
    root_last = root_start + root_count - 1u;
    if (efi_start < first_usable || root_start < first_usable ||
        efi_last > last_usable || root_last > last_usable ||
        !(efi_last < root_start || root_last < efi_start)) {
        return -1;
    }

    mem_zero(g_partitions, MYAGPT_ARRAY_BYTES);
    write_partition_entry(0u, 1u, efi_start, efi_last, "MYAOS_EFI");
    write_partition_entry(1u, 2u, root_start, root_last, "MYAOS_ROOT");
    entries_crc = crc32_bytes(g_partitions, MYAGPT_ARRAY_BYTES);

    write_protective_mbr(total_lbas);
    if (disk_write_exact(disk_id, 0u, g_sector, MYAGPT_SECTOR_SIZE) != 0 ||
        write_partition_array(disk_id, 2u) != 0 ||
        write_partition_array(disk_id, backup_entries_lba) != 0) {
        return -1;
    }

    write_header(1u, last_lba, first_usable, last_usable, 2u, entries_crc);
    if (disk_write_exact(disk_id, 1u, g_sector, MYAGPT_SECTOR_SIZE) != 0) {
        return -1;
    }
    write_header(last_lba, 1u, first_usable, last_usable, backup_entries_lba, entries_crc);
    if (disk_write_exact(disk_id, last_lba, g_sector, MYAGPT_SECTOR_SIZE) != 0 ||
        mya_disk_sync(disk_id) != 0) {
        return -1;
    }

    return verify_layout(disk_id, last_lba, entries_crc);
}

static int write_gpt_layout_file(
    int32_t fd,
    uint64_t image_bytes,
    uint64_t efi_start,
    uint64_t efi_count,
    uint64_t root_start,
    uint64_t root_count
) {
    uint64_t total_lbas;
    uint64_t last_lba;
    uint64_t first_usable;
    uint64_t last_usable;
    uint64_t backup_entries_lba;
    uint64_t efi_last;
    uint64_t root_last;
    uint32_t entries_crc;

    if (fd < 0 || image_bytes % (uint64_t)MYAGPT_SECTOR_SIZE != 0u) {
        return -1;
    }
    total_lbas = image_bytes / (uint64_t)MYAGPT_SECTOR_SIZE;
    if (total_lbas < 4096u) {
        return -1;
    }
    last_lba = total_lbas - 1u;
    first_usable = 2u + MYAGPT_ARRAY_SECTORS;
    if (last_lba <= MYAGPT_ARRAY_SECTORS + 1u) {
        return -1;
    }
    last_usable = last_lba - MYAGPT_ARRAY_SECTORS - 1u;
    backup_entries_lba = last_lba - MYAGPT_ARRAY_SECTORS;
    if (efi_count == 0u || root_count == 0u ||
        efi_start + efi_count <= efi_start ||
        root_start + root_count <= root_start) {
        return -1;
    }
    efi_last = efi_start + efi_count - 1u;
    root_last = root_start + root_count - 1u;
    if (efi_start < first_usable || root_start < first_usable ||
        efi_last > last_usable || root_last > last_usable ||
        !(efi_last < root_start || root_last < efi_start)) {
        return -1;
    }

    mem_zero(g_partitions, MYAGPT_ARRAY_BYTES);
    write_partition_entry(0u, 1u, efi_start, efi_last, "MYAOS_EFI");
    write_partition_entry(1u, 2u, root_start, root_last, "MYAOS_ROOT");
    entries_crc = crc32_bytes(g_partitions, MYAGPT_ARRAY_BYTES);

    write_protective_mbr(total_lbas);
    if (file_write_lba(fd, 0u, g_sector) != 0 ||
        write_partition_array_file(fd, 2u) != 0 ||
        write_partition_array_file(fd, backup_entries_lba) != 0) {
        return -1;
    }

    write_header(1u, last_lba, first_usable, last_usable, 2u, entries_crc);
    if (file_write_lba(fd, 1u, g_sector) != 0) {
        return -1;
    }
    write_header(last_lba, 1u, first_usable, last_usable, backup_entries_lba, entries_crc);
    if (file_write_lba(fd, last_lba, g_sector) != 0) {
        return -1;
    }

    return verify_layout_file(fd, last_lba, entries_crc);
}

static int run_init(int argc, char** argv) {
    uint32_t disk_id;
    uint64_t efi_start;
    uint64_t efi_count;
    uint64_t root_start;
    uint64_t root_count;
    uint64_t required_sectors;

    if (argc != 8 || !mya_streq(argv[7], "--force")) {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[3], &efi_start) != 0 ||
        parse_u64_arg(argv[4], &efi_count) != 0 ||
        parse_u64_arg(argv[5], &root_start) != 0 ||
        parse_u64_arg(argv[6], &root_count) != 0 ||
        root_start + root_count <= root_start) {
        mya_putln("myagpt: bad arguments");
        return 1;
    }
    required_sectors = root_start + root_count + MYAGPT_ARRAY_SECTORS + 1u;
    if (resolve_disk_arg(argv[2], required_sectors, &disk_id) != 0) {
        mya_putln("myagpt: target disk not found");
        return 1;
    }
    if (write_gpt_layout(disk_id, efi_start, efi_count, root_start, root_count) != 0) {
        mya_putln("myagpt: init failed");
        return 1;
    }
    mya_puts("myagpt: wrote disk");
    mya_put_u32(disk_id);
    mya_putln(" ok");
    return 0;
}

static int run_file(int argc, char** argv) {
    int32_t fd = -1;
    uint64_t image_bytes;
    uint64_t efi_start;
    uint64_t efi_count;
    uint64_t root_start;
    uint64_t root_count;

    if (argc != 9 || !mya_streq(argv[8], "--force")) {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[3], &image_bytes) != 0 ||
        parse_u64_arg(argv[4], &efi_start) != 0 ||
        parse_u64_arg(argv[5], &efi_count) != 0 ||
        parse_u64_arg(argv[6], &root_start) != 0 ||
        parse_u64_arg(argv[7], &root_count) != 0 ||
        image_bytes == 0u) {
        mya_putln("myagpt: bad arguments");
        return 1;
    }
    if (mya_posix_open(argv[2], MYAOS_POSIX_O_RDWR | MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC, &fd) != 0 || fd < 0) {
        mya_putln("myagpt: file open failed");
        return 1;
    }
    if (write_gpt_layout_file(fd, image_bytes, efi_start, efi_count, root_start, root_count) != 0) {
        (void)mya_posix_close(fd);
        mya_putln("myagpt: file init failed");
        return 1;
    }
    if (mya_posix_close(fd) != 0) {
        mya_putln("myagpt: file close failed");
        return 1;
    }
    mya_puts("myagpt: wrote file ");
    mya_puts(argv[2]);
    mya_putln(" ok");
    return 0;
}

static int run_smoke(void) {
    uint32_t disk_id = MYAOS_INVALID_DISK_ID;

    if (mya_hotplug_ramdisk(MYAGPT_SMOKE_SIZE, MYAGPT_SECTOR_SIZE, &disk_id) != 0) {
        mya_putln("myagpt: smoke hotplug failed");
        return 1;
    }
    if (write_gpt_layout(disk_id, 2048u, 4096u, 6144u, 8192u) != 0) {
        mya_putln("myagpt: smoke gpt failed");
        return 1;
    }
    mya_puts("myagpt: smoke disk");
    mya_put_u32(disk_id);
    mya_putln(" ok");
    return 0;
}

int program_main(int argc, char** argv) {
    if (argc == 2 && mya_streq(argv[1], "smoke")) {
        return run_smoke();
    }
    if (argc >= 2 && mya_streq(argv[1], "init")) {
        return run_init(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "file")) {
        return run_file(argc, argv);
    }
    usage();
    return 1;
}
