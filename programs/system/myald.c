#include "../lib/myaos.h"

#include <stdint.h>

#define MYALD_MAX_OBJECTS 128u
#define MYALD_MAX_SECTIONS 64u
#define MYALD_MAX_SYMBOLS 4096u
#define MYALD_MAX_GLOBAL_DEFS 4096u
#define MYALD_MAX_OBJECT_SIZE (16u * 1024u * 1024u)
#define MYALD_MAX_OUTPUT_SIZE (64u * 1024u * 1024u)
#define MYALD_KERNEL_BASE 0x2000000ull
#define MYALD_KERNEL_PAGE_SIZE 0x1000ull

#define ELF_CLASS64 2u
#define ELF_DATA_LE 1u
#define ELF_VERSION_CURRENT 1u
#define ELF_TYPE_REL 1u
#define ELF_TYPE_EXEC 2u
#define ELF_TYPE_DYN 3u
#define ELF_MACHINE_X86_64 62u
#define ELF_PHDR_TYPE_LOAD 1u
#define ELF_PHDR_FLAGS_RX 5u
#define ELF_PHDR_FLAGS_RW 6u
#define ELF_SHN_UNDEF 0u
#define ELF_SH_TYPE_PROGBITS 1u
#define ELF_SH_TYPE_SYMTAB 2u
#define ELF_SH_TYPE_STRTAB 3u
#define ELF_SH_TYPE_RELA 4u
#define ELF_SH_TYPE_NOBITS 8u
#define ELF_SH_FLAGS_WRITE 1u
#define ELF_SH_FLAGS_ALLOC 2u
#define ELF_SH_FLAGS_EXECINSTR 4u
#define ELF_ST_BIND_LOCAL 0u
#define ELF_ST_BIND_GLOBAL 1u
#define ELF_RELOC_X86_64_64 1u
#define ELF_RELOC_X86_64_PC32 2u
#define ELF_RELOC_X86_64_PLT32 4u

#define MYALD_SEC_IGNORE 0u
#define MYALD_SEC_TEXT 1u
#define MYALD_SEC_RODATA 2u
#define MYALD_SEC_DATA 3u
#define MYALD_SEC_BSS 4u
#define MYALD_SEC_KMODS 5u

typedef struct {
    uint8_t e_ident[16];
    uint16_t e_type;
    uint16_t e_machine;
    uint32_t e_version;
    uint64_t e_entry;
    uint64_t e_phoff;
    uint64_t e_shoff;
    uint32_t e_flags;
    uint16_t e_ehsize;
    uint16_t e_phentsize;
    uint16_t e_phnum;
    uint16_t e_shentsize;
    uint16_t e_shnum;
    uint16_t e_shstrndx;
} elf64_ehdr_t;

typedef struct {
    uint32_t p_type;
    uint32_t p_flags;
    uint64_t p_offset;
    uint64_t p_vaddr;
    uint64_t p_paddr;
    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t p_align;
} elf64_phdr_t;

typedef struct {
    uint32_t sh_name;
    uint32_t sh_type;
    uint64_t sh_flags;
    uint64_t sh_addr;
    uint64_t sh_offset;
    uint64_t sh_size;
    uint32_t sh_link;
    uint32_t sh_info;
    uint64_t sh_addralign;
    uint64_t sh_entsize;
} elf64_shdr_t;

typedef struct {
    uint32_t st_name;
    uint8_t st_info;
    uint8_t st_other;
    uint16_t st_shndx;
    uint64_t st_value;
    uint64_t st_size;
} elf64_sym_t;

typedef struct {
    uint64_t r_offset;
    uint64_t r_info;
    int64_t r_addend;
} elf64_rela_t;

typedef struct {
    const char* path;
    uint8_t* buf;
    uint32_t size;
    elf64_ehdr_t* eh;
    elf64_shdr_t* sh;
    uint32_t shnum;
    const char* shstr;
    uint32_t shstr_size;
    elf64_sym_t* symtab;
    uint32_t sym_count;
    const char* strtab;
    uint32_t strtab_size;
    uint8_t sec_role[MYALD_MAX_SECTIONS];
    uint64_t sec_out_addr[MYALD_MAX_SECTIONS];
    uint64_t sec_file_off[MYALD_MAX_SECTIONS];
} myald_object_t;

typedef struct {
    const char* name;
    myald_object_t* obj;
    uint32_t sym_index;
    uint64_t addr;
} myald_global_def_t;

typedef struct {
    uint64_t text_file_off;
    uint64_t text_vaddr;
    uint64_t text_filesz;
    uint64_t text_memsz;
    uint64_t data_file_off;
    uint64_t data_vaddr;
    uint64_t data_filesz;
    uint64_t data_memsz;
    uint64_t file_size;
    uint64_t kernel_start;
    uint64_t kernel_end;
    uint64_t kmods_start;
    uint64_t kmods_end;
    uint16_t phnum;
    uint8_t kernel_mode;
} myald_layout_t;

