#include "vfs_myafs.h"
#include "blockio.h"
#include "heap.h"
#include <myafs/ondisk.h>

#ifndef MYAOS_DEBUG
#define MYAOS_DEBUG 0
#endif

#define MYAFS_SCAN_LIMIT (32u * 1024u * 1024u)
#define MYAFS_SERIALIZED_LINE_MAX (MYAFS_FILE_DATA_MAX * 2u + MYAFS_V2_NODE_PATH_MAX + 32u)
static uint8_t g_myafs_zero_block[MYAFS_V2_DEFAULT_BLOCK_SIZE];

#if MYAOS_DEBUG
static inline void myafs_dbg_putc(char c) {
    __asm__ __volatile__("outb %0, $0xe9" : : "a"(c));
}
#endif

static void myafs_dbg_puts(const char* s) {
#if MYAOS_DEBUG
    while (s && *s) {
        myafs_dbg_putc(*s++);
    }
#else
    (void)s;
#endif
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

static size_t str_nlen(const char* s, size_t max_len) {
    size_t n = 0;
    while (s && n < max_len && s[n]) {
        n++;
    }
    return n;
}

static int mem_eq(const uint8_t* a, const uint8_t* b, size_t size) {
    for (size_t i = 0; i < size; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

static void mem_zero(void* ptr, size_t size) {
    uint8_t* p = (uint8_t*)ptr;
    for (size_t i = 0; i < size; i++) {
        p[i] = 0u;
    }
}

static void mem_copy(uint8_t* dst, const uint8_t* src, size_t size) {
    for (size_t i = 0; i < size; i++) {
        dst[i] = src[i];
    }
}

static uint16_t read_le16(const uint8_t* p) {
    return (uint16_t)((uint16_t)p[0] | ((uint16_t)p[1] << 8u));
}

static uint32_t read_le32(const uint8_t* p) {
    return ((uint32_t)p[0]) |
           ((uint32_t)p[1] << 8u) |
           ((uint32_t)p[2] << 16u) |
           ((uint32_t)p[3] << 24u);
}

static void write_le16(uint8_t* p, uint16_t value) {
    p[0] = (uint8_t)(value & 0xffu);
    p[1] = (uint8_t)((value >> 8u) & 0xffu);
}

static void write_le32(uint8_t* p, uint32_t value) {
    p[0] = (uint8_t)(value & 0xffu);
    p[1] = (uint8_t)((value >> 8u) & 0xffu);
    p[2] = (uint8_t)((value >> 16u) & 0xffu);
    p[3] = (uint8_t)((value >> 24u) & 0xffu);
}

static uint64_t align_up_u64(uint64_t value, uint64_t align) {
    if (align == 0u) {
        return value;
    }
    return (value + align - 1u) & ~(align - 1u);
}

static void myafs_node_release_data(myafs_node_t* node) {
    if (!node) {
        return;
    }
    if (node->data) {
        kfree(node->data);
    }
    node->data = NULL;
    node->capacity = 0u;
}

static int myafs_node_ensure_capacity(myafs_node_t* node, uint32_t size) {
    uint8_t* next;

    if (!node || size > MYAFS_FILE_DATA_MAX) {
        return -1;
    }
    if (size == 0u) {
        myafs_node_release_data(node);
        return 0;
    }
    if (node->data && node->capacity >= size) {
        return 0;
    }

    next = (uint8_t*)kmalloc((size_t)size);
    if (!next) {
        return -1;
    }
    if (node->data && node->size > 0u) {
        uint32_t copy_size = node->size < size ? node->size : size;
        mem_copy(next, node->data, copy_size);
    }
    if (node->data) {
        kfree(node->data);
    }
    node->data = next;
    node->capacity = size;
    return 0;
}

static int myafs_node_set_data(myafs_node_t* node, const uint8_t* data, uint32_t size) {
    if (!node || (size > 0u && !data) || myafs_node_ensure_capacity(node, size) != 0) {
        return -1;
    }
    if (size > 0u) {
        mem_copy(node->data, data, size);
    }
    node->size = size;
    return 0;
}

static void myafs_node_clear(myafs_node_t* node) {
    if (!node) {
        return;
    }
    myafs_node_release_data(node);
    node->used = 0u;
    node->is_dir = 0u;
    node->extent_backed = 0u;
    node->reserved0 = 0u;
    node->path[0] = '\0';
    node->size = 0u;
}

static int str_starts_with(const char* text, const char* prefix) {
    size_t i = 0;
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

static int hex_nibble(char c) {
    if (c >= '0' && c <= '9') {
        return (int)(c - '0');
    }
    if (c >= 'a' && c <= 'f') {
        return (int)(c - 'a' + 10);
    }
    if (c >= 'A' && c <= 'F') {
        return (int)(c - 'A' + 10);
    }
    return -1;
}

static char hex_digit(uint8_t value) {
    value &= 0x0fu;
    if (value < 10u) {
        return (char)('0' + value);
    }
    return (char)('a' + (value - 10u));
}

static int path_is_valid_char(char c) {
    return c >= 32 && c <= 126;
}

static int normalize_path(const char* in, char* out, size_t out_size) {
    size_t in_i = 0;
    size_t out_i = 0;

    if (!in || !out || out_size < 2 || in[0] != '/') {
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
            if (!path_is_valid_char(in[in_i])) {
                return -1;
            }
            in_i++;
        }
        seg_len = in_i - seg_begin;
        if (seg_len == 0) {
            while (in[in_i] == '/') {
                in_i++;
            }
            continue;
        }

        if (seg_len == 1 && in[seg_begin] == '.') {
            while (in[in_i] == '/') {
                in_i++;
            }
            continue;
        }
        if (seg_len == 2 && in[seg_begin] == '.' && in[seg_begin + 1] == '.') {
            return -1;
        }

        if (out_i > 1) {
            if (out_i + 1 >= out_size) {
                return -1;
            }
            out[out_i++] = '/';
        }

        if (out_i + seg_len >= out_size) {
            return -1;
        }
        for (size_t j = 0; j < seg_len; j++) {
            out[out_i++] = in[seg_begin + j];
        }

        while (in[in_i] == '/') {
            in_i++;
        }
    }

    out[out_i] = '\0';
    return 0;
}

static int path_is_child_of(const char* child, const char* parent) {
    size_t p_len = str_len(parent);

    if (str_eq(parent, "/")) {
        return child[0] == '/' && child[1] != '\0';
    }
    if (str_eq(child, parent)) {
        return 0;
    }
    if (child[0] == '\0' || parent[0] == '\0') {
        return 0;
    }
    for (size_t i = 0; i < p_len; i++) {
        if (child[i] != parent[i]) {
            return 0;
        }
    }
    return child[p_len] == '/';
}

static int get_parent_path(const char* path, char* out_parent, size_t out_size) {
    size_t len;
    size_t cut;

    if (!path || path[0] != '/' || !out_parent || out_size < 2 || str_eq(path, "/")) {
        return -1;
    }

    len = str_len(path);
    cut = len;
    while (cut > 0 && path[cut - 1] != '/') {
        cut--;
    }

    if (cut == 0) {
        return -1;
    }
    if (cut == 1) {
        str_copy(out_parent, "/", out_size);
        return 0;
    }

    if (cut >= out_size) {
        return -1;
    }
    for (size_t i = 0; i < cut - 1; i++) {
        out_parent[i] = path[i];
    }
    out_parent[cut - 1] = '\0';
    return 0;
}

static int extract_child_name(const char* dir, const char* full, char* out_name, size_t out_size, uint8_t* out_is_direct) {
    const char* rest;
    size_t i = 0;
    uint8_t has_more = 0;

    if (!dir || !full || !out_name || out_size == 0 || !out_is_direct) {
        return -1;
    }

    if (str_eq(dir, "/")) {
        if (full[0] != '/' || full[1] == '\0') {
            return -1;
        }
        rest = full + 1;
    } else {
        size_t d_len = str_len(dir);
        if (!path_is_child_of(full, dir)) {
            return -1;
        }
        rest = full + d_len + 1;
    }

    while (rest[i] && rest[i] != '/') {
        if (i + 1 >= out_size) {
            return -1;
        }
        out_name[i] = rest[i];
        i++;
    }
    out_name[i] = '\0';
    if (i == 0) {
        return -1;
    }
    has_more = (rest[i] == '/');
    *out_is_direct = (uint8_t)(has_more ? 0u : 1u);
    return 0;
}

static int find_node(const vfs_myafs_t* fs, const char* path) {
    for (uint32_t i = 0; i < MYAFS_MAX_NODES; i++) {
        if (fs->nodes[i].used && str_eq(fs->nodes[i].path, path)) {
            return (int)i;
        }
    }
    return -1;
}

static int alloc_node(vfs_myafs_t* fs) {
    for (uint32_t i = 0; i < MYAFS_MAX_NODES; i++) {
        if (!fs->nodes[i].used) {
            return (int)i;
        }
    }
    return -1;
}

static int has_children(const vfs_myafs_t* fs, const char* dir_path) {
    for (uint32_t i = 0; i < MYAFS_MAX_NODES; i++) {
        if (!fs->nodes[i].used) {
            continue;
        }
        if (path_is_child_of(fs->nodes[i].path, dir_path)) {
            return 1;
        }
    }
    return 0;
}

static uint64_t myafs_v2_compact_node_table_bytes(void) {
    return (uint64_t)sizeof(myafs_state_v2_t) +
           (uint64_t)MYAFS_MAX_NODES * (uint64_t)sizeof(myafs_state_node_meta_v2_t);
}

static uint64_t myafs_v2_compact_extent_table_offset(void) {
    return myafs_v2_compact_node_table_bytes();
}

static uint64_t myafs_v2_compact_extent_data_offset(void) {
    return align_up_u64(
        myafs_v2_compact_extent_table_offset() +
            (uint64_t)MYAFS_V2_EXTENT_CAPACITY * (uint64_t)sizeof(myafs_extent_record_v2_t),
        (uint64_t)MYAFS_V2_DEFAULT_BLOCK_SIZE
    );
}

static void myafs_reset_extents(vfs_myafs_t* fs) {
    if (!fs) {
        return;
    }
    for (uint32_t i = 0; i < MYAFS_V2_EXTENT_CAPACITY; i++) {
        mem_zero(&fs->extents[i], sizeof(fs->extents[i]));
    }
    fs->extent_count = 0u;
    fs->extent_chunk_size = MYAFS_V2_EXTENT_CHUNK_BYTES;
    fs->extent_table_offset = myafs_v2_compact_extent_table_offset();
    fs->extent_data_offset = myafs_v2_compact_extent_data_offset();
    fs->extent_data_next = fs->extent_data_offset;
}

static void myafs_release_extents_for_node(vfs_myafs_t* fs, uint32_t node_index) {
    if (!fs || node_index >= MYAFS_MAX_NODES) {
        return;
    }
    for (uint32_t i = 0; i < MYAFS_V2_EXTENT_CAPACITY; i++) {
        if (fs->extents[i].used && fs->extents[i].node_index == node_index) {
            fs->extents[i].used = 0u;
            if (fs->extent_count > 0u) {
                fs->extent_count--;
            }
        }
    }
}

static myafs_runtime_extent_t* myafs_find_extent(vfs_myafs_t* fs, uint32_t node_index, uint32_t chunk_index) {
    if (!fs || node_index >= MYAFS_MAX_NODES) {
        return NULL;
    }
    for (uint32_t i = 0; i < MYAFS_V2_EXTENT_CAPACITY; i++) {
        if (fs->extents[i].used && fs->extents[i].node_index == node_index &&
            fs->extents[i].chunk_index == chunk_index) {
            return &fs->extents[i];
        }
    }
    return NULL;
}

static int myafs_disk_write_payload(vfs_myafs_t* fs, uint64_t payload_offset, const uint8_t* data, uint32_t size) {
    uint32_t written = 0u;
    if (!fs || !fs->disk || !data || payload_offset > fs->payload_bytes ||
        (uint64_t)size > fs->payload_bytes - payload_offset) {
        return -1;
    }
    if (blockio_write_bytes(fs->disk->disk_id, fs->payload_offset + payload_offset, data, size, &written) != 0 ||
        written != size) {
        return -1;
    }
    return 0;
}

static int myafs_disk_read_payload(vfs_myafs_t* fs, uint64_t payload_offset, uint8_t* out, uint32_t size) {
    uint32_t read = 0u;
    if (!fs || !fs->disk || !out || payload_offset > fs->payload_bytes ||
        (uint64_t)size > fs->payload_bytes - payload_offset) {
        return -1;
    }
    if (blockio_read_bytes(fs->disk->disk_id, fs->payload_offset + payload_offset, out, size, &read) != 0 ||
        read != size) {
        return -1;
    }
    return 0;
}

static int myafs_zero_payload(vfs_myafs_t* fs, uint64_t payload_offset, uint64_t size) {
    while (size > 0u) {
        uint32_t chunk = (size > sizeof(g_myafs_zero_block)) ? (uint32_t)sizeof(g_myafs_zero_block) : (uint32_t)size;
        if (myafs_disk_write_payload(fs, payload_offset, g_myafs_zero_block, chunk) != 0) {
            return -1;
        }
        payload_offset += chunk;
        size -= chunk;
    }
    return 0;
}

static myafs_runtime_extent_t* myafs_alloc_extent(vfs_myafs_t* fs, uint32_t node_index, uint32_t chunk_index) {
    myafs_runtime_extent_t* slot = NULL;
    uint64_t data_offset;
    uint32_t chunk_size;

    if (!fs || !fs->v2_native || node_index >= MYAFS_MAX_NODES || fs->extent_count >= MYAFS_V2_EXTENT_CAPACITY) {
        myafs_dbg_puts("[myafs alloc-state]\n");
        return NULL;
    }
    chunk_size = fs->extent_chunk_size ? fs->extent_chunk_size : MYAFS_V2_EXTENT_CHUNK_BYTES;
    for (uint32_t i = 0; i < MYAFS_V2_EXTENT_CAPACITY; i++) {
        if (!fs->extents[i].used) {
            slot = &fs->extents[i];
            break;
        }
    }
    if (!slot) {
        return NULL;
    }

    if (fs->extent_data_next < fs->extent_data_offset) {
        fs->extent_data_next = fs->extent_data_offset;
    }
    data_offset = align_up_u64(fs->extent_data_next, (uint64_t)MYAFS_V2_DEFAULT_BLOCK_SIZE);
    if (data_offset > fs->payload_bytes || (uint64_t)chunk_size > fs->payload_bytes - data_offset) {
        myafs_dbg_puts("[myafs alloc-space]\n");
        return NULL;
    }
    if (myafs_zero_payload(fs, data_offset, chunk_size) != 0) {
        myafs_dbg_puts("[myafs alloc-zero]\n");
        return NULL;
    }

    mem_zero(slot, sizeof(*slot));
    slot->used = 1u;
    slot->node_index = node_index;
    slot->chunk_index = chunk_index;
    slot->file_offset = (uint64_t)chunk_index * (uint64_t)chunk_size;
    slot->data_offset = data_offset;
    slot->data_size = chunk_size;
    fs->extent_data_next = data_offset + (uint64_t)chunk_size;
    fs->extent_count++;
    return slot;
}

static void myafs_reset_nodes(vfs_myafs_t* fs) {
    myafs_reset_extents(fs);
    for (uint32_t i = 0; i < MYAFS_MAX_NODES; i++) {
        myafs_node_clear(&fs->nodes[i]);
    }

    fs->nodes[0].used = 1u;
    fs->nodes[0].is_dir = 1u;
    str_copy(fs->nodes[0].path, "/", sizeof(fs->nodes[0].path));
}

static int myafs_decode_hex_payload(const char* hex, myafs_node_t* node) {
    size_t len;
    uint32_t pos = 0;

    if (!hex || !node) {
        return -1;
    }

    len = str_len(hex);
    if ((len & 1u) != 0u || (len / 2u) > MYAFS_FILE_DATA_MAX) {
        return -1;
    }
    if (myafs_node_ensure_capacity(node, (uint32_t)(len / 2u)) != 0) {
        return -1;
    }

    for (size_t i = 0; i < len; i += 2u) {
        int hi = hex_nibble(hex[i]);
        int lo = hex_nibble(hex[i + 1u]);
        if (hi < 0 || lo < 0) {
            return -1;
        }
        if (node->data) {
            node->data[pos] = (uint8_t)((hi << 4) | lo);
        }
        pos++;
    }

    node->size = pos;
    return 0;
}

static int myafs_parse_payload(vfs_myafs_t* fs, const uint8_t* payload, size_t payload_size) {
    char* line;
    size_t size;
    size_t pos = 0;
    uint8_t saw_magic = 0u;
    int rc = -1;

    if (!fs || !payload || payload_size == 0u) {
        return -1;
    }

    line = (char*)kmalloc((size_t)MYAFS_SERIALIZED_LINE_MAX);
    if (!line) {
        return -1;
    }

    myafs_reset_nodes(fs);
    size = str_nlen((const char*)payload, payload_size);

    while (pos < size) {
        size_t line_len = 0;
        size_t line_start = pos;

        while (pos < size && payload[pos] != '\n') {
            pos++;
            line_len++;
            if (line_len + 1u >= (size_t)MYAFS_SERIALIZED_LINE_MAX) {
                goto cleanup;
            }
        }
        if (pos < size && payload[pos] == '\n') {
            pos++;
        }

        for (size_t i = 0; i < line_len; i++) {
            line[i] = (char)payload[line_start + i];
        }
        line[line_len] = '\0';
        if (line_len > 0u && line[line_len - 1u] == '\r') {
            line[line_len - 1u] = '\0';
            line_len--;
        }
        if (line_len == 0u) {
            continue;
        }

        if (!saw_magic) {
            if (!str_eq(line, "MYAFS1")) {
                goto cleanup;
            }
            saw_magic = 1u;
            continue;
        }

        if (str_starts_with(line, "LABEL|")) {
            str_copy(fs->label, line + 6u, sizeof(fs->label));
            continue;
        }

        if (str_starts_with(line, "NODE|")) {
            char* p = line + 5u;
            char* type = p;
            char* path;
            char* payload_hex;
            char norm[MYAOS_PATH_MAX];
            int idx;

            while (*p && *p != '|') {
                p++;
            }
            if (*p != '|') {
                goto cleanup;
            }
            *p++ = '\0';

            path = p;
            while (*p && *p != '|') {
                p++;
            }
            if (*p != '|') {
                goto cleanup;
            }
            *p++ = '\0';
            payload_hex = p;

            if (normalize_path(path, norm, sizeof(norm)) != 0) {
                goto cleanup;
            }

            idx = find_node(fs, norm);
            if (idx < 0) {
                if (str_eq(norm, "/")) {
                    idx = 0;
                } else {
                    idx = alloc_node(fs);
                }
                if (idx < 0) {
                    goto cleanup;
                }
            }

            fs->nodes[idx].used = 1u;
            str_copy(fs->nodes[idx].path, norm, sizeof(fs->nodes[idx].path));

            if (str_eq(type, "D")) {
                fs->nodes[idx].is_dir = 1u;
                fs->nodes[idx].size = 0u;
                myafs_node_release_data(&fs->nodes[idx]);
            } else if (str_eq(type, "F")) {
                fs->nodes[idx].is_dir = 0u;
                if (myafs_decode_hex_payload(payload_hex, &fs->nodes[idx]) != 0) {
                    goto cleanup;
                }
            } else {
                goto cleanup;
            }
            continue;
        }

        goto cleanup;
    }

    rc = saw_magic ? 0 : -1;

cleanup:
    if (rc != 0) {
        myafs_reset_nodes(fs);
    }
    kfree(line);
    return rc;
}

static int myafs_payload_append_char(uint8_t* out, uint32_t out_size, uint32_t* pos, char c) {
    if (!out || !pos || *pos + 1u >= out_size) {
        return -1;
    }
    out[*pos] = (uint8_t)c;
    (*pos)++;
    return 0;
}

static int myafs_payload_append_text(uint8_t* out, uint32_t out_size, uint32_t* pos, const char* text) {
    size_t i = 0;

    if (!out || !pos || !text) {
        return -1;
    }

    while (text[i]) {
        if (myafs_payload_append_char(out, out_size, pos, text[i]) != 0) {
            return -1;
        }
        i++;
    }
    return 0;
}

static int myafs_serialize_payload(const vfs_myafs_t* fs, uint8_t* out, uint32_t out_size, uint32_t* out_size_written) {
    uint32_t pos = 0;

    if (!fs || !out || out_size == 0u || !out_size_written) {
        return -1;
    }

    if (myafs_payload_append_text(out, out_size, &pos, "MYAFS1\n") != 0 ||
        myafs_payload_append_text(out, out_size, &pos, "LABEL|") != 0 ||
        myafs_payload_append_text(out, out_size, &pos, fs->label) != 0 ||
        myafs_payload_append_char(out, out_size, &pos, '\n') != 0) {
        return -1;
    }

    for (uint32_t i = 0; i < MYAFS_MAX_NODES; i++) {
        if (!fs->nodes[i].used) {
            continue;
        }

        if (myafs_payload_append_text(out, out_size, &pos, "NODE|") != 0 ||
            myafs_payload_append_char(out, out_size, &pos, fs->nodes[i].is_dir ? 'D' : 'F') != 0 ||
            myafs_payload_append_char(out, out_size, &pos, '|') != 0 ||
            myafs_payload_append_text(out, out_size, &pos, fs->nodes[i].path) != 0 ||
            myafs_payload_append_char(out, out_size, &pos, '|') != 0) {
            return -1;
        }

        if (!fs->nodes[i].is_dir) {
            if (fs->nodes[i].size > 0u && (!fs->nodes[i].data || fs->nodes[i].capacity < fs->nodes[i].size)) {
                return -1;
            }
            for (uint32_t j = 0; j < fs->nodes[i].size; j++) {
                uint8_t b = fs->nodes[i].data[j];
                if (myafs_payload_append_char(out, out_size, &pos, hex_digit((uint8_t)(b >> 4u))) != 0 ||
                    myafs_payload_append_char(out, out_size, &pos, hex_digit(b)) != 0) {
                    return -1;
                }
            }
        }

        if (myafs_payload_append_char(out, out_size, &pos, '\n') != 0) {
            return -1;
        }
    }

    if (pos >= out_size) {
        return -1;
    }
    out[pos] = '\0';
    *out_size_written = pos;
    return 0;
}

static myafs_state_v2_t* myafs_v2_state_header(const vfs_myafs_t* fs) {
    if (!fs || !fs->disk || !fs->disk->image_base || fs->payload_offset >= fs->disk->image_size) {
        return NULL;
    }
    return (myafs_state_v2_t*)(void*)(fs->disk->image_base + fs->payload_offset);
}

static uint8_t* myafs_v2_state_nodes(myafs_state_v2_t* header) {
    uint32_t header_bytes;
    if (!header) {
        return NULL;
    }
    header_bytes = header->header_bytes;
    if (header_bytes < (uint32_t)sizeof(*header)) {
        return NULL;
    }
    return (uint8_t*)(void*)header + header_bytes;
}

static int myafs_v2_has_valid_header(const vfs_myafs_t* fs, const myafs_state_v2_t* hdr) {
    uint32_t cap;
    uint64_t node_table_bytes;

    if (!fs || !hdr || fs->payload_bytes < sizeof(*hdr)) {
        return 0;
    }
    if (!mem_eq(hdr->magic, (const uint8_t*)MYAFS_STATE_MAGIC, 7u)) {
        return 0;
    }
    if (hdr->version_major != MYAFS_ONDISK_VERSION_MAJOR || hdr->version_minor > MYAFS_ONDISK_VERSION_MINOR) {
        return 0;
    }
    if (hdr->header_bytes < sizeof(*hdr) || hdr->node_record_bytes < MYAFS_V2_NODE_META_BYTES) {
        return 0;
    }
    cap = hdr->node_capacity;
    if (cap == 0u || cap > MYAFS_MAX_NODES) {
        return 0;
    }
    node_table_bytes = (uint64_t)hdr->header_bytes + (uint64_t)cap * (uint64_t)hdr->node_record_bytes;
    if (node_table_bytes > fs->payload_bytes) {
        return 0;
    }
    if ((hdr->flags & MYAFS_V2_STATE_FLAG_EXTENTS) != 0u) {
        uint64_t rec_bytes = hdr->reserved[MYAFS_V2_STATE_EXTENT_RECORD_BYTES_INDEX];
        uint64_t rec_count = hdr->reserved[MYAFS_V2_STATE_EXTENT_COUNT_INDEX];
        uint64_t table_offset = hdr->reserved[MYAFS_V2_STATE_EXTENT_TABLE_OFFSET_INDEX];
        uint64_t data_offset = hdr->reserved[MYAFS_V2_STATE_EXTENT_DATA_OFFSET_INDEX];
        uint64_t data_bytes = hdr->reserved[MYAFS_V2_STATE_EXTENT_DATA_BYTES_INDEX];
        uint64_t chunk_size = hdr->reserved[MYAFS_V2_STATE_EXTENT_CHUNK_SIZE_INDEX];
        uint64_t table_bytes;

        if (rec_bytes != sizeof(myafs_extent_record_v2_t) || rec_count > MYAFS_V2_EXTENT_CAPACITY ||
            chunk_size == 0u || chunk_size > MYAFS_V2_EXTENT_CHUNK_BYTES || table_offset < node_table_bytes ||
            data_offset < table_offset) {
            return 0;
        }
        table_bytes = rec_count * rec_bytes;
        if (table_offset > fs->payload_bytes || table_bytes > fs->payload_bytes - table_offset ||
            data_offset > fs->payload_bytes || data_bytes > fs->payload_bytes - data_offset) {
            return 0;
        }
    }
    return 1;
}

static int myafs_import_extent_table(vfs_myafs_t* fs, const myafs_state_v2_t* hdr) {
    const uint8_t* table;
    uint32_t rec_count;

    myafs_reset_extents(fs);
    if ((hdr->flags & MYAFS_V2_STATE_FLAG_EXTENTS) == 0u) {
        return 0;
    }

    fs->extent_table_offset = hdr->reserved[MYAFS_V2_STATE_EXTENT_TABLE_OFFSET_INDEX];
    fs->extent_data_offset = hdr->reserved[MYAFS_V2_STATE_EXTENT_DATA_OFFSET_INDEX];
    fs->extent_chunk_size = (uint32_t)hdr->reserved[MYAFS_V2_STATE_EXTENT_CHUNK_SIZE_INDEX];
    if (fs->extent_chunk_size == 0u) {
        fs->extent_chunk_size = MYAFS_V2_EXTENT_CHUNK_BYTES;
    }
    fs->extent_data_next = fs->extent_data_offset;
    rec_count = (uint32_t)hdr->reserved[MYAFS_V2_STATE_EXTENT_COUNT_INDEX];
    table = fs->disk->image_base + fs->payload_offset + fs->extent_table_offset;

    for (uint32_t i = 0; i < rec_count; i++) {
        const myafs_extent_record_v2_t* rec = (const myafs_extent_record_v2_t*)(const void*)(
            table + (uint64_t)i * (uint64_t)sizeof(myafs_extent_record_v2_t)
        );
        myafs_runtime_extent_t* ext = &fs->extents[i];
        uint64_t end_offset;

        if (rec->node_index >= MYAFS_MAX_NODES || !fs->nodes[rec->node_index].used ||
            fs->nodes[rec->node_index].is_dir || rec->data_size == 0u ||
            rec->data_size > fs->extent_chunk_size || rec->data_offset < fs->extent_data_offset ||
            rec->data_offset > fs->payload_bytes || (uint64_t)rec->data_size > fs->payload_bytes - rec->data_offset) {
            return -1;
        }

        mem_zero(ext, sizeof(*ext));
        ext->used = 1u;
        ext->node_index = rec->node_index;
        ext->chunk_index = rec->chunk_index;
        ext->file_offset = rec->file_offset;
        ext->data_offset = rec->data_offset;
        ext->data_size = rec->data_size;

        end_offset = rec->data_offset + align_up_u64((uint64_t)rec->data_size, (uint64_t)MYAFS_V2_DEFAULT_BLOCK_SIZE);
        if (end_offset > fs->extent_data_next) {
            fs->extent_data_next = end_offset;
        }
    }

    fs->extent_count = rec_count;
    if (fs->extent_data_next < fs->extent_data_offset) {
        fs->extent_data_next = fs->extent_data_offset;
    }
    return 0;
}

static int myafs_promote_inline_to_extents(vfs_myafs_t* fs, uint32_t node_index);

static int myafs_v2_export_state(vfs_myafs_t* fs) {
    myafs_state_v2_t* hdr;
    uint8_t* node_table;
    myafs_extent_record_v2_t* extent_table;
    uint32_t count = 0u;
    uint32_t extent_count = 0u;
    uint64_t next_generation = 1u;
    uint64_t metadata_bytes = myafs_v2_compact_extent_data_offset();

    if (!fs || !fs->v2_native || fs->payload_bytes < metadata_bytes) {
        return -1;
    }

    hdr = myafs_v2_state_header(fs);
    if (!hdr) {
        return -1;
    }
    if (myafs_v2_has_valid_header(fs, hdr)) {
        next_generation = hdr->generation + 1u;
        if (next_generation == 0u) {
            next_generation = 1u;
        }
    }

    if (fs->extent_chunk_size == 0u) {
        fs->extent_chunk_size = MYAFS_V2_EXTENT_CHUNK_BYTES;
    }
    if (fs->extent_table_offset == 0u) {
        fs->extent_table_offset = myafs_v2_compact_extent_table_offset();
    }
    if (fs->extent_data_offset == 0u) {
        fs->extent_data_offset = myafs_v2_compact_extent_data_offset();
    }
    if (fs->extent_data_next < fs->extent_data_offset) {
        fs->extent_data_next = fs->extent_data_offset;
    }

    for (uint32_t i = 0; i < MYAFS_MAX_NODES; i++) {
        if (fs->nodes[i].used && !fs->nodes[i].is_dir && fs->nodes[i].size > 0u &&
            !fs->nodes[i].extent_backed && myafs_promote_inline_to_extents(fs, i) != 0) {
            return -1;
        }
    }

    mem_zero(hdr, (size_t)metadata_bytes);
    for (uint32_t i = 0; i < 8u; i++) {
        hdr->magic[i] = (uint8_t)MYAFS_STATE_MAGIC[i];
    }
    hdr->version_major = MYAFS_ONDISK_VERSION_MAJOR;
    hdr->version_minor = MYAFS_ONDISK_VERSION_MINOR;
    hdr->header_bytes = (uint32_t)sizeof(*hdr);
    hdr->node_capacity = MYAFS_MAX_NODES;
    hdr->node_record_bytes = (uint32_t)sizeof(myafs_state_node_meta_v2_t);
    hdr->flags = MYAFS_V2_STATE_FLAG_EXTENTS;
    hdr->generation = next_generation;
    hdr->reserved[MYAFS_V2_STATE_EXTENT_RECORD_BYTES_INDEX] = sizeof(myafs_extent_record_v2_t);
    hdr->reserved[MYAFS_V2_STATE_EXTENT_TABLE_OFFSET_INDEX] = fs->extent_table_offset;
    hdr->reserved[MYAFS_V2_STATE_EXTENT_DATA_OFFSET_INDEX] = fs->extent_data_offset;
    hdr->reserved[MYAFS_V2_STATE_EXTENT_CHUNK_SIZE_INDEX] = fs->extent_chunk_size;

    node_table = myafs_v2_state_nodes(hdr);
    extent_table = (myafs_extent_record_v2_t*)(void*)((uint8_t*)(void*)hdr + fs->extent_table_offset);
    if (!node_table || !extent_table) {
        return -1;
    }

    for (uint32_t i = 0; i < MYAFS_MAX_NODES; i++) {
        uint8_t* rec = node_table + (uint64_t)i * (uint64_t)sizeof(myafs_state_node_meta_v2_t);
        uint16_t flags = 0u;

        if (!fs->nodes[i].used) {
            continue;
        }
        if (!fs->nodes[i].is_dir && fs->nodes[i].extent_backed && fs->nodes[i].size > 0u) {
            flags |= MYAFS_V2_NODE_FLAG_EXTENTS;
        }
        rec[0] = 1u;
        rec[1] = fs->nodes[i].is_dir ? 1u : 0u;
        write_le16(rec + 2u, flags);
        write_le32(rec + 4u, fs->nodes[i].is_dir ? 0u : fs->nodes[i].size);
        str_copy((char*)(void*)(rec + 8u), fs->nodes[i].path, MYAFS_V2_NODE_PATH_MAX);
        count++;
    }

    for (uint32_t i = 0; i < MYAFS_V2_EXTENT_CAPACITY; i++) {
        if (!fs->extents[i].used) {
            continue;
        }
        if (extent_count >= MYAFS_V2_EXTENT_CAPACITY) {
            return -1;
        }
        extent_table[extent_count].node_index = fs->extents[i].node_index;
        extent_table[extent_count].chunk_index = fs->extents[i].chunk_index;
        extent_table[extent_count].file_offset = fs->extents[i].file_offset;
        extent_table[extent_count].data_offset = fs->extents[i].data_offset;
        extent_table[extent_count].data_size = fs->extents[i].data_size;
        extent_table[extent_count].checksum = 0u;
        extent_count++;
    }

    hdr->node_count = count;
    hdr->reserved[MYAFS_V2_STATE_EXTENT_COUNT_INDEX] = extent_count;
    hdr->reserved[MYAFS_V2_STATE_EXTENT_DATA_BYTES_INDEX] =
        (fs->extent_data_next > fs->extent_data_offset) ? (fs->extent_data_next - fs->extent_data_offset) : 0u;
    fs->extent_count = extent_count;
    return 0;
}

static int myafs_v2_import_state(vfs_myafs_t* fs, const myafs_state_v2_t* hdr) {
    const uint8_t* nodes;
    uint8_t saw_root = 0u;
    uint32_t rec_size;
    uint32_t rec_data_bytes = 0u;

    if (!fs || !hdr || !myafs_v2_has_valid_header(fs, hdr)) {
        return -1;
    }

    rec_size = hdr->node_record_bytes;
    if (rec_size > MYAFS_V2_NODE_DATA_OFFSET) {
        rec_data_bytes = rec_size - MYAFS_V2_NODE_DATA_OFFSET;
    }
    nodes = (const uint8_t*)(const void*)myafs_v2_state_nodes((myafs_state_v2_t*)(void*)hdr);
    if (!nodes) {
        return -1;
    }

    myafs_reset_nodes(fs);
    for (uint32_t i = 0; i < hdr->node_capacity; i++) {
        const uint8_t* rec = nodes + ((uint64_t)i * (uint64_t)rec_size);
        char raw_path[MYAFS_V2_NODE_PATH_MAX + 1u];
        char norm[MYAFS_V2_NODE_PATH_MAX];
        uint8_t used = rec[0];
        uint8_t is_dir = rec[1];
        uint16_t flags = read_le16(rec + 2u);
        uint32_t size = read_le32(rec + 4u);
        uint32_t idx = i;

        if (!used) {
            continue;
        }
        if ((flags & (uint16_t)~MYAFS_V2_NODE_FLAG_EXTENTS) != 0u || idx >= MYAFS_MAX_NODES) {
            goto fail;
        }

        for (uint32_t j = 0; j < MYAFS_V2_NODE_PATH_MAX; j++) {
            raw_path[j] = (char)rec[8u + j];
        }
        raw_path[MYAFS_V2_NODE_PATH_MAX] = '\0';
        if (str_nlen(raw_path, MYAFS_V2_NODE_PATH_MAX) == MYAFS_V2_NODE_PATH_MAX) {
            goto fail;
        }
        if (normalize_path(raw_path, norm, sizeof(norm)) != 0) {
            goto fail;
        }

        myafs_node_clear(&fs->nodes[idx]);
        fs->nodes[idx].used = 1u;
        fs->nodes[idx].is_dir = is_dir ? 1u : 0u;
        fs->nodes[idx].extent_backed = 0u;
        str_copy(fs->nodes[idx].path, norm, sizeof(fs->nodes[idx].path));

        if (fs->nodes[idx].is_dir) {
            fs->nodes[idx].size = 0u;
            myafs_node_release_data(&fs->nodes[idx]);
        } else if ((flags & MYAFS_V2_NODE_FLAG_EXTENTS) != 0u) {
            fs->nodes[idx].size = size;
            fs->nodes[idx].extent_backed = 1u;
            myafs_node_release_data(&fs->nodes[idx]);
        } else {
            if (size > MYAFS_FILE_DATA_MAX || size > rec_data_bytes) {
                goto fail;
            }
            if (myafs_node_set_data(&fs->nodes[idx], rec + MYAFS_V2_NODE_DATA_OFFSET, size) != 0) {
                goto fail;
            }
        }

        if (str_eq(norm, "/") && fs->nodes[idx].is_dir) {
            saw_root = 1u;
        }
    }

    if (myafs_import_extent_table(fs, hdr) != 0) {
        goto fail;
    }

    if (!saw_root) {
        fs->nodes[0].used = 1u;
        fs->nodes[0].is_dir = 1u;
        fs->nodes[0].size = 0u;
        fs->nodes[0].extent_backed = 0u;
        str_copy(fs->nodes[0].path, "/", sizeof(fs->nodes[0].path));
    }
    return 0;

fail:
    myafs_reset_nodes(fs);
    return -1;
}
int vfs_myafs_probe_disk(const blockio_disk_t* disk) {
    const uint8_t* image;
    uint64_t sb_offset;
    const myafs_superblock_v2_t* sb2;

    if (!disk || !disk->image_base || disk->image_size < 8u) {
        return 0;
    }

    image = disk->image_base;
    if (mem_eq(image, (const uint8_t*)"MYAFS1", 6u)) {
        return 1;
    }

    sb_offset = (uint64_t)MYAFS_V2_SB_BLOCK * (uint64_t)MYAFS_V2_DEFAULT_BLOCK_SIZE;
    if (disk->image_size < sb_offset + sizeof(*sb2)) {
        return 0;
    }

    sb2 = (const myafs_superblock_v2_t*)(const void*)(image + sb_offset);
    if (!mem_eq(sb2->magic, (const uint8_t*)MYAFS_SUPERBLOCK_MAGIC, 7u)) {
        return 0;
    }
    return sb2->version_major == MYAFS_ONDISK_VERSION_MAJOR;
}

int vfs_myafs_disk_label(const blockio_disk_t* disk, char* out, size_t out_size) {
    const myafs_superblock_v2_t* sb2;
    uint64_t sb_offset;
    size_t i = 0u;

    if (out && out_size > 0u) {
        out[0] = '\0';
    }
    if (!disk || !disk->image_base || !out || out_size == 0u) {
        return -1;
    }

    sb_offset = (uint64_t)MYAFS_V2_SB_BLOCK * (uint64_t)MYAFS_V2_DEFAULT_BLOCK_SIZE;
    if (disk->image_size < sb_offset + sizeof(*sb2)) {
        return -1;
    }

    sb2 = (const myafs_superblock_v2_t*)(const void*)(disk->image_base + sb_offset);
    if (!mem_eq(sb2->magic, (const uint8_t*)MYAFS_SUPERBLOCK_MAGIC, 7u) ||
        sb2->version_major != MYAFS_ONDISK_VERSION_MAJOR) {
        return -1;
    }

    while (i + 1u < out_size && i < sizeof(sb2->label) && sb2->label[i]) {
        out[i] = sb2->label[i];
        i++;
    }
    out[i] = '\0';
    return 0;
}

int vfs_myafs_mount_disk(vfs_myafs_t* mount, const blockio_disk_t* disk) {
    const uint8_t* image;
    uint64_t sb_offset;
    const myafs_superblock_v2_t* sb2;

    if (!mount || !disk || !disk->image_base || disk->image_size < 8u) {
        return -1;
    }

    vfs_myafs_init(mount, "myafs");
    mount->disk = disk;

    image = disk->image_base;
    if (mem_eq(image, (const uint8_t*)"MYAFS1", 6u)) {
        size_t scan = (size_t)((disk->image_size < MYAFS_SCAN_LIMIT) ? disk->image_size : MYAFS_SCAN_LIMIT);
        if (myafs_parse_payload(mount, image, scan) != 0) {
            return -1;
        }
        mount->backing = MYAFS_BACKING_LEGACY;
        mount->payload_offset = 0u;
        mount->payload_bytes = disk->image_size;
        return 0;
    }

    sb_offset = (uint64_t)MYAFS_V2_SB_BLOCK * (uint64_t)MYAFS_V2_DEFAULT_BLOCK_SIZE;
    if (disk->image_size < sb_offset + sizeof(*sb2)) {
        return -1;
    }

    sb2 = (const myafs_superblock_v2_t*)(const void*)(image + sb_offset);
    if (!mem_eq(sb2->magic, (const uint8_t*)MYAFS_SUPERBLOCK_MAGIC, 7u) ||
        sb2->version_major != MYAFS_ONDISK_VERSION_MAJOR ||
        sb2->block_size == 0u) {
        return -1;
    }

    {
        uint64_t data_offset = sb2->data_start * (uint64_t)sb2->block_size;
        uint64_t recovery_offset = sb2->recovery_log_start * (uint64_t)sb2->block_size;
        uint64_t payload_bytes_u64;
        myafs_state_v2_t* state_hdr;
        size_t scan;
        const uint8_t* payload;
        size_t label_len;

        if (recovery_offset <= data_offset || recovery_offset > disk->image_size) {
            return -1;
        }

        payload_bytes_u64 = recovery_offset - data_offset;
        mount->payload_offset = data_offset;
        mount->payload_bytes = payload_bytes_u64;
        mount->backing = MYAFS_BACKING_V2;
        mount->v2_native = 0u;
        mount->dirty = 0u;

        label_len = str_nlen(sb2->label, sizeof(sb2->label));
        if (label_len > 0u) {
            for (size_t i = 0; i < label_len && i + 1u < sizeof(mount->label); i++) {
                mount->label[i] = sb2->label[i];
                mount->label[i + 1u] = '\0';
            }
        }

        if (payload_bytes_u64 == 0u) {
            return 0;
        }
        if (mount->payload_bytes < myafs_v2_compact_extent_data_offset()) {
            return -1;
        }

        state_hdr = myafs_v2_state_header(mount);
        if (state_hdr && myafs_v2_has_valid_header(mount, state_hdr)) {
            if (myafs_v2_import_state(mount, state_hdr) != 0) {
                return -1;
            }
            mount->v2_native = 1u;
            return 0;
        }

        payload = image + data_offset;
        scan = (size_t)((payload_bytes_u64 < MYAFS_SCAN_LIMIT) ? payload_bytes_u64 : MYAFS_SCAN_LIMIT);
        if (scan >= 6u && mem_eq(payload, (const uint8_t*)"MYAFS1", 6u)) {
            if (myafs_parse_payload(mount, payload, scan) != 0) {
                return -1;
            }
        } else {
            myafs_reset_nodes(mount);
        }
        mount->v2_native = 1u;
        if (myafs_v2_export_state(mount) != 0) {
            return -1;
        }
        mount->dirty = blockio_writeback_available(disk) ? 1u : 0u;
    }

    return 0;
}

static int myafs_prepare_file_for_write(vfs_myafs_t* fs, const char* path, char* out_norm, size_t norm_size, uint32_t* out_idx) {
    char parent[MYAOS_PATH_MAX];
    int parent_idx;
    int idx;

    if (!fs || !out_norm || !out_idx || normalize_path(path, out_norm, norm_size) != 0 || str_eq(out_norm, "/")) {
        return -1;
    }
    if (get_parent_path(out_norm, parent, sizeof(parent)) != 0) {
        return -1;
    }

    parent_idx = find_node(fs, parent);
    if (parent_idx < 0 || fs->nodes[parent_idx].is_dir == 0u) {
        return -1;
    }

    idx = find_node(fs, out_norm);
    if (idx < 0) {
        idx = alloc_node(fs);
        if (idx < 0) {
            return -1;
        }
        fs->nodes[idx].used = 1u;
        fs->nodes[idx].is_dir = 0u;
        fs->nodes[idx].extent_backed = 0u;
        fs->nodes[idx].size = 0u;
        fs->nodes[idx].capacity = 0u;
        fs->nodes[idx].data = NULL;
        str_copy(fs->nodes[idx].path, out_norm, sizeof(fs->nodes[idx].path));
    } else if (fs->nodes[idx].is_dir) {
        return -1;
    }

    *out_idx = (uint32_t)idx;
    return 0;
}

static int myafs_promote_inline_to_extents(vfs_myafs_t* fs, uint32_t node_index) {
    myafs_node_t* node;
    uint32_t chunk_size;
    uint32_t pos = 0u;

    if (!fs || !fs->v2_native || node_index >= MYAFS_MAX_NODES) {
        return -1;
    }
    node = &fs->nodes[node_index];
    if (!node->used || node->is_dir || node->extent_backed) {
        return 0;
    }
    if (node->size > 0u && (!node->data || node->capacity < node->size)) {
        return -1;
    }

    chunk_size = fs->extent_chunk_size ? fs->extent_chunk_size : MYAFS_V2_EXTENT_CHUNK_BYTES;
    while (pos < node->size) {
        uint32_t chunk_index = pos / chunk_size;
        uint32_t in_chunk = pos % chunk_size;
        uint32_t part = node->size - pos;
        myafs_runtime_extent_t* ext;

        if (part > chunk_size - in_chunk) {
            part = chunk_size - in_chunk;
        }
        ext = myafs_find_extent(fs, node_index, chunk_index);
        if (!ext) {
            ext = myafs_alloc_extent(fs, node_index, chunk_index);
        }
        if (!ext || myafs_disk_write_payload(fs, ext->data_offset + in_chunk, node->data + pos, part) != 0) {
            return -1;
        }
        pos += part;
    }

    node->extent_backed = 1u;
    myafs_node_release_data(node);
    return 0;
}

static int myafs_read_inline_at(myafs_node_t* node, uint64_t offset, uint8_t* out_buf, uint32_t out_buf_size, uint32_t* out_read) {
    uint32_t copy_len;

    if (!node || !out_read || (out_buf_size != 0u && !out_buf)) {
        return -1;
    }
    *out_read = 0u;
    if (offset >= (uint64_t)node->size || out_buf_size == 0u) {
        return 0;
    }
    if (!node->data && node->size > 0u) {
        return -1;
    }
    copy_len = node->size - (uint32_t)offset;
    if (copy_len > out_buf_size) {
        copy_len = out_buf_size;
    }
    mem_copy(out_buf, node->data + (uint32_t)offset, copy_len);
    *out_read = copy_len;
    return 0;
}

static int myafs_write_inline_at(
    myafs_node_t* node,
    uint64_t offset,
    const uint8_t* data,
    uint32_t size,
    uint32_t* out_written
) {
    uint32_t end;

    if (!node || (size != 0u && !data) || offset > (uint64_t)MYAFS_FILE_DATA_MAX ||
        (uint64_t)size > (uint64_t)MYAFS_FILE_DATA_MAX - offset) {
        return -1;
    }
    if (size == 0u) {
        if (out_written) {
            *out_written = 0u;
        }
        return 0;
    }
    end = (uint32_t)offset + size;
    if (myafs_node_ensure_capacity(node, end) != 0) {
        return -1;
    }
    if ((uint32_t)offset > node->size) {
        for (uint32_t i = node->size; i < (uint32_t)offset; i++) {
            node->data[i] = 0u;
        }
    }
    if (size > 0u) {
        mem_copy(node->data + (uint32_t)offset, data, size);
    }
    if (end > node->size) {
        node->size = end;
    }
    if (out_written) {
        *out_written = size;
    }
    return 0;
}

static int myafs_read_extents_at(
    vfs_myafs_t* fs,
    uint32_t node_index,
    uint64_t offset,
    uint8_t* out_buf,
    uint32_t out_buf_size,
    uint32_t* out_read
) {
    myafs_node_t* node;
    uint32_t chunk_size;
    uint32_t want;
    uint32_t done = 0u;

    if (!fs || node_index >= MYAFS_MAX_NODES || !out_read || (out_buf_size != 0u && !out_buf)) {
        return -1;
    }
    *out_read = 0u;
    node = &fs->nodes[node_index];
    if (offset >= (uint64_t)node->size || out_buf_size == 0u) {
        return 0;
    }
    want = node->size - (uint32_t)offset;
    if (want > out_buf_size) {
        want = out_buf_size;
    }
    for (uint32_t i = 0; i < want; i++) {
        out_buf[i] = 0u;
    }

    chunk_size = fs->extent_chunk_size ? fs->extent_chunk_size : MYAFS_V2_EXTENT_CHUNK_BYTES;
    while (done < want) {
        uint64_t file_pos = offset + done;
        uint32_t chunk_index = (uint32_t)(file_pos / (uint64_t)chunk_size);
        uint32_t in_chunk = (uint32_t)(file_pos % (uint64_t)chunk_size);
        uint32_t part = want - done;
        myafs_runtime_extent_t* ext;

        if (part > chunk_size - in_chunk) {
            part = chunk_size - in_chunk;
        }
        ext = myafs_find_extent(fs, node_index, chunk_index);
        if (ext) {
            if ((uint64_t)in_chunk >= ext->data_size) {
                done += part;
                continue;
            }
            if (part > ext->data_size - in_chunk) {
                part = ext->data_size - in_chunk;
            }
            if (myafs_disk_read_payload(fs, ext->data_offset + in_chunk, out_buf + done, part) != 0) {
                return -1;
            }
        }
        done += part;
    }

    *out_read = want;
    return 0;
}

static int myafs_write_extents_at(
    vfs_myafs_t* fs,
    uint32_t node_index,
    uint64_t offset,
    const uint8_t* data,
    uint32_t size,
    uint32_t* out_written
) {
    myafs_node_t* node;
    uint32_t chunk_size;
    uint32_t done = 0u;
    uint64_t end;

    if (!fs || node_index >= MYAFS_MAX_NODES || (size != 0u && !data) || offset > 0xFFFFFFFFull ||
        (uint64_t)size > 0xFFFFFFFFull - offset) {
        return -1;
    }
    if (out_written) {
        *out_written = 0u;
    }
    node = &fs->nodes[node_index];
    if (!node->extent_backed && myafs_promote_inline_to_extents(fs, node_index) != 0) {
        myafs_dbg_puts("[myafs write-promote]\n");
        return -1;
    }
    node->extent_backed = 1u;
    if (size == 0u) {
        return 0;
    }

    chunk_size = fs->extent_chunk_size ? fs->extent_chunk_size : MYAFS_V2_EXTENT_CHUNK_BYTES;
    while (done < size) {
        uint64_t file_pos = offset + done;
        uint32_t chunk_index = (uint32_t)(file_pos / (uint64_t)chunk_size);
        uint32_t in_chunk = (uint32_t)(file_pos % (uint64_t)chunk_size);
        uint32_t part = size - done;
        myafs_runtime_extent_t* ext;

        if (part > chunk_size - in_chunk) {
            part = chunk_size - in_chunk;
        }
        ext = myafs_find_extent(fs, node_index, chunk_index);
        if (!ext) {
            ext = myafs_alloc_extent(fs, node_index, chunk_index);
        }
        if (!ext) {
            myafs_dbg_puts("[myafs write-alloc]\n");
            return -1;
        }
        if (myafs_disk_write_payload(fs, ext->data_offset + in_chunk, data + done, part) != 0) {
            myafs_dbg_puts("[myafs write-disk]\n");
            return -1;
        }
        done += part;
    }

    end = offset + (uint64_t)size;
    if (end > node->size) {
        node->size = (uint32_t)end;
    }
    if (out_written) {
        *out_written = done;
    }
    return 0;
}

static int myafs_ops_list(void* ctx, const char* path, myaos_dirent_t* out, size_t max_entries, size_t* out_count) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    char norm[MYAOS_PATH_MAX];
    size_t count = 0;

    if (!fs || !out || !out_count || normalize_path(path, norm, sizeof(norm)) != 0) {
        return -1;
    }

    {
        int dir_idx = find_node(fs, norm);
        if (dir_idx < 0 || fs->nodes[dir_idx].is_dir == 0u) {
            return -1;
        }
    }

    for (uint32_t i = 0; i < MYAFS_MAX_NODES; i++) {
        char child_name[MYAOS_NAME_MAX];
        uint8_t is_direct = 0;
        uint8_t duplicate = 0;

        if (!fs->nodes[i].used || str_eq(fs->nodes[i].path, norm)) {
            continue;
        }
        if (extract_child_name(norm, fs->nodes[i].path, child_name, sizeof(child_name), &is_direct) != 0) {
            continue;
        }

        for (size_t j = 0; j < count; j++) {
            if (str_eq_ci(out[j].name, child_name)) {
                duplicate = 1;
                break;
            }
        }
        if (duplicate || count >= max_entries) {
            continue;
        }

        str_copy(out[count].name, child_name, sizeof(out[count].name));
        if (!is_direct) {
            out[count].type = MYAOS_NODE_DIR;
            out[count].size = 0;
        } else {
            out[count].type = fs->nodes[i].is_dir ? MYAOS_NODE_DIR : MYAOS_NODE_FILE;
            out[count].size = fs->nodes[i].is_dir ? 0u : fs->nodes[i].size;
        }
        count++;
    }

    *out_count = count;
    return 0;
}

static int myafs_ops_read_file(void* ctx, const char* path, uint8_t* out_buf, uint32_t out_buf_size, uint32_t* out_size) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    char norm[MYAOS_PATH_MAX];
    int idx;
    uint32_t read = 0u;

    if (!fs || !out_buf || !out_size || normalize_path(path, norm, sizeof(norm)) != 0) {
        return -1;
    }

    idx = find_node(fs, norm);
    if (idx < 0 || fs->nodes[idx].is_dir || fs->nodes[idx].size > out_buf_size) {
        return -1;
    }

    if (fs->nodes[idx].extent_backed) {
        if (myafs_read_extents_at(fs, (uint32_t)idx, 0u, out_buf, out_buf_size, &read) != 0 ||
            read != fs->nodes[idx].size) {
            return -1;
        }
        *out_size = read;
        return 0;
    }

    if (myafs_read_inline_at(&fs->nodes[idx], 0u, out_buf, out_buf_size, out_size) != 0 ||
        *out_size != fs->nodes[idx].size) {
        return -1;
    }
    return 0;
}

static int myafs_mark_dirty(vfs_myafs_t* fs) {
    if (!fs) {
        return -1;
    }
    fs->dirty = 1u;
    return 0;
}

static int myafs_ops_write_file(void* ctx, const char* path, const uint8_t* data, uint32_t size) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    char norm[MYAOS_PATH_MAX];
    uint32_t idx;
    uint32_t written = 0u;

    if (!fs || (size > 0u && !data)) {
        return -1;
    }
    if (myafs_prepare_file_for_write(fs, path, norm, sizeof(norm), &idx) != 0) {
        return -1;
    }

    if (fs->v2_native) {
        myafs_release_extents_for_node(fs, idx);
        myafs_node_release_data(&fs->nodes[idx]);
        fs->nodes[idx].extent_backed = 1u;
        fs->nodes[idx].size = 0u;
        if (size > 0u && myafs_write_extents_at(fs, idx, 0u, data, size, &written) != 0) {
            return -1;
        }
    } else if (size > MYAFS_FILE_DATA_MAX || myafs_node_set_data(&fs->nodes[idx], data, size) != 0) {
        return -1;
    }
    if (myafs_mark_dirty(fs) != 0) {
        return -1;
    }
    return 0;
}

