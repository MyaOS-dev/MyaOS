#include "../lib/myaos.h"
#include <stdint.h>

#define MYAROOTFS_COPY_CHUNK 32768u
#define MYAROOTFS_READ_CHUNK 4096u
#define MYAROOTFS_WALK_LIST_MAX 256u
#define MYAROOTFS_WALK_MAX_DEPTH 32u
#define MYAROOTFS_PROGRESS_BYTES (1024ull * 1024ull)

typedef struct {
    int32_t fd;
    uint64_t limit_bytes;
    uint64_t pos;
    uint64_t next_progress;
    uint32_t fill;
} myarootfs_writer_t;

typedef struct {
    int32_t fd;
    uint32_t pos;
    uint32_t size;
} myarootfs_reader_t;

static uint8_t g_copy[MYAROOTFS_COPY_CHUNK];
static uint8_t g_read[MYAROOTFS_READ_CHUNK];

static void usage(void) {
    mya_putln("usage: myarootfs smoke");
    mya_putln("       myarootfs build PATH LIMIT --force");
    mya_putln("       myarootfs build SOURCE_DIR PATH LIMIT --force");
    mya_putln("       myarootfs inspect PATH");
}

static int mem_eq(const uint8_t* a, const uint8_t* b, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

static void put_size_u64(uint64_t value) {
    if (value <= 0xffffffffull) {
        mya_put_u32((uint32_t)value);
    } else {
        mya_puts(">=4GiB");
    }
}

static int parse_u64_arg(const char* text, uint64_t* out) {
    if (!out || mya_strto_u64(text, out) != 0) {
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

static void reader_init(myarootfs_reader_t* reader, int32_t fd) {
    reader->fd = fd;
    reader->pos = 0u;
    reader->size = 0u;
}

/* Returns 0 for a byte, 1 at EOF, and -1 for a read error. */
static int reader_next(myarootfs_reader_t* reader, uint8_t* out) {
    uint32_t got = 0u;

    if (!reader || !out) {
        return -1;
    }
    if (reader->pos == reader->size) {
        if (mya_posix_read(reader->fd, g_read, sizeof(g_read), &got) != 0) {
            return -1;
        }
        if (got == 0u) {
            return 1;
        }
        reader->pos = 0u;
        reader->size = got;
    }
    *out = g_read[reader->pos++];
    return 0;
}

static int reader_literal(myarootfs_reader_t* reader, const char* text) {
    for (uint32_t i = 0u; text && text[i]; i++) {
        uint8_t ch = 0u;

        if (reader_next(reader, &ch) != 0 || ch != (uint8_t)text[i]) {
            return -1;
        }
    }
    return 0;
}

static int is_hex_digit(uint8_t ch) {
    return (ch >= (uint8_t)'0' && ch <= (uint8_t)'9') ||
           (ch >= (uint8_t)'a' && ch <= (uint8_t)'f') ||
           (ch >= (uint8_t)'A' && ch <= (uint8_t)'F');
}

static int reader_path(myarootfs_reader_t* reader, char* out, uint32_t out_size) {
    uint32_t len = 0u;

    if (!reader || !out || out_size < 2u) {
        return -1;
    }
    for (;;) {
        uint8_t ch = 0u;

        if (reader_next(reader, &ch) != 0) {
            return -1;
        }
        if (ch == (uint8_t)'|') {
            break;
        }
        if (ch == 0u || ch == (uint8_t)'\n' || len + 1u >= out_size) {
            return -1;
        }
        out[len++] = (char)ch;
    }
    out[len] = '\0';
    return len > 0u && out[0] == '/' ? 0 : -1;
}

static char hex_digit(uint8_t value) {
    value &= 0x0fu;
    if (value < 10u) {
        return (char)('0' + value);
    }
    return (char)('a' + (value - 10u));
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

static void writer_init(myarootfs_writer_t* writer, int32_t fd, uint64_t limit_bytes) {
    writer->fd = fd;
    writer->limit_bytes = limit_bytes;
    writer->pos = 0u;
    writer->next_progress = MYAROOTFS_PROGRESS_BYTES;
    writer->fill = 0u;
}

static int writer_flush(myarootfs_writer_t* writer) {
    if (!writer) {
        return -1;
    }
    if (writer->fill == 0u) {
        return 0;
    }
    if (writer->pos + (uint64_t)writer->fill > writer->limit_bytes) {
        return -1;
    }
    if (posix_write_exact(writer->fd, g_copy, writer->fill) != 0) {
        return -1;
    }
    writer->pos += (uint64_t)writer->fill;
    writer->fill = 0u;
    if (writer->pos >= writer->next_progress) {
        mya_puts("myarootfs: progress bytes=");
        put_size_u64(writer->pos);
        mya_putln("");
        while (writer->next_progress <= writer->pos) {
            writer->next_progress += MYAROOTFS_PROGRESS_BYTES;
        }
    }
    return 0;
}

static int writer_put_char(myarootfs_writer_t* writer, char ch) {
    if (!writer) {
        return -1;
    }
    if (writer->fill >= MYAROOTFS_COPY_CHUNK && writer_flush(writer) != 0) {
        return -1;
    }
    g_copy[writer->fill++] = (uint8_t)ch;
    return 0;
}

static int writer_put_text(myarootfs_writer_t* writer, const char* text) {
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

static int writer_put_hex(myarootfs_writer_t* writer, const uint8_t* data, uint32_t size) {
    if (!writer || (size != 0u && !data)) {
        return -1;
    }
    for (uint32_t i = 0u; i < size; i++) {
        uint8_t b = data[i];
        if (writer->fill + 2u > MYAROOTFS_COPY_CHUNK && writer_flush(writer) != 0) {
            return -1;
        }
        g_copy[writer->fill++] = (uint8_t)hex_digit((uint8_t)(b >> 4u));
        g_copy[writer->fill++] = (uint8_t)hex_digit(b);
    }
    return 0;
}

static int serialize_dir_node(myarootfs_writer_t* writer, const char* path) {
    return writer_put_text(writer, "NODE|D|") == 0 &&
           writer_put_text(writer, path) == 0 &&
           writer_put_text(writer, "|\n") == 0 ? 0 : -1;
}

static int serialize_file_node(myarootfs_writer_t* writer, const char* source_path, const char* image_path) {
    int32_t fd = -1;
    myaos_posix_stat_t st;
    uint64_t remaining;

    if (!writer || !source_path || !image_path) {
        return -1;
    }
    if (mya_posix_open(source_path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) {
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
        uint32_t want = MYAROOTFS_READ_CHUNK;
        if ((uint64_t)want > remaining) {
            want = (uint32_t)remaining;
        }
        if (mya_posix_read(fd, g_read, want, &got) != 0 || got == 0u) {
            (void)mya_posix_close(fd);
            return -1;
        }
        if (writer_put_hex(writer, g_read, got) != 0) {
            (void)mya_posix_close(fd);
            return -1;
        }
        remaining -= (uint64_t)got;
    }
    (void)mya_posix_close(fd);
    return writer_put_char(writer, '\n');
}

static int serialize_tree(
    myarootfs_writer_t* writer,
    const char* source_path,
    const char* image_path,
    uint32_t depth,
    uint8_t filter_live_root
) {
    myaos_dirent_t entries[MYAROOTFS_WALK_LIST_MAX];
    uint32_t count = 0u;

    if (!writer || !source_path || !image_path || depth == 0u) {
        return -1;
    }
    if (serialize_dir_node(writer, image_path) != 0) {
        return -1;
    }
    if (mya_fs_list(source_path, entries, MYAROOTFS_WALK_LIST_MAX, &count) != 0) {
        return -1;
    }
    if (count >= MYAROOTFS_WALK_LIST_MAX) {
        mya_putln("myarootfs: directory too large");
        return -1;
    }
    for (uint32_t i = 0u; i < count; i++) {
        char source_child[MYAOS_PATH_MAX];
        char image_child[MYAOS_PATH_MAX];

        if ((filter_live_root && skip_root_child(entries[i].name, entries[i].type)) ||
            mya_streq(entries[i].name, ".") || mya_streq(entries[i].name, "..") ||
            entries[i].type == MYAOS_NODE_MOUNT) {
            continue;
        }
        if (join_path(source_path, entries[i].name, source_child, sizeof(source_child)) != 0 ||
            join_path(image_path, entries[i].name, image_child, sizeof(image_child)) != 0) {
            return -1;
        }
        if (entries[i].type == MYAOS_NODE_DIR) {
            if (serialize_tree(writer, source_child, image_child, depth - 1u, 0u) != 0) {
                return -1;
            }
            continue;
        }
        if (entries[i].type == MYAOS_NODE_FILE) {
            if (serialize_file_node(writer, source_child, image_child) != 0) {
                mya_puts("myarootfs: failed at ");
                mya_putln(source_child);
                return -1;
            }
        }
    }
    return 0;
}

static int write_root_payload(myarootfs_writer_t* writer, const char* source_dir, uint64_t* out_bytes) {
    if (!writer || !source_dir || !source_dir[0] || !out_bytes || writer->limit_bytes < 4096u) {
        return -1;
    }
    if (writer_put_text(writer, "MYAFS1\n") != 0 ||
        writer_put_text(writer, "LABEL|MyaRoot\n") != 0 ||
        serialize_tree(writer, source_dir, "/", MYAROOTFS_WALK_MAX_DEPTH, mya_streq(source_dir, "/") ? 1u : 0u) != 0 ||
        writer_put_char(writer, '\0') != 0 ||
        writer_flush(writer) != 0) {
        return -1;
    }
    *out_bytes = writer->pos;
    return 0;
}

static int build_rootfs(const char* source_dir, const char* path, uint64_t limit, uint64_t* out_bytes) {
    myarootfs_writer_t writer;
    int32_t fd = -1;

    if (!source_dir || !path || !out_bytes) {
        return -1;
    }
    if (mya_posix_open(path, MYAOS_POSIX_O_WRONLY | MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC, &fd) != 0 || fd < 0) {
        return -1;
    }
    writer_init(&writer, fd, limit);
    if (write_root_payload(&writer, source_dir, out_bytes) != 0) {
        (void)mya_posix_close(fd);
        return -1;
    }
    if (mya_posix_close(fd) != 0) {
        return -1;
    }
    return 0;
}

static int inspect_rootfs(const char* path, uint32_t* out_nodes, uint32_t* out_files, uint64_t* out_file_bytes) {
    myarootfs_reader_t reader;
    char node_path[MYAOS_PATH_MAX];
    int32_t fd = -1;
    uint32_t nodes = 0u;
    uint32_t files = 0u;
    uint64_t file_bytes = 0u;
    uint8_t saw_root = 0u;
    int rc = -1;

    if (!path || !out_nodes || !out_files || !out_file_bytes ||
        mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) {
        return -1;
    }
    reader_init(&reader, fd);
    if (reader_literal(&reader, "MYAFS1\n") != 0 || reader_literal(&reader, "LABEL|") != 0) {
        goto out;
    }
    {
        uint32_t label_bytes = 0u;
        for (;;) {
            uint8_t ch = 0u;

            if (reader_next(&reader, &ch) != 0 || ch == 0u) {
                goto out;
            }
            if (ch == (uint8_t)'\n') {
                break;
            }
            label_bytes++;
        }
        if (label_bytes == 0u) {
            goto out;
        }
    }
    for (;;) {
        uint8_t ch = 0u;
        uint8_t type = 0u;
        int next = reader_next(&reader, &ch);

        if (next != 0) {
            goto out;
        }
        if (ch == 0u) {
            if (reader_next(&reader, &ch) != 1 || !saw_root || nodes == 0u) {
                goto out;
            }
            rc = 0;
            break;
        }
        if (ch != (uint8_t)'N' || reader_literal(&reader, "ODE|") != 0 ||
            reader_next(&reader, &type) != 0 || (type != (uint8_t)'D' && type != (uint8_t)'F') ||
            reader_next(&reader, &ch) != 0 || ch != (uint8_t)'|' ||
            reader_path(&reader, node_path, sizeof(node_path)) != 0) {
            goto out;
        }
        if (nodes == 0u && (type != (uint8_t)'D' || !mya_streq(node_path, "/"))) {
            goto out;
        }
        if (type == (uint8_t)'D') {
            if (reader_next(&reader, &ch) != 0 || ch != (uint8_t)'\n') {
                goto out;
            }
            if (mya_streq(node_path, "/")) {
                if (saw_root) {
                    goto out;
                }
                saw_root = 1u;
            }
        } else {
            uint8_t half_byte = 0u;

            for (;;) {
                if (reader_next(&reader, &ch) != 0) {
                    goto out;
                }
                if (ch == (uint8_t)'\n') {
                    if (half_byte != 0u) {
                        goto out;
                    }
                    break;
                }
                if (!is_hex_digit(ch)) {
                    goto out;
                }
                half_byte ^= 1u;
                if (half_byte == 0u) {
                    file_bytes++;
                }
            }
            files++;
        }
        nodes++;
    }
out:
    (void)mya_posix_close(fd);
    if (rc == 0) {
        *out_nodes = nodes;
        *out_files = files;
        *out_file_bytes = file_bytes;
    }
    return rc;
}

static int run_build(int argc, char** argv) {
    const char* source_dir = "/";
    const char* output_path;
    const char* limit_text;
    uint64_t limit;
    uint64_t bytes = 0u;

    if (argc == 5 && mya_streq(argv[4], "--force")) {
        output_path = argv[2];
        limit_text = argv[3];
    } else if (argc == 6 && mya_streq(argv[5], "--force")) {
        source_dir = argv[2];
        output_path = argv[3];
        limit_text = argv[4];
    } else {
        usage();
        return 1;
    }
    if (parse_u64_arg(limit_text, &limit) != 0 || build_rootfs(source_dir, output_path, limit, &bytes) != 0) {
        mya_putln("myarootfs: build failed");
        return 1;
    }
    mya_puts("myarootfs: build ");
    mya_puts(output_path);
    mya_puts(" ok bytes=");
    put_size_u64(bytes);
    mya_putln("");
    return 0;
}

static int run_inspect(int argc, char** argv) {
    uint32_t nodes = 0u;
    uint32_t files = 0u;
    uint64_t file_bytes = 0u;

    if (argc != 3 || inspect_rootfs(argv[2], &nodes, &files, &file_bytes) != 0) {
        mya_putln("myarootfs: inspect failed");
        return 1;
    }
    mya_puts("myarootfs: inspect ");
    mya_puts(argv[2]);
    mya_puts(" ok nodes=");
    mya_put_u32(nodes);
    mya_puts(" files=");
    mya_put_u32(files);
    mya_puts(" bytes=");
    put_size_u64(file_bytes);
    mya_putln("");
    return 0;
}

static int run_smoke(void) {
    int32_t fd = -1;
    uint64_t bytes = 0u;
    uint8_t magic[8];

    {
        uint32_t nodes = 0u;
        uint32_t files = 0u;
        uint64_t file_bytes = 0u;

        if (build_rootfs("/", "/tmp/myarootfs-smoke.img", 16ull * 1024ull * 1024ull, &bytes) != 0 ||
            inspect_rootfs("/tmp/myarootfs-smoke.img", &nodes, &files, &file_bytes) != 0) {
            mya_putln("myarootfs: smoke failed");
            return 1;
        }
    }
    if (
        mya_posix_open("/tmp/myarootfs-smoke.img", MYAOS_POSIX_O_RDONLY, &fd) != 0 ||
        fd < 0 ||
        file_read_at(fd, 0u, magic, 8u) != 0 ||
        !mem_eq(magic, (const uint8_t*)"MYAFS1", 6u)) {
        if (fd >= 0) {
            (void)mya_posix_close(fd);
        }
        mya_putln("myarootfs: smoke failed");
        return 1;
    }
    (void)mya_posix_close(fd);
    mya_puts("myarootfs: smoke ok bytes=");
    put_size_u64(bytes);
    mya_putln("");
    return 0;
}

int myamkfs_rootfs_main(int argc, char** argv) {
    if (argc == 2 && mya_streq(argv[1], "smoke")) {
        return run_smoke();
    }
    if (argc >= 2 && mya_streq(argv[1], "build")) {
        return run_build(argc, argv);
    }
    if (argc >= 2 && mya_streq(argv[1], "inspect")) {
        return run_inspect(argc, argv);
    }
    usage();
    return 1;
}
