#include "../lib/myaos.h"
#include <stdint.h>

#define WINRUN_MAX_FILE (64u * 1024u * 1024u)
#define WINRUN_CMDLINE_MAX 2048u
#define WINRUN_PATH_MAX MYAOS_PATH_MAX
#define WINRUN_MS_ABI __attribute__((ms_abi))
#define WINRUN_INVALID_HANDLE ((void*)(uintptr_t)~0ull)
#define WINRUN_STD_INPUT ((void*)(uintptr_t)1u)
#define WINRUN_STD_OUTPUT ((void*)(uintptr_t)2u)
#define WINRUN_STD_ERROR ((void*)(uintptr_t)3u)
#define WINRUN_FILE_HANDLE_BASE 0x1000u
#define WINRUN_THREAD_HANDLE_BASE 0x20000000u
#define WINRUN_PROCESS_HANDLE_BASE 0x40000000u
#define WINRUN_TLS_SLOTS 64u
#define WINRUN_ALLOC_MAGIC 0x57414c4cu
#define WINRUN_MAX_OVERRIDES 8u
#define WINRUN_MAX_MODULES 32u
#define WINRUN_MAX_FORWARD_DEPTH 16u
#define WINRUN_MAX_PROCESS_HANDLES 32u
#define WINRUN_MAX_CHILD_ARGS 64u
#define WINRUN_CHILD_CMDLINE_MAX 4096u
#define WINRUN_MAX_ENV 64u
#define WINRUN_ENV_NAME_MAX 96u
#define WINRUN_ENV_VALUE_MAX 512u
#define WINRUN_MAX_CHILD_LAUNCH_ARGS (WINRUN_MAX_CHILD_ARGS + WINRUN_MAX_ENV + 8u)

typedef struct {
    char name[24];
    uint32_t major;
    uint32_t minor;
    uint32_t build;
    uint16_t service_pack_major;
    uint8_t server;
} win_profile_t;

static const win_profile_t g_profiles[] = {
    {"vista-sp2", 6u, 0u, 6002u, 2u, 0u},
    {"7-sp1", 6u, 1u, 7601u, 1u, 0u},
    {"8", 6u, 2u, 9200u, 0u, 0u},
    {"8.1", 6u, 3u, 9600u, 0u, 0u},
    {"10", 10u, 0u, 19045u, 0u, 0u},
    {"11", 10u, 0u, 26100u, 0u, 0u},
    {"server-2008-sp2", 6u, 0u, 6002u, 2u, 1u},
    {"server-2008r2-sp1", 6u, 1u, 7601u, 1u, 1u},
    {"server-2012", 6u, 2u, 9200u, 0u, 1u},
    {"server-2012r2", 6u, 3u, 9600u, 0u, 1u},
    {"server-2016", 10u, 0u, 14393u, 0u, 1u},
    {"server-2019", 10u, 0u, 17763u, 0u, 1u},
    {"server-2022", 10u, 0u, 20348u, 0u, 1u},
    {"server-2025", 10u, 0u, 26100u, 0u, 1u},
};

typedef struct __attribute__((packed)) {
    uint32_t virtual_address;
    uint32_t size;
} pe_data_dir_t;

typedef struct __attribute__((packed)) {
    uint8_t name[8];
    uint32_t virtual_size;
    uint32_t virtual_address;
    uint32_t raw_size;
    uint32_t raw_offset;
    uint32_t reloc_offset;
    uint32_t line_offset;
    uint16_t reloc_count;
    uint16_t line_count;
    uint32_t characteristics;
} pe_section_t;

typedef struct __attribute__((packed)) {
    uint32_t original_first_thunk;
    uint32_t timestamp;
    uint32_t forwarder_chain;
    uint32_t name;
    uint32_t first_thunk;
} pe_import_desc_t;

typedef struct __attribute__((packed)) {
    uint32_t characteristics;
    uint32_t timestamp;
    uint16_t major_version;
    uint16_t minor_version;
    uint32_t name;
    uint32_t ordinal_base;
    uint32_t function_count;
    uint32_t name_count;
    uint32_t functions;
    uint32_t names;
    uint32_t name_ordinals;
} pe_export_dir_t;

typedef struct __attribute__((packed)) {
    uint32_t attributes;
    uint32_t name;
    uint32_t module_handle;
    uint32_t import_address_table;
    uint32_t import_name_table;
    uint32_t bound_import_table;
    uint32_t unload_import_table;
    uint32_t timestamp;
} pe_delay_import_desc_t;

typedef struct __attribute__((packed)) {
    uint32_t virtual_address;
    uint32_t size_of_block;
} pe_reloc_block_t;

typedef struct {
    uint8_t* file;
    uint32_t file_size;
    uint8_t* image;
    uint32_t image_size;
    uint64_t preferred_base;
    uint32_t entry_rva;
    pe_data_dir_t exports;
    pe_data_dir_t imports;
    pe_data_dir_t relocs;
    pe_data_dir_t tls;
    pe_data_dir_t delay_imports;
    uint16_t subsystem_major;
    uint16_t subsystem_minor;
    uint32_t section_table;
    uint16_t section_count;
    uint32_t headers_size;
    uint8_t is_dll;
} pe_image_t;

typedef struct {
    char name[WINRUN_PATH_MAX];
    char path[WINRUN_PATH_MAX];
    pe_image_t pe;
    uint32_t references;
    uint8_t state;
} win_module_t;

typedef struct {
    char name[WINRUN_PATH_MAX];
    char path[WINRUN_PATH_MAX];
} win_dll_override_t;

typedef struct {
    int32_t pid;
    int32_t exit_code;
    uint8_t state;
    uint8_t process_closed;
    uint8_t thread_closed;
} win_process_handle_t;

typedef struct {
    char name[WINRUN_ENV_NAME_MAX];
    char value[WINRUN_ENV_VALUE_MAX];
    uint8_t used;
} win_env_entry_t;

typedef struct {
    int argc;
    char** argv;
    char command_line[WINRUN_CMDLINE_MAX];
    uint16_t command_line_w[WINRUN_CMDLINE_MAX];
    uint32_t last_error;
    uint8_t* image_base;
    const win_profile_t* profile;
    uint8_t profile_auto;
    uint8_t trace;
    char application_dir[WINRUN_PATH_MAX];
    win_dll_override_t overrides[WINRUN_MAX_OVERRIDES];
    uint32_t override_count;
} win_runtime_t;

typedef struct {
    uint32_t magic;
    uint32_t reserved;
    uint64_t size;
} win_alloc_header_t;

static win_runtime_t g_win;
static uint8_t* g_teb;
static uint8_t* g_peb;
static int g_errno;
static int g_fmode;
static int g_commode;
static char* g_acmdln;
static char** g_initenv;
static uint64_t g_fake_iob[96];
static void* g_tls_slots[WINRUN_TLS_SLOTS];
static uint64_t g_tls_used;
static win_module_t g_modules[WINRUN_MAX_MODULES];
static pe_image_t* g_main_pe;
static win_process_handle_t g_process_handles[WINRUN_MAX_PROCESS_HANDLES];
static win_env_entry_t g_environment[WINRUN_MAX_ENV];
static char g_env_strings[WINRUN_MAX_ENV][WINRUN_ENV_NAME_MAX + WINRUN_ENV_VALUE_MAX + 2u];
static char* g_env_argv[WINRUN_MAX_ENV + 1u];
static char g_current_directory[WINRUN_PATH_MAX];

static void* load_module_by_name(const char* name, uint8_t add_reference);
static void* module_handle_by_name(const char* name);
static void* resolve_module_symbol(void* module, const char* name, uint16_t ordinal, uint8_t by_ordinal, uint32_t depth);
static void* resolve_dll_symbol(const char* dll, const char* name, uint16_t ordinal, uint8_t by_ordinal, uint32_t depth);

typedef uint32_t (WINRUN_MS_ABI *win_thread_entry_t)(void*);

typedef struct {
    win_thread_entry_t entry;
    void* parameter;
    uint8_t* stack;
    uint64_t stack_size;
    uint8_t teb[0x1000];
    void* tls_slots[WINRUN_TLS_SLOTS];
} win_thread_context_t;

static void mem_zero(void* dst, uint64_t size) {
    uint8_t* p = (uint8_t*)dst;
    for (uint64_t i = 0u; i < size; i++) p[i] = 0u;
}

static void mem_copy(void* dst, const void* src, uint64_t size) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (uint64_t i = 0u; i < size; i++) d[i] = s[i];
}

static void mem_move(void* dst, const void* src, uint64_t size) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    if (d <= s || d >= s + size) {
        mem_copy(dst, src, size);
        return;
    }
    while (size) {
        size--;
        d[size] = s[size];
    }
}

static uint64_t str_len(const char* s) {
    uint64_t n = 0u;
    while (s && s[n]) n++;
    return n;
}

static int str_eq_ci(const char* a, const char* b) {
    uint64_t i = 0u;
    if (!a || !b) return 0;
    while (a[i] && b[i]) {
        char ac = a[i];
        char bc = b[i];
        if (ac >= 'A' && ac <= 'Z') ac = (char)(ac + ('a' - 'A'));
        if (bc >= 'A' && bc <= 'Z') bc = (char)(bc + ('a' - 'A'));
        if (ac != bc) return 0;
        i++;
    }
    return a[i] == b[i];
}

static int str_eq(const char* a, const char* b) {
    uint32_t i = 0u;
    if (!a || !b) return 0;
    while (a[i] && a[i] == b[i]) i++;
    return a[i] == b[i];
}

static int str_starts_ci(const char* s, const char* prefix) {
    uint64_t i = 0u;
    if (!s || !prefix) return 0;
    while (prefix[i]) {
        char a = s[i], b = prefix[i];
        if (a >= 'A' && a <= 'Z') a = (char)(a + ('a' - 'A'));
        if (b >= 'A' && b <= 'Z') b = (char)(b + ('a' - 'A'));
        if (!s[i] || a != b) return 0;
        i++;
    }
    return 1;
}

static int str_ends_ci(const char* s, const char* suffix) {
    uint64_t sl = str_len(s), tl = str_len(suffix);
    return sl >= tl && str_eq_ci(s + sl - tl, suffix);
}

static void str_copy(char* dst, const char* src, uint64_t cap) {
    uint64_t i = 0u;
    if (!dst || cap == 0u) return;
    while (src && src[i] && i + 1u < cap) { dst[i] = src[i]; i++; }
    dst[i] = '\0';
}

static int image_string_ok(const pe_image_t* pe, uint32_t rva) {
    if (!pe || rva >= pe->image_size) return 0;
    for (uint32_t i = rva; i < pe->image_size; i++) if (pe->image[i] == 0u) return 1;
    return 0;
}

static const char* path_basename(const char* path) {
    const char* base = path;
    if (!path) return "";
    for (uint32_t i = 0u; path[i]; i++) if (path[i] == '/' || path[i] == '\\') base = path + i + 1u;
    return base;
}

static void path_dirname(const char* path, char* out, uint32_t cap) {
    uint32_t last = 0u;
    uint32_t length = 0u;
    while (path && path[length]) {
        if (path[length] == '/' || path[length] == '\\') last = length;
        length++;
    }
    if (!path || !last) { str_copy(out, "/", cap); return; }
    if (last + 1u > cap) last = cap - 1u;
    mem_copy(out, path, last);
    out[last] = '\0';
}

static int path_join(char* out, uint32_t cap, const char* dir, const char* name) {
    uint32_t p = 0u;
    if (!out || !cap || !dir || !name) return -1;
    while (*dir && p + 1u < cap) out[p++] = *dir++;
    if (p && out[p - 1u] != '/' && p + 1u < cap) out[p++] = '/';
    while (*name && p + 1u < cap) out[p++] = *name++;
    out[p] = '\0';
    return *name ? -1 : 0;
}

static int windows_path_to_native(const char* input, char* out, uint32_t cap) {
    uint32_t p = 0u;
    uint32_t i = 0u;
    const char* prefix = 0;
    if (!input || !input[0] || !out || cap == 0u) return -1;
    if (input[1] == ':') {
        char drive = input[0];
        if (drive >= 'a' && drive <= 'z') drive = (char)(drive - ('a' - 'A'));
        if (drive == 'C') prefix = "/var/winrun/drive_c";
        else if (drive == 'Z') prefix = "";
        else return -1;
        i = 2u;
        while (input[i] == '/' || input[i] == '\\') i++;
        while (prefix && *prefix && p + 1u < cap) out[p++] = *prefix++;
        if (p == 0u || out[p - 1u] != '/') {
            if (p + 1u >= cap) return -1;
            out[p++] = '/';
        }
    }
    while (input[i] && p + 1u < cap) {
        out[p++] = input[i] == '\\' ? '/' : input[i];
        i++;
    }
    out[p] = '\0';
    return input[i] ? -1 : 0;
}

static int native_path_to_windows(const char* input, char* out, uint32_t cap) {
    const char* source = input;
    const char* prefix = "Z:";
    uint32_t p = 0u;
    if (!input || !out || cap < 4u) return -1;
    if (str_starts_ci(input, "/var/winrun/drive_c")) {
        source = input + str_len("/var/winrun/drive_c");
        prefix = "C:";
    }
    while (*prefix && p + 1u < cap) out[p++] = *prefix++;
    if (*source != '/' && *source != '\\' && p + 1u < cap) out[p++] = '\\';
    while (*source && p + 1u < cap) {
        out[p++] = *source == '/' ? '\\' : *source;
        source++;
    }
    out[p] = '\0';
    return *source ? -1 : 0;
}

static void normalize_dll_name(const char* input, char* out, uint32_t cap) {
    const char* base = path_basename(input);
    uint32_t p = 0u;
    while (base[p] && p + 1u < cap) {
        char c = base[p];
        if (c >= 'A' && c <= 'Z') c = (char)(c + ('a' - 'A'));
        out[p++] = c;
    }
    out[p] = '\0';
    if (!str_ends_ci(out, ".dll") && p + 4u < cap) {
        out[p++] = '.'; out[p++] = 'd'; out[p++] = 'l'; out[p++] = 'l'; out[p] = '\0';
    }
}

static const char g_builtin_modules[][40] = {
    "kernel32.dll", "kernelbase.dll", "ntdll.dll", "version.dll", "bcrypt.dll",
    "advapi32.dll", "msvcrt.dll", "ucrtbase.dll", "vcruntime140.dll", "vcruntime140_1.dll"
};

static const char* canonical_builtin_name(const char* name) {
    char normalized[WINRUN_PATH_MAX];
    normalize_dll_name(name, normalized, sizeof(normalized));
    if (str_starts_ci(normalized, "api-ms-win-crt-")) return "ucrtbase.dll";
    if (str_starts_ci(normalized, "api-ms-win-") || str_starts_ci(normalized, "ext-ms-win-")) return "kernelbase.dll";
    for (uint32_t i = 0u; i < sizeof(g_builtin_modules) / sizeof(g_builtin_modules[0]); i++) {
        if (str_eq_ci(normalized, g_builtin_modules[i])) return g_builtin_modules[i];
    }
    return 0;
}