static int myafs_ops_file_size(void* ctx, const char* path, uint64_t* out_size) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    char norm[MYAOS_PATH_MAX];
    int idx;

    if (!fs || !out_size || normalize_path(path, norm, sizeof(norm)) != 0) {
        return -1;
    }
    idx = find_node(fs, norm);
    if (idx < 0 || fs->nodes[idx].is_dir) {
        return -1;
    }
    *out_size = fs->nodes[idx].size;
    return 0;
}

static int myafs_ops_read_at(
    void* ctx,
    const char* path,
    uint64_t offset,
    uint8_t* out_buf,
    uint32_t out_buf_size,
    uint32_t* out_read
) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    char norm[MYAOS_PATH_MAX];
    int idx;

    if (!fs || !out_read || (out_buf_size != 0u && !out_buf) || normalize_path(path, norm, sizeof(norm)) != 0) {
        return -1;
    }
    idx = find_node(fs, norm);
    if (idx < 0 || fs->nodes[idx].is_dir) {
        return -1;
    }
    if (fs->nodes[idx].extent_backed) {
        return myafs_read_extents_at(fs, (uint32_t)idx, offset, out_buf, out_buf_size, out_read);
    }
    return myafs_read_inline_at(&fs->nodes[idx], offset, out_buf, out_buf_size, out_read);
}

