#include "../lib/myaos.h"
#include <myafs/ondisk.h>
#include <stdint.h>

#define MYAMKFS_V20_NODE_CAPACITY 16u
#define MYAMKFS_FEATURE_INCOMPAT_EXTENT_DATA 1ull
#define MYAMKFS_POPULATE_COPY_CHUNK 32768u
#define MYAMKFS_POPULATE_WALK_LIST_MAX 256u
#define MYAMKFS_POPULATE_WALK_MAX_DEPTH 32u

static uint8_t g_zero[MYAFS_V2_DEFAULT_BLOCK_SIZE];
static uint8_t g_populate_copy[MYAMKFS_POPULATE_COPY_CHUNK];

typedef struct {
    int32_t fd;
    uint64_t state_offset;
    uint64_t payload_bytes;
    uint64_t extent_data_next;
    uint32_t next_node;
    uint32_t next_extent;
    const char* overlay_bin;
    myafs_state_v2_t state;
} myamkfs_populate_t;

static void usage(void) {
    mya_putln("usage: myamkfs smoke");
    mya_putln("       myamkfs myafs v2 PATH BYTES LABEL --force");
    mya_putln("       myamkfs myafs v2.1 PATH BYTES LABEL --force");
    mya_putln("       myamkfs myafs populate-v2.1 SOURCE PATH BYTES LABEL [OVERLAY_BIN] --force");
    mya_putln("       myamkfs fat32 COMMAND ...");
    mya_putln("       myamkfs rootfs COMMAND ...");
    mya_putln("       myamkfs bootfs COMMAND ...");
    mya_putln("       myamkfs iso9660 COMMAND ...");
}

static void mem_zero(void* ptr, uint32_t size) {
    uint8_t* data = (uint8_t*)ptr;

    for (uint32_t i = 0u; i < size; i++) {
        data[i] = 0u;
    }
}

static void str_copy(char* out, uint32_t out_size, const char* in) {
    uint32_t i = 0u;

    if (!out || out_size == 0u) {
        return;
    }
    if (in) {
        while (i + 1u < out_size && in[i]) {
            out[i] = in[i];
            i++;
        }
    }
    out[i] = '\0';
}

static int mem_eq(const uint8_t* a, const uint8_t* b, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

static int parse_u64_arg(const char* text, uint64_t* out) {
    return !out || mya_strto_u64(text, out) != 0 ? -1 : 0;
}

static uint32_t crc32c_bytes(const void* data, uint32_t size) {
    const uint8_t* bytes = (const uint8_t*)data;
    uint32_t crc = 0xffffffffu;

    for (uint32_t i = 0u; i < size; i++) {
        crc ^= (uint32_t)bytes[i];
        for (uint32_t bit = 0u; bit < 8u; bit++) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1u) ^ (0x82f63b78u & mask);
        }
    }
    return ~crc;
}

static uint64_t align_up_u64(uint64_t value, uint64_t align) {
    if (align == 0u) {
        return value;
    }
    return (value + align - 1u) & ~(align - 1u);
}

static void write_magic8(uint8_t out[8], const char* text) {
    mem_zero(out, 8u);
    for (uint32_t i = 0u; i < 7u && text && text[i]; i++) {
        out[i] = (uint8_t)text[i];
    }
}

static int write_exact(int32_t fd, const void* data, uint32_t size) {
    const uint8_t* bytes = (const uint8_t*)data;
    uint32_t done = 0u;

    while (done < size) {
        uint32_t written = 0u;
        if (mya_posix_write(fd, bytes + done, size - done, &written) != 0 || written == 0u) {
            return -1;
        }
        done += written;
    }
    return 0;
}

static int read_exact(int32_t fd, void* data, uint32_t size) {
    uint8_t* bytes = (uint8_t*)data;
    uint32_t done = 0u;

    while (done < size) {
        uint32_t read = 0u;
        if (mya_posix_read(fd, bytes + done, size - done, &read) != 0 || read == 0u) {
            return -1;
        }
        done += read;
    }
    return 0;
}

static int seek_to(int32_t fd, uint64_t offset) {
    uint64_t next = 0u;

    return mya_posix_lseek(fd, (int64_t)offset, MYAOS_POSIX_SEEK_SET, &next) == 0 && next == offset ? 0 : -1;
}

static int write_at(int32_t fd, uint64_t offset, const void* data, uint32_t size) {
    return seek_to(fd, offset) == 0 && write_exact(fd, data, size) == 0 ? 0 : -1;
}

static int read_at(int32_t fd, uint64_t offset, void* data, uint32_t size) {
    return seek_to(fd, offset) == 0 && read_exact(fd, data, size) == 0 ? 0 : -1;
}

