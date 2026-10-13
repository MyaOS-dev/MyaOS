#include "../lib/myaos.h"
#include <stdint.h>

#define MYAISO_SECTOR 2048u
#define MYAISO_FAT_SECTOR 512u
#define MYAISO_COPY_CHUNK 32768u
#define MYAISO_ROOT_TMP "/tmp/myaiso_esp.img"
#define MYAISO_EFI_SECTORS 8192u
#define MYAISO_SMOKE_EFI_SECTORS 4096u
#define MYAISO_FAT_RESERVED 1u
#define MYAISO_FAT_COUNT 2u
#define MYAISO_FAT_ROOT_ENTRIES 512u
#define MYAISO_FAT_ROOT_SECTORS 32u
#define MYAISO_FAT_SECTORS 64u
#define MYAISO_FAT_SPC 4u
#define MYAISO_ROOT_DIR_LBA 21u
#define MYAISO_BOOT_CATALOG_LBA 22u
#define MYAISO_LEGACY_LBA 23u
#define MYAISO_ESP_LBA 24u
#define MYAISO_WALK_MAX 256u
#define MYAISO_WALK_DEPTH 32u

typedef struct {
    int32_t fd;
    uint64_t pos;
    uint32_t fill;
} myaiso_writer_t;

static uint8_t g_sector[MYAISO_SECTOR];
static uint8_t g_copy[MYAISO_COPY_CHUNK];

static void usage(void) {
    mya_putln("usage: myaiso smoke");
    mya_putln("       myaiso cd PATH --force");
    mya_putln("       myaiso cd PATH SOURCE OVERLAY_BIN BOOT KERNEL --force");
    mya_putln("       myaiso verify PATH");
}

static void mem_zero(uint8_t* data, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        data[i] = 0u;
    }
}

static void mem_copy(uint8_t* dst, const uint8_t* src, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        dst[i] = src[i];
    }
}