static myald_object_t g_objs[MYALD_MAX_OBJECTS];
static myald_global_def_t g_defs[MYALD_MAX_GLOBAL_DEFS];
static uint32_t g_def_count;

static uint64_t align_up_u64(uint64_t value, uint64_t align) {
    uint64_t rem;
    if (align <= 1u) {
        return value;
    }
    rem = value % align;
    if (rem == 0u) {
        return value;
    }
    return value + (align - rem);
}

static int str_eq(const char* a, const char* b) {
    uint32_t i = 0u;
    if (!a || !b) {
        return 0;
    }
    while (a[i] && b[i]) {
        if (a[i] != b[i]) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

static int str_starts_with(const char* text, const char* prefix) {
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

static void copy_bytes(uint8_t* dst, const uint8_t* src, uint64_t size) {
    for (uint64_t i = 0u; i < size; i++) {
        dst[i] = src[i];
    }
}

static void wr32(uint8_t* dst, uint32_t value) {
    dst[0] = (uint8_t)(value & 0xFFu);
    dst[1] = (uint8_t)((value >> 8u) & 0xFFu);
    dst[2] = (uint8_t)((value >> 16u) & 0xFFu);
    dst[3] = (uint8_t)((value >> 24u) & 0xFFu);
}

static void wr64(uint8_t* dst, uint64_t value) {
    for (uint32_t i = 0u; i < 8u; i++) {
        dst[i] = (uint8_t)((value >> (i * 8u)) & 0xFFu);
    }
}

static void* myald_alloc(uint64_t size) {
    uint64_t aligned;
    if (size == 0u || size > 64u * 1024u * 1024u) {
        return NULL;
    }
    aligned = align_up_u64(size, 16u);
    return mya_mem_map((uint32_t)aligned, MYAOS_MEM_MAP_WRITABLE);
}

static void* myald_calloc(uint64_t count, uint64_t size) {
    uint64_t total;
    uint8_t* out;
    if (count == 0u || size == 0u || size > ((uint64_t)-1) / count) {
        return NULL;
    }
    total = count * size;
    out = (uint8_t*)myald_alloc(total);
    if (!out) {
        return NULL;
    }
    for (uint64_t i = 0u; i < total; i++) {
        out[i] = 0u;
    }
    return out;
}

static void myald_free(void* ptr) {
    if (ptr) {
        (void)mya_mem_unmap(ptr);
    }
}

static int read_file_all(const char* path, uint8_t** out_buf, uint32_t* out_size) {
    uint32_t cap = 64u * 1024u;

    if (!path || !out_buf || !out_size) {
        return -1;
    }

    while (cap <= MYALD_MAX_OBJECT_SIZE) {
        uint8_t* buf = (uint8_t*)myald_alloc((uint64_t)cap + 1u);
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
        myald_free(buf);
        if (cap == MYALD_MAX_OBJECT_SIZE) {
            break;
        }
        if (cap > MYALD_MAX_OBJECT_SIZE / 4u) {
            cap = MYALD_MAX_OBJECT_SIZE;
        } else {
            cap *= 4u;
        }
    }
    return -1;
}

static int write_all_fd(int32_t fd, const uint8_t* data, uint32_t size) {
    uint32_t off = 0u;

    while (off < size) {
        uint32_t written = 0u;
        uint32_t chunk = size - off;
        if (chunk > 32768u) {
            chunk = 32768u;
        }
        if (mya_posix_write(fd, data + off, chunk, &written) != 0 || written == 0u) {
            return -1;
        }
        off += written;
    }
    return 0;
}

static int write_file_all(const char* path, const uint8_t* data, uint32_t size) {
    int32_t fd = -1;
    if (!path || !data) {
        return -1;
    }
    if (mya_posix_open(path, MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC | MYAOS_POSIX_O_WRONLY, &fd) != 0 || fd < 0) {
        return -1;
    }
    if (write_all_fd(fd, data, size) != 0) {
        (void)mya_posix_close(fd);
        return -1;
    }
    (void)mya_posix_close(fd);
    return 0;
}

static const char* section_name(myald_object_t* obj, uint32_t index) {
    elf64_shdr_t* sh;
    if (!obj || index >= obj->shnum || !obj->shstr) {
        return "";
    }
    sh = &obj->sh[index];
    if (sh->sh_name >= obj->shstr_size) {
        return "";
    }
    return obj->shstr + sh->sh_name;
}

static const char* symbol_name(myald_object_t* obj, uint32_t index) {
    elf64_sym_t* sym;
    if (!obj || index >= obj->sym_count || !obj->strtab) {
        return "";
    }
    sym = &obj->symtab[index];
    if (sym->st_name >= obj->strtab_size) {
        return "";
    }
    return obj->strtab + sym->st_name;
}

static uint8_t classify_section(const char* name, elf64_shdr_t* sh) {
    if (!name || !sh) {
        return MYALD_SEC_IGNORE;
    }
    if (!(sh->sh_flags & ELF_SH_FLAGS_ALLOC)) {
        return MYALD_SEC_IGNORE;
    }
    if (str_starts_with(name, ".text")) {
        return MYALD_SEC_TEXT;
    }
    if (str_starts_with(name, ".rodata") || str_starts_with(name, ".lrodata")) {
        return MYALD_SEC_RODATA;
    }
    if (str_eq(name, ".myaos_kmods")) {
        return MYALD_SEC_KMODS;
    }
    if (str_starts_with(name, ".data") || str_starts_with(name, ".sdata") || str_starts_with(name, ".ldata")) {
        return MYALD_SEC_DATA;
    }
    if (str_starts_with(name, ".bss") || str_starts_with(name, ".sbss") || str_starts_with(name, ".lbss")) {
        return MYALD_SEC_BSS;
    }
    return MYALD_SEC_IGNORE;
}

static int checked_file_range(uint32_t file_size, uint64_t off, uint64_t size) {
    if (off > (uint64_t)file_size) {
        return -1;
    }
    if (size > (uint64_t)file_size - off) {
        return -1;
    }
    return 0;
}

static int load_object(const char* path, myald_object_t* obj) {
    uint8_t* buf = NULL;
    uint32_t size = 0u;
    elf64_ehdr_t* eh;
    uint64_t sh_table_size;

    if (!path || !obj) {
        return -1;
    }
    if (read_file_all(path, &buf, &size) != 0) {
        mya_puts("myald: cannot read ");
        mya_putln(path);
        return -1;
    }
    if (size < sizeof(elf64_ehdr_t)) {
        myald_free(buf);
        return -1;
    }

    eh = (elf64_ehdr_t*)buf;
    if (eh->e_ident[0] != 0x7F || eh->e_ident[1] != 'E' || eh->e_ident[2] != 'L' || eh->e_ident[3] != 'F' ||
        eh->e_ident[4] != ELF_CLASS64 || eh->e_ident[5] != ELF_DATA_LE ||
        eh->e_type != ELF_TYPE_REL || eh->e_machine != ELF_MACHINE_X86_64 ||
        eh->e_shentsize != sizeof(elf64_shdr_t) || eh->e_shnum == 0u || eh->e_shnum > MYALD_MAX_SECTIONS) {
        mya_puts("myald: unsupported object ");
        mya_putln(path);
        myald_free(buf);
        return -1;
    }

    sh_table_size = (uint64_t)eh->e_shnum * (uint64_t)sizeof(elf64_shdr_t);
    if (checked_file_range(size, eh->e_shoff, sh_table_size) != 0 || eh->e_shstrndx >= eh->e_shnum) {
        myald_free(buf);
        return -1;
    }

    obj->path = path;
    obj->buf = buf;
    obj->size = size;
    obj->eh = eh;
    obj->sh = (elf64_shdr_t*)(buf + eh->e_shoff);
    obj->shnum = eh->e_shnum;

    {
        elf64_shdr_t* shstr_sh = &obj->sh[eh->e_shstrndx];
        if (shstr_sh->sh_type != ELF_SH_TYPE_STRTAB ||
            checked_file_range(size, shstr_sh->sh_offset, shstr_sh->sh_size) != 0) {
            myald_free(buf);
            return -1;
        }
        obj->shstr = (const char*)(buf + shstr_sh->sh_offset);
        obj->shstr_size = (uint32_t)shstr_sh->sh_size;
    }

    for (uint32_t i = 0u; i < obj->shnum; i++) {
        elf64_shdr_t* sh = &obj->sh[i];
        if (sh->sh_type != ELF_SH_TYPE_NOBITS && checked_file_range(size, sh->sh_offset, sh->sh_size) != 0) {
            myald_free(buf);
            return -1;
        }
        obj->sec_role[i] = classify_section(section_name(obj, i), sh);
        if ((sh->sh_flags & ELF_SH_FLAGS_ALLOC) && obj->sec_role[i] == MYALD_SEC_IGNORE) {
            mya_puts("myald: unsupported alloc section ");
            mya_putln(section_name(obj, i));
            myald_free(buf);
            return -1;
        }
        if (sh->sh_type == ELF_SH_TYPE_SYMTAB) {
            if (sh->sh_entsize != sizeof(elf64_sym_t) || sh->sh_link >= obj->shnum ||
                obj->sh[sh->sh_link].sh_type != ELF_SH_TYPE_STRTAB ||
                checked_file_range(size, sh->sh_offset, sh->sh_size) != 0 ||
                checked_file_range(size, obj->sh[sh->sh_link].sh_offset, obj->sh[sh->sh_link].sh_size) != 0) {
                myald_free(buf);
                return -1;
            }
            obj->symtab = (elf64_sym_t*)(buf + sh->sh_offset);
            obj->sym_count = (uint32_t)(sh->sh_size / sizeof(elf64_sym_t));
            obj->strtab = (const char*)(buf + obj->sh[sh->sh_link].sh_offset);
            obj->strtab_size = (uint32_t)obj->sh[sh->sh_link].sh_size;
            if (obj->sym_count > MYALD_MAX_SYMBOLS) {
                myald_free(buf);
                return -1;
            }
        }
    }

    if (!obj->symtab || !obj->strtab) {
        mya_puts("myald: no symtab in ");
        mya_putln(path);
        myald_free(buf);
        return -1;
    }
    return 0;
}

static int layout_objects_user(myald_object_t* objs, uint32_t obj_count, myald_layout_t* layout) {
    uint64_t cursor = 0u;
    uint64_t data_cursor = 0u;
    uint64_t data_mem_cursor;

    if (!objs || !layout || obj_count == 0u) {
        return -1;
    }

    layout->kernel_mode = 0u;
    layout->text_vaddr = 0u;
    layout->kernel_start = 0u;
    layout->kernel_end = 0u;
    layout->kmods_start = 0u;
    layout->kmods_end = 0u;

    for (uint32_t pass = 0u; pass < 3u; pass++) {
        uint8_t want = pass == 0u ? MYALD_SEC_TEXT : (pass == 1u ? MYALD_SEC_RODATA : MYALD_SEC_KMODS);
        for (uint32_t oi = 0u; oi < obj_count; oi++) {
            myald_object_t* obj = &objs[oi];
            for (uint32_t si = 0u; si < obj->shnum; si++) {
                elf64_shdr_t* sh = &obj->sh[si];
                uint64_t align = sh->sh_addralign ? sh->sh_addralign : 1u;
                if (obj->sec_role[si] != want || sh->sh_size == 0u) {
                    continue;
                }
                cursor = align_up_u64(cursor, align);
                obj->sec_out_addr[si] = cursor;
                cursor += sh->sh_size;
                if (cursor > MYALD_MAX_OUTPUT_SIZE) {
                    return -1;
                }
            }
        }
        if (pass == 1u) {
            cursor = align_up_u64(cursor, 8u);
            layout->kmods_start = cursor;
        }
    }
    layout->kmods_end = cursor;
    layout->text_filesz = cursor;
    layout->text_memsz = cursor;
    if (layout->text_filesz == 0u) {
        return -1;
    }

    layout->data_vaddr = align_up_u64(layout->text_filesz, 16u);
    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            elf64_shdr_t* sh = &obj->sh[si];
            uint64_t align = sh->sh_addralign ? sh->sh_addralign : 1u;
            if (obj->sec_role[si] != MYALD_SEC_DATA || sh->sh_size == 0u) {
                continue;
            }
            data_cursor = align_up_u64(data_cursor, align);
            obj->sec_out_addr[si] = layout->data_vaddr + data_cursor;
            data_cursor += sh->sh_size;
            if (layout->data_vaddr + data_cursor > MYALD_MAX_OUTPUT_SIZE) {
                return -1;
            }
        }
    }
    layout->data_filesz = data_cursor;
    data_mem_cursor = data_cursor;
    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            elf64_shdr_t* sh = &obj->sh[si];
            uint64_t align = sh->sh_addralign ? sh->sh_addralign : 1u;
            if (obj->sec_role[si] != MYALD_SEC_BSS || sh->sh_size == 0u) {
                continue;
            }
            data_mem_cursor = align_up_u64(data_mem_cursor, align);
            obj->sec_out_addr[si] = layout->data_vaddr + data_mem_cursor;
            data_mem_cursor += sh->sh_size;
            if (layout->data_vaddr + data_mem_cursor > MYALD_MAX_OUTPUT_SIZE) {
                return -1;
            }
        }
    }
    layout->data_memsz = data_mem_cursor;
    layout->phnum = layout->data_memsz > 0u ? 2u : 1u;
    layout->text_file_off = align_up_u64((uint64_t)sizeof(elf64_ehdr_t) + (uint64_t)layout->phnum * sizeof(elf64_phdr_t), 16u);
    layout->data_file_off = align_up_u64(layout->text_file_off + layout->text_filesz, 16u);
    layout->file_size = layout->data_file_off + layout->data_filesz;
    if (layout->file_size > MYALD_MAX_OUTPUT_SIZE || layout->file_size == 0u) {
        return -1;
    }

    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            if (obj->sec_role[si] == MYALD_SEC_TEXT || obj->sec_role[si] == MYALD_SEC_RODATA || obj->sec_role[si] == MYALD_SEC_KMODS) {
                obj->sec_file_off[si] = layout->text_file_off + obj->sec_out_addr[si];
            } else if (obj->sec_role[si] == MYALD_SEC_DATA) {
                obj->sec_file_off[si] = layout->data_file_off + (obj->sec_out_addr[si] - layout->data_vaddr);
            }
        }
    }

    return 0;
}

