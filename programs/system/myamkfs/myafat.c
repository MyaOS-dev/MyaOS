#include "../lib/myaos.h"
#include <stdint.h>

#define MYAFAT_SECTOR_SIZE 512u
#define MYAFAT_RESERVED_SECTORS 32u
#define MYAFAT_FATS 2u
#define MYAFAT_ROOT_CLUSTER 2u
#define MYAFAT_EOC 0x0FFFFFFFu
#define MYAFAT_MAX_CLUSTER_BYTES 4096u
#define MYAFAT_MAX_DIRS 16u
#define MYAFAT_SMOKE_SIZE (64ull * 1024ull * 1024ull)

typedef struct {
    uint32_t disk_id;
    int32_t image_fd;
    uint8_t file_backed;
    uint64_t start_lba;
    uint64_t sector_count;
    uint64_t image_size_bytes;
    uint32_t sectors_per_cluster;
    uint32_t cluster_bytes;
    uint32_t fat_size;
    uint32_t total_clusters;
    uint32_t next_cluster;
    uint64_t fat_start;
    uint64_t data_start;
} myafat_ctx_t;

typedef struct {
    uint32_t parent_cluster;
    uint32_t cluster;
    uint8_t name[11];
} myafat_dir_cache_t;

static uint8_t g_sector[MYAFAT_SECTOR_SIZE];
static uint8_t g_fat_cache[MYAFAT_SECTOR_SIZE];
static uint8_t g_cluster[MYAFAT_MAX_CLUSTER_BYTES];
static myafat_dir_cache_t g_dirs[MYAFAT_MAX_DIRS];
static uint32_t g_dir_count;
static uint8_t g_fat_cache_valid;
static uint8_t g_fat_cache_dirty;
static uint32_t g_fat_cache_disk;
static uint64_t g_fat_cache_rel_sector;
static uint8_t g_fat_dirty_range_valid;
static uint64_t g_fat_dirty_min_rel_sector;
static uint64_t g_fat_dirty_max_rel_sector;

static int posix_write_exact(int32_t fd, const uint8_t* data, uint32_t size);
static int posix_read_exact(int32_t fd, uint8_t* data, uint32_t size);
static int file_read_at(int32_t fd, uint64_t offset, uint8_t* data, uint32_t size);
static int file_write_at(int32_t fd, uint64_t offset, const uint8_t* data, uint32_t size);
static int disk_read_exact(uint32_t disk_id, uint64_t offset, uint8_t* data, uint32_t size);
static int disk_write_exact(uint32_t disk_id, uint64_t offset, const uint8_t* data, uint32_t size);