static int myafs_ops_write_at(
    void* ctx,
    const char* path,
    uint64_t offset,
    const uint8_t* data,
    uint32_t size,
    uint32_t* out_written
) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    char norm[MYAOS_PATH_MAX];
    uint32_t idx;
    int rc;

    if (!fs || (size != 0u && !data) || offset > 0xFFFFFFFFull ||
        myafs_prepare_file_for_write(fs, path, norm, sizeof(norm), &idx) != 0) {
        myafs_dbg_puts("[myafs write-prepare]\n");
        return -1;
    }
    if (fs->v2_native || fs->nodes[idx].extent_backed ||
        offset + (uint64_t)size > (uint64_t)MYAFS_FILE_DATA_MAX) {
        rc = myafs_write_extents_at(fs, idx, offset, data, size, out_written);
    } else {
        rc = myafs_write_inline_at(&fs->nodes[idx], offset, data, size, out_written);
    }
    if (rc != 0) {
        return -1;
    }
    return myafs_mark_dirty(fs);
}

static int myafs_ops_truncate(void* ctx, const char* path, uint64_t size) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    char norm[MYAOS_PATH_MAX];
    uint32_t idx;

    if (!fs || size > 0xFFFFFFFFull ||
        myafs_prepare_file_for_write(fs, path, norm, sizeof(norm), &idx) != 0) {
        return -1;
    }

    if (fs->v2_native) {
        myafs_release_extents_for_node(fs, idx);
        myafs_node_release_data(&fs->nodes[idx]);
        fs->nodes[idx].extent_backed = size > 0u ? 1u : 0u;
        fs->nodes[idx].size = (uint32_t)size;
    } else {
        if (size > MYAFS_FILE_DATA_MAX || myafs_node_ensure_capacity(&fs->nodes[idx], (uint32_t)size) != 0) {
            return -1;
        }
        if ((uint32_t)size > fs->nodes[idx].size) {
            for (uint32_t i = fs->nodes[idx].size; i < (uint32_t)size; i++) {
                fs->nodes[idx].data[i] = 0u;
            }
        }
        fs->nodes[idx].size = (uint32_t)size;
    }
    return myafs_mark_dirty(fs);
}

