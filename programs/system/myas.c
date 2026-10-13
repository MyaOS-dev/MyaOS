#include "../lib/myaos.h"

#include <stdint.h>

#define MYAS_MAX_SOURCE (1024u * 1024u)
#define MYAS_MAX_SECTION_BYTES (1024u * 1024u)
#define MYAS_MAX_OUTPUT_SIZE (4u * 1024u * 1024u)
#define MYAS_LINE_MAX 512u
#define MYAS_TOKEN_MAX 128u
#define MYAS_MAX_SYMBOLS 2048u
#define MYAS_MAX_RELOCS 2048u
#define MYAS_MAX_STRTAB 65536u
#define MYAS_MAX_OUT_SECTIONS 16u
#define MYAS_MAX_PREPROCESSED_SOURCE (4u * 1024u * 1024u)
#define MYAS_MAX_PP_LINES 8192u
#define MYAS_MAX_PP_MACROS 32u
#define MYAS_MAX_PP_MACRO_LINES 64u
#define MYAS_MAX_PP_VARS 64u
#define MYAS_MAX_PP_ARGS 16u
#define MYAS_MAX_PP_RECURSION 16u

#define MYAS_SEC_NONE 0u
#define MYAS_SEC_TEXT 1u
#define MYAS_SEC_DATA 2u
#define MYAS_SEC_RODATA 3u
#define MYAS_SEC_BSS 4u
#define MYAS_SEC_COUNT 5u

#define ELF_CLASS64 2u
#define ELF_DATA_LE 1u
#define ELF_VERSION_CURRENT 1u
#define ELF_TYPE_REL 1u
#define ELF_MACHINE_X86_64 62u
#define ELF_SHN_UNDEF 0u
#define ELF_SH_TYPE_NULL 0u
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
#define ELF_ST_TYPE_NOTYPE 0u
#define ELF_RELOC_X86_64_64 1u
#define ELF_RELOC_X86_64_PC32 2u
#define ELF_RELOC_X86_64_PLT32 4u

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
    char name[MYAS_TOKEN_MAX];
    uint32_t section;
    uint64_t value;
    uint8_t defined;
    uint8_t global;
    uint8_t external;
    uint32_t strtab_off;
    uint32_t elf_index;
} myas_symbol_t;

typedef struct {
    uint32_t section;
    uint64_t offset;
    uint32_t symbol;
    uint32_t type;
    int64_t addend;
} myas_reloc_t;

typedef struct {
    const char* name;
    uint8_t* data;
    uint32_t size;
    uint64_t bss_size;
    uint32_t align;
} myas_section_t;

typedef struct {
    uint32_t sh_index;
    const uint8_t* data;
} myas_out_section_t;

typedef struct {
    char name[MYAS_TOKEN_MAX];
    uint32_t argc;
    char lines[MYAS_MAX_PP_MACRO_LINES][MYAS_LINE_MAX];
    uint32_t line_count;
} myas_pp_macro_t;

typedef struct {
    char name[MYAS_TOKEN_MAX];
    int64_t value;
} myas_pp_var_t;

static uint8_t g_text[MYAS_MAX_SECTION_BYTES];
static uint8_t g_data[MYAS_MAX_SECTION_BYTES];
static uint8_t g_rodata[MYAS_MAX_SECTION_BYTES];
static myas_section_t g_sections[MYAS_SEC_COUNT];
static uint32_t g_current_section = MYAS_SEC_TEXT;
static uint32_t g_bits = 64u;

static myas_symbol_t g_symbols[MYAS_MAX_SYMBOLS];
static uint32_t g_symbol_count;
static myas_reloc_t g_relocs[MYAS_MAX_RELOCS];
static uint32_t g_reloc_count;

static char g_strtab[MYAS_MAX_STRTAB];
static uint32_t g_strtab_size;
static char g_shstrtab[MYAS_MAX_STRTAB];
static uint32_t g_shstrtab_size;
static elf64_sym_t g_out_syms[MYAS_MAX_SYMBOLS + 1u];
static elf64_rela_t g_out_relas[MYAS_MAX_RELOCS];
static elf64_shdr_t g_out_shdrs[MYAS_MAX_OUT_SECTIONS];
static myas_out_section_t g_out_sections[MYAS_MAX_OUT_SECTIONS];
static uint32_t g_sec_to_sh[MYAS_SEC_COUNT];
static uint32_t g_rela_counts[MYAS_SEC_COUNT];
static myas_pp_macro_t g_pp_macros[MYAS_MAX_PP_MACROS];
static uint32_t g_pp_macro_count;
static myas_pp_var_t g_pp_vars[MYAS_MAX_PP_VARS];
static uint32_t g_pp_var_count;

static int find_symbol(const char* name);
static int pp_get_var(const char* name, int64_t* out);