static int layout_objects_kernel(myald_object_t* objs, uint32_t obj_count, myald_layout_t* layout) {
    uint64_t cursor = MYALD_KERNEL_BASE;
    uint64_t data_cursor;
    uint64_t data_mem_cursor;
    uint64_t image_size;

    if (!objs || !layout || obj_count == 0u) {
        return -1;
    }

    layout->kernel_mode = 1u;
    layout->kernel_start = MYALD_KERNEL_BASE;
    layout->text_vaddr = MYALD_KERNEL_BASE;
    layout->text_file_off = MYALD_KERNEL_PAGE_SIZE;
    layout->kmods_start = 0u;
    layout->kmods_end = 0u;

    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            elf64_shdr_t* sh = &obj->sh[si];
            uint64_t align = sh->sh_addralign ? sh->sh_addralign : 1u;
            if (obj->sec_role[si] != MYALD_SEC_TEXT || sh->sh_size == 0u) {
                continue;
            }
            cursor = align_up_u64(cursor, align);
            obj->sec_out_addr[si] = cursor;
            cursor += sh->sh_size;
            if (cursor < MYALD_KERNEL_BASE || cursor - MYALD_KERNEL_BASE > MYALD_MAX_OUTPUT_SIZE) {
                return -1;
            }
        }
    }

    cursor = align_up_u64(cursor, MYALD_KERNEL_PAGE_SIZE);
    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            elf64_shdr_t* sh = &obj->sh[si];
            uint64_t align = sh->sh_addralign ? sh->sh_addralign : 1u;
            if (obj->sec_role[si] != MYALD_SEC_RODATA || sh->sh_size == 0u) {
                continue;
            }
            cursor = align_up_u64(cursor, align);
            obj->sec_out_addr[si] = cursor;
            cursor += sh->sh_size;
            if (cursor < MYALD_KERNEL_BASE || cursor - MYALD_KERNEL_BASE > MYALD_MAX_OUTPUT_SIZE) {
                return -1;
            }
        }
    }

    cursor = align_up_u64(cursor, 8u);
    layout->kmods_start = cursor;
    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            elf64_shdr_t* sh = &obj->sh[si];
            uint64_t align = sh->sh_addralign ? sh->sh_addralign : 1u;
            if (obj->sec_role[si] != MYALD_SEC_KMODS || sh->sh_size == 0u) {
                continue;
            }
            cursor = align_up_u64(cursor, align);
            obj->sec_out_addr[si] = cursor;
            cursor += sh->sh_size;
            if (cursor < MYALD_KERNEL_BASE || cursor - MYALD_KERNEL_BASE > MYALD_MAX_OUTPUT_SIZE) {
                return -1;
            }
        }
    }
    layout->kmods_end = cursor;

    layout->text_filesz = cursor - layout->text_vaddr;
    layout->text_memsz = layout->text_filesz;
    if (layout->text_filesz == 0u) {
        return -1;
    }

    layout->data_vaddr = align_up_u64(layout->text_vaddr + layout->text_filesz, MYALD_KERNEL_PAGE_SIZE);
    data_cursor = layout->data_vaddr;
    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            elf64_shdr_t* sh = &obj->sh[si];
            uint64_t align = sh->sh_addralign ? sh->sh_addralign : 1u;
            if (obj->sec_role[si] != MYALD_SEC_DATA || sh->sh_size == 0u) {
                continue;
            }
            data_cursor = align_up_u64(data_cursor, align);
            obj->sec_out_addr[si] = data_cursor;
            data_cursor += sh->sh_size;
            if (data_cursor < MYALD_KERNEL_BASE || data_cursor - MYALD_KERNEL_BASE > MYALD_MAX_OUTPUT_SIZE) {
                return -1;
            }
        }
    }
    layout->data_filesz = data_cursor - layout->data_vaddr;

    data_mem_cursor = data_cursor;
    data_mem_cursor = align_up_u64(data_mem_cursor, MYALD_KERNEL_PAGE_SIZE);
    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            elf64_shdr_t* sh = &obj->sh[si];
            uint64_t align = sh->sh_addralign ? sh->sh_addralign : 1u;
            if (obj->sec_role[si] != MYALD_SEC_BSS || sh->sh_size == 0u) {
                continue;
            }
            data_mem_cursor = align_up_u64(data_mem_cursor, align);
            obj->sec_out_addr[si] = data_mem_cursor;
            data_mem_cursor += sh->sh_size;
            if (data_mem_cursor < MYALD_KERNEL_BASE || data_mem_cursor - MYALD_KERNEL_BASE > MYALD_MAX_OUTPUT_SIZE) {
                return -1;
            }
        }
    }
    layout->data_memsz = data_mem_cursor - layout->data_vaddr;
    layout->kernel_end = data_mem_cursor;
    layout->phnum = layout->data_memsz > 0u ? 2u : 1u;
    layout->data_file_off = align_up_u64(layout->text_file_off + layout->text_filesz, MYALD_KERNEL_PAGE_SIZE);
    layout->file_size = layout->data_file_off + layout->data_filesz;
    image_size = layout->kernel_end - layout->kernel_start;
    if (layout->file_size > MYALD_MAX_OUTPUT_SIZE || image_size > MYALD_MAX_OUTPUT_SIZE || layout->file_size == 0u) {
        return -1;
    }

    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            if (obj->sec_role[si] == MYALD_SEC_TEXT || obj->sec_role[si] == MYALD_SEC_RODATA || obj->sec_role[si] == MYALD_SEC_KMODS) {
                obj->sec_file_off[si] = layout->text_file_off + (obj->sec_out_addr[si] - layout->text_vaddr);
            } else if (obj->sec_role[si] == MYALD_SEC_DATA) {
                obj->sec_file_off[si] = layout->data_file_off + (obj->sec_out_addr[si] - layout->data_vaddr);
            }
        }
    }

    return 0;
}