static void* builtin_handle(const char* name) {
    const char* canonical = canonical_builtin_name(name);
    if (!canonical) return 0;
    for (uint32_t i = 0u; i < sizeof(g_builtin_modules) / sizeof(g_builtin_modules[0]); i++) {
        if (str_eq_ci(canonical, g_builtin_modules[i])) return (void*)(uintptr_t)&g_builtin_modules[i][0];
    }
    return 0;
}

static const char* builtin_name_from_handle(void* handle) {
    for (uint32_t i = 0u; i < sizeof(g_builtin_modules) / sizeof(g_builtin_modules[0]); i++) {
        if (handle == (void*)(uintptr_t)&g_builtin_modules[i][0]) return g_builtin_modules[i];
    }
    return 0;
}

static const win_profile_t* profile_by_name(const char* name) {
    for (uint32_t i = 0u; i < sizeof(g_profiles) / sizeof(g_profiles[0]); i++) {
        if (str_eq_ci(name, g_profiles[i].name)) return &g_profiles[i];
    }
    return 0;
}

static const win_profile_t* profile_from_subsystem(uint16_t major, uint16_t minor) {
    if (major == 6u && minor == 0u) return profile_by_name("vista-sp2");
    if (major == 6u && minor == 1u) return profile_by_name("7-sp1");
    if (major == 6u && minor == 2u) return profile_by_name("8");
    if (major == 6u && minor == 3u) return profile_by_name("8.1");
    if (major >= 10u) return profile_by_name("10");
    return profile_by_name("11");
}

static void ensure_prefix(void) {
    static const char* dirs[] = {
        "/var", "/var/winrun", "/var/winrun/drive_c", "/var/winrun/system32",
        "/var/winrun/syswow64", "/var/winrun/sxs", "/var/winrun/registry",
        "/var/winrun/trust", "/var/winrun/crash"
    };
    for (uint32_t i = 0u; i < sizeof(dirs) / sizeof(dirs[0]); i++) (void)mya_fs_mkdir(dirs[i]);
}

static void out_text(const char* s) {
    if (s) mya_puts(s);
}

static void out_u64(uint64_t value, uint32_t base, uint8_t is_signed) {
    char buf[32];
    uint32_t pos = sizeof(buf);
    uint64_t v = value;
    uint8_t neg = 0u;
    if (is_signed && (int64_t)value < 0) { neg = 1u; v = (uint64_t)(-(int64_t)value); }
    buf[--pos] = '\0';
    do {
        uint32_t d = (uint32_t)(v % base);
        buf[--pos] = (char)(d < 10u ? '0' + d : 'a' + d - 10u);
        v /= base;
    } while (v && pos > 1u);
    if (neg) buf[--pos] = '-';
    out_text(buf + pos);
}

static int range_ok(uint32_t off, uint32_t size, uint32_t limit) {
    return off <= limit && size <= limit - off;
}

static int file_readable(const char* path) {
    int32_t fd = -1;
    if (!path || mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) return 0;
    (void)mya_posix_close(fd);
    return 1;
}

static int resolve_exe(const char* input, char* out, uint32_t cap) {
    static const char dirs[][16] = {"", "/boot/assets/", "/assets/", "/", "/bin/"};
    char candidate[WINRUN_PATH_MAX];
    if (!input || !input[0]) return -1;
    for (uint32_t d = 0u; d < sizeof(dirs) / sizeof(dirs[0]); d++) {
        uint32_t p = 0u;
        if (d != 0u && input[0] == '/') break;
        while (dirs[d][p] && p + 1u < sizeof(candidate)) { candidate[p] = dirs[d][p]; p++; }
        for (uint32_t i = 0u; input[i] && p + 1u < sizeof(candidate); i++) candidate[p++] = input[i];
        candidate[p] = '\0';
        if (file_readable(candidate)) { str_copy(out, candidate, cap); return 0; }
        if (!str_ends_ci(candidate, ".exe") && p + 4u < sizeof(candidate)) {
            candidate[p++] = '.'; candidate[p++] = 'e'; candidate[p++] = 'x'; candidate[p++] = 'e'; candidate[p] = '\0';
            if (file_readable(candidate)) { str_copy(out, candidate, cap); return 0; }
        }
    }
    return -1;
}

static void build_command_line(int argc, char** argv) {
    uint32_t p = 0u;
    for (int a = 0; a < argc && p + 1u < sizeof(g_win.command_line); a++) {
        uint8_t quote = 0u;
        if (a) g_win.command_line[p++] = ' ';
        for (uint32_t i = 0u; argv[a] && argv[a][i]; i++) if (argv[a][i] == ' ' || argv[a][i] == '\t') quote = 1u;
        if (quote && p + 1u < sizeof(g_win.command_line)) g_win.command_line[p++] = '"';
        for (uint32_t i = 0u; argv[a] && argv[a][i] && p + 1u < sizeof(g_win.command_line); i++) g_win.command_line[p++] = argv[a][i];
        if (quote && p + 1u < sizeof(g_win.command_line)) g_win.command_line[p++] = '"';
    }
    g_win.command_line[p] = '\0';
    for (uint32_t i = 0u; i <= p; i++) g_win.command_line_w[i] = (uint8_t)g_win.command_line[i];
    g_acmdln = g_win.command_line;
}

static int load_file(const char* path, pe_image_t* pe) {
    myaos_posix_stat_t st;
    int32_t fd = -1;
    uint32_t total = 0u;
    if (mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd) != 0 || fd < 0) return -1;
    if (mya_posix_fstat(fd, &st) != 0 || st.size < 0x100u || st.size > WINRUN_MAX_FILE) { (void)mya_posix_close(fd); return -1; }
    pe->file_size = (uint32_t)st.size;
    pe->file = (uint8_t*)mya_mem_map(pe->file_size, MYAOS_MEM_MAP_WRITABLE);
    if (!pe->file) { (void)mya_posix_close(fd); return -1; }
    while (total < pe->file_size) {
        uint32_t got = 0u;
        if (mya_posix_read(fd, pe->file + total, pe->file_size - total, &got) != 0 || got == 0u) { (void)mya_posix_close(fd); return -1; }
        total += got;
    }
    (void)mya_posix_close(fd);
    return 0;
}

static void* fd_to_handle(int32_t fd) { return (void*)(uintptr_t)(WINRUN_FILE_HANDLE_BASE + (uint32_t)fd); }
static int32_t handle_to_fd(void* h) {
    uintptr_t v = (uintptr_t)h;
    if (h == WINRUN_STD_INPUT) return 0;
    if (h == WINRUN_STD_OUTPUT) return 1;
    if (h == WINRUN_STD_ERROR) return 2;
    return v >= WINRUN_FILE_HANDLE_BASE && v < WINRUN_THREAD_HANDLE_BASE ? (int32_t)(v - WINRUN_FILE_HANDLE_BASE) : -1;
}

static uint8_t* win_current_teb(void) {
    uint8_t* teb;
    if (!g_teb) return 0;
    __asm__ __volatile__("movq %%gs:0x30, %0" : "=r"(teb));
    return teb ? teb : g_teb;
}

static int32_t handle_to_tid(void* h) {
    uintptr_t value = (uintptr_t)h;
    if (value < WINRUN_THREAD_HANDLE_BASE || value > WINRUN_THREAD_HANDLE_BASE + 0x0fffffffu) return -1;
    return (int32_t)(value - WINRUN_THREAD_HANDLE_BASE);
}

static win_process_handle_t* handle_to_process(void* handle, uint8_t* is_thread_handle) {
    uintptr_t value = (uintptr_t)handle;
    uint32_t encoded;
    uint32_t slot;
    if (value < WINRUN_PROCESS_HANDLE_BASE) return 0;
    encoded = (uint32_t)(value - WINRUN_PROCESS_HANDLE_BASE);
    slot = encoded >> 1u;
    if (slot >= WINRUN_MAX_PROCESS_HANDLES || !g_process_handles[slot].state) return 0;
    if (is_thread_handle) *is_thread_handle = (uint8_t)(encoded & 1u);
    return &g_process_handles[slot];
}

static void* process_handle_value(uint32_t slot, uint8_t thread_handle) {
    return (void*)(uintptr_t)(WINRUN_PROCESS_HANDLE_BASE + slot * 2u + thread_handle);
}

static void* WINRUN_MS_ABI w_GetStdHandle(int32_t n) {
    if (n == -10) return WINRUN_STD_INPUT;
    if (n == -11) return WINRUN_STD_OUTPUT;
    if (n == -12) return WINRUN_STD_ERROR;
    return WINRUN_INVALID_HANDLE;
}

static int WINRUN_MS_ABI w_WriteFile(void* h, const void* data, uint32_t len, uint32_t* done, void* ov) {
    uint32_t n = 0u; int32_t fd = handle_to_fd(h); (void)ov;
    if ((fd == 1 || fd == 2) && data) {
        const char* p = (const char*)data;
        for (uint32_t off = 0u; off < len;) {
            char chunk[257];
            uint32_t part = len - off;
            if (part > 256u) part = 256u;
            mem_copy(chunk, p + off, part);
            chunk[part] = '\0';
            mya_puts(chunk);
            off += part;
        }
        if (done) *done = len;
        return 1;
    }
    if (fd < 0 || mya_posix_write(fd, data, len, &n) != 0) { g_win.last_error = 6u; if (done) *done = 0u; return 0; }
    if (done) *done = n; return 1;
}

static int WINRUN_MS_ABI w_ReadFile(void* h, void* data, uint32_t len, uint32_t* done, void* ov) {
    uint32_t n = 0u; int32_t fd = handle_to_fd(h); (void)ov;
    if (fd < 0 || mya_posix_read(fd, data, len, &n) != 0) { g_win.last_error = 6u; if (done) *done = 0u; return 0; }
    if (done) *done = n; return 1;
}

static void WINRUN_MS_ABI w_ExitProcess(uint32_t code) { mya_proc_exit((int32_t)code); }
static uint32_t WINRUN_MS_ABI w_GetLastError(void) { uint8_t* teb = win_current_teb(); return teb ? *(uint32_t*)(void*)(teb + 0x68u) : g_win.last_error; }
static void WINRUN_MS_ABI w_SetLastError(uint32_t e) { uint8_t* teb = win_current_teb(); g_win.last_error = e; if (teb) *(uint32_t*)(void*)(teb + 0x68u) = e; }
static char* WINRUN_MS_ABI w_GetCommandLineA(void) { return g_win.command_line; }
static uint16_t* WINRUN_MS_ABI w_GetCommandLineW(void) { return g_win.command_line_w; }
static void* WINRUN_MS_ABI w_GetModuleHandleA(const char* name) { return name ? module_handle_by_name(name) : g_win.image_base; }
static void* WINRUN_MS_ABI w_GetModuleHandleW(const uint16_t* name) {
    char narrow[WINRUN_PATH_MAX]; uint32_t i = 0u;
    if (!name) return g_win.image_base;
    while (name[i] && i + 1u < sizeof(narrow)) { narrow[i] = name[i] < 128u ? (char)name[i] : '?'; i++; }
    narrow[i] = '\0';
    return module_handle_by_name(narrow);
}
static void* WINRUN_MS_ABI w_GetProcessHeap(void) { return (void*)(uintptr_t)0x48454150u; }

static void* win_alloc(uint64_t size, uint8_t zero) {
    uint64_t total;
    win_alloc_header_t* header;
    if (size > UINT64_MAX - sizeof(*header)) return 0;
    total = sizeof(*header) + (size ? size : 1u);
    header = (win_alloc_header_t*)mya_mem_map(total, MYAOS_MEM_MAP_WRITABLE);
    if (!header) return 0;
    header->magic = WINRUN_ALLOC_MAGIC;
    header->reserved = 0u;
    header->size = size;
    if (zero && size) mem_zero(header + 1, size);
    return header + 1;
}

static win_alloc_header_t* win_alloc_header(void* ptr) {
    win_alloc_header_t* header;
    if (!ptr) return 0;
    header = ((win_alloc_header_t*)ptr) - 1;
    return header->magic == WINRUN_ALLOC_MAGIC ? header : 0;
}

static int win_free(void* ptr) {
    win_alloc_header_t* header;
    if (!ptr) return 1;
    header = win_alloc_header(ptr);
    if (!header) return 0;
    header->magic = 0u;
    return mya_mem_unmap(header) == 0;
}

static void* WINRUN_MS_ABI w_HeapAlloc(void* heap, uint32_t flags, uint64_t size) {
    (void)heap;
    return win_alloc(size, (flags & 8u) ? 1u : 0u);
}
static int WINRUN_MS_ABI w_HeapFree(void* heap, uint32_t flags, void* p) { (void)heap; (void)flags; return win_free(p); }
static void* WINRUN_MS_ABI w_HeapReAlloc(void* heap, uint32_t flags, void* old, uint64_t size) {
    win_alloc_header_t* header = win_alloc_header(old);
    void* next;
    uint64_t copy;
    (void)heap;
    if (!old) return w_HeapAlloc(heap, flags, size);
    if (!header) return 0;
    next = win_alloc(size, (flags & 8u) ? 1u : 0u);
    if (!next) return 0;
    copy = header->size < size ? header->size : size;
    mem_copy(next, old, copy);
    (void)win_free(old);
    return next;
}
static uint64_t WINRUN_MS_ABI w_HeapSize(void* heap, uint32_t flags, const void* ptr) {
    win_alloc_header_t* header = win_alloc_header((void*)ptr);
    (void)heap; (void)flags;
    return header ? header->size : UINT64_MAX;
}

static uint32_t win_protection(uint32_t protect) {
    switch (protect & 0xffu) {
        case 0x02u: return MYAOS_MEM_PROT_READ;
        case 0x04u: return MYAOS_MEM_PROT_READ | MYAOS_MEM_PROT_WRITE;
        case 0x10u: return MYAOS_MEM_PROT_READ | MYAOS_MEM_PROT_EXEC;
        case 0x20u: return MYAOS_MEM_PROT_READ | MYAOS_MEM_PROT_EXEC;
        case 0x40u: return MYAOS_MEM_PROT_READ | MYAOS_MEM_PROT_WRITE | MYAOS_MEM_PROT_EXEC;
        default: return 0u;
    }
}

static uint32_t windows_protection(uint32_t protection) {
    if ((protection & MYAOS_MEM_PROT_EXEC) != 0u) {
        return (protection & MYAOS_MEM_PROT_WRITE) ? 0x40u : 0x20u;
    }
    return (protection & MYAOS_MEM_PROT_WRITE) ? 0x04u : 0x02u;
}