static void usage(void) {
    mya_putln("usage: myafat smoke");
    mya_putln("       myafat format DISK START_LBA SECTORS --force");
    mya_putln("       myafat esp DISK|auto START_LBA SECTORS BOOTX64 KERNEL ROOTIMG --force");
    mya_putln("       myafat esp-file IMAGE IMAGE_BYTES START_LBA SECTORS BOOTX64 KERNEL ROOTIMG --force");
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


static void write_le32(uint8_t* data, uint32_t value) {
    data[0] = (uint8_t)(value & 0xffu);
    data[1] = (uint8_t)((value >> 8u) & 0xffu);
    data[2] = (uint8_t)((value >> 16u) & 0xffu);
    data[3] = (uint8_t)((value >> 24u) & 0xffu);
}


static uint16_t read_le16(const uint8_t* data) {
    return (uint16_t)data[0] | (uint16_t)((uint16_t)data[1] << 8u);
}


static uint32_t read_le32(const uint8_t* data) {
    return (uint32_t)data[0] |
           ((uint32_t)data[1] << 8u) |
           ((uint32_t)data[2] << 16u) |
           ((uint32_t)data[3] << 24u);
}


static uint32_t div_round_up_u64(uint64_t value, uint32_t div) {
    return (uint32_t)((value + (uint64_t)div - 1u) / (uint64_t)div);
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


static int disk_has_gpt(uint32_t disk_id) {
    if (disk_read_exact(disk_id, MYAFAT_SECTOR_SIZE, g_sector, MYAFAT_SECTOR_SIZE) != 0) {
        return 0;
    }
    return mem_eq(g_sector, (const uint8_t*)"EFI PART", 8u);
}


static int select_auto_image_disk(uint64_t start_lba, uint64_t sector_count, uint32_t* out_disk_id) {
    myaos_disk_info_t disks[8];
    uint32_t count = 0u;
    uint32_t found = 0u;
    uint32_t best = MYAOS_INVALID_DISK_ID;
    uint64_t required_bytes;

    if (!out_disk_id || start_lba + sector_count <= start_lba ||
        mya_disk_list(disks, 8u, &count) != 0) {
        return -1;
    }
    required_bytes = (start_lba + sector_count) * (uint64_t)MYAFAT_SECTOR_SIZE;
    for (uint32_t i = 0u; i < count; i++) {
        if (disks[i].read_only || disks[i].is_boot ||
            disks[i].block_size != MYAFAT_SECTOR_SIZE ||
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


static int resolve_disk_arg(const char* text, uint64_t start_lba, uint64_t sector_count, uint32_t* out_disk_id) {
    if (!text || !out_disk_id) {
        return -1;
    }
    if (mya_streq(text, "auto")) {
        return select_auto_image_disk(start_lba, sector_count, out_disk_id);
    }
    return parse_u32_arg(text, out_disk_id);
}


static int disk_write_exact(uint32_t disk_id, uint64_t offset, const uint8_t* data, uint32_t size) {
    uint32_t written = 0u;

    if (mya_disk_write(disk_id, offset, data, size, &written) != 0 || written != size) {
        return -1;
    }
    return 0;
}


static int disk_read_exact(uint32_t disk_id, uint64_t offset, uint8_t* data, uint32_t size) {
    uint32_t read = 0u;

    if (mya_disk_read(disk_id, offset, data, size, &read) != 0 || read != size) {
        return -1;
    }
    return 0;
}


static uint64_t rel_sector_offset(const myafat_ctx_t* ctx, uint64_t rel_sector) {
    return (ctx->start_lba + rel_sector) * (uint64_t)MYAFAT_SECTOR_SIZE;
}


static int disk_write_sector(const myafat_ctx_t* ctx, uint64_t rel_sector, const uint8_t* data) {
    if (ctx->file_backed) {
        return file_write_at(ctx->image_fd, rel_sector_offset(ctx, rel_sector), data, MYAFAT_SECTOR_SIZE);
    }
    return disk_write_exact(ctx->disk_id, rel_sector_offset(ctx, rel_sector), data, MYAFAT_SECTOR_SIZE);
}


static int disk_read_sector(const myafat_ctx_t* ctx, uint64_t rel_sector, uint8_t* data) {
    if (ctx->file_backed) {
        return file_read_at(ctx->image_fd, rel_sector_offset(ctx, rel_sector), data, MYAFAT_SECTOR_SIZE);
    }
    return disk_read_exact(ctx->disk_id, rel_sector_offset(ctx, rel_sector), data, MYAFAT_SECTOR_SIZE);
}


static int sync_ctx(const myafat_ctx_t* ctx) {
    if (!ctx) {
        return -1;
    }
    if (ctx->file_backed) {
        return 0;
    }
    return mya_disk_sync(ctx->disk_id);
}


static uint32_t choose_sectors_per_cluster(uint64_t sector_count) {
    if (sector_count >= 1048576ull) {
        return 8u;
    }
    if (sector_count >= 524288ull) {
        return 4u;
    }
    if (sector_count >= 262144ull) {
        return 2u;
    }
    return 1u;
}


static int compute_layout_raw(
    myafat_ctx_t* ctx,
    uint32_t disk_id,
    int32_t image_fd,
    uint8_t file_backed,
    uint64_t image_size_bytes,
    uint64_t start_lba,
    uint64_t sector_count
) {
    uint32_t spc;
    uint32_t fat_size = 1u;
    uint32_t clusters = 0u;

    if (!ctx || image_size_bytes == 0u || sector_count > 0xffffffffull || start_lba > 0xffffffffull) {
        return -1;
    }
    if (sector_count < 131072ull || start_lba + sector_count <= start_lba ||
        start_lba + sector_count > image_size_bytes / (uint64_t)MYAFAT_SECTOR_SIZE) {
        return -1;
    }

    spc = choose_sectors_per_cluster(sector_count);
    if (spc * MYAFAT_SECTOR_SIZE > MYAFAT_MAX_CLUSTER_BYTES) {
        return -1;
    }
    for (uint32_t i = 0u; i < 12u; i++) {
        uint64_t data_sectors;
        uint32_t next_fat_size;

        if (sector_count <= MYAFAT_RESERVED_SECTORS + (uint64_t)MYAFAT_FATS * (uint64_t)fat_size) {
            return -1;
        }
        data_sectors = sector_count - MYAFAT_RESERVED_SECTORS - (uint64_t)MYAFAT_FATS * (uint64_t)fat_size;
        clusters = (uint32_t)(data_sectors / (uint64_t)spc);
        next_fat_size = div_round_up_u64(((uint64_t)clusters + 2u) * 4u, MYAFAT_SECTOR_SIZE);
        if (next_fat_size == fat_size) {
            break;
        }
        fat_size = next_fat_size;
    }
    if (clusters < 65525u || clusters > 0x0fffff00u) {
        return -1;
    }

    ctx->disk_id = disk_id;
    ctx->image_fd = image_fd;
    ctx->file_backed = file_backed;
    ctx->start_lba = start_lba;
    ctx->sector_count = sector_count;
    ctx->image_size_bytes = image_size_bytes;
    ctx->sectors_per_cluster = spc;
    ctx->cluster_bytes = spc * MYAFAT_SECTOR_SIZE;
    ctx->fat_size = fat_size;
    ctx->total_clusters = clusters;
    ctx->next_cluster = 3u;
    ctx->fat_start = MYAFAT_RESERVED_SECTORS;
    ctx->data_start = MYAFAT_RESERVED_SECTORS + (uint64_t)MYAFAT_FATS * (uint64_t)fat_size;
    return 0;
}


static int compute_layout(myafat_ctx_t* ctx, uint32_t disk_id, uint64_t start_lba, uint64_t sector_count) {
    myaos_disk_info_t info;

    if (disk_info_for_id(disk_id, &info) != 0 || info.block_size != MYAFAT_SECTOR_SIZE || info.read_only) {
        return -1;
    }
    return compute_layout_raw(ctx, disk_id, -1, 0u, info.size_bytes, start_lba, sector_count);
}


static int compute_file_layout(myafat_ctx_t* ctx, int32_t image_fd, uint64_t image_size_bytes, uint64_t start_lba, uint64_t sector_count) {
    if (image_fd < 0 || image_size_bytes % (uint64_t)MYAFAT_SECTOR_SIZE != 0u) {
        return -1;
    }
    return compute_layout_raw(
        ctx,
        MYAOS_INVALID_DISK_ID,
        image_fd,
        1u,
        image_size_bytes,
        start_lba,
        sector_count
    );
}


static uint64_t cluster_sector(const myafat_ctx_t* ctx, uint32_t cluster) {
    return ctx->data_start + ((uint64_t)cluster - 2u) * (uint64_t)ctx->sectors_per_cluster;
}


static int zero_sector_range(const myafat_ctx_t* ctx, uint64_t first, uint64_t count) {
    if (ctx->file_backed) {
        return 0;
    }
    mem_zero(g_sector, MYAFAT_SECTOR_SIZE);
    for (uint64_t i = 0u; i < count; i++) {
        if (disk_write_sector(ctx, first + i, g_sector) != 0) {
            return -1;
        }
    }
    return 0;
}


static int write_cluster(const myafat_ctx_t* ctx, uint32_t cluster, const uint8_t* data) {
    uint64_t first;

    if (cluster < 2u || cluster > ctx->total_clusters + 1u) {
        return -1;
    }
    first = cluster_sector(ctx, cluster);
    for (uint32_t i = 0u; i < ctx->sectors_per_cluster; i++) {
        if (disk_write_sector(ctx, first + i, data + i * MYAFAT_SECTOR_SIZE) != 0) {
            return -1;
        }
    }
    return 0;
}


static int read_cluster(const myafat_ctx_t* ctx, uint32_t cluster, uint8_t* data) {
    uint64_t first;

    if (cluster < 2u || cluster > ctx->total_clusters + 1u) {
        return -1;
    }
    first = cluster_sector(ctx, cluster);
    for (uint32_t i = 0u; i < ctx->sectors_per_cluster; i++) {
        if (disk_read_sector(ctx, first + i, data + i * MYAFAT_SECTOR_SIZE) != 0) {
            return -1;
        }
    }
    return 0;
}


static void fat_cache_reset(void) {
    g_fat_cache_valid = 0u;
    g_fat_cache_dirty = 0u;
    g_fat_cache_disk = MYAOS_INVALID_DISK_ID;
    g_fat_cache_rel_sector = 0u;
    g_fat_dirty_range_valid = 0u;
    g_fat_dirty_min_rel_sector = 0u;
    g_fat_dirty_max_rel_sector = 0u;
}


static int fat_cache_flush(const myafat_ctx_t* ctx) {
    if (!ctx) {
        return -1;
    }
    if (!g_fat_cache_valid || !g_fat_cache_dirty) {
        return 0;
    }
    if (g_fat_cache_disk != ctx->disk_id) {
        return -1;
    }
    if (disk_write_sector(ctx, g_fat_cache_rel_sector, g_fat_cache) != 0) {
        return -1;
    }
    if (!g_fat_dirty_range_valid) {
        g_fat_dirty_min_rel_sector = g_fat_cache_rel_sector;
        g_fat_dirty_max_rel_sector = g_fat_cache_rel_sector;
        g_fat_dirty_range_valid = 1u;
    } else {
        if (g_fat_cache_rel_sector < g_fat_dirty_min_rel_sector) {
            g_fat_dirty_min_rel_sector = g_fat_cache_rel_sector;
        }
        if (g_fat_cache_rel_sector > g_fat_dirty_max_rel_sector) {
            g_fat_dirty_max_rel_sector = g_fat_cache_rel_sector;
        }
    }
    g_fat_cache_dirty = 0u;
    return 0;
}


static int fat_cache_load(const myafat_ctx_t* ctx, uint64_t rel_sector) {
    if (!ctx) {
        return -1;
    }
    if (g_fat_cache_valid &&
        g_fat_cache_disk == ctx->disk_id &&
        g_fat_cache_rel_sector == rel_sector) {
        return 0;
    }
    if (fat_cache_flush(ctx) != 0 ||
        disk_read_sector(ctx, rel_sector, g_fat_cache) != 0) {
        return -1;
    }
    g_fat_cache_valid = 1u;
    g_fat_cache_dirty = 0u;
    g_fat_cache_disk = ctx->disk_id;
    g_fat_cache_rel_sector = rel_sector;
    return 0;
}


static int fat_flush_and_mirror(const myafat_ctx_t* ctx) {
    uint32_t first_sector = 0u;
    uint32_t last_sector;

    if (!ctx || fat_cache_flush(ctx) != 0) {
        return -1;
    }
    if (ctx->fat_size == 0u) {
        return -1;
    }
    last_sector = ctx->fat_size - 1u;
    if (ctx->file_backed) {
        uint64_t fat_first = ctx->fat_start;
        uint64_t fat_last = ctx->fat_start + (uint64_t)ctx->fat_size - 1u;

        if (!g_fat_dirty_range_valid) {
            return 0;
        }
        if (g_fat_dirty_max_rel_sector < fat_first || g_fat_dirty_min_rel_sector > fat_last) {
            return -1;
        }
        if (g_fat_dirty_min_rel_sector > fat_first) {
            first_sector = (uint32_t)(g_fat_dirty_min_rel_sector - fat_first);
        }
        if (g_fat_dirty_max_rel_sector < fat_last) {
            last_sector = (uint32_t)(g_fat_dirty_max_rel_sector - fat_first);
        }
    }
    for (uint32_t fat = 1u; fat < MYAFAT_FATS; fat++) {
        uint64_t dst_base = ctx->fat_start + (uint64_t)fat * (uint64_t)ctx->fat_size;
        for (uint32_t i = first_sector; i <= last_sector; i++) {
            if (disk_read_sector(ctx, ctx->fat_start + (uint64_t)i, g_sector) != 0 ||
                disk_write_sector(ctx, dst_base + (uint64_t)i, g_sector) != 0) {
                return -1;
            }
        }
    }
    g_fat_dirty_range_valid = 0u;
    return 0;
}


static int fat_write_entry(const myafat_ctx_t* ctx, uint32_t cluster, uint32_t value) {
    uint32_t fat_offset;
    uint32_t sector_in_fat;
    uint32_t sector_off;
    uint64_t rel;

    if (cluster > ctx->total_clusters + 1u) {
        return -1;
    }
    fat_offset = cluster * 4u;
    sector_in_fat = fat_offset / MYAFAT_SECTOR_SIZE;
    sector_off = fat_offset % MYAFAT_SECTOR_SIZE;
    if (sector_in_fat >= ctx->fat_size) {
        return -1;
    }
    rel = ctx->fat_start + (uint64_t)sector_in_fat;
    if (fat_cache_load(ctx, rel) != 0) {
        return -1;
    }
    write_le32(g_fat_cache + sector_off, value);
    g_fat_cache_dirty = 1u;
    return 0;
}


static int fat_read_entry(const myafat_ctx_t* ctx, uint32_t cluster, uint32_t* out) {
    uint32_t fat_offset;
    uint32_t sector_in_fat;
    uint32_t sector_off;
    uint64_t rel;

    if (!out || cluster > ctx->total_clusters + 1u) {
        return -1;
    }
    fat_offset = cluster * 4u;
    sector_in_fat = fat_offset / MYAFAT_SECTOR_SIZE;
    sector_off = fat_offset % MYAFAT_SECTOR_SIZE;
    if (sector_in_fat >= ctx->fat_size) {
        return -1;
    }
    rel = ctx->fat_start + (uint64_t)sector_in_fat;
    if (g_fat_cache_valid &&
        g_fat_cache_disk == ctx->disk_id &&
        g_fat_cache_rel_sector == rel) {
        *out = read_le32(g_fat_cache + sector_off);
        return 0;
    }
    if (disk_read_sector(ctx, rel, g_sector) != 0) {
        return -1;
    }
    *out = read_le32(g_sector + sector_off);
    return 0;
}


static int alloc_cluster(myafat_ctx_t* ctx, uint32_t* out_cluster) {
    uint32_t cluster;

    if (!ctx || !out_cluster || ctx->next_cluster > ctx->total_clusters + 1u) {
        return -1;
    }
    cluster = ctx->next_cluster++;
    if (fat_write_entry(ctx, cluster, MYAFAT_EOC) != 0) {
        return -1;
    }
    *out_cluster = cluster;
    return 0;
}


static void write_label_field(uint8_t* out, const char* label) {
    uint32_t i = 0u;

    for (; i < 11u; i++) {
        if (label && label[i]) {
            out[i] = (uint8_t)label[i];
        } else {
            out[i] = ' ';
        }
    }
}


static void write_boot_sector(const myafat_ctx_t* ctx) {
    const char* oem = "MYAOSFAT";

    mem_zero(g_sector, MYAFAT_SECTOR_SIZE);
    g_sector[0] = 0xEBu;
    g_sector[1] = 0x58u;
    g_sector[2] = 0x90u;
    for (uint32_t i = 0u; i < 8u; i++) {
        g_sector[3u + i] = (uint8_t)oem[i];
    }
    write_le16(g_sector + 11u, MYAFAT_SECTOR_SIZE);
    g_sector[13u] = (uint8_t)ctx->sectors_per_cluster;
    write_le16(g_sector + 14u, MYAFAT_RESERVED_SECTORS);
    g_sector[16u] = MYAFAT_FATS;
    write_le16(g_sector + 17u, 0u);
    write_le16(g_sector + 19u, 0u);
    g_sector[21u] = 0xF8u;
    write_le16(g_sector + 22u, 0u);
    write_le16(g_sector + 24u, 63u);
    write_le16(g_sector + 26u, 255u);
    write_le32(g_sector + 28u, (uint32_t)ctx->start_lba);
    write_le32(g_sector + 32u, (uint32_t)ctx->sector_count);
    write_le32(g_sector + 36u, ctx->fat_size);
    write_le16(g_sector + 40u, 0u);
    write_le16(g_sector + 42u, 0u);
    write_le32(g_sector + 44u, MYAFAT_ROOT_CLUSTER);
    write_le16(g_sector + 48u, 1u);
    write_le16(g_sector + 50u, 6u);
    g_sector[64u] = 0x80u;
    g_sector[66u] = 0x29u;
    write_le32(g_sector + 67u, 0x4d594146u);
    write_label_field(g_sector + 71u, "MYAOS ESP");
    write_label_field(g_sector + 82u, "FAT32");
    g_sector[510u] = 0x55u;
    g_sector[511u] = 0xAAu;
}


static void write_fsinfo_sector(const myafat_ctx_t* ctx) {
    mem_zero(g_sector, MYAFAT_SECTOR_SIZE);
    write_le32(g_sector + 0u, 0x41615252u);
    write_le32(g_sector + 484u, 0x61417272u);
    write_le32(g_sector + 488u, ctx->total_clusters - 1u);
    write_le32(g_sector + 492u, 3u);
    write_le32(g_sector + 508u, 0xAA550000u);
}


static int format_volume(myafat_ctx_t* ctx) {
    g_dir_count = 0u;
    fat_cache_reset();

    if (zero_sector_range(ctx, 0u, MYAFAT_RESERVED_SECTORS) != 0 ||
        zero_sector_range(ctx, ctx->fat_start, (uint64_t)ctx->fat_size * MYAFAT_FATS) != 0) {
        return -1;
    }

    write_boot_sector(ctx);
    if (disk_write_sector(ctx, 0u, g_sector) != 0 ||
        disk_write_sector(ctx, 6u, g_sector) != 0) {
        return -1;
    }
    write_fsinfo_sector(ctx);
    if (disk_write_sector(ctx, 1u, g_sector) != 0 ||
        disk_write_sector(ctx, 7u, g_sector) != 0) {
        return -1;
    }

    if (fat_write_entry(ctx, 0u, 0x0FFFFFF8u) != 0 ||
        fat_write_entry(ctx, 1u, 0x0FFFFFFFu) != 0 ||
        fat_write_entry(ctx, MYAFAT_ROOT_CLUSTER, MYAFAT_EOC) != 0) {
        return -1;
    }

    mem_zero(g_cluster, ctx->cluster_bytes);
    if (write_cluster(ctx, MYAFAT_ROOT_CLUSTER, g_cluster) != 0 ||
        fat_flush_and_mirror(ctx) != 0 ||
        sync_ctx(ctx) != 0) {
        return -1;
    }
    return 0;
}


static uint8_t upper_char(uint8_t ch) {
    if (ch >= 'a' && ch <= 'z') {
        return (uint8_t)(ch - ('a' - 'A'));
    }
    return ch;
}


static int fat_char_ok(uint8_t ch) {
    ch = upper_char(ch);
    if ((ch >= 'A' && ch <= 'Z') || (ch >= '0' && ch <= '9')) {
        return 1;
    }
    if (ch == '_' || ch == '-' || ch == '$' || ch == '~') {
        return 1;
    }
    return 0;
}


static int make_short_name(const char* text, uint32_t len, uint8_t* out, uint8_t is_dir) {
    uint32_t dot = len;
    uint32_t main_len;
    uint32_t ext_len = 0u;

    if (!text || !out || len == 0u) {
        return -1;
    }
    for (uint32_t i = 0u; i < 11u; i++) {
        out[i] = ' ';
    }
    for (uint32_t i = 0u; i < len; i++) {
        if (text[i] == '.') {
            if (is_dir || dot != len) {
                return -1;
            }
            dot = i;
        }
    }
    main_len = dot;
    if (main_len == 0u || main_len > 8u) {
        return -1;
    }
    if (dot < len) {
        ext_len = len - dot - 1u;
        if (ext_len == 0u || ext_len > 3u) {
            return -1;
        }
    }
    for (uint32_t i = 0u; i < main_len; i++) {
        uint8_t ch = upper_char((uint8_t)text[i]);
        if (!fat_char_ok(ch)) {
            return -1;
        }
        out[i] = ch;
    }
    for (uint32_t i = 0u; i < ext_len; i++) {
        uint8_t ch = upper_char((uint8_t)text[dot + 1u + i]);
        if (!fat_char_ok(ch)) {
            return -1;
        }
        out[8u + i] = ch;
    }
    return 0;
}


static int name_eq11(const uint8_t* a, const uint8_t* b) {
    for (uint32_t i = 0u; i < 11u; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}


static void make_dot_name(uint8_t* out, uint8_t dots) {
    for (uint32_t i = 0u; i < 11u; i++) {
        out[i] = ' ';
    }
    out[0] = '.';
    if (dots == 2u) {
        out[1] = '.';
    }
}


static void write_dirent(uint8_t* ent, const uint8_t* name, uint8_t attr, uint32_t cluster, uint32_t size) {
    mem_zero(ent, 32u);
    mem_copy(ent, name, 11u);
    ent[11u] = attr;
    write_le16(ent + 20u, (uint16_t)((cluster >> 16u) & 0xffffu));
    write_le16(ent + 26u, (uint16_t)(cluster & 0xffffu));
    write_le32(ent + 28u, size);
}


static int dir_add_entry(const myafat_ctx_t* ctx, uint32_t dir_cluster, const uint8_t* name, uint8_t attr, uint32_t first_cluster, uint32_t size) {
    if (read_cluster(ctx, dir_cluster, g_cluster) != 0) {
        return -1;
    }
    for (uint32_t off = 0u; off + 32u <= ctx->cluster_bytes; off += 32u) {
        if (g_cluster[off] == 0u || g_cluster[off] == 0xE5u) {
            write_dirent(g_cluster + off, name, attr, first_cluster, size);
            return write_cluster(ctx, dir_cluster, g_cluster);
        }
    }
    return -1;
}


static int dir_find_entry(const myafat_ctx_t* ctx, uint32_t dir_cluster, const uint8_t* name, uint32_t* out_cluster, uint32_t* out_size, uint8_t* out_attr) {
    if (read_cluster(ctx, dir_cluster, g_cluster) != 0) {
        return -1;
    }
    for (uint32_t off = 0u; off + 32u <= ctx->cluster_bytes; off += 32u) {
        uint32_t cluster;

        if (g_cluster[off] == 0u) {
            return -1;
        }
        if (g_cluster[off] == 0xE5u || g_cluster[off + 11u] == 0x0Fu) {
            continue;
        }
        if (!name_eq11(g_cluster + off, name)) {
            continue;
        }
        cluster = ((uint32_t)read_le16(g_cluster + off + 20u) << 16u) |
                  (uint32_t)read_le16(g_cluster + off + 26u);
        if (out_cluster) {
            *out_cluster = cluster;
        }
        if (out_size) {
            *out_size = read_le32(g_cluster + off + 28u);
        }
        if (out_attr) {
            *out_attr = g_cluster[off + 11u];
        }
        return 0;
    }
    return -1;
}


static int cache_find_dir(uint32_t parent_cluster, const uint8_t* name, uint32_t* out_cluster) {
    for (uint32_t i = 0u; i < g_dir_count; i++) {
        if (g_dirs[i].parent_cluster == parent_cluster && name_eq11(g_dirs[i].name, name)) {
            *out_cluster = g_dirs[i].cluster;
            return 0;
        }
    }
    return -1;
}


static int cache_add_dir(uint32_t parent_cluster, const uint8_t* name, uint32_t cluster) {
    if (g_dir_count >= MYAFAT_MAX_DIRS) {
        return -1;
    }
    g_dirs[g_dir_count].parent_cluster = parent_cluster;
    g_dirs[g_dir_count].cluster = cluster;
    mem_copy(g_dirs[g_dir_count].name, name, 11u);
    g_dir_count++;
    return 0;
}


static int create_dir(myafat_ctx_t* ctx, uint32_t parent_cluster, const uint8_t* name, uint32_t* out_cluster) {
    uint32_t cluster;
    uint8_t dot[11];
    uint8_t dotdot[11];

    if (cache_find_dir(parent_cluster, name, out_cluster) == 0) {
        return 0;
    }
    if (alloc_cluster(ctx, &cluster) != 0) {
        return -1;
    }
    mem_zero(g_cluster, ctx->cluster_bytes);
    make_dot_name(dot, 1u);
    make_dot_name(dotdot, 2u);
    write_dirent(g_cluster + 0u, dot, 0x10u, cluster, 0u);
    write_dirent(g_cluster + 32u, dotdot, 0x10u, parent_cluster, 0u);
    if (write_cluster(ctx, cluster, g_cluster) != 0 ||
        dir_add_entry(ctx, parent_cluster, name, 0x10u, cluster, 0u) != 0 ||
        cache_add_dir(parent_cluster, name, cluster) != 0) {
        return -1;
    }
    *out_cluster = cluster;
    return 0;
}


static int read_file_chunk(int32_t fd, uint8_t* out, uint32_t size) {
    uint32_t total = 0u;

    while (total < size) {
        uint32_t got = 0u;
        uint32_t want = size - total;
        if (want > 32768u) {
            want = 32768u;
        }
        if (mya_posix_read(fd, out + total, want, &got) != 0 || got == 0u) {
            return -1;
        }
        total += got;
    }
    return 0;
}


static int put_file_in_dir(myafat_ctx_t* ctx, uint32_t dir_cluster, const uint8_t* name, const char* source_path) {
    int32_t fd = -1;
    myaos_posix_stat_t st;
    uint64_t remaining;
    uint32_t first_cluster = 0u;
    uint32_t prev_cluster = 0u;

    if (mya_posix_open(source_path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) {
        return -1;
    }
    if (mya_posix_fstat(fd, &st) != 0 || st.size > 0xffffffffull) {
        (void)mya_posix_close(fd);
        return -1;
    }

    remaining = st.size;
    while (remaining > 0u) {
        uint32_t cluster;
        uint32_t chunk = ctx->cluster_bytes;

        if ((uint64_t)chunk > remaining) {
            chunk = (uint32_t)remaining;
        }
        if (alloc_cluster(ctx, &cluster) != 0) {
            (void)mya_posix_close(fd);
            return -1;
        }
        if (first_cluster == 0u) {
            first_cluster = cluster;
        }
        if (prev_cluster != 0u && fat_write_entry(ctx, prev_cluster, cluster) != 0) {
            (void)mya_posix_close(fd);
            return -1;
        }
        mem_zero(g_cluster, ctx->cluster_bytes);
        if (read_file_chunk(fd, g_cluster, chunk) != 0 ||
            write_cluster(ctx, cluster, g_cluster) != 0) {
            (void)mya_posix_close(fd);
            return -1;
        }
        prev_cluster = cluster;
        remaining -= chunk;
    }
    (void)mya_posix_close(fd);

    if (dir_add_entry(ctx, dir_cluster, name, 0x20u, first_cluster, (uint32_t)st.size) != 0) {
        return -1;
    }
    return 0;
}


static int put_path(myafat_ctx_t* ctx, const char* source_path, const char* fat_path) {
    uint32_t pos = 0u;
    uint32_t dir_cluster = MYAFAT_ROOT_CLUSTER;

    if (!ctx || !source_path || !fat_path || !fat_path[0]) {
        return -1;
    }
    while (fat_path[pos] == '/') {
        pos++;
    }
    while (fat_path[pos]) {
        uint32_t start = pos;
        uint32_t len;
        uint8_t name[11];
        uint8_t is_last;

        while (fat_path[pos] && fat_path[pos] != '/') {
            pos++;
        }
        len = pos - start;
        while (fat_path[pos] == '/') {
            pos++;
        }
        is_last = fat_path[pos] == 0u ? 1u : 0u;
        if (make_short_name(fat_path + start, len, name, is_last ? 0u : 1u) != 0) {
            return -1;
        }
        if (is_last) {
            return put_file_in_dir(ctx, dir_cluster, name, source_path);
        }
        if (create_dir(ctx, dir_cluster, name, &dir_cluster) != 0) {
            return -1;
        }
    }
    return -1;
}


static int prepare_volume(myafat_ctx_t* ctx, uint32_t disk_id, uint64_t start_lba, uint64_t sector_count) {
    if (compute_layout(ctx, disk_id, start_lba, sector_count) != 0) {
        return -1;
    }
    if (format_volume(ctx) != 0) {
        return -1;
    }
    return 0;
}


static int prepare_file_volume(myafat_ctx_t* ctx, int32_t image_fd, uint64_t image_size_bytes, uint64_t start_lba, uint64_t sector_count) {
    if (compute_file_layout(ctx, image_fd, image_size_bytes, start_lba, sector_count) != 0) {
        return -1;
    }
    if (format_volume(ctx) != 0) {
        return -1;
    }
    return 0;
}


static int find_path_entry(const myafat_ctx_t* ctx, const char* fat_path, uint32_t* out_cluster, uint32_t* out_size, uint8_t* out_attr) {
    uint32_t pos = 0u;
    uint32_t dir_cluster = MYAFAT_ROOT_CLUSTER;

    if (!ctx || !fat_path || !fat_path[0]) {
        return -1;
    }
    while (fat_path[pos] == '/') {
        pos++;
    }
    while (fat_path[pos]) {
        uint32_t start = pos;
        uint32_t len;
        uint8_t name[11];
        uint8_t is_last;
        uint32_t entry_cluster = 0u;
        uint32_t entry_size = 0u;
        uint8_t entry_attr = 0u;

        while (fat_path[pos] && fat_path[pos] != '/') {
            pos++;
        }
        len = pos - start;
        while (fat_path[pos] == '/') {
            pos++;
        }
        is_last = fat_path[pos] == 0u ? 1u : 0u;
        if (make_short_name(fat_path + start, len, name, is_last ? 0u : 1u) != 0 ||
            dir_find_entry(ctx, dir_cluster, name, &entry_cluster, &entry_size, &entry_attr) != 0) {
            return -1;
        }
        if (is_last) {
            if (out_cluster) {
                *out_cluster = entry_cluster;
            }
            if (out_size) {
                *out_size = entry_size;
            }
            if (out_attr) {
                *out_attr = entry_attr;
            }
            return 0;
        }
        if ((entry_attr & 0x10u) == 0u) {
            return -1;
        }
        dir_cluster = entry_cluster;
    }
    return -1;
}


static int verify_file_at_path(const myafat_ctx_t* ctx, const char* fat_path, const char* expected) {
    uint32_t file_cluster = 0u;
    uint32_t file_size = 0u;
    uint8_t attr = 0u;

    if (find_path_entry(ctx, fat_path, &file_cluster, &file_size, &attr) != 0 ||
        (attr & 0x20u) == 0u) {
        return -1;
    }
    if (file_size != (uint32_t)mya_strlen(expected) ||
        read_cluster(ctx, file_cluster, g_cluster) != 0 ||
        !mem_eq(g_cluster, (const uint8_t*)expected, file_size)) {
        return -1;
    }
    return 0;
}


static int verify_smoke_volume(const myafat_ctx_t* ctx, const char* boot_text, const char* root_text) {
    uint32_t fat_entry = 0u;

    if (disk_read_sector(ctx, 0u, g_sector) != 0 ||
        g_sector[510u] != 0x55u || g_sector[511u] != 0xAAu ||
        read_le16(g_sector + 11u) != MYAFAT_SECTOR_SIZE ||
        !mem_eq(g_sector + 82u, (const uint8_t*)"FAT32", 5u)) {
        return -1;
    }
    if (fat_read_entry(ctx, MYAFAT_ROOT_CLUSTER, &fat_entry) != 0 || (fat_entry & MYAFAT_EOC) != MYAFAT_EOC) {
        return -1;
    }
    if (verify_file_at_path(ctx, "/EFI/BOOT/BOOTX64.EFI", boot_text) != 0 ||
        verify_file_at_path(ctx, "/ESP.IMG", root_text) != 0) {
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


static int run_smoke(void) {
    const char* boot_text = "myafat-boot-ok\n";
    const char* root_text = "myafat-root-ok\n";
    myafat_ctx_t ctx;
    uint32_t disk_id = MYAOS_INVALID_DISK_ID;

    if (mya_hotplug_ramdisk(MYAFAT_SMOKE_SIZE, MYAFAT_SECTOR_SIZE, &disk_id) != 0) {
        mya_putln("myafat: smoke hotplug failed");
        return 1;
    }
    if (mya_fs_write("/tmp/myafat_boot.efi", boot_text, (uint32_t)mya_strlen(boot_text)) != 0 ||
        mya_fs_write("/tmp/myafat_root.img", root_text, (uint32_t)mya_strlen(root_text)) != 0) {
        mya_putln("myafat: smoke source failed");
        return 1;
    }
    if (prepare_volume(&ctx, disk_id, 0u, MYAFAT_SMOKE_SIZE / MYAFAT_SECTOR_SIZE) != 0) {
        mya_putln("myafat: smoke format failed");
        return 1;
    }
    if (put_path(&ctx, "/tmp/myafat_boot.efi", "/EFI/BOOT/BOOTX64.EFI") != 0 ||
        put_path(&ctx, "/tmp/myafat_root.img", "/ESP.IMG") != 0 ||
        fat_flush_and_mirror(&ctx) != 0 ||
        mya_disk_sync(disk_id) != 0) {
        mya_putln("myafat: smoke put failed");
        return 1;
    }
    if (verify_smoke_volume(&ctx, boot_text, root_text) != 0) {
        mya_putln("myafat: smoke verify failed");
        return 1;
    }
    mya_puts("myafat: smoke disk");
    mya_put_u32(disk_id);
    mya_putln(" ok");
    mya_proc_exit(0);
    return 0;
}


static int run_format(int argc, char** argv) {
    myafat_ctx_t ctx;
    uint32_t disk_id;
    uint64_t start_lba;
    uint64_t sectors;

    if (argc != 6 || !mya_streq(argv[5], "--force")) {
        usage();
        return 1;
    }
    if (parse_u32_arg(argv[2], &disk_id) != 0 ||
        parse_u64_arg(argv[3], &start_lba) != 0 ||
        parse_u64_arg(argv[4], &sectors) != 0) {
        mya_putln("myafat: bad arguments");
        return 1;
    }
    if (prepare_volume(&ctx, disk_id, start_lba, sectors) != 0) {
        mya_putln("myafat: format failed");
        return 1;
    }
    mya_puts("myafat: formatted disk");
    mya_put_u32(disk_id);
    mya_putln(" ok");
    return 0;
}


static int run_esp(int argc, char** argv) {
    myafat_ctx_t ctx;
    uint32_t disk_id;
    uint64_t start_lba;
    uint64_t sectors;

    if (argc != 9 || !mya_streq(argv[8], "--force")) {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[3], &start_lba) != 0 ||
        parse_u64_arg(argv[4], &sectors) != 0) {
        mya_putln("myafat: bad arguments");
        return 1;
    }
    if (resolve_disk_arg(argv[2], start_lba, sectors, &disk_id) != 0) {
        mya_putln("myafat: target disk not found");
        return 1;
    }
    if (prepare_volume(&ctx, disk_id, start_lba, sectors) != 0) {
        mya_putln("myafat: esp format failed");
        return 1;
    }
    if (put_path(&ctx, argv[5], "/EFI/BOOT/BOOTX64.EFI") != 0 ||
        put_path(&ctx, argv[6], "/KERNEL.ELF") != 0 ||
        put_path(&ctx, argv[6], "/EFI/BOOT/KERNEL.ELF") != 0 ||
        put_path(&ctx, argv[7], "/ESP.IMG") != 0 ||
        fat_flush_and_mirror(&ctx) != 0 ||
        mya_disk_sync(disk_id) != 0) {
        mya_putln("myafat: esp put failed");
        return 1;
    }
    mya_puts("myafat: esp disk");
    mya_put_u32(disk_id);
    mya_putln(" ok");
    return 0;
}


static int run_esp_file(int argc, char** argv) {
    myafat_ctx_t ctx;
    int32_t fd = -1;
    uint64_t image_bytes;
    uint64_t start_lba;
    uint64_t sectors;

    if (argc != 10 || !mya_streq(argv[9], "--force")) {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[3], &image_bytes) != 0 ||
        parse_u64_arg(argv[4], &start_lba) != 0 ||
        parse_u64_arg(argv[5], &sectors) != 0) {
        mya_putln("myafat: bad arguments");
        return 1;
    }
    if (mya_posix_open(argv[2], MYAOS_POSIX_O_RDWR, &fd) != 0 || fd < 0) {
        mya_putln("myafat: esp-file open failed");
        return 1;
    }
    if (prepare_file_volume(&ctx, fd, image_bytes, start_lba, sectors) != 0) {
        (void)mya_posix_close(fd);
        mya_putln("myafat: esp-file format failed");
        return 1;
    }
    if (put_path(&ctx, argv[6], "/EFI/BOOT/BOOTX64.EFI") != 0 ||
        put_path(&ctx, argv[7], "/KERNEL.ELF") != 0 ||
        put_path(&ctx, argv[7], "/EFI/BOOT/KERNEL.ELF") != 0 ||
        put_path(&ctx, argv[8], "/ESP.IMG") != 0 ||
        fat_flush_and_mirror(&ctx) != 0 ||
        sync_ctx(&ctx) != 0) {
        (void)mya_posix_close(fd);
        mya_putln("myafat: esp-file put failed");
        return 1;
    }
    if (mya_posix_close(fd) != 0) {
        mya_putln("myafat: esp-file close failed");
        return 1;
    }
    mya_puts("myafat: esp file ");
    mya_puts(argv[2]);
    mya_putln(" ok");
    return 0;
}



int myamkfs_fat32_main(int argc, char** argv) {
    if (argc == 2 && mya_streq(argv[1], "smoke")) {
        return run_smoke();
    }
    if (argc >= 2 && mya_streq(argv[1], "format")) {
        return run_format(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "esp")) {
        return run_esp(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "esp-file")) {
        return run_esp_file(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "iso")) {
        mya_putln("myafat: image assembly belongs in Makefile/myamake");
        usage();
        return 1;
    }
    usage();
    return 1;
}
