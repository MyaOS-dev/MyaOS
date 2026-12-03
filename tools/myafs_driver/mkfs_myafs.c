#if !defined(_WIN32)
#ifndef _POSIX_C_SOURCE
#define _POSIX_C_SOURCE 200809L
#endif
#endif

#include "myafs_driver.h"
#include "../../include/myafs/ondisk.h"

#include <errno.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>

#if defined(_WIN32)
#include <process.h>
#define getpid _getpid
#else
#include <sys/stat.h>
#include <unistd.h>
#if defined(__linux__)
#include <linux/fs.h>
#include <sys/ioctl.h>
#endif
#endif

static int str_eq(const char* a, const char* b) {
    size_t i = 0;
    while (a[i] && b[i]) {
        if (a[i] != b[i]) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

static int str_eq_ci(const char* a, const char* b) {
    size_t i = 0;

    while (a[i] && b[i]) {
        char ca = a[i];
        char cb = b[i];
        if (ca >= 'A' && ca <= 'Z') {
            ca = (char)(ca - 'A' + 'a');
        }
        if (cb >= 'A' && cb <= 'Z') {
            cb = (char)(cb - 'A' + 'a');
        }
        if (ca != cb) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

static size_t str_len(const char* s) {
    size_t n = 0;
    while (s && s[n]) {
        n++;
    }
    return n;
}

static void str_copy(char* dst, const char* src, size_t dst_size) {
    size_t i = 0;
    if (dst_size == 0) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }
    while (i + 1 < dst_size && src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static int parse_u64(const char* text, uint64_t* out) {
    uint64_t value = 0;
    size_t i = 0;

    if (!text || !text[0] || !out) {
        return -1;
    }

    while (text[i]) {
        char c = text[i];
        if (c < '0' || c > '9') {
            return -1;
        }
        if (value > (UINT64_MAX / 10u)) {
            return -1;
        }
        value = value * 10u + (uint64_t)(c - '0');
        i++;
    }

    *out = value;
    return 0;
}

typedef struct {
    int is_block_device;
    uint64_t byte_size;
} mkfs_target_info_t;

static int probe_target(const char* path, mkfs_target_info_t* out) {
    if (!path || !out) {
        return -1;
    }

    out->is_block_device = 0;
    out->byte_size = 0;

#if !defined(_WIN32)
    {
        struct stat st;
        if (stat(path, &st) != 0) {
            return 0;
        }
        if (S_ISBLK(st.st_mode)) {
            out->is_block_device = 1;
        }
    }
#endif

#if defined(__linux__)
    if (out->is_block_device) {
        FILE* fp = fopen(path, "rb");
        if (fp) {
            int fd = fileno(fp);
            unsigned long long bytes = 0;
            if (fd >= 0 && ioctl(fd, BLKGETSIZE64, &bytes) == 0) {
                out->byte_size = (uint64_t)bytes;
            }
            fclose(fp);
        }
    }
#endif

    return 0;
}

static int path_is_mounted(const char* path) {
#if defined(__linux__)
    FILE* fp;
    char line[1024];

    if (!path || !path[0]) {
        return 0;
    }

    fp = fopen("/proc/mounts", "r");
    if (!fp) {
        return 0;
    }

    while (fgets(line, sizeof(line), fp)) {
        char dev[512];
        char mnt[512];
        if (sscanf(line, "%511s %511s", dev, mnt) == 2) {
            if (strcmp(dev, path) == 0) {
                fclose(fp);
                return 1;
            }
        }
    }

    fclose(fp);
#else
    (void)path;
#endif
    return 0;
}

static uint32_t crc32c_bytes(const void* data, size_t size) {
    const uint8_t* p = (const uint8_t*)data;
    uint32_t crc = 0xffffffffu;

    for (size_t i = 0; i < size; i++) {
        crc ^= (uint32_t)p[i];
        for (uint32_t b = 0; b < 8u; b++) {
            uint32_t mask = (uint32_t)-(int32_t)(crc & 1u);
            crc = (crc >> 1u) ^ (0x82f63b78u & mask);
        }
    }

    return ~crc;
}

static void fill_uuid(uint8_t out[16]) {
    FILE* urandom = fopen("/dev/urandom", "rb");
    size_t got = 0;

    if (urandom) {
        got = fread(out, 1u, 16u, urandom);
        fclose(urandom);
    }

    if (got != 16u) {
        uint64_t t = (uint64_t)time(NULL);
        uint64_t mix = (uint64_t)(uintptr_t)&out ^ ((uint64_t)getpid() << 32u);
        for (uint32_t i = 0; i < 16u; i++) {
            t = (t * 6364136223846793005ull) + 1ull + mix;
            out[i] = (uint8_t)(t >> 24u);
        }
    }

    out[6] = (uint8_t)((out[6] & 0x0fu) | 0x40u);
    out[8] = (uint8_t)((out[8] & 0x3fu) | 0x80u);
}

static uint64_t now_unix_ns(void) {
    time_t t = time(NULL);
    if (t < 0) {
        return 0;
    }
    return (uint64_t)t * 1000000000ull;
}

static void write_magic8(uint8_t out[8], const char* magic7) {
    memset(out, 0, 8u);
    if (magic7) {
        size_t len = str_len(magic7);
        if (len > 8u) {
            len = 8u;
        }
        memcpy(out, magic7, len);
    }
}

static int file_seek_abs(FILE* fp, uint64_t offset) {
#if defined(_WIN32)
    return _fseeki64(fp, (__int64)offset, SEEK_SET);
#else
    if (offset > (uint64_t)LONG_MAX) {
        return -1;
    }
    return fseek(fp, (long)offset, SEEK_SET);
#endif
}

static int write_block_struct(
    FILE* fp,
    uint64_t block_index,
    uint32_t block_size,
    const void* obj,
    size_t obj_size
) {
    uint8_t* block_buf;

    if (!fp || !obj || obj_size > block_size) {
        return -1;
    }

    block_buf = (uint8_t*)calloc(1u, block_size);
    if (!block_buf) {
        return -1;
    }
    memcpy(block_buf, obj, obj_size);

    if (file_seek_abs(fp, block_index * (uint64_t)block_size) != 0) {
        free(block_buf);
        return -1;
    }
    if (fwrite(block_buf, 1u, block_size, fp) != block_size) {
        free(block_buf);
        return -1;
    }
    free(block_buf);
    return 0;
}

static int zero_blocks(FILE* fp, uint64_t first_block, uint64_t block_count, uint32_t block_size) {
    uint8_t* zero;

    if (!fp || block_size == 0u) {
        return -1;
    }
    if (block_count == 0u) {
        return 0;
    }

    zero = (uint8_t*)calloc(1u, block_size);
    if (!zero) {
        return -1;
    }

    for (uint64_t i = 0; i < block_count; i++) {
        if (file_seek_abs(fp, (first_block + i) * (uint64_t)block_size) != 0) {
            free(zero);
            return -1;
        }
        if (fwrite(zero, 1u, block_size, fp) != block_size) {
            free(zero);
            return -1;
        }
    }

    free(zero);
    return 0;
}

static void trim_line_end(char* text) {
    size_t len = str_len(text);
    while (len > 0u && (text[len - 1u] == '\n' || text[len - 1u] == '\r')) {
        len--;
    }
    text[len] = '\0';
}

static int myafs_path_is_valid_char(char c) {
    return c >= 32 && c <= 126;
}

static int normalize_myafs_path(const char* in, char* out, size_t out_size) {
    size_t in_i = 0u;
    size_t out_i = 0u;

    if (!in || !out || out_size < 2u || in[0] != '/') {
        return -1;
    }

    out[out_i++] = '/';
    while (in[in_i] == '/') {
        in_i++;
    }

    while (in[in_i]) {
        size_t seg_begin = in_i;
        size_t seg_len;

        while (in[in_i] && in[in_i] != '/') {
            if (!myafs_path_is_valid_char(in[in_i])) {
                return -1;
            }
            in_i++;
        }
        seg_len = in_i - seg_begin;
        if (seg_len == 0u) {
            while (in[in_i] == '/') {
                in_i++;
            }
            continue;
        }

        if (seg_len == 1u && in[seg_begin] == '.') {
            while (in[in_i] == '/') {
                in_i++;
            }
            continue;
        }
        if (seg_len == 2u && in[seg_begin] == '.' && in[seg_begin + 1u] == '.') {
            return -1;
        }

        if (out_i > 1u) {
            if (out_i + 1u >= out_size) {
                return -1;
            }
            out[out_i++] = '/';
        }
        if (out_i + seg_len >= out_size) {
            return -1;
        }
        for (size_t j = 0u; j < seg_len; j++) {
            out[out_i++] = in[seg_begin + j];
        }

        while (in[in_i] == '/') {
            in_i++;
        }
    }

    out[out_i] = '\0';
    return 0;
}

static int get_parent_path(const char* path, char* out_parent, size_t out_size) {
    size_t len;
    size_t cut;

    if (!path || path[0] != '/' || !out_parent || out_size < 2u || str_eq(path, "/")) {
        return -1;
    }

    len = str_len(path);
    cut = len;
    while (cut > 0u && path[cut - 1u] != '/') {
        cut--;
    }

    if (cut == 0u) {
        return -1;
    }
    if (cut == 1u) {
        str_copy(out_parent, "/", out_size);
        return 0;
    }
    if (cut >= out_size) {
        return -1;
    }

    for (size_t i = 0u; i < cut - 1u; i++) {
        out_parent[i] = path[i];
    }
    out_parent[cut - 1u] = '\0';
    return 0;
}

static uint64_t align_up_u64(uint64_t value, uint64_t align) {
    if (align == 0u) {
        return value;
    }
    return (value + align - 1u) & ~(align - 1u);
}

static uint64_t v2_extent_table_offset(void) {
    return (uint64_t)sizeof(myafs_state_v2_t) +
           (uint64_t)MYAFS_V2_NODE_CAPACITY * (uint64_t)sizeof(myafs_state_node_meta_v2_t);
}

static uint64_t v2_extent_data_offset(void) {
    return align_up_u64(
        v2_extent_table_offset() +
            (uint64_t)MYAFS_V2_EXTENT_CAPACITY * (uint64_t)sizeof(myafs_extent_record_v2_t),
        MYAFS_V2_DEFAULT_BLOCK_SIZE
    );
}

static int state_find_node(const myafs_state_node_meta_v2_t* nodes, const char* path) {
    for (uint32_t i = 0u; i < MYAFS_V2_NODE_CAPACITY; i++) {
        if (nodes[i].used && str_eq(nodes[i].path, path)) {
            return (int)i;
        }
    }
    return -1;
}

static int state_alloc_node(myafs_state_node_meta_v2_t* nodes) {
    for (uint32_t i = 0u; i < MYAFS_V2_NODE_CAPACITY; i++) {
        if (!nodes[i].used) {
            return (int)i;
        }
    }
    return -1;
}

static uint32_t state_count_used(const myafs_state_node_meta_v2_t* nodes) {
    uint32_t used = 0u;
    for (uint32_t i = 0u; i < MYAFS_V2_NODE_CAPACITY; i++) {
        if (nodes[i].used) {
            used++;
        }
    }
    return used;
}

static int state_ensure_dir(myafs_state_node_meta_v2_t* nodes, const char* dir_path) {
    char norm[MYAFS_V2_NODE_PATH_MAX];
    char partial[MYAFS_V2_NODE_PATH_MAX];
    size_t in_i;
    size_t out_i = 1u;

    if (normalize_myafs_path(dir_path, norm, sizeof(norm)) != 0) {
        return -1;
    }

    partial[0] = '/';
    partial[1] = '\0';
    if (str_eq(norm, "/")) {
        return 0;
    }

    in_i = 1u;
    while (norm[in_i]) {
        size_t seg_begin = in_i;
        size_t seg_len;
        int idx;

        while (norm[in_i] && norm[in_i] != '/') {
            in_i++;
        }
        seg_len = in_i - seg_begin;
        if (seg_len == 0u) {
            if (norm[in_i] == '/') {
                in_i++;
            }
            continue;
        }

        if (out_i > 1u) {
            if (out_i + 1u >= sizeof(partial)) {
                return -1;
            }
            partial[out_i++] = '/';
        }
        if (out_i + seg_len >= sizeof(partial)) {
            return -1;
        }
        for (size_t j = 0u; j < seg_len; j++) {
            partial[out_i++] = norm[seg_begin + j];
        }
        partial[out_i] = '\0';

        idx = state_find_node(nodes, partial);
        if (idx < 0) {
            idx = state_alloc_node(nodes);
            if (idx < 0) {
                return -1;
            }
            memset(&nodes[idx], 0, sizeof(nodes[idx]));
            nodes[idx].used = 1u;
            nodes[idx].is_dir = 1u;
            nodes[idx].size = 0u;
            str_copy(nodes[idx].path, partial, sizeof(nodes[idx].path));
        } else if (!nodes[idx].is_dir) {
            return -1;
        }

        if (norm[in_i] == '/') {
            in_i++;
        }
    }

    return 0;
}

static int state_add_file(
    FILE* image_fp,
    uint64_t payload_abs,
    uint64_t payload_bytes,
    myafs_state_node_meta_v2_t* nodes,
    myafs_extent_record_v2_t* extents,
    uint32_t* extent_count,
    uint64_t* extent_data_next,
    const char* myafs_path,
    const char* host_path
) {
    char norm[MYAFS_V2_NODE_PATH_MAX];
    char parent[MYAFS_V2_NODE_PATH_MAX];
    FILE* in_fp;
    uint8_t* copy_buf;
    uint64_t file_size = 0u;
    uint64_t remaining;
    uint64_t file_offset = 0u;
    int idx;

    if (!image_fp || !nodes || !extents || !extent_count || !extent_data_next || !host_path ||
        normalize_myafs_path(myafs_path, norm, sizeof(norm)) != 0 || str_eq(norm, "/")) {
        return -1;
    }
    if (get_parent_path(norm, parent, sizeof(parent)) != 0) {
        return -1;
    }
    if (state_ensure_dir(nodes, parent) != 0) {
        return -1;
    }

    idx = state_find_node(nodes, norm);
    if (idx < 0) {
        idx = state_alloc_node(nodes);
        if (idx < 0) {
            return -1;
        }
    } else if (nodes[idx].is_dir) {
        return -1;
    }

    in_fp = fopen(host_path, "rb");
    if (!in_fp) {
        return -1;
    }
    if (file_seek_abs(in_fp, 0u) != 0 || fseek(in_fp, 0, SEEK_END) != 0) {
        fclose(in_fp);
        return -1;
    }
    {
        long end_pos = ftell(in_fp);
        if (end_pos < 0) {
            fclose(in_fp);
            return -1;
        }
        file_size = (uint64_t)(unsigned long)end_pos;
    }
    if (file_size > 0xFFFFFFFFull || fseek(in_fp, 0, SEEK_SET) != 0) {
        fclose(in_fp);
        return -1;
    }

    copy_buf = (uint8_t*)malloc(64u * 1024u);
    if (!copy_buf) {
        fclose(in_fp);
        return -1;
    }

    nodes[idx].used = 1u;
    nodes[idx].is_dir = 0u;
    nodes[idx].flags = file_size > 0u ? MYAFS_V2_NODE_FLAG_EXTENTS : 0u;
    nodes[idx].size = (uint32_t)file_size;
    str_copy(nodes[idx].path, norm, sizeof(nodes[idx].path));

    remaining = file_size;
    while (remaining > 0u) {
        uint32_t chunk_index = (uint32_t)(file_offset / (uint64_t)MYAFS_V2_EXTENT_CHUNK_BYTES);
        uint32_t chunk_size = (remaining > (uint64_t)MYAFS_V2_EXTENT_CHUNK_BYTES)
                                  ? MYAFS_V2_EXTENT_CHUNK_BYTES
                                  : (uint32_t)remaining;
        uint64_t data_offset;
        uint32_t copied = 0u;
        myafs_extent_record_v2_t* rec;

        if (*extent_count >= MYAFS_V2_EXTENT_CAPACITY) {
            free(copy_buf);
            fclose(in_fp);
            return -1;
        }
        data_offset = align_up_u64(*extent_data_next, MYAFS_V2_DEFAULT_BLOCK_SIZE);
        if (data_offset > payload_bytes ||
            (uint64_t)MYAFS_V2_EXTENT_CHUNK_BYTES > payload_bytes - data_offset) {
            free(copy_buf);
            fclose(in_fp);
            return -1;
        }

        rec = &extents[*extent_count];
        memset(rec, 0, sizeof(*rec));
        rec->node_index = (uint32_t)idx;
        rec->chunk_index = chunk_index;
        rec->file_offset = file_offset;
        rec->data_offset = data_offset;
        rec->data_size = MYAFS_V2_EXTENT_CHUNK_BYTES;

        while (copied < chunk_size) {
            uint32_t want = chunk_size - copied;
            if (want > 64u * 1024u) {
                want = 64u * 1024u;
            }
            if (fread(copy_buf, 1u, want, in_fp) != want ||
                file_seek_abs(image_fp, payload_abs + data_offset + copied) != 0 ||
                fwrite(copy_buf, 1u, want, image_fp) != want) {
                free(copy_buf);
                fclose(in_fp);
                return -1;
            }
            copied += want;
        }

        (*extent_count)++;
        *extent_data_next = data_offset + (uint64_t)MYAFS_V2_EXTENT_CHUNK_BYTES;
        file_offset += chunk_size;
        remaining -= chunk_size;
    }

    free(copy_buf);
    fclose(in_fp);
    return 0;
}

static int seed_state_from_manifest(
    FILE* image_fp,
    uint64_t payload_abs,
    uint64_t payload_bytes,
    myafs_state_node_meta_v2_t* nodes,
    myafs_extent_record_v2_t* extents,
    uint32_t* extent_count,
    uint64_t* extent_data_next,
    uint32_t* out_node_count,
    const char* manifest_path
) {
    FILE* fp;
    uint32_t line_no = 0u;
    char line[8192];

    if (!image_fp || !nodes || !extents || !extent_count || !extent_data_next || !out_node_count ||
        !manifest_path || !manifest_path[0]) {
        return -1;
    }

    fp = fopen(manifest_path, "rb");
    if (!fp) {
        fprintf(stderr, "mkfs.myafs: failed to open seed manifest: %s\n", manifest_path);
        return -1;
    }

    while (fgets(line, sizeof(line), fp)) {
        char* rec = line;
        line_no++;
        trim_line_end(rec);
        while (*rec == ' ' || *rec == '\t') {
            rec++;
        }
        if (!rec[0] || rec[0] == '#') {
            continue;
        }

        if (rec[0] == 'D' && rec[1] == '|') {
            if (state_ensure_dir(nodes, rec + 2) != 0) {
                fprintf(stderr, "mkfs.myafs: %s:%u: invalid dir entry\n", manifest_path, line_no);
                fclose(fp);
                return -1;
            }
            continue;
        }

        if (rec[0] == 'F' && rec[1] == '|') {
            char* myafs_path = rec + 2;
            char* sep = strchr(myafs_path, '|');
            char* host_path;
            if (!sep) {
                fprintf(stderr, "mkfs.myafs: %s:%u: invalid file entry\n", manifest_path, line_no);
                fclose(fp);
                return -1;
            }
            *sep = '\0';
            host_path = sep + 1;
            if (!host_path[0]) {
                fprintf(stderr, "mkfs.myafs: %s:%u: missing host path\n", manifest_path, line_no);
                fclose(fp);
                return -1;
            }
            if (state_add_file(
                    image_fp,
                    payload_abs,
                    payload_bytes,
                    nodes,
                    extents,
                    extent_count,
                    extent_data_next,
                    myafs_path,
                    host_path
                ) != 0) {
                fprintf(stderr, "mkfs.myafs: %s:%u: failed to import file '%s'\n", manifest_path, line_no, host_path);
                fclose(fp);
                return -1;
            }
            continue;
        }

        fprintf(stderr, "mkfs.myafs: %s:%u: unknown entry type\n", manifest_path, line_no);
        fclose(fp);
        return -1;
    }

    fclose(fp);
    *out_node_count = state_count_used(nodes);
    return 0;
}

static int mkfs_v2(
    const char* image_path,
    const char* label,
    uint64_t size_mib,
    const mkfs_target_info_t* target,
    const char* seed_manifest_path
) {
    FILE* fp;
    uint64_t image_bytes;
    uint32_t block_size = MYAFS_V2_DEFAULT_BLOCK_SIZE;
    uint64_t total_blocks;
    uint64_t boot_start = 0u;
    uint64_t boot_blocks = MYAFS_V2_BOOT_BLOCKS;
    uint64_t super_start = boot_start + boot_blocks;
    uint32_t super_count = MYAFS_V2_SUPERBLOCK_RING_BLOCKS;
    uint64_t checkpoint_start = super_start + super_count;
    uint32_t checkpoint_count = MYAFS_V2_CHECKPOINT_RING_BLOCKS;
    uint32_t checkpoint_blocks_per_entry = 1u;
    uint64_t allocator_start = checkpoint_start + checkpoint_count;
    uint64_t allocator_blocks = MYAFS_V2_ALLOCATOR_AREA_BLOCKS;
    uint64_t tree_area_start = allocator_start + allocator_blocks;
    uint64_t object_tree_start = tree_area_start;
    uint64_t extent_tree_start = tree_area_start + 1u;
    uint64_t directory_tree_start = tree_area_start + 2u;
    uint64_t metadata_end = tree_area_start + MYAFS_V2_TREE_AREA_BLOCKS;
    uint64_t data_start;
    uint64_t recovery_log_start;
    uint64_t recovery_log_blocks = MYAFS_V2_RECOVERY_LOG_BLOCKS;
    uint64_t snapshot_meta_start;
    uint64_t snapshot_meta_blocks = 0u;
    uint64_t extent_table_offset = v2_extent_table_offset();
    uint64_t extent_data_offset = v2_extent_data_offset();
    uint64_t state_bytes = extent_data_offset;
    uint64_t extent_data_next = extent_data_offset;
    uint32_t extent_count = 0u;
    uint8_t fs_uuid[16];
    myafs_checkpoint_v2_t checkpoint;
    int rc = -1;
    int is_block_target = (target && target->is_block_device) ? 1 : 0;

    if (!image_path || !image_path[0]) {
        return -1;
    }

    if (is_block_target) {
        if (target->byte_size == 0u) {
            fprintf(stderr, "mkfs.myafs: failed to query block device size for %s\n", image_path);
            return -1;
        }
        if (size_mib == 0u) {
            image_bytes = target->byte_size;
        } else {
            image_bytes = size_mib * 1024ull * 1024ull;
            if (image_bytes > target->byte_size) {
                fprintf(stderr, "mkfs.myafs: requested size exceeds device capacity\n");
                return -1;
            }
        }
        image_bytes -= (image_bytes % block_size);
        fp = fopen(image_path, "r+b");
    } else {
        if (size_mib == 0u) {
            size_mib = MYAFS_V2_DEFAULT_IMAGE_MIB;
        }
        image_bytes = size_mib * 1024ull * 1024ull;
        if ((image_bytes % block_size) != 0u) {
            return -1;
        }
        fp = fopen(image_path, "w+b");
    }

    if (!fp) {
        fprintf(stderr, "mkfs.myafs: open failed: %s\n", strerror(errno));
        return -1;
    }

#if !defined(_WIN32)
    if (!is_block_target) {
        int fd = fileno(fp);
        if (fd < 0 || ftruncate(fd, (off_t)image_bytes) != 0) {
            fprintf(stderr, "mkfs.myafs: size allocation failed\n");
            goto out;
        }
    }
#endif

    total_blocks = image_bytes / block_size;
    recovery_log_start = total_blocks - recovery_log_blocks - snapshot_meta_blocks;
    snapshot_meta_start = recovery_log_start + recovery_log_blocks;
    data_start = metadata_end;

    if (total_blocks < snapshot_meta_start + snapshot_meta_blocks || data_start >= recovery_log_start) {
        fprintf(stderr, "mkfs.myafs: image too small for v2 layout\n");
        goto out;
    }
    if (state_bytes > (recovery_log_start - data_start) * (uint64_t)block_size) {
        fprintf(stderr, "mkfs.myafs: data area is too small for v2 state table\n");
        goto out;
    }

    if (zero_blocks(fp, 0u, metadata_end, block_size) != 0) {
        fprintf(stderr, "mkfs.myafs: metadata zeroing failed\n");
        goto out;
    }

    fill_uuid(fs_uuid);

    memset(&checkpoint, 0, sizeof(checkpoint));
    write_magic8(checkpoint.magic, MYAFS_CHECKPOINT_MAGIC);
    checkpoint.version_major = MYAFS_ONDISK_VERSION_MAJOR;
    checkpoint.version_minor = MYAFS_ONDISK_VERSION_MINOR;
    checkpoint.header_bytes = (uint32_t)sizeof(checkpoint);
    checkpoint.transaction_id = 1u;
    checkpoint.generation = 1u;
    checkpoint.timestamp_unix_ns = now_unix_ns();
    memcpy(checkpoint.fs_uuid, fs_uuid, sizeof(checkpoint.fs_uuid));
    checkpoint.feature_incompat = MYAFS_FEATURE_INCOMPAT_EXTENT_DATA;
    checkpoint.checksum = 0u;
    checkpoint.checksum = crc32c_bytes(&checkpoint, sizeof(checkpoint));

    if (write_block_struct(fp, checkpoint_start, block_size, &checkpoint, sizeof(checkpoint)) != 0) {
        fprintf(stderr, "mkfs.myafs: failed to write checkpoint\n");
        goto out;
    }

    for (uint32_t i = 0; i < super_count; i++) {
        myafs_superblock_v2_t sb;
        memset(&sb, 0, sizeof(sb));
        write_magic8(sb.magic, MYAFS_SUPERBLOCK_MAGIC);
        sb.version_major = MYAFS_ONDISK_VERSION_MAJOR;
        sb.version_minor = MYAFS_ONDISK_VERSION_MINOR;
        sb.header_bytes = (uint32_t)sizeof(sb);
        sb.block_size = block_size;
        sb.super_index = i;
        sb.total_blocks = total_blocks;

        sb.boot_start = boot_start;
        sb.boot_blocks = boot_blocks;

        sb.super_start = super_start;
        sb.super_count = super_count;
        sb.active_checkpoint = 0u;

        sb.checkpoint_start = checkpoint_start;
        sb.checkpoint_count = checkpoint_count;
        sb.checkpoint_blocks_per_entry = checkpoint_blocks_per_entry;

        sb.allocator_start = allocator_start;
        sb.allocator_blocks = allocator_blocks;

        sb.object_tree_start = object_tree_start;
        sb.extent_tree_start = extent_tree_start;
        sb.directory_tree_start = directory_tree_start;
        sb.data_start = data_start;

        sb.recovery_log_start = recovery_log_start;
        sb.recovery_log_blocks = recovery_log_blocks;
        sb.snapshot_meta_start = snapshot_meta_start;
        sb.snapshot_meta_blocks = snapshot_meta_blocks;

        memcpy(sb.fs_uuid, fs_uuid, sizeof(sb.fs_uuid));
        str_copy(sb.label, label ? label : "myafs", sizeof(sb.label));
        sb.feature_incompat = MYAFS_FEATURE_INCOMPAT_EXTENT_DATA;

        sb.generation = 1u;
        sb.transaction_id = 1u;
        sb.checkpoint_timestamp_unix_ns = checkpoint.timestamp_unix_ns;

        sb.checksum = 0u;
        sb.checksum = crc32c_bytes(&sb, sizeof(sb));

        if (write_block_struct(fp, super_start + i, block_size, &sb, sizeof(sb)) != 0) {
            fprintf(stderr, "mkfs.myafs: failed to write superblock copy %u\n", i);
            goto out;
        }
    }

    {
        uint8_t* state_buf = (uint8_t*)calloc(1u, (size_t)state_bytes);
        myafs_state_v2_t* state;
        myafs_state_node_meta_v2_t* nodes;
        myafs_extent_record_v2_t* extents;

        if (!state_buf) {
            fprintf(stderr, "mkfs.myafs: failed to allocate v2 state buffer\n");
            goto out;
        }

        state = (myafs_state_v2_t*)(void*)state_buf;
        nodes = (myafs_state_node_meta_v2_t*)(void*)(state + 1);
        extents = (myafs_extent_record_v2_t*)(void*)(state_buf + extent_table_offset);

        write_magic8(state->magic, MYAFS_STATE_MAGIC);
        state->version_major = MYAFS_ONDISK_VERSION_MAJOR;
        state->version_minor = MYAFS_ONDISK_VERSION_MINOR;
        state->header_bytes = (uint32_t)sizeof(*state);
        state->node_capacity = MYAFS_V2_NODE_CAPACITY;
        state->node_count = 1u;
        state->node_record_bytes = (uint32_t)sizeof(*nodes);
        state->flags = MYAFS_V2_STATE_FLAG_EXTENTS;
        state->generation = 1u;
        state->reserved[MYAFS_V2_STATE_EXTENT_RECORD_BYTES_INDEX] = sizeof(*extents);
        state->reserved[MYAFS_V2_STATE_EXTENT_TABLE_OFFSET_INDEX] = extent_table_offset;
        state->reserved[MYAFS_V2_STATE_EXTENT_DATA_OFFSET_INDEX] = extent_data_offset;
        state->reserved[MYAFS_V2_STATE_EXTENT_CHUNK_SIZE_INDEX] = MYAFS_V2_EXTENT_CHUNK_BYTES;

        nodes[0].used = 1u;
        nodes[0].is_dir = 1u;
        nodes[0].size = 0u;
        str_copy(nodes[0].path, "/", sizeof(nodes[0].path));
        if (seed_manifest_path && seed_manifest_path[0]) {
            uint32_t seeded_count = state->node_count;
            if (seed_state_from_manifest(
                    fp,
                    data_start * (uint64_t)block_size,
                    (recovery_log_start - data_start) * (uint64_t)block_size,
                    nodes,
                    extents,
                    &extent_count,
                    &extent_data_next,
                    &seeded_count,
                    seed_manifest_path
                ) != 0) {
                free(state_buf);
                fprintf(stderr, "mkfs.myafs: failed to apply seed manifest\n");
                goto out;
            }
            state->node_count = seeded_count;
        }
        state->reserved[MYAFS_V2_STATE_EXTENT_COUNT_INDEX] = extent_count;
        state->reserved[MYAFS_V2_STATE_EXTENT_DATA_BYTES_INDEX] =
            (extent_data_next > extent_data_offset) ? (extent_data_next - extent_data_offset) : 0u;

        if (file_seek_abs(fp, data_start * (uint64_t)block_size) != 0 ||
            fwrite(state_buf, 1u, (size_t)state_bytes, fp) != state_bytes) {
            free(state_buf);
            fprintf(stderr, "mkfs.myafs: failed to write v2 state table\n");
            goto out;
        }
        free(state_buf);
    }

    if (fflush(fp) != 0) {
        fprintf(stderr, "mkfs.myafs: flush failed\n");
        goto out;
    }

    printf(
        "mkfs.myafs: created %s (format=v2 label=%s size=%llu MiB%s)\n",
        image_path,
        label ? label : "myafs",
        (unsigned long long)(image_bytes / (1024ull * 1024ull)),
        is_block_target ? " target=block-device" : ""
    );
    rc = 0;

out:
    fclose(fp);
    return rc;
}

static int read_exact_at(FILE* fp, uint64_t offset, void* out, size_t size) {
    if (!fp || (!out && size != 0u)) {
        return -1;
    }
    if (file_seek_abs(fp, offset) != 0) {
        return -1;
    }
    if (size != 0u && fread(out, 1u, size, fp) != size) {
        return -1;
    }
    return 0;
}

static int write_exact_at(FILE* fp, uint64_t offset, const void* data, size_t size) {
    if (!fp || (!data && size != 0u)) {
        return -1;
    }
    if (file_seek_abs(fp, offset) != 0) {
        return -1;
    }
    if (size != 0u && fwrite(data, 1u, size, fp) != size) {
        return -1;
    }
    return 0;
}

static int set_output_size(FILE* fp, uint64_t size) {
    if (!fp) {
        return -1;
    }
#if !defined(_WIN32)
    {
        int fd = fileno(fp);
        if (fd >= 0 && ftruncate(fd, (off_t)size) == 0) {
            return 0;
        }
    }
#endif
    if (size == 0u) {
        return 0;
    }
    {
        uint8_t zero = 0u;
        return write_exact_at(fp, size - 1u, &zero, 1u);
    }
}

static int extract_inline_file(FILE* out_fp, const uint8_t* rec, uint32_t rec_size, uint32_t file_size) {
    if (!out_fp || !rec || rec_size < MYAFS_V2_NODE_META_BYTES ||
        file_size > rec_size - MYAFS_V2_NODE_DATA_OFFSET) {
        return -1;
    }
    if (file_size > 0u && write_exact_at(out_fp, 0u, rec + MYAFS_V2_NODE_DATA_OFFSET, file_size) != 0) {
        return -1;
    }
    return set_output_size(out_fp, file_size);
}

static int extract_extent_file(
    FILE* image_fp,
    FILE* out_fp,
    uint64_t payload_abs,
    uint64_t payload_bytes,
    const myafs_state_v2_t* state,
    uint32_t node_index,
    uint32_t file_size
) {
    uint64_t rec_bytes = state->reserved[MYAFS_V2_STATE_EXTENT_RECORD_BYTES_INDEX];
    uint64_t rec_count = state->reserved[MYAFS_V2_STATE_EXTENT_COUNT_INDEX];
    uint64_t table_offset = state->reserved[MYAFS_V2_STATE_EXTENT_TABLE_OFFSET_INDEX];
    uint64_t data_offset = state->reserved[MYAFS_V2_STATE_EXTENT_DATA_OFFSET_INDEX];
    uint64_t chunk_size = state->reserved[MYAFS_V2_STATE_EXTENT_CHUNK_SIZE_INDEX];
    uint8_t* copy_buf;

    if (!image_fp || !out_fp || !state || rec_bytes != sizeof(myafs_extent_record_v2_t) ||
        rec_count > MYAFS_V2_EXTENT_CAPACITY || chunk_size == 0u || chunk_size > MYAFS_V2_EXTENT_CHUNK_BYTES ||
        table_offset > payload_bytes || data_offset > payload_bytes) {
        return -1;
    }

    copy_buf = (uint8_t*)malloc(64u * 1024u);
    if (!copy_buf) {
        return -1;
    }

    for (uint64_t i = 0u; i < rec_count; i++) {
        myafs_extent_record_v2_t rec;
        uint64_t table_pos = payload_abs + table_offset + i * rec_bytes;
        uint64_t to_copy;
        uint64_t copied = 0u;

        if (read_exact_at(image_fp, table_pos, &rec, sizeof(rec)) != 0) {
            free(copy_buf);
            return -1;
        }
        if (rec.node_index != node_index) {
            continue;
        }
        if (rec.data_offset < data_offset || rec.data_offset > payload_bytes ||
            rec.data_size == 0u || rec.data_size > chunk_size ||
            (uint64_t)rec.data_size > payload_bytes - rec.data_offset ||
            rec.file_offset >= file_size) {
            free(copy_buf);
            return -1;
        }
        to_copy = rec.data_size;
        if (to_copy > (uint64_t)file_size - rec.file_offset) {
            to_copy = (uint64_t)file_size - rec.file_offset;
        }
        while (copied < to_copy) {
            size_t part = (to_copy - copied > 64u * 1024u) ? (64u * 1024u) : (size_t)(to_copy - copied);
            if (read_exact_at(image_fp, payload_abs + rec.data_offset + copied, copy_buf, part) != 0 ||
                write_exact_at(out_fp, rec.file_offset + copied, copy_buf, part) != 0) {
                free(copy_buf);
                return -1;
            }
            copied += part;
        }
    }

    free(copy_buf);
    return set_output_size(out_fp, file_size);
}

static int extract_v2_file_at(
    const char* image_path,
    uint64_t image_offset,
    const char* myafs_path,
    const char* out_path
) {
    FILE* image_fp;
    FILE* out_fp;
    myafs_superblock_v2_t sb;
    myafs_state_v2_t state;
    uint64_t sb_offset;
    uint64_t payload_abs;
    uint64_t payload_bytes;
    uint8_t* rec = NULL;
    char wanted[MYAFS_V2_NODE_PATH_MAX];
    int rc = -1;

    if (!image_path || !myafs_path || !out_path ||
        image_offset > UINT64_MAX - (uint64_t)MYAFS_V2_SB_BLOCK * (uint64_t)MYAFS_V2_DEFAULT_BLOCK_SIZE ||
        normalize_myafs_path(myafs_path, wanted, sizeof(wanted)) != 0) {
        return -1;
    }
    sb_offset = image_offset + (uint64_t)MYAFS_V2_SB_BLOCK * (uint64_t)MYAFS_V2_DEFAULT_BLOCK_SIZE;

    image_fp = fopen(image_path, "rb");
    if (!image_fp) {
        fprintf(stderr, "mkfs.myafs: failed to open image: %s\n", image_path);
        return -1;
    }
    out_fp = fopen(out_path, "w+b");
    if (!out_fp) {
        fprintf(stderr, "mkfs.myafs: failed to create output: %s\n", out_path);
        fclose(image_fp);
        return -1;
    }

    if (read_exact_at(image_fp, sb_offset, &sb, sizeof(sb)) != 0 ||
        memcmp(sb.magic, MYAFS_SUPERBLOCK_MAGIC, 7u) != 0 ||
        sb.version_major != MYAFS_ONDISK_VERSION_MAJOR ||
        sb.version_minor > MYAFS_ONDISK_VERSION_MINOR ||
        sb.block_size == 0u ||
        sb.recovery_log_start <= sb.data_start) {
        fprintf(stderr, "mkfs.myafs: not a supported MyAFS v2 image\n");
        goto out;
    }

    if (sb.data_start > (UINT64_MAX - image_offset) / (uint64_t)sb.block_size) {
        goto out;
    }
    payload_abs = image_offset + sb.data_start * (uint64_t)sb.block_size;
    payload_bytes = (sb.recovery_log_start - sb.data_start) * (uint64_t)sb.block_size;
    if (read_exact_at(image_fp, payload_abs, &state, sizeof(state)) != 0 ||
        memcmp(state.magic, MYAFS_STATE_MAGIC, 7u) != 0 ||
        state.version_major != MYAFS_ONDISK_VERSION_MAJOR ||
        state.version_minor > MYAFS_ONDISK_VERSION_MINOR ||
        state.header_bytes < sizeof(state) ||
        state.node_capacity == 0u ||
        state.node_capacity > MYAFS_V2_NODE_CAPACITY ||
        state.node_record_bytes < MYAFS_V2_NODE_META_BYTES) {
        fprintf(stderr, "mkfs.myafs: not a supported MyAFS state table\n");
        goto out;
    }

    rec = (uint8_t*)malloc(state.node_record_bytes);
    if (!rec) {
        goto out;
    }

    for (uint32_t i = 0u; i < state.node_capacity; i++) {
        char raw_path[MYAFS_V2_NODE_PATH_MAX + 1u];
        char norm[MYAFS_V2_NODE_PATH_MAX];
        uint16_t flags;
        uint32_t file_size;

        if (read_exact_at(
                image_fp,
                payload_abs + state.header_bytes + (uint64_t)i * (uint64_t)state.node_record_bytes,
                rec,
                state.node_record_bytes
            ) != 0) {
            goto out;
        }
        if (!rec[0]) {
            continue;
        }
        if (rec[1]) {
            continue;
        }
        memcpy(raw_path, rec + 8u, MYAFS_V2_NODE_PATH_MAX);
        raw_path[MYAFS_V2_NODE_PATH_MAX] = '\0';
        if (normalize_myafs_path(raw_path, norm, sizeof(norm)) != 0 || !str_eq(norm, wanted)) {
            continue;
        }

        flags = (uint16_t)((uint16_t)rec[2] | ((uint16_t)rec[3] << 8u));
        file_size = ((uint32_t)rec[4]) |
                    ((uint32_t)rec[5] << 8u) |
                    ((uint32_t)rec[6] << 16u) |
                    ((uint32_t)rec[7] << 24u);
        if ((flags & MYAFS_V2_NODE_FLAG_EXTENTS) != 0u) {
            rc = extract_extent_file(image_fp, out_fp, payload_abs, payload_bytes, &state, i, file_size);
        } else {
            rc = extract_inline_file(out_fp, rec, state.node_record_bytes, file_size);
        }
        goto out;
    }

    fprintf(stderr, "mkfs.myafs: path not found in image: %s\n", wanted);

out:
    free(rec);
    fclose(out_fp);
    fclose(image_fp);
    if (rc == 0) {
        printf("mkfs.myafs: extracted %s@%llu:%s -> %s\n",
               image_path,
               (unsigned long long)image_offset,
               wanted,
               out_path);
    }
    return rc;
}

static int extract_v2_file(const char* image_path, const char* myafs_path, const char* out_path) {
    return extract_v2_file_at(image_path, 0u, myafs_path, out_path);
}

static void usage(const char* argv0) {
    fprintf(stderr, "usage: %s [--format legacy|v2] [-L LABEL] [-s SIZE_MIB] [--seed-manifest FILE] IMAGE\n", argv0);
    fprintf(stderr, "       %s --extract IMAGE MYAFS_PATH OUT\n", argv0);
    fprintf(stderr, "       %s --extract-at IMAGE BYTE_OFFSET MYAFS_PATH OUT\n", argv0);
    fprintf(stderr, "example: %s --format legacy -L MyaDisk disk.mya\n", argv0);
    fprintf(stderr, "example: %s --format v2 -L MyaDisk -s 128 disk_v2.mya\n", argv0);
    fprintf(stderr, "example: %s --format v2 --seed-manifest build/myafs.seed disk_v2.mya\n", argv0);
    fprintf(stderr, "example: %s /dev/sdb   (auto-selects v2 for block devices)\n", argv0);
}

int main(int argc, char** argv) {
    const char* label = "myafs";
    const char* image = NULL;
    const char* format = NULL;
    const char* seed_manifest = NULL;
    uint64_t size_mib = 0u;
    mkfs_target_info_t target_info;
    myafs_driver_t fs;

    if (argc == 5 && str_eq(argv[1], "--extract")) {
        return extract_v2_file(argv[2], argv[3], argv[4]) == 0 ? 0 : 1;
    }
    if (argc == 6 && str_eq(argv[1], "--extract-at")) {
        uint64_t image_offset = 0u;
        if (parse_u64(argv[3], &image_offset) != 0) {
            fprintf(stderr, "mkfs.myafs: invalid extraction offset: %s\n", argv[3]);
            return 1;
        }
        return extract_v2_file_at(argv[2], image_offset, argv[4], argv[5]) == 0 ? 0 : 1;
    }

    for (int i = 1; i < argc; i++) {
        const char* arg = argv[i];
        if (str_eq(arg, "-h") || str_eq(arg, "--help")) {
            usage(argv[0]);
            return 0;
        }
        if (str_eq(arg, "-L") || str_eq(arg, "--label")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "error: %s requires a value\n", arg);
                usage(argv[0]);
                return 1;
            }
            label = argv[++i];
            continue;
        }
        if (str_eq(arg, "--format")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "error: --format requires a value\n");
                usage(argv[0]);
                return 1;
            }
            format = argv[++i];
            continue;
        }
        if (str_eq(arg, "-s") || str_eq(arg, "--size-mib")) {
            if (i + 1 >= argc || parse_u64(argv[i + 1], &size_mib) != 0) {
                fprintf(stderr, "error: %s requires numeric MiB value\n", arg);
                usage(argv[0]);
                return 1;
            }
            i++;
            continue;
        }
        if (str_eq(arg, "--seed-manifest")) {
            if (i + 1 >= argc) {
                fprintf(stderr, "error: --seed-manifest requires a value\n");
                usage(argv[0]);
                return 1;
            }
            seed_manifest = argv[++i];
            continue;
        }
        if (arg[0] == '-') {
            fprintf(stderr, "error: unknown option: %s\n", arg);
            usage(argv[0]);
            return 1;
        }
        if (!image) {
            image = arg;
            continue;
        }

        fprintf(stderr, "error: unexpected argument: %s\n", arg);
        usage(argv[0]);
        return 1;
    }

    if (!image) {
        usage(argv[0]);
        return 1;
    }

    if (probe_target(image, &target_info) != 0) {
        fprintf(stderr, "mkfs.myafs: target probe failed\n");
        return 1;
    }

    if (!format) {
        format = target_info.is_block_device ? "v2" : "legacy";
    }

#if !defined(_WIN32)
    if (target_info.is_block_device) {
        if (geteuid() != 0) {
            fprintf(stderr, "mkfs.myafs: block device formatting requires root\n");
            return 1;
        }
        if (path_is_mounted(image)) {
            fprintf(stderr, "mkfs.myafs: %s appears mounted; unmount it first\n", image);
            return 1;
        }
    }
#endif

    if (str_eq_ci(format, "legacy")) {
        if (seed_manifest && seed_manifest[0]) {
            fprintf(stderr, "mkfs.myafs: --seed-manifest is supported only for --format v2\n");
            return 1;
        }
        if (target_info.is_block_device) {
            fprintf(stderr, "mkfs.myafs: legacy format is not supported on block devices\n");
            fprintf(stderr, "use: mkfs.myafs --format v2 %s\n", image);
            return 1;
        }
        if (myafs_driver_init(&fs, label) != 0) {
            fprintf(stderr, "mkfs.myafs: init failed\n");
            return 1;
        }

        if (myafs_driver_save(&fs, image) != 0) {
            fprintf(stderr, "mkfs.myafs: failed to write image: %s\n", image);
            return 1;
        }

        printf("mkfs.myafs: created %s (format=legacy label=%s)\n", image, label);
        return 0;
    }

    if (str_eq_ci(format, "v2")) {
        return mkfs_v2(image, label, size_mib, &target_info, seed_manifest) == 0 ? 0 : 1;
    }

    fprintf(stderr, "mkfs.myafs: unknown format: %s\n", format);
    usage(argv[0]);
    return 1;
}