static void* WINRUN_MS_ABI w_VirtualAlloc(void* addr, uint64_t size, uint32_t type, uint32_t protect) {
    myaos_mem_map_ex_t request;
    uint32_t protection = win_protection(protect);
    (void)type;
    if (!size || !protection) { w_SetLastError(87u); return 0; }
    mem_zero(&request, sizeof(request));
    request.size = sizeof(request);
    request.version = MYAOS_MEM_STRUCT_VERSION;
    request.address = (uint64_t)(uintptr_t)addr;
    request.length = size;
    request.protection = protection;
    request.flags = addr ? MYAOS_MEM_MAP_EX_FIXED : 0u;
    addr = mya_mem_map_ex(&request);
    if (!addr) w_SetLastError(487u);
    return addr;
}
static int WINRUN_MS_ABI w_VirtualFree(void* addr, uint64_t size, uint32_t type) { (void)size; (void)type; return mya_mem_unmap(addr) == 0; }
static int WINRUN_MS_ABI w_VirtualProtect(void* addr, uint64_t size, uint32_t prot, uint32_t* old) {
    uint32_t old_native = 0u;
    uint32_t protection = win_protection(prot);
    if (!protection || mya_mem_protect(addr, size, protection, &old_native) != 0) {
        w_SetLastError(487u);
        return 0;
    }
    if (old) *old = windows_protection(old_native);
    return 1;
}
static uint64_t WINRUN_MS_ABI w_VirtualQuery(const void* addr, void* info, uint64_t size) {
    myaos_mem_query_t query;
    uint64_t* q = (uint64_t*)info;
    if (!addr || !info || size < 48u) return 0u;
    mem_zero(&query, sizeof(query)); query.size = sizeof(query); query.version = MYAOS_MEM_STRUCT_VERSION;
    if (mya_mem_query(addr, &query) != 0) return 0u;
    mem_zero(info, 48u); q[0] = query.base; q[1] = query.base; q[3] = query.length;
    ((uint32_t*)info)[4] = query.state == MYAOS_MEM_STATE_FREE ? 0u : windows_protection(query.protection);
    ((uint32_t*)info)[8] = query.state == MYAOS_MEM_STATE_FREE ? 0x10000u : 0x1000u;
    ((uint32_t*)info)[9] = query.state == MYAOS_MEM_STATE_FREE ? 0u : windows_protection(query.protection);
    ((uint32_t*)info)[10] = 0x20000u;
    return 48u;
}
static uint64_t WINRUN_MS_ABI w_GetTickCount64(void) { uint32_t hz = mya_time_freq(); return hz ? mya_time_ticks() * 1000u / hz : 0u; }
static uint32_t WINRUN_MS_ABI w_GetTickCount(void) { return (uint32_t)w_GetTickCount64(); }
static void WINRUN_MS_ABI w_Sleep(uint32_t ms) { uint32_t hz = mya_time_freq(); mya_proc_sleep(hz ? ((uint64_t)ms * hz + 999u) / 1000u : 1u); }
static int WINRUN_MS_ABI w_WaitOnAddress(volatile void* address, void* compare, uint64_t size, uint32_t timeout_ms) {
    uint32_t hz = mya_time_freq();
    uint64_t ticks = timeout_ms == 0xffffffffu ? UINT64_MAX :
        (timeout_ms && hz ? ((uint64_t)timeout_ms * hz + 999u) / 1000u : 0u);
    int rc = mya_wait_address(address, compare, (uint32_t)size, ticks);
    if (g_win.trace) { out_text("winrun: WaitOnAddress rc="); out_u64((uint64_t)(int64_t)rc, 10u, 1u); out_text("\n"); }
    if (rc == 0) return 1;
    w_SetLastError(1460u);
    return 0;
}
static void WINRUN_MS_ABI w_WakeByAddressSingle(void* address) {
    int rc = mya_wake_address(address, 1u);
    if (g_win.trace) { out_text("winrun: WakeByAddressSingle woke="); out_u64((uint64_t)(int64_t)rc, 10u, 1u); out_text("\n"); }
}
static void WINRUN_MS_ABI w_WakeByAddressAll(void* address) { (void)mya_wake_address(address, 0xffffffffu); }
static int WINRUN_MS_ABI w_QueryPerformanceCounter(int64_t* v) { if (!v) return 0; *v = (int64_t)mya_time_ticks(); return 1; }
static int WINRUN_MS_ABI w_QueryPerformanceFrequency(int64_t* v) { if (!v) return 0; *v = (int64_t)mya_time_freq(); return 1; }
static uint32_t WINRUN_MS_ABI w_GetCurrentProcessId(void) { return (uint32_t)mya_proc_getpid(); }
static void* WINRUN_MS_ABI w_GetCurrentProcess(void) { return (void*)(uintptr_t)~0ull; }
static uint32_t WINRUN_MS_ABI w_GetCurrentThreadId(void) { return (uint32_t)mya_proc_getpid(); }
static int WINRUN_MS_ABI w_CloseHandle(void* h) {
    int32_t fd;
    uint8_t thread_alias = 0u;
    win_process_handle_t* process = handle_to_process(h, &thread_alias);
    if (process) {
        if (thread_alias) process->thread_closed = 1u; else process->process_closed = 1u;
        if (process->process_closed && process->thread_closed && process->state == 2u) mem_zero(process, sizeof(*process));
        return 1;
    }
    if (handle_to_tid(h) >= 0) return 1;
    fd = handle_to_fd(h);
    return fd >= 0 && (fd <= 2 || mya_posix_close(fd) == 0);
}
static int WINRUN_MS_ABI w_IsDebuggerPresent(void) { return 0; }
static void* WINRUN_MS_ABI w_SetUnhandledExceptionFilter(void* fn) { (void)fn; return 0; }
static void WINRUN_MS_ABI w_GetStartupInfoA(void* info) { if (info) { mem_zero(info, 104u); *(uint32_t*)info = 104u; } }
static void WINRUN_MS_ABI w_GetStartupInfoW(void* info) { w_GetStartupInfoA(info); }
static uint32_t WINRUN_MS_ABI w_GetVersion(void) {
    const win_profile_t* p = g_win.profile;
    if (!p) return 0u;
    return (p->major & 0xffu) | ((p->minor & 0xffu) << 8u) | ((p->build & 0xffffu) << 16u);
}
static int fill_version_info(void* info, uint8_t wide) {
    uint32_t size;
    const win_profile_t* p = g_win.profile;
    if (!info || !p) return 0;
    size = *(uint32_t*)info;
    if ((!wide && size < 148u) || (wide && size < 276u)) { w_SetLastError(87u); return 0; }
    *(uint32_t*)((uint8_t*)info + 4u) = p->major;
    *(uint32_t*)((uint8_t*)info + 8u) = p->minor;
    *(uint32_t*)((uint8_t*)info + 12u) = p->build;
    *(uint32_t*)((uint8_t*)info + 16u) = 2u;
    if ((!wide && size >= 156u) || (wide && size >= 284u)) {
        uint32_t tail = wide ? 276u : 148u;
        *(uint16_t*)((uint8_t*)info + tail) = p->service_pack_major;
        *(uint16_t*)((uint8_t*)info + tail + 2u) = 0u;
        *(uint16_t*)((uint8_t*)info + tail + 4u) = 0u;
        *((uint8_t*)info + tail + 6u) = p->server ? 3u : 1u;
        *((uint8_t*)info + tail + 7u) = 0u;
    }
    return 1;
}
static int WINRUN_MS_ABI w_GetVersionExA(void* info) { return fill_version_info(info, 0u); }
static int WINRUN_MS_ABI w_GetVersionExW(void* info) { return fill_version_info(info, 1u); }
static int32_t WINRUN_MS_ABI w_RtlGetVersion(void* info) { return fill_version_info(info, 1u) ? 0 : (int32_t)0xc000000du; }
static int WINRUN_MS_ABI w_GetProductInfo(uint32_t major, uint32_t minor, uint32_t sp_major, uint32_t sp_minor, uint32_t* product) {
    (void)major; (void)minor; (void)sp_major; (void)sp_minor;
    if (!product || !g_win.profile) return 0;
    *product = g_win.profile->server ? 0x08u : 0x30u;
    return 1;
}
typedef struct {
    void* debug_info;
    volatile int32_t lock_count;
    int32_t recursion_count;
    void* owning_thread;
    void* lock_semaphore;
    uintptr_t spin_count;
} win_critical_section_t;

static void WINRUN_MS_ABI w_InitializeCriticalSection(void* ptr) {
    win_critical_section_t* cs = (win_critical_section_t*)ptr;
    if (!cs) return;
    mem_zero(cs, sizeof(*cs));
    cs->lock_count = -1;
}
static void WINRUN_MS_ABI w_DeleteCriticalSection(void* ptr) { (void)ptr; }
static void WINRUN_MS_ABI w_EnterCriticalSection(void* ptr) {
    win_critical_section_t* cs = (win_critical_section_t*)ptr;
    void* tid = (void*)(uintptr_t)w_GetCurrentThreadId();
    if (!cs) return;
    if (cs->owning_thread == tid) { cs->recursion_count++; return; }
    while (!__sync_bool_compare_and_swap(&cs->lock_count, -1, 0)) mya_proc_yield();
    cs->owning_thread = tid;
    cs->recursion_count = 1;
}
static int WINRUN_MS_ABI w_TryEnterCriticalSection(void* ptr) {
    win_critical_section_t* cs = (win_critical_section_t*)ptr;
    void* tid = (void*)(uintptr_t)w_GetCurrentThreadId();
    if (!cs) return 0;
    if (cs->owning_thread == tid) { cs->recursion_count++; return 1; }
    if (!__sync_bool_compare_and_swap(&cs->lock_count, -1, 0)) return 0;
    cs->owning_thread = tid; cs->recursion_count = 1; return 1;
}
static void WINRUN_MS_ABI w_LeaveCriticalSection(void* ptr) {
    win_critical_section_t* cs = (win_critical_section_t*)ptr;
    if (!cs || cs->owning_thread != (void*)(uintptr_t)w_GetCurrentThreadId()) return;
    if (--cs->recursion_count != 0) return;
    cs->owning_thread = 0;
    __atomic_store_n(&cs->lock_count, -1, __ATOMIC_RELEASE);
}
static int WINRUN_MS_ABI w_InitializeCriticalSectionAndSpinCount(void* p, uint32_t n) {
    w_InitializeCriticalSection(p); if (p) ((win_critical_section_t*)p)->spin_count = n; return p ? 1 : 0;
}
static void** win_current_tls_slots(void) {
    uint8_t* teb = win_current_teb();
    void** slots = teb ? *(void***)(void*)(teb + 0x58u) : 0;
    return slots ? slots : g_tls_slots;
}
static uint32_t WINRUN_MS_ABI w_TlsAlloc(void) {
    void** slots = win_current_tls_slots();
    for (uint32_t i = 0u; i < WINRUN_TLS_SLOTS; i++) {
        uint64_t bit = 1ull << i;
        if ((g_tls_used & bit) == 0u) { g_tls_used |= bit; slots[i] = 0; return i; }
    }
    w_SetLastError(8u); return 0xffffffffu;
}
static int WINRUN_MS_ABI w_TlsFree(uint32_t i) {
    if (i >= WINRUN_TLS_SLOTS || (g_tls_used & (1ull << i)) == 0u) { w_SetLastError(87u); return 0; }
    g_tls_used &= ~(1ull << i); win_current_tls_slots()[i] = 0; return 1;
}
static void* WINRUN_MS_ABI w_TlsGetValue(uint32_t i) {
    if (i >= WINRUN_TLS_SLOTS || (g_tls_used & (1ull << i)) == 0u) { w_SetLastError(87u); return 0; }
    w_SetLastError(0u); return win_current_tls_slots()[i];
}
static int WINRUN_MS_ABI w_TlsSetValue(uint32_t i, void* v) {
    if (i >= WINRUN_TLS_SLOTS || (g_tls_used & (1ull << i)) == 0u) { w_SetLastError(87u); return 0; }
    win_current_tls_slots()[i] = v; return 1;
}

static void win_init_teb(uint8_t* teb, void** tls_slots, uint8_t* stack, uint64_t stack_size, uint32_t tid) {
    uint32_t process_id = g_teb ? *(uint32_t*)(void*)(g_teb + 0x40u) : (uint32_t)mya_proc_getpid();
    mem_zero(teb, 0x1000u);
    *(uint64_t*)(void*)(teb + 0x08u) = (uint64_t)(uintptr_t)(stack ? stack + stack_size : teb + 0x1000u);
    *(uint64_t*)(void*)(teb + 0x10u) = (uint64_t)(uintptr_t)(stack ? stack : teb);
    *(uint64_t*)(void*)(teb + 0x30u) = (uint64_t)(uintptr_t)teb;
    *(uint64_t*)(void*)(teb + 0x40u) = process_id;
    *(uint64_t*)(void*)(teb + 0x48u) = tid;
    *(uint64_t*)(void*)(teb + 0x58u) = (uint64_t)(uintptr_t)tls_slots;
    *(uint64_t*)(void*)(teb + 0x60u) = (uint64_t)(uintptr_t)g_peb;
}

static void win_thread_bootstrap(void* argument) {
    win_thread_context_t* context = (win_thread_context_t*)argument;
    uint32_t result = 0u;
    if (!context || mya_thread_set_gs(context->teb) != 0) mya_proc_exit(-1);
    *(uint64_t*)(void*)(context->teb + 0x48u) = (uint64_t)(uint32_t)mya_proc_getpid();
    if (g_win.trace) out_text("winrun: thread attach\n");
    if (context->entry) result = context->entry(context->parameter);
    if (g_win.trace) out_text("winrun: thread detach\n");
    mya_proc_exit((int32_t)result);
}

static void* WINRUN_MS_ABI w_CreateThread(void* security, uint64_t stack_size, win_thread_entry_t entry, void* parameter, uint32_t flags, uint32_t* out_tid) {
    win_thread_context_t* context;
    int32_t tid = -1;
    (void)security;
    if (!entry || flags != 0u) { w_SetLastError(87u); return 0; }
    if (stack_size == 0u) stack_size = 64u * 1024u;
    if (stack_size < 16u * 1024u) stack_size = 16u * 1024u;
    context = (win_thread_context_t*)win_alloc(sizeof(*context), 1u);
    if (!context) { w_SetLastError(8u); return 0; }
    context->stack = (uint8_t*)mya_mem_map(stack_size, MYAOS_MEM_MAP_WRITABLE);
    if (!context->stack) { (void)win_free(context); w_SetLastError(8u); return 0; }
    context->entry = entry;
    context->parameter = parameter;
    context->stack_size = stack_size;
    win_init_teb(context->teb, context->tls_slots, context->stack, stack_size, 0u);
    if (mya_thread_create(win_thread_bootstrap, context, context->stack + stack_size, &tid) != 0 || tid < 0) {
        (void)mya_mem_unmap(context->stack);
        (void)win_free(context);
        w_SetLastError(8u);
        return 0;
    }
    if (out_tid) *out_tid = (uint32_t)tid;
    return (void*)(uintptr_t)(WINRUN_THREAD_HANDLE_BASE + (uint32_t)tid);
}

static void WINRUN_MS_ABI w_ExitThread(uint32_t code) { mya_proc_exit((int32_t)code); }

static void refresh_crt_environment(void) {
    uint32_t count = 0u;
    for (uint32_t i = 0u; i < WINRUN_MAX_ENV; i++) {
        uint32_t p = 0u;
        if (!g_environment[i].used) continue;
        while (g_environment[i].name[p] && p + 1u < sizeof(g_env_strings[i])) {
            g_env_strings[i][p] = g_environment[i].name[p]; p++;
        }
        if (p + 1u < sizeof(g_env_strings[i])) g_env_strings[i][p++] = '=';
        for (uint32_t v = 0u; g_environment[i].value[v] && p + 1u < sizeof(g_env_strings[i]); v++) {
            g_env_strings[i][p++] = g_environment[i].value[v];
        }
        g_env_strings[i][p] = '\0';
        g_env_argv[count++] = g_env_strings[i];
    }
    g_env_argv[count] = 0;
    g_initenv = g_env_argv;
}