static void fill_uuid(uint8_t out[16]) {
    uint64_t seed = mya_time_ticks();

    for (uint32_t i = 0u; i < 16u; i++) {
        seed = seed * 6364136223846793005ull + 1442695040888963407ull;
        out[i] = (uint8_t)(seed >> 24u);
    }
    out[6] = (uint8_t)((out[6] & 0x0fu) | 0x40u);
    out[8] = (uint8_t)((out[8] & 0x3fu) | 0x80u);
}

static uint64_t state_node_table_bytes(uint8_t extent_data) {
    uint32_t capacity = extent_data ? MYAFS_V2_NODE_CAPACITY : MYAMKFS_V20_NODE_CAPACITY;
    uint32_t record_bytes = extent_data ? (uint32_t)sizeof(myafs_state_node_meta_v2_t)
                                        : (uint32_t)sizeof(myafs_state_node_v2_t);

    return (uint64_t)sizeof(myafs_state_v2_t) + (uint64_t)capacity * (uint64_t)record_bytes;
}

static uint64_t extent_table_offset(void) {
    return state_node_table_bytes(1u);
}

static uint64_t extent_data_offset(void) {
    return align_up_u64(
        extent_table_offset() + (uint64_t)MYAFS_V2_EXTENT_CAPACITY * (uint64_t)sizeof(myafs_extent_record_v2_t),
        MYAFS_V2_DEFAULT_BLOCK_SIZE
    );
}

static uint64_t state_reserved_bytes(uint8_t extent_data) {
    return extent_data ? extent_data_offset() : state_node_table_bytes(0u);
}