static int layout_objects(myald_object_t* objs, uint32_t obj_count, myald_layout_t* layout, uint8_t kernel_mode) {
    if (kernel_mode) {
        return layout_objects_kernel(objs, obj_count, layout);
    }
    return layout_objects_user(objs, obj_count, layout);
}

static int symbol_addr(myald_object_t* obj, uint32_t sym_index, uint64_t* out_addr) {
    elf64_sym_t* sym;
    const char* name;

    if (!obj || sym_index >= obj->sym_count || !out_addr) {
        return -1;
    }
    sym = &obj->symtab[sym_index];
    if (sym->st_shndx != ELF_SHN_UNDEF) {
        if (sym->st_shndx >= obj->shnum || obj->sec_role[sym->st_shndx] == MYALD_SEC_IGNORE) {
            return -1;
        }
        *out_addr = obj->sec_out_addr[sym->st_shndx] + sym->st_value;
        return 0;
    }

    name = symbol_name(obj, sym_index);
    for (uint32_t i = 0u; i < g_def_count; i++) {
        if (str_eq(name, g_defs[i].name)) {
            *out_addr = g_defs[i].addr;
            return 0;
        }
    }
    mya_puts("myald: unresolved symbol ");
    mya_putln(name);
    return -1;
}

static int add_global_defs(myald_object_t* objs, uint32_t obj_count) {
    g_def_count = 0u;
    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 1u; si < obj->sym_count; si++) {
            elf64_sym_t* sym = &obj->symtab[si];
            uint8_t bind = sym->st_info >> 4u;
            const char* name;
            uint64_t addr;
            if (bind != ELF_ST_BIND_GLOBAL || sym->st_shndx == ELF_SHN_UNDEF) {
                continue;
            }
            if (symbol_addr(obj, si, &addr) != 0) {
                return -1;
            }
            name = symbol_name(obj, si);
            if (!name || !name[0]) {
                continue;
            }
            for (uint32_t di = 0u; di < g_def_count; di++) {
                if (str_eq(name, g_defs[di].name)) {
                    mya_puts("myald: duplicate symbol ");
                    mya_putln(name);
                    return -1;
                }
            }
            if (g_def_count >= MYALD_MAX_GLOBAL_DEFS) {
                return -1;
            }
            g_defs[g_def_count].name = name;
            g_defs[g_def_count].obj = obj;
            g_defs[g_def_count].sym_index = si;
            g_defs[g_def_count].addr = addr;
            g_def_count++;
        }
    }
    return 0;
}