static int environment_find(const char* name) {
    for (uint32_t i = 0u; i < WINRUN_MAX_ENV; i++) {
        if (g_environment[i].used && str_eq_ci(g_environment[i].name, name)) return (int)i;
    }
    return -1;
}

static int environment_set(const char* name, const char* value) {
    int slot;
    if (!name || !name[0] || str_len(name) >= WINRUN_ENV_NAME_MAX) return -1;
    for (uint32_t i = 0u; name[i]; i++) if (name[i] == '=') return -1;
    slot = environment_find(name);
    if (!value) {
        if (slot >= 0) mem_zero(&g_environment[slot], sizeof(g_environment[slot]));
        refresh_crt_environment();
        return 0;
    }
    if (str_len(value) >= WINRUN_ENV_VALUE_MAX) return -1;
    if (slot < 0) {
        for (uint32_t i = 0u; i < WINRUN_MAX_ENV; i++) if (!g_environment[i].used) { slot = (int)i; break; }
    }
    if (slot < 0) return -1;
    g_environment[slot].used = 1u;
    str_copy(g_environment[slot].name, name, sizeof(g_environment[slot].name));
    str_copy(g_environment[slot].value, value, sizeof(g_environment[slot].value));
    refresh_crt_environment();
    return 0;
}

static void initialize_windows_environment_store(void) {
    char native_cwd[WINRUN_PATH_MAX];
    mem_zero(g_environment, sizeof(g_environment));
    (void)environment_set("SystemRoot", "C:\\Windows");
    (void)environment_set("WINDIR", "C:\\Windows");
    (void)environment_set("TEMP", "C:\\Temp");
    (void)environment_set("TMP", "C:\\Temp");
    (void)environment_set("PATH", "C:\\Windows\\System32;C:\\Windows");
    (void)environment_set("PATHEXT", ".COM;.EXE;.BAT;.CMD");
    if (mya_fs_getcwd(native_cwd, sizeof(native_cwd)) != 0 || native_path_to_windows(native_cwd, g_current_directory, sizeof(g_current_directory)) != 0) {
        str_copy(g_current_directory, "Z:\\", sizeof(g_current_directory));
    }
}

static uint32_t WINRUN_MS_ABI w_GetEnvironmentVariableA(const char* name, char* buffer, uint32_t size) {
    int slot = environment_find(name);
    uint32_t length;
    if (slot < 0) { w_SetLastError(203u); return 0u; }
    length = (uint32_t)str_len(g_environment[slot].value);
    if (!buffer || size <= length) { if (buffer && size) buffer[0] = '\0'; return length + 1u; }
    str_copy(buffer, g_environment[slot].value, size);
    return length;
}

static uint32_t WINRUN_MS_ABI w_GetEnvironmentVariableW(const uint16_t* name, uint16_t* buffer, uint32_t size) {
    char name_a[WINRUN_ENV_NAME_MAX];
    int slot;
    uint32_t i = 0u, length;
    if (!name) { w_SetLastError(87u); return 0u; }
    while (name[i] && i + 1u < sizeof(name_a)) { name_a[i] = name[i] < 128u ? (char)name[i] : '?'; i++; }
    name_a[i] = '\0';
    slot = environment_find(name_a);
    if (slot < 0) { w_SetLastError(203u); return 0u; }
    length = (uint32_t)str_len(g_environment[slot].value);
    if (!buffer || size <= length) { if (buffer && size) buffer[0] = 0u; return length + 1u; }
    for (i = 0u; i <= length; i++) buffer[i] = (uint8_t)g_environment[slot].value[i];
    return length;
}

static int WINRUN_MS_ABI w_SetEnvironmentVariableA(const char* name, const char* value) {
    if (environment_set(name, value) != 0) { w_SetLastError(87u); return 0; }
    return 1;
}

static int WINRUN_MS_ABI w_SetEnvironmentVariableW(const uint16_t* name, const uint16_t* value) {
    char name_a[WINRUN_ENV_NAME_MAX];
    char value_a[WINRUN_ENV_VALUE_MAX];
    uint32_t i = 0u;
    if (!name) { w_SetLastError(87u); return 0; }
    while (name[i] && i + 1u < sizeof(name_a)) { name_a[i] = name[i] < 128u ? (char)name[i] : '?'; i++; }
    name_a[i] = '\0'; i = 0u;
    if (value) {
        while (value[i] && i + 1u < sizeof(value_a)) { value_a[i] = value[i] < 128u ? (char)value[i] : '?'; i++; }
        value_a[i] = '\0';
    }
    return w_SetEnvironmentVariableA(name_a, value ? value_a : 0);
}

static char* WINRUN_MS_ABI w_GetEnvironmentStringsA(void) {
    uint64_t total = 1u;
    char* block;
    uint64_t p = 0u;
    for (uint32_t i = 0u; i < WINRUN_MAX_ENV; i++) if (g_environment[i].used) total += str_len(g_environment[i].name) + str_len(g_environment[i].value) + 2u;
    block = (char*)win_alloc(total, 1u);
    if (!block) return 0;
    for (uint32_t i = 0u; i < WINRUN_MAX_ENV; i++) {
        if (!g_environment[i].used) continue;
        uint64_t n = str_len(g_environment[i].name), v = str_len(g_environment[i].value);
        mem_copy(block + p, g_environment[i].name, n); p += n; block[p++] = '=';
        mem_copy(block + p, g_environment[i].value, v); p += v; block[p++] = '\0';
    }
    block[p] = '\0';
    return block;
}

static uint16_t* WINRUN_MS_ABI w_GetEnvironmentStringsW(void) {
    uint64_t characters = 1u;
    uint16_t* block;
    uint64_t p = 0u;
    for (uint32_t i = 0u; i < WINRUN_MAX_ENV; i++) if (g_environment[i].used) characters += str_len(g_environment[i].name) + str_len(g_environment[i].value) + 2u;
    block = (uint16_t*)win_alloc(characters * 2u, 1u);
    if (!block) return 0;
    for (uint32_t i = 0u; i < WINRUN_MAX_ENV; i++) {
        if (!g_environment[i].used) continue;
        for (uint32_t n = 0u; g_environment[i].name[n]; n++) block[p++] = (uint8_t)g_environment[i].name[n];
        block[p++] = '=';
        for (uint32_t v = 0u; g_environment[i].value[v]; v++) block[p++] = (uint8_t)g_environment[i].value[v];
        block[p++] = 0u;
    }
    block[p] = 0u;
    return block;
}

static int WINRUN_MS_ABI w_FreeEnvironmentStringsA(char* block) { return win_free(block); }
static int WINRUN_MS_ABI w_FreeEnvironmentStringsW(uint16_t* block) { return win_free(block); }

static uint32_t WINRUN_MS_ABI w_ExpandEnvironmentStringsA(const char* source, char* destination, uint32_t size) {
    uint32_t required = 1u;
    uint32_t written = 0u;
    if (!source) { w_SetLastError(87u); return 0u; }
    for (uint32_t i = 0u; source[i];) {
        const char* text = source + i;
        uint32_t length = 1u;
        char name[WINRUN_ENV_NAME_MAX];
        if (source[i] == '%') {
            uint32_t end = i + 1u;
            while (source[end] && source[end] != '%') end++;
            if (source[end] == '%' && end - i - 1u < sizeof(name)) {
                mem_copy(name, source + i + 1u, end - i - 1u); name[end - i - 1u] = '\0';
                int slot = environment_find(name);
                if (slot >= 0) { text = g_environment[slot].value; length = (uint32_t)str_len(text); i = end + 1u; }
                else { length = end - i + 1u; i = end + 1u; }
            } else i++;
        } else i++;
        required += length;
        for (uint32_t n = 0u; n < length; n++) if (destination && written + 1u < size) destination[written++] = text[n];
    }
    if (destination && size) destination[written < size ? written : size - 1u] = '\0';
    return required;
}

static uint32_t WINRUN_MS_ABI w_ExpandEnvironmentStringsW(const uint16_t* source, uint16_t* destination, uint32_t size) {
    char source_a[WINRUN_CHILD_CMDLINE_MAX];
    char* expanded;
    uint32_t i = 0u;
    uint32_t required;
    if (!source) { w_SetLastError(87u); return 0u; }
    while (source[i] && i + 1u < sizeof(source_a)) { source_a[i] = source[i] < 128u ? (char)source[i] : '?'; i++; }
    source_a[i] = '\0';
    required = w_ExpandEnvironmentStringsA(source_a, 0, 0u);
    if (!required) return 0u;
    expanded = (char*)win_alloc(required, 0u);
    if (!expanded) { w_SetLastError(8u); return 0u; }
    (void)w_ExpandEnvironmentStringsA(source_a, expanded, required);
    if (destination && size) {
        uint32_t copy = required < size ? required : size;
        for (i = 0u; i < copy; i++) destination[i] = (uint8_t)expanded[i];
        if (copy == size) destination[size - 1u] = 0u;
    }
    (void)win_free(expanded);
    return required;
}

static uint32_t WINRUN_MS_ABI w_GetCurrentDirectoryA(uint32_t size, char* buffer) {
    uint32_t length = (uint32_t)str_len(g_current_directory);
    if (!buffer || size <= length) return length + 1u;
    str_copy(buffer, g_current_directory, size);
    return length;
}

static uint32_t WINRUN_MS_ABI w_GetCurrentDirectoryW(uint32_t size, uint16_t* buffer) {
    uint32_t length = (uint32_t)str_len(g_current_directory);
    if (!buffer || size <= length) return length + 1u;
    for (uint32_t i = 0u; i <= length; i++) buffer[i] = (uint8_t)g_current_directory[i];
    return length;
}

static int WINRUN_MS_ABI w_SetCurrentDirectoryA(const char* path) {
    char native[WINRUN_PATH_MAX];
    char actual[WINRUN_PATH_MAX];
    if (windows_path_to_native(path, native, sizeof(native)) != 0 || mya_fs_chdir(native) != 0 ||
        mya_fs_getcwd(actual, sizeof(actual)) != 0 || native_path_to_windows(actual, g_current_directory, sizeof(g_current_directory)) != 0) {
        w_SetLastError(3u); return 0;
    }
    return 1;
}

static int WINRUN_MS_ABI w_SetCurrentDirectoryW(const uint16_t* path) {
    char path_a[WINRUN_PATH_MAX]; uint32_t i = 0u;
    if (!path) { w_SetLastError(87u); return 0; }
    while (path[i] && i + 1u < sizeof(path_a)) { path_a[i] = path[i] < 128u ? (char)path[i] : '?'; i++; }
    path_a[i] = '\0'; return w_SetCurrentDirectoryA(path_a);
}

static int parse_windows_command_line(const char* line, char* storage, uint32_t storage_size, char** argv, uint32_t argv_cap) {
    uint32_t argc = 0u;
    uint32_t out = 0u;
    uint32_t pos = 0u;
    if (!line) return 0;
    while (line[pos]) {
        uint8_t quoted = 0u;
        while (line[pos] == ' ' || line[pos] == '\t') pos++;
        if (!line[pos]) break;
        if (argc >= argv_cap || out + 1u >= storage_size) return -1;
        argv[argc++] = storage + out;
        while (line[pos]) {
            uint32_t slashes = 0u;
            if (!quoted && (line[pos] == ' ' || line[pos] == '\t')) break;
            while (line[pos] == '\\') { slashes++; pos++; }
            if (line[pos] == '"') {
                for (uint32_t i = 0u; i < slashes / 2u; i++) {
                    if (out + 1u >= storage_size) return -1;
                    storage[out++] = '\\';
                }
                if (slashes & 1u) {
                    if (out + 1u >= storage_size) return -1;
                    storage[out++] = '"';
                } else {
                    quoted = !quoted;
                }
                pos++;
                continue;
            }
            while (slashes--) {
                if (out + 1u >= storage_size) return -1;
                storage[out++] = '\\';
            }
            if (!line[pos] || (!quoted && (line[pos] == ' ' || line[pos] == '\t'))) break;
            if (out + 1u >= storage_size) return -1;
            storage[out++] = line[pos++];
        }
        storage[out++] = '\0';
        while (line[pos] == ' ' || line[pos] == '\t') pos++;
    }
    return (int)argc;
}

static int create_windows_process(const char* application, const char* command_line, uint32_t creation_flags, const char* current_directory, void* process_info) {
    char storage[WINRUN_CHILD_CMDLINE_MAX];
    char* parsed[WINRUN_MAX_CHILD_ARGS];
    const char* child_argv[WINRUN_MAX_CHILD_LAUNCH_ARGS];
    char environment_options[WINRUN_MAX_ENV][WINRUN_ENV_NAME_MAX + WINRUN_ENV_VALUE_MAX + 8u];
    char profile_option[48];
    char directory_option[WINRUN_PATH_MAX + 8u];
    const char* executable;
    int parsed_count;
    uint32_t first_argument;
    uint32_t child_argc = 0u;
    uint32_t slot;
    uint32_t p = 0u;
    int32_t pid = -1;
    int spawn_rc;
    uint8_t* info = (uint8_t*)process_info;
    if (!process_info || (!application && !command_line) || (creation_flags & ~(0x00000400u | 0x08000000u)) != 0u) {
        w_SetLastError(87u); return 0;
    }
    parsed_count = parse_windows_command_line(command_line, storage, sizeof(storage), parsed, WINRUN_MAX_CHILD_ARGS);
    if (parsed_count < 0 || (!application && parsed_count == 0)) { w_SetLastError(87u); return 0; }
    executable = application ? application : parsed[0];
    first_argument = parsed_count > 0 ? 1u : 0u;
    for (slot = 0u; slot < WINRUN_MAX_PROCESS_HANDLES; slot++) if (!g_process_handles[slot].state) break;
    if (slot == WINRUN_MAX_PROCESS_HANDLES) { w_SetLastError(8u); return 0; }
    str_copy(profile_option, "--winver=", sizeof(profile_option));
    p = (uint32_t)str_len(profile_option);
    str_copy(profile_option + p, g_win.profile ? g_win.profile->name : "11", sizeof(profile_option) - p);
    child_argv[child_argc++] = "/bin/winrun.elf";
    child_argv[child_argc++] = profile_option;
    if (g_win.trace) child_argv[child_argc++] = "--trace=loader";
    str_copy(directory_option, "--cwd=", sizeof(directory_option));
    str_copy(directory_option + 6u, current_directory ? current_directory : g_current_directory, sizeof(directory_option) - 6u);
    child_argv[child_argc++] = directory_option;
    for (uint32_t i = 0u; i < WINRUN_MAX_ENV; i++) {
        uint32_t e = 0u;
        if (!g_environment[i].used) continue;
        str_copy(environment_options[i], "--env=", sizeof(environment_options[i])); e = 6u;
        str_copy(environment_options[i] + e, g_environment[i].name, sizeof(environment_options[i]) - e); e += (uint32_t)str_len(g_environment[i].name);
        if (e + 1u >= sizeof(environment_options[i])) { w_SetLastError(87u); return 0; }
        environment_options[i][e++] = '=';
        str_copy(environment_options[i] + e, g_environment[i].value, sizeof(environment_options[i]) - e);
        if (child_argc >= WINRUN_MAX_CHILD_LAUNCH_ARGS) { w_SetLastError(87u); return 0; }
        child_argv[child_argc++] = environment_options[i];
    }
    child_argv[child_argc++] = executable;
    for (uint32_t i = first_argument; i < (uint32_t)parsed_count; i++) {
        if (child_argc >= sizeof(child_argv) / sizeof(child_argv[0])) { w_SetLastError(87u); return 0; }
        child_argv[child_argc++] = parsed[i];
    }
    child_argv[child_argc] = 0;
    if (g_win.trace) { out_text("winrun: CreateProcess image="); out_text(executable); out_text(" args="); out_u64((uint64_t)parsed_count, 10u, 0u); out_text("\n"); }
    spawn_rc = mya_proc_spawn("/bin/winrun.elf", (int)child_argc, child_argv, 0u, &pid);
    if (spawn_rc != 0 || pid <= 0) {
        if (g_win.trace) { out_text("winrun: CreateProcess spawn rc="); out_u64((uint64_t)(int64_t)spawn_rc, 10u, 1u); out_text(" pid="); out_u64((uint64_t)(int64_t)pid, 10u, 1u); out_text("\n"); }
        w_SetLastError(2u); return 0;
    }
    mem_zero(&g_process_handles[slot], sizeof(g_process_handles[slot]));
    g_process_handles[slot].pid = pid;
    g_process_handles[slot].state = 1u;
    if (g_win.trace) { out_text("winrun: CreateProcess pid="); out_u64((uint64_t)(uint32_t)pid, 10u, 0u); out_text("\n"); }
    mem_zero(info, 24u);
    *(void**)(void*)(info + 0u) = process_handle_value(slot, 0u);
    *(void**)(void*)(info + 8u) = process_handle_value(slot, 1u);
    *(uint32_t*)(void*)(info + 16u) = (uint32_t)pid;
    *(uint32_t*)(void*)(info + 20u) = (uint32_t)pid;
    return 1;
}

