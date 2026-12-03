#include "../lib/myaos.h"
#include <stdint.h>

#define DUMPHEX_MAX_FILE (16u * 1024u * 1024u)
#define DUMPHEX_LINE_BYTES 32u

static void* dumphex_alloc(uint64_t size) {
    uint64_t aligned = (size + 15u) & ~15ull;
    if (aligned == 0u || aligned > (uint64_t)DUMPHEX_MAX_FILE + 16u) {
        return NULL;
    }
    return mya_mem_map(aligned, MYAOS_MEM_MAP_WRITABLE);
}

static void dumphex_free(void* ptr) {
    if (ptr) {
        (void)mya_mem_unmap(ptr);
    }
}

static int read_file_all(const char* path, uint8_t** out_buf, uint32_t* out_size) {
    uint32_t cap = 64u * 1024u;

    if (!path || !out_buf || !out_size) {
        return -1;
    }

    while (cap <= DUMPHEX_MAX_FILE) {
        uint8_t* buf = (uint8_t*)dumphex_alloc((uint64_t)cap + 1u);
        uint32_t got = 0u;
        if (!buf) {
            return -1;
        }
        if (mya_fs_read(path, buf, cap, &got) == 0 && got > 0u && got <= cap) {
            buf[got] = 0u;
            *out_buf = buf;
            *out_size = got;
            return 0;
        }
        dumphex_free(buf);
        if (cap == DUMPHEX_MAX_FILE) {
            break;
        }
        if (cap > DUMPHEX_MAX_FILE / 4u) {
            cap = DUMPHEX_MAX_FILE;
        } else {
            cap *= 4u;
        }
    }
    return -1;
}

static void put_hex_line(const uint8_t* data, uint32_t size) {
    static const char k_hex[] = "0123456789abcdef";
    char line[16u + DUMPHEX_LINE_BYTES * 2u + 2u];
    uint32_t pos = 0u;

    line[pos++] = 'M';
    line[pos++] = 'Y';
    line[pos++] = 'A';
    line[pos++] = 'H';
    line[pos++] = 'E';
    line[pos++] = 'X';
    line[pos++] = ' ';
    line[pos++] = 'd';
    line[pos++] = 'a';
    line[pos++] = 't';
    line[pos++] = 'a';
    line[pos++] = ' ';

    for (uint32_t i = 0u; i < size; i++) {
        line[pos++] = k_hex[(data[i] >> 4u) & 0xFu];
        line[pos++] = k_hex[data[i] & 0xFu];
    }
    line[pos++] = '\n';
    line[pos] = '\0';
    mya_puts(line);
}

int program_main(int argc, char** argv) {
    uint8_t* data = NULL;
    uint32_t size = 0u;
    uint32_t off = 0u;

    if (argc < 2) {
        mya_putln("usage: dumphex FILE");
        return 1;
    }

    if (read_file_all(argv[1], &data, &size) != 0) {
        mya_puts("dumphex: failed to read ");
        mya_putln(argv[1]);
        return 1;
    }

    mya_puts("MYAHEX begin path=");
    mya_puts(argv[1]);
    mya_puts(" size=");
    mya_put_u32(size);
    mya_puts("\n");

    while (off < size) {
        uint32_t chunk = size - off;
        if (chunk > DUMPHEX_LINE_BYTES) {
            chunk = DUMPHEX_LINE_BYTES;
        }
        put_hex_line(data + off, chunk);
        off += chunk;
    }

    mya_puts("MYAHEX end path=");
    mya_puts(argv[1]);
    mya_puts(" bytes=");
    mya_put_u32(size);
    mya_puts("\n");

    dumphex_free(data);
    return 0;
}