static int add_synthetic_def(const char* name, uint64_t addr) {
    if (!name || !name[0]) {
        return -1;
    }
    for (uint32_t i = 0u; i < g_def_count; i++) {
        if (str_eq(name, g_defs[i].name)) {
            if (g_defs[i].addr == addr) {
                return 0;
            }
            mya_puts("myald: duplicate synthetic symbol ");
            mya_putln(name);
            return -1;
        }
    }
    if (g_def_count >= MYALD_MAX_GLOBAL_DEFS) {
        return -1;
    }
    g_defs[g_def_count].name = name;
    g_defs[g_def_count].obj = NULL;
    g_defs[g_def_count].sym_index = 0u;
    g_defs[g_def_count].addr = addr;
    g_def_count++;
    return 0;
}

static int add_kernel_linker_defs(myald_layout_t* layout) {
    if (!layout) {
        return -1;
    }
    if (add_synthetic_def("_kernel_start", layout->kernel_start) != 0 ||
        add_synthetic_def("_kernel_end", layout->kernel_end) != 0 ||
        add_synthetic_def("__myaos_kmods_start", layout->kmods_start) != 0 ||
        add_synthetic_def("__myaos_kmods_end", layout->kmods_end) != 0) {
        return -1;
    }
    return 0;
}

static int patch_ptr_for_reloc(myald_object_t* obj, uint32_t sec_index, uint64_t offset, uint32_t width, uint8_t* file_buf, uint64_t file_size, uint8_t** out_ptr) {
    elf64_shdr_t* sh;
    uint64_t file_off;

    if (!obj || sec_index >= obj->shnum || width == 0u || width > 8u || !file_buf || !out_ptr) {
        return -1;
    }
    if (obj->sec_role[sec_index] == MYALD_SEC_BSS || obj->sec_role[sec_index] == MYALD_SEC_IGNORE) {
        return -1;
    }
    sh = &obj->sh[sec_index];
    if (offset > sh->sh_size || (uint64_t)width > sh->sh_size - offset) {
        return -1;
    }
    file_off = obj->sec_file_off[sec_index] + offset;
    if (file_off > file_size || (uint64_t)width > file_size - file_off) {
        return -1;
    }
    *out_ptr = file_buf + file_off;
    return 0;
}