static int WINRUN_MS_ABI w_CreateProcessA(
    const char* application, char* command_line, void* process_attributes, void* thread_attributes,
    int inherit_handles, uint32_t creation_flags, void* environment, const char* current_directory,
    void* startup_info, void* process_info
) {
    (void)process_attributes; (void)thread_attributes; (void)inherit_handles; (void)environment;
    (void)startup_info;
    return create_windows_process(application, command_line, creation_flags, current_directory, process_info);
}

static int WINRUN_MS_ABI w_CreateProcessW(
    const uint16_t* application, uint16_t* command_line, void* process_attributes, void* thread_attributes,
    int inherit_handles, uint32_t creation_flags, void* environment, const uint16_t* current_directory,
    void* startup_info, void* process_info
) {
    char application_a[WINRUN_PATH_MAX];
    char command_line_a[WINRUN_CHILD_CMDLINE_MAX];
    char current_directory_a[WINRUN_PATH_MAX];
    uint32_t i = 0u;
    (void)process_attributes; (void)thread_attributes; (void)inherit_handles; (void)environment;
    (void)startup_info;
    if (application) {
        while (application[i] && i + 1u < sizeof(application_a)) { application_a[i] = application[i] < 128u ? (char)application[i] : '?'; i++; }
        application_a[i] = '\0';
    }
    i = 0u;
    if (command_line) {
        while (command_line[i] && i + 1u < sizeof(command_line_a)) { command_line_a[i] = command_line[i] < 128u ? (char)command_line[i] : '?'; i++; }
        command_line_a[i] = '\0';
    }
    i = 0u;
    if (current_directory) {
        while (current_directory[i] && i + 1u < sizeof(current_directory_a)) { current_directory_a[i] = current_directory[i] < 128u ? (char)current_directory[i] : '?'; i++; }
        current_directory_a[i] = '\0';
    }
    return create_windows_process(application ? application_a : 0, command_line ? command_line_a : 0, creation_flags,
        current_directory ? current_directory_a : 0, process_info);
}

static int process_poll(win_process_handle_t* process) {
    int32_t exit_code = 0;
    int rc;
    if (!process) return -1;
    if (process->state == 2u) return 1;
    rc = mya_proc_wait_poll(process->pid, &exit_code);
    if (rc > 0) { process->exit_code = exit_code; process->state = 2u; }
    return rc;
}

static int WINRUN_MS_ABI w_GetExitCodeProcess(void* handle, uint32_t* out_code) {
    win_process_handle_t* process = handle_to_process(handle, 0);
    int rc;
    if (!process || !out_code) { w_SetLastError(6u); return 0; }
    rc = process_poll(process);
    if (rc < 0) { w_SetLastError(6u); return 0; }
    *out_code = process->state == 2u ? (uint32_t)process->exit_code : 259u;
    return 1;
}

static int WINRUN_MS_ABI w_TerminateProcess(void* handle, uint32_t exit_code) {
    win_process_handle_t* process = handle_to_process(handle, 0);
    if (!process || process->state != 1u || mya_proc_kill(process->pid, (int32_t)exit_code) != 0) {
        w_SetLastError(6u); return 0;
    }
    return 1;
}

static uint32_t WINRUN_MS_ABI w_GetProcessId(void* handle) {
    win_process_handle_t* process = handle_to_process(handle, 0);
    if (!process) { w_SetLastError(6u); return 0u; }
    return (uint32_t)process->pid;
}

static uint32_t WINRUN_MS_ABI w_WaitForSingleObject(void* handle, uint32_t timeout_ms) {
    int32_t tid = handle_to_tid(handle);
    win_process_handle_t* process = handle_to_process(handle, 0);
    int32_t exit_code = 0;
    int poll_rc;
    uint64_t start;
    uint64_t timeout_ticks;
    uint32_t hz;
    if (process) {
        if (process->state == 2u) return 0u;
        if (timeout_ms == 0xffffffffu) {
            if (mya_proc_wait(process->pid, &exit_code) != 0) { w_SetLastError(6u); return 0xffffffffu; }
            process->exit_code = exit_code; process->state = 2u; return 0u;
        }
        if (timeout_ms == 0u) {
            poll_rc = process_poll(process);
            return poll_rc > 0 ? 0u : (poll_rc == 0 ? 258u : 0xffffffffu);
        }
        hz = mya_time_freq();
        timeout_ticks = hz ? ((uint64_t)timeout_ms * hz + 999u) / 1000u : 1u;
        start = mya_time_ticks();
        do {
            poll_rc = process_poll(process);
            if (poll_rc > 0) return 0u;
            if (poll_rc < 0) { w_SetLastError(6u); return 0xffffffffu; }
            mya_proc_sleep(1u);
        } while (mya_time_ticks() - start < timeout_ticks);
        return 258u;
    }
    if (tid < 0) { w_SetLastError(6u); return 0xffffffffu; }
    if (timeout_ms == 0xffffffffu) return mya_thread_join(tid, &exit_code) == 0 ? 0u : 0xffffffffu;
    if (timeout_ms == 0u) {
        poll_rc = mya_thread_join_poll(tid, &exit_code);
        return poll_rc > 0 ? 0u : (poll_rc == 0 ? 258u : 0xffffffffu);
    }
    hz = mya_time_freq();
    timeout_ticks = hz ? ((uint64_t)timeout_ms * hz + 999u) / 1000u : 1u;
    start = mya_time_ticks();
    do {
        poll_rc = mya_thread_join_poll(tid, &exit_code);
        if (poll_rc > 0) return 0u;
        if (poll_rc < 0) { w_SetLastError(6u); return 0xffffffffu; }
        mya_proc_sleep(1u);
    } while (mya_time_ticks() - start < timeout_ticks);
    return 258u;
}

static void* WINRUN_MS_ABI w_CreateFileA(const char* path, uint32_t access, uint32_t share, void* sec, uint32_t create, uint32_t attrs, void* tmpl) {
    uint32_t flags = (access & 0x40000000u) ? MYAOS_POSIX_O_RDWR : MYAOS_POSIX_O_RDONLY;
    char native_path[WINRUN_PATH_MAX];
    int32_t fd = -1; (void)share; (void)sec; (void)attrs; (void)tmpl;
    if (windows_path_to_native(path, native_path, sizeof(native_path)) != 0) { w_SetLastError(3u); return WINRUN_INVALID_HANDLE; }
    if (create == 2u || create == 4u || create == 5u) flags |= MYAOS_POSIX_O_CREAT;
    if (create == 2u || create == 5u) flags |= MYAOS_POSIX_O_TRUNC;
    if (mya_posix_open(native_path, flags, &fd) != 0 || fd < 0) { w_SetLastError(2u); return WINRUN_INVALID_HANDLE; }
    return fd_to_handle(fd);
}

static uint32_t WINRUN_MS_ABI w_GetFileSize(void* h, uint32_t* high) {
    myaos_posix_stat_t st; int32_t fd = handle_to_fd(h);
    if (fd < 0 || mya_posix_fstat(fd, &st) != 0) return 0xffffffffu;
    if (high) *high = (uint32_t)(st.size >> 32); return (uint32_t)st.size;
}

static uint32_t WINRUN_MS_ABI w_SetFilePointer(void* h, int32_t low, int32_t* high, uint32_t method) {
    int64_t off = low; uint64_t result = 0u; int32_t fd = handle_to_fd(h);
    if (high) off |= (int64_t)(*high) << 32;
    if (fd < 0 || mya_posix_lseek(fd, off, method, &result) != 0) return 0xffffffffu;
    if (high) *high = (int32_t)(result >> 32); return (uint32_t)result;
}

static int WINRUN_MS_ABI w_DeleteFileA(const char* path) {
    char native_path[WINRUN_PATH_MAX];
    if (windows_path_to_native(path, native_path, sizeof(native_path)) != 0 || mya_fs_remove(native_path) != 0) {
        w_SetLastError(2u); return 0;
    }
    return 1;
}
static uint32_t WINRUN_MS_ABI w_GetACP(void) { return 65001u; }
static uint32_t WINRUN_MS_ABI w_GetOEMCP(void) { return 65001u; }
static int32_t WINRUN_MS_ABI w_BCryptGenRandom(void* algorithm, uint8_t* out, uint32_t size, uint32_t flags) {
    (void)algorithm;
    (void)flags;
    return (!out && size) || mya_random(out, size) != 0 ? (int32_t)0xc0000001u : 0;
}
static int WINRUN_MS_ABI w_RtlGenRandom(void* out, uint32_t size) {
    return (out || !size) && mya_random(out, size) == 0;
}
static int WINRUN_MS_ABI w_MultiByteToWideChar(uint32_t cp, uint32_t flags, const char* in, int in_len, uint16_t* out, int cap) {
    int n = 0; (void)cp; (void)flags; if (!in) return 0; if (in_len < 0) in_len = (int)str_len(in) + 1;
    while (n < in_len && n < cap) { if (out) out[n] = (uint8_t)in[n]; n++; } return out ? n : in_len;
}
static int WINRUN_MS_ABI w_WideCharToMultiByte(uint32_t cp, uint32_t flags, const uint16_t* in, int in_len, char* out, int cap, const char* def, int* used) {
    int n = 0; (void)cp; (void)flags; (void)def; if (used) *used = 0; if (!in) return 0;
    if (in_len < 0) { in_len = 1; while (in[in_len - 1]) in_len++; }
    while (n < in_len && n < cap) { if (out) out[n] = (char)(in[n] < 128u ? in[n] : '?'); n++; } return out ? n : in_len;
}

static void* WINRUN_MS_ABI c_malloc(uint64_t n) { return win_alloc(n, 0u); }
static void* WINRUN_MS_ABI c_calloc(uint64_t n, uint64_t s) {
    if (s && n > UINT64_MAX / s) return 0;
    return win_alloc(n * s, 1u);
}
static void* WINRUN_MS_ABI c_realloc(void* old, uint64_t n) { return w_HeapReAlloc(w_GetProcessHeap(), 0u, old, n); }
static void WINRUN_MS_ABI c_free(void* p) { (void)win_free(p); }
static void* WINRUN_MS_ABI c_memcpy(void* d, const void* s, uint64_t n) { mem_copy(d, s, n); return d; }
static void* WINRUN_MS_ABI c_memmove(void* d, const void* s, uint64_t n) { mem_move(d, s, n); return d; }
static void* WINRUN_MS_ABI c_memset(void* d, int c, uint64_t n) { uint8_t* p = d; for (uint64_t i = 0; i < n; i++) p[i] = (uint8_t)c; return d; }
static uint64_t WINRUN_MS_ABI c_strlen(const char* s) { return str_len(s); }
static int WINRUN_MS_ABI c_strcmp(const char* a, const char* b) { while (*a && *a == *b) { a++; b++; } return (uint8_t)*a - (uint8_t)*b; }
static int WINRUN_MS_ABI c_strncmp(const char* a, const char* b, uint64_t n) { while (n && *a && *a == *b) { a++; b++; n--; } return n ? (uint8_t)*a - (uint8_t)*b : 0; }
static uint64_t WINRUN_MS_ABI c_wcslen(const uint16_t* s) { uint64_t n = 0u; while (s && s[n]) n++; return n; }
static int WINRUN_MS_ABI c_puts(const char* s) { out_text(s); out_text("\n"); return 0; }
static int WINRUN_MS_ABI c_putchar(int c) { char x[2] = {(char)c, 0}; out_text(x); return c; }
static void WINRUN_MS_ABI c_exit(int code) { mya_proc_exit(code); }
static void WINRUN_MS_ABI c_abort(void) { mya_proc_exit(3); }
static int* WINRUN_MS_ABI c_errno(void) { return &g_errno; }
static int* WINRUN_MS_ABI c_p_argc(void) { return &g_win.argc; }
static char*** WINRUN_MS_ABI c_p_argv(void) { return &g_win.argv; }
static char*** WINRUN_MS_ABI c_p_initenv(void) { return &g_initenv; }
static void* WINRUN_MS_ABI c_iob(void) { return g_fake_iob; }
static void WINRUN_MS_ABI c_void_stub(void) {}
static int WINRUN_MS_ABI c_zero_stub(void) { return 0; }
static void* WINRUN_MS_ABI c_signal(int sig, void* fn) { (void)sig; return fn; }
static char* WINRUN_MS_ABI c_setlocale(int cat, const char* locale) { (void)cat; (void)locale; return "C"; }

static int WINRUN_MS_ABI c_getmainargs(int* argc, char*** argv, char*** env, int wildcard, void* info) {
    (void)wildcard; (void)info; if (argc) *argc = g_win.argc; if (argv) *argv = g_win.argv; if (env) *env = g_initenv; return 0;
}