static int myafs_ops_mkdir(void* ctx, const char* path) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    char norm[MYAOS_PATH_MAX];
    char parent[MYAOS_PATH_MAX];
    int parent_idx;
    int idx;

    if (!fs || normalize_path(path, norm, sizeof(norm)) != 0 || str_eq(norm, "/")) {
        return -1;
    }

    idx = find_node(fs, norm);
    if (idx >= 0) {
        return fs->nodes[idx].is_dir ? 0 : -1;
    }

    if (get_parent_path(norm, parent, sizeof(parent)) != 0) {
        return -1;
    }
    parent_idx = find_node(fs, parent);
    if (parent_idx < 0 || fs->nodes[parent_idx].is_dir == 0u) {
        return -1;
    }

    idx = alloc_node(fs);
    if (idx < 0) {
        return -1;
    }

    fs->nodes[idx].used = 1u;
    fs->nodes[idx].is_dir = 1u;
    fs->nodes[idx].size = 0;
    str_copy(fs->nodes[idx].path, norm, sizeof(fs->nodes[idx].path));
    return myafs_mark_dirty(fs);
}

static int myafs_ops_touch(void* ctx, const char* path) {
    static const uint8_t empty = 0;
    return myafs_ops_write_file(ctx, path, &empty, 0);
}