static int apply_one_reloc(myald_object_t* obj, uint32_t target_sec, elf64_rela_t* rela, uint8_t* file_buf, uint64_t file_size) {
    uint32_t sym_index;
    uint32_t type;
    uint64_t s_addr;
    uint64_t p_addr;
    uint8_t* patch;

    if (!obj || !rela || !file_buf) {
        return -1;
    }
    sym_index = (uint32_t)(rela->r_info >> 32u);
    type = (uint32_t)(rela->r_info & 0xFFFFFFFFu);
    if (type == ELF_RELOC_X86_64_64) {
        if (symbol_addr(obj, sym_index, &s_addr) != 0) {
            return -1;
        }
        if (patch_ptr_for_reloc(obj, target_sec, rela->r_offset, 8u, file_buf, file_size, &patch) != 0) {
            return -1;
        }
        uint64_t value = s_addr + (uint64_t)rela->r_addend;
        wr64(patch, value);
        return 0;
    }
    if (type == ELF_RELOC_X86_64_PC32 || type == ELF_RELOC_X86_64_PLT32) {
        if (symbol_addr(obj, sym_index, &s_addr) != 0) {
            return -1;
        }
        if (patch_ptr_for_reloc(obj, target_sec, rela->r_offset, 4u, file_buf, file_size, &patch) != 0) {
            return -1;
        }
        p_addr = obj->sec_out_addr[target_sec] + rela->r_offset;
        int64_t value = (int64_t)s_addr + rela->r_addend - (int64_t)p_addr;
        if (value < -2147483648LL || value > 2147483647LL) {
            mya_putln("myald: rel32 out of range");
            return -1;
        }
        wr32(patch, (uint32_t)value);
        return 0;
    }

    mya_puts("myald: unsupported reloc ");
    mya_put_u32(type);
    mya_puts("\n");
    return -1;
}