static void WINRUN_MS_ABI c_initterm(void (**first)(void), void (**last)(void)) { while (first < last) { if (*first) (**first)(); first++; } }
static int WINRUN_MS_ABI c_initterm_e(int (**first)(void), int (**last)(void)) { while (first < last) { if (*first) { int r = (**first)(); if (r) return r; } first++; } return 0; }
static int WINRUN_MS_ABI c_write(int fd, const void* p, uint32_t n) { uint32_t done = 0u; return w_WriteFile(fd == 2 ? WINRUN_STD_ERROR : WINRUN_STD_OUTPUT, p, n, &done, 0) ? (int)done : -1; }
static int WINRUN_MS_ABI c_read(int fd, void* p, uint32_t n) { uint32_t done = 0u; return mya_posix_read(fd, p, n, &done) == 0 ? (int)done : -1; }
static int WINRUN_MS_ABI c_close(int fd) { return mya_posix_close(fd); }

static int WINRUN_MS_ABI c_fwrite(const void* p, uint64_t size, uint64_t count, void* stream) {
    uint32_t done = 0u; void* handle = stream == (void*)((uint8_t*)g_fake_iob + 64u) ? WINRUN_STD_ERROR : WINRUN_STD_OUTPUT;
    uint64_t total = size * count; if (total > 0xffffffffu) total = 0xffffffffu;
    if (!w_WriteFile(handle, p, (uint32_t)total, &done, 0)) return 0; return size ? (int)(done / size) : 0;
}
static int WINRUN_MS_ABI c_fputc(int ch, void* stream) { char c = (char)ch; return c_fwrite(&c, 1u, 1u, stream) == 1 ? ch : -1; }

typedef __builtin_ms_va_list ms_va_list;
static int WINRUN_MS_ABI c_printf(const char* fmt, ...) {
    ms_va_list ap; int count = 0; __builtin_ms_va_start(ap, fmt);
    while (fmt && *fmt) {
        if (*fmt != '%') { char c[2] = {*fmt++, 0}; out_text(c); count++; continue; }
        fmt++; if (*fmt == '%') { out_text("%"); fmt++; count++; continue; }
        while (*fmt == '-' || *fmt == '+' || *fmt == '0' || (*fmt >= '0' && *fmt <= '9') || *fmt == '.') fmt++;
        uint8_t wide = 0u; if (*fmt == 'l') { wide = 1u; fmt++; if (*fmt == 'l') fmt++; }
        if (*fmt == 's') { const char* s = __builtin_va_arg(ap, const char*); out_text(s ? s : "(null)"); count += (int)str_len(s); }
        else if (*fmt == 'c') { char c[2] = {(char)__builtin_va_arg(ap, int), 0}; out_text(c); count++; }
        else if (*fmt == 'd' || *fmt == 'i') { int64_t v = wide ? __builtin_va_arg(ap, int64_t) : __builtin_va_arg(ap, int); out_u64((uint64_t)v, 10u, 1u); }
        else if (*fmt == 'u') { uint64_t v = wide ? __builtin_va_arg(ap, uint64_t) : __builtin_va_arg(ap, unsigned); out_u64(v, 10u, 0u); }
        else if (*fmt == 'x' || *fmt == 'X' || *fmt == 'p') { uint64_t v = (*fmt == 'p' || wide) ? __builtin_va_arg(ap, uint64_t) : __builtin_va_arg(ap, unsigned); out_u64(v, 16u, 0u); }
        if (*fmt) fmt++;
    }
    __builtin_ms_va_end(ap); return count;
}

static void* resolve_builtin_import(const char* dll, const char* name);
static void* WINRUN_MS_ABI w_LoadLibraryA(const char* name) {
    void* result = load_module_by_name(name, 1u);
    if (!result) w_SetLastError(126u);
    return result;
}
static void* WINRUN_MS_ABI w_LoadLibraryW(const uint16_t* name) {
    char narrow[WINRUN_PATH_MAX]; uint32_t i = 0u;
    if (!name) { w_SetLastError(87u); return 0; }
    while (name[i] && i + 1u < sizeof(narrow)) { narrow[i] = name[i] < 128u ? (char)name[i] : '?'; i++; }
    narrow[i] = '\0';
    return w_LoadLibraryA(narrow);
}
static int WINRUN_MS_ABI w_FreeLibrary(void* module) {
    for (uint32_t i = 0u; i < WINRUN_MAX_MODULES; i++) {
        if (g_modules[i].state && g_modules[i].pe.image == module) {
            if (g_modules[i].references) g_modules[i].references--;
            return 1;
        }
    }
    return module != 0;
}
static void* WINRUN_MS_ABI w_GetProcAddress(void* module, const char* name) {
    uintptr_t value = (uintptr_t)name;
    void* result = resolve_module_symbol(module, value <= 0xffffu ? 0 : name, (uint16_t)value, value <= 0xffffu, 0u);
    if (!result) w_SetLastError(127u);
    return result;
}

static void* WINRUN_MS_ABI c_acrt_iob(uint32_t index) { return (uint8_t*)g_fake_iob + index * 32u; }
static int* WINRUN_MS_ABI c_p_fmode(void) { return &g_fmode; }
static int* WINRUN_MS_ABI c_p_commode(void) { return &g_commode; }
static int WINRUN_MS_ABI c_one_arg_zero(void* p) { (void)p; return 0; }
static void* WINRUN_MS_ABI c_one_arg_null(void* p) { (void)p; return 0; }
static int WINRUN_MS_ABI c_two_arg_zero(void* a, void* b) { (void)a; (void)b; return 0; }

static int WINRUN_MS_ABI c_stdio_common_vfprintf(uint64_t options, void* stream, const char* fmt, void* locale, char* args) {
    int count = 0; (void)options; (void)stream; (void)locale;
    while (fmt && *fmt) {
        if (*fmt != '%') { char c[2] = {*fmt++, 0}; out_text(c); count++; continue; }
        fmt++; if (*fmt == '%') { out_text("%"); fmt++; count++; continue; }
        while (*fmt == '-' || *fmt == '+' || *fmt == '0' || *fmt == ' ' || (*fmt >= '0' && *fmt <= '9') || *fmt == '.') fmt++;
        uint8_t wide = 0u; if (*fmt == 'l') { wide = 1u; fmt++; if (*fmt == 'l') fmt++; }
        uint64_t value = *(uint64_t*)(void*)args; args += 8;
        if (*fmt == 's') { const char* s = (const char*)(uintptr_t)value; out_text(s ? s : "(null)"); count += (int)str_len(s); }
        else if (*fmt == 'c') { char c[2] = {(char)value, 0}; out_text(c); count++; }
        else if (*fmt == 'd' || *fmt == 'i') out_u64(wide ? value : (uint64_t)(int64_t)(int32_t)value, 10u, 1u);
        else if (*fmt == 'u') out_u64(wide ? value : (uint32_t)value, 10u, 0u);
        else if (*fmt == 'x' || *fmt == 'X' || *fmt == 'p') out_u64((*fmt == 'p' || wide) ? value : (uint32_t)value, 16u, 0u);
        if (*fmt) fmt++;
    }
    return count;
}

#define RESOLVE(n, f) if (str_eq_ci(name, (n))) return (void*)(uintptr_t)&(f)
static void* resolve_builtin_import(const char* dll, const char* name) {
    uint8_t crt = dll && (str_eq_ci(dll, "msvcrt.dll") || str_eq_ci(dll, "ucrtbase.dll") || str_eq_ci(dll, "vcruntime140.dll") ||
                          str_eq_ci(dll, "vcruntime140_1.dll") || str_eq_ci(dll, "api-ms-win-crt-runtime-l1-1-0.dll") ||
                          str_eq_ci(dll, "api-ms-win-crt-stdio-l1-1-0.dll") || str_eq_ci(dll, "api-ms-win-crt-heap-l1-1-0.dll") ||
                          str_eq_ci(dll, "api-ms-win-crt-string-l1-1-0.dll") || str_starts_ci(dll, "api-ms-win-crt-"));
    if (!name) return 0;
    RESOLVE("ExitProcess", w_ExitProcess); RESOLVE("GetStdHandle", w_GetStdHandle); RESOLVE("WriteFile", w_WriteFile); RESOLVE("ReadFile", w_ReadFile);
    RESOLVE("GetLastError", w_GetLastError); RESOLVE("SetLastError", w_SetLastError); RESOLVE("GetCommandLineA", w_GetCommandLineA); RESOLVE("GetCommandLineW", w_GetCommandLineW);
    RESOLVE("GetModuleHandleA", w_GetModuleHandleA); RESOLVE("GetModuleHandleW", w_GetModuleHandleW); RESOLVE("LoadLibraryA", w_LoadLibraryA); RESOLVE("LoadLibraryW", w_LoadLibraryW); RESOLVE("FreeLibrary", w_FreeLibrary); RESOLVE("GetProcAddress", w_GetProcAddress);
    RESOLVE("GetProcessHeap", w_GetProcessHeap); RESOLVE("HeapAlloc", w_HeapAlloc); RESOLVE("HeapReAlloc", w_HeapReAlloc); RESOLVE("HeapFree", w_HeapFree); RESOLVE("HeapSize", w_HeapSize); RESOLVE("VirtualAlloc", w_VirtualAlloc); RESOLVE("VirtualFree", w_VirtualFree); RESOLVE("VirtualProtect", w_VirtualProtect); RESOLVE("VirtualQuery", w_VirtualQuery);
    RESOLVE("GetTickCount", w_GetTickCount); RESOLVE("GetTickCount64", w_GetTickCount64); RESOLVE("Sleep", w_Sleep); RESOLVE("QueryPerformanceCounter", w_QueryPerformanceCounter); RESOLVE("QueryPerformanceFrequency", w_QueryPerformanceFrequency);
    RESOLVE("WaitOnAddress", w_WaitOnAddress); RESOLVE("WakeByAddressSingle", w_WakeByAddressSingle); RESOLVE("WakeByAddressAll", w_WakeByAddressAll);
    RESOLVE("GetCurrentProcess", w_GetCurrentProcess); RESOLVE("GetCurrentProcessId", w_GetCurrentProcessId); RESOLVE("GetCurrentThreadId", w_GetCurrentThreadId); RESOLVE("CloseHandle", w_CloseHandle); RESOLVE("IsDebuggerPresent", w_IsDebuggerPresent);
    RESOLVE("CreateThread", w_CreateThread); RESOLVE("ExitThread", w_ExitThread); RESOLVE("WaitForSingleObject", w_WaitForSingleObject);
    RESOLVE("CreateProcessA", w_CreateProcessA); RESOLVE("CreateProcessW", w_CreateProcessW); RESOLVE("GetExitCodeProcess", w_GetExitCodeProcess); RESOLVE("TerminateProcess", w_TerminateProcess); RESOLVE("GetProcessId", w_GetProcessId);
    RESOLVE("SetUnhandledExceptionFilter", w_SetUnhandledExceptionFilter); RESOLVE("GetStartupInfoA", w_GetStartupInfoA); RESOLVE("GetStartupInfoW", w_GetStartupInfoW);
    RESOLVE("GetEnvironmentVariableA", w_GetEnvironmentVariableA); RESOLVE("GetEnvironmentVariableW", w_GetEnvironmentVariableW); RESOLVE("SetEnvironmentVariableA", w_SetEnvironmentVariableA); RESOLVE("SetEnvironmentVariableW", w_SetEnvironmentVariableW);
    RESOLVE("GetEnvironmentStrings", w_GetEnvironmentStringsA); RESOLVE("GetEnvironmentStringsA", w_GetEnvironmentStringsA); RESOLVE("GetEnvironmentStringsW", w_GetEnvironmentStringsW); RESOLVE("FreeEnvironmentStringsA", w_FreeEnvironmentStringsA); RESOLVE("FreeEnvironmentStringsW", w_FreeEnvironmentStringsW);
    RESOLVE("ExpandEnvironmentStringsA", w_ExpandEnvironmentStringsA); RESOLVE("ExpandEnvironmentStringsW", w_ExpandEnvironmentStringsW);
    RESOLVE("GetCurrentDirectoryA", w_GetCurrentDirectoryA); RESOLVE("GetCurrentDirectoryW", w_GetCurrentDirectoryW); RESOLVE("SetCurrentDirectoryA", w_SetCurrentDirectoryA); RESOLVE("SetCurrentDirectoryW", w_SetCurrentDirectoryW);
    RESOLVE("GetVersion", w_GetVersion); RESOLVE("GetVersionExA", w_GetVersionExA); RESOLVE("GetVersionExW", w_GetVersionExW); RESOLVE("GetProductInfo", w_GetProductInfo); RESOLVE("RtlGetVersion", w_RtlGetVersion);
    RESOLVE("RtlGetLastWin32Error", w_GetLastError); RESOLVE("RtlSetLastWin32Error", w_SetLastError); RESOLVE("RtlExitUserProcess", w_ExitProcess);
    RESOLVE("InitializeCriticalSection", w_InitializeCriticalSection); RESOLVE("DeleteCriticalSection", w_DeleteCriticalSection); RESOLVE("EnterCriticalSection", w_EnterCriticalSection); RESOLVE("TryEnterCriticalSection", w_TryEnterCriticalSection); RESOLVE("LeaveCriticalSection", w_LeaveCriticalSection); RESOLVE("InitializeCriticalSectionAndSpinCount", w_InitializeCriticalSectionAndSpinCount);
    RESOLVE("TlsAlloc", w_TlsAlloc); RESOLVE("TlsFree", w_TlsFree); RESOLVE("TlsGetValue", w_TlsGetValue); RESOLVE("TlsSetValue", w_TlsSetValue);
    RESOLVE("CreateFileA", w_CreateFileA); RESOLVE("GetFileSize", w_GetFileSize); RESOLVE("SetFilePointer", w_SetFilePointer); RESOLVE("DeleteFileA", w_DeleteFileA);
    RESOLVE("GetACP", w_GetACP); RESOLVE("GetOEMCP", w_GetOEMCP); RESOLVE("MultiByteToWideChar", w_MultiByteToWideChar); RESOLVE("WideCharToMultiByte", w_WideCharToMultiByte);
    RESOLVE("BCryptGenRandom", w_BCryptGenRandom); RESOLVE("SystemFunction036", w_RtlGenRandom); RESOLVE("RtlGenRandom", w_RtlGenRandom);
    if (!crt && dll && !str_eq_ci(dll, "kernel32.dll") && !str_eq_ci(dll, "kernelbase.dll") &&
        !str_eq_ci(dll, "ntdll.dll") && !str_eq_ci(dll, "version.dll") &&
        !str_eq_ci(dll, "bcrypt.dll") && !str_eq_ci(dll, "advapi32.dll")) return 0;
    RESOLVE("malloc", c_malloc); RESOLVE("calloc", c_calloc); RESOLVE("realloc", c_realloc); RESOLVE("free", c_free);
    RESOLVE("memcpy", c_memcpy); RESOLVE("memmove", c_memmove); RESOLVE("memset", c_memset); RESOLVE("strlen", c_strlen); RESOLVE("strcmp", c_strcmp); RESOLVE("strncmp", c_strncmp); RESOLVE("wcslen", c_wcslen);
    RESOLVE("puts", c_puts); RESOLVE("putchar", c_putchar); RESOLVE("printf", c_printf); RESOLVE("fprintf", c_printf); RESOLVE("vfprintf", c_printf); RESOLVE("fwrite", c_fwrite); RESOLVE("fputc", c_fputc);
    RESOLVE("exit", c_exit); RESOLVE("_exit", c_exit); RESOLVE("abort", c_abort); RESOLVE("_errno", c_errno); RESOLVE("__p___argc", c_p_argc); RESOLVE("__p___argv", c_p_argv); RESOLVE("__p__environ", c_p_initenv);
    RESOLVE("__getmainargs", c_getmainargs); RESOLVE("_initterm", c_initterm); RESOLVE("_initterm_e", c_initterm_e); RESOLVE("__iob_func", c_iob); RESOLVE("_write", c_write); RESOLVE("_read", c_read); RESOLVE("_close", c_close);
    RESOLVE("signal", c_signal); RESOLVE("setlocale", c_setlocale); RESOLVE("_cexit", c_void_stub); RESOLVE("_c_exit", c_void_stub); RESOLVE("_set_app_type", c_void_stub); RESOLVE("__set_app_type", c_void_stub); RESOLVE("__setusermatherr", c_void_stub); RESOLVE("_lock", c_void_stub); RESOLVE("_unlock", c_void_stub); RESOLVE("_configure_narrow_argv", c_zero_stub); RESOLVE("_initialize_narrow_environment", c_zero_stub);
    RESOLVE("__acrt_iob_func", c_acrt_iob); RESOLVE("__p__fmode", c_p_fmode); RESOLVE("__p__commode", c_p_commode); RESOLVE("__stdio_common_vfprintf", c_stdio_common_vfprintf);
    RESOLVE("_set_new_mode", c_one_arg_zero); RESOLVE("_configthreadlocale", c_one_arg_zero); RESOLVE("_crt_atexit", c_one_arg_zero); RESOLVE("_set_invalid_parameter_handler", c_one_arg_null); RESOLVE("__C_specific_handler", c_zero_stub); RESOLVE("fflush", c_one_arg_zero); RESOLVE("setvbuf", c_two_arg_zero);
    if (str_eq_ci(name, "_acmdln")) return &g_acmdln; if (str_eq_ci(name, "__initenv")) return &g_initenv; if (str_eq_ci(name, "_fmode")) return &g_fmode; if (str_eq_ci(name, "_commode")) return &g_commode;
    return 0;
}
#undef RESOLVE