static int myafs_ops_remove(void* ctx, const char* path) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    char norm[MYAOS_PATH_MAX];
    int idx;

    if (!fs || normalize_path(path, norm, sizeof(norm)) != 0 || str_eq(norm, "/")) {
        return -1;
    }

    idx = find_node(fs, norm);
    if (idx < 0) {
        return -1;
    }
    if (fs->nodes[idx].is_dir && has_children(fs, norm)) {
        return -1;
    }

    myafs_release_extents_for_node(fs, (uint32_t)idx);
    myafs_node_clear(&fs->nodes[idx]);
    return myafs_mark_dirty(fs);
}

static int myafs_ops_is_dir(void* ctx, const char* path) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    char norm[MYAOS_PATH_MAX];
    int idx;

    if (!fs || normalize_path(path, norm, sizeof(norm)) != 0) {
        return 0;
    }

    idx = find_node(fs, norm);
    if (idx < 0) {
        return 0;
    }
    return fs->nodes[idx].is_dir ? 1 : 0;
}

static int myafs_writeback_available(const vfs_myafs_t* fs) {
    if (!fs) {
        return 0;
    }
    if (fs->backing == MYAFS_BACKING_MEM) {
        return 1;
    }
    if (!fs->disk) {
        return 0;
    }
    return blockio_writeback_available(fs->disk);
}