static int copy_alloc_sections(myald_object_t* objs, uint32_t obj_count, uint8_t* file_buf, uint64_t file_size) {
    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            elf64_shdr_t* sh = &obj->sh[si];
            uint64_t off = obj->sec_file_off[si];
            if (obj->sec_role[si] == MYALD_SEC_IGNORE || obj->sec_role[si] == MYALD_SEC_BSS || sh->sh_size == 0u) {
                continue;
            }
            if (off > file_size || sh->sh_size > file_size - off ||
                checked_file_range(obj->size, sh->sh_offset, sh->sh_size) != 0) {
                return -1;
            }
            copy_bytes(file_buf + off, obj->buf + sh->sh_offset, sh->sh_size);
        }
    }
    return 0;
}

static int apply_relocations(myald_object_t* objs, uint32_t obj_count, uint8_t* file_buf, uint64_t file_size) {
    for (uint32_t oi = 0u; oi < obj_count; oi++) {
        myald_object_t* obj = &objs[oi];
        for (uint32_t si = 0u; si < obj->shnum; si++) {
            elf64_shdr_t* sh = &obj->sh[si];
            uint32_t count;
            elf64_rela_t* relas;
            if (sh->sh_type != ELF_SH_TYPE_RELA) {
                continue;
            }
            if (sh->sh_entsize != sizeof(elf64_rela_t) || sh->sh_info >= obj->shnum ||
                checked_file_range(obj->size, sh->sh_offset, sh->sh_size) != 0) {
                return -1;
            }
            count = (uint32_t)(sh->sh_size / sizeof(elf64_rela_t));
            relas = (elf64_rela_t*)(obj->buf + sh->sh_offset);
            for (uint32_t ri = 0u; ri < count; ri++) {
                if (apply_one_reloc(obj, sh->sh_info, &relas[ri], file_buf, file_size) != 0) {
                    mya_puts("myald: relocation failed in ");
                    mya_putln(obj->path);
                    return -1;
                }
            }
        }
    }
    return 0;
}

static int find_entry(uint8_t kernel_mode, uint64_t* out_entry) {
    if (!out_entry) {
        return -1;
    }
    if (kernel_mode) {
        for (uint32_t i = 0u; i < g_def_count; i++) {
            if (str_eq(g_defs[i].name, "_start")) {
                *out_entry = g_defs[i].addr;
                return 0;
            }
        }
        mya_putln("myald: no _start kernel entry");
        return -1;
    }
    for (uint32_t i = 0u; i < g_def_count; i++) {
        if (str_eq(g_defs[i].name, "program_main")) {
            *out_entry = g_defs[i].addr;
            return 0;
        }
    }
    for (uint32_t i = 0u; i < g_def_count; i++) {
        if (str_eq(g_defs[i].name, "main")) {
            *out_entry = g_defs[i].addr;
            return 0;
        }
    }
    mya_putln("myald: no program_main/main entry");
    return -1;
}

