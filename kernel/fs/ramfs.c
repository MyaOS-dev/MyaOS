#include "ramfs.h"
#include "heap.h"
#include <stddef.h>

static size_t str_len(const char* s) {
    size_t n = 0;
    while (s[n]) {
        n++;
    }
    return n;
}

static void str_copy(char* dst, const char* src, size_t dst_size) {
    if (dst_size == 0) {
        return;
    }

    size_t i = 0;
    while (i + 1 < dst_size && src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void mem_copy(uint8_t* dst, const uint8_t* src, uint32_t size) {
    for (uint32_t i = 0; i < size; i++) {
        dst[i] = src[i];
    }
}

static char to_lower_ascii(char c) {
    if (c >= 'A' && c <= 'Z') {
        return (char)(c - 'A' + 'a');
    }
    return c;
}

static int str_eq_ci(const char* a, const char* b) {
    size_t i = 0;
    while (a[i] && b[i]) {
        if (to_lower_ascii(a[i]) != to_lower_ascii(b[i])) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

static int name_is_valid(const char* name) {
    if (name[0] == '\0') {
        return 0;
    }

    size_t n = str_len(name);
    if (n >= RAMFS_NAME_MAX) {
        return 0;
    }

    for (size_t i = 0; i < n; i++) {
        char c = name[i];
        if (c <= 32 || c > 126) {
            return 0;
        }
    }

    return 1;
}

static void ramfs_release_file(ramfs_file_t* f) {
    if (!f) {
        return;
    }
    if (f->data) {
        kfree(f->data);
    }
    f->used = 0;
    f->name[0] = '\0';
    f->size = 0;
    f->capacity = 0;
    f->data = NULL;
}

static int ramfs_reserve(ramfs_file_t* f, uint32_t size) {
    uint32_t new_capacity;
    uint8_t* new_data;

    if (!f || size > RAMFS_DATA_MAX) {
        return -1;
    }
    if (size <= f->capacity) {
        return 0;
    }
    if (size == 0u) {
        return 0;
    }

    new_capacity = f->capacity ? f->capacity : 256u;
    while (new_capacity < size) {
        if (new_capacity >= RAMFS_DATA_MAX / 2u) {
            new_capacity = RAMFS_DATA_MAX;
            break;
        }
        new_capacity *= 2u;
    }
    if (new_capacity < size) {
        return -1;
    }

    new_data = (uint8_t*)kmalloc(new_capacity);
    if (!new_data) {
        return -1;
    }
    if (f->data && f->size > 0u) {
        mem_copy(new_data, f->data, f->size);
    }
    if (f->data) {
        kfree(f->data);
    }
    f->data = new_data;
    f->capacity = new_capacity;
    return 0;
}

void ramfs_init(ramfs_t* fs) {
    for (uint32_t i = 0; i < RAMFS_MAX_FILES; i++) {
        fs->files[i].used = 0;
        fs->files[i].name[0] = '\0';
        fs->files[i].size = 0;
        fs->files[i].capacity = 0;
        fs->files[i].data = NULL;
    }
}

int ramfs_write(ramfs_t* fs, const char* name, const uint8_t* data, uint32_t size) {
    if (!name_is_valid(name)) {
        return -1;
    }
    if (size > (uint32_t)RAMFS_DATA_MAX || (size != 0u && !data)) {
        return -2;
    }

    int free_slot = -1;

    for (uint32_t i = 0; i < RAMFS_MAX_FILES; i++) {
        ramfs_file_t* f = &fs->files[i];
        if (!f->used) {
            if (free_slot < 0) {
                free_slot = (int)i;
            }
            continue;
        }

        if (str_eq_ci(f->name, name)) {
            if (ramfs_reserve(f, size) != 0) {
                return -4;
            }
            if (size > 0u) {
                mem_copy(f->data, data, size);
            }
            f->size = size;
            return 0;
        }
    }

    if (free_slot < 0) {
        return -3;
    }

    ramfs_file_t* f = &fs->files[(uint32_t)free_slot];
    f->used = 0;
    f->name[0] = '\0';
    f->size = 0;
    f->capacity = 0;
    f->data = NULL;
    if (ramfs_reserve(f, size) != 0) {
        return -4;
    }
    f->used = 1;
    str_copy(f->name, name, sizeof(f->name));
    if (size > 0u) {
        mem_copy(f->data, data, size);
    }
    f->size = size;
    return 0;
}

int ramfs_read(const ramfs_t* fs, const char* name, const uint8_t** out_data, uint32_t* out_size) {
    for (uint32_t i = 0; i < RAMFS_MAX_FILES; i++) {
        const ramfs_file_t* f = &fs->files[i];
        if (!f->used) {
            continue;
        }

        if (str_eq_ci(f->name, name)) {
            *out_data = f->data;
            *out_size = f->size;
            return 0;
        }
    }

    return -1;
}

int ramfs_remove(ramfs_t* fs, const char* name) {
    for (uint32_t i = 0; i < RAMFS_MAX_FILES; i++) {
        ramfs_file_t* f = &fs->files[i];
        if (!f->used) {
            continue;
        }

        if (str_eq_ci(f->name, name)) {
            ramfs_release_file(f);
            return 0;
        }
    }

    return -1;
}

void ramfs_clear(ramfs_t* fs) {
    for (uint32_t i = 0; i < RAMFS_MAX_FILES; i++) {
        if (fs->files[i].used || fs->files[i].data) {
            ramfs_release_file(&fs->files[i]);
        }
    }
}

uint32_t ramfs_count(const ramfs_t* fs) {
    uint32_t count = 0;
    for (uint32_t i = 0; i < RAMFS_MAX_FILES; i++) {
        if (fs->files[i].used) {
            count++;
        }
    }
    return count;
}

const ramfs_file_t* ramfs_file_at(const ramfs_t* fs, uint32_t index) {
    uint32_t seen = 0;
    for (uint32_t i = 0; i < RAMFS_MAX_FILES; i++) {
        if (!fs->files[i].used) {
            continue;
        }

        if (seen == index) {
            return &fs->files[i];
        }
        seen++;
    }

    return NULL;
}