static int format_myafs(const char* path, uint64_t image_bytes, const char* label, uint8_t extent_data) {
    const uint64_t block_size = MYAFS_V2_DEFAULT_BLOCK_SIZE;
    const uint64_t boot_blocks = MYAFS_V2_BOOT_BLOCKS;
    const uint64_t super_start = boot_blocks;
    const uint64_t checkpoint_start = super_start + MYAFS_V2_SUPERBLOCK_RING_BLOCKS;
    const uint64_t allocator_start = checkpoint_start + MYAFS_V2_CHECKPOINT_RING_BLOCKS;
    const uint64_t tree_start = allocator_start + MYAFS_V2_ALLOCATOR_AREA_BLOCKS;
    const uint64_t data_start = tree_start + MYAFS_V2_TREE_AREA_BLOCKS;
    uint64_t total_blocks;
    uint64_t recovery_log_start;
    uint64_t payload_bytes;
    uint64_t min_bytes;
    uint16_t minor = extent_data ? 1u : 0u;
    int32_t fd = -1;
    myafs_checkpoint_v2_t checkpoint;
    myafs_superblock_v2_t superblock;
    myafs_state_v2_t state;
    myafs_state_node_meta_v2_t root;
    uint8_t uuid[16];
    int rc = -1;

    if (!path || !path[0] || !label || !label[0] || image_bytes == 0u || image_bytes % block_size != 0u) {
        return -1;
    }
    min_bytes = (data_start + MYAFS_V2_RECOVERY_LOG_BLOCKS) * block_size + state_reserved_bytes(extent_data);
    if (image_bytes < min_bytes) {
        return -1;
    }

    total_blocks = image_bytes / block_size;
    recovery_log_start = total_blocks - MYAFS_V2_RECOVERY_LOG_BLOCKS;
    payload_bytes = (recovery_log_start - data_start) * block_size;
    if (payload_bytes < state_reserved_bytes(extent_data)) {
        return -1;
    }

    if (mya_posix_open(path, MYAOS_POSIX_O_RDWR | MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC, &fd) != 0 || fd < 0 ||
        write_at(fd, image_bytes - 1u, g_zero, 1u) != 0) {
        goto out;
    }

    fill_uuid(uuid);
    mem_zero(&checkpoint, (uint32_t)sizeof(checkpoint));
    write_magic8(checkpoint.magic, MYAFS_CHECKPOINT_MAGIC);
    checkpoint.version_major = MYAFS_ONDISK_VERSION_MAJOR;
    checkpoint.version_minor = minor;
    checkpoint.header_bytes = (uint32_t)sizeof(checkpoint);
    checkpoint.transaction_id = 1u;
    checkpoint.generation = 1u;
    for (uint32_t i = 0u; i < sizeof(uuid); i++) {
        checkpoint.fs_uuid[i] = uuid[i];
    }
    checkpoint.feature_incompat = extent_data ? MYAMKFS_FEATURE_INCOMPAT_EXTENT_DATA : 0u;
    checkpoint.checksum = crc32c_bytes(&checkpoint, (uint32_t)sizeof(checkpoint));
    if (write_at(fd, checkpoint_start * block_size, &checkpoint, (uint32_t)sizeof(checkpoint)) != 0) {
        goto out;
    }

    for (uint32_t copy = 0u; copy < MYAFS_V2_SUPERBLOCK_RING_BLOCKS; copy++) {
        mem_zero(&superblock, (uint32_t)sizeof(superblock));
        write_magic8(superblock.magic, MYAFS_SUPERBLOCK_MAGIC);
        superblock.version_major = MYAFS_ONDISK_VERSION_MAJOR;
        superblock.version_minor = minor;
        superblock.header_bytes = (uint32_t)sizeof(superblock);
        superblock.block_size = (uint32_t)block_size;
        superblock.super_index = copy;
        superblock.total_blocks = total_blocks;
        superblock.boot_start = 0u;
        superblock.boot_blocks = boot_blocks;
        superblock.super_start = super_start;
        superblock.super_count = MYAFS_V2_SUPERBLOCK_RING_BLOCKS;
        superblock.active_checkpoint = 0u;
        superblock.checkpoint_start = checkpoint_start;
        superblock.checkpoint_count = MYAFS_V2_CHECKPOINT_RING_BLOCKS;
        superblock.checkpoint_blocks_per_entry = 1u;
        superblock.allocator_start = allocator_start;
        superblock.allocator_blocks = MYAFS_V2_ALLOCATOR_AREA_BLOCKS;
        superblock.object_tree_start = tree_start;
        superblock.extent_tree_start = tree_start + 1u;
        superblock.directory_tree_start = tree_start + 2u;
        superblock.data_start = data_start;
        superblock.recovery_log_start = recovery_log_start;
        superblock.recovery_log_blocks = MYAFS_V2_RECOVERY_LOG_BLOCKS;
        superblock.snapshot_meta_start = recovery_log_start + MYAFS_V2_RECOVERY_LOG_BLOCKS;
        superblock.snapshot_meta_blocks = 0u;
        for (uint32_t i = 0u; i < sizeof(uuid); i++) {
            superblock.fs_uuid[i] = uuid[i];
        }
        str_copy(superblock.label, (uint32_t)sizeof(superblock.label), label);
        superblock.feature_incompat = extent_data ? MYAMKFS_FEATURE_INCOMPAT_EXTENT_DATA : 0u;
        superblock.generation = 1u;
        superblock.transaction_id = 1u;
        superblock.checksum = crc32c_bytes(&superblock, (uint32_t)sizeof(superblock));
        if (write_at(fd, (super_start + copy) * block_size, &superblock, (uint32_t)sizeof(superblock)) != 0) {
            goto out;
        }
    }

    mem_zero(&state, (uint32_t)sizeof(state));
    write_magic8(state.magic, MYAFS_STATE_MAGIC);
    state.version_major = MYAFS_ONDISK_VERSION_MAJOR;
    state.version_minor = minor;
    state.header_bytes = (uint32_t)sizeof(state);
    state.node_capacity = extent_data ? MYAFS_V2_NODE_CAPACITY : MYAMKFS_V20_NODE_CAPACITY;
    state.node_count = 1u;
    state.node_record_bytes = extent_data ? (uint32_t)sizeof(myafs_state_node_meta_v2_t)
                                          : (uint32_t)sizeof(myafs_state_node_v2_t);
    state.flags = extent_data ? MYAFS_V2_STATE_FLAG_EXTENTS : 0u;
    state.generation = 1u;
    if (extent_data) {
        state.reserved[MYAFS_V2_STATE_EXTENT_RECORD_BYTES_INDEX] = sizeof(myafs_extent_record_v2_t);
        state.reserved[MYAFS_V2_STATE_EXTENT_COUNT_INDEX] = 0u;
        state.reserved[MYAFS_V2_STATE_EXTENT_TABLE_OFFSET_INDEX] = extent_table_offset();
        state.reserved[MYAFS_V2_STATE_EXTENT_DATA_OFFSET_INDEX] = extent_data_offset();
        state.reserved[MYAFS_V2_STATE_EXTENT_DATA_BYTES_INDEX] = 0u;
        state.reserved[MYAFS_V2_STATE_EXTENT_CHUNK_SIZE_INDEX] = MYAFS_V2_EXTENT_CHUNK_BYTES;
    }
    mem_zero(&root, (uint32_t)sizeof(root));
    root.used = 1u;
    root.is_dir = 1u;
    root.path[0] = '/';
    root.path[1] = '\0';
    if (write_at(fd, data_start * block_size, &state, (uint32_t)sizeof(state)) != 0 ||
        write_at(fd, data_start * block_size + (uint64_t)sizeof(state), &root, (uint32_t)sizeof(root)) != 0) {
        goto out;
    }

    rc = 0;
out:
    if (fd >= 0 && mya_posix_close(fd) != 0) {
        rc = -1;
    }
    return rc;
}