static uint32_t str_len(const char* s) {
    uint32_t n = 0u;
    while (s && s[n]) {
        n++;
    }
    return n;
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

static char lower_char(char c) {
    if (c >= 'A' && c <= 'Z') {
        return (char)(c - 'A' + 'a');
    }
    return c;
}

static int str_eq_ci(const char* a, const char* b) {
    uint32_t i = 0u;
    if (!a || !b) {
        return 0;
    }
    while (a[i] && b[i]) {
        if (lower_char(a[i]) != lower_char(b[i])) {
            return 0;
        }
        i++;
    }
    return a[i] == b[i];
}

static int str_starts_ci(const char* text, const char* prefix) {
    uint32_t i = 0u;
    if (!text || !prefix) {
        return 0;
    }
    while (prefix[i]) {
        if (lower_char(text[i]) != lower_char(prefix[i])) {
            return 0;
        }
        i++;
    }
    return 1;
}

static int is_hspace(char c) {
    return c == ' ' || c == '\t';
}

static int is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static int is_name_char(char c) {
    return (c >= 'A' && c <= 'Z') ||
           (c >= 'a' && c <= 'z') ||
           (c >= '0' && c <= '9') ||
           c == '_' || c == '.' || c == '$';
}

static char* skip_hspace(char* p) {
    while (p && *p && is_hspace(*p)) {
        p++;
    }
    return p;
}

static const char* skip_hspace_const(const char* p) {
    while (p && *p && is_hspace(*p)) {
        p++;
    }
    return p;
}

static void trim_in_place(char* text) {
    uint32_t begin = 0u;
    uint32_t end = str_len(text);
    uint32_t out = 0u;
    if (!text) {
        return;
    }
    while (text[begin] && is_space(text[begin])) {
        begin++;
    }
    while (end > begin && is_space(text[end - 1u])) {
        end--;
    }
    while (begin < end) {
        text[out++] = text[begin++];
    }
    text[out] = '\0';
}

static void strip_comment(char* text) {
    uint32_t i = 0u;
    while (text && text[i]) {
        if (text[i] == ';') {
            text[i] = '\0';
            return;
        }
        i++;
    }
}

static void str_copy(char* dst, const char* src, uint32_t dst_size) {
    uint32_t i = 0u;
    if (!dst || dst_size == 0u) {
        return;
    }
    if (!src) {
        dst[0] = '\0';
        return;
    }
    while (i + 1u < dst_size && src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static void str_copy_n(char* dst, const char* src, uint32_t src_len, uint32_t dst_size) {
    uint32_t i = 0u;
    if (!dst || dst_size == 0u) {
        return;
    }
    while (i + 1u < dst_size && src && i < src_len && src[i]) {
        dst[i] = src[i];
        i++;
    }
    dst[i] = '\0';
}

static int append_char(char* out, uint32_t out_size, uint32_t* pos, char c) {
    if (!out || !pos || *pos + 1u >= out_size) {
        return -1;
    }
    out[*pos] = c;
    *pos = *pos + 1u;
    out[*pos] = '\0';
    return 0;
}

static int append_text(char* out, uint32_t out_size, uint32_t* pos, const char* text) {
    uint32_t i = 0u;
    while (text && text[i]) {
        if (append_char(out, out_size, pos, text[i]) != 0) {
            return -1;
        }
        i++;
    }
    return 0;
}

static int append_i64(char* out, uint32_t out_size, uint32_t* pos, int64_t value) {
    char rev[32];
    uint32_t n = 0u;
    uint64_t v;
    if (value < 0) {
        if (append_char(out, out_size, pos, '-') != 0) {
            return -1;
        }
        v = (uint64_t)(-value);
    } else {
        v = (uint64_t)value;
    }
    do {
        rev[n++] = (char)('0' + (v % 10u));
        v /= 10u;
    } while (v != 0u && n < (uint32_t)sizeof(rev));
    while (n > 0u) {
        if (append_char(out, out_size, pos, rev[--n]) != 0) {
            return -1;
        }
    }
    return 0;
}

static void copy_bytes(uint8_t* dst, const uint8_t* src, uint64_t size) {
    for (uint64_t i = 0u; i < size; i++) {
        dst[i] = src[i];
    }
}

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

static void* myas_alloc(uint64_t size) {
    uint64_t aligned;
    if (size == 0u || size > 64u * 1024u * 1024u) {
        return (void*)0;
    }
    aligned = align_up_u64(size, 16u);
    return mya_mem_map((uint32_t)aligned, MYAOS_MEM_MAP_WRITABLE);
}

static void* myas_calloc(uint64_t count, uint64_t size) {
    uint64_t total;
    uint8_t* out;
    if (count == 0u || size == 0u || size > ((uint64_t)-1) / count) {
        return (void*)0;
    }
    total = count * size;
    out = (uint8_t*)myas_alloc(total);
    if (!out) {
        return (void*)0;
    }
    for (uint64_t i = 0u; i < total; i++) {
        out[i] = 0u;
    }
    return out;
}

static void myas_free(void* ptr) {
    if (ptr) {
        (void)mya_mem_unmap(ptr);
    }
}

static int read_file_all(const char* path, uint8_t** out_buf, uint32_t* out_size) {
    int32_t fd = -1;
    myaos_posix_stat_t st;
    uint8_t* buf;
    uint32_t total = 0u;

    if (!path || !out_buf || !out_size) {
        return -1;
    }
    if (mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) {
        return -1;
    }
    if (mya_posix_fstat(fd, &st) != 0 || st.size == 0u || st.size > MYAS_MAX_SOURCE) {
        (void)mya_posix_close(fd);
        return -1;
    }

    buf = (uint8_t*)myas_alloc((uint64_t)st.size + 1u);
    if (!buf) {
        (void)mya_posix_close(fd);
        return -1;
    }
    while (total < (uint32_t)st.size) {
        uint32_t got = 0u;
        uint32_t want = (uint32_t)st.size - total;
        if (want > 32768u) {
            want = 32768u;
        }
        if (mya_posix_read(fd, buf + total, want, &got) != 0 || got == 0u) {
            (void)mya_posix_close(fd);
            myas_free(buf);
            return -1;
        }
        total += got;
    }
    (void)mya_posix_close(fd);
    buf[total] = 0u;
    *out_buf = buf;
    *out_size = total;
    return 0;
}

static int write_all_fd(int32_t fd, const uint8_t* data, uint32_t size) {
    uint32_t off = 0u;
    while (off < size) {
        uint32_t wrote = 0u;
        uint32_t want = size - off;
        if (want > 32768u) {
            want = 32768u;
        }
        if (mya_posix_write(fd, data + off, want, &wrote) != 0 || wrote == 0u) {
            return -1;
        }
        off += wrote;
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

static void init_sections(void) {
    g_current_section = MYAS_SEC_TEXT;
    g_bits = 64u;
    g_sections[MYAS_SEC_TEXT].name = ".text";
    g_sections[MYAS_SEC_TEXT].data = g_text;
    g_sections[MYAS_SEC_TEXT].align = 16u;
    g_sections[MYAS_SEC_DATA].name = ".data";
    g_sections[MYAS_SEC_DATA].data = g_data;
    g_sections[MYAS_SEC_DATA].align = 8u;
    g_sections[MYAS_SEC_RODATA].name = ".rodata";
    g_sections[MYAS_SEC_RODATA].data = g_rodata;
    g_sections[MYAS_SEC_RODATA].align = 8u;
    g_sections[MYAS_SEC_BSS].name = ".bss";
    g_sections[MYAS_SEC_BSS].data = (uint8_t*)0;
    g_sections[MYAS_SEC_BSS].align = 16u;
}

static int section_emit_u8(uint32_t section, uint8_t value) {
    myas_section_t* sec;
    if (section == MYAS_SEC_NONE || section >= MYAS_SEC_COUNT || section == MYAS_SEC_BSS) {
        return -1;
    }
    sec = &g_sections[section];
    if (sec->size >= MYAS_MAX_SECTION_BYTES) {
        return -1;
    }
    sec->data[sec->size++] = value;
    return 0;
}

static int emit_u8(uint8_t value) {
    return section_emit_u8(g_current_section, value);
}

static int emit_u16(uint16_t value) {
    if (emit_u8((uint8_t)(value & 0xFFu)) != 0) {
        return -1;
    }
    return emit_u8((uint8_t)((value >> 8u) & 0xFFu));
}

static int emit_u32(uint32_t value) {
    for (uint32_t i = 0u; i < 4u; i++) {
        if (emit_u8((uint8_t)((value >> (i * 8u)) & 0xFFu)) != 0) {
            return -1;
        }
    }
    return 0;
}

static int emit_u64(uint64_t value) {
    for (uint32_t i = 0u; i < 8u; i++) {
        if (emit_u8((uint8_t)((value >> (i * 8u)) & 0xFFu)) != 0) {
            return -1;
        }
    }
    return 0;
}

static uint64_t current_offset(void) {
    if (g_current_section == MYAS_SEC_BSS) {
        return g_sections[MYAS_SEC_BSS].bss_size;
    }
    return g_sections[g_current_section].size;
}

static int align_current(uint32_t align) {
    uint64_t size;
    uint64_t next;
    if (align == 0u || align > 4096u) {
        return -1;
    }
    size = current_offset();
    next = align_up_u64(size, align);
    if (g_current_section == MYAS_SEC_BSS) {
        g_sections[MYAS_SEC_BSS].bss_size = next;
        return 0;
    }
    while (size < next) {
        if (emit_u8(0u) != 0) {
            return -1;
        }
        size++;
    }
    return 0;
}

static int parse_expr_sum(const char** pp, int64_t* out);

static int parse_expr_number(const char** pp, int64_t* out) {
    const char* p = *pp;
    uint64_t value = 0u;
    uint32_t digits = 0u;
    int base = 10;
    if (!p || !out) {
        return -1;
    }
    if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        base = 16;
        p += 2;
    }
    while (*p) {
        int digit = -1;
        if (*p >= '0' && *p <= '9') {
            digit = *p - '0';
        } else if (*p >= 'a' && *p <= 'f') {
            digit = *p - 'a' + 10;
        } else if (*p >= 'A' && *p <= 'F') {
            digit = *p - 'A' + 10;
        } else {
            break;
        }
        if (digit < 0 || digit >= base) {
            break;
        }
        value = value * (uint64_t)base + (uint64_t)digit;
        digits++;
        p++;
    }
    if (digits == 0u) {
        return -1;
    }
    *pp = p;
    *out = (int64_t)value;
    return 0;
}

static int parse_expr_name(const char** pp, int64_t* out) {
    char name[MYAS_TOKEN_MAX];
    const char* p = *pp;
    uint32_t n = 0u;
    int sym;
    if (!p || !out) {
        return -1;
    }
    while (is_name_char(*p) && n + 1u < sizeof(name)) {
        name[n++] = *p;
        p++;
    }
    name[n] = '\0';
    if (n == 0u) {
        return -1;
    }
    if (pp_get_var(name, out) == 0) {
        *pp = p;
        return 0;
    }
    sym = find_symbol(name);
    if (sym >= 0 && g_symbols[sym].defined && g_symbols[sym].section == g_current_section) {
        *pp = p;
        *out = (int64_t)g_symbols[sym].value;
        return 0;
    }
    return -1;
}

static int parse_expr_factor(const char** pp, int64_t* out) {
    const char* p;
    int64_t value;
    if (!pp || !*pp || !out) {
        return -1;
    }
    p = skip_hspace_const(*pp);
    if (*p == '+') {
        p++;
        *pp = p;
        return parse_expr_factor(pp, out);
    }
    if (*p == '-') {
        p++;
        *pp = p;
        if (parse_expr_factor(pp, &value) != 0) {
            return -1;
        }
        *out = -value;
        return 0;
    }
    if (*p == '(') {
        p++;
        *pp = p;
        if (parse_expr_sum(pp, out) != 0) {
            return -1;
        }
        p = skip_hspace_const(*pp);
        if (*p != ')') {
            return -1;
        }
        *pp = p + 1;
        return 0;
    }
    if (*p == '$') {
        *pp = p + 1;
        *out = (int64_t)current_offset();
        return 0;
    }
    if (*p >= '0' && *p <= '9') {
        *pp = p;
        return parse_expr_number(pp, out);
    }
    if (is_name_char(*p)) {
        *pp = p;
        return parse_expr_name(pp, out);
    }
    return -1;
}

static int parse_expr_product(const char** pp, int64_t* out) {
    int64_t value;
    if (parse_expr_factor(pp, out) != 0) {
        return -1;
    }
    while (1) {
        const char* p = skip_hspace_const(*pp);
        if (*p != '*') {
            *pp = p;
            return 0;
        }
        p++;
        *pp = p;
        if (parse_expr_factor(pp, &value) != 0) {
            return -1;
        }
        *out = *out * value;
    }
}

static int parse_expr_sum(const char** pp, int64_t* out) {
    int64_t value;
    if (parse_expr_product(pp, out) != 0) {
        return -1;
    }
    while (1) {
        const char* p = skip_hspace_const(*pp);
        if (*p == '+') {
            p++;
            *pp = p;
            if (parse_expr_product(pp, &value) != 0) {
                return -1;
            }
            *out += value;
        } else if (*p == '-') {
            p++;
            *pp = p;
            if (parse_expr_product(pp, &value) != 0) {
                return -1;
            }
            *out -= value;
        } else {
            *pp = p;
            return 0;
        }
    }
}

static int parse_expr_i64(const char* text, int64_t* out) {
    const char* p = text;
    if (!text || !out) {
        return -1;
    }
    if (parse_expr_sum(&p, out) != 0) {
        return -1;
    }
    p = skip_hspace_const(p);
    return *p == '\0' ? 0 : -1;
}

static int find_symbol(const char* name) {
    for (uint32_t i = 0u; i < g_symbol_count; i++) {
        if (str_eq(g_symbols[i].name, name)) {
            return (int)i;
        }
    }
    return -1;
}

static int ensure_symbol(const char* name) {
    int index;
    if (!name || !name[0]) {
        return -1;
    }
    index = find_symbol(name);
    if (index >= 0) {
        return index;
    }
    if (g_symbol_count >= MYAS_MAX_SYMBOLS) {
        return -1;
    }
    str_copy(g_symbols[g_symbol_count].name, name, sizeof(g_symbols[g_symbol_count].name));
    g_symbols[g_symbol_count].section = MYAS_SEC_NONE;
    g_symbols[g_symbol_count].value = 0u;
    g_symbols[g_symbol_count].defined = 0u;
    g_symbols[g_symbol_count].global = 0u;
    g_symbols[g_symbol_count].external = 0u;
    g_symbols[g_symbol_count].strtab_off = 0u;
    g_symbols[g_symbol_count].elf_index = 0u;
    g_symbol_count++;
    return (int)(g_symbol_count - 1u);
}

static int define_symbol(const char* name) {
    int index = ensure_symbol(name);
    if (index < 0) {
        return -1;
    }
    if (g_symbols[index].defined && !g_symbols[index].external) {
        mya_puts("myas: duplicate symbol ");
        mya_putln(name);
        return -1;
    }
    if (g_symbols[index].external) {
        mya_puts("myas: symbol was extern ");
        mya_putln(name);
        return -1;
    }
    g_symbols[index].section = g_current_section;
    g_symbols[index].value = current_offset();
    g_symbols[index].defined = 1u;
    return 0;
}

static int mark_global_symbol(const char* name) {
    int index = ensure_symbol(name);
    if (index < 0) {
        return -1;
    }
    g_symbols[index].global = 1u;
    return 0;
}

static int mark_extern_symbol(const char* name) {
    int index = ensure_symbol(name);
    if (index < 0) {
        return -1;
    }
    if (g_symbols[index].defined) {
        mya_puts("myas: extern already defined ");
        mya_putln(name);
        return -1;
    }
    g_symbols[index].global = 1u;
    g_symbols[index].external = 1u;
    return 0;
}

static int add_reloc(uint32_t section, uint64_t offset, uint32_t symbol, uint32_t type, int64_t addend) {
    if (g_reloc_count >= MYAS_MAX_RELOCS || section == MYAS_SEC_NONE || section >= MYAS_SEC_COUNT) {
        return -1;
    }
    g_relocs[g_reloc_count].section = section;
    g_relocs[g_reloc_count].offset = offset;
    g_relocs[g_reloc_count].symbol = symbol;
    g_relocs[g_reloc_count].type = type;
    g_relocs[g_reloc_count].addend = addend;
    g_reloc_count++;
    return 0;
}

static char* read_word(char* p, char* out, uint32_t out_size) {
    uint32_t n = 0u;
    p = skip_hspace(p);
    if (!out || out_size == 0u) {
        return p;
    }
    while (p && *p && !is_hspace(*p) && n + 1u < out_size) {
        out[n++] = *p;
        p++;
    }
    out[n] = '\0';
    return p;
}

static void split_two_operands(char* text, char* out_a, uint32_t a_size, char* out_b, uint32_t b_size) {
    uint32_t i = 0u;
    uint32_t pos = 0u;
    int in_brackets = 0;
    out_a[0] = '\0';
    out_b[0] = '\0';
    while (text && text[i]) {
        if (text[i] == '[') {
            in_brackets = 1;
        } else if (text[i] == ']') {
            in_brackets = 0;
        }
        if (text[i] == ',' && !in_brackets) {
            if (pos + 1u > a_size) {
                pos = a_size - 1u;
            }
            out_a[pos] = '\0';
            str_copy(out_b, text + i + 1u, b_size);
            trim_in_place(out_a);
            trim_in_place(out_b);
            return;
        }
        if (pos + 1u < a_size) {
            out_a[pos++] = text[i];
        }
        i++;
    }
    out_a[pos] = '\0';
    trim_in_place(out_a);
}

static char* line_at(char* lines, uint32_t index) {
    return lines + ((uint64_t)index * (uint64_t)MYAS_LINE_MAX);
}

static int pp_find_var(const char* name) {
    for (uint32_t i = 0u; i < g_pp_var_count; i++) {
        if (str_eq(g_pp_vars[i].name, name)) {
            return (int)i;
        }
    }
    return -1;
}

static int pp_get_var(const char* name, int64_t* out) {
    int index;
    if (!name || !out) {
        return -1;
    }
    index = pp_find_var(name);
    if (index < 0) {
        return -1;
    }
    *out = g_pp_vars[index].value;
    return 0;
}

static int pp_set_var(const char* name, int64_t value) {
    int index;
    if (!name || !name[0]) {
        return -1;
    }
    index = pp_find_var(name);
    if (index >= 0) {
        g_pp_vars[index].value = value;
        return 0;
    }
    if (g_pp_var_count >= MYAS_MAX_PP_VARS) {
        return -1;
    }
    str_copy(g_pp_vars[g_pp_var_count].name, name, sizeof(g_pp_vars[g_pp_var_count].name));
    g_pp_vars[g_pp_var_count].value = value;
    g_pp_var_count++;
    return 0;
}

static int pp_parse_expr(const char* text, int64_t* out) {
    return parse_expr_i64(text, out);
}

static int pp_eval_comparison(const char* text) {
    char left[MYAS_TOKEN_MAX];
    char right[MYAS_TOKEN_MAX];
    uint32_t eq = 0u;
    uint32_t len = str_len(text);
    int64_t a;
    int64_t b;
    while (eq < len && text[eq] != '=') {
        eq++;
    }
    if (eq >= len) {
        return 0;
    }
    str_copy_n(left, text, eq, sizeof(left));
    str_copy(right, text + eq + 1u, sizeof(right));
    trim_in_place(left);
    trim_in_place(right);
    if (pp_parse_expr(left, &a) != 0 || pp_parse_expr(right, &b) != 0) {
        return 0;
    }
    return a == b;
}

static int pp_eval_condition(const char* text) {
    char part[MYAS_LINE_MAX];
    uint32_t pos = 0u;
    uint32_t i = 0u;
    while (text && text[i]) {
        if (text[i] == '|' && text[i + 1u] == '|') {
            part[pos] = '\0';
            trim_in_place(part);
            if (pp_eval_comparison(part)) {
                return 1;
            }
            pos = 0u;
            i += 2u;
            continue;
        }
        if (pos + 1u < sizeof(part)) {
            part[pos++] = text[i];
        }
        i++;
    }
    part[pos] = '\0';
    trim_in_place(part);
    return pp_eval_comparison(part);
}

static int pp_find_macro(const char* name) {
    for (uint32_t i = 0u; i < g_pp_macro_count; i++) {
        if (str_eq_ci(g_pp_macros[i].name, name)) {
            return (int)i;
        }
    }
    return -1;
}

static int pp_resolve_arg(const char* text, char* out, uint32_t out_size) {
    int64_t value;
    uint32_t pos = 0u;
    if (!text || !out || out_size == 0u) {
        return -1;
    }
    if (pp_get_var(text, &value) == 0) {
        out[0] = '\0';
        return append_i64(out, out_size, &pos, value);
    }
    str_copy(out, text, out_size);
    return 0;
}

static int pp_append_value_for_name(char* out, uint32_t out_size, uint32_t* pos, const char* name, const char args[MYAS_MAX_PP_ARGS][MYAS_TOKEN_MAX], uint32_t argc) {
    int64_t value;
    if (!name || !name[0]) {
        return -1;
    }
    if (name[0] >= '0' && name[0] <= '9' && name[1] == '\0') {
        uint32_t index = (uint32_t)(name[0] - '0');
        if (index == 0u || index > argc) {
            return -1;
        }
        return append_text(out, out_size, pos, args[index - 1u]);
    }
    if (pp_get_var(name, &value) == 0) {
        return append_i64(out, out_size, pos, value);
    }
    return append_text(out, out_size, pos, name);
}

static int pp_substitute_line(const char* src, char* out, uint32_t out_size, const char args[MYAS_MAX_PP_ARGS][MYAS_TOKEN_MAX], uint32_t argc) {
    uint32_t i = 0u;
    uint32_t pos = 0u;
    if (!src || !out || out_size == 0u) {
        return -1;
    }
    out[0] = '\0';
    while (src[i]) {
        if (src[i] == '%') {
            char name[MYAS_TOKEN_MAX];
            uint32_t n = 0u;
            uint8_t had_plus = 0u;
            uint8_t was_digit = 0u;
            int64_t value;
            i++;
            if (src[i] == '+') {
                had_plus = 1u;
                i++;
            }
            if (src[i] >= '0' && src[i] <= '9') {
                was_digit = 1u;
                name[n++] = src[i++];
            } else {
                while (is_name_char(src[i]) && n + 1u < sizeof(name)) {
                    name[n++] = src[i++];
                }
            }
            name[n] = '\0';
            if (!was_digit && !had_plus && pp_get_var(name, &value) != 0) {
                if (append_char(out, out_size, &pos, '%') != 0 ||
                    append_text(out, out_size, &pos, name) != 0) {
                    return -1;
                }
                continue;
            }
            if (pp_append_value_for_name(out, out_size, &pos, name, args, argc) != 0) {
                return -1;
            }
            continue;
        }
        if (append_char(out, out_size, &pos, src[i]) != 0) {
            return -1;
        }
        i++;
    }
    return 0;
}

static int pp_emit_line(char* out, uint32_t out_size, uint32_t* out_pos, const char* line) {
    if (append_text(out, out_size, out_pos, line) != 0) {
        return -1;
    }
    return append_char(out, out_size, out_pos, '\n');
}

static int pp_parse_macro_args(char* text, char args[MYAS_MAX_PP_ARGS][MYAS_TOKEN_MAX], uint32_t* out_argc) {
    char item[MYAS_TOKEN_MAX];
    uint32_t pos = 0u;
    uint32_t argc = 0u;
    uint32_t i = 0u;
    if (!out_argc) {
        return -1;
    }
    while (1) {
        char c = text[i];
        if (c == ',' || c == '\0' || is_hspace(c)) {
            if (pos > 0u) {
                char resolved[MYAS_TOKEN_MAX];
                item[pos] = '\0';
                trim_in_place(item);
                if (argc >= MYAS_MAX_PP_ARGS || pp_resolve_arg(item, resolved, sizeof(resolved)) != 0) {
                    return -1;
                }
                str_copy(args[argc], resolved, MYAS_TOKEN_MAX);
                argc++;
                pos = 0u;
            }
            if (c == '\0') {
                break;
            }
        } else if (pos + 1u < sizeof(item)) {
            item[pos++] = c;
        } else {
            return -1;
        }
        i++;
    }
    *out_argc = argc;
    return 0;
}

static int pp_process_lines(char* lines, uint32_t start, uint32_t end, char* out, uint32_t out_size, uint32_t* out_pos, uint32_t depth);

static int pp_expand_macro(myas_pp_macro_t* macro, char* arg_text, char* out, uint32_t out_size, uint32_t* out_pos, uint32_t depth) {
    char args[MYAS_MAX_PP_ARGS][MYAS_TOKEN_MAX];
    char* expanded;
    uint32_t argc = 0u;
    int rc;
    if (!macro || depth >= MYAS_MAX_PP_RECURSION) {
        return -1;
    }
    if (pp_parse_macro_args(arg_text, args, &argc) != 0 || argc != macro->argc) {
        mya_puts("myas: bad macro arguments for ");
        mya_putln(macro->name);
        return -1;
    }
    expanded = (char*)myas_alloc((uint64_t)MYAS_MAX_PP_MACRO_LINES * (uint64_t)MYAS_LINE_MAX);
    if (!expanded) {
        return -1;
    }
    for (uint32_t i = 0u; i < macro->line_count; i++) {
        if (pp_substitute_line(macro->lines[i], line_at(expanded, i), MYAS_LINE_MAX, args, argc) != 0) {
            myas_free(expanded);
            return -1;
        }
    }
    rc = pp_process_lines(expanded, 0u, macro->line_count, out, out_size, out_pos, depth + 1u);
    myas_free(expanded);
    return rc;
}

static int pp_store_macro(char* lines, uint32_t macro_line, uint32_t body_start, uint32_t body_end) {
    char line[MYAS_LINE_MAX];
    char word[MYAS_TOKEN_MAX];
    char argc_text[MYAS_TOKEN_MAX];
    char* p;
    int64_t argc_value;
    myas_pp_macro_t* macro;
    if (g_pp_macro_count >= MYAS_MAX_PP_MACROS || body_end < body_start ||
        body_end - body_start > MYAS_MAX_PP_MACRO_LINES) {
        return -1;
    }
    str_copy(line, line_at(lines, macro_line), sizeof(line));
    strip_comment(line);
    trim_in_place(line);
    p = read_word(line, word, sizeof(word));
    p = read_word(p, word, sizeof(word));
    p = read_word(p, argc_text, sizeof(argc_text));
    if (word[0] == '\0' || pp_parse_expr(argc_text, &argc_value) != 0 || argc_value < 0 || argc_value > MYAS_MAX_PP_ARGS) {
        return -1;
    }
    macro = &g_pp_macros[g_pp_macro_count++];
    str_copy(macro->name, word, sizeof(macro->name));
    macro->argc = (uint32_t)argc_value;
    macro->line_count = body_end - body_start;
    for (uint32_t i = 0u; i < macro->line_count; i++) {
        str_copy(macro->lines[i], line_at(lines, body_start + i), MYAS_LINE_MAX);
    }
    return 0;
}

static int pp_find_block_end(char* lines, uint32_t start, uint32_t end, const char* close, uint32_t* out_index) {
    uint32_t depth = 0u;
    for (uint32_t i = start; i < end; i++) {
        char line[MYAS_LINE_MAX];
        str_copy(line, line_at(lines, i), sizeof(line));
        strip_comment(line);
        trim_in_place(line);
        if (str_eq_ci(close, "%endrep") && str_starts_ci(line, "%rep")) {
            depth++;
        } else if (str_eq_ci(close, "%endmacro") && str_starts_ci(line, "%macro")) {
            depth++;
        } else if (str_eq_ci(line, close)) {
            if (depth == 0u) {
                *out_index = i;
                return 0;
            }
            depth--;
        }
    }
    return -1;
}

static int pp_find_if_parts(char* lines, uint32_t start, uint32_t end, uint32_t* out_else, uint32_t* out_endif) {
    uint32_t depth = 0u;
    *out_else = end;
    for (uint32_t i = start; i < end; i++) {
        char line[MYAS_LINE_MAX];
        str_copy(line, line_at(lines, i), sizeof(line));
        strip_comment(line);
        trim_in_place(line);
        if (str_starts_ci(line, "%if")) {
            depth++;
        } else if (str_eq_ci(line, "%endif")) {
            if (depth == 0u) {
                *out_endif = i;
                return 0;
            }
            depth--;
        } else if (str_eq_ci(line, "%else") && depth == 0u) {
            *out_else = i;
        }
    }
    return -1;
}

static int pp_process_lines(char* lines, uint32_t start, uint32_t end, char* out, uint32_t out_size, uint32_t* out_pos, uint32_t depth) {
    uint32_t i = start;
    if (depth > MYAS_MAX_PP_RECURSION) {
        return -1;
    }
    while (i < end) {
        char line[MYAS_LINE_MAX];
        char word[MYAS_TOKEN_MAX];
        char* p;
        str_copy(line, line_at(lines, i), sizeof(line));
        strip_comment(line);
        trim_in_place(line);
        if (line[0] == '\0') {
            i++;
            continue;
        }
        p = read_word(line, word, sizeof(word));
        p = skip_hspace(p);
        if (str_eq_ci(word, "%macro")) {
            uint32_t close_index;
            if (pp_find_block_end(lines, i + 1u, end, "%endmacro", &close_index) != 0 ||
                pp_store_macro(lines, i, i + 1u, close_index) != 0) {
                mya_putln("myas: bad macro definition");
                return -1;
            }
            i = close_index + 1u;
            continue;
        }
        if (str_eq_ci(word, "%assign") || str_eq_ci(word, "%define")) {
            char name[MYAS_TOKEN_MAX];
            int64_t value;
            p = read_word(p, name, sizeof(name));
            p = skip_hspace(p);
            if (name[0] == '\0' || pp_parse_expr(p, &value) != 0 || pp_set_var(name, value) != 0) {
                mya_puts("myas: bad preprocessor assignment ");
                mya_putln(name);
                return -1;
            }
            i++;
            continue;
        }
        if (str_eq_ci(word, "%rep")) {
            uint32_t close_index;
            int64_t count;
            if (pp_parse_expr(p, &count) != 0 || count < 0 ||
                pp_find_block_end(lines, i + 1u, end, "%endrep", &close_index) != 0) {
                mya_putln("myas: bad %rep block");
                return -1;
            }
            for (int64_t r = 0; r < count; r++) {
                if (pp_process_lines(lines, i + 1u, close_index, out, out_size, out_pos, depth + 1u) != 0) {
                    return -1;
                }
            }
            i = close_index + 1u;
            continue;
        }
        if (str_eq_ci(word, "%if")) {
            uint32_t else_index;
            uint32_t endif_index;
            if (pp_find_if_parts(lines, i + 1u, end, &else_index, &endif_index) != 0) {
                mya_putln("myas: bad %if block");
                return -1;
            }
            if (pp_eval_condition(p)) {
                uint32_t branch_end = else_index < endif_index ? else_index : endif_index;
                if (pp_process_lines(lines, i + 1u, branch_end, out, out_size, out_pos, depth + 1u) != 0) {
                    return -1;
                }
            } else if (else_index < endif_index) {
                if (pp_process_lines(lines, else_index + 1u, endif_index, out, out_size, out_pos, depth + 1u) != 0) {
                    return -1;
                }
            }
            i = endif_index + 1u;
            continue;
        }
        if (word[0] == '%') {
            mya_puts("myas: unsupported preprocessor directive ");
            mya_putln(word);
            return -1;
        }
        {
            int macro_index = pp_find_macro(word);
            if (macro_index >= 0) {
                if (pp_expand_macro(&g_pp_macros[macro_index], p, out, out_size, out_pos, depth + 1u) != 0) {
                    return -1;
                }
                i++;
                continue;
            }
        }
        {
            char substituted[MYAS_LINE_MAX];
            char empty_args[MYAS_MAX_PP_ARGS][MYAS_TOKEN_MAX];
            for (uint32_t ai = 0u; ai < MYAS_MAX_PP_ARGS; ai++) {
                empty_args[ai][0] = '\0';
            }
            if (pp_substitute_line(line, substituted, sizeof(substituted), empty_args, 0u) != 0 ||
                pp_emit_line(out, out_size, out_pos, substituted) != 0) {
                return -1;
            }
        }
        i++;
    }
    return 0;
}

static int split_source_lines(uint8_t* source, uint32_t source_size, char* lines, uint32_t* out_count) {
    uint32_t line_count = 0u;
    uint32_t pos = 0u;
    char* line;
    if (!source || !lines || !out_count) {
        return -1;
    }
    line = line_at(lines, line_count);
    line[0] = '\0';
    for (uint32_t i = 0u; i <= source_size; i++) {
        char c = (char)source[i];
        if (c == '\n' || c == '\0') {
            line[pos] = '\0';
            line_count++;
            if (line_count >= MYAS_MAX_PP_LINES) {
                return -1;
            }
            pos = 0u;
            line = line_at(lines, line_count);
            line[0] = '\0';
        } else if (pos + 1u < MYAS_LINE_MAX) {
            line[pos++] = c;
        } else {
            return -1;
        }
    }
    *out_count = line_count;
    return 0;
}

static int preprocess_source(uint8_t* source, uint32_t source_size, uint8_t** out_buf, uint32_t* out_size) {
    char* lines;
    char* out;
    uint32_t line_count = 0u;
    uint32_t out_pos = 0u;
    int rc;
    if (!source || !out_buf || !out_size) {
        return -1;
    }
    g_pp_macro_count = 0u;
    g_pp_var_count = 0u;
    lines = (char*)myas_alloc((uint64_t)MYAS_MAX_PP_LINES * (uint64_t)MYAS_LINE_MAX);
    out = (char*)myas_alloc(MYAS_MAX_PREPROCESSED_SOURCE);
    if (!lines || !out) {
        myas_free(lines);
        myas_free(out);
        return -1;
    }
    out[0] = '\0';
    if (split_source_lines(source, source_size, lines, &line_count) != 0) {
        myas_free(lines);
        myas_free(out);
        return -1;
    }
    rc = pp_process_lines(lines, 0u, line_count, out, MYAS_MAX_PREPROCESSED_SOURCE, &out_pos, 0u);
    myas_free(lines);
    if (rc != 0) {
        myas_free(out);
        return -1;
    }
    *out_buf = (uint8_t*)out;
    *out_size = out_pos;
    return 0;
}

static int reg64_code(const char* name) {
    if (str_eq_ci(name, "rax")) return 0;
    if (str_eq_ci(name, "rcx")) return 1;
    if (str_eq_ci(name, "rdx")) return 2;
    if (str_eq_ci(name, "rbx")) return 3;
    if (str_eq_ci(name, "rsp")) return 4;
    if (str_eq_ci(name, "rbp")) return 5;
    if (str_eq_ci(name, "rsi")) return 6;
    if (str_eq_ci(name, "rdi")) return 7;
    if (str_eq_ci(name, "r8")) return 8;
    if (str_eq_ci(name, "r9")) return 9;
    if (str_eq_ci(name, "r10")) return 10;
    if (str_eq_ci(name, "r11")) return 11;
    if (str_eq_ci(name, "r12")) return 12;
    if (str_eq_ci(name, "r13")) return 13;
    if (str_eq_ci(name, "r14")) return 14;
    if (str_eq_ci(name, "r15")) return 15;
    return -1;
}

static int reg32_code(const char* name) {
    if (str_eq_ci(name, "eax")) return 0;
    if (str_eq_ci(name, "ecx")) return 1;
    if (str_eq_ci(name, "edx")) return 2;
    if (str_eq_ci(name, "ebx")) return 3;
    if (str_eq_ci(name, "esp")) return 4;
    if (str_eq_ci(name, "ebp")) return 5;
    if (str_eq_ci(name, "esi")) return 6;
    if (str_eq_ci(name, "edi")) return 7;
    if (str_eq_ci(name, "r8d")) return 8;
    if (str_eq_ci(name, "r9d")) return 9;
    if (str_eq_ci(name, "r10d")) return 10;
    if (str_eq_ci(name, "r11d")) return 11;
    if (str_eq_ci(name, "r12d")) return 12;
    if (str_eq_ci(name, "r13d")) return 13;
    if (str_eq_ci(name, "r14d")) return 14;
    if (str_eq_ci(name, "r15d")) return 15;
    return -1;
}

static int reg16_code(const char* name) {
    if (str_eq_ci(name, "ax")) return 0;
    if (str_eq_ci(name, "cx")) return 1;
    if (str_eq_ci(name, "dx")) return 2;
    if (str_eq_ci(name, "bx")) return 3;
    if (str_eq_ci(name, "sp")) return 4;
    if (str_eq_ci(name, "bp")) return 5;
    if (str_eq_ci(name, "si")) return 6;
    if (str_eq_ci(name, "di")) return 7;
    if (str_eq_ci(name, "r8w")) return 8;
    if (str_eq_ci(name, "r9w")) return 9;
    if (str_eq_ci(name, "r10w")) return 10;
    if (str_eq_ci(name, "r11w")) return 11;
    if (str_eq_ci(name, "r12w")) return 12;
    if (str_eq_ci(name, "r13w")) return 13;
    if (str_eq_ci(name, "r14w")) return 14;
    if (str_eq_ci(name, "r15w")) return 15;
    return -1;
}

static int seg_reg_code(const char* name) {
    if (str_eq_ci(name, "es")) return 0;
    if (str_eq_ci(name, "cs")) return 1;
    if (str_eq_ci(name, "ss")) return 2;
    if (str_eq_ci(name, "ds")) return 3;
    if (str_eq_ci(name, "fs")) return 4;
    if (str_eq_ci(name, "gs")) return 5;
    return -1;
}

static int ctrl_reg_code(const char* name) {
    if (str_eq_ci(name, "cr0")) return 0;
    if (str_eq_ci(name, "cr2")) return 2;
    if (str_eq_ci(name, "cr3")) return 3;
    if (str_eq_ci(name, "cr4")) return 4;
    if (str_eq_ci(name, "cr8")) return 8;
    return -1;
}

static int emit_rex(uint8_t w, int reg, int index, int rm) {
    uint8_t rex = 0x40u;
    if (w) {
        rex |= 0x08u;
    }
    if (reg >= 8) {
        rex |= 0x04u;
    }
    if (index >= 8) {
        rex |= 0x02u;
    }
    if (rm >= 8) {
        rex |= 0x01u;
    }
    if (rex != 0x40u || w) {
        return emit_u8(rex);
    }
    return 0;
}

static int emit_modrm_rr(uint8_t opcode, int dst, int src, uint8_t w) {
    if (emit_rex(w, src, 0, dst) != 0 || emit_u8(opcode) != 0) {
        return -1;
    }
    return emit_u8((uint8_t)(0xC0u | ((uint32_t)(src & 7) << 3u) | (uint32_t)(dst & 7)));
}

static int emit_op_size_prefix(uint32_t op_bits) {
    if ((g_bits == 16u && op_bits == 32u) || (g_bits != 16u && op_bits == 16u)) {
        return emit_u8(0x66u);
    }
    return 0;
}

static int emit_modrm_rr_bits(uint8_t opcode, int dst, int src, uint32_t op_bits) {
    if (emit_op_size_prefix(op_bits) != 0) {
        return -1;
    }
    if (op_bits == 64u) {
        return emit_modrm_rr(opcode, dst, src, 1u);
    }
    if (emit_rex(0u, src, 0, dst) != 0 || emit_u8(opcode) != 0) {
        return -1;
    }
    return emit_u8((uint8_t)(0xC0u | ((uint32_t)(src & 7) << 3u) | (uint32_t)(dst & 7)));
}

static int emit_group_imm_bits(const char* opname, int reg, int64_t imm, uint32_t op_bits) {
    uint8_t group = 0u;
    if (str_eq_ci(opname, "add")) {
        group = 0u;
    } else if (str_eq_ci(opname, "or")) {
        group = 1u;
    } else if (str_eq_ci(opname, "and")) {
        group = 4u;
    } else if (str_eq_ci(opname, "sub")) {
        group = 5u;
    } else {
        return -1;
    }
    if (op_bits != 16u && op_bits != 32u && op_bits != 64u) {
        return -1;
    }
    if (emit_op_size_prefix(op_bits) != 0) {
        return -1;
    }
    if (imm >= -128 && imm <= 127) {
        if ((op_bits == 64u ? emit_rex(1u, 0, 0, reg) : emit_rex(0u, 0, 0, reg)) != 0 || emit_u8(0x83u) != 0) {
            return -1;
        }
        if (emit_u8((uint8_t)(0xC0u | ((uint32_t)group << 3u) | (uint32_t)(reg & 7))) != 0) {
            return -1;
        }
        return emit_u8((uint8_t)((uint64_t)imm & 0xFFu));
    }
    if ((op_bits == 64u ? emit_rex(1u, 0, 0, reg) : emit_rex(0u, 0, 0, reg)) != 0 || emit_u8(0x81u) != 0) {
        return -1;
    }
    if (emit_u8((uint8_t)(0xC0u | ((uint32_t)group << 3u) | (uint32_t)(reg & 7))) != 0) {
        return -1;
    }
    if (op_bits == 16u) {
        return emit_u16((uint16_t)((uint64_t)imm & 0xFFFFu));
    }
    return emit_u32((uint32_t)((uint64_t)imm & 0xFFFFFFFFu));
}

static int parse_mem_rsp_disp(const char* text, int64_t* out_disp) {
    char inner[MYAS_TOKEN_MAX];
    uint32_t i = 0u;
    uint32_t pos = 0u;
    const char* p;
    if (!text || text[0] != '[' || !out_disp) {
        return -1;
    }
    i = 1u;
    while (text[i] && text[i] != ']' && pos + 1u < sizeof(inner)) {
        inner[pos++] = text[i++];
    }
    inner[pos] = '\0';
    trim_in_place(inner);
    p = inner;
    if (!str_starts_ci(p, "rsp")) {
        return -1;
    }
    p += 3;
    p = skip_hspace_const(p);
    if (*p == '\0') {
        *out_disp = 0;
        return 0;
    }
    if (*p != '+') {
        return -1;
    }
    p++;
    return parse_expr_i64(p, out_disp);
}

static int parse_abs_mem_imm(const char* text, int64_t* out_addr) {
    char inner[MYAS_TOKEN_MAX];
    uint32_t i = 0u;
    uint32_t pos = 0u;
    char* p;
    if (!text || text[0] != '[' || !out_addr) {
        return -1;
    }
    i = 1u;
    while (text[i] && text[i] != ']' && pos + 1u < sizeof(inner)) {
        inner[pos++] = text[i++];
    }
    if (text[i] != ']') {
        return -1;
    }
    inner[pos] = '\0';
    trim_in_place(inner);
    p = inner;
    if (str_starts_ci(p, "abs")) {
        p += 3;
        p = skip_hspace(p);
    }
    return parse_expr_i64(p, out_addr);
}

static int parse_rel_symbol(const char* text, char* out, uint32_t out_size) {
    char inner[MYAS_TOKEN_MAX];
    uint32_t i = 0u;
    uint32_t pos = 0u;
    char* p;
    if (!text || text[0] != '[' || !out || out_size == 0u) {
        return -1;
    }
    i = 1u;
    while (text[i] && text[i] != ']' && pos + 1u < sizeof(inner)) {
        inner[pos++] = text[i++];
    }
    inner[pos] = '\0';
    trim_in_place(inner);
    p = inner;
    if (!str_starts_ci(p, "rel")) {
        return -1;
    }
    p += 3;
    p = skip_hspace(p);
    if (!is_name_char(*p)) {
        return -1;
    }
    str_copy(out, p, out_size);
    trim_in_place(out);
    return 0;
}

static int emit_mov_reg_imm_bits(int reg, int64_t imm, uint32_t op_bits) {
    if (emit_op_size_prefix(op_bits) != 0) {
        return -1;
    }
    if (op_bits == 64u) {
        if (emit_rex(1u, 0, 0, reg) != 0 ||
            emit_u8((uint8_t)(0xB8u + (uint32_t)(reg & 7))) != 0) {
            return -1;
        }
        return emit_u64((uint64_t)imm);
    }
    if (emit_rex(0u, 0, 0, reg) != 0 ||
        emit_u8((uint8_t)(0xB8u + (uint32_t)(reg & 7))) != 0) {
        return -1;
    }
    if (op_bits == 16u) {
        return emit_u16((uint16_t)((uint64_t)imm & 0xFFFFu));
    }
    return emit_u32((uint32_t)((uint64_t)imm & 0xFFFFFFFFu));
}

static int emit_mov_reg_mem_rsp(int dst, int64_t disp) {
    if (disp >= -128 && disp <= 127) {
        if (emit_rex(1u, dst, 0, 4) != 0 || emit_u8(0x8Bu) != 0) {
            return -1;
        }
        if (emit_u8((uint8_t)(0x44u | ((uint32_t)(dst & 7) << 3u))) != 0 ||
            emit_u8(0x24u) != 0 ||
            emit_u8((uint8_t)((uint64_t)disp & 0xFFu)) != 0) {
            return -1;
        }
        return 0;
    }
    if (emit_rex(1u, dst, 0, 4) != 0 || emit_u8(0x8Bu) != 0) {
        return -1;
    }
    if (emit_u8((uint8_t)(0x84u | ((uint32_t)(dst & 7) << 3u))) != 0 ||
        emit_u8(0x24u) != 0 ||
        emit_u32((uint32_t)((uint64_t)disp & 0xFFFFFFFFu)) != 0) {
        return -1;
    }
    return 0;
}

static int emit_mov_reg_mem_abs(int dst, uint32_t op_bits, int64_t addr) {
    if (op_bits == 64u) {
        if (emit_rex(1u, dst, 0, 0) != 0 || emit_u8(0x8Bu) != 0 ||
            emit_u8((uint8_t)(0x04u | ((uint32_t)(dst & 7) << 3u))) != 0 ||
            emit_u8(0x25u) != 0) {
            return -1;
        }
        return emit_u32((uint32_t)((uint64_t)addr & 0xFFFFFFFFu));
    }
    if (op_bits == 32u) {
        if (emit_op_size_prefix(32u) != 0) {
            return -1;
        }
        if (dst == 0) {
            return emit_u8(0xA1u) == 0 ? emit_u32((uint32_t)((uint64_t)addr & 0xFFFFFFFFu)) : -1;
        }
        if (emit_rex(0u, dst, 0, 0) != 0 || emit_u8(0x8Bu) != 0 ||
            emit_u8((uint8_t)(0x05u | ((uint32_t)(dst & 7) << 3u))) != 0) {
            return -1;
        }
        return emit_u32((uint32_t)((uint64_t)addr & 0xFFFFFFFFu));
    }
    if (op_bits == 16u) {
        if (emit_op_size_prefix(16u) != 0 || emit_u8(0x8Bu) != 0 ||
            emit_u8((uint8_t)(0x06u | ((uint32_t)(dst & 7) << 3u))) != 0) {
            return -1;
        }
        return emit_u16((uint16_t)((uint64_t)addr & 0xFFFFu));
    }
    return -1;
}

static int emit_mov_sreg_from_reg(int seg, int src) {
    if (src < 0) {
        return -1;
    }
    if (src >= 8 && emit_rex(0u, 0, 0, src) != 0) {
        return -1;
    }
    if (emit_u8(0x8Eu) != 0) {
        return -1;
    }
    return emit_u8((uint8_t)(0xC0u | ((uint32_t)(seg & 7) << 3u) | (uint32_t)(src & 7)));
}

static int emit_mov_reg_from_cr(int dst, int cr) {
    if (dst < 0 || cr < 0) {
        return -1;
    }
    if ((cr >= 8 || dst >= 8) && emit_rex(0u, cr, 0, dst) != 0) {
        return -1;
    }
    if (emit_u8(0x0Fu) != 0 || emit_u8(0x20u) != 0) {
        return -1;
    }
    return emit_u8((uint8_t)(0xC0u | ((uint32_t)(cr & 7) << 3u) | (uint32_t)(dst & 7)));
}

static int emit_mov_cr_from_reg(int cr, int src) {
    if (src < 0 || cr < 0) {
        return -1;
    }
    if ((cr >= 8 || src >= 8) && emit_rex(0u, cr, 0, src) != 0) {
        return -1;
    }
    if (emit_u8(0x0Fu) != 0 || emit_u8(0x22u) != 0) {
        return -1;
    }
    return emit_u8((uint8_t)(0xC0u | ((uint32_t)(cr & 7) << 3u) | (uint32_t)(src & 7)));
}

static int emit_lgdt_abs(int64_t addr) {
    if (g_bits == 16u) {
        if (emit_u8(0x0Fu) != 0 || emit_u8(0x01u) != 0 || emit_u8(0x16u) != 0) {
            return -1;
        }
        return emit_u16((uint16_t)((uint64_t)addr & 0xFFFFu));
    }
    if (g_bits == 32u) {
        if (emit_u8(0x0Fu) != 0 || emit_u8(0x01u) != 0 || emit_u8(0x15u) != 0) {
            return -1;
        }
        return emit_u32((uint32_t)((uint64_t)addr & 0xFFFFFFFFu));
    }
    if (emit_u8(0x0Fu) != 0 || emit_u8(0x01u) != 0 || emit_u8(0x14u) != 0 || emit_u8(0x25u) != 0) {
        return -1;
    }
    return emit_u32((uint32_t)((uint64_t)addr & 0xFFFFFFFFu));
}

static int emit_far_jmp(const char* operand) {
    char seg_text[MYAS_TOKEN_MAX];
    char off_text[MYAS_TOKEN_MAX];
    uint32_t i = 0u;
    int64_t seg;
    int64_t off;
    while (operand && operand[i] && operand[i] != ':') {
        i++;
    }
    if (!operand || operand[i] != ':') {
        return -1;
    }
    str_copy_n(seg_text, operand, i, sizeof(seg_text));
    str_copy(off_text, operand + i + 1u, sizeof(off_text));
    trim_in_place(seg_text);
    trim_in_place(off_text);
    if (parse_expr_i64(seg_text, &seg) != 0 || parse_expr_i64(off_text, &off) != 0 ||
        seg < 0 || seg > 0xFFFF) {
        return -1;
    }
    if (g_bits == 16u) {
        if (emit_u8(0xEAu) != 0 ||
            emit_u16((uint16_t)((uint64_t)off & 0xFFFFu)) != 0) {
            return -1;
        }
        return emit_u16((uint16_t)seg);
    }
    if (g_bits == 32u) {
        if (emit_u8(0xEAu) != 0 ||
            emit_u32((uint32_t)((uint64_t)off & 0xFFFFFFFFu)) != 0) {
            return -1;
        }
        return emit_u16((uint16_t)seg);
    }
    return -1;
}

static int emit_symbol_rel32(const char* opname, const char* operand, uint32_t reloc_type) {
    int sym;
    uint64_t off;
    if (!operand || !operand[0]) {
        return -1;
    }
    sym = ensure_symbol(operand);
    if (sym < 0) {
        return -1;
    }
    if (str_eq_ci(opname, "call")) {
        if (emit_u8(0xE8u) != 0) {
            return -1;
        }
    } else if (str_eq_ci(opname, "jmp")) {
        if (emit_u8(0xE9u) != 0) {
            return -1;
        }
    } else if (str_eq_ci(opname, "jz")) {
        if (emit_u8(0x0Fu) != 0 || emit_u8(0x84u) != 0) {
            return -1;
        }
    } else {
        return -1;
    }
    off = current_offset();
    if (emit_u32(0u) != 0) {
        return -1;
    }
    return add_reloc(g_current_section, off, (uint32_t)sym, reloc_type, -4);
}

static int parse_instruction(char* mnemonic, char* operands) {
    char a[MYAS_TOKEN_MAX];
    char b[MYAS_TOKEN_MAX];
    int ra;
    int rb;
    int r16a;
    int r16b;
    int r32a;
    int r32b;
    int sega;
    int cra;
    int crb;
    int64_t imm;

    if (g_current_section == MYAS_SEC_BSS) {
        mya_putln("myas: instructions cannot be emitted in .bss");
        return -1;
    }

    if (str_eq_ci(mnemonic, "ret")) {
        return emit_u8(0xC3u);
    }
    if (str_eq_ci(mnemonic, "nop")) {
        return emit_u8(0x90u);
    }
    if (str_eq_ci(mnemonic, "cli")) {
        return emit_u8(0xFAu);
    }
    if (str_eq_ci(mnemonic, "cld")) {
        return emit_u8(0xFCu);
    }
    if (str_eq_ci(mnemonic, "hlt")) {
        return emit_u8(0xF4u);
    }
    if (str_eq_ci(mnemonic, "iretq")) {
        return emit_u8(0x48u) == 0 ? emit_u8(0xCFu) : -1;
    }
    if (str_eq_ci(mnemonic, "syscall")) {
        return emit_u8(0x0Fu) == 0 ? emit_u8(0x05u) : -1;
    }
    if (str_eq_ci(mnemonic, "rdmsr")) {
        return emit_u8(0x0Fu) == 0 ? emit_u8(0x32u) : -1;
    }
    if (str_eq_ci(mnemonic, "wrmsr")) {
        return emit_u8(0x0Fu) == 0 ? emit_u8(0x30u) : -1;
    }
    if (str_eq_ci(mnemonic, "int")) {
        if (parse_expr_i64(operands, &imm) != 0 || imm < 0 || imm > 255) {
            return -1;
        }
        return emit_u8(0xCDu) == 0 ? emit_u8((uint8_t)imm) : -1;
    }

    split_two_operands(operands, a, sizeof(a), b, sizeof(b));
    if (str_eq_ci(mnemonic, "lgdt")) {
        if (parse_abs_mem_imm(a, &imm) != 0) {
            return -1;
        }
        return emit_lgdt_abs(imm);
    }
    if (str_eq_ci(mnemonic, "push")) {
        char* op = a;
        if (str_starts_ci(op, "qword")) {
            op += 5;
            op = skip_hspace(op);
        }
        ra = reg64_code(op);
        if (ra >= 0) {
            if (ra >= 8 && emit_u8(0x41u) != 0) {
                return -1;
            }
            return emit_u8((uint8_t)(0x50u + (uint32_t)(ra & 7)));
        }
        if (parse_expr_i64(op, &imm) != 0) {
            return -1;
        }
        if (imm >= -128 && imm <= 127) {
            return emit_u8(0x6Au) == 0 ? emit_u8((uint8_t)((uint64_t)imm & 0xFFu)) : -1;
        }
        return emit_u8(0x68u) == 0 ? emit_u32((uint32_t)((uint64_t)imm & 0xFFFFFFFFu)) : -1;
    }
    if (str_eq_ci(mnemonic, "pop")) {
        ra = reg64_code(a);
        if (ra < 0) {
            return -1;
        }
        if (ra >= 8 && emit_u8(0x41u) != 0) {
            return -1;
        }
        return emit_u8((uint8_t)(0x58u + (uint32_t)(ra & 7)));
    }
    if (str_eq_ci(mnemonic, "call")) {
        ra = reg64_code(a);
        if (ra >= 0) {
            if (emit_rex(1u, 2, 0, ra) != 0 || emit_u8(0xFFu) != 0) {
                return -1;
            }
            return emit_u8((uint8_t)(0xD0u | (uint32_t)(ra & 7)));
        }
        return emit_symbol_rel32("call", a, ELF_RELOC_X86_64_PLT32);
    }
    if (str_eq_ci(mnemonic, "jmp")) {
        uint32_t oi = 0u;
        while (a[oi]) {
            if (a[oi] == ':') {
                return emit_far_jmp(a);
            }
            oi++;
        }
        return emit_symbol_rel32("jmp", a, ELF_RELOC_X86_64_PC32);
    }
    if (str_eq_ci(mnemonic, "jz")) {
        return emit_symbol_rel32("jz", a, ELF_RELOC_X86_64_PC32);
    }
    if (str_eq_ci(mnemonic, "lea")) {
        char sym_name[MYAS_TOKEN_MAX];
        ra = reg64_code(a);
        if (ra < 0 || parse_rel_symbol(b, sym_name, sizeof(sym_name)) != 0) {
            return -1;
        }
        rb = ensure_symbol(sym_name);
        if (rb < 0) {
            return -1;
        }
        if (emit_rex(1u, ra, 0, 5) != 0 || emit_u8(0x8Du) != 0 ||
            emit_u8((uint8_t)(0x05u | ((uint32_t)(ra & 7) << 3u))) != 0) {
            return -1;
        }
        imm = (int64_t)current_offset();
        if (emit_u32(0u) != 0) {
            return -1;
        }
        return add_reloc(g_current_section, (uint64_t)imm, (uint32_t)rb, ELF_RELOC_X86_64_PC32, -4);
    }
    if (str_eq_ci(mnemonic, "mov")) {
        sega = seg_reg_code(a);
        cra = ctrl_reg_code(a);
        crb = ctrl_reg_code(b);
        r16a = reg16_code(a);
        r16b = reg16_code(b);
        r32a = reg32_code(a);
        r32b = reg32_code(b);
        ra = reg64_code(a);
        rb = reg64_code(b);
        if (sega >= 0) {
            int src = r16b;
            if (src < 0) {
                src = r32b;
            }
            if (src < 0) {
                src = rb;
            }
            return emit_mov_sreg_from_reg(sega, src);
        }
        if (cra >= 0) {
            int src = r32b;
            if (src < 0) {
                src = rb;
            }
            return emit_mov_cr_from_reg(cra, src);
        }
        if (crb >= 0) {
            int dst = r32a;
            if (dst < 0) {
                dst = ra;
            }
            return emit_mov_reg_from_cr(dst, crb);
        }
        if (r16a >= 0 && r16b >= 0) {
            return emit_modrm_rr_bits(0x89u, r16a, r16b, 16u);
        }
        if (r16a >= 0 && parse_expr_i64(b, &imm) == 0) {
            return emit_mov_reg_imm_bits(r16a, imm, 16u);
        }
        if (ra >= 0 && rb >= 0) {
            return emit_modrm_rr(0x89u, ra, rb, 1u);
        }
        if (ra >= 0 && b[0] == '[') {
            if (parse_mem_rsp_disp(b, &imm) == 0) {
                return emit_mov_reg_mem_rsp(ra, imm);
            }
            if (parse_abs_mem_imm(b, &imm) == 0) {
                return emit_mov_reg_mem_abs(ra, 64u, imm);
            }
            return -1;
        }
        if (ra >= 0 && parse_expr_i64(b, &imm) == 0) {
            return emit_mov_reg_imm_bits(ra, imm, 64u);
        }
        if (r32a >= 0 && r32b >= 0) {
            return emit_modrm_rr_bits(0x89u, r32a, r32b, 32u);
        }
        if (r32a >= 0 && b[0] == '[') {
            if (parse_abs_mem_imm(b, &imm) == 0) {
                return emit_mov_reg_mem_abs(r32a, 32u, imm);
            }
            return -1;
        }
        if (r32a >= 0 && parse_expr_i64(b, &imm) == 0) {
            return emit_mov_reg_imm_bits(r32a, imm, 32u);
        }
    }
    if (str_eq_ci(mnemonic, "and") || str_eq_ci(mnemonic, "add") || str_eq_ci(mnemonic, "sub") || str_eq_ci(mnemonic, "or")) {
        ra = reg64_code(a);
        if (ra >= 0 && parse_expr_i64(b, &imm) == 0) {
            return emit_group_imm_bits(mnemonic, ra, imm, 64u);
        }
        ra = reg32_code(a);
        if (ra >= 0 && parse_expr_i64(b, &imm) == 0) {
            return emit_group_imm_bits(mnemonic, ra, imm, 32u);
        }
        ra = reg16_code(a);
        if (ra >= 0 && parse_expr_i64(b, &imm) == 0) {
            return emit_group_imm_bits(mnemonic, ra, imm, 16u);
        }
        return -1;
    }
    if (str_eq_ci(mnemonic, "test") || str_eq_ci(mnemonic, "xor")) {
        ra = reg64_code(a);
        rb = reg64_code(b);
        if (ra >= 0 && rb >= 0) {
            if (str_eq_ci(mnemonic, "test")) {
                return emit_modrm_rr(0x85u, ra, rb, 1u);
            }
            return emit_modrm_rr(0x31u, ra, rb, 1u);
        }
        ra = reg32_code(a);
        rb = reg32_code(b);
        if (ra >= 0 && rb >= 0) {
            if (str_eq_ci(mnemonic, "test")) {
                return emit_modrm_rr_bits(0x85u, ra, rb, 32u);
            }
            return emit_modrm_rr_bits(0x31u, ra, rb, 32u);
        }
        ra = reg16_code(a);
        rb = reg16_code(b);
        if (ra >= 0 && rb >= 0) {
            if (str_eq_ci(mnemonic, "test")) {
                return emit_modrm_rr_bits(0x85u, ra, rb, 16u);
            }
            return emit_modrm_rr_bits(0x31u, ra, rb, 16u);
        }
    }

    mya_puts("myas: unsupported instruction ");
    mya_putln(mnemonic);
    return -1;
}

static int parse_symbol_list(char* text, uint8_t is_extern) {
    char item[MYAS_TOKEN_MAX];
    uint32_t pos = 0u;
    uint32_t i = 0u;
    while (1) {
        char c = text[i];
        if (c == ',' || c == '\0' || is_hspace(c)) {
            if (pos > 0u) {
                item[pos] = '\0';
                if (is_extern) {
                    if (mark_extern_symbol(item) != 0) {
                        return -1;
                    }
                } else if (mark_global_symbol(item) != 0) {
                    return -1;
                }
                pos = 0u;
            }
            if (c == '\0') {
                break;
            }
        } else if (pos + 1u < sizeof(item)) {
            item[pos++] = c;
        } else {
            return -1;
        }
        i++;
    }
    return 0;
}

static int set_section_by_name(char* name) {
    if (str_eq_ci(name, ".text") || str_eq_ci(name, "text")) {
        g_current_section = MYAS_SEC_TEXT;
        return 0;
    }
    if (str_eq_ci(name, ".data") || str_eq_ci(name, "data")) {
        g_current_section = MYAS_SEC_DATA;
        return 0;
    }
    if (str_eq_ci(name, ".rodata") || str_eq_ci(name, "rodata")) {
        g_current_section = MYAS_SEC_RODATA;
        return 0;
    }
    if (str_eq_ci(name, ".bss") || str_eq_ci(name, "bss")) {
        g_current_section = MYAS_SEC_BSS;
        return 0;
    }
    mya_puts("myas: unsupported section ");
    mya_putln(name);
    return -1;
}

static int emit_data_directive(const char* directive, char* operands) {
    uint32_t width = 1u;
    uint32_t i = 0u;
    char item[MYAS_TOKEN_MAX];
    uint32_t pos = 0u;
    if (str_eq_ci(directive, "dw")) {
        width = 2u;
    } else if (str_eq_ci(directive, "dd")) {
        width = 4u;
    } else if (str_eq_ci(directive, "dq")) {
        width = 8u;
    }
    if (g_current_section == MYAS_SEC_BSS) {
        return -1;
    }
    while (1) {
        char c = operands[i];
        if (c == ',' || c == '\0') {
            int64_t value;
            item[pos] = '\0';
            trim_in_place(item);
            if (item[0] == '\0') {
                return -1;
            }
            if (parse_expr_i64(item, &value) == 0) {
                if (width == 1u && emit_u8((uint8_t)((uint64_t)value & 0xFFu)) != 0) return -1;
                if (width == 2u && emit_u16((uint16_t)((uint64_t)value & 0xFFFFu)) != 0) return -1;
                if (width == 4u && emit_u32((uint32_t)((uint64_t)value & 0xFFFFFFFFu)) != 0) return -1;
                if (width == 8u && emit_u64((uint64_t)value) != 0) return -1;
            } else if (width == 8u && is_name_char(item[0])) {
                int sym = ensure_symbol(item);
                uint64_t off = current_offset();
                if (sym < 0 || emit_u64(0u) != 0 ||
                    add_reloc(g_current_section, off, (uint32_t)sym, ELF_RELOC_X86_64_64, 0) != 0) {
                    return -1;
                }
            } else {
                return -1;
            }
            pos = 0u;
            if (c == '\0') {
                break;
            }
        } else if (pos + 1u < sizeof(item)) {
            item[pos++] = c;
        } else {
            return -1;
        }
        i++;
    }
    return 0;
}

static int find_times_data_directive(const char* text, uint32_t* out_pos) {
    uint32_t i = 0u;
    uint32_t depth = 0u;
    if (!text || !out_pos) {
        return -1;
    }
    while (text[i]) {
        if (text[i] == '(') {
            depth++;
            i++;
            continue;
        }
        if (text[i] == ')' && depth > 0u) {
            depth--;
            i++;
            continue;
        }
        if (depth == 0u && (i == 0u || is_hspace(text[i - 1u]))) {
            if ((str_starts_ci(text + i, "db") || str_starts_ci(text + i, "dw") ||
                 str_starts_ci(text + i, "dd") || str_starts_ci(text + i, "dq")) &&
                (text[i + 2u] == '\0' || is_hspace(text[i + 2u]))) {
                *out_pos = i;
                return 0;
            }
        }
        i++;
    }
    return -1;
}

static int emit_times_directive(char* operands) {
    char count_text[MYAS_LINE_MAX];
    char directive[MYAS_TOKEN_MAX];
    char data_operands[MYAS_LINE_MAX];
    uint32_t dir_pos;
    int64_t count;
    char* p;
    if (find_times_data_directive(operands, &dir_pos) != 0) {
        return -1;
    }
    str_copy_n(count_text, operands, dir_pos, sizeof(count_text));
    trim_in_place(count_text);
    p = (char*)operands + dir_pos;
    p = read_word(p, directive, sizeof(directive));
    p = skip_hspace(p);
    str_copy(data_operands, p, sizeof(data_operands));
    trim_in_place(data_operands);
    if (parse_expr_i64(count_text, &count) != 0 || count < 0 || count > MYAS_MAX_SECTION_BYTES) {
        return -1;
    }
    for (int64_t i = 0; i < count; i++) {
        char item[MYAS_LINE_MAX];
        str_copy(item, data_operands, sizeof(item));
        if (emit_data_directive(directive, item) != 0) {
            return -1;
        }
    }
    return 0;
}

static int parse_line(char* line, uint32_t line_no) {
    char word[MYAS_TOKEN_MAX];
    char* p;
    char* colon;
    int64_t value;
    uint8_t label_candidate;

    strip_comment(line);
    trim_in_place(line);
    if (line[0] == '\0') {
        return 0;
    }
    if (line[0] == '%') {
        mya_puts("myas: preprocessor directives are not supported yet at line ");
        mya_put_u32(line_no);
        mya_puts("\n");
        return -1;
    }

    colon = line;
    label_candidate = 1u;
    while (*colon && *colon != ':') {
        if (is_hspace(*colon)) {
            label_candidate = 0u;
        }
        colon++;
    }
    if (*colon == ':' && label_candidate) {
        *colon = '\0';
        trim_in_place(line);
        if (define_symbol(line) != 0) {
            return -1;
        }
        p = colon + 1;
        trim_in_place(p);
        if (p[0] == '\0') {
            return 0;
        }
    } else {
        p = line;
    }

    p = read_word(p, word, sizeof(word));
    p = skip_hspace(p);
    if (word[0] == '\0') {
        return 0;
    }
    if (str_eq_ci(word, "bits")) {
        if (parse_expr_i64(p, &value) != 0 || (value != 16 && value != 32 && value != 64)) {
            mya_putln("myas: only BITS 16/32/64 are supported in this build");
            return -1;
        }
        g_bits = (uint32_t)value;
        return 0;
    }
    if (str_eq_ci(word, "global")) {
        return parse_symbol_list(p, 0u);
    }
    if (str_eq_ci(word, "extern")) {
        return parse_symbol_list(p, 1u);
    }
    if (str_eq_ci(word, "section")) {
        read_word(p, word, sizeof(word));
        return set_section_by_name(word);
    }
    if (str_eq_ci(word, "align")) {
        if (parse_expr_i64(p, &value) != 0 || value <= 0 || value > 4096) {
            return -1;
        }
        return align_current((uint32_t)value);
    }
    if (str_eq_ci(word, "resb")) {
        if (g_current_section != MYAS_SEC_BSS || parse_expr_i64(p, &value) != 0 || value < 0) {
            return -1;
        }
        g_sections[MYAS_SEC_BSS].bss_size += (uint64_t)value;
        return 0;
    }
    if (str_eq_ci(word, "db") || str_eq_ci(word, "dw") || str_eq_ci(word, "dd") || str_eq_ci(word, "dq")) {
        return emit_data_directive(word, p);
    }
    if (str_eq_ci(word, "times")) {
        return emit_times_directive(p);
    }
    if (parse_instruction(word, p) != 0) {
        mya_puts("myas: at line ");
        mya_put_u32(line_no);
        mya_puts("\n");
        return -1;
    }
    return 0;
}

static int parse_source(uint8_t* source, uint32_t source_size) {
    char line[MYAS_LINE_MAX];
    uint32_t pos = 0u;
    uint32_t line_no = 1u;
    init_sections();
    for (uint32_t i = 0u; i <= source_size; i++) {
        char c = (char)source[i];
        if (c == '\n' || c == '\0') {
            line[pos] = '\0';
            if (parse_line(line, line_no) != 0) {
                return -1;
            }
            pos = 0u;
            line_no++;
        } else if (pos + 1u < sizeof(line)) {
            line[pos++] = c;
        } else {
            mya_puts("myas: line too long at line ");
            mya_put_u32(line_no);
            mya_puts("\n");
            return -1;
        }
    }
    for (uint32_t i = 0u; i < g_symbol_count; i++) {
        if (!g_symbols[i].defined && !g_symbols[i].external) {
            mya_puts("myas: undefined symbol ");
            mya_putln(g_symbols[i].name);
            return -1;
        }
    }
    return 0;
}

static uint32_t add_table_string(char* table, uint32_t* table_size, const char* text) {
    uint32_t off;
    uint32_t len;
    if (!table || !table_size || !text || *table_size >= MYAS_MAX_STRTAB) {
        return 0u;
    }
    off = *table_size;
    len = str_len(text);
    if (off + len + 1u >= MYAS_MAX_STRTAB) {
        return 0u;
    }
    copy_bytes((uint8_t*)table + off, (const uint8_t*)text, len + 1u);
    *table_size = off + len + 1u;
    return off;
}

static uint32_t add_strtab(const char* text) {
    return add_table_string(g_strtab, &g_strtab_size, text);
}

static uint32_t add_shstrtab(const char* text) {
    return add_table_string(g_shstrtab, &g_shstrtab_size, text);
}

static uint8_t symbol_bind(myas_symbol_t* sym) {
    if (sym->global || sym->external) {
        return ELF_ST_BIND_GLOBAL;
    }
    return ELF_ST_BIND_LOCAL;
}

static uint8_t elf_st_info(uint8_t bind, uint8_t type) {
    return (uint8_t)((bind << 4u) | (type & 0x0Fu));
}

static uint32_t build_symbol_table(void) {
    uint32_t out = 1u;
    for (uint32_t i = 0u; i <= MYAS_MAX_SYMBOLS; i++) {
        g_out_syms[i].st_name = 0u;
        g_out_syms[i].st_info = 0u;
        g_out_syms[i].st_other = 0u;
        g_out_syms[i].st_shndx = 0u;
        g_out_syms[i].st_value = 0u;
        g_out_syms[i].st_size = 0u;
    }
    g_strtab_size = 1u;
    g_strtab[0] = '\0';

    for (uint32_t pass = 0u; pass < 2u; pass++) {
        for (uint32_t i = 0u; i < g_symbol_count; i++) {
            myas_symbol_t* sym = &g_symbols[i];
            uint8_t is_global = symbol_bind(sym) == ELF_ST_BIND_GLOBAL;
            if ((pass == 0u && is_global) || (pass == 1u && !is_global)) {
                continue;
            }
            if (out > MYAS_MAX_SYMBOLS) {
                return 0u;
            }
            sym->strtab_off = add_strtab(sym->name);
            if (sym->strtab_off == 0u) {
                return 0u;
            }
            sym->elf_index = out;
            g_out_syms[out].st_name = sym->strtab_off;
            g_out_syms[out].st_info = elf_st_info(symbol_bind(sym), ELF_ST_TYPE_NOTYPE);
            g_out_syms[out].st_other = 0u;
            g_out_syms[out].st_shndx = sym->external ? ELF_SHN_UNDEF : (uint16_t)g_sec_to_sh[sym->section];
            g_out_syms[out].st_value = sym->external ? 0u : sym->value;
            g_out_syms[out].st_size = 0u;
            out++;
        }
    }
    return out;
}

static uint32_t add_out_section(uint32_t index, const char* name, uint32_t type, uint64_t flags, uint64_t align, uint64_t entsize, const uint8_t* data, uint64_t size) {
    if (index >= MYAS_MAX_OUT_SECTIONS) {
        return 0u;
    }
    g_out_shdrs[index].sh_name = add_shstrtab(name);
    g_out_shdrs[index].sh_type = type;
    g_out_shdrs[index].sh_flags = flags;
    g_out_shdrs[index].sh_addr = 0u;
    g_out_shdrs[index].sh_offset = 0u;
    g_out_shdrs[index].sh_size = size;
    g_out_shdrs[index].sh_link = 0u;
    g_out_shdrs[index].sh_info = 0u;
    g_out_shdrs[index].sh_addralign = align;
    g_out_shdrs[index].sh_entsize = entsize;
    g_out_sections[index].sh_index = index;
    g_out_sections[index].data = data;
    return index;
}

static uint32_t build_rela_table(uint32_t section, elf64_rela_t* out) {
    uint32_t count = 0u;
    for (uint32_t i = 0u; i < g_reloc_count; i++) {
        myas_reloc_t* rel = &g_relocs[i];
        if (rel->section != section) {
            continue;
        }
        out[count].r_offset = rel->offset;
        out[count].r_info = ((uint64_t)g_symbols[rel->symbol].elf_index << 32u) | (uint64_t)rel->type;
        out[count].r_addend = rel->addend;
        count++;
    }
    return count;
}

static void fill_ehdr(uint8_t* file_buf, uint64_t shoff, uint16_t shnum, uint16_t shstrndx) {
    elf64_ehdr_t* eh = (elf64_ehdr_t*)file_buf;
    eh->e_ident[0] = 0x7F;
    eh->e_ident[1] = 'E';
    eh->e_ident[2] = 'L';
    eh->e_ident[3] = 'F';
    eh->e_ident[4] = ELF_CLASS64;
    eh->e_ident[5] = ELF_DATA_LE;
    eh->e_ident[6] = ELF_VERSION_CURRENT;
    eh->e_type = ELF_TYPE_REL;
    eh->e_machine = ELF_MACHINE_X86_64;
    eh->e_version = ELF_VERSION_CURRENT;
    eh->e_entry = 0u;
    eh->e_phoff = 0u;
    eh->e_shoff = shoff;
    eh->e_flags = 0u;
    eh->e_ehsize = sizeof(elf64_ehdr_t);
    eh->e_phentsize = 0u;
    eh->e_phnum = 0u;
    eh->e_shentsize = sizeof(elf64_shdr_t);
    eh->e_shnum = shnum;
    eh->e_shstrndx = shstrndx;
}

static int emit_object(const char* out_path) {
    uint32_t sh_count = 1u;
    uint32_t symtab_index;
    uint32_t strtab_index;
    uint32_t rela_text_index = 0u;
    uint32_t rela_data_index = 0u;
    uint32_t rela_rodata_index = 0u;
    uint32_t shstrtab_index;
    uint32_t sym_count;
    uint64_t off;
    uint64_t shoff;
    uint64_t file_size;
    uint8_t* file_buf;

    g_shstrtab_size = 1u;
    g_shstrtab[0] = '\0';
    for (uint32_t i = 0u; i < MYAS_MAX_OUT_SECTIONS; i++) {
        g_out_sections[i].sh_index = i;
        g_out_sections[i].data = (const uint8_t*)0;
        g_out_shdrs[i].sh_name = 0u;
        g_out_shdrs[i].sh_type = 0u;
        g_out_shdrs[i].sh_flags = 0u;
        g_out_shdrs[i].sh_addr = 0u;
        g_out_shdrs[i].sh_offset = 0u;
        g_out_shdrs[i].sh_size = 0u;
        g_out_shdrs[i].sh_link = 0u;
        g_out_shdrs[i].sh_info = 0u;
        g_out_shdrs[i].sh_addralign = 0u;
        g_out_shdrs[i].sh_entsize = 0u;
    }

    g_sec_to_sh[MYAS_SEC_TEXT] = add_out_section(sh_count++, ".text", ELF_SH_TYPE_PROGBITS, ELF_SH_FLAGS_ALLOC | ELF_SH_FLAGS_EXECINSTR, 16u, 0u, g_text, g_sections[MYAS_SEC_TEXT].size);
    g_sec_to_sh[MYAS_SEC_DATA] = add_out_section(sh_count++, ".data", ELF_SH_TYPE_PROGBITS, ELF_SH_FLAGS_ALLOC | ELF_SH_FLAGS_WRITE, 8u, 0u, g_data, g_sections[MYAS_SEC_DATA].size);
    g_sec_to_sh[MYAS_SEC_RODATA] = add_out_section(sh_count++, ".rodata", ELF_SH_TYPE_PROGBITS, ELF_SH_FLAGS_ALLOC, 8u, 0u, g_rodata, g_sections[MYAS_SEC_RODATA].size);
    g_sec_to_sh[MYAS_SEC_BSS] = add_out_section(sh_count++, ".bss", ELF_SH_TYPE_NOBITS, ELF_SH_FLAGS_ALLOC | ELF_SH_FLAGS_WRITE, 16u, 0u, (const uint8_t*)0, g_sections[MYAS_SEC_BSS].bss_size);

    sym_count = build_symbol_table();
    if (sym_count == 0u) {
        return -1;
    }
    g_rela_counts[MYAS_SEC_TEXT] = build_rela_table(MYAS_SEC_TEXT, g_out_relas);
    g_rela_counts[MYAS_SEC_DATA] = build_rela_table(MYAS_SEC_DATA, g_out_relas + g_rela_counts[MYAS_SEC_TEXT]);
    g_rela_counts[MYAS_SEC_RODATA] = build_rela_table(MYAS_SEC_RODATA, g_out_relas + g_rela_counts[MYAS_SEC_TEXT] + g_rela_counts[MYAS_SEC_DATA]);

    symtab_index = add_out_section(sh_count++, ".symtab", ELF_SH_TYPE_SYMTAB, 0u, 8u, sizeof(elf64_sym_t), (const uint8_t*)g_out_syms, (uint64_t)sym_count * sizeof(elf64_sym_t));
    strtab_index = add_out_section(sh_count++, ".strtab", ELF_SH_TYPE_STRTAB, 0u, 1u, 0u, (const uint8_t*)g_strtab, g_strtab_size);
    g_out_shdrs[symtab_index].sh_link = strtab_index;
    g_out_shdrs[symtab_index].sh_info = 1u;
    for (uint32_t i = 0u; i < g_symbol_count; i++) {
        if (symbol_bind(&g_symbols[i]) == ELF_ST_BIND_GLOBAL && g_symbols[i].elf_index < g_out_shdrs[symtab_index].sh_info) {
            g_out_shdrs[symtab_index].sh_info = g_symbols[i].elf_index;
        }
    }
    if (g_out_shdrs[symtab_index].sh_info == 1u && g_symbol_count > 0u) {
        g_out_shdrs[symtab_index].sh_info = sym_count;
    }

    if (g_rela_counts[MYAS_SEC_TEXT] > 0u) {
        rela_text_index = add_out_section(sh_count++, ".rela.text", ELF_SH_TYPE_RELA, 0u, 8u, sizeof(elf64_rela_t), (const uint8_t*)g_out_relas, (uint64_t)g_rela_counts[MYAS_SEC_TEXT] * sizeof(elf64_rela_t));
        g_out_shdrs[rela_text_index].sh_link = symtab_index;
        g_out_shdrs[rela_text_index].sh_info = g_sec_to_sh[MYAS_SEC_TEXT];
    }
    if (g_rela_counts[MYAS_SEC_DATA] > 0u) {
        rela_data_index = add_out_section(sh_count++, ".rela.data", ELF_SH_TYPE_RELA, 0u, 8u, sizeof(elf64_rela_t), (const uint8_t*)(g_out_relas + g_rela_counts[MYAS_SEC_TEXT]), (uint64_t)g_rela_counts[MYAS_SEC_DATA] * sizeof(elf64_rela_t));
        g_out_shdrs[rela_data_index].sh_link = symtab_index;
        g_out_shdrs[rela_data_index].sh_info = g_sec_to_sh[MYAS_SEC_DATA];
    }
    if (g_rela_counts[MYAS_SEC_RODATA] > 0u) {
        rela_rodata_index = add_out_section(sh_count++, ".rela.rodata", ELF_SH_TYPE_RELA, 0u, 8u, sizeof(elf64_rela_t), (const uint8_t*)(g_out_relas + g_rela_counts[MYAS_SEC_TEXT] + g_rela_counts[MYAS_SEC_DATA]), (uint64_t)g_rela_counts[MYAS_SEC_RODATA] * sizeof(elf64_rela_t));
        g_out_shdrs[rela_rodata_index].sh_link = symtab_index;
        g_out_shdrs[rela_rodata_index].sh_info = g_sec_to_sh[MYAS_SEC_RODATA];
    }
    (void)rela_text_index;
    (void)rela_data_index;
    (void)rela_rodata_index;

    shstrtab_index = add_out_section(sh_count++, ".shstrtab", ELF_SH_TYPE_STRTAB, 0u, 1u, 0u, (const uint8_t*)g_shstrtab, g_shstrtab_size);

    off = sizeof(elf64_ehdr_t);
    for (uint32_t i = 1u; i < sh_count; i++) {
        uint64_t align = g_out_shdrs[i].sh_addralign ? g_out_shdrs[i].sh_addralign : 1u;
        off = align_up_u64(off, align);
        g_out_shdrs[i].sh_offset = off;
        if (g_out_shdrs[i].sh_type != ELF_SH_TYPE_NOBITS) {
            off += g_out_shdrs[i].sh_size;
        }
        if (off > MYAS_MAX_OUTPUT_SIZE) {
            return -1;
        }
    }
    shoff = align_up_u64(off, 8u);
    file_size = shoff + (uint64_t)sh_count * sizeof(elf64_shdr_t);
    if (file_size > MYAS_MAX_OUTPUT_SIZE) {
        return -1;
    }

    file_buf = (uint8_t*)myas_calloc(file_size, 1u);
    if (!file_buf) {
        return -1;
    }
    fill_ehdr(file_buf, shoff, (uint16_t)sh_count, (uint16_t)shstrtab_index);
    for (uint32_t i = 1u; i < sh_count; i++) {
        if (g_out_shdrs[i].sh_type != ELF_SH_TYPE_NOBITS && g_out_shdrs[i].sh_size > 0u && g_out_sections[i].data) {
            copy_bytes(file_buf + g_out_shdrs[i].sh_offset, g_out_sections[i].data, g_out_shdrs[i].sh_size);
        }
    }
    copy_bytes(file_buf + shoff, (const uint8_t*)g_out_shdrs, (uint64_t)sh_count * sizeof(elf64_shdr_t));
    if (write_file_all(out_path, file_buf, (uint32_t)file_size) != 0) {
        mya_puts("myas: cannot write ");
        mya_putln(out_path);
        myas_free(file_buf);
        return -1;
    }
    myas_free(file_buf);
    mya_puts("myas: wrote ");
    mya_putln(out_path);
    return 0;
}

static void usage(void) {
    mya_putln("usage: myas [-o OUT.o] INPUT.asm");
}

int program_main(int argc, char** argv) {
    const char* in_path = (const char*)0;
    const char* out_path = "a.o";
    uint8_t* source = (uint8_t*)0;
    uint8_t* pp_source = (uint8_t*)0;
    uint32_t source_size = 0u;
    uint32_t pp_source_size = 0u;

    if (argc < 2) {
        usage();
        return 1;
    }
    for (int i = 1; i < argc; i++) {
        if (str_eq(argv[i], "-o")) {
            if (i + 1 >= argc) {
                usage();
                return 1;
            }
            i++;
            out_path = argv[i];
            continue;
        }
        if (!in_path) {
            in_path = argv[i];
            continue;
        }
        usage();
        return 1;
    }
    if (!in_path) {
        usage();
        return 1;
    }
    if (read_file_all(in_path, &source, &source_size) != 0) {
        mya_puts("myas: cannot read ");
        mya_putln(in_path);
        return 1;
    }
    if (preprocess_source(source, source_size, &pp_source, &pp_source_size) != 0) {
        mya_putln("myas: preprocess failed");
        myas_free(source);
        return 1;
    }
    myas_free(source);
    if (parse_source(pp_source, pp_source_size) != 0) {
        myas_free(pp_source);
        return 1;
    }
    myas_free(pp_source);
    if (emit_object(out_path) != 0) {
        return 1;
    }
    return 0;
}