static int map_pe(pe_image_t* pe) {
    uint32_t nt, coff, optional, section_table, headers, section_count, opt_size, dir_count;
    if (!range_ok(0u, 0x40u, pe->file_size) || pe->file[0] != 'M' || pe->file[1] != 'Z') return -1;
    nt = *(uint32_t*)(void*)(pe->file + 0x3cu);
    if (!range_ok(nt, 24u, pe->file_size) || *(uint32_t*)(void*)(pe->file + nt) != 0x00004550u) return -1;
    coff = nt + 4u; section_count = *(uint16_t*)(void*)(pe->file + coff + 2u); opt_size = *(uint16_t*)(void*)(pe->file + coff + 16u); optional = coff + 20u;
    if (*(uint16_t*)(void*)(pe->file + coff) != 0x8664u || section_count == 0u || !range_ok(optional, opt_size, pe->file_size) || opt_size < 112u || *(uint16_t*)(void*)(pe->file + optional) != 0x20bu) return -1;
    pe->is_dll = (*(uint16_t*)(void*)(pe->file + coff + 18u) & 0x2000u) != 0u;
    pe->entry_rva = *(uint32_t*)(void*)(pe->file + optional + 16u); pe->preferred_base = *(uint64_t*)(void*)(pe->file + optional + 24u); pe->image_size = *(uint32_t*)(void*)(pe->file + optional + 56u); headers = *(uint32_t*)(void*)(pe->file + optional + 60u);
    pe->subsystem_major = *(uint16_t*)(void*)(pe->file + optional + 48u); pe->subsystem_minor = *(uint16_t*)(void*)(pe->file + optional + 50u);
    dir_count = *(uint32_t*)(void*)(pe->file + optional + 108u); if (pe->image_size == 0u || pe->image_size > WINRUN_MAX_FILE || pe->entry_rva >= pe->image_size) return -1;
    if (dir_count > 0u && opt_size >= 112u + sizeof(pe_data_dir_t)) pe->exports = *(pe_data_dir_t*)(void*)(pe->file + optional + 112u);
    if (dir_count > 1u && opt_size >= 112u + 2u * sizeof(pe_data_dir_t)) pe->imports = *(pe_data_dir_t*)(void*)(pe->file + optional + 112u + sizeof(pe_data_dir_t));
    if (dir_count > 5u && opt_size >= 112u + 6u * sizeof(pe_data_dir_t)) pe->relocs = *(pe_data_dir_t*)(void*)(pe->file + optional + 112u + 5u * sizeof(pe_data_dir_t));
    if (dir_count > 9u && opt_size >= 112u + 10u * sizeof(pe_data_dir_t)) pe->tls = *(pe_data_dir_t*)(void*)(pe->file + optional + 112u + 9u * sizeof(pe_data_dir_t));
    if (dir_count > 13u && opt_size >= 112u + 14u * sizeof(pe_data_dir_t)) pe->delay_imports = *(pe_data_dir_t*)(void*)(pe->file + optional + 112u + 13u * sizeof(pe_data_dir_t));
    section_table = optional + opt_size; if (!range_ok(section_table, section_count * sizeof(pe_section_t), pe->file_size)) return -1;
    pe->section_table = section_table; pe->section_count = (uint16_t)section_count; pe->headers_size = headers;
    pe->image = (uint8_t*)mya_mem_map(pe->image_size, MYAOS_MEM_MAP_WRITABLE); if (!pe->image) return -1; mem_zero(pe->image, pe->image_size);
    if (headers > pe->file_size) headers = pe->file_size; if (headers > pe->image_size) headers = pe->image_size; mem_copy(pe->image, pe->file, headers);
    for (uint32_t i = 0u; i < section_count; i++) {
        pe_section_t* s = (pe_section_t*)(void*)(pe->file + section_table + i * sizeof(pe_section_t));
        uint32_t copy = s->raw_size; if (copy > s->virtual_size && s->virtual_size) copy = s->virtual_size;
        if (copy && (!range_ok(s->raw_offset, copy, pe->file_size) || !range_ok(s->virtual_address, copy, pe->image_size))) return -1;
        if (copy) mem_copy(pe->image + s->virtual_address, pe->file + s->raw_offset, copy);
    }
    return 0;
}

static int apply_relocations(pe_image_t* pe) {
    int64_t delta = (int64_t)(uintptr_t)pe->image - (int64_t)pe->preferred_base; uint32_t pos = 0u;
    if (delta == 0) return 0;
    if (!pe->relocs.virtual_address || !pe->relocs.size) return -1;
    if (!range_ok(pe->relocs.virtual_address, pe->relocs.size, pe->image_size)) return -1;
    while (pos + sizeof(pe_reloc_block_t) <= pe->relocs.size) {
        pe_reloc_block_t* b = (pe_reloc_block_t*)(void*)(pe->image + pe->relocs.virtual_address + pos);
        if (b->size_of_block < sizeof(*b) || b->size_of_block > pe->relocs.size - pos) return -1;
        uint32_t count = (b->size_of_block - sizeof(*b)) / 2u; uint16_t* entries = (uint16_t*)(void*)(b + 1);
        for (uint32_t i = 0u; i < count; i++) {
            uint32_t type = entries[i] >> 12, rva = b->virtual_address + (entries[i] & 0xfffu);
            if (type == 0u) continue; if (type != 10u || !range_ok(rva, 8u, pe->image_size)) return -1;
            *(uint64_t*)(void*)(pe->image + rva) += (uint64_t)delta;
        }
        pos += b->size_of_block;
    }
    return 0;
}

static int finalize_section_protections(pe_image_t* pe) {
    if (pe->headers_size && mya_mem_protect(pe->image, pe->headers_size, MYAOS_MEM_PROT_READ, 0) != 0) return -1;
    for (uint32_t i = 0u; i < pe->section_count; i++) {
        pe_section_t* s = (pe_section_t*)(void*)(pe->file + pe->section_table + i * sizeof(pe_section_t));
        uint32_t size = s->virtual_size > s->raw_size ? s->virtual_size : s->raw_size;
        uint32_t protection = MYAOS_MEM_PROT_READ;
        if (!size) continue;
        if (!range_ok(s->virtual_address, size, pe->image_size)) return -1;
        if (s->characteristics & 0x80000000u) protection |= MYAOS_MEM_PROT_WRITE;
        if (s->characteristics & 0x20000000u) protection |= MYAOS_MEM_PROT_EXEC;
        if (mya_mem_protect(pe->image + s->virtual_address, size, protection, 0) != 0) return -1;
    }
    return 0;
}

typedef void (WINRUN_MS_ABI *pe_tls_callback_t)(void*, uint32_t, void*);

static int prepare_tls(pe_image_t* pe, pe_tls_callback_t** out_callbacks) {
    uint64_t* tls;
    uint64_t start;
    uint64_t end;
    uint64_t index_addr;
    uint64_t callbacks_addr;
    uint32_t index;
    void* data = 0;

    *out_callbacks = 0;
    if (!pe->tls.virtual_address || !pe->tls.size) return 0;
    if (!range_ok(pe->tls.virtual_address, 40u, pe->image_size)) return -1;
    tls = (uint64_t*)(void*)(pe->image + pe->tls.virtual_address);
    start = tls[0]; end = tls[1]; index_addr = tls[2]; callbacks_addr = tls[3];
    index = w_TlsAlloc();
    if (index == 0xffffffffu) return -1;
    if (index_addr < (uint64_t)(uintptr_t)pe->image || index_addr + 4u < index_addr ||
        index_addr + 4u > (uint64_t)(uintptr_t)pe->image + pe->image_size) return -1;
    *(uint32_t*)(uintptr_t)index_addr = index;
    if (end > start) {
        uint64_t bytes = end - start;
        if (start < (uint64_t)(uintptr_t)pe->image || end > (uint64_t)(uintptr_t)pe->image + pe->image_size) return -1;
        data = win_alloc(bytes, 0u);
        if (!data) return -1;
        mem_copy(data, (const void*)(uintptr_t)start, bytes);
        if (!w_TlsSetValue(index, data)) return -1;
    }
    if (callbacks_addr) {
        if (callbacks_addr < (uint64_t)(uintptr_t)pe->image || callbacks_addr + 8u < callbacks_addr ||
            callbacks_addr + 8u > (uint64_t)(uintptr_t)pe->image + pe->image_size) return -1;
        *out_callbacks = (pe_tls_callback_t*)(uintptr_t)callbacks_addr;
    }
    return 0;
}

static int run_tls_callbacks(pe_image_t* pe, pe_tls_callback_t* callbacks) {
    uint64_t image_start = (uint64_t)(uintptr_t)pe->image;
    uint64_t image_end = image_start + pe->image_size;
    if (!callbacks) return 0;
    for (uint32_t i = 0u; i < 64u; i++) {
        uint64_t callback = (uint64_t)(uintptr_t)callbacks[i];
        if (!callback) return 0;
        if (callback < image_start || callback >= image_end) return -1;
        callbacks[i](pe->image, 1u, 0);
    }
    return -1;
}

static int bind_thunks(pe_image_t* pe, const char* dll, uint32_t lookup, uint32_t iat) {
    for (uint32_t i = 0u;; i++) {
        uint32_t lrva = lookup + i * 8u, irva = iat + i * 8u;
        uint64_t thunk;
        const char* name = 0;
        uint16_t ordinal = 0u;
        uint8_t by_ordinal = 0u;
        void* fn;
        if (!range_ok(lrva, 8u, pe->image_size) || !range_ok(irva, 8u, pe->image_size)) return -1;
        thunk = *(uint64_t*)(void*)(pe->image + lrva);
        if (!thunk) break;
        if (thunk & 0x8000000000000000ull) {
            ordinal = (uint16_t)thunk;
            by_ordinal = 1u;
        } else {
            if (thunk > 0xffffffffu || !range_ok((uint32_t)thunk, 3u, pe->image_size) ||
                !image_string_ok(pe, (uint32_t)thunk + 2u)) return -1;
            name = (const char*)(pe->image + (uint32_t)thunk + 2u);
        }
        fn = resolve_dll_symbol(dll, name, ordinal, by_ordinal, 0u);
        if (!fn) {
            out_text("winrun: unsupported import "); out_text(dll); out_text("!");
            if (by_ordinal) { out_text("#"); out_u64(ordinal, 10u, 0u); } else out_text(name);
            out_text("\n");
            return -1;
        }
        *(uint64_t*)(void*)(pe->image + irva) = (uint64_t)(uintptr_t)fn;
    }
    return 0;
}

static int bind_imports(pe_image_t* pe) {
    if (!pe->imports.virtual_address || !pe->imports.size) return 0;
    if (!range_ok(pe->imports.virtual_address, pe->imports.size, pe->image_size)) return -1;
    for (uint32_t pos = 0u; pos + sizeof(pe_import_desc_t) <= pe->imports.size; pos += sizeof(pe_import_desc_t)) {
        pe_import_desc_t* d = (pe_import_desc_t*)(void*)(pe->image + pe->imports.virtual_address + pos);
        if (!d->name && !d->first_thunk) break;
        if (!image_string_ok(pe, d->name) || !range_ok(d->first_thunk, 8u, pe->image_size)) return -1;
        const char* dll = (const char*)(pe->image + d->name); uint32_t lookup = d->original_first_thunk ? d->original_first_thunk : d->first_thunk;
        if (bind_thunks(pe, dll, lookup, d->first_thunk) != 0) return -1;
    }
    return 0;
}

static int bind_delay_imports(pe_image_t* pe) {
    if (!pe->delay_imports.virtual_address || !pe->delay_imports.size) return 0;
    if (!range_ok(pe->delay_imports.virtual_address, pe->delay_imports.size, pe->image_size)) return -1;
    for (uint32_t pos = 0u; pos + sizeof(pe_delay_import_desc_t) <= pe->delay_imports.size; pos += sizeof(pe_delay_import_desc_t)) {
        pe_delay_import_desc_t* d = (pe_delay_import_desc_t*)(void*)(pe->image + pe->delay_imports.virtual_address + pos);
        void* module;
        if (!d->name && !d->import_address_table) break;
        if ((d->attributes & 1u) == 0u || !image_string_ok(pe, d->name) ||
            !range_ok(d->import_address_table, 8u, pe->image_size) || !range_ok(d->import_name_table, 8u, pe->image_size)) return -1;
        module = load_module_by_name((const char*)(pe->image + d->name), 1u);
        if (!module || bind_thunks(pe, (const char*)(pe->image + d->name), d->import_name_table, d->import_address_table) != 0) return -1;
        if (d->module_handle) {
            if (!range_ok(d->module_handle, 8u, pe->image_size)) return -1;
            *(uint64_t*)(void*)(pe->image + d->module_handle) = (uint64_t)(uintptr_t)module;
        }
    }
    return 0;
}