static int verify_myafs(const char* path, uint64_t expected_bytes, uint8_t extent_data) {
    int32_t fd = -1;
    myaos_posix_stat_t st;
    myafs_superblock_v2_t superblock;
    myafs_state_v2_t state;
    uint64_t data_start;
    int rc = -1;

    if (!path || mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0 ||
        mya_posix_fstat(fd, &st) != 0 || st.size != expected_bytes) {
        mya_putln("myamkfs: verify stat failed");
        goto out;
    }
    if (read_at(fd, (uint64_t)MYAFS_V2_SB_BLOCK * MYAFS_V2_DEFAULT_BLOCK_SIZE, &superblock, (uint32_t)sizeof(superblock)) != 0) {
        mya_putln("myamkfs: verify superblock read failed");
        goto out;
    }
    if (!mem_eq(superblock.magic, (const uint8_t*)MYAFS_SUPERBLOCK_MAGIC, 7u) ||
        superblock.version_major != MYAFS_ONDISK_VERSION_MAJOR ||
        superblock.version_minor != (extent_data ? 1u : 0u) ||
        superblock.feature_incompat != (extent_data ? MYAMKFS_FEATURE_INCOMPAT_EXTENT_DATA : 0u)) {
        mya_putln("myamkfs: verify superblock fields failed");
        goto out;
    }
    data_start = superblock.data_start * (uint64_t)superblock.block_size;
    if (read_at(fd, data_start, &state, (uint32_t)sizeof(state)) != 0) {
        mya_putln("myamkfs: verify state read failed");
        goto out;
    }
    if (!mem_eq(state.magic, (const uint8_t*)MYAFS_STATE_MAGIC, 7u) ||
        state.version_minor != (extent_data ? 1u : 0u) || state.node_count != 1u ||
        state.node_record_bytes != (extent_data ? sizeof(myafs_state_node_meta_v2_t) : sizeof(myafs_state_node_v2_t)) ||
        state.flags != (extent_data ? MYAFS_V2_STATE_FLAG_EXTENTS : 0u)) {
        mya_putln("myamkfs: verify state fields failed");
        goto out;
    }
    rc = 0;
out:
    if (fd >= 0) {
        (void)mya_posix_close(fd);
    }
    return rc;
}

static uint32_t text_len(const char* text) {
    uint32_t len = 0u;

    while (text && text[len]) {
        len++;
    }
    return len;
}

static int text_starts_with(const char* text, const char* prefix) {
    uint32_t i = 0u;

    while (text && prefix && prefix[i]) {
        if (text[i] != prefix[i]) {
            return 0;
        }
        i++;
    }
    return prefix && prefix[i] == '\0';
}