static void emit_ehdr(uint8_t* file_buf, myald_layout_t* layout, uint64_t entry) {
    elf64_ehdr_t* eh = (elf64_ehdr_t*)file_buf;
    eh->e_ident[0] = 0x7F;
    eh->e_ident[1] = 'E';
    eh->e_ident[2] = 'L';
    eh->e_ident[3] = 'F';
    eh->e_ident[4] = ELF_CLASS64;
    eh->e_ident[5] = ELF_DATA_LE;
    eh->e_ident[6] = ELF_VERSION_CURRENT;
    eh->e_type = layout->kernel_mode ? ELF_TYPE_EXEC : ELF_TYPE_DYN;
    eh->e_machine = ELF_MACHINE_X86_64;
    eh->e_version = ELF_VERSION_CURRENT;
    eh->e_entry = entry;
    eh->e_phoff = sizeof(elf64_ehdr_t);
    eh->e_shoff = 0u;
    eh->e_flags = 0u;
    eh->e_ehsize = sizeof(elf64_ehdr_t);
    eh->e_phentsize = sizeof(elf64_phdr_t);
    eh->e_phnum = layout->phnum;
    eh->e_shentsize = 0u;
    eh->e_shnum = 0u;
    eh->e_shstrndx = 0u;
}

static void emit_phdrs(uint8_t* file_buf, myald_layout_t* layout) {
    elf64_phdr_t* ph = (elf64_phdr_t*)(file_buf + sizeof(elf64_ehdr_t));
    uint64_t ph_align = layout->kernel_mode ? MYALD_KERNEL_PAGE_SIZE : 16u;

    ph[0].p_type = ELF_PHDR_TYPE_LOAD;
    ph[0].p_flags = ELF_PHDR_FLAGS_RX;
    ph[0].p_offset = layout->text_file_off;
    ph[0].p_vaddr = layout->text_vaddr;
    ph[0].p_paddr = layout->text_vaddr;
    ph[0].p_filesz = layout->text_filesz;
    ph[0].p_memsz = layout->text_memsz;
    ph[0].p_align = ph_align;

    if (layout->phnum > 1u) {
        ph[1].p_type = ELF_PHDR_TYPE_LOAD;
        ph[1].p_flags = ELF_PHDR_FLAGS_RW;
        ph[1].p_offset = layout->data_file_off;
        ph[1].p_vaddr = layout->data_vaddr;
        ph[1].p_paddr = layout->data_vaddr;
        ph[1].p_filesz = layout->data_filesz;
        ph[1].p_memsz = layout->data_memsz;
        ph[1].p_align = ph_align;
    }
}

static int link_objects(myald_object_t* objs, uint32_t obj_count, const char* out_path, uint8_t kernel_mode) {
    myald_layout_t layout;
    uint64_t entry;
    uint8_t* file_buf;

    if (layout_objects(objs, obj_count, &layout, kernel_mode) != 0) {
        mya_putln("myald: layout failed");
        return -1;
    }
    if (add_global_defs(objs, obj_count) != 0) {
        return -1;
    }
    if (kernel_mode && add_kernel_linker_defs(&layout) != 0) {
        return -1;
    }
    if (find_entry(kernel_mode, &entry) != 0) {
        return -1;
    }

    file_buf = (uint8_t*)myald_calloc((size_t)layout.file_size, 1u);
    if (!file_buf) {
        return -1;
    }
    emit_ehdr(file_buf, &layout, entry);
    emit_phdrs(file_buf, &layout);
    if (copy_alloc_sections(objs, obj_count, file_buf, layout.file_size) != 0 ||
        apply_relocations(objs, obj_count, file_buf, layout.file_size) != 0) {
        myald_free(file_buf);
        return -1;
    }
    if (write_file_all(out_path, file_buf, (uint32_t)layout.file_size) != 0) {
        mya_puts("myald: cannot write ");
        mya_putln(out_path);
        myald_free(file_buf);
        return -1;
    }
    myald_free(file_buf);
    mya_puts("myald: wrote ");
    mya_putln(out_path);
    return 0;
}

static void usage() {
    mya_putln("usage: myald [--kernel] [-T linker.ld] [-o OUT.elf] INPUT.o...");
}

int program_main(int argc, char** argv) {
    const char* out_path = "a.elf";
    uint32_t obj_count = 0u;
    uint8_t kernel_mode = 0u;

    if (argc < 2) {
        usage();
        return 1;
    }
    for (int i = 1; i < argc; i++) {
        if (str_eq(argv[i], "--kernel")) {
            kernel_mode = 1u;
            continue;
        }
        if (str_eq(argv[i], "-T")) {
            if (i + 1 >= argc) {
                usage();
                return 1;
            }
            i++;
            continue;
        }
        if (str_eq(argv[i], "-o")) {
            if (i + 1 >= argc) {
                usage();
                return 1;
            }
            i++;
            out_path = argv[i];
            continue;
        }
        if (obj_count >= MYALD_MAX_OBJECTS) {
            mya_putln("myald: too many objects");
            return 1;
        }
        if (load_object(argv[i], &g_objs[obj_count]) != 0) {
            return 1;
        }
        obj_count++;
    }
    if (obj_count == 0u) {
        usage();
        return 1;
    }
    if (link_objects(g_objs, obj_count, out_path, kernel_mode) != 0) {
        return 1;
    }
    mya_proc_exit(0);
    return 0;
}