static int mem_eq(const uint8_t* a, const uint8_t* b, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

static void write_le16(uint8_t* data, uint16_t value) {
    data[0] = (uint8_t)(value & 0xffu);
    data[1] = (uint8_t)((value >> 8u) & 0xffu);
}

static void write_be16(uint8_t* data, uint16_t value) {
    data[0] = (uint8_t)((value >> 8u) & 0xffu);
    data[1] = (uint8_t)(value & 0xffu);
}

static void write_le32(uint8_t* data, uint32_t value) {
    data[0] = (uint8_t)(value & 0xffu);
    data[1] = (uint8_t)((value >> 8u) & 0xffu);
    data[2] = (uint8_t)((value >> 16u) & 0xffu);
    data[3] = (uint8_t)((value >> 24u) & 0xffu);
}

static void write_be32(uint8_t* data, uint32_t value) {
    data[0] = (uint8_t)((value >> 24u) & 0xffu);
    data[1] = (uint8_t)((value >> 16u) & 0xffu);
    data[2] = (uint8_t)((value >> 8u) & 0xffu);
    data[3] = (uint8_t)(value & 0xffu);
}

static void write_both16(uint8_t* data, uint16_t value) {
    write_le16(data, value);
    write_be16(data + 2u, value);
}

static void write_both32(uint8_t* data, uint32_t value) {
    write_le32(data, value);
    write_be32(data + 4u, value);
}

static uint32_t div_round_up_u64(uint64_t value, uint32_t div) {
    return (uint32_t)((value + (uint64_t)div - 1u) / (uint64_t)div);
}

static char hex_digit(uint8_t value) {
    value &= 0x0fu;
    if (value < 10u) {
        return (char)('0' + value);
    }
    return (char)('a' + (value - 10u));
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

static int file_seek(int32_t fd, uint64_t offset) {
    uint64_t next = 0u;
    if (mya_posix_lseek(fd, (int64_t)offset, MYAOS_POSIX_SEEK_SET, &next) != 0 || next != offset) {
        return -1;
    }
    return 0;
}

static int file_write_at(int32_t fd, uint64_t offset, const uint8_t* data, uint32_t size) {
    if (file_seek(fd, offset) != 0) {
        return -1;
    }
    return posix_write_exact(fd, data, size);
}

static int file_read_at(int32_t fd, uint64_t offset, uint8_t* data, uint32_t size) {
    if (file_seek(fd, offset) != 0) {
        return -1;
    }
    return posix_read_exact(fd, data, size);
}

static int file_stat_path(const char* path, myaos_posix_stat_t* out) {
    int32_t fd = -1;
    int rc = -1;

    if (!path || !out || mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) {
        return -1;
    }
    if (mya_posix_fstat(fd, out) == 0) {
        rc = 0;
    }
    (void)mya_posix_close(fd);
    return rc;
}

static int path_readable(const char* path) {
    int32_t fd = -1;

    if (!path || mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) {
        return 0;
    }
    (void)mya_posix_close(fd);
    return 1;
}

static int file_zero_range(int32_t fd, uint64_t bytes) {
    uint64_t offset = 0u;

    mem_zero(g_copy, sizeof(g_copy));
    if (file_seek(fd, 0u) != 0) {
        return -1;
    }
    while (offset < bytes) {
        uint32_t chunk = sizeof(g_copy);
        if ((uint64_t)chunk > bytes - offset) {
            chunk = (uint32_t)(bytes - offset);
        }
        if (posix_write_exact(fd, g_copy, chunk) != 0) {
            return -1;
        }
        offset += (uint64_t)chunk;
    }
    return 0;
}

static const char* choose_bootloader_path(void) {
    if (path_readable("/boot/EFI/BOOT/BOOTX64.EFI")) {
        return "/boot/EFI/BOOT/BOOTX64.EFI";
    }
    if (path_readable("/EFI/BOOT/BOOTX64.EFI")) {
        return "/EFI/BOOT/BOOTX64.EFI";
    }
    return (const char*)0;
}

static const char* choose_kernel_path(void) {
    if (path_readable("/boot/kernel.elf")) {
        return "/boot/kernel.elf";
    }
    if (path_readable("/boot/KERNEL.ELF")) {
        return "/boot/KERNEL.ELF";
    }
    if (path_readable("/kernel.elf")) {
        return "/kernel.elf";
    }
    if (path_readable("/KERNEL.ELF")) {
        return "/KERNEL.ELF";
    }
    return (const char*)0;
}

static int join_path(const char* base, const char* name, char* out, uint32_t out_size) {
    uint32_t pos = 0u;

    if (!base || !name || !out || out_size == 0u) {
        return -1;
    }
    for (uint32_t i = 0u; base[i]; i++) {
        if (pos + 1u >= out_size) {
            return -1;
        }
        out[pos++] = base[i];
    }
    if (pos == 0u) {
        return -1;
    }
    if (pos > 1u && out[pos - 1u] != '/') {
        if (pos + 1u >= out_size) {
            return -1;
        }
        out[pos++] = '/';
    }
    for (uint32_t i = 0u; name[i]; i++) {
        if (pos + 1u >= out_size) {
            return -1;
        }
        out[pos++] = name[i];
    }
    out[pos] = '\0';
    return 0;
}

static int skip_root_child(const char* name, uint8_t type) {
    if (!name || !name[0]) {
        return 1;
    }
    if (mya_streq(name, ".") || mya_streq(name, "..")) {
        return 1;
    }
    if (type == MYAOS_NODE_MOUNT) {
        return 1;
    }
    if (mya_streq(name, "boot") || mya_streq(name, "sys") ||
        mya_streq(name, "tmp") || mya_streq(name, "ram") ||
        mya_streq(name, "run") || mya_streq(name, "mya") ||
        mya_streq(name, "out")) {
        return 1;
    }
    return 0;
}

static int text_starts_with(const char* text, const char* prefix) {
    uint32_t i = 0u;

    if (!text || !prefix) {
        return 0;
    }
    while (prefix[i]) {
        if (text[i] != prefix[i]) {
            return 0;
        }
        i++;
    }
    return 1;
}

static int text_has_char(const char* text, char needle) {
    if (!text) {
        return 0;
    }
    for (uint32_t i = 0u; text[i]; i++) {
        if (text[i] == needle) {
            return 1;
        }
    }
    return 0;
}

static void writer_init(myaiso_writer_t* writer, int32_t fd) {
    writer->fd = fd;
    writer->pos = 0u;
    writer->fill = 0u;
}

static int writer_flush(myaiso_writer_t* writer) {
    if (!writer) {
        return -1;
    }
    if (writer->fill == 0u) {
        return 0;
    }
    if (posix_write_exact(writer->fd, g_copy, writer->fill) != 0) {
        return -1;
    }
    writer->pos += (uint64_t)writer->fill;
    writer->fill = 0u;
    return 0;
}

static int writer_put_char(myaiso_writer_t* writer, char ch) {
    if (!writer) {
        return -1;
    }
    if (writer->fill >= MYAISO_COPY_CHUNK && writer_flush(writer) != 0) {
        return -1;
    }
    g_copy[writer->fill++] = (uint8_t)ch;
    return 0;
}

static int writer_put_text(myaiso_writer_t* writer, const char* text) {
    if (!writer || !text) {
        return -1;
    }
    for (uint32_t i = 0u; text[i]; i++) {
        if (writer_put_char(writer, text[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

static int writer_put_hex(myaiso_writer_t* writer, const uint8_t* data, uint32_t size) {
    if (!writer || (size != 0u && !data)) {
        return -1;
    }
    for (uint32_t i = 0u; i < size; i++) {
        uint8_t b = data[i];
        if (writer->fill + 2u > MYAISO_COPY_CHUNK && writer_flush(writer) != 0) {
            return -1;
        }
        g_copy[writer->fill++] = (uint8_t)hex_digit((uint8_t)(b >> 4u));
        g_copy[writer->fill++] = (uint8_t)hex_digit(b);
    }
    return 0;
}

static int serialize_dir_node(myaiso_writer_t* writer, const char* path) {
    return writer_put_text(writer, "NODE|D|") == 0 &&
           writer_put_text(writer, path) == 0 &&
           writer_put_text(writer, "|\n") == 0 ? 0 : -1;
}

static int serialize_file_node(
    myaiso_writer_t* writer,
    const char* source_path,
    const char* image_path,
    const char* overlay_bin
) {
    int32_t fd = -1;
    myaos_posix_stat_t st;
    uint64_t remaining;
    char overlay_path[MYAOS_PATH_MAX];
    int overlay_opened = 0;

    if (!writer || !source_path || !image_path) {
        return -1;
    }
    if (overlay_bin && text_starts_with(image_path, "/bin/") &&
        !text_has_char(image_path + 5u, '/') &&
        join_path(overlay_bin, image_path + 5u, overlay_path, sizeof(overlay_path)) == 0 &&
        mya_posix_open(overlay_path, MYAOS_POSIX_O_RDONLY, &fd) == 0 && fd >= 0) {
        overlay_opened = 1;
    }
    if (!overlay_opened && (mya_posix_open(source_path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0)) {
        return -1;
    }
    if (mya_posix_fstat(fd, &st) != 0) {
        (void)mya_posix_close(fd);
        return -1;
    }
    if (writer_put_text(writer, "NODE|F|") != 0 ||
        writer_put_text(writer, image_path) != 0 ||
        writer_put_char(writer, '|') != 0) {
        (void)mya_posix_close(fd);
        return -1;
    }
    remaining = st.size;
    while (remaining > 0u) {
        uint32_t got = 0u;
        uint32_t want = sizeof(g_sector);
        if ((uint64_t)want > remaining) {
            want = (uint32_t)remaining;
        }
        if (mya_posix_read(fd, g_sector, want, &got) != 0 || got == 0u) {
            (void)mya_posix_close(fd);
            return -1;
        }
        if (writer_put_hex(writer, g_sector, got) != 0) {
            (void)mya_posix_close(fd);
            return -1;
        }
        remaining -= (uint64_t)got;
    }
    (void)mya_posix_close(fd);
    return writer_put_char(writer, '\n');
}

static int serialize_tree(
    myaiso_writer_t* writer,
    const char* source_path,
    const char* image_path,
    const char* overlay_bin,
    uint32_t depth
) {
    myaos_dirent_t entries[MYAISO_WALK_MAX];
    uint32_t count = 0u;

    if (!writer || !source_path || !image_path || depth == 0u) {
        return -1;
    }
    if (serialize_dir_node(writer, image_path) != 0) {
        return -1;
    }
    if (mya_fs_list(source_path, entries, MYAISO_WALK_MAX, &count) != 0) {
        return -1;
    }
    if (count >= MYAISO_WALK_MAX) {
        mya_putln("myaiso: root image directory too large");
        return -1;
    }
    for (uint32_t i = 0u; i < count; i++) {
        char source_child[MYAOS_PATH_MAX];
        char image_child[MYAOS_PATH_MAX];

        if (mya_streq(image_path, "/") && skip_root_child(entries[i].name, entries[i].type)) {
            continue;
        }
        if (mya_streq(entries[i].name, ".") || mya_streq(entries[i].name, "..") ||
            entries[i].type == MYAOS_NODE_MOUNT) {
            continue;
        }
        if (join_path(source_path, entries[i].name, source_child, sizeof(source_child)) != 0 ||
            join_path(image_path, entries[i].name, image_child, sizeof(image_child)) != 0) {
            return -1;
        }
        if (entries[i].type == MYAOS_NODE_DIR) {
            if (serialize_tree(writer, source_child, image_child, overlay_bin, depth - 1u) != 0) {
                return -1;
            }
        } else if (entries[i].type == MYAOS_NODE_FILE) {
            if (serialize_file_node(writer, source_child, image_child, overlay_bin) != 0) {
                mya_puts("myaiso: root image failed at ");
                mya_putln(image_child);
                return -1;
            }
        }
    }
    return 0;
}

static int write_root_image_file(
    const char* path,
    const char* source_dir,
    const char* overlay_bin,
    uint8_t smoke,
    uint64_t* out_size
) {
    int32_t fd = -1;
    myaiso_writer_t writer;
    int rc = -1;

    if (!path || !source_dir || !out_size ||
        mya_posix_open(path, MYAOS_POSIX_O_WRONLY | MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC, &fd) != 0 ||
        fd < 0) {
        return -1;
    }
    writer_init(&writer, fd);
    if (writer_put_text(&writer, "MYAFS1\n") != 0 ||
        writer_put_text(&writer, "LABEL|MyaRoot\n") != 0) {
        rc = -1;
    } else if (smoke) {
        rc = writer_put_text(&writer, "NODE|D|/|\nNODE|D|/bin|\nNODE|D|/home|\n") == 0 ? 0 : -1;
    } else {
        rc = serialize_tree(&writer, source_dir, "/", overlay_bin, MYAISO_WALK_DEPTH);
    }
    if (rc == 0 && writer_put_char(&writer, '\0') == 0 && writer_flush(&writer) == 0) {
        *out_size = writer.pos;
        rc = 0;
    } else {
        rc = -1;
    }
    if (mya_posix_close(fd) != 0 && rc == 0) {
        rc = -1;
    }
    return rc;
}

static uint8_t iso_record(
    uint8_t* out,
    uint32_t extent_lba,
    uint32_t size,
    uint8_t flags,
    const uint8_t* name,
    uint8_t name_len
) {
    uint8_t len = (uint8_t)(33u + name_len + ((name_len & 1u) == 0u ? 1u : 0u));

    mem_zero(out, len);
    out[0] = len;
    write_both32(out + 2u, extent_lba);
    write_both32(out + 10u, size);
    out[18] = 126u;
    out[19] = 1u;
    out[20] = 1u;
    out[21] = 0u;
    out[22] = 0u;
    out[23] = 0u;
    out[24] = 0u;
    out[25] = flags;
    write_both16(out + 28u, 1u);
    out[32] = name_len;
    mem_copy(out + 33u, name, name_len);
    return len;
}

static void iso_text(uint8_t* out, uint32_t size, const char* text) {
    uint32_t i = 0u;

    for (i = 0u; i < size; i++) {
        out[i] = ' ';
    }
    for (i = 0u; i < size && text && text[i]; i++) {
        out[i] = (uint8_t)text[i];
    }
}

static int write_boot_record(int32_t fd) {
    mem_zero(g_sector, sizeof(g_sector));
    g_sector[0] = 0u;
    mem_copy(g_sector + 1u, (const uint8_t*)"CD001", 5u);
    g_sector[6] = 1u;
    mem_copy(g_sector + 7u, (const uint8_t*)"EL TORITO SPECIFICATION", 23u);
    write_le32(g_sector + 71u, MYAISO_BOOT_CATALOG_LBA);
    return file_write_at(fd, 16ull * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR);
}

static int write_pvd(int32_t fd, uint32_t total_sectors) {
    uint8_t root_name = 0u;

    mem_zero(g_sector, sizeof(g_sector));
    g_sector[0] = 1u;
    mem_copy(g_sector + 1u, (const uint8_t*)"CD001", 5u);
    g_sector[6] = 1u;
    iso_text(g_sector + 8u, 32u, "MYAOS");
    iso_text(g_sector + 40u, 32u, "MYAOS");
    write_both32(g_sector + 80u, total_sectors);
    write_both16(g_sector + 120u, 1u);
    write_both16(g_sector + 124u, 1u);
    write_both16(g_sector + 128u, MYAISO_SECTOR);
    write_both32(g_sector + 132u, 10u);
    write_le32(g_sector + 140u, 19u);
    write_le32(g_sector + 144u, 0u);
    write_be32(g_sector + 148u, 20u);
    write_be32(g_sector + 152u, 0u);
    (void)iso_record(g_sector + 156u, MYAISO_ROOT_DIR_LBA, MYAISO_SECTOR, 2u, &root_name, 1u);
    iso_text(g_sector + 190u, 128u, "MYAOS");
    g_sector[881] = 1u;
    return file_write_at(fd, 17ull * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR);
}

static int write_terminator(int32_t fd) {
    mem_zero(g_sector, sizeof(g_sector));
    g_sector[0] = 255u;
    mem_copy(g_sector + 1u, (const uint8_t*)"CD001", 5u);
    g_sector[6] = 1u;
    return file_write_at(fd, 18ull * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR);
}

static int write_path_tables(int32_t fd) {
    mem_zero(g_sector, sizeof(g_sector));
    g_sector[0] = 1u;
    g_sector[1] = 0u;
    write_le32(g_sector + 2u, MYAISO_ROOT_DIR_LBA);
    write_le16(g_sector + 6u, 1u);
    g_sector[8] = 0u;
    if (file_write_at(fd, 19ull * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR) != 0) {
        return -1;
    }
    mem_zero(g_sector, sizeof(g_sector));
    g_sector[0] = 1u;
    g_sector[1] = 0u;
    write_be32(g_sector + 2u, MYAISO_ROOT_DIR_LBA);
    write_be16(g_sector + 6u, 1u);
    g_sector[8] = 0u;
    return file_write_at(fd, 20ull * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR);
}

static int write_root_dir(
    int32_t fd,
    uint32_t esp_lba,
    uint32_t esp_size,
    uint32_t efi_lba,
    uint32_t efi_size
) {
    uint32_t pos = 0u;
    uint8_t dot = 0u;
    uint8_t dotdot = 1u;
    const uint8_t esp_name[] = "ESP.IMG;1";
    const uint8_t efi_name[] = "EFI.IMG;1";
    const uint8_t cat_name[] = "BOOT.CAT;1";
    const uint8_t legacy_name[] = "LEGACY.BIN;1";

    mem_zero(g_sector, sizeof(g_sector));
    pos += iso_record(g_sector + pos, MYAISO_ROOT_DIR_LBA, MYAISO_SECTOR, 2u, &dot, 1u);
    pos += iso_record(g_sector + pos, MYAISO_ROOT_DIR_LBA, MYAISO_SECTOR, 2u, &dotdot, 1u);
    pos += iso_record(g_sector + pos, esp_lba, esp_size, 0u, esp_name, (uint8_t)(sizeof(esp_name) - 1u));
    pos += iso_record(g_sector + pos, efi_lba, efi_size, 0u, efi_name, (uint8_t)(sizeof(efi_name) - 1u));
    pos += iso_record(g_sector + pos, MYAISO_BOOT_CATALOG_LBA, MYAISO_SECTOR, 0u, cat_name, (uint8_t)(sizeof(cat_name) - 1u));
    pos += iso_record(g_sector + pos, MYAISO_LEGACY_LBA, MYAISO_SECTOR, 0u, legacy_name, (uint8_t)(sizeof(legacy_name) - 1u));
    (void)pos;
    return file_write_at(fd, MYAISO_ROOT_DIR_LBA * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR);
}

static int write_boot_catalog(int32_t fd, uint32_t efi_lba, uint32_t efi_size) {
    uint32_t efi_load_sectors = (efi_size + 511u) / 512u;
    uint32_t sum = 0u;

    if (efi_load_sectors > 0xffffu) {
        efi_load_sectors = 0xffffu;
    }
    mem_zero(g_sector, sizeof(g_sector));
    g_sector[0] = 1u;
    g_sector[1] = 0u;
    mem_copy(g_sector + 4u, (const uint8_t*)"MyaOS El Torito", 15u);
    g_sector[30] = 0x55u;
    g_sector[31] = 0xaau;
    for (uint32_t i = 0u; i < 16u; i++) {
        if (i == 14u) {
            continue;
        }
        sum += (uint32_t)g_sector[i * 2u] | ((uint32_t)g_sector[i * 2u + 1u] << 8u);
    }
    write_le16(g_sector + 28u, (uint16_t)(0u - sum));

    g_sector[32] = 0x88u;
    g_sector[33] = 0u;
    write_le16(g_sector + 38u, 4u);
    write_le32(g_sector + 40u, MYAISO_LEGACY_LBA);

    g_sector[64] = 0x91u;
    g_sector[65] = 0xefu;
    write_le16(g_sector + 66u, 1u);
    mem_copy(g_sector + 68u, (const uint8_t*)"MyaOS UEFI", 9u);

    g_sector[96] = 0x88u;
    g_sector[97] = 0u;
    write_le16(g_sector + 102u, (uint16_t)efi_load_sectors);
    write_le32(g_sector + 104u, efi_lba);
    return file_write_at(fd, MYAISO_BOOT_CATALOG_LBA * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR);
}

static int write_legacy_stub(int32_t fd) {
    const char* msg = "MyaOS CD requires UEFI\r\n";
    uint32_t pos = 0u;

    mem_zero(g_sector, sizeof(g_sector));
    g_sector[0] = 0x0eu;
    g_sector[1] = 0x1fu;
    g_sector[2] = 0xbeu;
    g_sector[3] = 0x20u;
    g_sector[4] = 0x00u;
    g_sector[5] = 0xacu;
    g_sector[6] = 0x84u;
    g_sector[7] = 0xc0u;
    g_sector[8] = 0x74u;
    g_sector[9] = 0x06u;
    g_sector[10] = 0xb4u;
    g_sector[11] = 0x0eu;
    g_sector[12] = 0xcdu;
    g_sector[13] = 0x10u;
    g_sector[14] = 0xebu;
    g_sector[15] = 0xf5u;
    g_sector[16] = 0xfau;
    g_sector[17] = 0xf4u;
    g_sector[18] = 0xebu;
    g_sector[19] = 0xfdu;
    pos = 0x20u;
    for (uint32_t i = 0u; msg[i]; i++) {
        g_sector[pos++] = (uint8_t)msg[i];
    }
    g_sector[510] = 0x55u;
    g_sector[511] = 0xaau;
    return file_write_at(fd, MYAISO_LEGACY_LBA * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR);
}

static void fat_name(uint8_t* out, const char* text) {
    uint32_t pos = 0u;
    uint32_t ext = 8u;

    for (uint32_t i = 0u; i < 11u; i++) {
        out[i] = ' ';
    }
    for (uint32_t i = 0u; text[i] && text[i] != '.' && pos < 8u; i++) {
        out[pos++] = (uint8_t)text[i];
    }
    while (text[pos] && text[pos] != '.') {
        pos++;
    }
    if (text[pos] == '.') {
        pos++;
        for (uint32_t i = 0u; text[pos + i] && ext < 11u; i++) {
            out[ext++] = (uint8_t)text[pos + i];
        }
    }
}

static void fat_dir_entry(uint8_t* entry, const char* name, uint8_t attr, uint16_t cluster, uint32_t size) {
    uint8_t short_name[11];

    fat_name(short_name, name);
    mem_zero(entry, 32u);
    mem_copy(entry, short_name, 11u);
    entry[11] = attr;
    write_le16(entry + 26u, cluster);
    write_le32(entry + 28u, size);
}

static void fat_dot_entry(uint8_t* entry, const char* dots, uint8_t attr, uint16_t cluster, uint32_t size) {
    mem_zero(entry, 32u);
    for (uint32_t i = 0u; i < 11u; i++) {
        entry[i] = ' ';
    }
    for (uint32_t i = 0u; dots[i] && i < 2u; i++) {
        entry[i] = (uint8_t)dots[i];
    }
    entry[11] = attr;
    write_le16(entry + 26u, cluster);
    write_le32(entry + 28u, size);
}

static uint32_t fat_data_start_sector(void) {
    return MYAISO_FAT_RESERVED + MYAISO_FAT_COUNT * MYAISO_FAT_SECTORS + MYAISO_FAT_ROOT_SECTORS;
}

static uint64_t fat_cluster_offset(uint64_t image_offset, uint32_t cluster) {
    uint32_t sector = fat_data_start_sector() + (cluster - 2u) * MYAISO_FAT_SPC;
    return image_offset + (uint64_t)sector * (uint64_t)MYAISO_FAT_SECTOR;
}

static int fat_write_entry(int32_t fd, uint64_t image_offset, uint32_t cluster, uint16_t value) {
    uint8_t entry[2];

    write_le16(entry, value);
    if (file_write_at(fd, image_offset + (uint64_t)MYAISO_FAT_SECTOR + (uint64_t)cluster * 2u, entry, 2u) != 0) {
        return -1;
    }
    return file_write_at(
        fd,
        image_offset + (uint64_t)(MYAISO_FAT_RESERVED + MYAISO_FAT_SECTORS) * (uint64_t)MYAISO_FAT_SECTOR +
            (uint64_t)cluster * 2u,
        entry,
        2u
    );
}

static int fat_chain(int32_t fd, uint64_t image_offset, uint32_t first_cluster, uint32_t count) {
    if (count == 0u) {
        return 0;
    }
    for (uint32_t i = 0u; i < count; i++) {
        uint16_t value = (i + 1u == count) ? 0xffffu : (uint16_t)(first_cluster + i + 1u);
        if (fat_write_entry(fd, image_offset, first_cluster + i, value) != 0) {
            return -1;
        }
    }
    return 0;
}

static int copy_file_to_fat(int32_t out_fd, uint64_t image_offset, const char* path, uint32_t first_cluster, uint64_t size) {
    int32_t in_fd = -1;
    uint64_t remaining = size;
    uint64_t out_offset = fat_cluster_offset(image_offset, first_cluster);
    uint32_t cluster_bytes = MYAISO_FAT_SPC * MYAISO_FAT_SECTOR;

    if (mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &in_fd) != 0 || in_fd < 0) {
        return -1;
    }
    while (remaining > 0u) {
        uint32_t got = 0u;
        uint32_t want = sizeof(g_copy);
        if ((uint64_t)want > remaining) {
            want = (uint32_t)remaining;
        }
        if (mya_posix_read(in_fd, g_copy, want, &got) != 0 || got == 0u ||
            file_write_at(out_fd, out_offset, g_copy, got) != 0) {
            (void)mya_posix_close(in_fd);
            return -1;
        }
        out_offset += (uint64_t)got;
        remaining -= (uint64_t)got;
        if ((out_offset - fat_cluster_offset(image_offset, first_cluster)) % (uint64_t)cluster_bytes == 0u) {
            continue;
        }
    }
    (void)mya_posix_close(in_fd);
    return 0;
}

static int write_fat_boot_image(
    int32_t fd,
    uint64_t image_offset,
    uint32_t image_sectors,
    const char* boot_path,
    uint64_t boot_size,
    const char* kernel_path,
    uint64_t kernel_size
) {
    uint32_t boot_clusters = div_round_up_u64(boot_size, MYAISO_FAT_SPC * MYAISO_FAT_SECTOR);
    uint32_t kernel_clusters = div_round_up_u64(kernel_size, MYAISO_FAT_SPC * MYAISO_FAT_SECTOR);
    uint32_t boot_cluster = 4u;
    uint32_t kernel_cluster = boot_cluster + boot_clusters;
    uint32_t data_clusters = (image_sectors - fat_data_start_sector()) / MYAISO_FAT_SPC;

    if (kernel_cluster + kernel_clusters - 2u > data_clusters) {
        mya_putln("myaiso: EFI boot image is too small");
        return -1;
    }

    mem_zero(g_sector, MYAISO_FAT_SECTOR);
    g_sector[0] = 0xebu;
    g_sector[1] = 0x3cu;
    g_sector[2] = 0x90u;
    mem_copy(g_sector + 3u, (const uint8_t*)"MSDOS5.0", 8u);
    write_le16(g_sector + 11u, MYAISO_FAT_SECTOR);
    g_sector[13] = MYAISO_FAT_SPC;
    write_le16(g_sector + 14u, MYAISO_FAT_RESERVED);
    g_sector[16] = MYAISO_FAT_COUNT;
    write_le16(g_sector + 17u, MYAISO_FAT_ROOT_ENTRIES);
    write_le16(g_sector + 19u, (uint16_t)image_sectors);
    g_sector[21] = 0xf8u;
    write_le16(g_sector + 22u, MYAISO_FAT_SECTORS);
    write_le16(g_sector + 24u, 32u);
    write_le16(g_sector + 26u, 64u);
    g_sector[38] = 0x29u;
    write_le32(g_sector + 39u, 0x4d594145u);
    mem_copy(g_sector + 43u, (const uint8_t*)"MYAOS EFI  ", 11u);
    mem_copy(g_sector + 54u, (const uint8_t*)"FAT16   ", 8u);
    g_sector[510] = 0x55u;
    g_sector[511] = 0xaau;
    if (file_write_at(fd, image_offset, g_sector, MYAISO_FAT_SECTOR) != 0) {
        return -1;
    }

    if (fat_write_entry(fd, image_offset, 0u, 0xfff8u) != 0 ||
        fat_write_entry(fd, image_offset, 1u, 0xffffu) != 0 ||
        fat_write_entry(fd, image_offset, 2u, 0xffffu) != 0 ||
        fat_write_entry(fd, image_offset, 3u, 0xffffu) != 0 ||
        fat_chain(fd, image_offset, boot_cluster, boot_clusters) != 0 ||
        fat_chain(fd, image_offset, kernel_cluster, kernel_clusters) != 0) {
        return -1;
    }

    mem_zero(g_sector, MYAISO_FAT_SECTOR);
    fat_dir_entry(g_sector, "EFI", 0x10u, 2u, 0u);
    if (file_write_at(
            fd,
            image_offset + (uint64_t)(MYAISO_FAT_RESERVED + MYAISO_FAT_COUNT * MYAISO_FAT_SECTORS) *
                (uint64_t)MYAISO_FAT_SECTOR,
            g_sector,
            MYAISO_FAT_SECTOR
        ) != 0) {
        return -1;
    }

    mem_zero(g_sector, MYAISO_FAT_SECTOR);
    fat_dot_entry(g_sector, ".", 0x10u, 2u, 0u);
    fat_dot_entry(g_sector + 32u, "..", 0x10u, 0u, 0u);
    fat_dir_entry(g_sector + 64u, "BOOT", 0x10u, 3u, 0u);
    if (file_write_at(fd, fat_cluster_offset(image_offset, 2u), g_sector, MYAISO_FAT_SECTOR) != 0) {
        return -1;
    }

    mem_zero(g_sector, MYAISO_FAT_SECTOR);
    fat_dot_entry(g_sector, ".", 0x10u, 3u, 0u);
    fat_dot_entry(g_sector + 32u, "..", 0x10u, 2u, 0u);
    fat_dir_entry(g_sector + 64u, "BOOTX64.EFI", 0x20u, (uint16_t)boot_cluster, (uint32_t)boot_size);
    fat_dir_entry(g_sector + 96u, "KERNEL.ELF", 0x20u, (uint16_t)kernel_cluster, (uint32_t)kernel_size);
    if (file_write_at(fd, fat_cluster_offset(image_offset, 3u), g_sector, MYAISO_FAT_SECTOR) != 0) {
        return -1;
    }

    return copy_file_to_fat(fd, image_offset, boot_path, boot_cluster, boot_size) == 0 &&
           copy_file_to_fat(fd, image_offset, kernel_path, kernel_cluster, kernel_size) == 0 ? 0 : -1;
}

static int copy_file_to_iso_extent(int32_t out_fd, const char* path, uint64_t out_offset, uint64_t size) {
    int32_t in_fd = -1;
    uint64_t remaining = size;

    if (mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &in_fd) != 0 || in_fd < 0) {
        return -1;
    }
    while (remaining > 0u) {
        uint32_t got = 0u;
        uint32_t want = sizeof(g_copy);
        if ((uint64_t)want > remaining) {
            want = (uint32_t)remaining;
        }
        if (mya_posix_read(in_fd, g_copy, want, &got) != 0 || got == 0u ||
            file_write_at(out_fd, out_offset, g_copy, got) != 0) {
            (void)mya_posix_close(in_fd);
            return -1;
        }
        out_offset += (uint64_t)got;
        remaining -= (uint64_t)got;
    }
    (void)mya_posix_close(in_fd);
    return 0;
}

static int build_cd_iso(
    const char* out_path,
    const char* boot_path,
    const char* kernel_path,
    const char* source_dir,
    const char* overlay_bin,
    uint8_t smoke
) {
    int32_t out_fd = -1;
    myaos_posix_stat_t boot_st;
    myaos_posix_stat_t kernel_st;
    uint64_t root_size = 0u;
    uint32_t root_sectors;
    uint32_t efi_sectors = smoke ? MYAISO_SMOKE_EFI_SECTORS : MYAISO_EFI_SECTORS;
    uint32_t efi_size = efi_sectors * MYAISO_FAT_SECTOR;
    uint32_t efi_lba;
    uint32_t total_sectors;
    uint64_t total_bytes;
    int rc = -1;

    if (!out_path || !boot_path || !kernel_path || !source_dir ||
        file_stat_path(boot_path, &boot_st) != 0 ||
        file_stat_path(kernel_path, &kernel_st) != 0 ||
        boot_st.size > 0xffffffffull ||
        kernel_st.size > 0xffffffffull) {
        return -1;
    }
    if (write_root_image_file(MYAISO_ROOT_TMP, source_dir, overlay_bin, smoke, &root_size) != 0 ||
        root_size == 0u || root_size > 0xffffffffull) {
        return -1;
    }

    root_sectors = div_round_up_u64(root_size, MYAISO_SECTOR);
    efi_lba = MYAISO_ESP_LBA + root_sectors;
    total_sectors = efi_lba + div_round_up_u64(efi_size, MYAISO_SECTOR);
    total_bytes = (uint64_t)total_sectors * (uint64_t)MYAISO_SECTOR;

    if (mya_posix_open(out_path, MYAOS_POSIX_O_WRONLY | MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC, &out_fd) != 0 ||
        out_fd < 0) {
        return -1;
    }
    if (file_zero_range(out_fd, total_bytes) == 0 &&
        write_boot_record(out_fd) == 0 &&
        write_pvd(out_fd, total_sectors) == 0 &&
        write_terminator(out_fd) == 0 &&
        write_path_tables(out_fd) == 0 &&
        write_root_dir(out_fd, MYAISO_ESP_LBA, (uint32_t)root_size, efi_lba, efi_size) == 0 &&
        write_boot_catalog(out_fd, efi_lba, efi_size) == 0 &&
        write_legacy_stub(out_fd) == 0 &&
        copy_file_to_iso_extent(out_fd, MYAISO_ROOT_TMP, MYAISO_ESP_LBA * (uint64_t)MYAISO_SECTOR, root_size) == 0 &&
        write_fat_boot_image(
            out_fd,
            efi_lba * (uint64_t)MYAISO_SECTOR,
            efi_sectors,
            boot_path,
            boot_st.size,
            kernel_path,
            kernel_st.size
        ) == 0) {
        rc = 0;
    }
    if (mya_posix_close(out_fd) != 0 && rc == 0) {
        rc = -1;
    }
    return rc;
}

static int verify_iso(const char* path) {
    int32_t fd = -1;
    int rc = -1;

    if (!path || mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) {
        return -1;
    }
    if (file_read_at(fd, 16ull * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR) == 0 &&
        g_sector[0] == 0u &&
        mem_eq(g_sector + 1u, (const uint8_t*)"CD001", 5u) &&
        file_read_at(fd, 17ull * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR) == 0 &&
        g_sector[0] == 1u &&
        mem_eq(g_sector + 1u, (const uint8_t*)"CD001", 5u) &&
        file_read_at(fd, MYAISO_BOOT_CATALOG_LBA * (uint64_t)MYAISO_SECTOR, g_sector, MYAISO_SECTOR) == 0 &&
        g_sector[0] == 1u &&
        g_sector[30] == 0x55u &&
        g_sector[31] == 0xaau &&
        g_sector[64] == 0x91u &&
        g_sector[65] == 0xefu &&
        file_read_at(fd, MYAISO_ESP_LBA * (uint64_t)MYAISO_SECTOR, g_sector, 8u) == 0 &&
        mem_eq(g_sector, (const uint8_t*)"MYAFS1", 6u)) {
        rc = 0;
    }
    (void)mya_posix_close(fd);
    return rc;
}

static int run_smoke(void) {
    const char* boot_text = "myaiso-boot\n";
    const char* kernel_text = "myaiso-kernel\n";

    if (mya_fs_write("/tmp/myaiso_boot.efi", boot_text, (uint32_t)mya_strlen(boot_text)) != 0 ||
        mya_fs_write("/tmp/myaiso_kernel.elf", kernel_text, (uint32_t)mya_strlen(kernel_text)) != 0) {
        mya_putln("myaiso: smoke seed failed");
        return 1;
    }
    if (build_cd_iso("/tmp/myaiso_smoke.iso", "/tmp/myaiso_boot.efi", "/tmp/myaiso_kernel.elf", "/", NULL, 1u) != 0 ||
        verify_iso("/tmp/myaiso_smoke.iso") != 0) {
        mya_putln("myaiso: smoke failed");
        return 1;
    }
    mya_putln("myaiso: smoke ok");
    mya_proc_exit(0);
    return 0;
}

static int run_cd(int argc, char** argv) {
    const char* boot_path;
    const char* kernel_path;
    const char* source_dir = "/";
    const char* overlay_bin = NULL;

    if (argc == 8 && mya_streq(argv[7], "--force")) {
        source_dir = argv[3];
        overlay_bin = argv[4];
        boot_path = argv[5];
        kernel_path = argv[6];
    } else if (argc == 4 && mya_streq(argv[3], "--force")) {
        boot_path = choose_bootloader_path();
        kernel_path = choose_kernel_path();
    } else {
        usage();
        return 1;
    }
    if (!boot_path || !kernel_path) {
        mya_putln("myaiso: boot files not found");
        return 1;
    }
    mya_puts("myaiso: cd boot=");
    mya_puts(boot_path);
    mya_puts(" kernel=");
    mya_putln(kernel_path);
    if (build_cd_iso(argv[2], boot_path, kernel_path, source_dir, overlay_bin, 0u) != 0 ||
        verify_iso(argv[2]) != 0) {
        mya_putln("myaiso: cd build failed");
        return 1;
    }
    mya_puts("myaiso: cd ");
    mya_puts(argv[2]);
    mya_putln(" ok");
    return 0;
}

static int run_verify(int argc, char** argv) {
    if (argc != 3) {
        usage();
        return 1;
    }
    if (verify_iso(argv[2]) != 0) {
        mya_putln("myaiso: verify failed");
        return 1;
    }
    mya_putln("myaiso: verify ok");
    return 0;
}

int myamkfs_iso9660_main(int argc, char** argv) {
    if (argc == 2 && mya_streq(argv[1], "smoke")) {
        return run_smoke();
    }
    if (argc >= 2 && mya_streq(argv[1], "cd")) {
        return run_cd(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "verify")) {
        return run_verify(argc, argv);
    }
    usage();
    return 1;
}