static int text_has_char(const char* text, char wanted) {
    for (uint32_t i = 0u; text && text[i]; i++) {
        if (text[i] == wanted) {
            return 1;
        }
    }
    return 0;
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

static int skip_live_root_child(const char* name, uint8_t type) {
    if (!name || !name[0] || mya_streq(name, ".") || mya_streq(name, "..") || type == MYAOS_NODE_MOUNT) {
        return 1;
    }
    return mya_streq(name, "boot") || mya_streq(name, "sys") || mya_streq(name, "tmp") ||
           mya_streq(name, "ram") || mya_streq(name, "run") || mya_streq(name, "mya") ||
           mya_streq(name, "out");
}

static int populate_write_node(
    myamkfs_populate_t* ctx,
    const char* image_path,
    uint8_t is_dir,
    uint32_t size,
    uint16_t flags,
    uint32_t* out_index
) {
    myafs_state_node_meta_v2_t node;
    uint64_t offset;

    if (!ctx || !image_path || text_len(image_path) >= MYAFS_V2_NODE_PATH_MAX ||
        ctx->next_node >= MYAFS_V2_NODE_CAPACITY) {
        return -1;
    }
    mem_zero(&node, (uint32_t)sizeof(node));
    node.used = 1u;
    node.is_dir = is_dir;
    node.flags = flags;
    node.size = size;
    str_copy(node.path, (uint32_t)sizeof(node.path), image_path);
    offset = ctx->state_offset + (uint64_t)sizeof(myafs_state_v2_t) +
             (uint64_t)ctx->next_node * (uint64_t)sizeof(node);
    if (write_at(ctx->fd, offset, &node, (uint32_t)sizeof(node)) != 0) {
        return -1;
    }
    if (out_index) {
        *out_index = ctx->next_node;
    }
    ctx->next_node++;
    return 0;
}

static int populate_copy_file(myamkfs_populate_t* ctx, const char* source_path, const char* image_path) {
    myaos_posix_stat_t st;
    char overlay_path[MYAOS_PATH_MAX];
    int32_t input = -1;
    uint32_t node_index;
    uint64_t file_offset = 0u;
    int overlay_opened = 0;
    int rc = -1;

    if (!ctx || !source_path || !image_path) {
        goto out;
    }
    if (ctx->overlay_bin && text_starts_with(image_path, "/bin/") &&
        !text_has_char(image_path + 5u, '/')) {
        if (join_path(ctx->overlay_bin, image_path + 5u, overlay_path, sizeof(overlay_path)) == 0 &&
            mya_posix_open(overlay_path, MYAOS_POSIX_O_RDONLY, &input) == 0 && input >= 0) {
            overlay_opened = 1;
        }
    }
    if (!overlay_opened && (mya_posix_open(source_path, MYAOS_POSIX_O_RDONLY, &input) != 0 || input < 0)) {
        goto out;
    }
    if (mya_posix_fstat(input, &st) != 0 || st.size > 0xffffffffull) {
        goto out;
    }
    if (populate_write_node(
            ctx,
            image_path,
            0u,
            (uint32_t)st.size,
            st.size > 0u ? MYAFS_V2_NODE_FLAG_EXTENTS : 0u,
            &node_index
        ) != 0) {
        goto out;
    }
    while (file_offset < st.size) {
        myafs_extent_record_v2_t extent;
        uint64_t extent_offset;
        uint32_t extent_size = (uint32_t)(st.size - file_offset);
        uint32_t copied = 0u;

        if (extent_size > MYAFS_V2_EXTENT_CHUNK_BYTES) {
            extent_size = MYAFS_V2_EXTENT_CHUNK_BYTES;
        }
        extent_offset = align_up_u64(ctx->extent_data_next, MYAFS_V2_DEFAULT_BLOCK_SIZE);
        if (ctx->next_extent >= MYAFS_V2_EXTENT_CAPACITY ||
            extent_offset + align_up_u64(extent_size, MYAFS_V2_DEFAULT_BLOCK_SIZE) > ctx->payload_bytes) {
            goto out;
        }
        while (copied < extent_size) {
            uint32_t got = 0u;
            uint32_t want = extent_size - copied;

            if (want > sizeof(g_populate_copy)) {
                want = sizeof(g_populate_copy);
            }
            if (mya_posix_read(input, g_populate_copy, want, &got) != 0 || got == 0u ||
                write_at(ctx->fd, ctx->state_offset + extent_offset + copied, g_populate_copy, got) != 0) {
                goto out;
            }
            copied += got;
        }
        mem_zero(&extent, (uint32_t)sizeof(extent));
        extent.node_index = node_index;
        extent.chunk_index = (uint32_t)(file_offset / MYAFS_V2_EXTENT_CHUNK_BYTES);
        extent.file_offset = file_offset;
        extent.data_offset = extent_offset;
        extent.data_size = extent_size;
        if (write_at(
                ctx->fd,
                ctx->state_offset + extent_table_offset() +
                    (uint64_t)ctx->next_extent * (uint64_t)sizeof(extent),
                &extent,
                (uint32_t)sizeof(extent)
            ) != 0) {
            goto out;
        }
        ctx->next_extent++;
        ctx->extent_data_next = extent_offset + align_up_u64(extent_size, MYAFS_V2_DEFAULT_BLOCK_SIZE);
        file_offset += extent_size;
    }
    rc = 0;
out:
    if (input >= 0) {
        (void)mya_posix_close(input);
    }
    return rc;
}

static int populate_tree(
    myamkfs_populate_t* ctx,
    const char* source_path,
    const char* image_path,
    uint32_t depth,
    uint8_t filter_live_root
) {
    myaos_dirent_t entries[MYAMKFS_POPULATE_WALK_LIST_MAX];
    uint32_t count = 0u;

    if (!ctx || !source_path || !image_path || depth == 0u) {
        return -1;
    }
    if (mya_fs_list(source_path, entries, MYAMKFS_POPULATE_WALK_LIST_MAX, &count) != 0 ||
        count >= MYAMKFS_POPULATE_WALK_LIST_MAX) {
        mya_puts("myamkfs: populate list failed ");
        mya_putln(source_path);
        return -1;
    }
    for (uint32_t i = 0u; i < count; i++) {
        char source_child[MYAOS_PATH_MAX];
        char image_child[MYAOS_PATH_MAX];

        if ((filter_live_root && skip_live_root_child(entries[i].name, entries[i].type)) ||
            mya_streq(entries[i].name, ".") || mya_streq(entries[i].name, "..") ||
            entries[i].type == MYAOS_NODE_MOUNT) {
            continue;
        }
        if (join_path(source_path, entries[i].name, source_child, sizeof(source_child)) != 0 ||
            join_path(image_path, entries[i].name, image_child, sizeof(image_child)) != 0) {
            mya_putln("myamkfs: populate path failed");
            return -1;
        }
        if (entries[i].type == MYAOS_NODE_DIR) {
            if (populate_write_node(ctx, image_child, 1u, 0u, 0u, NULL) != 0 ||
                populate_tree(ctx, source_child, image_child, depth - 1u, 0u) != 0) {
                mya_puts("myamkfs: populate directory failed ");
                mya_putln(image_child);
                return -1;
            }
        } else if (entries[i].type == MYAOS_NODE_FILE && populate_copy_file(ctx, source_child, image_child) != 0) {
            mya_puts("myamkfs: populate file failed ");
            mya_putln(image_child);
            return -1;
        }
    }
    return 0;
}

static int populate_myafs_v21(
    const char* source_dir,
    const char* path,
    uint64_t image_bytes,
    const char* label,
    const char* overlay_bin
) {
    myafs_superblock_v2_t superblock;
    myamkfs_populate_t ctx;
    int32_t fd = -1;
    int rc = -1;

    if (!source_dir || !source_dir[0] || !path || !label ||
        format_myafs(path, image_bytes, label, 1u) != 0) {
        mya_putln("myamkfs: populate format failed");
        goto out;
    }
    if (mya_posix_open(path, MYAOS_POSIX_O_RDWR, &fd) != 0 || fd < 0) {
        mya_putln("myamkfs: populate open failed");
        goto out;
    }
    if (read_at(fd, (uint64_t)MYAFS_V2_SB_BLOCK * MYAFS_V2_DEFAULT_BLOCK_SIZE, &superblock, (uint32_t)sizeof(superblock)) != 0) {
        mya_putln("myamkfs: populate superblock read failed");
        goto out;
    }
    mem_zero(&ctx, (uint32_t)sizeof(ctx));
    ctx.fd = fd;
    ctx.state_offset = superblock.data_start * (uint64_t)superblock.block_size;
    ctx.payload_bytes = (superblock.recovery_log_start - superblock.data_start) * (uint64_t)superblock.block_size;
    ctx.extent_data_next = extent_data_offset();
    ctx.next_node = 1u;
    ctx.next_extent = 0u;
    ctx.overlay_bin = overlay_bin;
    if (read_at(fd, ctx.state_offset, &ctx.state, (uint32_t)sizeof(ctx.state)) != 0) {
        mya_putln("myamkfs: populate state read failed");
        goto out;
    }
    if (populate_tree(&ctx, source_dir, "/", MYAMKFS_POPULATE_WALK_MAX_DEPTH, mya_streq(source_dir, "/") ? 1u : 0u) != 0) {
        goto out;
    }
    ctx.state.node_count = ctx.next_node;
    ctx.state.reserved[MYAFS_V2_STATE_EXTENT_COUNT_INDEX] = ctx.next_extent;
    ctx.state.reserved[MYAFS_V2_STATE_EXTENT_DATA_BYTES_INDEX] =
        ctx.extent_data_next > extent_data_offset() ? ctx.extent_data_next - extent_data_offset() : 0u;
    if (write_at(fd, ctx.state_offset, &ctx.state, (uint32_t)sizeof(ctx.state)) != 0) {
        mya_putln("myamkfs: populate state write failed");
        goto out;
    }
    rc = 0;
out:
    if (fd >= 0 && mya_posix_close(fd) != 0) {
        rc = -1;
    }
    return rc;
}

static int verify_populated_myafs_v21(const char* path, uint64_t expected_bytes) {
    int32_t fd = -1;
    myaos_posix_stat_t st;
    myafs_superblock_v2_t superblock;
    myafs_state_v2_t state;
    uint64_t state_offset;
    int rc = -1;

    if (!path || mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0 ||
        mya_posix_fstat(fd, &st) != 0 || st.size != expected_bytes ||
        read_at(fd, (uint64_t)MYAFS_V2_SB_BLOCK * MYAFS_V2_DEFAULT_BLOCK_SIZE, &superblock, (uint32_t)sizeof(superblock)) != 0 ||
        !mem_eq(superblock.magic, (const uint8_t*)MYAFS_SUPERBLOCK_MAGIC, 7u) ||
        superblock.version_minor != 1u ||
        superblock.feature_incompat != MYAMKFS_FEATURE_INCOMPAT_EXTENT_DATA) {
        goto out;
    }
    state_offset = superblock.data_start * (uint64_t)superblock.block_size;
    if (read_at(fd, state_offset, &state, (uint32_t)sizeof(state)) != 0 ||
        !mem_eq(state.magic, (const uint8_t*)MYAFS_STATE_MAGIC, 7u) ||
        state.node_count == 0u || state.node_count > MYAFS_V2_NODE_CAPACITY ||
        state.node_record_bytes != sizeof(myafs_state_node_meta_v2_t) ||
        state.flags != MYAFS_V2_STATE_FLAG_EXTENTS ||
        state.reserved[MYAFS_V2_STATE_EXTENT_COUNT_INDEX] > MYAFS_V2_EXTENT_CAPACITY) {
        goto out;
    }
    rc = 0;
out:
    if (fd >= 0) {
        (void)mya_posix_close(fd);
    }
    return rc;
}

static int verify_populate_overlay_smoke(const char* path) {
    int32_t fd = -1;
    myafs_superblock_v2_t superblock;
    myafs_state_v2_t state;
    myafs_state_node_meta_v2_t node;
    myafs_extent_record_v2_t extent;
    uint64_t state_offset;
    uint64_t data_offset;
    uint32_t found_node = 0u;
    const char expected[] = "fresh-stage2";
    int rc = -1;

    if (!path || mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0 ||
        read_at(fd, (uint64_t)MYAFS_V2_SB_BLOCK * MYAFS_V2_DEFAULT_BLOCK_SIZE, &superblock, (uint32_t)sizeof(superblock)) != 0) {
        goto out;
    }
    state_offset = superblock.data_start * (uint64_t)superblock.block_size;
    if (read_at(fd, state_offset, &state, (uint32_t)sizeof(state)) != 0) {
        goto out;
    }
    for (uint32_t i = 0u; i < state.node_count; i++) {
        uint64_t node_offset = state_offset + (uint64_t)sizeof(state) +
            (uint64_t)i * (uint64_t)sizeof(node);
        if (read_at(fd, node_offset, &node, (uint32_t)sizeof(node)) != 0) {
            goto out;
        }
        if (node.used && !node.is_dir && mya_streq(node.path, "/bin/stage2.elf")) {
            found_node = i;
            break;
        }
    }
    if (found_node == 0u ||
        read_at(fd, state_offset + extent_table_offset(), &extent, (uint32_t)sizeof(extent)) != 0 ||
        extent.node_index != found_node || extent.data_size != sizeof(expected) - 1u) {
        goto out;
    }
    data_offset = state_offset + extent.data_offset;
    if (read_at(fd, data_offset, g_populate_copy, extent.data_size) != 0 ||
        !mem_eq(g_populate_copy, (const uint8_t*)expected, extent.data_size)) {
        goto out;
    }
    rc = 0;
out:
    if (fd >= 0) {
        (void)mya_posix_close(fd);
    }
    return rc;
}

static int ensure_directory(const char* path) {
    myaos_dirent_t entry;
    uint32_t count = 0u;

    if (mya_fs_mkdir(path) == 0) {
        return 0;
    }
    return mya_fs_list(path, &entry, 1u, &count) == 0 ? 0 : -1;
}

static int run_populate_v21(int argc, char** argv) {
    uint64_t bytes;
    const char* overlay_bin = NULL;

    if (argc == 9 && mya_streq(argv[8], "--force")) {
        overlay_bin = argv[7];
    } else if (argc != 8 || !mya_streq(argv[7], "--force")) {
        usage();
        return 1;
    }
    if (!mya_streq(argv[1], "myafs") || !mya_streq(argv[2], "populate-v2.1") ||
        parse_u64_arg(argv[5], &bytes) != 0 ||
        populate_myafs_v21(argv[3], argv[4], bytes, argv[6], overlay_bin) != 0 ||
        verify_populated_myafs_v21(argv[4], bytes) != 0) {
        mya_putln("myamkfs: MyaFS v2.1 population failed");
        return 1;
    }
    mya_puts("myamkfs: MyaFS v2.1 populated ");
    mya_puts(argv[4]);
    mya_putln(" ok");
    return 0;
}

static int run_format(int argc, char** argv) {
    uint64_t bytes;
    uint8_t extent_data;

    if (argc != 7 || !mya_streq(argv[1], "myafs") || !mya_streq(argv[6], "--force")) {
        usage();
        return 1;
    }
    if (mya_streq(argv[2], "v2")) {
        extent_data = 0u;
    } else if (mya_streq(argv[2], "v2.1")) {
        extent_data = 1u;
    } else {
        usage();
        return 1;
    }
    if (parse_u64_arg(argv[4], &bytes) != 0 ||
        format_myafs(argv[3], bytes, argv[5], extent_data) != 0 ||
        verify_myafs(argv[3], bytes, extent_data) != 0) {
        mya_putln("myamkfs: format failed");
        return 1;
    }
    mya_puts("myamkfs: myafs ");
    mya_puts(argv[2]);
    mya_puts(" ");
    mya_puts(argv[3]);
    mya_putln(" ok");
    return 0;
}

static int run_smoke(void) {
    const uint64_t bytes = 16ull * 1024ull * 1024ull;
    const char stale[] = "stale";
    const char fresh[] = "fresh-stage2";

    if (format_myafs("/tmp/myamkfs-v2.img", bytes, "MyaV20", 0u) != 0) {
        mya_putln("myamkfs: smoke v2 format failed");
        return 1;
    }
    if (verify_myafs("/tmp/myamkfs-v2.img", bytes, 0u) != 0) {
        mya_putln("myamkfs: smoke v2 verify failed");
        return 1;
    }
    if (format_myafs("/tmp/myamkfs-v21.img", bytes, "MyaV21", 1u) != 0) {
        mya_putln("myamkfs: smoke v2.1 format failed");
        return 1;
    }
    if (verify_myafs("/tmp/myamkfs-v21.img", bytes, 1u) != 0) {
        mya_putln("myamkfs: smoke v2.1 verify failed");
        return 1;
    }
    if (mya_fs_remove("/tmp/myamkfs-v2.img") != 0 ||
        mya_fs_remove("/tmp/myamkfs-v21.img") != 0) {
        mya_putln("myamkfs: smoke temporary image cleanup failed");
        return 1;
    }
    if (ensure_directory("/home/myamkfs-smoke-source") != 0 ||
        ensure_directory("/home/myamkfs-smoke-source/bin") != 0 ||
        ensure_directory("/home/myamkfs-smoke-overlay") != 0) {
        mya_putln("myamkfs: smoke staging directories failed");
        return 1;
    }
    if (mya_fs_write("/home/myamkfs-smoke-source/bin/stage2.elf", stale, sizeof(stale) - 1u) != 0 ||
        mya_fs_write("/home/myamkfs-smoke-overlay/stage2.elf", fresh, sizeof(fresh) - 1u) != 0) {
        mya_putln("myamkfs: smoke staging write failed");
        return 1;
    }
    if (populate_myafs_v21("/home/myamkfs-smoke-source", "/tmp/myamkfs-pop-v21.img", bytes, "MyaStage", "/home/myamkfs-smoke-overlay") != 0) {
        mya_putln("myamkfs: smoke v2.1 populate failed");
        return 1;
    }
    if (verify_populated_myafs_v21("/tmp/myamkfs-pop-v21.img", bytes) != 0) {
        mya_putln("myamkfs: smoke v2.1 populated verify failed");
        return 1;
    }
    if (verify_populate_overlay_smoke("/tmp/myamkfs-pop-v21.img") != 0) {
        mya_putln("myamkfs: smoke overlay verify failed");
        return 1;
    }
    mya_putln("myamkfs: smoke v2 v2.1 populate ok");
    return 0;
}

static int myamkfs_myafs_main(int argc, char** argv) {
    if (argc == 2 && mya_streq(argv[1], "smoke")) {
        return run_smoke();
    }
    if (argc >= 2 && mya_streq(argv[1], "myafs")) {
        if (argc >= 3 && mya_streq(argv[2], "populate-v2.1")) {
            return run_populate_v21(argc, argv);
        }
        return run_format(argc, argv);
    }
    usage();
    return 1;
}

int myamkfs_fat32_main(int argc, char** argv);
int myamkfs_rootfs_main(int argc, char** argv);
int myamkfs_bootfs_main(int argc, char** argv);
int myamkfs_iso9660_main(int argc, char** argv);

int program_main(int argc, char** argv) {
    if (argc == 2 && mya_streq(argv[1], "smoke")) {
        return myamkfs_myafs_main(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "myafs")) {
        if (argc == 3 && mya_streq(argv[2], "smoke")) {
            return run_smoke();
        }
        return myamkfs_myafs_main(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "fat32")) {
        return myamkfs_fat32_main(argc - 1, argv + 1);
    }
    if (argc >= 2 && mya_streq(argv[1], "rootfs")) {
        return myamkfs_rootfs_main(argc - 1, argv + 1);
    }
    if (argc >= 2 && mya_streq(argv[1], "bootfs")) {
        return myamkfs_bootfs_main(argc - 1, argv + 1);
    }
    if (argc >= 2 && mya_streq(argv[1], "iso9660")) {
        return myamkfs_iso9660_main(argc - 1, argv + 1);
    }
    usage();
    return 1;
}