static int myafs_ops_sync(void* ctx) {
    vfs_myafs_t* fs = (vfs_myafs_t*)ctx;
    uint8_t* payload_base;
    uint32_t payload_size;
    uint32_t written = 0;

    if (!fs) {
        return -1;
    }
    if (!fs->dirty || fs->backing == MYAFS_BACKING_MEM) {
        return 0;
    }
    if (!fs->disk || !fs->disk->image_base || fs->disk->read_only) {
        return -1;
    }
    if (!myafs_writeback_available(fs)) {
        return 0;
    }

    if (fs->v2_native) {
        if (myafs_v2_export_state(fs) != 0) {
            return -1;
        }
        if (blockio_writeback_disk(fs->disk) != 0) {
            return -1;
        }
        fs->dirty = 0u;
        return 0;
    }

    payload_base = fs->disk->image_base + fs->payload_offset;
    if (fs->payload_bytes > 0xFFFFFFFFull) {
        return -1;
    }
    payload_size = (uint32_t)fs->payload_bytes;
    if (payload_size == 0u || fs->payload_offset >= fs->disk->image_size) {
        return -1;
    }
    if (fs->payload_offset + (uint64_t)payload_size > fs->disk->image_size) {
        payload_size = (uint32_t)(fs->disk->image_size - fs->payload_offset);
    }

    if (myafs_serialize_payload(fs, payload_base, payload_size, &written) != 0) {
        return -1;
    }
    if (blockio_writeback_disk(fs->disk) != 0) {
        return -1;
    }

    fs->dirty = 0u;
    return 0;
}