static win_module_t* module_from_handle(void* handle) {
    for (uint32_t i = 0u; i < WINRUN_MAX_MODULES; i++) {
        if (g_modules[i].state && g_modules[i].pe.image == handle) return &g_modules[i];
    }
    return 0;
}

static win_module_t* module_from_name(const char* name) {
    char normalized[WINRUN_PATH_MAX];
    normalize_dll_name(name, normalized, sizeof(normalized));
    for (uint32_t i = 0u; i < WINRUN_MAX_MODULES; i++) {
        if (g_modules[i].state && str_eq_ci(g_modules[i].name, normalized)) return &g_modules[i];
    }
    return 0;
}

static const char* override_path(const char* name) {
    char normalized[WINRUN_PATH_MAX];
    normalize_dll_name(name, normalized, sizeof(normalized));
    for (uint32_t i = 0u; i < g_win.override_count; i++) {
        if (str_eq_ci(g_win.overrides[i].name, normalized)) return g_win.overrides[i].path;
    }
    return 0;
}

static int resolve_dll_path(const char* name, char* path, uint32_t cap) {
    const char* override = override_path(name);
    char normalized[WINRUN_PATH_MAX];
    static const char search_dirs[][40] = {
        "/var/winrun/system32", "/var/winrun/drive_c/windows/system32", "/var/winrun/drive_c", "/boot/assets", "/assets"
    };
    if (override) {
        if (file_readable(override)) { str_copy(path, override, cap); return 0; }
        return -1;
    }
    if ((name[0] == '/' || name[0] == '\\' || name[1] == ':') && file_readable(name)) {
        str_copy(path, name, cap); return 0;
    }
    normalize_dll_name(name, normalized, sizeof(normalized));
    if (path_join(path, cap, g_win.application_dir, normalized) == 0 && file_readable(path)) return 0;
    for (uint32_t i = 0u; i < sizeof(search_dirs) / sizeof(search_dirs[0]); i++) {
        if (path_join(path, cap, search_dirs[i], normalized) == 0 && file_readable(path)) return 0;
    }
    return -1;
}

static void* resolve_pe_export(pe_image_t* pe, const char* name, uint16_t ordinal, uint8_t by_ordinal, uint32_t depth) {
    pe_export_dir_t* exports;
    uint32_t index = 0xffffffffu;
    uint32_t function_rva;
    if (!pe || depth >= WINRUN_MAX_FORWARD_DEPTH || !pe->exports.virtual_address ||
        !range_ok(pe->exports.virtual_address, sizeof(pe_export_dir_t), pe->image_size)) return 0;
    exports = (pe_export_dir_t*)(void*)(pe->image + pe->exports.virtual_address);
    if (!range_ok(exports->functions, exports->function_count * 4u, pe->image_size) ||
        !range_ok(exports->names, exports->name_count * 4u, pe->image_size) ||
        !range_ok(exports->name_ordinals, exports->name_count * 2u, pe->image_size)) return 0;
    if (by_ordinal) {
        if (ordinal < exports->ordinal_base || ordinal - exports->ordinal_base >= exports->function_count) return 0;
        index = ordinal - exports->ordinal_base;
    } else {
        uint32_t* names = (uint32_t*)(void*)(pe->image + exports->names);
        uint16_t* ordinals = (uint16_t*)(void*)(pe->image + exports->name_ordinals);
        for (uint32_t i = 0u; i < exports->name_count; i++) {
            if (!image_string_ok(pe, names[i])) return 0;
            if (str_eq((const char*)(pe->image + names[i]), name)) { index = ordinals[i]; break; }
        }
        if (index >= exports->function_count) return 0;
    }
    function_rva = ((uint32_t*)(void*)(pe->image + exports->functions))[index];
    if (!function_rva) return 0;
    if (function_rva >= pe->exports.virtual_address && function_rva < pe->exports.virtual_address + pe->exports.size) {
        char dll[WINRUN_PATH_MAX];
        char symbol[WINRUN_PATH_MAX];
        const char* forwarder;
        uint32_t split = 0u, p = 0u;
        if (!image_string_ok(pe, function_rva)) return 0;
        forwarder = (const char*)(pe->image + function_rva);
        while (forwarder[split] && forwarder[split] != '.') split++;
        if (!forwarder[split] || split + 1u >= WINRUN_PATH_MAX) return 0;
        while (p < split && p + 1u < sizeof(dll)) { dll[p] = forwarder[p]; p++; }
        dll[p] = '\0';
        str_copy(symbol, forwarder + split + 1u, sizeof(symbol));
        if (symbol[0] == '#') {
            uint32_t value = 0u;
            for (uint32_t i = 1u; symbol[i] >= '0' && symbol[i] <= '9'; i++) value = value * 10u + (uint32_t)(symbol[i] - '0');
            return resolve_dll_symbol(dll, 0, (uint16_t)value, 1u, depth + 1u);
        }
        return resolve_dll_symbol(dll, symbol, 0u, 0u, depth + 1u);
    }
    if (!range_ok(function_rva, 1u, pe->image_size)) return 0;
    return pe->image + function_rva;
}

static void* module_handle_by_name(const char* name) {
    win_module_t* module;
    void* builtin;
    if (!name) return g_win.image_base;
    module = module_from_name(name);
    if (module) return module->pe.image;
    builtin = builtin_handle(name);
    return builtin;
}

static void* resolve_module_symbol(void* handle, const char* name, uint16_t ordinal, uint8_t by_ordinal, uint32_t depth) {
    win_module_t* module = module_from_handle(handle);
    const char* builtin = builtin_name_from_handle(handle);
    if (handle == g_win.image_base && g_main_pe) return resolve_pe_export(g_main_pe, name, ordinal, by_ordinal, depth);
    if (module) return resolve_pe_export(&module->pe, name, ordinal, by_ordinal, depth);
    if (builtin && !by_ordinal) return resolve_builtin_import(builtin, name);
    return 0;
}

static void* load_module_by_name(const char* name, uint8_t add_reference) {
    win_module_t* existing;
    win_module_t* slot = 0;
    const char* override;
    void* builtin;
    char path[WINRUN_PATH_MAX];
    pe_tls_callback_t* callbacks = 0;
    typedef int (WINRUN_MS_ABI *dll_entry_t)(void*, uint32_t, void*);
    if (!name || !name[0]) return 0;
    existing = module_from_name(name);
    if (existing) { if (add_reference) existing->references++; return existing->pe.image; }
    override = override_path(name);
    builtin = builtin_handle(name);
    if (!override && builtin) return builtin;
    if (resolve_dll_path(name, path, sizeof(path)) != 0) return 0;
    for (uint32_t i = 0u; i < WINRUN_MAX_MODULES; i++) if (!g_modules[i].state) { slot = &g_modules[i]; break; }
    if (!slot) return 0;
    mem_zero(slot, sizeof(*slot));
    normalize_dll_name(name, slot->name, sizeof(slot->name));
    str_copy(slot->path, path, sizeof(slot->path));
    slot->state = 1u;
    slot->references = add_reference ? 1u : 0u;
    if (load_file(path, &slot->pe) != 0 || map_pe(&slot->pe) != 0 || !slot->pe.is_dll ||
        apply_relocations(&slot->pe) != 0 || bind_imports(&slot->pe) != 0 || bind_delay_imports(&slot->pe) != 0 ||
        prepare_tls(&slot->pe, &callbacks) != 0 || finalize_section_protections(&slot->pe) != 0 ||
        run_tls_callbacks(&slot->pe, callbacks) != 0) {
        slot->state = 0u;
        return 0;
    }
    if (slot->pe.entry_rva) {
        if (!range_ok(slot->pe.entry_rva, 1u, slot->pe.image_size) ||
            !((dll_entry_t)(void*)(slot->pe.image + slot->pe.entry_rva))(slot->pe.image, 1u, 0)) {
            slot->state = 0u;
            return 0;
        }
    }
    slot->state = 2u;
    if (g_win.trace) { out_text("winrun: loaded "); out_text(slot->name); out_text(" from "); out_text(slot->path); out_text("\n"); }
    return slot->pe.image;
}

static void* resolve_dll_symbol(const char* dll, const char* name, uint16_t ordinal, uint8_t by_ordinal, uint32_t depth) {
    void* module;
    if (depth >= WINRUN_MAX_FORWARD_DEPTH) return 0;
    module = load_module_by_name(dll, 0u);
    return module ? resolve_module_symbol(module, name, ordinal, by_ordinal, depth) : 0;
}

static int setup_windows_environment(void) {
    g_teb = (uint8_t*)mya_mem_map(0x4000u, MYAOS_MEM_MAP_WRITABLE);
    if (!g_teb) return -1;
    mem_zero(g_teb, 0x4000u);
    g_peb = g_teb + 0x3000u;
    win_init_teb(g_teb, g_tls_slots, 0, 0u, (uint32_t)mya_proc_getpid());
    *(uint8_t*)(void*)(g_peb + 2u) = 0u;
    *(uint64_t*)(void*)(g_peb + 0x10u) = (uint64_t)(uintptr_t)g_win.image_base;
    if (g_win.profile) {
        *(uint32_t*)(void*)(g_peb + 0x118u) = g_win.profile->major;
        *(uint32_t*)(void*)(g_peb + 0x11cu) = g_win.profile->minor;
        *(uint16_t*)(void*)(g_peb + 0x120u) = (uint16_t)g_win.profile->build;
        *(uint32_t*)(void*)(g_peb + 0x124u) = 2u;
    }
    return mya_thread_set_gs(g_teb);
}

static void print_usage(void) {
    out_text("usage: winrun [--winver=PROFILE] [--arch=auto|x64] [--dll-override=NAME=PATH] [--trace=loader] <program.exe> [args...]\n");
    out_text("profiles: vista-sp2, 7-sp1, 8, 8.1, 10, 11, server-2008-sp2, server-2008r2-sp1, server-2012, server-2012r2, server-2016, server-2019, server-2022, server-2025\n");
}

static int parse_options(int argc, char** argv, int* out_program) {
    int i = 1;
    g_win.profile = profile_by_name("11");
    g_win.profile_auto = 1u;
    while (i < argc && argv[i] && argv[i][0] == '-' && argv[i][1] == '-') {
        const char* arg = argv[i];
        if (str_eq_ci(arg, "--")) { i++; break; }
        if (str_eq_ci(arg, "--help")) { print_usage(); return 1; }
        if (str_starts_ci(arg, "--winver=")) {
            const char* name = arg + 9u;
            if (str_eq_ci(name, "auto")) { g_win.profile_auto = 1u; }
            else {
                g_win.profile = profile_by_name(name);
                if (!g_win.profile) { out_text("winrun: unknown Windows profile\n"); return -1; }
                g_win.profile_auto = 0u;
            }
        } else if (str_starts_ci(arg, "--arch=")) {
            const char* arch = arg + 7u;
            if (!str_eq_ci(arch, "auto") && !str_eq_ci(arch, "x64")) {
                out_text("winrun: PE32/WOW64 is not enabled in the x64 foundation gate\n");
                return -1;
            }
        } else if (str_starts_ci(arg, "--trace=")) {
            g_win.trace = 1u;
        } else if (str_starts_ci(arg, "--cwd=")) {
            if (!w_SetCurrentDirectoryA(arg + 6u)) { out_text("winrun: invalid Windows current directory\n"); return -1; }
        } else if (str_starts_ci(arg, "--env=")) {
            const char* value = arg + 6u;
            char name[WINRUN_ENV_NAME_MAX];
            uint32_t split = 0u;
            while (value[split] && value[split] != '=') split++;
            if (!split || !value[split] || split >= sizeof(name)) { out_text("winrun: invalid environment entry\n"); return -1; }
            mem_copy(name, value, split); name[split] = '\0';
            if (environment_set(name, value + split + 1u) != 0) { out_text("winrun: environment is full\n"); return -1; }
        } else if (str_starts_ci(arg, "--dll-override=")) {
            const char* value = arg + 15u;
            uint32_t split = 0u;
            win_dll_override_t* item;
            while (value[split] && value[split] != '=') split++;
            if (!split || !value[split + 1u] || g_win.override_count >= WINRUN_MAX_OVERRIDES) {
                out_text("winrun: invalid DLL override\n"); return -1;
            }
            item = &g_win.overrides[g_win.override_count++];
            if (split >= sizeof(item->name)) { out_text("winrun: DLL override name is too long\n"); return -1; }
            mem_copy(item->name, value, split); item->name[split] = '\0';
            normalize_dll_name(item->name, item->name, sizeof(item->name));
            str_copy(item->path, value + split + 1u, sizeof(item->path));
        } else {
            out_text("winrun: unknown option\n");
            return -1;
        }
        i++;
    }
    if (i >= argc) { print_usage(); return -1; }
    *out_program = i;
    return 0;
}

int program_main(int argc, char** argv) {
    pe_image_t pe; char path[WINRUN_PATH_MAX]; int program_index = 0; int option_rc; pe_tls_callback_t* callbacks = 0; typedef int (WINRUN_MS_ABI *entry_fn_t)(void);
    if (argc < 2) { print_usage(); return 2; }
    mem_zero(&pe, sizeof(pe)); mem_zero(&g_win, sizeof(g_win));
    initialize_windows_environment_store();
    option_rc = parse_options(argc, argv, &program_index);
    if (option_rc > 0) return 0;
    if (option_rc < 0) return 2;
    ensure_prefix();
    if (resolve_exe(argv[program_index], path, sizeof(path)) != 0) { out_text("winrun: executable not found\n"); return 1; }
    g_win.argc = argc - program_index; g_win.argv = argv + program_index; g_win.argv[0] = path; build_command_line(g_win.argc, g_win.argv);
    path_dirname(path, g_win.application_dir, sizeof(g_win.application_dir));
    if (load_file(path, &pe) != 0 || map_pe(&pe) != 0) { out_text("winrun: invalid or unreadable PE32+ executable\n"); return 1; }
    g_win.image_base = pe.image;
    g_main_pe = &pe;
    if (g_win.profile_auto) g_win.profile = profile_from_subsystem(pe.subsystem_major, pe.subsystem_minor);
    if (g_win.trace) { out_text("winrun: profile="); out_text(g_win.profile->name); out_text(" arch=x64\n"); }
    if (apply_relocations(&pe) != 0) { out_text("winrun: PE image cannot be relocated\n"); return 1; }
    if (setup_windows_environment() != 0) { out_text("winrun: cannot initialize Windows thread environment\n"); return 1; }
    if (bind_imports(&pe) != 0 || bind_delay_imports(&pe) != 0) return 1;
    if (g_win.trace) out_text("winrun: imports bound\n");
    if (prepare_tls(&pe, &callbacks) != 0) { out_text("winrun: invalid TLS directory\n"); return 1; }
    if (finalize_section_protections(&pe) != 0) { out_text("winrun: cannot apply PE section protections\n"); return 1; }
    if (run_tls_callbacks(&pe, callbacks) != 0) { out_text("winrun: invalid TLS callback table\n"); return 1; }
    if (g_win.trace) out_text("winrun: entering PE image\n");
    return ((entry_fn_t)(void*)(pe.image + pe.entry_rva))();
}