static int myafs_ops_can_persist_write(void* ctx) {
    const vfs_myafs_t* fs = (const vfs_myafs_t*)ctx;

    if (!fs) {
        return 0;
    }
    if (fs->backing == MYAFS_BACKING_MEM) {
        return 1;
    }
    return (fs->disk && !fs->disk->read_only && blockio_writeback_available(fs->disk)) ? 1 : 0;
}

static const vfs_ops_t g_myafs_ops = {
    .list = myafs_ops_list,
    .read_file = myafs_ops_read_file,
    .write_file = myafs_ops_write_file,
    .file_size = myafs_ops_file_size,
    .read_at = myafs_ops_read_at,
    .write_at = myafs_ops_write_at,
    .truncate = myafs_ops_truncate,
    .mkdir = myafs_ops_mkdir,
    .touch = myafs_ops_touch,
    .remove = myafs_ops_remove,
    .is_dir = myafs_ops_is_dir,
    .sync = myafs_ops_sync,
    .can_persist_write = myafs_ops_can_persist_write,
};

void vfs_myafs_init(vfs_myafs_t* mount, const char* label) {
    if (!mount) {
        return;
    }

    str_copy(mount->label, label ? label : "myafs", sizeof(mount->label));
    mount->disk = NULL;
    mount->payload_offset = 0u;
    mount->payload_bytes = 0u;
    mount->extent_table_offset = myafs_v2_compact_extent_table_offset();
    mount->extent_data_offset = myafs_v2_compact_extent_data_offset();
    mount->extent_data_next = mount->extent_data_offset;
    mount->extent_count = 0u;
    mount->extent_chunk_size = MYAFS_V2_EXTENT_CHUNK_BYTES;
    mount->backing = MYAFS_BACKING_MEM;
    mount->dirty = 0u;
    mount->v2_native = 0u;
    mount->reserved0[0] = 0u;
    mount->reserved0[1] = 0u;
    mount->reserved0[2] = 0u;
    myafs_reset_nodes(mount);
}

const vfs_ops_t* vfs_myafs_ops(void) {
    return &g_myafs_ops;
}
