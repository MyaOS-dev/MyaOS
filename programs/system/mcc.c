#include "../lib/myaos.h"
#include "../lib/libc.h"

#include <stdint.h>

void* memcpy(void* dst, const void* src, unsigned long n) {
    uint8_t* d = (uint8_t*)dst;
    const uint8_t* s = (const uint8_t*)src;
    for (unsigned long i = 0; i < n; i++) {
        d[i] = s[i];
    }
    return dst;
}

#define MCC_MAX_SOURCE_SIZE (1024u * 1024u)
#define MCC_MAX_INLINE_SOURCE_SIZE (4u * 1024u * 1024u)
#define MCC_MAX_TOKENS 196608u
#define MCC_MAX_LOCALS 1024u
#define MCC_MAX_TOTAL_LOCALS (MCC_MAX_FUNCTIONS * MCC_MAX_LOCALS)
#define MCC_INITIAL_LOCAL_CAP 32u
#define MCC_MAX_LOCAL_NAME 48u
#define MCC_MAX_FUNCTIONS 512u
#define MCC_MAX_FUNCTION_PROTOS 2048u
#define MCC_MAX_FUNCTION_NAME 48u
#define MCC_MAX_CODE_SIZE (4u * 1024u * 1024u)
#define MCC_INITIAL_CODE_SIZE (256u * 1024u)
#define MCC_MAX_STRINGS 8192u
#define MCC_MAX_PATCHES 16384u
#define MCC_MAX_RET_PATCHES 8192u
#define MCC_MAX_CALL_PATCHES 16384u
#define MCC_MAX_FUNC_ADDR_PATCHES 16384u
#define MCC_REGISTER_CALL_ARGS 6u
#define MCC_MAX_CALL_ARGS 32u
#define MCC_MAX_LOOPS 128u
#define MCC_MAX_LOOP_PATCHES 16384u
#define MCC_MAX_SWITCH_CASES 512u
#define MCC_MAX_LABELS 512u
#define MCC_MAX_GOTO_PATCHES 2048u
#define MCC_MAX_ARGV 32
#define MCC_MAX_NODES 131072u
#define MCC_NODE_CHUNK_NODES 512u
#define MCC_MAX_NODE_CHUNKS ((MCC_MAX_NODES + MCC_NODE_CHUNK_NODES - 1u) / MCC_NODE_CHUNK_NODES)
#define MCC_MAX_LOCAL_OBJECT_SIZE (256u * 1024u)
#define MCC_MAX_GLOBAL_OBJECT_SIZE (512u * 1024u * 1024u)
#define MCC_MAX_GLOBAL_SECTION_SIZE (1024u * 1024u * 1024u)
#define MCC_MAX_STACK_FRAME_SIZE (256u * 1024u)
#define MCC_MAX_USER_TYPES 128u
#define MCC_MAX_USER_FIELDS 256u
#define MCC_MAX_USER_CONSTS 4096u
#define MCC_MAX_DEFINE_LINE 4096u
#define MCC_MAX_GLOBAL_INIT_VALUES 2048u
#define MCC_MAX_GLOBAL_INIT_RELOCS 128u
#define MCC_MAX_ABI_SYSCALLS 128u
#define MCC_MAX_ABI_NAME 48u
#define MCC_MAX_GLOBALS 512u
#define MCC_INITIAL_GLOBAL_CAP 8u
#define MCC_MAX_RELOCS 8192u
#define MCC_MAX_EXTERNALS 512u
#define MCC_MAX_TEXT_MACROS 256u
#define MCC_MAX_TEXT_MACRO_NAME 48u
#define MCC_MAX_TEXT_MACRO_PARAM 48u
#define MCC_MAX_TEXT_MACRO_BODY 2048u
#define MCC_MAX_INLINE_HELPERS 128u
#define MCC_MAX_CLI_DEFINES 32u
#define MCC_MAX_INCLUDE_SEEN 256u
#define MCC_MAX_INCLUDE_PATH 160u

#define MCC_MYAOS_HEADER_PATH "/assets/myaos.h"
#define MCC_LIBC_HEADER_PATH "/assets/libc.h"
#define MCC_NETUTIL_HEADER_PATH "/assets/netutil.h"
#define MCC_DYNLOAD_HEADER_PATH "/assets/dynload.h"
#define MCC_MYAOS_SYSCALL_HEADER_PATH "/assets/myaos_syscall.h"

#define ELF_CLASS64 2u
#define ELF_DATA_LE 1u
#define ELF_VERSION_CURRENT 1u
#define ELF_TYPE_REL 1u
#define ELF_TYPE_DYN 3u
#define ELF_MACHINE_X86_64 62u
#define ELF_PHDR_TYPE_LOAD 1u
#define ELF_PHDR_FLAGS_RX 5u
#define ELF_PHDR_FLAGS_RWX 7u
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
#define ELF_ST_TYPE_OBJECT 1u
#define ELF_ST_TYPE_FUNC 2u
#define ELF_RELOC_X86_64_64 1u
#define ELF_RELOC_X86_64_PC32 2u
#define ELF_RELOC_X86_64_PLT32 4u

#define SYSCALL_CONSOLE_WRITE 1u
#define SYSCALL_PROC_EXIT 33u
#define SYSCALL_PROC_MSG_SEND 41u
#define SYSCALL_MEM_MAP 46u
#define SYSCALL_MEM_UNMAP 47u
#define SYSCALL_SEC_LOGIN 59u
#define SYSCALL_SYS_REBOOT 62u
#define SYSCALL_SYS_SHUTDOWN 63u

#define KW_INT 1u
#define KW_RETURN 2u
#define KW_IF 3u
#define KW_ELSE 4u
#define KW_WHILE 5u
#define KW_CHAR 6u
#define KW_CONST 7u
#define KW_VOID 8u
#define KW_FOR 9u
#define KW_BREAK 10u
#define KW_CONTINUE 11u
#define KW_STATIC 12u
#define KW_VOLATILE 13u
#define KW_DO 14u
#define KW_INLINE 15u
#define KW_SWITCH 16u
#define KW_CASE 17u
#define KW_DEFAULT 18u
#define KW_GOTO 19u
#define KW_EXTERN 20u
#define KW_REGISTER 21u

#define STRUCT_NONE 0u
#define STRUCT_SCHED_INFO 1u
#define STRUCT_MEMINFO 2u
#define STRUCT_PROC_INFO 3u
#define STRUCT_DIRENT 4u
#define STRUCT_SWAP_INFO 5u
#define STRUCT_MOUNT_INFO 6u
#define STRUCT_DISK_INFO 7u
#define STRUCT_DEVICE_INFO 8u
#define STRUCT_USER_BASE 1024u

typedef struct __attribute__((packed)) {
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

typedef struct __attribute__((packed)) {
    uint32_t p_type;
    uint32_t p_flags;
    uint64_t p_offset;
    uint64_t p_vaddr;
    uint64_t p_paddr;
    uint64_t p_filesz;
    uint64_t p_memsz;
    uint64_t p_align;
} elf64_phdr_t;

typedef struct __attribute__((packed)) {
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

typedef struct __attribute__((packed)) {
    uint32_t st_name;
    uint8_t st_info;
    uint8_t st_other;
    uint16_t st_shndx;
    uint64_t st_value;
    uint64_t st_size;
} elf64_sym_t;

typedef struct __attribute__((packed)) {
    uint64_t r_offset;
    uint64_t r_info;
    int64_t r_addend;
} elf64_rela_t;

typedef enum {
    TK_EOF = 0,
    TK_IDENT = 1,
    TK_NUM = 2,
    TK_STR = 3,
    TK_PUNC = 4,
    TK_KW = 5,
} token_kind_t;

typedef struct {
    token_kind_t kind;
    const char* ptr;
    uint32_t len;
    int64_t num;
    uint64_t unum;
    uint8_t* str_data;
    uint32_t str_len;
    uint8_t kw;
} token_t;

typedef struct {
    token_t* items;
    uint32_t cap;
    uint32_t count;
    uint8_t* str_arena;
    uint32_t str_arena_len;
    uint32_t str_arena_cap;
} token_vec_t;

typedef struct {
    char name[MCC_MAX_LOCAL_NAME];
    uint32_t name_len;
    int32_t offset;
    uint32_t size;
    uint32_t elem_size;
    uint32_t base_elem_size;
    uint32_t struct_id;
    int32_t global_idx;
    uint8_t pointer_level;
    uint8_t is_signed;
    uint8_t is_array;
    uint8_t is_static;
    uint8_t active;
} local_t;

typedef struct {
    char name[MCC_MAX_LOCAL_NAME];
    uint32_t name_len;
    uint32_t size;
    uint32_t elem_size;
    uint32_t base_elem_size;
    uint32_t bss_off;
    uint64_t init_value;
    uint64_t init_values[MCC_MAX_GLOBAL_INIT_VALUES];
    uint32_t init_value_offsets[MCC_MAX_GLOBAL_INIT_VALUES];
    uint32_t init_value_sizes[MCC_MAX_GLOBAL_INIT_VALUES];
    uint32_t init_value_count;
    uint32_t init_value_elem_size;
    uint32_t init_reloc_offsets[MCC_MAX_GLOBAL_INIT_RELOCS];
    char init_reloc_names[MCC_MAX_GLOBAL_INIT_RELOCS][MCC_MAX_FUNCTION_NAME];
    uint32_t init_reloc_name_lens[MCC_MAX_GLOBAL_INIT_RELOCS];
    const uint8_t* init_reloc_str_data[MCC_MAX_GLOBAL_INIT_RELOCS];
    uint32_t init_reloc_str_lens[MCC_MAX_GLOBAL_INIT_RELOCS];
    uint32_t init_reloc_string_indexes[MCC_MAX_GLOBAL_INIT_RELOCS];
    uint8_t init_reloc_is_string[MCC_MAX_GLOBAL_INIT_RELOCS];
    uint32_t init_reloc_count;
    uint32_t struct_id;
    uint8_t pointer_level;
    uint8_t is_signed;
    uint8_t is_array;
    uint8_t is_static;
    uint8_t is_data;
    uint8_t is_extern;
} mcc_global_t;

typedef struct {
    const uint8_t* data;
    uint32_t len;
    uint8_t owned;
} str_lit_t;

typedef enum {
    ND_NUM = 1,
    ND_VAR = 2,
    ND_STR = 3,
    ND_ASSIGN = 4,
    ND_ADD = 5,
    ND_SUB = 6,
    ND_MUL = 7,
    ND_DIV = 8,
    ND_MOD = 9,
    ND_EQ = 10,
    ND_NE = 11,
    ND_LT = 12,
    ND_LE = 13,
    ND_GT = 14,
    ND_GE = 15,
    ND_NEG = 16,
    ND_NOT = 17,
    ND_CALL = 18,
    ND_EXPR_STMT = 19,
    ND_RETURN = 20,
    ND_BLOCK = 21,
    ND_IF = 22,
    ND_WHILE = 23,
    ND_DECL = 24,
    ND_LOGAND = 25,
    ND_LOGOR = 26,
    ND_FOR = 27,
    ND_BREAK = 28,
    ND_CONTINUE = 29,
    ND_INDEX = 30,
    ND_POST_INC = 31,
    ND_POST_DEC = 32,
    ND_ADDR = 33,
    ND_COND = 34,
    ND_FIELD = 35,
    ND_DEREF = 36,
    ND_BITAND = 37,
    ND_DO_WHILE = 38,
    ND_PRE_INC = 39,
    ND_PRE_DEC = 40,
    ND_SHL = 41,
    ND_SHR = 42,
    ND_BITOR = 43,
    ND_CALL_PTR = 44,
    ND_BITNOT = 45,
    ND_FUNC_ADDR = 46,
    ND_SWITCH = 47,
    ND_CASE = 48,
    ND_DEFAULT = 49,
    ND_GOTO = 50,
    ND_LABEL = 51,
    ND_BITXOR = 52,
    ND_COMPOUND_LITERAL = 53,
    ND_ASM_OUTB_E9 = 54,
    ND_ASM_BUILTIN = 55,
} node_kind_t;

typedef struct node node_t;

typedef enum {
    ASM_BUILTIN_NONE = 0,
    ASM_BUILTIN_OUTB_E9 = 1,
    ASM_BUILTIN_OUTB_DX = 2,
    ASM_BUILTIN_OUTW_DX = 3,
    ASM_BUILTIN_OUTL_DX = 4,
    ASM_BUILTIN_INB_DX = 5,
    ASM_BUILTIN_INW_DX = 6,
    ASM_BUILTIN_INL_DX = 7,
    ASM_BUILTIN_MOV_CR3 = 8,
    ASM_BUILTIN_INVLPG = 9,
    ASM_BUILTIN_READ_RFLAGS = 10,
    ASM_BUILTIN_READ_RFLAGS_CLI = 11,
    ASM_BUILTIN_WRMSR = 12,
    ASM_BUILTIN_RDMSR = 13,
    ASM_BUILTIN_CPUID = 14,
    ASM_BUILTIN_READ_CR2 = 15,
    ASM_BUILTIN_READ_CS = 16,
    ASM_BUILTIN_LGDT = 17,
    ASM_BUILTIN_LTR = 18,
    ASM_BUILTIN_LIDT = 19,
    ASM_BUILTIN_CLI = 20,
    ASM_BUILTIN_STI = 21,
    ASM_BUILTIN_HLT = 22,
    ASM_BUILTIN_CLI_HLT = 23,
    ASM_BUILTIN_PAUSE = 24,
} asm_builtin_kind_t;

struct node {
    node_kind_t kind;
    node_t* lhs;
    node_t* rhs;
    node_t* cond;
    node_t* then_branch;
    node_t* else_branch;
    node_t* init;
    node_t* body;
    node_t* next;
    node_t* args;
    uint32_t arg_count;
    int64_t val;
    uint64_t uval;
    int32_t local_idx;
    int32_t global_idx;
    uint32_t field_offset;
    uint32_t field_size;
    uint32_t field_elem_size;
    uint32_t field_base_elem_size;
    uint32_t field_struct_id;
    uint8_t field_is_signed;
    const uint8_t* str_data;
    uint32_t str_len;
    uint64_t* init_values;
    const uint8_t** init_str_datas;
    uint32_t* init_str_lens;
    node_t** init_exprs;
    uint8_t* init_is_string;
    uint32_t init_value_count;
    uint32_t init_value_cap;
    uint32_t init_value_elem_size;
    uint8_t init_zero;
    uint8_t field_pointer_level;
    uint8_t field_is_array;
    uint8_t compare_unsigned;
    char call_name[MCC_MAX_FUNCTION_NAME];
};

typedef struct {
    char name[MCC_MAX_FUNCTION_NAME];
    uint32_t name_len;
    local_t* locals;
    uint32_t local_count;
    uint32_t local_cap;
    uint32_t param_count;
    uint32_t stack_size;
    node_t* body;
    uint32_t code_off;
    uint8_t is_static;
} mcc_function_t;

typedef struct {
    char name[MCC_MAX_LOCAL_NAME];
    uint32_t name_len;
    uint32_t offset;
    uint32_t size;
    uint32_t elem_size;
    uint32_t base_elem_size;
    uint32_t struct_id;
    uint8_t pointer_level;
    uint8_t is_signed;
    uint8_t is_array;
} user_field_t;

typedef struct {
    char name[MCC_MAX_LOCAL_NAME];
    char tag_name[MCC_MAX_LOCAL_NAME];
    uint32_t name_len;
    uint32_t tag_name_len;
    uint32_t size;
    uint32_t struct_id;
    user_field_t fields[MCC_MAX_USER_FIELDS];
    uint32_t field_count;
    uint32_t elem_size;
    uint32_t base_elem_size;
    uint8_t pointer_level;
    uint8_t is_signed;
    uint8_t is_array;
} user_type_t;

typedef struct {
    char name[MCC_MAX_LOCAL_NAME];
    uint32_t name_len;
    uint64_t value;
    const uint8_t* str_data;
    uint32_t str_len;
    uint8_t is_string;
} user_const_t;

typedef struct {
    char func_name[MCC_MAX_ABI_NAME];
    uint32_t func_name_len;
    char syscall_name[MCC_MAX_ABI_NAME];
    uint32_t syscall_name_len;
    uint32_t syscall_no;
    uint8_t arg_count;
} abi_syscall_t;

typedef struct {
    char name[MCC_MAX_FUNCTION_NAME];
    uint32_t name_len;
} external_symbol_t;

typedef struct {
    char symbol_name[MCC_MAX_FUNCTION_NAME];
    uint32_t symbol_name_len;
    uint32_t offset;
    uint32_t type;
    int64_t addend;
} obj_reloc_t;

typedef struct {
    token_t* toks;
    uint32_t tok_count;
    uint32_t pos;
    mcc_function_t funcs[MCC_MAX_FUNCTIONS];
    uint32_t func_count;
    char func_proto_names[MCC_MAX_FUNCTION_PROTOS][MCC_MAX_FUNCTION_NAME];
    uint32_t func_proto_name_lens[MCC_MAX_FUNCTION_PROTOS];
    uint32_t func_proto_struct_ids[MCC_MAX_FUNCTION_PROTOS];
    uint32_t func_proto_elem_sizes[MCC_MAX_FUNCTION_PROTOS];
    uint8_t func_proto_pointer_levels[MCC_MAX_FUNCTION_PROTOS];
    uint32_t func_proto_count;
    mcc_global_t* globals;
    uint32_t global_count;
    uint32_t global_cap;
    uint32_t bss_size;
    uint32_t data_size;
    user_type_t user_types[MCC_MAX_USER_TYPES];
    uint32_t user_type_count;
    user_const_t user_consts[MCC_MAX_USER_CONSTS];
    uint32_t user_const_count;
    const char* source_text;
    uint32_t source_len;
    char include_seen[MCC_MAX_INCLUDE_SEEN][MCC_MAX_INCLUDE_PATH];
    uint32_t include_seen_count;
    int32_t current_func_idx;
    int32_t main_func_idx;
} parser_t;

typedef struct {
    uint8_t* code;
    uint32_t len;
    uint32_t cap;

    str_lit_t strings[MCC_MAX_STRINGS];
    uint32_t string_count;

    struct {
        uint32_t disp_off;
        uint32_t rip_next;
        uint32_t string_index;
    } str_patches[MCC_MAX_PATCHES];
    uint32_t str_patch_count;

    struct {
        uint32_t disp_off;
        uint32_t rip_next;
    } ret_patches[MCC_MAX_RET_PATCHES];
    uint32_t ret_patch_count;

    struct {
        uint32_t disp_off;
        uint32_t rip_next;
        uint32_t func_index;
    } call_patches[MCC_MAX_CALL_PATCHES];
    uint32_t call_patch_count;

    struct {
        uint32_t disp_off;
        uint32_t rip_next;
        uint32_t func_index;
    } func_addr_patches[MCC_MAX_FUNC_ADDR_PATCHES];
    uint32_t func_addr_patch_count;

    struct {
        uint32_t continue_target;
    } loop_stack[MCC_MAX_LOOPS];
    uint32_t loop_depth;

    struct {
        uint32_t disp_off;
        uint32_t rip_next;
        uint32_t loop_depth;
        uint8_t is_continue;
        uint8_t resolved;
    } loop_patches[MCC_MAX_LOOP_PATCHES];
    uint32_t loop_patch_count;

    struct {
        uint32_t disp_off;
        uint32_t rip_next;
        uint32_t break_depth;
        uint8_t resolved;
    } break_patches[MCC_MAX_LOOP_PATCHES];
    uint32_t break_patch_count;
    uint32_t break_depth;

    struct {
        char name[MCC_MAX_FUNCTION_NAME];
        uint32_t target_off;
    } labels[MCC_MAX_LABELS];
    uint32_t label_count;

    struct {
        char name[MCC_MAX_FUNCTION_NAME];
        uint32_t disp_off;
        uint32_t rip_next;
        uint8_t resolved;
    } goto_patches[MCC_MAX_GOTO_PATCHES];
    uint32_t goto_patch_count;

    local_t* locals;
    uint32_t local_count;
    uint32_t param_count;

    mcc_global_t* globals;
    uint32_t global_count;
    uint32_t bss_size;
    uint32_t data_size;

    mcc_function_t* funcs;
    uint32_t func_count;
    int32_t current_func_idx;
    int32_t main_func_idx;
    uint32_t entry_off;
    external_symbol_t external_symbols[MCC_MAX_EXTERNALS];
    uint32_t external_symbol_count;
    obj_reloc_t text_relocs[MCC_MAX_RELOCS];
    uint32_t text_reloc_count;
    uint32_t obj_string_name_offsets[MCC_MAX_STRINGS];
    uint32_t obj_string_offsets[MCC_MAX_STRINGS];
    uint32_t obj_string_sym_index[MCC_MAX_STRINGS];
    abi_syscall_t abi_syscalls[MCC_MAX_ABI_SYSCALLS];
    uint32_t abi_syscall_count;
    uint8_t compile_only;
} codegen_t;

typedef struct {
    const char* path_in;
    const char* path_out;
    const char* defines[MCC_MAX_CLI_DEFINES];
    uint32_t define_count;
    uint8_t compile_only;
    uint8_t output_set;
    uint8_t trace;
    uint8_t trace_verbose;
} mcc_opts_t;

typedef struct {
    char name[MCC_MAX_TEXT_MACRO_NAME];
    uint32_t name_len;
    char param[MCC_MAX_TEXT_MACRO_PARAM];
    uint32_t param_len;
    char body[MCC_MAX_TEXT_MACRO_BODY];
    uint32_t body_len;
    uint8_t active;
    uint8_t function_like;
} text_macro_t;

typedef struct {
    text_macro_t items[MCC_MAX_TEXT_MACROS];
    uint32_t count;
} text_macro_set_t;

static node_t* g_node_chunks[MCC_MAX_NODE_CHUNKS];
static uint32_t g_node_count;
static local_t* g_local_arena;
static uint32_t g_local_count;
static uint8_t g_mcc_trace;
static uint8_t g_mcc_trace_verbose;
static uint8_t g_mcc_preprocess_nul_reported;
static uint8_t* g_inline_headers[4];
static uint32_t g_inline_header_lens[4];
static char g_inline_included_names[MCC_MAX_INLINE_HELPERS * MCC_MAX_FUNCTION_NAME];
static uint32_t g_inline_included_lens[MCC_MAX_INLINE_HELPERS];

static int is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

static int is_alpha(char c) {
    return (c >= 'a' && c <= 'z') || (c >= 'A' && c <= 'Z');
}

static int is_digit(char c) {
    return c >= '0' && c <= '9';
}

static int is_ident_start(char c) {
    return is_alpha(c) || c == '_';
}

static int is_ident_char(char c) {
    return is_ident_start(c) || is_digit(c);
}

static int str_eq_n(const char* a, const char* b, uint32_t n) {
    for (uint32_t i = 0u; i < n; i++) {
        if (a[i] != b[i]) {
            return 0;
        }
    }
    return 1;
}

static void copy_text(char* dst, uint32_t dst_cap, const char* src, uint32_t src_len) {
    uint32_t n = src_len;
    if (dst_cap == 0u) {
        return;
    }
    if (n + 1u > dst_cap) {
        n = dst_cap - 1u;
    }
    for (uint32_t i = 0u; i < n; i++) {
        dst[i] = src[i];
    }
    dst[n] = '\0';
}

static uint32_t align_up_u32(uint32_t value, uint32_t align) {
    if (align == 0u) {
        return value;
    }
    return (value + align - 1u) & ~(align - 1u);
}

static int is_power_of_two_u32(uint32_t value) {
    return value != 0u && (value & (value - 1u)) == 0u;
}

static int mcc_u32_add_overflow(uint32_t a, uint32_t b, uint32_t* out) {
    uint64_t sum = (uint64_t)a + (uint64_t)b;
    if (out) {
        *out = (uint32_t)sum;
    }
    return ((sum >> 32u) != 0u) ? 1 : 0;
}

static int mcc_u32_mul_overflow(uint32_t a, uint32_t b, uint32_t* out) {
    uint64_t product = (uint64_t)a * (uint64_t)b;
    if (out) {
        *out = (uint32_t)product;
    }
    return ((product >> 32u) != 0u) ? 1 : 0;
}

static int parse_hex_digit(char c, uint8_t* out) {
    if (c >= '0' && c <= '9') {
        *out = (uint8_t)(c - '0');
        return 0;
    }
    if (c >= 'a' && c <= 'f') {
        *out = (uint8_t)(10 + (c - 'a'));
        return 0;
    }
    if (c >= 'A' && c <= 'F') {
        *out = (uint8_t)(10 + (c - 'A'));
        return 0;
    }
    return -1;
}

static int push_token(token_vec_t* out, const token_t* tok) {
    uint32_t cap = out->cap == 0u ? MCC_MAX_TOKENS : out->cap;
    uint32_t idx;
    if (out->count >= cap) {
        mya_putln("mcc: tokenizer: too many tokens");
        return -1;
    }
    idx = out->count;
    out->count++;
    out->items[idx].kind = tok->kind;
    out->items[idx].ptr = tok->ptr;
    out->items[idx].len = tok->len;
    out->items[idx].num = tok->num;
    out->items[idx].unum = tok->unum;
    out->items[idx].str_data = tok->str_data;
    out->items[idx].str_len = tok->str_len;
    out->items[idx].kw = tok->kw;
    return 0;
}

static uint32_t token_capacity_for_source_len(uint32_t len) {
    uint32_t cap;
    if (len > MCC_MAX_TOKENS - 2u) {
        return MCC_MAX_TOKENS;
    }
    cap = len + 2u;
    if (cap < 64u) {
        cap = 64u;
    }
    return cap;
}

static int mcc_find_nul_byte(const uint8_t* src, uint32_t len, uint32_t* out_offset) {
    for (uint32_t i = 0u; i < len; i++) {
        if (src[i] == 0u) {
            if (out_offset) {
                *out_offset = i;
            }
            return 1;
        }
    }
    return 0;
}

static void mcc_report_nul_byte(const char* stage, uint32_t offset, uint32_t src_len, uint32_t parse_len) {
    mya_puts("mcc: ");
    mya_puts(stage);
    mya_puts(": NUL byte inside source offset=");
    mya_put_u32(offset);
    mya_puts(" source_len=");
    mya_put_u32(src_len);
    mya_puts(" parse_len=");
    mya_put_u32(parse_len);
    mya_puts("\n");
}

static void mcc_trace_put_ptr(const void* ptr) {
    mya_put_u64((uint64_t)(uintptr_t)ptr);
}

static void mcc_report_preprocess_nul_append(
    const char* kind,
    uint32_t out_pos,
    uint32_t span_index,
    uint32_t span_len,
    const void* src_ptr
) {
    if (g_mcc_preprocess_nul_reported) {
        return;
    }
    g_mcc_preprocess_nul_reported = 1u;
    (void)kind;
    (void)out_pos;
    (void)span_index;
    (void)span_len;
    (void)src_ptr;
}

static int mcc_trace_source_integrity(const char* stage, const char* src, uint32_t len, uint32_t scan_pos, token_vec_t* out) {
    uint32_t nul_off = 0u;
    if (!g_mcc_trace) {
        return 0;
    }
    if (out && out->count != 0u && out->count % 1024u != 0u) {
        return 0;
    }
    if (!mcc_find_nul_byte((const uint8_t*)src, len, &nul_off)) {
        return 0;
    }
    mya_puts("mcc: trace: source corrupted after ");
    mya_puts(stage);
    mya_puts(" scan=");
    mya_put_u32(scan_pos);
    mya_puts(" nul=");
    mya_put_u32(nul_off);
    mya_puts(" len=");
    mya_put_u32(len);
    mya_puts(" tokens=");
    mya_put_u32(out ? out->count : 0u);
    mya_puts(" str_len=");
    mya_put_u32(out ? out->str_arena_len : 0u);
    mya_puts(" str_cap=");
    mya_put_u32(out ? out->str_arena_cap : 0u);
    mya_puts(" src=");
    mcc_trace_put_ptr(src);
    mya_puts(" toks=");
    mcc_trace_put_ptr(out ? out->items : NULL);
    mya_puts(" str=");
    mcc_trace_put_ptr(out ? out->str_arena : NULL);
    mya_puts("\n");
    return -1;
}

static int text_append_char(uint8_t* out, uint32_t cap, uint32_t* pos, char c) {
    if (*pos + 1u >= cap) {
        return -1;
    }
    if ((uint8_t)c == 0u) {
        mcc_report_preprocess_nul_append("char", *pos, 0u, 1u, &c);
    }
    out[*pos] = (uint8_t)c;
    (*pos)++;
    return 0;
}

static int text_append_span(uint8_t* out, uint32_t cap, uint32_t* pos, const char* src, uint32_t len) {
    if (len >= cap || *pos > cap - 1u - len) {
        return -1;
    }
    for (uint32_t i = 0u; i < len; i++) {
        if ((uint8_t)src[i] == 0u) {
            mcc_report_preprocess_nul_append("span", *pos + i, i, len, src);
        }
        out[*pos + i] = (uint8_t)src[i];
    }
    *pos += len;
    return 0;
}

static uint32_t text_line_end(const char* src, uint32_t len, uint32_t pos) {
    while (pos < len && src[pos] != '\n') {
        pos++;
    }
    return pos;
}

static uint32_t text_trim_right_space(const char* src, uint32_t start, uint32_t end) {
    while (end > start && (src[end - 1u] == ' ' || src[end - 1u] == '\t' || src[end - 1u] == '\r')) {
        end--;
    }
    return end;
}

static uint8_t text_line_has_continuation(const char* src, uint32_t start, uint32_t end) {
    uint32_t trimmed = text_trim_right_space(src, start, end);
    return (uint8_t)(trimmed > start && src[trimmed - 1u] == '\\');
}

static uint32_t text_line_content_end(const char* src, uint32_t start, uint32_t end) {
    uint32_t trimmed = text_trim_right_space(src, start, end);
    if (trimmed > start && src[trimmed - 1u] == '\\') {
        trimmed--;
        trimmed = text_trim_right_space(src, start, trimmed);
    }
    return trimmed;
}

static uint32_t text_skip_logical_directive(const char* src, uint32_t len, uint32_t pos) {
    while (pos < len) {
        uint32_t end = text_line_end(src, len, pos);
        uint8_t continues = text_line_has_continuation(src, pos, end);
        pos = end;
        if (pos < len && src[pos] == '\n') {
            pos++;
        }
        if (!continues) {
            break;
        }
    }
    return pos;
}

static int text_append_replacement_newlines(
    uint8_t* out,
    uint32_t cap,
    uint32_t* out_pos,
    const char* src,
    uint32_t start,
    uint32_t end
) {
    uint8_t appended = 0u;
    for (uint32_t i = start; i < end; i++) {
        if (src[i] == '\n') {
            if (text_append_char(out, cap, out_pos, '\n') != 0) {
                return -1;
            }
            appended = 1u;
        }
    }
    if (!appended && text_append_char(out, cap, out_pos, '\n') != 0) {
        return -1;
    }
    return 0;
}

static int text_append_logical_directive_line(
    uint8_t* out,
    uint32_t cap,
    uint32_t* out_pos,
    const char* src,
    uint32_t len,
    uint32_t start
) {
    uint32_t pos = start;
    while (pos < len) {
        uint32_t line_end = text_line_end(src, len, pos);
        uint32_t seg_end = text_line_content_end(src, pos, line_end);
        uint8_t continues = text_line_has_continuation(src, pos, line_end);
        if (seg_end > pos && text_append_span(out, cap, out_pos, src + pos, seg_end - pos) != 0) {
            return -1;
        }
        if (!continues) {
            break;
        }
        if (text_append_char(out, cap, out_pos, ' ') != 0) {
            return -1;
        }
        pos = line_end;
        if (pos < len && src[pos] == '\n') {
            pos++;
        }
    }
    return text_append_char(out, cap, out_pos, '\n');
}

static int text_line_directive_pos(
    const char* src,
    uint32_t len,
    uint32_t line_start,
    uint32_t* out_hash_pos
) {
    uint32_t pos = line_start;
    while (pos < len && (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\r')) {
        pos++;
    }
    if (pos < len && src[pos] == '#') {
        *out_hash_pos = pos;
        return 0;
    }
    return -1;
}

static int text_parse_define_function_macro(
    const char* src,
    uint32_t len,
    uint32_t hash_pos,
    text_macro_t* out_macro
) {
    uint32_t line_start = hash_pos;
    uint32_t line_end = text_line_end(src, len, line_start);
    uint32_t pos = hash_pos + 1u;
    uint32_t name_start;
    uint32_t param_start;
    uint32_t body_pos = 0u;

    while (pos < line_end && (src[pos] == ' ' || src[pos] == '\t')) {
        pos++;
    }
    if (pos + 6u > line_end || !str_eq_n(src + pos, "define", 6u) ||
        (pos + 6u < line_end && is_ident_char(src[pos + 6u]))) {
        return -1;
    }
    pos += 6u;
    while (pos < line_end && (src[pos] == ' ' || src[pos] == '\t')) {
        pos++;
    }
    if (pos >= line_end || !is_ident_start(src[pos])) {
        return -1;
    }
    name_start = pos;
    pos++;
    while (pos < line_end && is_ident_char(src[pos])) {
        pos++;
    }
    if (pos - name_start + 1u > MCC_MAX_TEXT_MACRO_NAME || pos >= line_end || src[pos] != '(') {
        return -1;
    }
    copy_text(out_macro->name, MCC_MAX_TEXT_MACRO_NAME, src + name_start, pos - name_start);
    out_macro->name_len = pos - name_start;
    pos++;
    while (pos < line_end && (src[pos] == ' ' || src[pos] == '\t')) {
        pos++;
    }
    if (pos >= line_end || !is_ident_start(src[pos])) {
        return -1;
    }
    param_start = pos;
    pos++;
    while (pos < line_end && is_ident_char(src[pos])) {
        pos++;
    }
    if (pos - param_start + 1u > MCC_MAX_TEXT_MACRO_PARAM) {
        return -1;
    }
    while (pos < line_end && (src[pos] == ' ' || src[pos] == '\t')) {
        pos++;
    }
    if (pos >= line_end || src[pos] != ')') {
        return -1;
    }
    copy_text(out_macro->param, MCC_MAX_TEXT_MACRO_PARAM, src + param_start, pos - param_start);
    out_macro->param_len = pos - param_start;
    pos++;
    while (pos < line_end && (src[pos] == ' ' || src[pos] == '\t')) {
        pos++;
    }

    out_macro->body_len = 0u;
    out_macro->active = 0u;
    while (line_start < len) {
        uint32_t seg_end = text_line_content_end(src, line_start, line_end);
        uint8_t continues = text_line_has_continuation(src, line_start, line_end);
        uint32_t seg_start = pos;
        while (seg_start < seg_end && (src[seg_start] == ' ' || src[seg_start] == '\t')) {
            seg_start++;
        }
        if (seg_end > seg_start) {
            if (text_append_span((uint8_t*)out_macro->body, MCC_MAX_TEXT_MACRO_BODY, &body_pos, src + seg_start, seg_end - seg_start) != 0) {
                mya_putln("mcc: preprocess: macro body too large");
                return -2;
            }
            if (continues && text_append_char((uint8_t*)out_macro->body, MCC_MAX_TEXT_MACRO_BODY, &body_pos, ' ') != 0) {
                mya_putln("mcc: preprocess: macro body too large");
                return -2;
            }
        }
        if (!continues) {
            break;
        }
        line_start = line_end;
        if (line_start < len && src[line_start] == '\n') {
            line_start++;
        }
        line_end = text_line_end(src, len, line_start);
        pos = line_start;
    }
    if (body_pos >= MCC_MAX_TEXT_MACRO_BODY) {
        return -2;
    }
    out_macro->body[body_pos] = '\0';
    out_macro->body_len = body_pos;
    out_macro->function_like = 1u;
    return 0;
}

static int text_parse_define_object_macro(
    const char* src,
    uint32_t len,
    uint32_t hash_pos,
    text_macro_t* out_macro
) {
    uint32_t line_start = hash_pos;
    uint32_t line_end = text_line_end(src, len, line_start);
    uint32_t pos = hash_pos + 1u;
    uint32_t name_start;
    uint32_t body_pos = 0u;

    while (pos < line_end && (src[pos] == ' ' || src[pos] == '\t')) {
        pos++;
    }
    if (pos + 6u > line_end || !str_eq_n(src + pos, "define", 6u) ||
        (pos + 6u < line_end && is_ident_char(src[pos + 6u]))) {
        return -1;
    }
    pos += 6u;
    while (pos < line_end && (src[pos] == ' ' || src[pos] == '\t')) {
        pos++;
    }
    if (pos >= line_end || !is_ident_start(src[pos])) {
        return -1;
    }
    name_start = pos;
    pos++;
    while (pos < line_end && is_ident_char(src[pos])) {
        pos++;
    }
    if (pos - name_start + 1u > MCC_MAX_TEXT_MACRO_NAME) {
        return -1;
    }
    if (pos < line_end && src[pos] == '(') {
        return -1;
    }
    copy_text(out_macro->name, MCC_MAX_TEXT_MACRO_NAME, src + name_start, pos - name_start);
    out_macro->name_len = pos - name_start;
    out_macro->param[0] = '\0';
    out_macro->param_len = 0u;
    out_macro->body_len = 0u;
    out_macro->active = 0u;
    out_macro->function_like = 0u;

    while (line_start < len) {
        uint32_t seg_end = text_line_content_end(src, line_start, line_end);
        uint8_t continues = text_line_has_continuation(src, line_start, line_end);
        uint32_t seg_start = pos;
        while (seg_start < seg_end && (src[seg_start] == ' ' || src[seg_start] == '\t')) {
            seg_start++;
        }
        if (seg_end > seg_start) {
            if (text_append_span((uint8_t*)out_macro->body, MCC_MAX_TEXT_MACRO_BODY, &body_pos, src + seg_start, seg_end - seg_start) != 0) {
                mya_putln("mcc: preprocess: macro body too large");
                return -2;
            }
            if (continues && text_append_char((uint8_t*)out_macro->body, MCC_MAX_TEXT_MACRO_BODY, &body_pos, ' ') != 0) {
                mya_putln("mcc: preprocess: macro body too large");
                return -2;
            }
        }
        if (!continues) {
            break;
        }
        line_start = line_end;
        if (line_start < len && src[line_start] == '\n') {
            line_start++;
        }
        line_end = text_line_end(src, len, line_start);
        pos = line_start;
    }
    if (body_pos >= MCC_MAX_TEXT_MACRO_BODY) {
        return -2;
    }
    out_macro->body[body_pos] = '\0';
    out_macro->body_len = body_pos;
    return 0;
}

static int text_macro_find(text_macro_set_t* set, const char* name, uint32_t name_len) {
    for (uint32_t i = 0u; i < set->count; i++) {
        if (set->items[i].name_len == name_len && str_eq_n(set->items[i].name, name, name_len)) {
            return (int)i;
        }
    }
    return -1;
}

static uint8_t text_macro_active(text_macro_set_t* set, const char* name, uint32_t name_len) {
    int idx = text_macro_find(set, name, name_len);
    return (uint8_t)(idx >= 0 && set->items[(uint32_t)idx].active);
}

static uint8_t text_span_truthy_number(const char* text, uint32_t len) {
    uint32_t pos = 0u;
    while (pos < len && (text[pos] == ' ' || text[pos] == '\t' || text[pos] == '\r' || text[pos] == '(')) {
        pos++;
    }
    if (pos < len && text[pos] == '-') {
        pos++;
        while (pos < len && (text[pos] == ' ' || text[pos] == '\t')) {
            pos++;
        }
    }
    if (pos >= len) {
        return 0u;
    }
    if (text[pos] >= '1' && text[pos] <= '9') {
        return 1u;
    }
    if (text[pos] == '0' && pos + 2u < len && (text[pos + 1u] == 'x' || text[pos + 1u] == 'X')) {
        pos += 2u;
        while (pos < len) {
            char c = text[pos++];
            if ((c >= '1' && c <= '9') || (c >= 'a' && c <= 'f') || (c >= 'A' && c <= 'F')) {
                return 1u;
            }
            if (c != '0') {
                break;
            }
        }
    }
    return 0u;
}

static uint8_t text_macro_truthy(text_macro_set_t* set, text_macro_t* macro) {
    uint32_t pos = 0u;
    if (!macro || !macro->active) {
        return 0u;
    }
    while (pos < macro->body_len && (macro->body[pos] == ' ' || macro->body[pos] == '\t' || macro->body[pos] == '\r' || macro->body[pos] == '(')) {
        pos++;
    }
    if (pos < macro->body_len && is_ident_start(macro->body[pos])) {
        uint32_t start = pos;
        int idx;
        pos++;
        while (pos < macro->body_len && is_ident_char(macro->body[pos])) {
            pos++;
        }
        idx = text_macro_find(set, macro->body + start, pos - start);
        if (idx >= 0 && &set->items[(uint32_t)idx] != macro) {
            return text_macro_truthy(set, &set->items[(uint32_t)idx]);
        }
    }
    return text_span_truthy_number(macro->body, macro->body_len);
}

static uint8_t text_eval_defined_expr(text_macro_set_t* set, const char* src, uint32_t* pos, uint32_t end) {
    uint8_t paren = 0u;
    uint32_t name_start;
    uint32_t name_end;
    while (*pos < end && (src[*pos] == ' ' || src[*pos] == '\t')) {
        (*pos)++;
    }
    if (*pos < end && src[*pos] == '(') {
        paren = 1u;
        (*pos)++;
        while (*pos < end && (src[*pos] == ' ' || src[*pos] == '\t')) {
            (*pos)++;
        }
    }
    if (*pos >= end || !is_ident_start(src[*pos])) {
        return 0u;
    }
    name_start = *pos;
    (*pos)++;
    while (*pos < end && is_ident_char(src[*pos])) {
        (*pos)++;
    }
    name_end = *pos;
    if (paren) {
        while (*pos < end && (src[*pos] == ' ' || src[*pos] == '\t')) {
            (*pos)++;
        }
        if (*pos < end && src[*pos] == ')') {
            (*pos)++;
        }
    }
    return text_macro_active(set, src + name_start, name_end - name_start);
}

static uint8_t text_eval_if_expr(text_macro_set_t* set, const char* src, uint32_t start, uint32_t end) {
    uint32_t pos = start;
    while (pos < end && (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\r' || src[pos] == '(')) {
        pos++;
    }
    if (pos >= end) {
        return 0u;
    }
    if (pos + 7u <= end && str_eq_n(src + pos, "defined", 7u) &&
        (pos + 7u == end || !is_ident_char(src[pos + 7u]))) {
        pos += 7u;
        return text_eval_defined_expr(set, src, &pos, end);
    }
    if (src[pos] == '-' || (src[pos] >= '0' && src[pos] <= '9')) {
        return text_span_truthy_number(src + pos, end - pos);
    }
    if (is_ident_start(src[pos])) {
        uint32_t name_start = pos;
        int idx;
        pos++;
        while (pos < end && is_ident_char(src[pos])) {
            pos++;
        }
        idx = text_macro_find(set, src + name_start, pos - name_start);
        if (idx >= 0) {
            return text_macro_truthy(set, &set->items[(uint32_t)idx]);
        }
    }
    return 0u;
}

static int text_macro_add_or_update(text_macro_set_t* set, text_macro_t* macro) {
    int idx = text_macro_find(set, macro->name, macro->name_len);
    if (idx >= 0) {
        set->items[(uint32_t)idx] = *macro;
        return 0;
    }
    if (set->count >= MCC_MAX_TEXT_MACROS) {
        mya_putln("mcc: preprocess: too many macros");
        return -1;
    }
    set->items[set->count++] = *macro;
    return 0;
}

static int text_parse_macro_arg(
    const char* src,
    uint32_t len,
    uint32_t open_pos,
    const char** out_arg,
    uint32_t* out_arg_len,
    uint32_t* out_end
) {
    uint32_t pos = open_pos + 1u;
    uint32_t depth = 1u;
    uint32_t arg_start = pos;
    while (pos < len) {
        if (src[pos] == '"' || src[pos] == '\'') {
            char quote = src[pos++];
            while (pos < len) {
                if (src[pos] == '\\' && pos + 1u < len) {
                    pos += 2u;
                    continue;
                }
                if (src[pos++] == quote) {
                    break;
                }
            }
            continue;
        }
        if (pos + 1u < len && src[pos] == '/' && src[pos + 1u] == '*') {
            pos += 2u;
            while (pos + 1u < len && !(src[pos] == '*' && src[pos + 1u] == '/')) {
                pos++;
            }
            if (pos + 1u < len) {
                pos += 2u;
            }
            continue;
        }
        if (pos + 1u < len && src[pos] == '/' && src[pos + 1u] == '/') {
            while (pos < len && src[pos] != '\n') {
                pos++;
            }
            continue;
        }
        if (src[pos] == '(') {
            depth++;
            pos++;
            continue;
        }
        if (src[pos] == ')') {
            depth--;
            if (depth == 0u) {
                *out_arg = src + arg_start;
                *out_arg_len = pos - arg_start;
                *out_end = pos + 1u;
                return 0;
            }
            pos++;
            continue;
        }
        pos++;
    }
    return -1;
}

static int text_expand_macro_body(
    uint8_t* out,
    uint32_t cap,
    uint32_t* out_pos,
    text_macro_t* macro,
    const char* arg,
    uint32_t arg_len
) {
    uint32_t pos = 0u;
    while (pos < macro->body_len) {
        if (macro->body[pos] == '"' || macro->body[pos] == '\'') {
            char quote = macro->body[pos];
            if (text_append_char(out, cap, out_pos, macro->body[pos++]) != 0) {
                return -1;
            }
            while (pos < macro->body_len) {
                char c = macro->body[pos++];
                if (text_append_char(out, cap, out_pos, c) != 0) {
                    return -1;
                }
                if (c == '\\' && pos < macro->body_len) {
                    if (text_append_char(out, cap, out_pos, macro->body[pos++]) != 0) {
                        return -1;
                    }
                    continue;
                }
                if (c == quote) {
                    break;
                }
            }
            continue;
        }
        if (is_ident_start(macro->body[pos])) {
            uint32_t start = pos;
            pos++;
            while (pos < macro->body_len && is_ident_char(macro->body[pos])) {
                pos++;
            }
            if (pos - start == macro->param_len && str_eq_n(macro->body + start, macro->param, macro->param_len)) {
                if (text_append_span(out, cap, out_pos, arg, arg_len) != 0) {
                    return -1;
                }
            } else if (text_append_span(out, cap, out_pos, macro->body + start, pos - start) != 0) {
                return -1;
            }
            continue;
        }
        if (text_append_char(out, cap, out_pos, macro->body[pos++]) != 0) {
            return -1;
        }
    }
    return 0;
}

static int text_expand_macros(
    text_macro_set_t* set,
    const char* src,
    uint32_t len,
    uint8_t* out,
    uint32_t cap,
    uint32_t* out_len
) {
    uint32_t pos = 0u;
    uint32_t out_pos = 0u;
    uint8_t line_only_space = 1u;
    uint32_t line_start = 0u;
    uint8_t cond_parent_active[16];
    uint8_t cond_value[16];
    uint32_t cond_depth = 0u;
    uint8_t cond_active = 1u;

    while (pos < len) {
        if (!cond_active && line_only_space && (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\r')) {
            pos++;
            continue;
        }

        if (line_only_space && (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\r')) {
            if (text_append_char(out, cap, &out_pos, src[pos++]) != 0) {
                return -1;
            }
            continue;
        }

        if (line_only_space && src[pos] == '#') {
            uint32_t next = text_skip_logical_directive(src, len, line_start);
            uint32_t line_end = text_line_end(src, len, line_start);
            uint32_t hash_pos = 0u;
            uint8_t is_multiline = (uint8_t)(next > line_end + (line_end < len && src[line_end] == '\n' ? 1u : 0u));
            uint8_t skip_directive = is_multiline;
            uint8_t keep_collapsed_define = 0u;
            text_macro_t macro;
            int macro_rc;
            uint32_t dir_pos;
            uint32_t dir_start;
            uint32_t dir_len;
            uint8_t handled_cond = 0u;

            (void)text_line_directive_pos(src, len, line_start, &hash_pos);
            dir_pos = pos + 1u;
            while (dir_pos < line_end && (src[dir_pos] == ' ' || src[dir_pos] == '\t')) {
                dir_pos++;
            }
            dir_start = dir_pos;
            while (dir_pos < line_end && is_ident_char(src[dir_pos])) {
                dir_pos++;
            }
            dir_len = dir_pos - dir_start;

            if (dir_len == 2u && str_eq_n(src + dir_start, "if", 2u)) {
                uint8_t value = 0u;
                while (dir_pos < line_end && (src[dir_pos] == ' ' || src[dir_pos] == '\t')) {
                    dir_pos++;
                }
                value = text_eval_if_expr(set, src, dir_pos, line_end);
                if (cond_depth >= 16u) {
                    return -1;
                }
                cond_parent_active[cond_depth] = cond_active;
                cond_value[cond_depth] = value;
                cond_active = (uint8_t)(cond_active && value);
                cond_depth++;
                handled_cond = 1u;
            } else if (dir_len == 5u && str_eq_n(src + dir_start, "ifdef", 5u)) {
                uint8_t value = 0u;
                while (dir_pos < line_end && (src[dir_pos] == ' ' || src[dir_pos] == '\t')) {
                    dir_pos++;
                }
                if (dir_pos < line_end && is_ident_start(src[dir_pos])) {
                    uint32_t name_start = dir_pos;
                    dir_pos++;
                    while (dir_pos < line_end && is_ident_char(src[dir_pos])) {
                        dir_pos++;
                    }
                    value = text_macro_active(set, src + name_start, dir_pos - name_start);
                }
                if (cond_depth >= 16u) {
                    return -1;
                }
                cond_parent_active[cond_depth] = cond_active;
                cond_value[cond_depth] = value;
                cond_active = (uint8_t)(cond_active && value);
                cond_depth++;
                handled_cond = 1u;
            } else if (dir_len == 6u && str_eq_n(src + dir_start, "ifndef", 6u)) {
                uint8_t value = 1u;
                while (dir_pos < line_end && (src[dir_pos] == ' ' || src[dir_pos] == '\t')) {
                    dir_pos++;
                }
                if (dir_pos < line_end && is_ident_start(src[dir_pos])) {
                    uint32_t name_start = dir_pos;
                    dir_pos++;
                    while (dir_pos < line_end && is_ident_char(src[dir_pos])) {
                        dir_pos++;
                    }
                    value = (uint8_t)!text_macro_active(set, src + name_start, dir_pos - name_start);
                }
                if (cond_depth >= 16u) {
                    return -1;
                }
                cond_parent_active[cond_depth] = cond_active;
                cond_value[cond_depth] = value;
                cond_active = (uint8_t)(cond_active && value);
                cond_depth++;
                handled_cond = 1u;
            } else if (dir_len == 4u && str_eq_n(src + dir_start, "else", 4u)) {
                if (cond_depth == 0u) {
                    return -1;
                }
                cond_active = (uint8_t)(cond_parent_active[cond_depth - 1u] && !cond_value[cond_depth - 1u]);
                handled_cond = 1u;
            } else if (dir_len == 5u && str_eq_n(src + dir_start, "endif", 5u)) {
                if (cond_depth == 0u) {
                    return -1;
                }
                cond_depth--;
                cond_active = cond_parent_active[cond_depth];
                handled_cond = 1u;
            }

            if (handled_cond) {
                if (text_append_replacement_newlines(out, cap, &out_pos, src, line_start, next) != 0) {
                    return -1;
                }
                pos = next;
                line_start = pos;
                line_only_space = 1u;
                continue;
            }

            if (!cond_active) {
                if (text_append_replacement_newlines(out, cap, &out_pos, src, line_start, next) != 0) {
                    return -1;
                }
                pos = next;
                line_start = pos;
                line_only_space = 1u;
                continue;
            }

            macro_rc = text_parse_define_function_macro(src, len, hash_pos, &macro);
            if (macro_rc == -2) {
                return -1;
            }
            if (macro_rc != 0) {
                macro_rc = text_parse_define_object_macro(src, len, hash_pos, &macro);
                if (macro_rc == -2) {
                    return -1;
                }
            }
            if (macro_rc == 0) {
                macro.active = 1u;
                if (text_macro_add_or_update(set, &macro) != 0) {
                    return -1;
                }
                skip_directive = 1u;
            } else {
                uint32_t p = pos + 1u;
                while (p < line_end && (src[p] == ' ' || src[p] == '\t')) {
                    p++;
                }
                if (is_multiline && p + 6u <= line_end && str_eq_n(src + p, "define", 6u) &&
                    (p + 6u == line_end || !is_ident_char(src[p + 6u]))) {
                    keep_collapsed_define = 1u;
                }
                if (p + 5u <= line_end && str_eq_n(src + p, "undef", 5u) &&
                    (p + 5u == line_end || !is_ident_char(src[p + 5u]))) {
                    p += 5u;
                    while (p < line_end && (src[p] == ' ' || src[p] == '\t')) {
                        p++;
                    }
                    if (p < line_end && is_ident_start(src[p])) {
                        uint32_t name_start = p;
                        int idx;
                        p++;
                        while (p < line_end && is_ident_char(src[p])) {
                            p++;
                        }
                        idx = text_macro_find(set, src + name_start, p - name_start);
                        if (idx >= 0) {
                            set->items[(uint32_t)idx].active = 0u;
                            skip_directive = 1u;
                        }
                    }
                }
            }

            if (skip_directive) {
                if (keep_collapsed_define) {
                    if (text_append_logical_directive_line(out, cap, &out_pos, src, len, line_start) != 0) {
                        return -1;
                    }
                } else if (text_append_replacement_newlines(out, cap, &out_pos, src, line_start, next) != 0) {
                    return -1;
                }
            } else if (text_append_span(out, cap, &out_pos, src + line_start, next - line_start) != 0) {
                return -1;
            }
            pos = next;
            line_start = pos;
            line_only_space = 1u;
            continue;
        }

        if (!cond_active) {
            uint32_t line_end = text_line_end(src, len, line_start);
            uint32_t next = line_end + (line_end < len && src[line_end] == '\n' ? 1u : 0u);
            if (text_append_replacement_newlines(out, cap, &out_pos, src, line_start, next) != 0) {
                return -1;
            }
            pos = next;
            line_start = pos;
            line_only_space = 1u;
            continue;
        }

        if (src[pos] == '\n') {
            if (text_append_char(out, cap, &out_pos, src[pos++]) != 0) {
                return -1;
            }
            line_start = pos;
            line_only_space = 1u;
            continue;
        }

        line_only_space = 0u;

        if (pos + 1u < len && src[pos] == '/' && src[pos + 1u] == '/') {
            while (pos < len) {
                char c = src[pos++];
                if (text_append_char(out, cap, &out_pos, c) != 0) {
                    return -1;
                }
                if (c == '\n') {
                    line_start = pos;
                    line_only_space = 1u;
                    break;
                }
            }
            continue;
        }

        if (pos + 1u < len && src[pos] == '/' && src[pos + 1u] == '*') {
            if (text_append_char(out, cap, &out_pos, src[pos++]) != 0 ||
                text_append_char(out, cap, &out_pos, src[pos++]) != 0) {
                return -1;
            }
            while (pos < len) {
                char c = src[pos++];
                if (text_append_char(out, cap, &out_pos, c) != 0) {
                    return -1;
                }
                if (c == '*' && pos < len && src[pos] == '/') {
                    if (text_append_char(out, cap, &out_pos, src[pos++]) != 0) {
                        return -1;
                    }
                    break;
                }
                if (c == '\n') {
                    line_start = pos;
                }
            }
            line_only_space = 0u;
            continue;
        }

        if (src[pos] == '"' || src[pos] == '\'') {
            char quote = src[pos];
            if (text_append_char(out, cap, &out_pos, src[pos++]) != 0) {
                return -1;
            }
            while (pos < len) {
                char c = src[pos++];
                if (text_append_char(out, cap, &out_pos, c) != 0) {
                    return -1;
                }
                if (c == '\\' && pos < len) {
                    if (text_append_char(out, cap, &out_pos, src[pos++]) != 0) {
                        return -1;
                    }
                    continue;
                }
                if (c == quote) {
                    break;
                }
            }
            continue;
        }

        if (is_ident_start(src[pos])) {
            uint32_t name_start = pos;
            uint32_t name_len;
            uint32_t call_pos;
            int idx;
            pos++;
            while (pos < len && is_ident_char(src[pos])) {
                pos++;
            }
            name_len = pos - name_start;
            call_pos = pos;
            while (call_pos < len && (src[call_pos] == ' ' || src[call_pos] == '\t' || src[call_pos] == '\r')) {
                call_pos++;
            }
            idx = text_macro_find(set, src + name_start, name_len);
            if (idx >= 0 && set->items[(uint32_t)idx].active) {
                text_macro_t* found_macro = &set->items[(uint32_t)idx];
                if (found_macro->function_like && call_pos < len && src[call_pos] == '(') {
                    const char* arg = NULL;
                    uint32_t arg_len = 0u;
                    uint32_t end_pos = 0u;
                    if (text_parse_macro_arg(src, len, call_pos, &arg, &arg_len, &end_pos) == 0) {
                        if (text_expand_macro_body(out, cap, &out_pos, found_macro, arg, arg_len) != 0 ||
                            text_append_char(out, cap, &out_pos, ' ') != 0) {
                            return -1;
                        }
                        pos = end_pos;
                        continue;
                    }
                } else if (!found_macro->function_like) {
                    if (text_expand_macro_body(out, cap, &out_pos, found_macro, NULL, 0u) != 0 ||
                        text_append_char(out, cap, &out_pos, ' ') != 0) {
                        return -1;
                    }
                    continue;
                }
            }
            if (text_append_span(out, cap, &out_pos, src + name_start, name_len) != 0) {
                return -1;
            }
            continue;
        }

        if (text_append_char(out, cap, &out_pos, src[pos++]) != 0) {
            return -1;
        }
    }

    if (out_pos >= cap) {
        return -1;
    }
    out[out_pos] = 0u;
    *out_len = out_pos;
    return 0;
}

static int preprocess_source_for_mcc(const char* src, uint32_t len, uint8_t** out_src, uint32_t* out_len) {
    text_macro_set_t* macros;
    uint32_t cap;
    uint8_t* out;

    g_mcc_preprocess_nul_reported = 0u;
    if (len > 1073740799u) {
        return -1;
    }
    cap = len * 4u + 4096u;
    macros = (text_macro_set_t*)mya_calloc(1u, sizeof(text_macro_set_t));
    if (!macros) {
        mya_putln("mcc: preprocess: out of memory (macros)");
        return -1;
    }
    out = (uint8_t*)mya_malloc(cap);
    if (!out) {
        mya_free(macros);
        mya_putln("mcc: preprocess: out of memory (source)");
        return -1;
    }
    if (text_expand_macros(macros, src, len, out, cap, out_len) != 0) {
        mya_free(out);
        mya_free(macros);
        mya_putln("mcc: preprocess: expanded source too large");
        return -1;
    }
    mya_free(macros);
    *out_src = out;
    return 0;
}

static uint8_t classify_keyword(const char* ptr, uint32_t len) {
    if (len == 3u && str_eq_n(ptr, "int", 3u)) {
        return KW_INT;
    }
    if (len == 6u && str_eq_n(ptr, "return", 6u)) {
        return KW_RETURN;
    }
    if (len == 2u && str_eq_n(ptr, "if", 2u)) {
        return KW_IF;
    }
    if (len == 4u && str_eq_n(ptr, "else", 4u)) {
        return KW_ELSE;
    }
    if (len == 5u && str_eq_n(ptr, "while", 5u)) {
        return KW_WHILE;
    }
    if (len == 4u && str_eq_n(ptr, "char", 4u)) {
        return KW_CHAR;
    }
    if (len == 5u && str_eq_n(ptr, "const", 5u)) {
        return KW_CONST;
    }
    if (len == 4u && str_eq_n(ptr, "void", 4u)) {
        return KW_VOID;
    }
    if (len == 3u && str_eq_n(ptr, "for", 3u)) {
        return KW_FOR;
    }
    if (len == 5u && str_eq_n(ptr, "break", 5u)) {
        return KW_BREAK;
    }
    if (len == 8u && str_eq_n(ptr, "continue", 8u)) {
        return KW_CONTINUE;
    }
    if (len == 6u && str_eq_n(ptr, "static", 6u)) {
        return KW_STATIC;
    }
    if (len == 8u && str_eq_n(ptr, "volatile", 8u)) {
        return KW_VOLATILE;
    }
    if (len == 2u && str_eq_n(ptr, "do", 2u)) {
        return KW_DO;
    }
    if (len == 6u && str_eq_n(ptr, "inline", 6u)) {
        return KW_INLINE;
    }
    if (len == 6u && str_eq_n(ptr, "switch", 6u)) {
        return KW_SWITCH;
    }
    if (len == 4u && str_eq_n(ptr, "case", 4u)) {
        return KW_CASE;
    }
    if (len == 7u && str_eq_n(ptr, "default", 7u)) {
        return KW_DEFAULT;
    }
    if (len == 4u && str_eq_n(ptr, "goto", 4u)) {
        return KW_GOTO;
    }
    if (len == 6u && str_eq_n(ptr, "extern", 6u)) {
        return KW_EXTERN;
    }
    if (len == 8u && str_eq_n(ptr, "register", 8u)) {
        return KW_REGISTER;
    }
    return 0u;
}

static int tokenize_source(const char* src, uint32_t len, token_vec_t* out) {
    uint32_t i = 0u;

    out->count = 0u;
    out->str_arena_len = 0u;
    out->str_arena_cap = 0u;
    out->str_arena = NULL;

    while (i < len) {
        token_t tok;

        while (i < len && is_space(src[i])) {
            i++;
        }
        if (i >= len) {
            break;
        }

        if (src[i] == '#') {
            while (i < len && src[i] != '\n') {
                i++;
            }
            continue;
        }

        if (i + 1u < len && src[i] == '/' && src[i + 1u] == '/') {
            i += 2u;
            while (i < len && src[i] != '\n') {
                i++;
            }
            continue;
        }
        if (i + 1u < len && src[i] == '/' && src[i + 1u] == '*') {
            uint8_t closed = 0u;
            i += 2u;
            while (i + 1u < len) {
                if (src[i] == '*' && src[i + 1u] == '/') {
                    i += 2u;
                    closed = 1u;
                    break;
                }
                i++;
            }
            if (!closed) {
                mya_putln("mcc: tokenizer: unterminated block comment");
                return -1;
            }
            continue;
        }

        tok.ptr = src + i;
        tok.num = 0;
        tok.unum = 0u;
        tok.str_data = NULL;
        tok.str_len = 0u;
        tok.kw = 0u;

        if (is_ident_start(src[i])) {
            uint32_t start = i;
            uint8_t kw;
            i++;
            while (i < len && is_ident_char(src[i])) {
                i++;
            }
            tok.ptr = src + start;
            tok.len = i - start;
            kw = classify_keyword(tok.ptr, tok.len);
            if (kw != 0u) {
                tok.kind = TK_KW;
                tok.kw = kw;
            } else {
                tok.kind = TK_IDENT;
            }
            if (push_token(out, &tok) != 0 ||
                (g_mcc_trace && mcc_trace_source_integrity("identifier", src, len, i, out) != 0)) {
                return -1;
            }
            continue;
        }

        if (is_digit(src[i])) {
            uint32_t start = i;
            uint64_t value = 0u;
            if (src[i] == '0' && i + 1u < len && (src[i + 1u] == 'x' || src[i + 1u] == 'X')) {
                uint8_t digit;
                i += 2u;
                if (i >= len || parse_hex_digit(src[i], &digit) != 0) {
                    mya_putln("mcc: tokenizer: bad hex number");
                    return -1;
                }
                while (i < len && parse_hex_digit(src[i], &digit) == 0) {
                    value = value * 16u + digit;
                    i++;
                }
            } else {
                while (i < len && is_digit(src[i])) {
                    uint8_t digit = (uint8_t)(src[i] - '0');
                    value = value * 10u + digit;
                    i++;
                }
            }
            while (i < len && (src[i] == 'u' || src[i] == 'U' || src[i] == 'l' || src[i] == 'L')) {
                i++;
            }
            tok.kind = TK_NUM;
            tok.ptr = src + start;
            tok.len = i - start;
            tok.num = (int64_t)value;
            tok.unum = value;
            if (push_token(out, &tok) != 0 ||
                (g_mcc_trace && mcc_trace_source_integrity("number", src, len, i, out) != 0)) {
                return -1;
            }
            continue;
        }

        if (src[i] == '\'') {
            uint32_t start = i;
            uint8_t value = 0u;
            i++;
            if (i >= len) {
                mya_putln("mcc: tokenizer: unterminated char literal");
                return -1;
            }
            if (src[i] == '\\') {
                i++;
                if (i >= len) {
                    mya_putln("mcc: tokenizer: unterminated char literal");
                    return -1;
                }
                if (src[i] == '0') {
                    value = 0u;
                } else if (src[i] == 'n') {
                    value = (uint8_t)'\n';
                } else if (src[i] == 'r') {
                    value = (uint8_t)'\r';
                } else if (src[i] == 't') {
                    value = (uint8_t)'\t';
                } else if (src[i] == 'b') {
                    value = (uint8_t)'\b';
                } else if (src[i] == 'a') {
                    value = (uint8_t)'\a';
                } else if (src[i] == 'f') {
                    value = (uint8_t)'\f';
                } else if (src[i] == 'v') {
                    value = (uint8_t)'\v';
                } else if (src[i] == '\\' || src[i] == '\'') {
                    value = (uint8_t)src[i];
                } else {
                    mya_putln("mcc: tokenizer: unsupported escape in char literal");
                    return -1;
                }
                i++;
            } else {
                value = (uint8_t)src[i++];
            }
            if (i >= len || src[i] != '\'') {
                mya_putln("mcc: tokenizer: unterminated char literal");
                return -1;
            }
            i++;
            tok.kind = TK_NUM;
            tok.ptr = src + start;
            tok.len = i - start;
            tok.num = (int64_t)value;
            tok.unum = value;
            if (push_token(out, &tok) != 0 ||
                (g_mcc_trace && mcc_trace_source_integrity("char", src, len, i, out) != 0)) {
                return -1;
            }
            continue;
        }

        if (src[i] == '"') {
            uint32_t start = i;
            uint8_t* data;
            uint32_t cap = 0u;
            uint32_t out_len = 0u;
            uint8_t closed = 0u;
            uint32_t scan = i + 1u;

            while (scan < len) {
                char c = src[scan++];
                if (c == '"') {
                    closed = 1u;
                    break;
                }
                if (c == '\\') {
                    uint8_t hi;
                    uint8_t lo;
                    if (scan >= len) {
                        mya_putln("mcc: tokenizer: unterminated string literal");
                        return -1;
                    }
                    c = src[scan++];
                    if (c == 'n') {
                        cap++;
                        continue;
                    }
                    if (c == 'r') {
                        cap++;
                        continue;
                    }
                    if (c == 't') {
                        cap++;
                        continue;
                    }
                    if (c == 'b') {
                        cap++;
                        continue;
                    }
                    if (c == 'a') {
                        cap++;
                        continue;
                    }
                    if (c == 'f') {
                        cap++;
                        continue;
                    }
                    if (c == 'v') {
                        cap++;
                        continue;
                    }
                    if (c == '\\' || c == '"' || c == '\'') {
                        cap++;
                        continue;
                    }
                    if (c == '0') {
                        cap++;
                        continue;
                    }
                    if (c == 'x') {
                        if (scan + 1u >= len) {
                            mya_putln("mcc: tokenizer: bad hex escape in string");
                            return -1;
                        }
                        if (parse_hex_digit(src[scan], &hi) != 0 || parse_hex_digit(src[scan + 1u], &lo) != 0) {
                            mya_putln("mcc: tokenizer: bad hex escape in string");
                            return -1;
                        }
                        scan += 2u;
                        cap++;
                        continue;
                    }
                    mya_putln("mcc: tokenizer: unsupported escape in string literal");
                    return -1;
                }
                cap++;
            }

            if (!closed) {
                mya_putln("mcc: tokenizer: unterminated string literal");
                return -1;
            }

            {
                uint32_t reserve = cap == 0u ? 1u : cap;
                if (!out->str_arena) {
                    out->str_arena_cap = len == 0u ? 1u : len;
                    out->str_arena = (uint8_t*)mya_malloc(out->str_arena_cap);
                    if (!out->str_arena) {
                        mya_putln("mcc: tokenizer: out of memory (string arena)");
                        return -1;
                    }
                    if (g_mcc_trace) {
                        mya_puts("mcc: trace: string arena=");
                        mcc_trace_put_ptr(out->str_arena);
                        mya_puts(" cap=");
                        mya_put_u32(out->str_arena_cap);
                        mya_puts("\n");
                    }
                }
                if (reserve > out->str_arena_cap ||
                    out->str_arena_len > out->str_arena_cap - reserve) {
                    mya_putln("mcc: tokenizer: string arena exhausted");
                    return -1;
                }
                data = out->str_arena + out->str_arena_len;
                out->str_arena_len += reserve;
            }
            if (!data) {
                return -1;
            }

            i++;
            while (i < len) {
                char c = src[i++];
                if (c == '"') {
                    break;
                }
                if (c == '\\') {
                    uint8_t hi;
                    uint8_t lo;
                    c = src[i++];
                    if (c == 'n') {
                        data[out_len++] = (uint8_t)'\n';
                        continue;
                    }
                    if (c == 'r') {
                        data[out_len++] = (uint8_t)'\r';
                        continue;
                    }
                    if (c == 't') {
                        data[out_len++] = (uint8_t)'\t';
                        continue;
                    }
                    if (c == 'b') {
                        data[out_len++] = (uint8_t)'\b';
                        continue;
                    }
                    if (c == 'a') {
                        data[out_len++] = (uint8_t)'\a';
                        continue;
                    }
                    if (c == 'f') {
                        data[out_len++] = (uint8_t)'\f';
                        continue;
                    }
                    if (c == 'v') {
                        data[out_len++] = (uint8_t)'\v';
                        continue;
                    }
                    if (c == '\\' || c == '"' || c == '\'') {
                        data[out_len++] = (uint8_t)c;
                        continue;
                    }
                    if (c == '0') {
                        data[out_len++] = 0u;
                        continue;
                    }
                    if (c == 'x') {
                        (void)parse_hex_digit(src[i], &hi);
                        (void)parse_hex_digit(src[i + 1u], &lo);
                        i += 2u;
                        data[out_len++] = (uint8_t)((hi << 4) | lo);
                        continue;
                    }
                }
                data[out_len++] = (uint8_t)c;
            }

            tok.kind = TK_STR;
            tok.ptr = src + start;
            tok.len = i - start;
            tok.str_data = data;
            tok.str_len = out_len;
            if (push_token(out, &tok) != 0 ||
                (g_mcc_trace && mcc_trace_source_integrity("string", src, len, i, out) != 0)) {
                return -1;
            }
            continue;
        }

        if (i + 2u < len) {
            if ((src[i] == '.' && src[i + 1u] == '.' && src[i + 2u] == '.') ||
                (src[i] == '<' && src[i + 1u] == '<' && src[i + 2u] == '=') ||
                (src[i] == '>' && src[i + 1u] == '>' && src[i + 2u] == '=')) {
                tok.kind = TK_PUNC;
                tok.len = 3u;
                if (push_token(out, &tok) != 0 ||
                    (g_mcc_trace && mcc_trace_source_integrity("punct3", src, len, i + 3u, out) != 0)) {
                    return -1;
                }
                i += 3u;
                continue;
            }
        }

        if (i + 1u < len) {
            if ((src[i] == '=' && src[i + 1u] == '=') ||
                (src[i] == '!' && src[i + 1u] == '=') ||
                (src[i] == '<' && src[i + 1u] == '=') ||
                (src[i] == '>' && src[i + 1u] == '=') ||
                (src[i] == '<' && src[i + 1u] == '<') ||
                (src[i] == '>' && src[i + 1u] == '>') ||
                (src[i] == '&' && src[i + 1u] == '&') ||
                (src[i] == '|' && src[i + 1u] == '|') ||
                (src[i] == '+' && src[i + 1u] == '+') ||
                (src[i] == '-' && src[i + 1u] == '-') ||
                (src[i] == '-' && src[i + 1u] == '>') ||
                (src[i] == '+' && src[i + 1u] == '=') ||
                (src[i] == '-' && src[i + 1u] == '=') ||
                (src[i] == '*' && src[i + 1u] == '=') ||
                (src[i] == '/' && src[i + 1u] == '=') ||
                (src[i] == '%' && src[i + 1u] == '=') ||
                (src[i] == '&' && src[i + 1u] == '=') ||
                (src[i] == '|' && src[i + 1u] == '=') ||
                (src[i] == '^' && src[i + 1u] == '=')) {
                tok.kind = TK_PUNC;
                tok.len = 2u;
                if (push_token(out, &tok) != 0 ||
                    (g_mcc_trace && mcc_trace_source_integrity("punct2", src, len, i + 2u, out) != 0)) {
                    return -1;
                }
                i += 2u;
                continue;
            }
        }

        if (src[i] == '+' || src[i] == '-' || src[i] == '*' || src[i] == '/' || src[i] == '%' ||
            src[i] == '(' || src[i] == ')' || src[i] == '{' || src[i] == '}' || src[i] == ';' ||
            src[i] == ',' || src[i] == '=' || src[i] == '<' || src[i] == '>' || src[i] == '!' ||
            src[i] == '[' || src[i] == ']' || src[i] == '&' || src[i] == '?' || src[i] == ':' ||
            src[i] == '.' || src[i] == '|' || src[i] == '~' || src[i] == '^') {
            tok.kind = TK_PUNC;
            tok.len = 1u;
            if (push_token(out, &tok) != 0 ||
                (g_mcc_trace && mcc_trace_source_integrity("punct1", src, len, i + 1u, out) != 0)) {
                return -1;
            }
            i++;
            continue;
        }

        mya_puts("mcc: tokenizer: unsupported character: ");
        {
            char tmp[2];
            tmp[0] = src[i];
            tmp[1] = '\0';
            mya_puts(tmp);
            mya_puts(" byte=");
            mya_put_u32((uint32_t)(uint8_t)src[i]);
            mya_puts(" offset=");
            mya_put_u32(i);
            if ((uint8_t)src[i] == 0u) {
                mya_puts(" tokens=");
                mya_put_u32(out->count);
                mya_puts(" str_len=");
                mya_put_u32(out->str_arena_len);
                mya_puts(" str_cap=");
                mya_put_u32(out->str_arena_cap);
            }
            mya_puts("\n");
        }
        return -1;
    }

    {
        token_t eof_tok;
        eof_tok.kind = TK_EOF;
        eof_tok.ptr = src + len;
        eof_tok.len = 0u;
        eof_tok.num = 0;
        eof_tok.unum = 0u;
        eof_tok.str_data = NULL;
        eof_tok.str_len = 0u;
        eof_tok.kw = 0u;
        if (push_token(out, &eof_tok) != 0 ||
            (g_mcc_trace && mcc_trace_source_integrity("eof", src, len, len, out) != 0)) {
            return -1;
        }
    }

    return 0;
}

static token_t* parser_peek(parser_t* p) {
    return &p->toks[p->pos];
}

static int parser_at_eof(parser_t* p) {
    return parser_peek(p)->kind == TK_EOF;
}

static int token_is_punc(token_t* tok, const char* text) {
    uint32_t n = 0u;
    if (tok->kind != TK_PUNC) {
        return 0;
    }
    while (text[n] != '\0') {
        n++;
    }
    if (tok->len != n) {
        return 0;
    }
    return str_eq_n(tok->ptr, text, n);
}

static int token_is_kw(token_t* tok, uint8_t kw) {
    return tok && tok->kind == TK_KW && tok->kw == kw;
}

static int token_is_ident_text(token_t* tok, const char* text) {
    uint32_t n = 0u;
    if (!tok || tok->kind != TK_IDENT) {
        return 0;
    }
    while (text[n] != '\0') {
        n++;
    }
    return tok->len == n && str_eq_n(tok->ptr, text, n);
}

static int token_is_type_modifier_ident(token_t* tok) {
    return token_is_ident_text(tok, "unsigned") ||
           token_is_ident_text(tok, "signed") ||
           token_is_ident_text(tok, "long") ||
           token_is_ident_text(tok, "short");
}

static int token_is_macro_style_ident(token_t* tok) {
    uint8_t saw_alpha = 0u;
    if (!tok || tok->kind != TK_IDENT || tok->len == 0u) {
        return 0;
    }
    for (uint32_t i = 0u; i < tok->len; i++) {
        char c = tok->ptr[i];
        if (c >= 'a' && c <= 'z') {
            return 0;
        }
        if (c >= 'A' && c <= 'Z') {
            saw_alpha = 1u;
            continue;
        }
        if ((c >= '0' && c <= '9') || c == '_') {
            continue;
        }
        return 0;
    }
    return saw_alpha ? 1 : 0;
}

static uint32_t token_builtin_type_size(token_t* tok) {
    if (!tok || tok->kind != TK_IDENT) {
        return 0u;
    }
    if (tok->len == 6u && str_eq_n(tok->ptr, "size_t", 6u)) {
        return 8u;
    }
    if (tok->len == 9u && str_eq_n(tok->ptr, "uintptr_t", 9u)) {
        return 8u;
    }
    if (tok->len == 17u && str_eq_n(tok->ptr, "__builtin_va_list", 17u)) {
        return 8u;
    }
    if (tok->len == 6u && str_eq_n(tok->ptr, "int8_t", 6u)) {
        return 1u;
    }
    if (tok->len == 7u && str_eq_n(tok->ptr, "uint8_t", 7u)) {
        return 1u;
    }
    if (tok->len == 7u && str_eq_n(tok->ptr, "int16_t", 7u)) {
        return 2u;
    }
    if (tok->len == 7u && str_eq_n(tok->ptr, "int32_t", 7u)) {
        return 4u;
    }
    if (tok->len == 7u && str_eq_n(tok->ptr, "int64_t", 7u)) {
        return 8u;
    }
    if (tok->len == 8u && str_eq_n(tok->ptr, "uint16_t", 8u)) {
        return 2u;
    }
    if (tok->len == 8u && str_eq_n(tok->ptr, "uint32_t", 8u)) {
        return 4u;
    }
    if (tok->len == 8u && str_eq_n(tok->ptr, "uint64_t", 8u)) {
        return 8u;
    }
    if (tok->len == 18u && str_eq_n(tok->ptr, "myaos_sched_info_t", 18u)) {
        return 24u;
    }
    if (tok->len == 15u && str_eq_n(tok->ptr, "myaos_meminfo_t", 15u)) {
        return 112u;
    }
    if (tok->len == 17u && str_eq_n(tok->ptr, "myaos_proc_info_t", 17u)) {
        return 96u;
    }
    if (tok->len == 14u && str_eq_n(tok->ptr, "myaos_dirent_t", 14u)) {
        return 40u;
    }
    if (tok->len == 17u && str_eq_n(tok->ptr, "myaos_swap_info_t", 17u)) {
        return 40u;
    }
    if (tok->len == 18u && str_eq_n(tok->ptr, "myaos_mount_info_t", 18u)) {
        return 200u;
    }
    if (tok->len == 17u && str_eq_n(tok->ptr, "myaos_disk_info_t", 17u)) {
        return 88u;
    }
    if (tok->len == 19u && str_eq_n(tok->ptr, "myaos_device_info_t", 19u)) {
        return 56u;
    }
    return 0u;
}

static uint8_t token_builtin_type_is_signed(token_t* tok) {
    if (!tok || tok->kind != TK_IDENT) {
        return 0u;
    }
    if ((tok->len == 6u && str_eq_n(tok->ptr, "int8_t", 6u)) ||
        (tok->len == 7u && str_eq_n(tok->ptr, "int16_t", 7u)) ||
        (tok->len == 7u && str_eq_n(tok->ptr, "int32_t", 7u)) ||
        (tok->len == 7u && str_eq_n(tok->ptr, "int64_t", 7u))) {
        return 1u;
    }
    return 0u;
}

static int token_is_builtin_type(token_t* tok) {
    return token_builtin_type_size(tok) != 0u;
}

static uint32_t token_builtin_struct_id(token_t* tok) {
    if (!tok || tok->kind != TK_IDENT) {
        return STRUCT_NONE;
    }
    if (tok->len == 18u && str_eq_n(tok->ptr, "myaos_sched_info_t", 18u)) {
        return STRUCT_SCHED_INFO;
    }
    if (tok->len == 15u && str_eq_n(tok->ptr, "myaos_meminfo_t", 15u)) {
        return STRUCT_MEMINFO;
    }
    if (tok->len == 17u && str_eq_n(tok->ptr, "myaos_proc_info_t", 17u)) {
        return STRUCT_PROC_INFO;
    }
    if (tok->len == 14u && str_eq_n(tok->ptr, "myaos_dirent_t", 14u)) {
        return STRUCT_DIRENT;
    }
    if (tok->len == 17u && str_eq_n(tok->ptr, "myaos_swap_info_t", 17u)) {
        return STRUCT_SWAP_INFO;
    }
    if (tok->len == 18u && str_eq_n(tok->ptr, "myaos_mount_info_t", 18u)) {
        return STRUCT_MOUNT_INFO;
    }
    if (tok->len == 17u && str_eq_n(tok->ptr, "myaos_disk_info_t", 17u)) {
        return STRUCT_DISK_INFO;
    }
    if (tok->len == 19u && str_eq_n(tok->ptr, "myaos_device_info_t", 19u)) {
        return STRUCT_DEVICE_INFO;
    }
    return STRUCT_NONE;
}

static int token_builtin_const_u32(token_t* tok, uint32_t* out) {
    if (!tok || !out || tok->kind != TK_IDENT) {
        return 0;
    }
    if (tok->len == 14u && str_eq_n(tok->ptr, "MYAOS_PATH_MAX", 14u)) {
        *out = 128u;
        return 1;
    }
    if (tok->len == 14u && str_eq_n(tok->ptr, "MYAOS_NAME_MAX", 14u)) {
        *out = 32u;
        return 1;
    }
    if (tok->len == 17u && str_eq_n(tok->ptr, "MYAOS_ABI_VERSION", 17u)) {
        *out = 11500u;
        return 1;
    }
    if (tok->len == 12u && str_eq_n(tok->ptr, "CAT_BUF_SIZE", 12u)) {
        *out = 2048u;
        return 1;
    }
    if (tok->len == 4u && str_eq_n(tok->ptr, "NULL", 4u)) {
        *out = 0u;
        return 1;
    }
    if (tok->len == 8u && str_eq_n(tok->ptr, "SIZE_MAX", 8u)) {
        *out = 0xFFFFFFFFu;
        return 1;
    }
    if (tok->len == 16u && str_eq_n(tok->ptr, "__ATOMIC_SEQ_CST", 16u)) {
        *out = 5u;
        return 1;
    }
    if (tok->len == 16u && str_eq_n(tok->ptr, "__ATOMIC_RELAXED", 16u)) {
        *out = 0u;
        return 1;
    }
    if (tok->len == 16u && str_eq_n(tok->ptr, "__ATOMIC_CONSUME", 16u)) {
        *out = 1u;
        return 1;
    }
    if (tok->len == 16u && str_eq_n(tok->ptr, "__ATOMIC_ACQUIRE", 16u)) {
        *out = 2u;
        return 1;
    }
    if (tok->len == 16u && str_eq_n(tok->ptr, "__ATOMIC_RELEASE", 16u)) {
        *out = 3u;
        return 1;
    }
    if (tok->len == 16u && str_eq_n(tok->ptr, "__ATOMIC_ACQ_REL", 16u)) {
        *out = 4u;
        return 1;
    }
    if (tok->len == 13u && str_eq_n(tok->ptr, "PROC_LIST_MAX", 13u)) {
        *out = 64u;
        return 1;
    }
    if (tok->len == 15u && str_eq_n(tok->ptr, "WAIT_POLL_TICKS", 15u)) {
        *out = 400u;
        return 1;
    }
    if (tok->len == 22u && str_eq_n(tok->ptr, "MYAOS_MEM_MAP_WRITABLE", 22u)) {
        *out = 1u;
        return 1;
    }
    if (tok->len == 23u && str_eq_n(tok->ptr, "MYAOS_SYS_CONSOLE_WRITE", 23u)) {
        *out = SYSCALL_CONSOLE_WRITE;
        return 1;
    }
    if (tok->len == 10u && str_eq_n(tok->ptr, "WC_BUF_MAX", 10u)) {
        *out = 65536u;
        return 1;
    }
    if (tok->len == 12u && str_eq_n(tok->ptr, "HEAD_BUF_MAX", 12u)) {
        *out = 65536u;
        return 1;
    }
    if (tok->len == 14u && str_eq_n(tok->ptr, "SWAPCHECK_SIZE", 14u)) {
        *out = 4096u;
        return 1;
    }
    if (tok->len == 12u && str_eq_n(tok->ptr, "GREP_BUF_MAX", 12u)) {
        *out = 65536u;
        return 1;
    }
    if (tok->len == 8u && str_eq_n(tok->ptr, "LIST_MAX", 8u)) {
        *out = 256u;
        return 1;
    }
    if (tok->len == 17u && str_eq_n(tok->ptr, "WHICH_MAX_ENTRIES", 17u)) {
        *out = 128u;
        return 1;
    }
    if (tok->len == 13u && str_eq_n(tok->ptr, "DF_MAX_MOUNTS", 13u)) {
        *out = 32u;
        return 1;
    }
    if (tok->len == 12u && str_eq_n(tok->ptr, "DF_MAX_DISKS", 12u)) {
        *out = 16u;
        return 1;
    }
    if (tok->len == 11u && str_eq_n(tok->ptr, "DU_LIST_MAX", 11u)) {
        *out = 64u;
        return 1;
    }
    if (tok->len == 12u && str_eq_n(tok->ptr, "DU_MAX_DEPTH", 12u)) {
        *out = 32u;
        return 1;
    }
    if (tok->len == 15u && str_eq_n(tok->ptr, "ATTACH_DISK_MAX", 15u)) {
        *out = 16u;
        return 1;
    }
    if (tok->len == 16u && str_eq_n(tok->ptr, "FBINFO_VALUE_MAX", 16u)) {
        *out = 2048u;
        return 1;
    }
    if (tok->len == 13u && str_eq_n(tok->ptr, "FIND_LIST_MAX", 13u)) {
        *out = 64u;
        return 1;
    }
    if (tok->len == 14u && str_eq_n(tok->ptr, "FIND_MAX_DEPTH", 14u)) {
        *out = 24u;
        return 1;
    }
    if (tok->len == 7u && str_eq_n(tok->ptr, "MSG_MAX", 7u)) {
        *out = 128u;
        return 1;
    }
    if (tok->len == 8u && str_eq_n(tok->ptr, "SHM_SIZE", 8u)) {
        *out = 128u;
        return 1;
    }
    if (tok->len == 21u && str_eq_n(tok->ptr, "MYAOS_INVALID_DISK_ID", 21u)) {
        *out = 0xFFFFFFFFu;
        return 1;
    }
    if (tok->len == 15u && str_eq_n(tok->ptr, "MYAOS_NODE_FILE", 15u)) {
        *out = 1u;
        return 1;
    }
    if (tok->len == 14u && str_eq_n(tok->ptr, "MYAOS_NODE_DIR", 14u)) {
        *out = 2u;
        return 1;
    }
    if (tok->len == 16u && str_eq_n(tok->ptr, "MYAOS_NODE_MOUNT", 16u)) {
        *out = 3u;
        return 1;
    }
    return 0;
}

static int token_builtin_const_u64(token_t* tok, uint64_t* out) {
    uint32_t value32;
    if (!tok || !out || tok->kind != TK_IDENT) {
        return 0;
    }
    if (tok->len == 10u && str_eq_n(tok->ptr, "UINT64_MAX", 10u)) {
        *out = ~0ULL;
        return 1;
    }
    if (token_builtin_const_u32(tok, &value32)) {
        *out = value32;
        return 1;
    }
    return 0;
}

static int token_builtin_const_str(token_t* tok, const uint8_t** out_data, uint32_t* out_len) {
    static const uint8_t shm_name[] = "shmcheck";
    if (!tok || !out_data || !out_len || tok->kind != TK_IDENT) {
        return 0;
    }
    if (tok->len == 8u && str_eq_n(tok->ptr, "SHM_NAME", 8u)) {
        *out_data = shm_name;
        *out_len = 8u;
        return 1;
    }
    return 0;
}

static int parser_user_type_info(
    parser_t* p,
    token_t* tok,
    uint32_t* out_size,
    uint32_t* out_struct_id,
    uint8_t* out_pointer_level
) {
    if (!p || !tok || tok->kind != TK_IDENT) {
        return 0;
    }
    for (uint32_t i = 0u; i < p->user_type_count; i++) {
        if (tok->len == p->user_types[i].name_len && str_eq_n(tok->ptr, p->user_types[i].name, tok->len)) {
            if (p->user_types[i].size == 0u) {
                return 0;
            }
            if (out_size) {
                *out_size = p->user_types[i].size;
            }
            if (out_struct_id) {
                *out_struct_id = p->user_types[i].struct_id;
            }
            if (out_pointer_level) {
                *out_pointer_level = p->user_types[i].pointer_level;
            }
            return 1;
        }
    }
    return 0;
}

static int parser_user_type_size(parser_t* p, token_t* tok, uint32_t* out_size) {
    return parser_user_type_info(p, tok, out_size, NULL, NULL);
}

static int parser_find_user_type_name(parser_t* p, token_t* tok) {
    if (!p || !tok || tok->kind != TK_IDENT) {
        return -1;
    }
    for (uint32_t i = 0u; i < p->user_type_count; i++) {
        if (tok->len == p->user_types[i].name_len && str_eq_n(tok->ptr, p->user_types[i].name, tok->len)) {
            return (int)i;
        }
    }
    return -1;
}

static int parser_find_user_type_tag(parser_t* p, token_t* tok) {
    if (!p || !tok || tok->kind != TK_IDENT) {
        return -1;
    }
    for (uint32_t i = 0u; i < p->user_type_count; i++) {
        if (tok->len == p->user_types[i].tag_name_len &&
            str_eq_n(tok->ptr, p->user_types[i].tag_name, tok->len)) {
            return (int)i;
        }
    }
    return -1;
}

static uint32_t parser_user_struct_size_by_id(parser_t* p, uint32_t struct_id) {
    if (!p || struct_id < STRUCT_USER_BASE) {
        return 0u;
    }
    for (uint32_t i = 0u; i < p->user_type_count; i++) {
        if (p->user_types[i].struct_id == struct_id) {
            return p->user_types[i].size;
        }
    }
    return 0u;
}

static int parser_add_user_type_full(
    parser_t* p,
    token_t* tok,
    uint32_t size,
    uint32_t elem_size,
    uint32_t base_elem_size,
    uint8_t is_signed,
    uint8_t pointer_level,
    uint8_t is_array
) {
    if (!p || !tok || tok->kind != TK_IDENT || size == 0u) {
        return -1;
    }
    if (tok->len + 1u > MCC_MAX_LOCAL_NAME) {
        mya_putln("mcc: typedef name too long");
        return -1;
    }
    if (parser_user_type_size(p, tok, NULL)) {
        return 0;
    }
    if (p->user_type_count >= MCC_MAX_USER_TYPES) {
        mya_putln("mcc: too many typedef names");
        return -1;
    }
    copy_text(p->user_types[p->user_type_count].name, MCC_MAX_LOCAL_NAME, tok->ptr, tok->len);
    p->user_types[p->user_type_count].name_len = tok->len;
    p->user_types[p->user_type_count].tag_name_len = 0u;
    p->user_types[p->user_type_count].size = size;
    p->user_types[p->user_type_count].struct_id = STRUCT_NONE;
    p->user_types[p->user_type_count].field_count = 0u;
    p->user_types[p->user_type_count].elem_size = elem_size == 0u ? size : elem_size;
    p->user_types[p->user_type_count].base_elem_size =
        base_elem_size == 0u ? p->user_types[p->user_type_count].elem_size : base_elem_size;
    p->user_types[p->user_type_count].is_signed = is_signed ? 1u : 0u;
    p->user_types[p->user_type_count].pointer_level = pointer_level;
    p->user_types[p->user_type_count].is_array = is_array ? 1u : 0u;
    p->user_type_count++;
    return 0;
}

static int parser_add_user_type_ex(parser_t* p, token_t* tok, uint32_t size, uint8_t pointer_level, uint8_t is_signed) {
    return parser_add_user_type_full(p, tok, size, size, size, is_signed, pointer_level, 0u);
}

static int parser_add_user_array_type(
    parser_t* p,
    token_t* tok,
    uint32_t size,
    uint32_t elem_size,
    uint32_t base_elem_size,
    uint8_t is_signed
) {
    return parser_add_user_type_full(p, tok, size, elem_size, base_elem_size, is_signed, 0u, 1u);
}

static int parser_add_user_type(parser_t* p, token_t* tok, uint32_t size) {
    return parser_add_user_type_ex(p, tok, size, 0u, 1u);
}

static int parser_add_user_struct_type(
    parser_t* p,
    token_t* tok,
    token_t* tag_tok,
    uint32_t size,
    const user_field_t* fields,
    uint32_t field_count
) {
    user_type_t* ty;
    if (!p || !tok || tok->kind != TK_IDENT || size == 0u || field_count > MCC_MAX_USER_FIELDS) {
        return -1;
    }
    if (tok->len + 1u > MCC_MAX_LOCAL_NAME) {
        mya_putln("mcc: typedef name too long");
        return -1;
    }
    if (parser_find_user_type_name(p, tok) >= 0) {
        return 0;
    }
    if (p->user_type_count >= MCC_MAX_USER_TYPES) {
        mya_putln("mcc: too many typedef names");
        return -1;
    }
    ty = &p->user_types[p->user_type_count];
    copy_text(ty->name, MCC_MAX_LOCAL_NAME, tok->ptr, tok->len);
    ty->name_len = tok->len;
    if (tag_tok && tag_tok->kind == TK_IDENT) {
        copy_text(ty->tag_name, MCC_MAX_LOCAL_NAME, tag_tok->ptr, tag_tok->len);
        ty->tag_name_len = tag_tok->len;
    } else {
        ty->tag_name_len = 0u;
    }
    ty->size = size;
    ty->struct_id = STRUCT_USER_BASE + p->user_type_count;
    ty->field_count = field_count;
    ty->elem_size = size;
    ty->base_elem_size = size;
    ty->is_signed = 0u;
    ty->pointer_level = 0u;
    ty->is_array = 0u;
    for (uint32_t i = 0u; i < field_count; i++) {
        ty->fields[i] = fields[i];
    }
    p->user_type_count++;
    return 0;
}

static int parser_add_incomplete_struct_alias(parser_t* p, token_t* alias, token_t* tag_tok) {
    user_type_t* ty;
    if (!p || !alias || alias->kind != TK_IDENT || !tag_tok || tag_tok->kind != TK_IDENT) {
        return -1;
    }
    if (alias->len + 1u > MCC_MAX_LOCAL_NAME || tag_tok->len + 1u > MCC_MAX_LOCAL_NAME) {
        mya_putln("mcc: typedef name too long");
        return -1;
    }
    if (parser_find_user_type_name(p, alias) >= 0) {
        return 0;
    }
    if (p->user_type_count >= MCC_MAX_USER_TYPES) {
        mya_putln("mcc: too many typedef names");
        return -1;
    }
    ty = &p->user_types[p->user_type_count];
    copy_text(ty->name, MCC_MAX_LOCAL_NAME, alias->ptr, alias->len);
    copy_text(ty->tag_name, MCC_MAX_LOCAL_NAME, tag_tok->ptr, tag_tok->len);
    ty->name_len = alias->len;
    ty->tag_name_len = tag_tok->len;
    ty->size = 0u;
    ty->struct_id = STRUCT_USER_BASE + p->user_type_count;
    ty->field_count = 0u;
    ty->elem_size = 0u;
    ty->base_elem_size = 0u;
    ty->is_signed = 0u;
    ty->pointer_level = 0u;
    ty->is_array = 0u;
    p->user_type_count++;
    return 0;
}

static int parser_add_anonymous_aggregate_type(
    parser_t* p,
    uint32_t size,
    const user_field_t* fields,
    uint32_t field_count,
    uint32_t* out_struct_id
) {
    user_type_t* ty;
    if (!p || size == 0u || !fields || field_count > MCC_MAX_USER_FIELDS || !out_struct_id) {
        return -1;
    }
    if (p->user_type_count >= MCC_MAX_USER_TYPES) {
        mya_putln("mcc: too many typedef names");
        return -1;
    }
    ty = &p->user_types[p->user_type_count];
    ty->name[0] = '\0';
    ty->tag_name[0] = '\0';
    ty->name_len = 0u;
    ty->tag_name_len = 0u;
    ty->size = size;
    ty->struct_id = STRUCT_USER_BASE + p->user_type_count;
    ty->field_count = field_count;
    ty->elem_size = size;
    ty->base_elem_size = size;
    ty->is_signed = 0u;
    ty->pointer_level = 0u;
    ty->is_array = 0u;
    for (uint32_t i = 0u; i < field_count; i++) {
        ty->fields[i] = fields[i];
    }
    *out_struct_id = ty->struct_id;
    p->user_type_count++;
    return 0;
}

static int parser_define_struct_tag(
    parser_t* p,
    token_t* tag_tok,
    uint32_t size,
    const user_field_t* fields,
    uint32_t field_count
) {
    uint8_t updated = 0u;
    if (!p || !tag_tok || tag_tok->kind != TK_IDENT || size == 0u || field_count > MCC_MAX_USER_FIELDS) {
        return -1;
    }
    for (uint32_t i = 0u; i < p->user_type_count; i++) {
        user_type_t* ty = &p->user_types[i];
        if (ty->tag_name_len != tag_tok->len || !str_eq_n(ty->tag_name, tag_tok->ptr, tag_tok->len)) {
            continue;
        }
        ty->size = size;
        ty->field_count = field_count;
        ty->elem_size = size;
        ty->base_elem_size = size;
        ty->is_signed = 0u;
        ty->is_array = 0u;
        for (uint32_t j = 0u; j < field_count; j++) {
            ty->fields[j] = fields[j];
        }
        updated = 1u;
    }
    if (!updated) {
        if (p->user_type_count >= MCC_MAX_USER_TYPES) {
            mya_putln("mcc: too many typedef names");
            return -1;
        }
        copy_text(p->user_types[p->user_type_count].name, MCC_MAX_LOCAL_NAME, tag_tok->ptr, tag_tok->len);
        copy_text(p->user_types[p->user_type_count].tag_name, MCC_MAX_LOCAL_NAME, tag_tok->ptr, tag_tok->len);
        p->user_types[p->user_type_count].name_len = tag_tok->len;
        p->user_types[p->user_type_count].tag_name_len = tag_tok->len;
        p->user_types[p->user_type_count].size = size;
        p->user_types[p->user_type_count].struct_id = STRUCT_USER_BASE + p->user_type_count;
        p->user_types[p->user_type_count].field_count = field_count;
        p->user_types[p->user_type_count].elem_size = size;
        p->user_types[p->user_type_count].base_elem_size = size;
        p->user_types[p->user_type_count].is_signed = 0u;
        p->user_types[p->user_type_count].pointer_level = 0u;
        p->user_types[p->user_type_count].is_array = 0u;
        for (uint32_t j = 0u; j < field_count; j++) {
            p->user_types[p->user_type_count].fields[j] = fields[j];
        }
        p->user_type_count++;
    }
    return 0;
}

static int parser_find_user_const(parser_t* p, token_t* tok) {
    if (!p || !tok || tok->kind != TK_IDENT) {
        return -1;
    }
    for (uint32_t i = 0u; i < p->user_const_count; i++) {
        if (tok->len == p->user_consts[i].name_len && str_eq_n(tok->ptr, p->user_consts[i].name, tok->len)) {
            return (int)i;
        }
    }
    return -1;
}

static int parser_user_const_u64(parser_t* p, token_t* tok, uint64_t* out) {
    int idx = parser_find_user_const(p, tok);
    if (idx < 0 || p->user_consts[(uint32_t)idx].is_string) {
        return 0;
    }
    if (out) {
        *out = p->user_consts[(uint32_t)idx].value;
    }
    return 1;
}

static int parser_user_const_str(parser_t* p, token_t* tok, const uint8_t** out_data, uint32_t* out_len) {
    int idx = parser_find_user_const(p, tok);
    if (idx < 0 || !p->user_consts[(uint32_t)idx].is_string) {
        return 0;
    }
    if (out_data) {
        *out_data = p->user_consts[(uint32_t)idx].str_data;
    }
    if (out_len) {
        *out_len = p->user_consts[(uint32_t)idx].str_len;
    }
    return 1;
}

static int parser_add_user_const(parser_t* p, token_t* tok, uint64_t value) {
    uint64_t existing = 0u;
    int existing_idx;
    if (!p || !tok || tok->kind != TK_IDENT) {
        return -1;
    }
    if (tok->len + 1u > MCC_MAX_LOCAL_NAME) {
        mya_putln("mcc: enum constant name too long");
        return -1;
    }
    existing_idx = parser_find_user_const(p, tok);
    if (existing_idx >= 0) {
        if (!p->user_consts[(uint32_t)existing_idx].is_string) {
            existing = p->user_consts[(uint32_t)existing_idx].value;
            if (existing == value) {
                return 0;
            }
        }
        mya_putln("mcc: duplicate enum constant");
        return -1;
    }
    if (p->user_const_count >= MCC_MAX_USER_CONSTS) {
        mya_putln("mcc: too many enum constants");
        return -1;
    }
    copy_text(p->user_consts[p->user_const_count].name, MCC_MAX_LOCAL_NAME, tok->ptr, tok->len);
    p->user_consts[p->user_const_count].name_len = tok->len;
    p->user_consts[p->user_const_count].value = value;
    p->user_consts[p->user_const_count].str_data = NULL;
    p->user_consts[p->user_const_count].str_len = 0u;
    p->user_consts[p->user_const_count].is_string = 0u;
    p->user_const_count++;
    return 0;
}

static int parser_add_user_const_str(parser_t* p, token_t* tok, uint8_t* data, uint32_t len) {
    int existing_idx;
    if (!p || !tok || tok->kind != TK_IDENT || !data) {
        return -1;
    }
    if (tok->len + 1u > MCC_MAX_LOCAL_NAME) {
        mya_putln("mcc: string constant name too long");
        return -1;
    }
    existing_idx = parser_find_user_const(p, tok);
    if (existing_idx >= 0) {
        user_const_t* existing = &p->user_consts[(uint32_t)existing_idx];
        if (existing->is_string && existing->str_len == len) {
            uint8_t same = 1u;
            for (uint32_t i = 0u; i < len; i++) {
                if (existing->str_data[i] != data[i]) {
                    same = 0u;
                    break;
                }
            }
            if (same) {
                mya_free(data);
                return 0;
            }
        }
        mya_free(data);
        mya_putln("mcc: duplicate string constant");
        return -1;
    }
    if (p->user_const_count >= MCC_MAX_USER_CONSTS) {
        mya_free(data);
        mya_putln("mcc: too many constants");
        return -1;
    }
    copy_text(p->user_consts[p->user_const_count].name, MCC_MAX_LOCAL_NAME, tok->ptr, tok->len);
    p->user_consts[p->user_const_count].name_len = tok->len;
    p->user_consts[p->user_const_count].value = 0u;
    p->user_consts[p->user_const_count].str_data = data;
    p->user_consts[p->user_const_count].str_len = len;
    p->user_consts[p->user_const_count].is_string = 1u;
    p->user_const_count++;
    return 0;
}

static int parser_find_global(parser_t* p, const char* name, uint32_t name_len);
static mcc_function_t* parser_current_function(parser_t* p);
static int parser_find_local(parser_t* p, const char* name, uint32_t name_len);
static int parser_parse_const_u64(parser_t* p, uint64_t* out);
static int parser_load_source_defines(parser_t* p, const char* src, uint32_t len);

static int token_is_const_cast_type(parser_t* p, token_t* tok) {
    if (!tok) {
        return 0;
    }
    if (tok->kind == TK_KW &&
        (tok->kw == KW_INT || tok->kw == KW_CHAR || tok->kw == KW_VOID || tok->kw == KW_CONST ||
         tok->kw == KW_VOLATILE)) {
        return 1;
    }
    if (tok->kind == TK_IDENT &&
        (token_is_ident_text(tok, "register") || token_is_type_modifier_ident(tok) || token_is_builtin_type(tok) ||
         parser_find_user_type_name(p, tok) >= 0)) {
        return 1;
    }
    return 0;
}

static int parser_skip_const_cast(parser_t* p) {
    uint32_t save_pos;
    uint8_t saw_type = 0u;
    if (!token_is_punc(parser_peek(p), "(")) {
        return 0;
    }
    save_pos = p->pos;
    p->pos++;
    while (token_is_const_cast_type(p, parser_peek(p))) {
        saw_type = 1u;
        p->pos++;
    }
    while (token_is_punc(parser_peek(p), "*")) {
        saw_type = 1u;
        p->pos++;
        while (parser_peek(p)->kind == TK_KW &&
               (parser_peek(p)->kw == KW_CONST || parser_peek(p)->kw == KW_VOLATILE)) {
            p->pos++;
        }
    }
    if (!saw_type || !token_is_punc(parser_peek(p), ")")) {
        p->pos = save_pos;
        return 0;
    }
    p->pos++;
    return 1;
}

static int parser_parse_const_sizeof_u64(parser_t* p, uint64_t* out) {
    token_t* tok;
    if (!out || !token_is_punc(parser_peek(p), "(")) {
        return -1;
    }
    p->pos++;
    tok = parser_peek(p);
    if (tok->kind == TK_IDENT) {
        int local_idx = parser_find_local(p, tok->ptr, tok->len);
        if (local_idx >= 0) {
            mcc_function_t* fn = parser_current_function(p);
            local_t* local;
            uint64_t size;
            uint32_t elem_size;
            uint8_t pointer_level;
            uint8_t is_array;

            if (!fn || (uint32_t)local_idx >= fn->local_count) {
                return -1;
            }
            local = &fn->locals[local_idx];
            size = local->size;
            elem_size = local->elem_size;
            pointer_level = local->pointer_level;
            is_array = local->is_array;
            p->pos++;
            while (token_is_punc(parser_peek(p), "[")) {
                uint64_t ignored_index;
                p->pos++;
                if (parser_parse_const_u64(p, &ignored_index) != 0 ||
                    !token_is_punc(parser_peek(p), "]")) {
                    return -1;
                }
                p->pos++;
                (void)ignored_index;
                if ((!is_array && pointer_level == 0u) || elem_size == 0u) {
                    return -1;
                }
                size = elem_size;
                is_array = 0u;
                if (pointer_level > 0u) {
                    pointer_level--;
                }
            }
            if (!token_is_punc(parser_peek(p), ")")) {
                return -1;
            }
            p->pos++;
            *out = size;
            return 0;
        }
        int global_idx = parser_find_global(p, tok->ptr, tok->len);
        if (global_idx >= 0 && (uint32_t)global_idx < p->global_count) {
            mcc_global_t* glob = &p->globals[(uint32_t)global_idx];
            uint64_t size = glob->size;
            p->pos++;
            while (token_is_punc(parser_peek(p), "[")) {
                uint64_t ignored_index;
                p->pos++;
                if (parser_parse_const_u64(p, &ignored_index) != 0 ||
                    !token_is_punc(parser_peek(p), "]")) {
                    return -1;
                }
                p->pos++;
                (void)ignored_index;
                size = glob->elem_size;
            }
            if (!token_is_punc(parser_peek(p), ")")) {
                return -1;
            }
            p->pos++;
            *out = size;
            return 0;
        }
        if (token_is_builtin_type(tok)) {
            uint64_t size = token_builtin_type_size(tok);
            p->pos++;
            while (token_is_punc(parser_peek(p), "*")) {
                size = 8u;
                p->pos++;
            }
            if (!token_is_punc(parser_peek(p), ")")) {
                return -1;
            }
            p->pos++;
            *out = size;
            return 0;
        }
    }
    if (tok->kind == TK_KW && (tok->kw == KW_INT || tok->kw == KW_CHAR || tok->kw == KW_VOID)) {
        uint64_t size = tok->kw == KW_CHAR ? 1u : (tok->kw == KW_VOID ? 1u : 8u);
        p->pos++;
        while (token_is_punc(parser_peek(p), "*")) {
            size = 8u;
            p->pos++;
        }
        if (!token_is_punc(parser_peek(p), ")")) {
            return -1;
        }
        p->pos++;
        *out = size;
        return 0;
    }
    return -1;
}

static int parser_parse_const_atom_u64(parser_t* p, uint64_t* out) {
    token_t* tok = parser_peek(p);
    if (!out) {
        return -1;
    }
    if (tok->kind == TK_NUM) {
        *out = tok->unum;
        p->pos++;
        return 0;
    }
    {
        uint64_t built_value;
        if (token_builtin_const_u64(tok, &built_value)) {
            *out = built_value;
            p->pos++;
            return 0;
        }
    }
    if (parser_user_const_u64(p, tok, out)) {
        p->pos++;
        return 0;
    }
    if (tok->kind == TK_IDENT && tok->len == 6u && str_eq_n(tok->ptr, "sizeof", 6u)) {
        p->pos++;
        return parser_parse_const_sizeof_u64(p, out);
    }
    return -1;
}

static int parser_parse_const_primary_u64(parser_t* p, uint64_t* out) {
    if (!out) {
        return -1;
    }
    while (parser_skip_const_cast(p) > 0) {
    }
    if (token_is_punc(parser_peek(p), "(")) {
        p->pos++;
        if (parser_parse_const_u64(p, out) != 0 || !token_is_punc(parser_peek(p), ")")) {
            return -1;
        }
        p->pos++;
        return 0;
    }
    if (token_is_punc(parser_peek(p), "+")) {
        p->pos++;
        return parser_parse_const_primary_u64(p, out);
    }
    if (token_is_punc(parser_peek(p), "-")) {
        p->pos++;
        if (parser_parse_const_primary_u64(p, out) != 0) {
            return -1;
        }
        *out = 0u - *out;
        return 0;
    }
    if (token_is_punc(parser_peek(p), "~")) {
        p->pos++;
        if (parser_parse_const_primary_u64(p, out) != 0) {
            return -1;
        }
        *out = ~(*out);
        return 0;
    }
    return parser_parse_const_atom_u64(p, out);
}

static int parser_parse_const_mul_u64(parser_t* p, uint64_t* out) {
    uint64_t value;
    if (!out || parser_parse_const_primary_u64(p, &value) != 0) {
        return -1;
    }
    for (;;) {
        uint64_t rhs;
        if (token_is_punc(parser_peek(p), "*")) {
            p->pos++;
            if (parser_parse_const_primary_u64(p, &rhs) != 0) {
                return -1;
            }
            value *= rhs;
            continue;
        }
        if (token_is_punc(parser_peek(p), "/")) {
            p->pos++;
            if (parser_parse_const_primary_u64(p, &rhs) != 0 || rhs == 0u) {
                return -1;
            }
            value /= rhs;
            continue;
        }
        if (token_is_punc(parser_peek(p), "%")) {
            p->pos++;
            if (parser_parse_const_primary_u64(p, &rhs) != 0 || rhs == 0u) {
                return -1;
            }
            value %= rhs;
            continue;
        }
        break;
    }
    *out = value;
    return 0;
}

static int parser_parse_const_add_u64(parser_t* p, uint64_t* out) {
    uint64_t value;
    if (!out || parser_parse_const_mul_u64(p, &value) != 0) {
        return -1;
    }
    for (;;) {
        uint64_t rhs;
        if (token_is_punc(parser_peek(p), "+")) {
            p->pos++;
            if (parser_parse_const_mul_u64(p, &rhs) != 0) {
                return -1;
            }
            value += rhs;
            continue;
        }
        if (token_is_punc(parser_peek(p), "-")) {
            p->pos++;
            if (parser_parse_const_mul_u64(p, &rhs) != 0) {
                return -1;
            }
            value -= rhs;
            continue;
        }
        break;
    }
    *out = value;
    return 0;
}

static int parser_parse_const_shift_u64(parser_t* p, uint64_t* out) {
    uint64_t value;
    if (!out || parser_parse_const_add_u64(p, &value) != 0) {
        return -1;
    }
    for (;;) {
        uint64_t rhs;
        if (token_is_punc(parser_peek(p), "<<")) {
            p->pos++;
            if (parser_parse_const_add_u64(p, &rhs) != 0 || rhs >= 64u ||
                value > ((~0ULL) >> rhs)) {
                return -1;
            }
            value <<= rhs;
            continue;
        }
        if (token_is_punc(parser_peek(p), ">>")) {
            p->pos++;
            if (parser_parse_const_add_u64(p, &rhs) != 0 || rhs >= 64u) {
                return -1;
            }
            value >>= rhs;
            continue;
        }
        break;
    }
    *out = value;
    return 0;
}

static int parser_parse_const_bitand_u64(parser_t* p, uint64_t* out) {
    uint64_t value;
    if (!out || parser_parse_const_shift_u64(p, &value) != 0) {
        return -1;
    }
    while (token_is_punc(parser_peek(p), "&")) {
        uint64_t rhs;
        p->pos++;
        if (parser_parse_const_shift_u64(p, &rhs) != 0) {
            return -1;
        }
        value &= rhs;
    }
    *out = value;
    return 0;
}

static int parser_parse_const_u64(parser_t* p, uint64_t* out) {
    uint64_t value;
    if (!out || parser_parse_const_bitand_u64(p, &value) != 0) {
        return -1;
    }
    while (token_is_punc(parser_peek(p), "|")) {
        uint64_t rhs;
        p->pos++;
        if (parser_parse_const_bitand_u64(p, &rhs) != 0) {
            return -1;
        }
        value |= rhs;
    }
    *out = value;
    return 0;
}

static int parser_parse_const_u32(parser_t* p, uint32_t* out) {
    uint64_t value;
    if (!out || parser_parse_const_u64(p, &value) != 0 || (value >> 32u) != 0u) {
        return -1;
    }
    *out = (uint32_t)value;
    return 0;
}

static int parser_match_punc(parser_t* p, const char* text) {
    if (token_is_punc(parser_peek(p), text)) {
        p->pos++;
        return 1;
    }
    return 0;
}

static int parser_expect_punc(parser_t* p, const char* text) {
    if (!parser_match_punc(p, text)) {
        mya_puts("mcc: parser: expected punctuation: ");
        mya_putln(text);
        return -1;
    }
    return 0;
}

static int parser_match_kw(parser_t* p, uint8_t kw) {
    token_t* tok = parser_peek(p);
    if (tok->kind == TK_KW && tok->kw == kw) {
        p->pos++;
        return 1;
    }
    return 0;
}

static int parser_match_ident_text(parser_t* p, const char* text) {
    if (token_is_ident_text(parser_peek(p), text)) {
        p->pos++;
        return 1;
    }
    return 0;
}

static int token_is_packed_attribute(token_t* tok) {
    return token_is_ident_text(tok, "packed") || token_is_ident_text(tok, "__packed__");
}

static int token_is_aligned_attribute(token_t* tok) {
    return token_is_ident_text(tok, "aligned") || token_is_ident_text(tok, "__aligned__");
}

static void parser_maybe_read_aligned_attribute(parser_t* p, uint32_t* out_align) {
    uint32_t save_pos;
    uint32_t align_value;

    if (!out_align || !token_is_aligned_attribute(parser_peek(p)) ||
        p->pos + 1u >= p->tok_count ||
        !token_is_punc(&p->toks[p->pos + 1u], "(")) {
        return;
    }

    save_pos = p->pos;
    p->pos += 2u;
    if (parser_parse_const_u32(p, &align_value) == 0 &&
        token_is_punc(parser_peek(p), ")") &&
        is_power_of_two_u32(align_value) &&
        align_value > *out_align) {
        *out_align = align_value;
    }
    p->pos = save_pos;
}

static int parser_skip_gnu_attribute_flags(parser_t* p, uint8_t* out_packed, uint32_t* out_align) {
    uint32_t depth = 0u;
    if (!parser_match_ident_text(p, "__attribute__")) {
        return 0;
    }
    if (parser_expect_punc(p, "(") != 0) {
        return -1;
    }
    depth = 1u;
    while (depth > 0u) {
        token_t* tok = parser_peek(p);
        if (tok->kind == TK_EOF) {
            mya_putln("mcc: parser: unterminated __attribute__");
            return -1;
        }
        if (out_packed && token_is_packed_attribute(tok)) {
            *out_packed = 1u;
        }
        parser_maybe_read_aligned_attribute(p, out_align);
        if (token_is_punc(tok, "(")) {
            depth++;
        } else if (token_is_punc(tok, ")")) {
            depth--;
        }
        p->pos++;
    }
    return 1;
}

static int parser_skip_gnu_attribute(parser_t* p) {
    return parser_skip_gnu_attribute_flags(p, NULL, NULL);
}

static int parser_skip_brace_block_at(parser_t* p, uint32_t open_pos) {
    uint32_t depth;
    uint32_t pos;

    if (!p || open_pos >= p->tok_count || !token_is_punc(&p->toks[open_pos], "{")) {
        return -1;
    }

    depth = 1u;
    pos = open_pos + 1u;
    while (pos < p->tok_count && p->toks[pos].kind != TK_EOF) {
        if (token_is_punc(&p->toks[pos], "{")) {
            depth++;
        } else if (token_is_punc(&p->toks[pos], "}")) {
            depth--;
            if (depth == 0u) {
                p->pos = pos + 1u;
                return 0;
            }
        }
        pos++;
    }
    return -1;
}

typedef struct {
    uint8_t base_kw;
    uint8_t pointer_level;
    uint8_t storage_static;
    uint8_t storage_extern;
    uint8_t is_array;
    uint8_t is_signed;
    uint32_t size;
    uint32_t elem_size;
    uint32_t base_elem_size;
    uint32_t struct_id;
} type_spec_t;

static int parser_expect_ident(parser_t* p, token_t** out_tok);
static void print_token_text(token_t* tok);

static void type_spec_copy(type_spec_t* dst, const type_spec_t* src) {
    dst->base_kw = src->base_kw;
    dst->pointer_level = src->pointer_level;
    dst->storage_static = src->storage_static;
    dst->storage_extern = src->storage_extern;
    dst->is_array = src->is_array;
    dst->is_signed = src->is_signed;
    dst->size = src->size;
    dst->elem_size = src->elem_size;
    dst->base_elem_size = src->base_elem_size;
    dst->struct_id = src->struct_id;
}

static int parser_is_type_start(parser_t* p) {
    token_t* tok = parser_peek(p);
    if (token_is_ident_text(tok, "struct")) {
        return 1;
    }
    if (tok->kind == TK_IDENT &&
        (token_is_type_modifier_ident(tok) || token_is_builtin_type(tok) ||
         parser_find_user_type_name(p, tok) >= 0)) {
        return 1;
    }
    if (tok->kind == TK_KW) {
        return tok->kw == KW_INT || tok->kw == KW_CHAR || tok->kw == KW_VOID || tok->kw == KW_CONST ||
               tok->kw == KW_STATIC || tok->kw == KW_EXTERN || tok->kw == KW_VOLATILE || tok->kw == KW_INLINE ||
               tok->kw == KW_REGISTER;
    }
    return 0;
}

static int parser_parse_type_spec(parser_t* p, type_spec_t* out, uint8_t allow_plain_void) {
    uint8_t saw_const = 0u;
    uint8_t saw_type_modifier = 0u;
    uint8_t saw_signed = 0u;
    uint8_t saw_unsigned = 0u;
    uint8_t saw_short = 0u;
    uint8_t long_count = 0u;
    uint8_t base = 0u;
    uint8_t ptrs = 0u;
    uint8_t incomplete_struct_tag = 0u;
    uint8_t type_is_array = 0u;
    uint32_t base_size = 8u;
    uint32_t type_elem_size = 0u;
    uint32_t type_base_elem_size = 0u;
    uint32_t struct_id = STRUCT_NONE;
    uint8_t type_is_signed = 1u;

    out->storage_static = 0u;
    out->storage_extern = 0u;
    for (;;) {
        int attr_rc = parser_skip_gnu_attribute(p);
        if (attr_rc < 0) {
            return -1;
        }
        if (attr_rc > 0) {
            continue;
        }
        if (parser_match_kw(p, KW_CONST)) {
            saw_const = 1u;
            continue;
        }
        if (parser_match_kw(p, KW_STATIC)) {
            out->storage_static = 1u;
            continue;
        }
        if (parser_match_kw(p, KW_EXTERN)) {
            out->storage_extern = 1u;
            continue;
        }
        if (parser_match_kw(p, KW_VOLATILE)) {
            continue;
        }
        if (parser_match_kw(p, KW_INLINE)) {
            continue;
        }
        if (parser_match_kw(p, KW_REGISTER)) {
            continue;
        }
        if (parser_match_ident_text(p, "register")) {
            continue;
        }
        break;
    }
    (void)saw_const;

    for (;;) {
        if (parser_match_ident_text(p, "unsigned")) {
            saw_type_modifier = 1u;
            saw_unsigned = 1u;
            type_is_signed = 0u;
            continue;
        }
        if (parser_match_ident_text(p, "signed")) {
            saw_type_modifier = 1u;
            saw_signed = 1u;
            type_is_signed = 1u;
            continue;
        }
        if (parser_match_ident_text(p, "short")) {
            saw_type_modifier = 1u;
            saw_short = 1u;
            continue;
        }
        if (parser_match_ident_text(p, "long")) {
            saw_type_modifier = 1u;
            if (long_count < 2u) {
                long_count++;
            }
            continue;
        }
        break;
    }

    if (parser_match_kw(p, KW_INT)) {
        base = KW_INT;
        base_size = saw_short ? 2u : (long_count > 0u ? 8u : 8u);
    } else if (parser_match_kw(p, KW_CHAR)) {
        base = KW_CHAR;
        base_size = 1u;
        if (!saw_signed && !saw_unsigned) {
            type_is_signed = 0u;
        }
    } else if (parser_match_kw(p, KW_VOID)) {
        base = KW_VOID;
        base_size = 1u;
        type_is_signed = 0u;
    } else if (token_is_builtin_type(parser_peek(p))) {
        token_t* builtin_tok = parser_peek(p);
        struct_id = token_builtin_struct_id(parser_peek(p));
        base_size = token_builtin_type_size(builtin_tok);
        type_is_signed = token_builtin_type_is_signed(builtin_tok);
        p->pos++;
        base = KW_INT;
    } else if (token_is_ident_text(parser_peek(p), "struct")) {
        token_t* tag_tok;
        int type_idx;
        p->pos++;
        if (parser_expect_ident(p, &tag_tok) != 0) {
            return -1;
        }
        type_idx = parser_find_user_type_tag(p, tag_tok);
        if (type_idx < 0) {
            type_idx = parser_find_user_type_name(p, tag_tok);
        }
        if (type_idx < 0) {
            if (parser_add_incomplete_struct_alias(p, tag_tok, tag_tok) != 0) {
                return -1;
            }
            type_idx = parser_find_user_type_name(p, tag_tok);
        }
        if (type_idx < 0 || (uint32_t)type_idx >= p->user_type_count) {
            return -1;
        }
        struct_id = p->user_types[type_idx].struct_id;
        if (p->user_types[type_idx].size == 0u) {
            incomplete_struct_tag = 1u;
            base_size = 8u;
        } else {
            base_size = p->user_types[type_idx].size;
        }
        type_elem_size = p->user_types[type_idx].elem_size;
        type_base_elem_size = p->user_types[type_idx].base_elem_size;
        type_is_signed = p->user_types[type_idx].is_signed;
        type_is_array = p->user_types[type_idx].is_array;
        base = KW_INT;
    } else if (parser_peek(p)->kind == TK_IDENT) {
        int type_idx = parser_find_user_type_name(p, parser_peek(p));
        if (type_idx < 0 || (uint32_t)type_idx >= p->user_type_count) {
            if (!saw_type_modifier) {
                return -1;
            }
            base = KW_INT;
            base_size = saw_short ? 2u : (long_count > 0u ? 8u : 8u);
        } else {
            user_type_t* user_ty = &p->user_types[(uint32_t)type_idx];
            p->pos++;
            ptrs = user_ty->pointer_level;
            struct_id = user_ty->struct_id;
        if (user_ty->size == 0u) {
            incomplete_struct_tag = 1u;
            base_size = 8u;
        } else {
            base_size = user_ty->size;
        }
        type_elem_size = user_ty->elem_size;
        type_base_elem_size = user_ty->base_elem_size;
        type_is_signed = user_ty->is_signed;
        type_is_array = user_ty->is_array;
            base = KW_INT;
        }
    } else if (saw_type_modifier) {
        base = KW_INT;
        base_size = saw_short ? 2u : (long_count > 0u ? 8u : 8u);
    } else {
        return -1;
    }

    while (parser_match_punc(p, "*")) {
        if (ptrs < 16u) {
            ptrs++;
        }
        while (parser_match_kw(p, KW_CONST) || parser_match_kw(p, KW_VOLATILE)) {
        }
    }

    if (base == KW_VOID && ptrs == 0u && !allow_plain_void) {
        mya_putln("mcc: parser: plain void type is not allowed here");
        return -1;
    }
    if (incomplete_struct_tag && ptrs == 0u) {
        mya_putln("mcc: parser: incomplete struct type requires a pointer");
        return -1;
    }

    out->base_kw = base;
    out->pointer_level = ptrs;
    out->is_array = (uint8_t)(ptrs == 0u && type_is_array);
    out->is_signed = type_is_signed;
    out->size = ptrs > 0u ? 8u : base_size;
    out->elem_size = ptrs == 0u ? (type_elem_size == 0u ? base_size : type_elem_size) : (ptrs == 1u ? base_size : 8u);
    out->base_elem_size = ptrs == 0u
        ? (type_base_elem_size == 0u ? out->elem_size : type_base_elem_size)
        : (type_base_elem_size == 0u ? base_size : type_base_elem_size);
    out->struct_id = struct_id;
    return 0;
}

static uint32_t type_spec_declarator_array_elem_size(const type_spec_t* ty) {
    if (!ty) {
        return 8u;
    }
    if (ty->size != 0u) {
        return ty->size;
    }
    if (ty->elem_size != 0u) {
        return ty->elem_size;
    }
    return 8u;
}

static uint32_t type_spec_declarator_array_base_elem_size(const type_spec_t* ty, uint32_t elem_size) {
    if (!ty) {
        return elem_size == 0u ? 8u : elem_size;
    }
    if (ty->is_array && ty->base_elem_size != 0u) {
        return ty->base_elem_size;
    }
    if (ty->pointer_level > 0u) {
        return elem_size == 0u ? 8u : elem_size;
    }
    if (ty->base_elem_size != 0u) {
        return ty->base_elem_size;
    }
    return elem_size == 0u ? 8u : elem_size;
}

static int parser_expect_ident(parser_t* p, token_t** out_tok) {
    token_t* tok = parser_peek(p);
    if (tok->kind != TK_IDENT) {
        return -1;
    }
    p->pos++;
    *out_tok = tok;
    return 0;
}

static void print_token_text(token_t* tok) {
    char tmp[2];
    if (!tok || !tok->ptr) {
        return;
    }
    tmp[1] = '\0';
    for (uint32_t i = 0u; i < tok->len; i++) {
        tmp[0] = tok->ptr[i];
        mya_puts(tmp);
    }
}

static node_t* node_by_index(uint32_t idx) {
    uint32_t chunk_idx = idx / MCC_NODE_CHUNK_NODES;
    uint32_t chunk_off = idx % MCC_NODE_CHUNK_NODES;
    if (chunk_idx >= MCC_MAX_NODE_CHUNKS || !g_node_chunks[chunk_idx]) {
        return NULL;
    }
    return &g_node_chunks[chunk_idx][chunk_off];
}

static void reset_node_chunks(void) {
    for (uint32_t i = 0u; i < MCC_MAX_NODE_CHUNKS; i++) {
        g_node_chunks[i] = NULL;
    }
    g_node_count = 0u;
}

static node_t* new_node(node_kind_t kind) {
    node_t* n;
    uint32_t idx;
    uint32_t chunk_idx;

    if (g_node_count >= MCC_MAX_NODES) {
        mya_putln("mcc: too many AST nodes");
        return NULL;
    }
    idx = g_node_count++;
    chunk_idx = idx / MCC_NODE_CHUNK_NODES;
    if (chunk_idx >= MCC_MAX_NODE_CHUNKS) {
        mya_putln("mcc: too many AST node chunks");
        return NULL;
    }
    if (!g_node_chunks[chunk_idx]) {
        g_node_chunks[chunk_idx] = (node_t*)mya_calloc(MCC_NODE_CHUNK_NODES, sizeof(node_t));
    }
    n = node_by_index(idx);
    if (!n) {
        mya_putln("mcc: out of memory (node)");
        return NULL;
    }
    n->kind = kind;
    n->local_idx = -1;
    n->global_idx = -1;
    return n;
}

static void free_node_owned_buffers(void) {
    for (uint32_t i = 0u; i < g_node_count; i++) {
        node_t* n = node_by_index(i);
        if (!n) {
            continue;
        }
        mya_free(n->init_values);
        mya_free(n->init_str_datas);
        mya_free(n->init_str_lens);
        mya_free(n->init_exprs);
        mya_free(n->init_is_string);
        n->init_values = NULL;
        n->init_str_datas = NULL;
        n->init_str_lens = NULL;
        n->init_exprs = NULL;
        n->init_is_string = NULL;
        n->init_value_cap = 0u;
    }
}

static void free_node_chunks(void) {
    free_node_owned_buffers();
    for (uint32_t i = 0u; i < MCC_MAX_NODE_CHUNKS; i++) {
        mya_free(g_node_chunks[i]);
        g_node_chunks[i] = NULL;
    }
    g_node_count = 0u;
}

static int node_ensure_init_values_count(node_t* n, uint32_t cap) {
    if (!n) {
        return -1;
    }
    if (cap == 0u) {
        cap = 1u;
    }
    if (cap > MCC_MAX_GLOBAL_INIT_VALUES) {
        mya_putln("mcc: local initializer is too large");
        return -1;
    }
    if (n->init_values && n->init_str_datas && n->init_str_lens && n->init_exprs && n->init_is_string) {
        if (cap <= n->init_value_cap) {
            return 0;
        }
        mya_putln("mcc: local initializer storage is too small");
        return -1;
    }
    if (!n->init_values) {
        n->init_values = (uint64_t*)mya_calloc(cap, sizeof(uint64_t));
    }
    if (!n->init_str_datas) {
        n->init_str_datas = (const uint8_t**)mya_calloc(cap, sizeof(uint8_t*));
    }
    if (!n->init_str_lens) {
        n->init_str_lens = (uint32_t*)mya_calloc(cap, sizeof(uint32_t));
    }
    if (!n->init_exprs) {
        n->init_exprs = (node_t**)mya_calloc(cap, sizeof(node_t*));
    }
    if (!n->init_is_string) {
        n->init_is_string = (uint8_t*)mya_calloc(cap, sizeof(uint8_t));
    }
    if (!n->init_values || !n->init_str_datas || !n->init_str_lens || !n->init_exprs || !n->init_is_string) {
        mya_free(n->init_values);
        mya_free(n->init_str_datas);
        mya_free(n->init_str_lens);
        mya_free(n->init_exprs);
        mya_free(n->init_is_string);
        n->init_values = NULL;
        n->init_str_datas = NULL;
        n->init_str_lens = NULL;
        n->init_exprs = NULL;
        n->init_is_string = NULL;
        n->init_value_cap = 0u;
        mya_putln("mcc: out of memory (local initializer)");
        return -1;
    }
    n->init_value_cap = cap;
    return 0;
}

static mcc_function_t* parser_current_function(parser_t* p) {
    if (p->current_func_idx < 0 || (uint32_t)p->current_func_idx >= p->func_count) {
        return NULL;
    }
    return &p->funcs[(uint32_t)p->current_func_idx];
}

static local_t* alloc_local_slice(uint32_t count);

static int mcc_function_ensure_local_capacity(mcc_function_t* fn, uint32_t needed) {
    local_t* next_locals;
    uint32_t next_cap;
    if (!fn) {
        return -1;
    }
    if (needed <= fn->local_cap) {
        return 0;
    }
    next_cap = fn->local_cap == 0u ? MCC_INITIAL_LOCAL_CAP : fn->local_cap * 2u;
    while (next_cap < needed) {
        if (next_cap > MCC_MAX_LOCALS / 2u) {
            next_cap = MCC_MAX_LOCALS;
            break;
        }
        next_cap *= 2u;
    }
    if (next_cap > MCC_MAX_LOCALS) {
        next_cap = MCC_MAX_LOCALS;
    }
    if (needed > next_cap) {
        mya_putln("mcc: too many local variables");
        return -1;
    }
    next_locals = alloc_local_slice(next_cap);
    if (!next_locals) {
        return -1;
    }
    if (fn->locals && fn->local_count > 0u) {
        memcpy(next_locals, fn->locals, sizeof(local_t) * fn->local_count);
    }
    fn->locals = next_locals;
    fn->local_cap = next_cap;
    return 0;
}

static void mcc_function_release_locals(mcc_function_t* fn) {
    if (!fn) {
        return;
    }
    fn->locals = NULL;
    fn->local_count = 0u;
    fn->local_cap = 0u;
}

static void parser_release_function_locals(parser_t* p) {
    if (!p) {
        return;
    }
    for (uint32_t i = 0u; i < p->func_count; i++) {
        mcc_function_release_locals(&p->funcs[i]);
    }
}

static void parser_release_globals(parser_t* p) {
    if (!p) {
        return;
    }
    mya_free(p->globals);
    p->globals = NULL;
    p->global_count = 0u;
    p->global_cap = 0u;
}

static int parser_ensure_global_capacity(parser_t* p, uint32_t need) {
    mcc_global_t* globals;
    uint32_t cap;

    if (!p || need > MCC_MAX_GLOBALS) {
        return -1;
    }
    if (need <= p->global_cap) {
        return 0;
    }
    cap = p->global_cap == 0u ? MCC_INITIAL_GLOBAL_CAP : p->global_cap;
    while (cap < need) {
        if (cap >= MCC_MAX_GLOBALS / 2u) {
            cap = MCC_MAX_GLOBALS;
            break;
        }
        cap *= 2u;
    }
    globals = (mcc_global_t*)mya_calloc(cap, sizeof(mcc_global_t));
    if (!globals) {
        mya_putln("mcc: out of memory (globals)");
        return -1;
    }
    if (p->globals && p->global_count > 0u) {
        memcpy(globals, p->globals, sizeof(mcc_global_t) * p->global_count);
    }
    mya_free(p->globals);
    p->globals = globals;
    p->global_cap = cap;
    return 0;
}

static void reset_local_arena(void) {
    mya_free(g_local_arena);
    g_local_arena = NULL;
    g_local_count = 0u;
}

static local_t* alloc_local_slice(uint32_t count) {
    local_t* out;
    if (count == 0u || count > MCC_MAX_TOTAL_LOCALS ||
        g_local_count > MCC_MAX_TOTAL_LOCALS - count) {
        mya_putln("mcc: too many total local variables");
        return NULL;
    }
    if (!g_local_arena) {
        g_local_arena = (local_t*)mya_malloc(sizeof(local_t) * MCC_MAX_TOTAL_LOCALS);
        if (!g_local_arena) {
            mya_putln("mcc: out of memory (local arena)");
            return NULL;
        }
        g_local_count = 0u;
    }
    out = &g_local_arena[g_local_count];
    g_local_count += count;
    return out;
}

static void parser_init(parser_t* p, token_t* toks, uint32_t tok_count) {
    if (!p) {
        return;
    }
    p->toks = toks;
    p->tok_count = tok_count;
    p->pos = 0u;
    p->func_count = 0u;
    p->func_proto_count = 0u;
    p->globals = NULL;
    p->global_count = 0u;
    p->global_cap = 0u;
    p->bss_size = 0u;
    p->data_size = 0u;
    p->user_type_count = 0u;
    p->user_const_count = 0u;
    p->source_text = NULL;
    p->source_len = 0u;
    p->include_seen_count = 0u;
    p->current_func_idx = -1;
    p->main_func_idx = -1;
}

static int parser_find_function(parser_t* p, const char* name, uint32_t name_len) {
    for (uint32_t i = 0u; i < p->func_count; i++) {
        if (p->funcs[i].name_len == name_len && str_eq_n(p->funcs[i].name, name, name_len)) {
            return (int)i;
        }
    }
    return -1;
}

static int parser_find_function_proto(parser_t* p, const char* name, uint32_t name_len) {
    if (!p || !name) {
        return -1;
    }
    for (uint32_t i = 0u; i < p->func_proto_count; i++) {
        if (p->func_proto_name_lens[i] == name_len &&
            str_eq_n(p->func_proto_names[i], name, name_len)) {
            return (int)i;
        }
    }
    return -1;
}

static int parser_add_function_proto(parser_t* p, token_t* ident, type_spec_t* ret_ty) {
    int existing_idx;
    if (!p || !ident || ident->kind != TK_IDENT) {
        return -1;
    }
    if (parser_find_function(p, ident->ptr, ident->len) >= 0) {
        return 0;
    }
    existing_idx = parser_find_function_proto(p, ident->ptr, ident->len);
    if (existing_idx >= 0) {
        if (ret_ty && (uint32_t)existing_idx < p->func_proto_count) {
            p->func_proto_struct_ids[(uint32_t)existing_idx] = ret_ty->struct_id;
            p->func_proto_elem_sizes[(uint32_t)existing_idx] = ret_ty->elem_size;
            p->func_proto_pointer_levels[(uint32_t)existing_idx] = ret_ty->pointer_level;
        }
        return 0;
    }
    if (ident->len + 1u > MCC_MAX_FUNCTION_NAME || p->func_proto_count >= MCC_MAX_FUNCTION_PROTOS) {
        mya_putln("mcc: too many function prototypes");
        return -1;
    }
    copy_text(p->func_proto_names[p->func_proto_count], MCC_MAX_FUNCTION_NAME, ident->ptr, ident->len);
    p->func_proto_name_lens[p->func_proto_count] = ident->len;
    p->func_proto_struct_ids[p->func_proto_count] = ret_ty ? ret_ty->struct_id : STRUCT_NONE;
    p->func_proto_elem_sizes[p->func_proto_count] = ret_ty ? ret_ty->elem_size : 0u;
    p->func_proto_pointer_levels[p->func_proto_count] = ret_ty ? ret_ty->pointer_level : 0u;
    p->func_proto_count++;
    return 0;
}

static int parser_find_local(parser_t* p, const char* name, uint32_t name_len) {
    mcc_function_t* fn = parser_current_function(p);
    if (!fn) {
        return -1;
    }
    if (!fn->locals) {
        return -1;
    }
    for (int32_t i = (int32_t)fn->local_count - 1; i >= 0; i--) {
        if (fn->locals[i].active &&
            fn->locals[i].name_len == name_len &&
            str_eq_n(fn->locals[i].name, name, name_len)) {
            return i;
        }
    }
    return -1;
}

static uint32_t parser_visible_local_mark(parser_t* p) {
    mcc_function_t* fn = parser_current_function(p);
    return fn ? fn->local_count : 0u;
}

static void parser_hide_locals_since(parser_t* p, uint32_t mark) {
    mcc_function_t* fn = parser_current_function(p);
    if (!fn || mark > fn->local_count) {
        return;
    }
    if (!fn->locals) {
        return;
    }
    for (uint32_t i = mark; i < fn->local_count; i++) {
        fn->locals[i].active = 0u;
    }
}

static int parser_find_global(parser_t* p, const char* name, uint32_t name_len) {
    for (uint32_t i = 0u; i < p->global_count; i++) {
        if (p->globals[i].name_len == name_len && str_eq_n(p->globals[i].name, name, name_len)) {
            return (int)i;
        }
    }
    return -1;
}

static int parser_add_global_ex(
    parser_t* p,
    token_t* tok,
    uint32_t size,
    uint8_t is_array,
    uint32_t elem_size,
    uint32_t base_elem_size,
    uint32_t explicit_align,
    uint32_t struct_id,
    uint8_t pointer_level,
    uint8_t is_signed,
    uint8_t is_static,
    uint8_t is_extern,
    uint8_t has_init,
    uint64_t init_value,
    const uint64_t* init_values,
    const uint32_t* init_value_offsets,
    const uint32_t* init_value_sizes,
    uint32_t init_value_count,
    uint32_t init_value_elem_size,
    const uint32_t* init_reloc_offsets,
    const char init_reloc_names[MCC_MAX_GLOBAL_INIT_RELOCS][MCC_MAX_FUNCTION_NAME],
    const uint32_t* init_reloc_name_lens,
    const uint8_t* const* init_reloc_str_data,
    const uint32_t* init_reloc_str_lens,
    const uint8_t* init_reloc_is_string,
    uint32_t init_reloc_count
) {
    mcc_global_t* glob;
    uint32_t align = elem_size;
    uint8_t is_data = (uint8_t)(!is_extern && has_init && (init_value != 0u || init_value_count != 0u || init_reloc_count != 0u));
    uint32_t* section_size;
    int existing_idx;
    uint32_t out_idx;
    if (!p || !tok || tok->kind != TK_IDENT) {
        return -1;
    }
    if (tok->len + 1u > MCC_MAX_LOCAL_NAME) {
        mya_putln("mcc: global variable name too long");
        return -1;
    }
    existing_idx = parser_find_global(p, tok->ptr, tok->len);
    if (existing_idx >= 0) {
        mcc_global_t* existing = &p->globals[(uint32_t)existing_idx];
        if (is_extern) {
            return existing_idx;
        }
        if (!existing->is_extern) {
            mya_putln("mcc: duplicate global variable");
            return -1;
        }
    } else {
        if (p->global_count >= MCC_MAX_GLOBALS) {
            mya_putln("mcc: too many global variables");
            return -1;
        }
        if (parser_ensure_global_capacity(p, p->global_count + 1u) != 0) {
            return -1;
        }
    }
    if ((!is_extern && size == 0u) || size > MCC_MAX_GLOBAL_OBJECT_SIZE) {
        mya_putln("mcc: unsupported global size");
        return -1;
    }
    if (align == 0u || align > 8u) {
        align = 8u;
    }
    if (is_power_of_two_u32(explicit_align) && explicit_align > align) {
        align = explicit_align;
    }
    section_size = is_data ? &p->data_size : &p->bss_size;
    if (!is_extern) {
        *section_size = align_up_u32(*section_size, align);
        if (*section_size + size < *section_size || *section_size + size > MCC_MAX_GLOBAL_SECTION_SIZE) {
            mya_putln(is_data ? "mcc: global data too large" : "mcc: global bss too large");
            return -1;
        }
    }
    if (existing_idx >= 0) {
        out_idx = (uint32_t)existing_idx;
        glob = &p->globals[out_idx];
    } else {
        out_idx = p->global_count++;
        glob = &p->globals[out_idx];
        copy_text(glob->name, MCC_MAX_LOCAL_NAME, tok->ptr, tok->len);
    }
    glob->name_len = tok->len;
    glob->size = size;
    glob->elem_size = elem_size == 0u ? 8u : elem_size;
    glob->base_elem_size = base_elem_size == 0u ? glob->elem_size : base_elem_size;
    glob->bss_off = is_extern ? 0u : *section_size;
    glob->init_value = is_data ? init_value : 0u;
    glob->init_value_count = is_data ? init_value_count : 0u;
    glob->init_value_elem_size = is_data ? init_value_elem_size : 0u;
    for (uint32_t i = 0u; i < MCC_MAX_GLOBAL_INIT_VALUES; i++) {
        glob->init_values[i] = (is_data && init_values && i < init_value_count) ? init_values[i] : 0u;
        glob->init_value_offsets[i] = (is_data && init_value_offsets && i < init_value_count)
            ? init_value_offsets[i]
            : (init_value_elem_size == 0u ? 0u : i * init_value_elem_size);
        glob->init_value_sizes[i] = (is_data && init_value_sizes && i < init_value_count)
            ? init_value_sizes[i]
            : init_value_elem_size;
    }
    glob->init_reloc_count = is_data ? init_reloc_count : 0u;
    for (uint32_t i = 0u; i < MCC_MAX_GLOBAL_INIT_RELOCS; i++) {
        glob->init_reloc_offsets[i] = (is_data && init_reloc_offsets && i < init_reloc_count)
            ? init_reloc_offsets[i]
            : 0u;
        glob->init_reloc_name_lens[i] = (is_data && init_reloc_name_lens && i < init_reloc_count)
            ? init_reloc_name_lens[i]
            : 0u;
        if (is_data && init_reloc_names && i < init_reloc_count) {
            copy_text(glob->init_reloc_names[i], MCC_MAX_FUNCTION_NAME, init_reloc_names[i], glob->init_reloc_name_lens[i]);
        } else {
            glob->init_reloc_names[i][0] = '\0';
        }
        glob->init_reloc_str_data[i] = (is_data && init_reloc_str_data && i < init_reloc_count)
            ? init_reloc_str_data[i]
            : NULL;
        glob->init_reloc_str_lens[i] = (is_data && init_reloc_str_lens && i < init_reloc_count)
            ? init_reloc_str_lens[i]
            : 0u;
        glob->init_reloc_is_string[i] = (is_data && init_reloc_is_string && i < init_reloc_count)
            ? init_reloc_is_string[i]
            : 0u;
        glob->init_reloc_string_indexes[i] = 0u;
    }
    glob->struct_id = struct_id;
    glob->pointer_level = pointer_level;
    glob->is_signed = is_signed ? 1u : 0u;
    glob->is_array = is_array ? 1u : 0u;
    glob->is_static = is_static ? 1u : 0u;
    glob->is_data = is_data;
    glob->is_extern = is_extern ? 1u : 0u;
    if (!is_extern) {
        *section_size += size;
    }
    return (int)out_idx;
}

static user_type_t* parser_user_type_by_struct_id(parser_t* p, uint32_t struct_id) {
    if (!p || struct_id < STRUCT_USER_BASE) {
        return NULL;
    }
    for (uint32_t i = 0u; i < p->user_type_count; i++) {
        if (p->user_types[i].struct_id == struct_id) {
            return &p->user_types[i];
        }
    }
    return NULL;
}

static int struct_field_lookup(parser_t* p, uint32_t struct_id, token_t* field, uint32_t* out_offset, uint32_t* out_size) {
    if (!field || field->kind != TK_IDENT || !out_offset || !out_size) {
        return -1;
    }
    if (struct_id == STRUCT_SCHED_INFO) {
        if (field->len == 8u && str_eq_n(field->ptr, "timer_hz", 8u)) {
            *out_offset = 0u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 11u && str_eq_n(field->ptr, "timer_ticks", 11u)) {
            *out_offset = 8u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 13u && str_eq_n(field->ptr, "process_count", 13u)) {
            *out_offset = 16u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 11u && str_eq_n(field->ptr, "current_pid", 11u)) {
            *out_offset = 20u;
            *out_size = 4u;
            return 0;
        }
    }
    if (struct_id == STRUCT_DIRENT) {
        if (field->len == 4u && str_eq_n(field->ptr, "name", 4u)) {
            *out_offset = 0u;
            *out_size = 32u;
            return 0;
        }
        if (field->len == 4u && str_eq_n(field->ptr, "type", 4u)) {
            *out_offset = 32u;
            *out_size = 1u;
            return 0;
        }
        if (field->len == 4u && str_eq_n(field->ptr, "size", 4u)) {
            *out_offset = 36u;
            *out_size = 4u;
            return 0;
        }
    }
    if (struct_id == STRUCT_SWAP_INFO) {
        if (field->len == 11u && str_eq_n(field->ptr, "total_bytes", 11u)) {
            *out_offset = 0u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 10u && str_eq_n(field->ptr, "used_bytes", 10u)) {
            *out_offset = 8u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 10u && str_eq_n(field->ptr, "slot_count", 10u)) {
            *out_offset = 16u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 10u && str_eq_n(field->ptr, "used_slots", 10u)) {
            *out_offset = 20u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 12u && str_eq_n(field->ptr, "swap_out_ops", 12u)) {
            *out_offset = 24u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 11u && str_eq_n(field->ptr, "swap_in_ops", 11u)) {
            *out_offset = 32u;
            *out_size = 8u;
            return 0;
        }
    }
    if (struct_id == STRUCT_MOUNT_INFO) {
        if (field->len == 4u && str_eq_n(field->ptr, "path", 4u)) {
            *out_offset = 0u;
            *out_size = 128u;
            return 0;
        }
        if (field->len == 7u && str_eq_n(field->ptr, "fs_name", 7u)) {
            *out_offset = 128u;
            *out_size = 32u;
            return 0;
        }
        if (field->len == 6u && str_eq_n(field->ptr, "source", 6u)) {
            *out_offset = 160u;
            *out_size = 32u;
            return 0;
        }
        if (field->len == 7u && str_eq_n(field->ptr, "disk_id", 7u)) {
            *out_offset = 192u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 9u && str_eq_n(field->ptr, "read_only", 9u)) {
            *out_offset = 196u;
            *out_size = 1u;
            return 0;
        }
    }
    if (struct_id == STRUCT_DISK_INFO) {
        if (field->len == 2u && str_eq_n(field->ptr, "id", 2u)) {
            *out_offset = 0u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 10u && str_eq_n(field->ptr, "block_size", 10u)) {
            *out_offset = 4u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 11u && str_eq_n(field->ptr, "block_count", 11u)) {
            *out_offset = 8u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 10u && str_eq_n(field->ptr, "size_bytes", 10u)) {
            *out_offset = 16u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 9u && str_eq_n(field->ptr, "read_only", 9u)) {
            *out_offset = 24u;
            *out_size = 1u;
            return 0;
        }
        if (field->len == 7u && str_eq_n(field->ptr, "is_boot", 7u)) {
            *out_offset = 25u;
            *out_size = 1u;
            return 0;
        }
        if (field->len == 4u && str_eq_n(field->ptr, "name", 4u)) {
            *out_offset = 26u;
            *out_size = 24u;
            return 0;
        }
        if (field->len == 7u && str_eq_n(field->ptr, "fs_name", 7u)) {
            *out_offset = 50u;
            *out_size = 32u;
            return 0;
        }
    }
    if (struct_id == STRUCT_DEVICE_INFO) {
        if (field->len == 2u && str_eq_n(field->ptr, "id", 2u)) {
            *out_offset = 0u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 8u && str_eq_n(field->ptr, "class_id", 8u)) {
            *out_offset = 4u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 4u && str_eq_n(field->ptr, "name", 4u)) {
            *out_offset = 8u;
            *out_size = 24u;
            return 0;
        }
        if (field->len == 6u && str_eq_n(field->ptr, "driver", 6u)) {
            *out_offset = 32u;
            *out_size = 24u;
            return 0;
        }
    }
    if (struct_id == STRUCT_MEMINFO) {
        if (field->len == 11u && str_eq_n(field->ptr, "timer_ticks", 11u)) {
            *out_offset = 0u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 17u && str_eq_n(field->ptr, "pmm_managed_pages", 17u)) {
            *out_offset = 8u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 14u && str_eq_n(field->ptr, "pmm_free_pages", 14u)) {
            *out_offset = 16u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 19u && str_eq_n(field->ptr, "pmm_allocated_pages", 19u)) {
            *out_offset = 24u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 15u && str_eq_n(field->ptr, "heap_page_count", 15u)) {
            *out_offset = 32u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 16u && str_eq_n(field->ptr, "heap_alloc_count", 16u)) {
            *out_offset = 40u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 15u && str_eq_n(field->ptr, "heap_bytes_used", 15u)) {
            *out_offset = 48u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 19u && str_eq_n(field->ptr, "heap_bytes_capacity", 19u)) {
            *out_offset = 56u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 19u && str_eq_n(field->ptr, "paging_mapped_bytes", 19u)) {
            *out_offset = 64u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 18u && str_eq_n(field->ptr, "paging_table_pages", 18u)) {
            *out_offset = 72u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 10u && str_eq_n(field->ptr, "paging_cr3", 10u)) {
            *out_offset = 80u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 16u && str_eq_n(field->ptr, "swap_total_bytes", 16u)) {
            *out_offset = 88u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 15u && str_eq_n(field->ptr, "swap_used_bytes", 15u)) {
            *out_offset = 96u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 10u && str_eq_n(field->ptr, "swap_slots", 10u)) {
            *out_offset = 104u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 15u && str_eq_n(field->ptr, "swap_used_slots", 15u)) {
            *out_offset = 108u;
            *out_size = 4u;
            return 0;
        }
    }
    if (struct_id == STRUCT_PROC_INFO) {
        if (field->len == 3u && str_eq_n(field->ptr, "pid", 3u)) {
            *out_offset = 0u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 4u && str_eq_n(field->ptr, "ppid", 4u)) {
            *out_offset = 4u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 4u && str_eq_n(field->ptr, "name", 4u)) {
            *out_offset = 8u;
            *out_size = 24u;
            return 0;
        }
        if (field->len == 5u && str_eq_n(field->ptr, "state", 5u)) {
            *out_offset = 32u;
            *out_size = 1u;
            return 0;
        }
        if (field->len == 10u && str_eq_n(field->ptr, "background", 10u)) {
            *out_offset = 33u;
            *out_size = 1u;
            return 0;
        }
        if (field->len == 8u && str_eq_n(field->ptr, "priority", 8u)) {
            *out_offset = 34u;
            *out_size = 1u;
            return 0;
        }
        if (field->len == 9u && str_eq_n(field->ptr, "reserved0", 9u)) {
            *out_offset = 35u;
            *out_size = 1u;
            return 0;
        }
        if (field->len == 9u && str_eq_n(field->ptr, "exit_code", 9u)) {
            *out_offset = 36u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 15u && str_eq_n(field->ptr, "cpu_limit_ticks", 15u)) {
            *out_offset = 40u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 9u && str_eq_n(field->ptr, "reserved1", 9u)) {
            *out_offset = 44u;
            *out_size = 4u;
            return 0;
        }
        if (field->len == 14u && str_eq_n(field->ptr, "cpu_ticks_used", 14u)) {
            *out_offset = 48u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 9u && str_eq_n(field->ptr, "wake_tick", 9u)) {
            *out_offset = 56u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 9u && str_eq_n(field->ptr, "run_count", 9u)) {
            *out_offset = 64u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 13u && str_eq_n(field->ptr, "last_run_tick", 13u)) {
            *out_offset = 72u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 14u && str_eq_n(field->ptr, "vm_limit_bytes", 14u)) {
            *out_offset = 80u;
            *out_size = 8u;
            return 0;
        }
        if (field->len == 13u && str_eq_n(field->ptr, "vm_used_bytes", 13u)) {
            *out_offset = 88u;
            *out_size = 8u;
            return 0;
        }
    }
    if (p && struct_id >= STRUCT_USER_BASE) {
        uint32_t type_count = p->user_type_count;
        if (type_count > MCC_MAX_USER_TYPES) {
            type_count = MCC_MAX_USER_TYPES;
        }
        for (uint32_t i = 0u; i < type_count; i++) {
            uint32_t field_count;
            if (p->user_types[i].struct_id != struct_id) {
                continue;
            }
            field_count = p->user_types[i].field_count;
            if (field_count > MCC_MAX_USER_FIELDS) {
                field_count = MCC_MAX_USER_FIELDS;
            }
            for (uint32_t j = 0u; j < field_count; j++) {
                if (field->len == p->user_types[i].fields[j].name_len &&
                    str_eq_n(field->ptr, p->user_types[i].fields[j].name, field->len)) {
                    *out_offset = p->user_types[i].fields[j].offset;
                    *out_size = p->user_types[i].fields[j].size;
                    return 0;
                }
            }
            break;
        }
    }
    return -1;
}

static int parser_builtin_field_info(uint32_t struct_id, token_t* field, user_field_t* out) {
    uint32_t off;
    uint32_t size;
    if (!field || field->kind != TK_IDENT || !out || struct_id >= STRUCT_USER_BASE ||
        struct_field_lookup(NULL, struct_id, field, &off, &size) != 0) {
        return 0;
    }
    out->name[0] = '\0';
    out->name_len = 0u;
    out->offset = off;
    out->size = size;
    out->elem_size = size;
    out->base_elem_size = size;
    out->struct_id = STRUCT_NONE;
    out->pointer_level = 0u;
    out->is_signed = 0u;
    out->is_array = size > 8u ? 1u : 0u;

    if ((struct_id == STRUCT_DIRENT && field->len == 4u && str_eq_n(field->ptr, "name", 4u)) ||
        (struct_id == STRUCT_MOUNT_INFO &&
         ((field->len == 4u && str_eq_n(field->ptr, "path", 4u)) ||
          (field->len == 7u && str_eq_n(field->ptr, "fs_name", 7u)) ||
          (field->len == 6u && str_eq_n(field->ptr, "source", 6u)))) ||
        (struct_id == STRUCT_DISK_INFO &&
         ((field->len == 4u && str_eq_n(field->ptr, "name", 4u)) ||
          (field->len == 7u && str_eq_n(field->ptr, "fs_name", 7u)))) ||
        (struct_id == STRUCT_DEVICE_INFO &&
         ((field->len == 4u && str_eq_n(field->ptr, "name", 4u)) ||
          (field->len == 6u && str_eq_n(field->ptr, "driver", 6u)))) ||
        (struct_id == STRUCT_PROC_INFO && field->len == 4u && str_eq_n(field->ptr, "name", 4u))) {
        out->elem_size = 1u;
        out->base_elem_size = 1u;
        out->is_array = 1u;
    }
    return 1;
}

static int parser_user_field_info(
    parser_t* p,
    uint32_t struct_id,
    token_t* field,
    user_field_t* out
) {
    if (parser_builtin_field_info(struct_id, field, out)) {
        return 1;
    }
    if (!p || !field || field->kind != TK_IDENT || !out || struct_id < STRUCT_USER_BASE) {
        return 0;
    }
    {
        uint32_t type_count = p->user_type_count;
        if (type_count > MCC_MAX_USER_TYPES) {
            type_count = MCC_MAX_USER_TYPES;
        }
        for (uint32_t i = 0u; i < type_count; i++) {
            uint32_t field_count;
        if (p->user_types[i].struct_id != struct_id) {
            continue;
        }
        field_count = p->user_types[i].field_count;
        if (field_count > MCC_MAX_USER_FIELDS) {
            field_count = MCC_MAX_USER_FIELDS;
        }
        for (uint32_t j = 0u; j < field_count; j++) {
            if (field->len == p->user_types[i].fields[j].name_len &&
                str_eq_n(field->ptr, p->user_types[i].fields[j].name, field->len)) {
                *out = p->user_types[i].fields[j];
                return 1;
            }
        }
        break;
    }
    }
    return 0;
}

static int parser_dot_struct_id(parser_t* p, mcc_function_t* fn, node_t* n, uint32_t* out_struct_id) {
    if (!p || !fn || !n || !out_struct_id) {
        return -1;
    }
    if (n->kind == ND_VAR) {
        if (n->local_idx >= 0) {
            uint32_t idx = (uint32_t)n->local_idx;
            if (idx < fn->local_count) {
                *out_struct_id = fn->locals[idx].struct_id;
                return 0;
            }
        }
        if (n->global_idx >= 0) {
            uint32_t idx = (uint32_t)n->global_idx;
            if (idx < p->global_count) {
                *out_struct_id = p->globals[idx].struct_id;
                return 0;
            }
        }
        return -1;
    }
    if (n->kind == ND_INDEX) {
        node_t* base = n->lhs;
        if (!base) {
            return -1;
        }
        if (base->kind == ND_VAR) {
            if (base->local_idx >= 0) {
                uint32_t idx = (uint32_t)base->local_idx;
                if (idx < fn->local_count) {
                    local_t* local = &fn->locals[idx];
                    if (local->is_array || local->pointer_level > 0u) {
                        *out_struct_id = local->struct_id;
                        return 0;
                    }
                }
            }
            if (base->global_idx >= 0) {
                uint32_t idx = (uint32_t)base->global_idx;
                if (idx < p->global_count) {
                    mcc_global_t* glob = &p->globals[idx];
                    if (glob->is_array || glob->pointer_level > 0u) {
                        *out_struct_id = glob->struct_id;
                        return 0;
                    }
                }
            }
        }
        if (base->kind == ND_FIELD && base->field_struct_id != STRUCT_NONE) {
            if (base->field_is_array || base->field_pointer_level > 0u || base->field_size > 8u) {
                *out_struct_id = base->field_struct_id;
                return 0;
            }
        }
        return -1;
    }
    if (n->kind == ND_FIELD) {
        if (n->field_struct_id != STRUCT_NONE && n->field_pointer_level == 0u) {
            *out_struct_id = n->field_struct_id;
            return 0;
        }
        return -1;
    }
    return -1;
}

static int parser_expr_pointer_type(
    parser_t* p,
    mcc_function_t* fn,
    node_t* n,
    uint32_t* out_struct_id,
    uint8_t* out_pointer_level
) {
    if (!p || !fn || !n || !out_struct_id || !out_pointer_level) {
        return -1;
    }
    if (n->kind == ND_VAR) {
        if (n->local_idx >= 0) {
            uint32_t idx = (uint32_t)n->local_idx;
            if (idx < fn->local_count) {
                *out_struct_id = fn->locals[idx].struct_id;
                *out_pointer_level = fn->locals[idx].pointer_level;
                return 0;
            }
        }
        if (n->global_idx >= 0) {
            uint32_t idx = (uint32_t)n->global_idx;
            if (idx < p->global_count) {
                *out_struct_id = p->globals[idx].struct_id;
                *out_pointer_level = p->globals[idx].pointer_level;
                return 0;
            }
        }
        return -1;
    }
    if (n->kind == ND_FIELD || n->kind == ND_INDEX) {
        *out_struct_id = n->field_struct_id;
        *out_pointer_level = n->field_pointer_level;
        return n->field_struct_id == STRUCT_NONE ? -1 : 0;
    }
    if (n->kind == ND_CALL || n->kind == ND_CALL_PTR) {
        *out_struct_id = n->field_struct_id;
        *out_pointer_level = n->field_pointer_level;
        return n->field_struct_id == STRUCT_NONE ? -1 : 0;
    }
    if (n->kind == ND_DEREF && n->lhs) {
        uint32_t struct_id;
        uint8_t pointer_level;
        if (parser_expr_pointer_type(p, fn, n->lhs, &struct_id, &pointer_level) != 0 || pointer_level == 0u) {
            return -1;
        }
        *out_struct_id = struct_id;
        *out_pointer_level = (uint8_t)(pointer_level - 1u);
        return 0;
    }
    return -1;
}

static int parser_arrow_struct_id(parser_t* p, mcc_function_t* fn, node_t* n, uint32_t* out_struct_id) {
    uint32_t struct_id;
    uint8_t pointer_level;
    if (!p || !fn || !n || !out_struct_id) {
        return -1;
    }
    if (n->kind == ND_DEREF && n->lhs &&
        parser_expr_pointer_type(p, fn, n->lhs, &struct_id, &pointer_level) == 0 &&
        pointer_level > 0u &&
        struct_id != STRUCT_NONE) {
        *out_struct_id = struct_id;
        return 0;
    }
    if (parser_expr_pointer_type(p, fn, n, &struct_id, &pointer_level) == 0 &&
        pointer_level > 0u &&
        struct_id != STRUCT_NONE) {
        *out_struct_id = struct_id;
        return 0;
    }
    return -1;
}

static void parser_apply_expr_type(parser_t* p, node_t* dst, node_t* src) {
    mcc_function_t* fn;
    if (!p || !dst || !src) {
        return;
    }
    if (src->field_size != 0u || src->field_elem_size != 0u ||
        src->field_pointer_level > 0u || src->field_is_array) {
        dst->field_size = src->field_size;
        dst->field_elem_size = src->field_elem_size;
        dst->field_base_elem_size = src->field_base_elem_size;
        dst->field_struct_id = src->field_struct_id;
        dst->field_pointer_level = src->field_pointer_level;
        dst->field_is_signed = src->field_is_signed;
        dst->field_is_array = src->field_is_array;
        return;
    }
    fn = parser_current_function(p);
    if (src->kind == ND_VAR && fn && src->local_idx >= 0 &&
        (uint32_t)src->local_idx < fn->local_count) {
        local_t* local = &fn->locals[src->local_idx];
        dst->field_size = local->size;
        dst->field_elem_size = local->elem_size;
        dst->field_base_elem_size = local->base_elem_size;
        dst->field_struct_id = local->struct_id;
        dst->field_pointer_level = local->pointer_level;
        dst->field_is_signed = local->is_signed;
        dst->field_is_array = local->is_array;
        return;
    }
    if (src->kind == ND_VAR && src->global_idx >= 0 &&
        (uint32_t)src->global_idx < p->global_count) {
        mcc_global_t* glob = &p->globals[src->global_idx];
        dst->field_size = glob->size;
        dst->field_elem_size = glob->elem_size;
        dst->field_base_elem_size = glob->base_elem_size;
        dst->field_struct_id = glob->struct_id;
        dst->field_pointer_level = glob->pointer_level;
        dst->field_is_signed = glob->is_signed;
        dst->field_is_array = glob->is_array;
    }
}

static void parser_apply_deref_type(parser_t* p, node_t* n) {
    node_t* src;
    mcc_function_t* fn;
    uint32_t object_size = 0u;
    uint32_t elem_size = 0u;
    uint32_t base_elem_size = 0u;
    uint32_t struct_id = STRUCT_NONE;
    uint8_t pointer_level = 0u;
    uint8_t is_signed = 0u;

    if (!p || !n || n->kind != ND_DEREF || !n->lhs) {
        return;
    }
    src = n->lhs;
    fn = parser_current_function(p);

    if (src->field_pointer_level > 0u && src->field_elem_size != 0u) {
        object_size = src->field_elem_size;
        elem_size = src->field_base_elem_size == 0u ? src->field_elem_size : src->field_base_elem_size;
        base_elem_size = elem_size;
        struct_id = src->field_struct_id;
        pointer_level = (uint8_t)(src->field_pointer_level - 1u);
        is_signed = src->field_is_signed;
    } else if (src->kind == ND_VAR && fn && src->local_idx >= 0 &&
               (uint32_t)src->local_idx < fn->local_count) {
        uint32_t local_idx = (uint32_t)src->local_idx;
        local_t* local = &fn->locals[local_idx];
        if (local->pointer_level == 0u) {
            return;
        }
        object_size = local->elem_size == 0u ? 8u : local->elem_size;
        elem_size = local->base_elem_size == 0u ? object_size : local->base_elem_size;
        base_elem_size = elem_size;
        struct_id = local->struct_id;
        pointer_level = (uint8_t)(local->pointer_level - 1u);
        is_signed = local->is_signed;
    } else if (src->kind == ND_VAR && src->global_idx >= 0 &&
               (uint32_t)src->global_idx < p->global_count) {
        uint32_t global_idx = (uint32_t)src->global_idx;
        mcc_global_t* glob = &p->globals[global_idx];
        if (glob->pointer_level == 0u) {
            return;
        }
        object_size = glob->elem_size == 0u ? 8u : glob->elem_size;
        elem_size = glob->base_elem_size == 0u ? object_size : glob->base_elem_size;
        base_elem_size = elem_size;
        struct_id = glob->struct_id;
        pointer_level = (uint8_t)(glob->pointer_level - 1u);
        is_signed = glob->is_signed;
    }

    if (object_size == 0u) {
        return;
    }
    n->field_size = object_size;
    n->field_elem_size = elem_size == 0u ? object_size : elem_size;
    n->field_base_elem_size = base_elem_size == 0u ? n->field_elem_size : base_elem_size;
    n->field_struct_id = struct_id;
    n->field_pointer_level = pointer_level;
    n->field_is_signed = is_signed;
    n->field_is_array = (uint8_t)(pointer_level == 0u &&
                                  n->field_base_elem_size != 0u &&
                                  object_size > n->field_base_elem_size);
}

static uint8_t parser_expr_is_unsigned(parser_t* p, node_t* n) {
    mcc_function_t* fn;
    if (!p || !n) {
        return 0u;
    }
    if (n->field_pointer_level > 0u || n->field_is_array ||
        n->kind == ND_ADDR || n->kind == ND_FUNC_ADDR || n->kind == ND_STR) {
        return 1u;
    }
    if (n->field_size != 0u || n->field_elem_size != 0u) {
        return n->field_is_signed ? 0u : 1u;
    }
    fn = parser_current_function(p);
    if (n->kind == ND_VAR) {
        if (fn && n->local_idx >= 0 && (uint32_t)n->local_idx < fn->local_count) {
            local_t* local = &fn->locals[n->local_idx];
            if (local->pointer_level > 0u || local->is_array) {
                return 1u;
            }
            return local->is_signed ? 0u : 1u;
        }
        if (n->global_idx >= 0 && (uint32_t)n->global_idx < p->global_count) {
            mcc_global_t* glob = &p->globals[n->global_idx];
            if (glob->pointer_level > 0u || glob->is_array) {
                return 1u;
            }
            return glob->is_signed ? 0u : 1u;
        }
    }
    switch (n->kind) {
        case ND_ADD:
        case ND_SUB:
        case ND_MUL:
        case ND_DIV:
        case ND_MOD:
        case ND_BITAND:
        case ND_BITXOR:
        case ND_BITOR:
        case ND_SHL:
        case ND_SHR:
            return (uint8_t)(parser_expr_is_unsigned(p, n->lhs) ||
                             parser_expr_is_unsigned(p, n->rhs));
        case ND_COND:
            return (uint8_t)(parser_expr_is_unsigned(p, n->then_branch) ||
                             parser_expr_is_unsigned(p, n->else_branch));
        default:
            return 0u;
    }
}

static int parser_add_local_ex(
    parser_t* p,
    token_t* tok,
    uint32_t size,
    uint8_t is_array,
    uint32_t elem_size,
    uint32_t base_elem_size,
    uint32_t struct_id,
    uint8_t pointer_level,
    uint8_t is_signed
) {
    mcc_function_t* fn = parser_current_function(p);
    local_t* local;
    uint32_t alloc_size;
    if (!fn) {
        mya_putln("mcc: parser internal error: no active function");
        return -1;
    }
    if (fn->local_count >= MCC_MAX_LOCALS) {
        mya_putln("mcc: too many local variables");
        return -1;
    }
    if (mcc_function_ensure_local_capacity(fn, fn->local_count + 1u) != 0) {
        return -1;
    }
    if (tok->len + 1u > MCC_MAX_LOCAL_NAME) {
        mya_putln("mcc: local variable name too long");
        return -1;
    }
    if (size == 0u || size > MCC_MAX_LOCAL_OBJECT_SIZE) {
        mya_putln("mcc: unsupported local size");
        return -1;
    }
    alloc_size = align_up_u32(size, 8u);
    if (fn->stack_size > MCC_MAX_STACK_FRAME_SIZE || alloc_size > MCC_MAX_STACK_FRAME_SIZE ||
        fn->stack_size + alloc_size < fn->stack_size ||
        fn->stack_size + alloc_size > MCC_MAX_STACK_FRAME_SIZE) {
        mya_putln("mcc: stack frame too large");
        return -1;
    }

    local = &fn->locals[fn->local_count];
    copy_text(local->name, MCC_MAX_LOCAL_NAME, tok->ptr, tok->len);
    local->name_len = tok->len;
    fn->stack_size += alloc_size;
    local->offset = (int32_t)fn->stack_size;
    local->size = size;
    local->elem_size = elem_size == 0u ? 8u : elem_size;
    local->base_elem_size = base_elem_size == 0u ? local->elem_size : base_elem_size;
    local->struct_id = struct_id;
    local->global_idx = -1;
    local->pointer_level = pointer_level;
    local->is_signed = is_signed ? 1u : 0u;
    local->is_array = is_array ? 1u : 0u;
    local->is_static = 0u;
    local->active = 1u;
    fn->local_count++;
    return (int)(fn->local_count - 1u);
}

static int append_u32_decimal(char* out, uint32_t cap, uint32_t* pos, uint32_t value) {
    char digits[10];
    uint32_t n = 0u;
    if (!out || !pos || cap == 0u) {
        return -1;
    }
    do {
        digits[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0u && n < (uint32_t)sizeof(digits));
    while (n > 0u) {
        if (*pos + 1u >= cap) {
            return -1;
        }
        out[(*pos)++] = digits[--n];
    }
    out[*pos] = '\0';
    return 0;
}

static int make_static_local_global_name(parser_t* p, char* out, uint32_t cap, uint32_t* out_len) {
    static const char prefix[] = "__mcc_static_";
    uint32_t serial = p ? p->global_count : 0u;
    if (!out || !out_len || cap == 0u) {
        return -1;
    }
    for (;;) {
        uint32_t pos = 0u;
        for (uint32_t i = 0u; prefix[i]; i++) {
            if (pos + 1u >= cap) {
                return -1;
            }
            out[pos++] = prefix[i];
        }
        if (append_u32_decimal(out, cap, &pos, serial) != 0) {
            return -1;
        }
        if (!p || parser_find_global(p, out, pos) < 0) {
            *out_len = pos;
            return 0;
        }
        serial++;
    }
}

static int parser_add_static_local_alias(parser_t* p, token_t* tok, uint32_t global_idx) {
    mcc_function_t* fn = parser_current_function(p);
    mcc_global_t* glob;
    local_t* local;
    if (!fn || !tok || tok->kind != TK_IDENT || global_idx >= p->global_count) {
        return -1;
    }
    if (fn->local_count >= MCC_MAX_LOCALS) {
        mya_putln("mcc: too many local variables");
        return -1;
    }
    if (tok->len + 1u > MCC_MAX_LOCAL_NAME) {
        mya_putln("mcc: local variable name too long");
        return -1;
    }
    if (mcc_function_ensure_local_capacity(fn, fn->local_count + 1u) != 0) {
        return -1;
    }
    glob = &p->globals[global_idx];
    local = &fn->locals[fn->local_count++];
    copy_text(local->name, MCC_MAX_LOCAL_NAME, tok->ptr, tok->len);
    local->name_len = tok->len;
    local->offset = 0;
    local->size = glob->size;
    local->elem_size = glob->elem_size;
    local->base_elem_size = glob->base_elem_size;
    local->struct_id = glob->struct_id;
    local->global_idx = (int32_t)global_idx;
    local->pointer_level = glob->pointer_level;
    local->is_signed = glob->is_signed;
    local->is_array = glob->is_array;
    local->is_static = 1u;
    local->active = 1u;
    return (int)(fn->local_count - 1u);
}

static node_t* parse_expr(parser_t* p);
static node_t* parse_assign(parser_t* p);
static node_t* parse_stmt(parser_t* p);
static int parse_global_after_head(parser_t* p, type_spec_t* ty, token_t* ident);
static void skip_text_space(const char* text, uint32_t len, uint32_t* pos);
static int parse_text_u32(const char* text, uint32_t len, uint32_t* pos, uint32_t* out);
static int read_file_all(const char* path, uint8_t** out_buf, uint32_t* out_size);
static int read_file_all_quiet(const char* path, uint8_t** out_buf, uint32_t* out_size);

static int parser_string_sequence_part(
    parser_t* p,
    token_t* tok,
    const uint8_t** out_data,
    uint32_t* out_len
) {
    if (!p || !tok) {
        return 0;
    }
    if (tok->kind == TK_STR) {
        if (out_data) {
            *out_data = tok->str_data;
        }
        if (out_len) {
            *out_len = tok->str_len;
        }
        return 1;
    }
    if (tok->kind == TK_IDENT &&
        (parser_user_const_str(p, tok, out_data, out_len) ||
         token_builtin_const_str(tok, out_data, out_len))) {
        return 1;
    }
    return 0;
}

static int parser_string_sequence_span(parser_t* p, uint32_t pos, uint32_t* out_count, uint32_t* out_len) {
    uint32_t count = 0u;
    uint32_t total = 0u;
    uint32_t part_len = 0u;
    if (!p || pos >= p->tok_count || !out_len ||
        !parser_string_sequence_part(p, &p->toks[pos], NULL, &part_len)) {
        return -1;
    }
    while (pos < p->tok_count && parser_string_sequence_part(p, &p->toks[pos], NULL, &part_len)) {
        if (part_len > MCC_MAX_INLINE_SOURCE_SIZE || total > MCC_MAX_INLINE_SOURCE_SIZE - part_len) {
            mya_putln("mcc: parser: string literal sequence is too large");
            return -1;
        }
        total += part_len;
        count++;
        pos++;
    }
    if (out_count) {
        *out_count = count;
    }
    *out_len = total;
    return 0;
}

static int parser_count_braced_initializer_items(parser_t* p, uint32_t pos, uint32_t* out_count) {
    uint32_t count = 0u;
    uint32_t depth = 0u;
    uint8_t saw_item = 0u;
    if (!p || !out_count || pos >= p->tok_count || !token_is_punc(&p->toks[pos], "{")) {
        return -1;
    }
    pos++;
    if (pos < p->tok_count && token_is_punc(&p->toks[pos], "}")) {
        *out_count = 0u;
        return 0;
    }
    while (pos < p->tok_count && p->toks[pos].kind != TK_EOF) {
        token_t* tok = &p->toks[pos];
        if (depth == 0u && token_is_punc(tok, "}")) {
            if (saw_item) {
                count++;
            }
            *out_count = count;
            return 0;
        }
        if (depth == 0u && token_is_punc(tok, ",")) {
            count++;
            saw_item = 0u;
            pos++;
            if (pos < p->tok_count && token_is_punc(&p->toks[pos], "}")) {
                *out_count = count;
                return 0;
            }
            continue;
        }
        if (token_is_punc(tok, "{") || token_is_punc(tok, "(") || token_is_punc(tok, "[")) {
            depth++;
        } else if (token_is_punc(tok, "}") || token_is_punc(tok, ")") || token_is_punc(tok, "]")) {
            if (depth == 0u) {
                return -1;
            }
            depth--;
        }
        saw_item = 1u;
        pos++;
    }
    return -1;
}

static int parser_parse_string_literal_sequence(
    parser_t* p,
    const uint8_t** out_data,
    uint32_t* out_len
) {
    uint32_t start;
    uint32_t count;
    uint32_t total;
    uint32_t alloc_size;
    uint8_t* data;
    uint32_t cursor = 0u;

    if (!p || !out_data || !out_len ||
        parser_string_sequence_span(p, p->pos, &count, &total) != 0) {
        return -1;
    }
    start = p->pos;
    if (count == 1u) {
        if (!parser_string_sequence_part(p, &p->toks[start], out_data, out_len)) {
            return -1;
        }
        p->pos++;
        return 0;
    }

    alloc_size = total;
    if (alloc_size == 0u) {
        alloc_size = 1u;
    }
    data = (uint8_t*)mya_malloc(alloc_size);
    if (!data) {
        mya_putln("mcc: out of memory (string literal sequence)");
        mya_puts("mcc: string sequence bytes=");
        mya_put_u32(total);
        mya_puts(" count=");
        mya_put_u32(count);
        mya_puts("\n");
        return -1;
    }
    for (uint32_t i = 0u; i < count; i++) {
        token_t* part = &p->toks[start + i];
        const uint8_t* part_data;
        uint32_t part_len;
        if (!parser_string_sequence_part(p, part, &part_data, &part_len)) {
            mya_free(data);
            return -1;
        }
        for (uint32_t j = 0u; j < part_len; j++) {
            data[cursor++] = part_data[j];
        }
    }
    *out_data = data;
    *out_len = total;
    p->pos = start + count;
    return 0;
}

static int parse_call_arguments_after_open(parser_t* p, node_t* call) {
    node_t* head = NULL;
    node_t* tail = NULL;
    if (!p || !call) {
        return -1;
    }
    if (!parser_match_punc(p, ")")) {
        for (;;) {
            node_t* arg = parse_expr(p);
            if (!arg) {
                return -1;
            }
            if (!head) {
                head = arg;
                tail = arg;
            } else {
                tail->next = arg;
                tail = arg;
            }
            call->arg_count++;
            if (parser_match_punc(p, ")")) {
                break;
            }
            if (parser_expect_punc(p, ",") != 0) {
                return -1;
            }
        }
    }
    call->args = head;
    return 0;
}

static node_t* parse_compound_literal_after_open(parser_t* p) {
    uint32_t start_pos = p ? p->pos : 0u;
    type_spec_t ty;
    uint32_t first_count;
    uint32_t trailing_count = 1u;
    uint32_t scalar_elem_size;
    uint32_t local_elem_size;
    uint32_t local_size;
    char anon_name[MCC_MAX_LOCAL_NAME];
    uint32_t anon_len = 0u;
    token_t anon_tok;
    int idx;
    node_t* n;
    mcc_function_t* fn;

    if (!p || !parser_is_type_start(p)) {
        return NULL;
    }
    if (parser_parse_type_spec(p, &ty, 1u) != 0) {
        p->pos = start_pos;
        return NULL;
    }
    if (ty.base_kw == KW_VOID && ty.pointer_level == 0u) {
        p->pos = start_pos;
        return NULL;
    }
    if (!parser_match_punc(p, "[")) {
        p->pos = start_pos;
        return NULL;
    }
    if (parser_parse_const_u32(p, &first_count) != 0 || first_count == 0u ||
        parser_expect_punc(p, "]") != 0) {
        mya_putln("mcc: parser: bad compound literal array size");
        p->pos = start_pos;
        return NULL;
    }
    scalar_elem_size = ty.size == 0u ? (ty.elem_size == 0u ? 8u : ty.elem_size) : ty.size;
    while (parser_match_punc(p, "[")) {
        uint32_t dim_count;
        if (parser_parse_const_u32(p, &dim_count) != 0 || dim_count == 0u ||
            parser_expect_punc(p, "]") != 0 ||
            trailing_count > MCC_MAX_LOCAL_OBJECT_SIZE / dim_count) {
            mya_putln("mcc: parser: bad compound literal array size");
            p->pos = start_pos;
            return NULL;
        }
        trailing_count *= dim_count;
    }
    if (parser_expect_punc(p, ")") != 0 || !parser_match_punc(p, "{")) {
        p->pos = start_pos;
        return NULL;
    }
    if (scalar_elem_size != 1u && scalar_elem_size != 2u &&
        scalar_elem_size != 4u && scalar_elem_size != 8u) {
        mya_putln("mcc: parser: unsupported compound literal element size");
        return NULL;
    }
    if (scalar_elem_size > MCC_MAX_LOCAL_OBJECT_SIZE / trailing_count) {
        mya_putln("mcc: parser: compound literal is too large");
        return NULL;
    }
    local_elem_size = scalar_elem_size * trailing_count;
    if (local_elem_size == 0u || first_count > MCC_MAX_LOCAL_OBJECT_SIZE / local_elem_size) {
        mya_putln("mcc: parser: compound literal is too large");
        return NULL;
    }
    local_size = first_count * local_elem_size;

    fn = parser_current_function(p);
    if (!fn) {
        return NULL;
    }
    {
        static const char prefix[] = "__mcc_compound_";
        for (uint32_t i = 0u; prefix[i]; i++) {
            if (anon_len + 1u >= sizeof(anon_name)) {
                mya_putln("mcc: parser: compound literal name too long");
                return NULL;
            }
            anon_name[anon_len++] = prefix[i];
        }
    }
    if (append_u32_decimal(anon_name, sizeof(anon_name), &anon_len, fn->local_count) != 0) {
        mya_putln("mcc: parser: compound literal name too long");
        return NULL;
    }
    anon_tok.kind = TK_IDENT;
    anon_tok.ptr = anon_name;
    anon_tok.len = anon_len;
    anon_tok.num = 0;
    anon_tok.unum = 0u;
    anon_tok.str_data = NULL;
    anon_tok.str_len = 0u;
    anon_tok.kw = 0u;

    idx = parser_add_local_ex(
        p,
        &anon_tok,
        local_size,
        1u,
        local_elem_size,
        scalar_elem_size,
        ty.struct_id,
        ty.pointer_level,
        ty.is_signed
    );
    if (idx < 0) {
        return NULL;
    }
    n = new_node(ND_COMPOUND_LITERAL);
    if (!n) {
        return NULL;
    }
    n->local_idx = idx;
    n->init_value_elem_size = scalar_elem_size;

    while (!parser_match_punc(p, "}")) {
        uint64_t value;
        node_t* init_expr = NULL;
        node_t* item;
        uint32_t init_pos = p->pos;
        if (n->arg_count >= local_size / scalar_elem_size ||
            n->arg_count >= MCC_MAX_GLOBAL_INIT_VALUES) {
            mya_putln("mcc: parser: too many compound literal values");
            return NULL;
        }
        if (parser_parse_const_u64(p, &value) != 0) {
            p->pos = init_pos;
            init_expr = parse_expr(p);
            if (!init_expr) {
                mya_putln("mcc: parser: bad compound literal value");
                return NULL;
            }
            value = 0u;
        }
        if (init_expr) {
            item = init_expr;
        } else {
            item = new_node(ND_NUM);
            if (!item) {
                return NULL;
            }
            item->val = (int64_t)value;
            item->uval = value;
        }
        if (!n->args) {
            n->args = item;
        } else {
            node_t* tail = n->args;
            while (tail->next) {
                tail = tail->next;
            }
            tail->next = item;
        }
        n->arg_count++;
        if (parser_match_punc(p, ",")) {
            if (parser_match_punc(p, "}")) {
                break;
            }
            continue;
        }
        if (parser_expect_punc(p, "}") != 0) {
            return NULL;
        }
        break;
    }
    return n;
}

static node_t* parse_primary(parser_t* p) {
    token_t* tok = parser_peek(p);

    if (parser_match_punc(p, "(")) {
        node_t* n = parse_expr(p);
        if (!n) {
            return NULL;
        }
        if (parser_expect_punc(p, ")") != 0) {
            return NULL;
        }
        return n;
    }

    if (tok->kind == TK_NUM) {
        node_t* n = new_node(ND_NUM);
        if (!n) {
            return NULL;
        }
        n->val = tok->num;
        n->uval = tok->unum;
        p->pos++;
        return n;
    }

    if (parser_string_sequence_part(p, tok, NULL, NULL)) {
        node_t* n = new_node(ND_STR);
        if (!n) {
            return NULL;
        }
        if (parser_parse_string_literal_sequence(p, &n->str_data, &n->str_len) != 0) {
            return NULL;
        }
        return n;
    }

    if (tok->kind == TK_IDENT) {
        token_t* ident = tok;
        uint64_t const_value64;
        const uint8_t* const_str_data;
        uint32_t const_str_len;
        p->pos++;

        if (token_builtin_const_u64(ident, &const_value64)) {
            node_t* n = new_node(ND_NUM);
            if (!n) {
                return NULL;
            }
            n->val = (int64_t)const_value64;
            n->uval = const_value64;
            return n;
        }
        if (parser_user_const_u64(p, ident, &const_value64)) {
            node_t* n = new_node(ND_NUM);
            if (!n) {
                return NULL;
            }
            n->val = (int64_t)const_value64;
            n->uval = const_value64;
            return n;
        }
        (void)const_str_data;
        (void)const_str_len;

        if (ident->len == 8u && str_eq_n(ident->ptr, "offsetof", 8u) && parser_match_punc(p, "(")) {
            type_spec_t ty;
            token_t* field;
            uint32_t field_offset;
            uint32_t field_size;
            node_t* n;
            if (parser_parse_type_spec(p, &ty, 0u) != 0 ||
                parser_expect_punc(p, ",") != 0 ||
                parser_expect_ident(p, &field) != 0 ||
                parser_expect_punc(p, ")") != 0) {
                return NULL;
            }
            if (ty.struct_id == STRUCT_NONE ||
                struct_field_lookup(p, ty.struct_id, field, &field_offset, &field_size) != 0) {
                mya_putln("mcc: parser: bad offsetof field");
                return NULL;
            }
            (void)field_size;
            n = new_node(ND_NUM);
            if (!n) {
                return NULL;
            }
            n->val = (int64_t)field_offset;
            n->uval = field_offset;
            return n;
        }

        if (parser_match_punc(p, "(")) {
            node_t* call = new_node(ND_CALL);
            int local_fnptr_idx = parser_find_local(p, ident->ptr, ident->len);
            int global_fnptr_idx = -1;
            uint8_t is_fnptr_call = 0u;
            if (!call) {
                return NULL;
            }
            if (local_fnptr_idx >= 0) {
                mcc_function_t* cur_fn = parser_current_function(p);
                if (cur_fn && (uint32_t)local_fnptr_idx < cur_fn->local_count &&
                    cur_fn->locals[local_fnptr_idx].pointer_level > 0u) {
                    is_fnptr_call = 1u;
                    if (cur_fn->locals[local_fnptr_idx].is_static &&
                        cur_fn->locals[local_fnptr_idx].global_idx >= 0) {
                        global_fnptr_idx = cur_fn->locals[local_fnptr_idx].global_idx;
                        local_fnptr_idx = -1;
                    }
                }
            } else {
                global_fnptr_idx = parser_find_global(p, ident->ptr, ident->len);
                if (global_fnptr_idx >= 0 && (uint32_t)global_fnptr_idx < p->global_count &&
                    p->globals[global_fnptr_idx].pointer_level > 0u) {
                    is_fnptr_call = 1u;
                }
            }
            if (is_fnptr_call) {
                node_t* base = new_node(ND_VAR);
                if (!base) {
                    return NULL;
                }
                call->kind = ND_CALL_PTR;
                base->local_idx = local_fnptr_idx;
                base->global_idx = global_fnptr_idx;
                call->lhs = base;
                if (parse_call_arguments_after_open(p, call) != 0) {
                    return NULL;
                }
                return call;
            }

            copy_text(call->call_name, sizeof(call->call_name), ident->ptr, ident->len);
            if (parse_call_arguments_after_open(p, call) != 0) {
                return NULL;
            }
            {
                int proto_idx = parser_find_function_proto(p, ident->ptr, ident->len);
                if (proto_idx >= 0 && (uint32_t)proto_idx < p->func_proto_count &&
                    p->func_proto_pointer_levels[(uint32_t)proto_idx] > 0u) {
                    call->field_struct_id = p->func_proto_struct_ids[(uint32_t)proto_idx];
                    call->field_elem_size = p->func_proto_elem_sizes[(uint32_t)proto_idx];
                    call->field_pointer_level = p->func_proto_pointer_levels[(uint32_t)proto_idx];
                    call->field_is_array = 0u;
                }
            }
            return call;
        }

        {
            int idx = parser_find_local(p, ident->ptr, ident->len);
            int global_idx = -1;
            node_t* n;
            if (idx >= 0) {
                mcc_function_t* cur_fn = parser_current_function(p);
                if (cur_fn && (uint32_t)idx < cur_fn->local_count &&
                    cur_fn->locals[idx].is_static &&
                    cur_fn->locals[idx].global_idx >= 0) {
                    global_idx = cur_fn->locals[idx].global_idx;
                    idx = -1;
                }
            }
            if (idx < 0 && global_idx < 0) {
                global_idx = parser_find_global(p, ident->ptr, ident->len);
                if (global_idx < 0) {
                    if (parser_find_function(p, ident->ptr, ident->len) >= 0 ||
                        parser_find_function_proto(p, ident->ptr, ident->len) >= 0) {
                        n = new_node(ND_FUNC_ADDR);
                        if (!n) {
                            return NULL;
                        }
                        copy_text(n->call_name, sizeof(n->call_name), ident->ptr, ident->len);
                        return n;
                    }
                    mya_puts("mcc: unknown identifier: ");
                    print_token_text(ident);
                    mya_puts("\n");
                    return NULL;
                }
            }
            n = new_node(ND_VAR);
            if (!n) {
                return NULL;
            }
            n->local_idx = idx;
            n->global_idx = global_idx;
            return n;
        }
    }

    mya_puts("mcc: parser: expected primary expression near: ");
    print_token_text(tok);
    mya_puts("\n");
    return NULL;
}

static node_t* parse_unary(parser_t* p) {
    {
        token_t* tok = parser_peek(p);
        if (tok->kind == TK_IDENT && tok->len == 6u && str_eq_n(tok->ptr, "sizeof", 6u)) {
            token_t* ident;
            int idx;
            node_t* n;
            mcc_function_t* fn;
            local_t* local;
            uint32_t size;
            uint32_t struct_id;
            p->pos++;
            if (parser_expect_punc(p, "(") != 0) {
                return NULL;
            }
            if (parser_match_punc(p, "*")) {
                if (parser_expect_ident(p, &ident) != 0) {
                    return NULL;
                }
                idx = parser_find_local(p, ident->ptr, ident->len);
                if (idx < 0) {
                    mya_putln("mcc: sizeof(*x) currently requires a local pointer");
                    return NULL;
                }
                fn = parser_current_function(p);
                if (!fn || (uint32_t)idx >= fn->local_count) {
                    return NULL;
                }
                local = &fn->locals[idx];
                if (local->elem_size == 0u) {
                    mya_putln("mcc: sizeof(*x) has unknown element size");
                    return NULL;
                }
                if (parser_expect_punc(p, ")") != 0) {
                    return NULL;
                }
                n = new_node(ND_NUM);
                if (!n) {
                    return NULL;
                }
                n->val = local->elem_size;
                n->uval = local->elem_size;
                return n;
            }
            {
                uint32_t save_pos = p->pos;
                type_spec_t sizeof_ty;
                if (parser_is_type_start(p) &&
                    parser_parse_type_spec(p, &sizeof_ty, 1u) == 0 &&
                    parser_match_punc(p, ")")) {
                    n = new_node(ND_NUM);
                    if (!n) {
                        return NULL;
                    }
                    n->val = sizeof_ty.size;
                    n->uval = sizeof_ty.size;
                    return n;
                }
                p->pos = save_pos;
            }
            if (parser_expect_ident(p, &ident) != 0) {
                return NULL;
            }
            idx = parser_find_local(p, ident->ptr, ident->len);
            fn = parser_current_function(p);
            if (!fn) {
                return NULL;
            }
            if (idx >= 0) {
                if ((uint32_t)idx >= fn->local_count) {
                    return NULL;
                }
                local = &fn->locals[idx];
                size = local->size;
                struct_id = local->struct_id;
                uint32_t elem_size = local->elem_size;
                uint8_t pointer_level = local->pointer_level;
                uint8_t is_array = local->is_array;
                for (;;) {
                    if (parser_match_punc(p, "[")) {
                        node_t* index_expr = parse_expr(p);
                        (void)index_expr;
                        if (!index_expr || parser_expect_punc(p, "]") != 0) {
                            return NULL;
                        }
                        if (!is_array && pointer_level == 0u) {
                            mya_putln("mcc: sizeof indexed value requires an array or pointer");
                            return NULL;
                        }
                        if (elem_size == 0u) {
                            mya_putln("mcc: sizeof indexed value requires an array or pointer");
                            return NULL;
                        }
                        size = elem_size;
                        is_array = 0u;
                        if (pointer_level > 0u) {
                            pointer_level--;
                        }
                        continue;
                    }
                    if (parser_match_punc(p, ".") || parser_match_punc(p, "->")) {
                        token_t* field;
                        user_field_t field_info;
                        uint32_t field_size;
                        uint32_t field_struct_id = struct_id;
                        if (parser_expect_ident(p, &field) != 0) {
                            return NULL;
                        }
                        uint32_t field_offset;
                        if (struct_field_lookup(p, field_struct_id, field, &field_offset, &field_size) != 0) {
                            mya_puts("mcc: sizeof unknown struct field: ");
                            print_token_text(field);
                            mya_puts(" struct=");
                            mya_put_u32(field_struct_id);
                            mya_puts("\n");
                            return NULL;
                        }
                        size = field_size;
                        elem_size = field_size;
                        struct_id = STRUCT_NONE;
                        pointer_level = 0u;
                        is_array = field_size > 8u ? 1u : 0u;
                        if (parser_user_field_info(p, field_struct_id, field, &field_info)) {
                            size = field_info.size;
                            elem_size = field_info.elem_size;
                            struct_id = field_info.struct_id;
                            pointer_level = field_info.pointer_level;
                            is_array = field_info.is_array;
                        }
                        continue;
                    }
                    break;
                }
            } else {
                int global_idx = parser_find_global(p, ident->ptr, ident->len);
                if (global_idx < 0 || (uint32_t)global_idx >= p->global_count) {
                    mya_putln("mcc: sizeof currently requires a known variable");
                    return NULL;
                }
                local = NULL;
                size = p->globals[global_idx].size;
                struct_id = p->globals[global_idx].struct_id;
                {
                    mcc_global_t* glob = &p->globals[global_idx];
                    uint32_t elem_size = glob->elem_size;
                    uint8_t pointer_level = glob->pointer_level;
                    uint8_t is_array = glob->is_array;
                    for (;;) {
                        if (parser_match_punc(p, "[")) {
                            node_t* index_expr = parse_expr(p);
                            (void)index_expr;
                            if (!index_expr || parser_expect_punc(p, "]") != 0) {
                                return NULL;
                            }
                            if (!is_array && pointer_level == 0u) {
                                mya_putln("mcc: sizeof indexed value requires an array or pointer");
                                return NULL;
                            }
                            if (elem_size == 0u) {
                                mya_putln("mcc: sizeof indexed value requires an array or pointer");
                                return NULL;
                            }
                            size = elem_size;
                            is_array = 0u;
                            if (pointer_level > 0u) {
                                pointer_level--;
                            }
                            continue;
                        }
                        if (parser_match_punc(p, ".") || parser_match_punc(p, "->")) {
                            token_t* field;
                            user_field_t field_info;
                            uint32_t field_size;
                            uint32_t field_struct_id = struct_id;
                            if (parser_expect_ident(p, &field) != 0) {
                                return NULL;
                            }
                            uint32_t field_offset;
                            if (struct_field_lookup(p, field_struct_id, field, &field_offset, &field_size) != 0) {
                                mya_puts("mcc: sizeof unknown struct field: ");
                                print_token_text(field);
                                mya_puts(" struct=");
                                mya_put_u32(field_struct_id);
                                mya_puts("\n");
                                return NULL;
                            }
                            size = field_size;
                            elem_size = field_size;
                            struct_id = STRUCT_NONE;
                            pointer_level = 0u;
                            is_array = field_size > 8u ? 1u : 0u;
                            if (parser_user_field_info(p, field_struct_id, field, &field_info)) {
                                size = field_info.size;
                                elem_size = field_info.elem_size;
                                struct_id = field_info.struct_id;
                                pointer_level = field_info.pointer_level;
                                is_array = field_info.is_array;
                            }
                            continue;
                        }
                        break;
                    }
                }
            }
            if (parser_expect_punc(p, ")") != 0) {
                return NULL;
            }
            n = new_node(ND_NUM);
            if (!n) {
                return NULL;
            }
            n->val = size;
            n->uval = size;
            return n;
        }
    }
    if (parser_match_punc(p, "(")) {
        uint32_t save_pos = p->pos;
        node_t* compound = parse_compound_literal_after_open(p);
        if (compound) {
            return compound;
        }
        p->pos = save_pos;
        type_spec_t cast_ty;
        if (parser_is_type_start(p) &&
            parser_parse_type_spec(p, &cast_ty, 1u) == 0 &&
            parser_match_punc(p, ")")) {
            node_t* cast_expr = parse_unary(p);
            uint8_t expr_is_array = cast_expr ? cast_expr->field_is_array : 0u;
            if (cast_expr && cast_ty.pointer_level > 0u && cast_ty.elem_size != 0u) {
                cast_expr->field_elem_size = cast_ty.elem_size;
                cast_expr->field_struct_id = cast_ty.struct_id;
                cast_expr->field_pointer_level = cast_ty.pointer_level;
                cast_expr->field_is_signed = cast_ty.is_signed;
                cast_expr->field_is_array = expr_is_array;
            }
            return cast_expr;
        }
        p->pos = save_pos;
        p->pos--;
    }
    if (parser_match_punc(p, "+")) {
        return parse_unary(p);
    }
    if (parser_match_punc(p, "-")) {
        node_t* n = new_node(ND_NEG);
        if (!n) {
            return NULL;
        }
        n->lhs = parse_unary(p);
        return n->lhs ? n : NULL;
    }
    if (parser_match_punc(p, "!")) {
        node_t* n = new_node(ND_NOT);
        if (!n) {
            return NULL;
        }
        n->lhs = parse_unary(p);
        return n->lhs ? n : NULL;
    }
    if (parser_match_punc(p, "~")) {
        node_t* n = new_node(ND_BITNOT);
        if (!n) {
            return NULL;
        }
        n->lhs = parse_unary(p);
        return n->lhs ? n : NULL;
    }
    if (parser_match_punc(p, "++")) {
        node_t* n = new_node(ND_PRE_INC);
        if (!n) {
            return NULL;
        }
        n->lhs = parse_unary(p);
        if (!n->lhs) {
            return NULL;
        }
        parser_apply_expr_type(p, n, n->lhs);
        return n;
    }
    if (parser_match_punc(p, "--")) {
        node_t* n = new_node(ND_PRE_DEC);
        if (!n) {
            return NULL;
        }
        n->lhs = parse_unary(p);
        if (!n->lhs) {
            return NULL;
        }
        parser_apply_expr_type(p, n, n->lhs);
        return n;
    }
    if (parser_match_punc(p, "*")) {
        node_t* n = new_node(ND_DEREF);
        if (!n) {
            return NULL;
        }
        n->lhs = parse_unary(p);
        if (!n->lhs) {
            return NULL;
        }
        parser_apply_deref_type(p, n);
        return n;
    }
    if (parser_match_punc(p, "&")) {
        node_t* n = new_node(ND_ADDR);
        if (!n) {
            return NULL;
        }
        n->lhs = parse_unary(p);
        return n->lhs ? n : NULL;
    }
    {
        node_t* n = parse_primary(p);
        if (!n) {
            return NULL;
        }
        for (;;) {
            if (parser_match_punc(p, "[")) {
                node_t* idx = parse_expr(p);
                node_t* m;
                if (!idx) {
                    return NULL;
                }
                if (parser_expect_punc(p, "]") != 0) {
                    return NULL;
                }
                m = new_node(ND_INDEX);
                if (!m) {
                    return NULL;
                }
                m->lhs = n;
                m->rhs = idx;
                {
                    mcc_function_t* fn = parser_current_function(p);
                    uint32_t object_size = 0u;
                    uint32_t base_elem_size = 0u;
                    uint32_t struct_id = STRUCT_NONE;
                    uint8_t pointer_level = 0u;
                    uint8_t is_array = 0u;
                    uint8_t is_signed = 0u;

                    if (n->field_pointer_level > 0u && n->field_elem_size != 0u && !n->field_is_array) {
                        object_size = n->field_elem_size;
                        base_elem_size = n->field_base_elem_size == 0u ? n->field_elem_size : n->field_base_elem_size;
                        struct_id = n->field_struct_id;
                        pointer_level = (uint8_t)(n->field_pointer_level - 1u);
                        is_array = (uint8_t)(base_elem_size != 0u && object_size > base_elem_size);
                        is_signed = n->field_is_signed;
                    } else if (n->kind == ND_VAR && fn && n->local_idx >= 0 &&
                        (uint32_t)n->local_idx < fn->local_count) {
                        local_t* local = &fn->locals[n->local_idx];
                        object_size = local->elem_size;
                        base_elem_size = local->base_elem_size;
                        struct_id = local->struct_id;
                        pointer_level = (local->is_array || local->pointer_level == 0u)
                            ? local->pointer_level
                            : (uint8_t)(local->pointer_level - 1u);
                        is_array = (uint8_t)((local->is_array || local->pointer_level > 0u) &&
                                             base_elem_size != 0u &&
                                             object_size > base_elem_size);
                        is_signed = local->is_signed;
                    } else if (n->kind == ND_VAR && n->global_idx >= 0 &&
                               (uint32_t)n->global_idx < p->global_count) {
                        mcc_global_t* glob = &p->globals[n->global_idx];
                        object_size = glob->elem_size;
                        base_elem_size = glob->base_elem_size;
                        struct_id = glob->struct_id;
                        pointer_level = (glob->is_array || glob->pointer_level == 0u)
                            ? glob->pointer_level
                            : (uint8_t)(glob->pointer_level - 1u);
                        is_array = (uint8_t)((glob->is_array || glob->pointer_level > 0u) &&
                                             base_elem_size != 0u &&
                                             object_size > base_elem_size);
                        is_signed = glob->is_signed;
                    } else if (n->kind == ND_INDEX && n->field_is_array && n->field_elem_size != 0u) {
                        object_size = n->field_elem_size;
                        base_elem_size = n->field_base_elem_size == 0u ? n->field_elem_size : n->field_base_elem_size;
                        struct_id = n->field_struct_id;
                        pointer_level = n->field_pointer_level;
                        is_array = (uint8_t)(base_elem_size != 0u && object_size > base_elem_size);
                        is_signed = n->field_is_signed;
                    } else if (n->kind == ND_FIELD &&
                               (n->field_is_array || n->field_pointer_level > 0u || n->field_size > 8u)) {
                        object_size = n->field_elem_size == 0u ? n->field_size : n->field_elem_size;
                        base_elem_size = n->field_base_elem_size == 0u ? object_size : n->field_base_elem_size;
                        struct_id = n->field_struct_id;
                        pointer_level = (n->field_is_array || n->field_pointer_level == 0u)
                            ? n->field_pointer_level
                            : (uint8_t)(n->field_pointer_level - 1u);
                        is_array = (uint8_t)((n->field_is_array || n->field_pointer_level > 0u) &&
                                             base_elem_size != 0u &&
                                             object_size > base_elem_size);
                        is_signed = n->field_is_signed;
                    }
                    if (object_size != 0u) {
                        m->field_size = object_size;
                        m->field_elem_size = base_elem_size == 0u ? object_size : base_elem_size;
                        m->field_base_elem_size = base_elem_size == 0u ? object_size : base_elem_size;
                        m->field_struct_id = struct_id;
                        m->field_pointer_level = pointer_level;
                        m->field_is_signed = is_signed;
                        m->field_is_array = is_array;
                        if (m->field_pointer_level > 0u &&
                            m->field_struct_id >= STRUCT_USER_BASE &&
                            m->field_elem_size <= 8u) {
                            uint32_t pointee_size = parser_user_struct_size_by_id(p, m->field_struct_id);
                            if (pointee_size != 0u) {
                                m->field_elem_size = pointee_size;
                                m->field_base_elem_size = pointee_size;
                            }
                        }
                    }
                }
                n = m;
                continue;
            }
            if (parser_match_punc(p, ".")) {
                token_t* field;
                node_t* m;
                uint32_t field_offset;
                uint32_t field_size;
                uint32_t struct_id;
                user_field_t field_info;
                uint8_t has_field_info;
                mcc_function_t* fn = parser_current_function(p);
                if (parser_expect_ident(p, &field) != 0) {
                    return NULL;
                }
                if (g_mcc_trace_verbose) {
                    mya_puts("mcc: trace: field ");
                    print_token_text(field);
                    mya_puts(" base_kind=");
                    mya_put_u32((uint32_t)n->kind);
                    mya_puts(" local=");
                    mya_put_u32((uint32_t)n->local_idx);
                    mya_puts(" global=");
                    mya_put_u32((uint32_t)n->global_idx);
                    mya_puts("\n");
                }
                if (!fn) {
                    return NULL;
                }
                if (parser_dot_struct_id(p, fn, n, &struct_id) != 0) {
                    mya_putln("mcc: field access currently requires a struct variable or struct array element");
                    return NULL;
                }
                if (g_mcc_trace_verbose) {
                    mya_puts("mcc: trace: field struct=");
                    mya_put_u32(struct_id);
                    mya_puts(" types=");
                    mya_put_u32(p->user_type_count);
                    mya_puts("\n");
                }
                if (struct_field_lookup(p, struct_id, field, &field_offset, &field_size) != 0) {
                    mya_puts("mcc: unknown struct field: ");
                    print_token_text(field);
                    mya_puts(" struct=");
                    mya_put_u32(struct_id);
                    mya_puts(" pos=");
                    mya_put_u32(p->pos);
                    mya_puts(" types=");
                    mya_put_u32(p->user_type_count);
                    mya_puts("\n");
                    return NULL;
                }
                if (g_mcc_trace_verbose) {
                    mya_puts("mcc: trace: field lookup ok offset=");
                    mya_put_u32(field_offset);
                    mya_puts(" size=");
                    mya_put_u32(field_size);
                    mya_puts("\n");
                }
                m = new_node(ND_FIELD);
                if (!m) {
                    return NULL;
                }
                m->lhs = n;
                m->field_offset = field_offset;
                m->field_size = field_size;
                m->field_elem_size = field_size;
                m->field_base_elem_size = field_size;
                m->field_struct_id = STRUCT_NONE;
                m->field_pointer_level = 0u;
                m->field_is_signed = 0u;
                m->field_is_array = field_size > 8u ? 1u : 0u;
                has_field_info = (uint8_t)parser_user_field_info(p, struct_id, field, &field_info);
                if (g_mcc_trace_verbose) {
                    mya_puts("mcc: trace: field info=");
                    mya_put_u32((uint32_t)has_field_info);
                    mya_puts("\n");
                }
                if (has_field_info) {
                    m->field_elem_size = field_info.elem_size;
                    m->field_base_elem_size = field_info.base_elem_size;
                    m->field_struct_id = field_info.struct_id;
                    m->field_pointer_level = field_info.pointer_level;
                    m->field_is_signed = field_info.is_signed;
                    m->field_is_array = field_info.is_array;
                }
                n = m;
                continue;
            }
            if (parser_match_punc(p, "->")) {
                token_t* field;
                node_t* m;
                uint32_t field_offset;
                uint32_t field_size;
                uint32_t struct_id;
                user_field_t field_info;
                uint8_t has_field_info;
                mcc_function_t* fn = parser_current_function(p);
                if (parser_expect_ident(p, &field) != 0) {
                    return NULL;
                }
                if (g_mcc_trace_verbose) {
                    mya_puts("mcc: trace: arrow ");
                    print_token_text(field);
                    mya_puts(" base_kind=");
                    mya_put_u32((uint32_t)n->kind);
                    mya_puts("\n");
                }
                if (!fn) {
                    return NULL;
                }
                if (parser_arrow_struct_id(p, fn, n, &struct_id) != 0) {
                    mya_putln("mcc: arrow field access currently requires a struct pointer");
                    return NULL;
                }
                if (g_mcc_trace_verbose) {
                    mya_puts("mcc: trace: arrow struct=");
                    mya_put_u32(struct_id);
                    mya_puts(" types=");
                    mya_put_u32(p->user_type_count);
                    mya_puts("\n");
                }
                if (struct_field_lookup(p, struct_id, field, &field_offset, &field_size) != 0) {
                    mya_puts("mcc: unknown struct field: ");
                    print_token_text(field);
                    mya_puts(" struct=");
                    mya_put_u32(struct_id);
                    mya_puts(" pos=");
                    mya_put_u32(p->pos);
                    mya_puts(" types=");
                    mya_put_u32(p->user_type_count);
                    mya_puts("\n");
                    return NULL;
                }
                m = new_node(ND_FIELD);
                if (!m) {
                    return NULL;
                }
                m->lhs = n;
                m->field_offset = field_offset;
                m->field_size = field_size;
                m->field_elem_size = field_size;
                m->field_base_elem_size = field_size;
                m->field_struct_id = STRUCT_NONE;
                m->field_pointer_level = 0u;
                m->field_is_signed = 0u;
                m->field_is_array = field_size > 8u ? 1u : 0u;
                has_field_info = (uint8_t)parser_user_field_info(p, struct_id, field, &field_info);
                if (has_field_info) {
                    m->field_elem_size = field_info.elem_size;
                    m->field_base_elem_size = field_info.base_elem_size;
                    m->field_struct_id = field_info.struct_id;
                    m->field_pointer_level = field_info.pointer_level;
                    m->field_is_signed = field_info.is_signed;
                    m->field_is_array = field_info.is_array;
                }
                n = m;
                continue;
            }
            if (parser_match_punc(p, "(")) {
                node_t* call = new_node(ND_CALL_PTR);
                node_t* head = NULL;
                node_t* tail = NULL;
                if (!call) {
                    return NULL;
                }
                call->lhs = n;
                if (!parser_match_punc(p, ")")) {
                    for (;;) {
                        node_t* arg = parse_expr(p);
                        if (!arg) {
                            return NULL;
                        }
                        if (!head) {
                            head = arg;
                            tail = arg;
                        } else {
                            tail->next = arg;
                            tail = arg;
                        }
                        call->arg_count++;
                        if (parser_match_punc(p, ")")) {
                            break;
                        }
                        if (parser_expect_punc(p, ",") != 0) {
                            return NULL;
                        }
                    }
                }
                call->args = head;
                n = call;
                continue;
            }
            if (parser_match_punc(p, "++")) {
                node_t* m = new_node(ND_POST_INC);
                if (!m) {
                    return NULL;
                }
                m->lhs = n;
                parser_apply_expr_type(p, m, n);
                n = m;
                continue;
            }
            if (parser_match_punc(p, "--")) {
                node_t* m = new_node(ND_POST_DEC);
                if (!m) {
                    return NULL;
                }
                m->lhs = n;
                parser_apply_expr_type(p, m, n);
                n = m;
                continue;
            }
            break;
        }
        return n;
    }
}

static node_t* parse_mul(parser_t* p) {
    node_t* n = parse_unary(p);
    if (!n) {
        return NULL;
    }
    for (;;) {
        node_t* rhs;
        node_t* m;
        if (parser_match_punc(p, "*")) {
            rhs = parse_unary(p);
            if (!rhs) {
                return NULL;
            }
            m = new_node(ND_MUL);
        } else if (parser_match_punc(p, "/")) {
            rhs = parse_unary(p);
            if (!rhs) {
                return NULL;
            }
            m = new_node(ND_DIV);
        } else if (parser_match_punc(p, "%")) {
            rhs = parse_unary(p);
            if (!rhs) {
                return NULL;
            }
            m = new_node(ND_MOD);
        } else {
            break;
        }
        if (!m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        n = m;
    }
    return n;
}

static node_t* parse_add(parser_t* p) {
    node_t* n = parse_mul(p);
    if (!n) {
        return NULL;
    }
    for (;;) {
        node_t* rhs;
        node_t* m;
        if (parser_match_punc(p, "+")) {
            rhs = parse_mul(p);
            if (!rhs) {
                return NULL;
            }
            m = new_node(ND_ADD);
        } else if (parser_match_punc(p, "-")) {
            rhs = parse_mul(p);
            if (!rhs) {
                return NULL;
            }
            m = new_node(ND_SUB);
        } else {
            break;
        }
        if (!m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        n = m;
    }
    return n;
}

static node_t* parse_shift(parser_t* p) {
    node_t* n = parse_add(p);
    if (!n) {
        return NULL;
    }
    for (;;) {
        node_t* rhs;
        node_t* m;
        if (parser_match_punc(p, "<<")) {
            rhs = parse_add(p);
            m = new_node(ND_SHL);
        } else if (parser_match_punc(p, ">>")) {
            rhs = parse_add(p);
            m = new_node(ND_SHR);
        } else {
            break;
        }
        if (!rhs || !m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        m->field_size = 8u;
        m->field_is_signed = 1u;
        m->compare_unsigned = (uint8_t)(parser_expr_is_unsigned(p, n) ||
                                        parser_expr_is_unsigned(p, rhs));
        n = m;
    }
    return n;
}

static node_t* parse_rel(parser_t* p) {
    node_t* n = parse_shift(p);
    if (!n) {
        return NULL;
    }
    for (;;) {
        node_t* rhs;
        node_t* m;
        if (parser_match_punc(p, "<")) {
            rhs = parse_shift(p);
            m = new_node(ND_LT);
        } else if (parser_match_punc(p, "<=")) {
            rhs = parse_shift(p);
            m = new_node(ND_LE);
        } else if (parser_match_punc(p, ">")) {
            rhs = parse_shift(p);
            m = new_node(ND_GT);
        } else if (parser_match_punc(p, ">=")) {
            rhs = parse_shift(p);
            m = new_node(ND_GE);
        } else {
            break;
        }
        if (!rhs || !m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        n = m;
    }
    return n;
}

static node_t* parse_eq(parser_t* p) {
    node_t* n = parse_rel(p);
    if (!n) {
        return NULL;
    }
    for (;;) {
        node_t* rhs;
        node_t* m;
        if (parser_match_punc(p, "==")) {
            rhs = parse_rel(p);
            m = new_node(ND_EQ);
        } else if (parser_match_punc(p, "!=")) {
            rhs = parse_rel(p);
            m = new_node(ND_NE);
        } else {
            break;
        }
        if (!rhs || !m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        n = m;
    }
    return n;
}

static node_t* parse_bitand(parser_t* p) {
    node_t* n = parse_eq(p);
    if (!n) {
        return NULL;
    }
    while (parser_match_punc(p, "&")) {
        node_t* rhs = parse_eq(p);
        node_t* m = new_node(ND_BITAND);
        if (!rhs || !m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        n = m;
    }
    return n;
}

static node_t* parse_bitxor(parser_t* p) {
    node_t* n = parse_bitand(p);
    if (!n) {
        return NULL;
    }
    while (parser_match_punc(p, "^")) {
        node_t* rhs = parse_bitand(p);
        node_t* m = new_node(ND_BITXOR);
        if (!rhs || !m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        n = m;
    }
    return n;
}

static node_t* parse_bitor(parser_t* p) {
    node_t* n = parse_bitxor(p);
    if (!n) {
        return NULL;
    }
    while (parser_match_punc(p, "|")) {
        node_t* rhs = parse_bitxor(p);
        node_t* m = new_node(ND_BITOR);
        if (!rhs || !m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        n = m;
    }
    return n;
}

static node_t* parse_logand(parser_t* p) {
    node_t* n = parse_bitor(p);
    if (!n) {
        return NULL;
    }
    while (parser_match_punc(p, "&&")) {
        node_t* rhs = parse_bitor(p);
        node_t* m = new_node(ND_LOGAND);
        if (!rhs || !m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        n = m;
    }
    return n;
}

static node_t* parse_logor(parser_t* p) {
    node_t* n = parse_logand(p);
    if (!n) {
        return NULL;
    }
    while (parser_match_punc(p, "||")) {
        node_t* rhs = parse_logand(p);
        node_t* m = new_node(ND_LOGOR);
        if (!rhs || !m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        n = m;
    }
    return n;
}

static node_t* parse_compound_assign_rhs(parser_t* p, node_t* lhs, node_kind_t op_kind) {
    node_t* rhs = parse_assign(p);
    node_t* op;
    node_t* m;
    if (!rhs) {
        return NULL;
    }
    if (lhs->kind != ND_VAR && lhs->kind != ND_INDEX && lhs->kind != ND_DEREF && lhs->kind != ND_FIELD) {
        mya_putln("mcc: compound assignment target must be assignable");
        return NULL;
    }
    op = new_node(op_kind);
    m = new_node(ND_ASSIGN);
    if (!op || !m) {
        return NULL;
    }
    op->lhs = lhs;
    op->rhs = rhs;
    m->lhs = lhs;
    m->rhs = op;
    return m;
}

static node_t* parse_assign(parser_t* p) {
    node_t* n = parse_logor(p);
    if (!n) {
        return NULL;
    }
    if (parser_match_punc(p, "?")) {
        node_t* then_expr = parse_expr(p);
        node_t* else_expr;
        node_t* m;
        if (!then_expr || parser_expect_punc(p, ":") != 0) {
            return NULL;
        }
        else_expr = parse_assign(p);
        if (!else_expr) {
            return NULL;
        }
        m = new_node(ND_COND);
        if (!m) {
            return NULL;
        }
        m->cond = n;
        m->then_branch = then_expr;
        m->else_branch = else_expr;
        return m;
    }
    if (parser_match_punc(p, "=")) {
        node_t* rhs = parse_assign(p);
        node_t* m;
        if (!rhs) {
            return NULL;
        }
        if (n->kind != ND_VAR && n->kind != ND_INDEX && n->kind != ND_DEREF && n->kind != ND_FIELD) {
            mya_putln("mcc: assignment target must be a local variable, pointer dereference, array element, or struct field");
            return NULL;
        }
        m = new_node(ND_ASSIGN);
        if (!m) {
            return NULL;
        }
        m->lhs = n;
        m->rhs = rhs;
        return m;
    }
    if (parser_match_punc(p, "+=")) {
        return parse_compound_assign_rhs(p, n, ND_ADD);
    }
    if (parser_match_punc(p, "-=")) {
        return parse_compound_assign_rhs(p, n, ND_SUB);
    }
    if (parser_match_punc(p, "*=")) {
        return parse_compound_assign_rhs(p, n, ND_MUL);
    }
    if (parser_match_punc(p, "/=")) {
        return parse_compound_assign_rhs(p, n, ND_DIV);
    }
    if (parser_match_punc(p, "%=")) {
        return parse_compound_assign_rhs(p, n, ND_MOD);
    }
    if (parser_match_punc(p, "<<=")) {
        return parse_compound_assign_rhs(p, n, ND_SHL);
    }
    if (parser_match_punc(p, ">>=")) {
        return parse_compound_assign_rhs(p, n, ND_SHR);
    }
    if (parser_match_punc(p, "&=")) {
        return parse_compound_assign_rhs(p, n, ND_BITAND);
    }
    if (parser_match_punc(p, "^=")) {
        return parse_compound_assign_rhs(p, n, ND_BITXOR);
    }
    if (parser_match_punc(p, "|=")) {
        return parse_compound_assign_rhs(p, n, ND_BITOR);
    }
    return n;
}

static node_t* parse_expr(parser_t* p) {
    return parse_assign(p);
}

static int parser_skip_asm_label(parser_t* p) {
    uint32_t depth;
    if (!parser_match_ident_text(p, "__asm__") && !parser_match_ident_text(p, "asm")) {
        return 0;
    }
    if (parser_expect_punc(p, "(") != 0) {
        return -1;
    }
    depth = 1u;
    while (depth > 0u) {
        token_t* tok = parser_peek(p);
        if (tok->kind == TK_EOF) {
            mya_putln("mcc: parser: unterminated asm label");
            return -1;
        }
        if (token_is_punc(tok, "(")) {
            depth++;
        } else if (token_is_punc(tok, ")")) {
            depth--;
        }
        p->pos++;
    }
    return 1;
}

static void parser_consume_declarator_pointers(parser_t* p, type_spec_t* ty) {
    uint32_t base_elem_size;
    uint8_t saw_ptr = 0u;

    if (!p || !ty) {
        return;
    }
    base_elem_size = ty->pointer_level == 0u
        ? (ty->elem_size == 0u ? (ty->size == 0u ? 8u : ty->size) : ty->elem_size)
        : (ty->pointer_level == 1u ? (ty->elem_size == 0u ? 8u : ty->elem_size) : 8u);
    while (parser_match_punc(p, "*")) {
        saw_ptr = 1u;
        if (ty->pointer_level < 16u) {
            ty->pointer_level++;
        }
        while (parser_match_kw(p, KW_CONST) || parser_match_kw(p, KW_VOLATILE)) {
        }
    }
    if (saw_ptr) {
        ty->size = 8u;
        ty->elem_size = ty->pointer_level == 1u ? base_elem_size : 8u;
    }
}

static node_t* parse_static_local_decl(parser_t* p, type_spec_t* ty) {
    token_t* ident;
    char static_name[MCC_MAX_LOCAL_NAME];
    uint32_t static_name_len = 0u;
    token_t static_ident;
    int global_idx;
    node_t* noop;

    parser_consume_declarator_pointers(p, ty);
    if (parser_expect_ident(p, &ident) != 0) {
        return NULL;
    }
    if (parser_skip_asm_label(p) < 0) {
        return NULL;
    }
    if (make_static_local_global_name(p, static_name, sizeof(static_name), &static_name_len) != 0) {
        mya_putln("mcc: parser: static local name too long");
        return NULL;
    }
    static_ident = *ident;
    static_ident.ptr = static_name;
    static_ident.len = static_name_len;
    if (parse_global_after_head(p, ty, &static_ident) != 0) {
        return NULL;
    }
    global_idx = parser_find_global(p, static_ident.ptr, static_ident.len);
    if (global_idx < 0 ||
        parser_add_static_local_alias(p, ident, (uint32_t)global_idx) < 0) {
        return NULL;
    }
    noop = new_node(ND_BLOCK);
    return noop;
}

static node_t* parse_decl_item(parser_t* p, const type_spec_t* base_ty) {
    type_spec_t ty;
    token_t* ident;
    uint32_t local_size = 8u;
    uint32_t elem_size = 8u;
    uint32_t base_elem_size = 8u;
    uint8_t is_array = 0u;
    uint8_t array_init_is_string = 0u;
    const uint8_t* array_init_str_data = NULL;
    uint32_t array_init_str_len = 0u;
    int idx;
    node_t* n;

    type_spec_copy(&ty, base_ty);
    parser_consume_declarator_pointers(p, &ty);
    local_size = ty.size == 0u ? 8u : ty.size;
    elem_size = ty.elem_size == 0u ? 8u : ty.elem_size;
    base_elem_size = ty.base_elem_size == 0u ? elem_size : ty.base_elem_size;
    is_array = ty.is_array;

    if (parser_expect_ident(p, &ident) != 0) {
        return NULL;
    }
    if (g_mcc_trace_verbose) {
        mya_puts("mcc: trace: decl ");
        print_token_text(ident);
        mya_puts(" ptr=");
        mya_put_u32((uint32_t)ty.pointer_level);
        mya_puts(" size=");
        mya_put_u32(ty.size);
        mya_puts("\n");
    }
    if (parser_skip_asm_label(p) < 0) {
        return NULL;
    }
    if (parser_match_punc(p, "[")) {
            if (g_mcc_trace_verbose) {
                mya_putln("mcc: trace: decl array");
            }
            uint32_t array_count;
            uint32_t trailing_count = 1u;
            elem_size = type_spec_declarator_array_elem_size(&ty);
            base_elem_size = type_spec_declarator_array_base_elem_size(&ty, elem_size);
            if (parser_match_punc(p, "]")) {
                token_t* eq_tok = parser_peek(p);
                token_t* str_tok = (p->pos + 1u < p->tok_count) ? &p->toks[p->pos + 1u] : NULL;
                token_t* list_tok = (p->pos + 1u < p->tok_count) ? &p->toks[p->pos + 1u] : NULL;
                uint32_t seq_str_len;
                uint32_t init_item_count;
                if (elem_size == 1u && token_is_punc(eq_tok, "=") && str_tok &&
                    parser_string_sequence_part(p, str_tok, &array_init_str_data, NULL)) {
                    if (parser_string_sequence_span(p, p->pos + 1u, NULL, &seq_str_len) != 0 ||
                        seq_str_len + 1u < seq_str_len) {
                        mya_putln("mcc: parser: bad string array initializer");
                        return NULL;
                    }
                    local_size = seq_str_len + 1u;
                    array_init_is_string = 1u;
                    array_init_str_len = seq_str_len;
                } else if (token_is_punc(eq_tok, "=") && list_tok && token_is_punc(list_tok, "{")) {
                    if (g_mcc_trace_verbose) {
                        mya_putln("mcc: trace: decl unsized braced initializer");
                    }
                    if (elem_size != 1u && elem_size != 2u && elem_size != 4u && elem_size != 8u) {
                        mya_putln("mcc: parser: unsupported local array initializer element size");
                        return NULL;
                    }
                    if (parser_count_braced_initializer_items(p, p->pos + 1u, &init_item_count) != 0 ||
                        init_item_count == 0u) {
                        mya_putln("mcc: parser: bad unsized array initializer");
                        return NULL;
                    }
                    local_size = init_item_count;
                } else {
                    mya_putln("mcc: parser: unsized arrays require a string or braced initializer");
                    return NULL;
                }
        } else {
            if (parser_parse_const_u32(p, &local_size) != 0 || local_size == 0u) {
                mya_putln("mcc: parser: bad array size");
                return NULL;
            }
            if (parser_expect_punc(p, "]") != 0) {
                return NULL;
            }
            while (parser_match_punc(p, "[")) {
                uint32_t dim_count;
                if (parser_parse_const_u32(p, &dim_count) != 0 || dim_count == 0u ||
                    parser_expect_punc(p, "]") != 0 ||
                    trailing_count > MCC_MAX_LOCAL_OBJECT_SIZE / dim_count) {
                    mya_putln("mcc: parser: bad array size");
                    return NULL;
                }
                trailing_count *= dim_count;
            }
    }
        array_count = local_size;
        if (trailing_count > 1u) {
            if (elem_size > MCC_MAX_LOCAL_OBJECT_SIZE / trailing_count) {
                mya_putln("mcc: parser: bad array size");
                return NULL;
            }
            elem_size *= trailing_count;
        }
        if (elem_size == 0u || array_count > MCC_MAX_LOCAL_OBJECT_SIZE / elem_size) {
            mya_putln("mcc: parser: bad array size");
            return NULL;
        }
        local_size = array_count * elem_size;
        is_array = 1u;
    }

    idx = parser_add_local_ex(
        p,
        ident,
        local_size,
        is_array,
        elem_size,
        base_elem_size,
        ty.struct_id,
        ty.pointer_level,
        ty.is_signed
    );
    if (idx < 0) {
        return NULL;
    }

    n = new_node(ND_DECL);
    if (!n) {
        return NULL;
    }
    n->local_idx = idx;

    if (parser_match_punc(p, "=")) {
        if (g_mcc_trace_verbose) {
            mya_putln("mcc: trace: decl initializer");
        }
        if (is_array) {
            token_t* tok = parser_peek(p);
            if (elem_size == 1u && parser_string_sequence_part(p, tok, NULL, NULL)) {
                const uint8_t* init_str_data;
                uint32_t init_str_len;
                if (parser_parse_string_literal_sequence(p, &init_str_data, &init_str_len) != 0) {
                    return NULL;
                }
                if (init_str_len + 1u > local_size) {
                    mya_putln("mcc: parser: string array initializer is too large");
                    return NULL;
                }
                n->str_data = init_str_data;
                n->str_len = init_str_len;
                (void)array_init_is_string;
                (void)array_init_str_data;
                (void)array_init_str_len;
            } else if (token_is_punc(tok, "{")) {
                uint32_t elem_count;
                if (g_mcc_trace_verbose) {
                    mya_putln("mcc: trace: decl braced array initializer");
                }
                if (elem_size != 1u && elem_size != 2u && elem_size != 4u && elem_size != 8u) {
                    mya_putln("mcc: parser: unsupported local array initializer element size");
                    return NULL;
                }
                elem_count = local_size / elem_size;
                if (elem_count > MCC_MAX_GLOBAL_INIT_VALUES) {
                    mya_putln("mcc: parser: local array initializer is too large");
                    return NULL;
                }
                if (node_ensure_init_values_count(n, elem_count) != 0) {
                    return NULL;
                }
                p->pos++;
                while (!parser_match_punc(p, "}")) {
                    uint64_t value;
                    const uint8_t* init_ptr_str_data = NULL;
                    uint32_t init_ptr_str_len = 0u;
                    node_t* init_expr = NULL;
                    uint8_t init_ptr_is_string = 0u;
                    if (n->init_value_count >= elem_count ||
                        n->init_value_count >= MCC_MAX_GLOBAL_INIT_VALUES) {
                        mya_putln("mcc: parser: too many local array initializer values");
                        return NULL;
                    }
                    if (ty.pointer_level > 0u && elem_size == 8u &&
                        parser_string_sequence_part(p, parser_peek(p), NULL, NULL)) {
                        if (parser_parse_string_literal_sequence(p, &init_ptr_str_data, &init_ptr_str_len) != 0) {
                            return NULL;
                        }
                        value = 0u;
                        init_ptr_is_string = 1u;
                    } else {
                        uint32_t init_pos = p->pos;
                        if (parser_parse_const_u64(p, &value) != 0) {
                            p->pos = init_pos;
                            init_expr = parse_expr(p);
                            if (!init_expr) {
                                mya_putln("mcc: parser: bad local array initializer value");
                                return NULL;
                            }
                            value = 0u;
                        }
                    }
                    n->init_values[n->init_value_count] = value;
                    if (init_ptr_is_string) {
                        n->init_is_string[n->init_value_count] = 1u;
                        n->init_str_datas[n->init_value_count] = init_ptr_str_data;
                        n->init_str_lens[n->init_value_count] = init_ptr_str_len;
                    }
                    if (init_expr) {
                        n->init_exprs[n->init_value_count] = init_expr;
                    }
                    n->init_value_count++;
                    if (parser_match_punc(p, ",")) {
                        if (parser_match_punc(p, "}")) {
                            break;
                        }
                        continue;
                    }
                    if (parser_expect_punc(p, "}") != 0) {
                        return NULL;
                    }
                    break;
                }
                n->init_value_elem_size = elem_size;
            } else {
                mya_putln("mcc: parser: only string array initializers are supported");
                return NULL;
            }
        } else if (parser_match_punc(p, "{")) {
            uint64_t zero_value = 0u;
            if (!parser_match_punc(p, "}")) {
                if (parser_parse_const_u64(p, &zero_value) != 0 || zero_value != 0u) {
                    mya_putln("mcc: parser: only zero aggregate local initializers are supported");
                    return NULL;
                }
                if (parser_match_punc(p, ",")) {
                    if (parser_expect_punc(p, "}") != 0) {
                        return NULL;
                    }
                } else if (parser_expect_punc(p, "}") != 0) {
                    return NULL;
                }
            }
            n->init_zero = 1u;
        } else {
            n->init = parse_expr(p);
            if (!n->init) {
                return NULL;
            }
        }
    } else if (array_init_is_string) {
        n->str_data = array_init_str_data;
        n->str_len = array_init_str_len;
    }

    return n;
}

static node_t* parse_decl_stmt_ex(parser_t* p, uint8_t require_semi) {
    type_spec_t ty;
    node_t* first;
    node_t* block = NULL;
    node_t* tail = NULL;

    if (parser_parse_type_spec(p, &ty, 0u) != 0) {
        mya_putln("mcc: parser: bad declaration type");
        return NULL;
    }
    if (ty.storage_static) {
        return parse_static_local_decl(p, &ty);
    }

    first = parse_decl_item(p, &ty);
    if (!first) {
        return NULL;
    }
    if (parser_match_punc(p, ",")) {
        block = new_node(ND_BLOCK);
        if (!block) {
            return NULL;
        }
        block->body = first;
        tail = first;
        for (;;) {
            node_t* item = parse_decl_item(p, &ty);
            if (!item) {
                return NULL;
            }
            tail->next = item;
            tail = item;
            if (!parser_match_punc(p, ",")) {
                break;
            }
        }
        first = block;
    }

    if (require_semi && parser_expect_punc(p, ";") != 0) {
        return NULL;
    }
    return first;
}

static node_t* parse_decl_stmt(parser_t* p) {
    return parse_decl_stmt_ex(p, 1u);
}

static node_t* wrap_expr_stmt(node_t* expr) {
    node_t* n;
    if (!expr) {
        return NULL;
    }
    n = new_node(ND_EXPR_STMT);
    if (!n) {
        return NULL;
    }
    n->lhs = expr;
    return n;
}

static node_t* parse_block_stmt(parser_t* p) {
    node_t* block = new_node(ND_BLOCK);
    node_t* head = NULL;
    node_t* tail = NULL;
    uint32_t local_mark = parser_visible_local_mark(p);

    if (!block) {
        return NULL;
    }

    while (!parser_match_punc(p, "}")) {
        node_t* stmt;
        if (parser_at_eof(p)) {
            mya_putln("mcc: parser: unterminated block");
            parser_hide_locals_since(p, local_mark);
            return NULL;
        }
        stmt = parse_stmt(p);
        if (!stmt) {
            parser_hide_locals_since(p, local_mark);
            return NULL;
        }
        if (!head) {
            head = stmt;
            tail = stmt;
        } else {
            tail->next = stmt;
            tail = stmt;
        }
    }

    block->body = head;
    parser_hide_locals_since(p, local_mark);
    return block;
}

static node_t* parse_scoped_substmt(parser_t* p) {
    uint32_t local_mark;
    node_t* stmt;
    if (token_is_punc(parser_peek(p), "{")) {
        return parse_stmt(p);
    }
    local_mark = parser_visible_local_mark(p);
    stmt = parse_stmt(p);
    parser_hide_locals_since(p, local_mark);
    return stmt;
}

static node_t* parse_switch_stmt(parser_t* p) {
    node_t* sw;
    node_t* case_head = NULL;
    node_t* case_tail = NULL;
    uint32_t case_count = 0u;
    uint32_t local_mark;

    if (!parser_match_kw(p, KW_SWITCH)) {
        return NULL;
    }
    sw = new_node(ND_SWITCH);
    if (!sw) {
        return NULL;
    }
    if (parser_expect_punc(p, "(") != 0) {
        return NULL;
    }
    sw->cond = parse_expr(p);
    if (!sw->cond || parser_expect_punc(p, ")") != 0 || parser_expect_punc(p, "{") != 0) {
        return NULL;
    }
    local_mark = parser_visible_local_mark(p);

    while (!parser_match_punc(p, "}")) {
        node_t* label;
        node_t* body;
        node_t* stmt_head = NULL;
        node_t* stmt_tail = NULL;
        if (parser_at_eof(p)) {
            mya_putln("mcc: parser: unterminated switch");
            parser_hide_locals_since(p, local_mark);
            return NULL;
        }
        if (case_count >= MCC_MAX_SWITCH_CASES) {
            mya_putln("mcc: parser: too many switch cases");
            parser_hide_locals_since(p, local_mark);
            return NULL;
        }
        if (parser_match_kw(p, KW_CASE)) {
            uint64_t value;
            label = new_node(ND_CASE);
            if (!label || parser_parse_const_u64(p, &value) != 0 ||
                parser_expect_punc(p, ":") != 0) {
                parser_hide_locals_since(p, local_mark);
                return NULL;
            }
            label->uval = value;
        } else if (parser_match_kw(p, KW_DEFAULT)) {
            label = new_node(ND_DEFAULT);
            if (!label || parser_expect_punc(p, ":") != 0) {
                parser_hide_locals_since(p, local_mark);
                return NULL;
            }
        } else {
            mya_putln("mcc: parser: switch body requires case or default label");
            parser_hide_locals_since(p, local_mark);
            return NULL;
        }

        body = new_node(ND_BLOCK);
        if (!body) {
            parser_hide_locals_since(p, local_mark);
            return NULL;
        }
        while (!token_is_punc(parser_peek(p), "}") &&
               !token_is_kw(parser_peek(p), KW_CASE) &&
               !token_is_kw(parser_peek(p), KW_DEFAULT)) {
            node_t* stmt = parse_stmt(p);
            if (!stmt) {
                parser_hide_locals_since(p, local_mark);
                return NULL;
            }
            if (!stmt_head) {
                stmt_head = stmt;
                stmt_tail = stmt;
            } else {
                stmt_tail->next = stmt;
                stmt_tail = stmt;
            }
        }
        body->body = stmt_head;
        label->body = body;
        if (!case_head) {
            case_head = label;
            case_tail = label;
        } else {
            case_tail->next = label;
            case_tail = label;
        }
        case_count++;
    }

    sw->body = case_head;
    parser_hide_locals_since(p, local_mark);
    return sw;
}

static uint8_t token_string_contains(token_t* tok, const char* needle) {
    uint32_t needle_len = 0u;
    if (!tok || tok->kind != TK_STR || !needle) {
        return 0u;
    }
    while (needle[needle_len]) {
        needle_len++;
    }
    if (needle_len == 0u || needle_len > tok->str_len) {
        return 0u;
    }
    for (uint32_t i = 0u; i + needle_len <= tok->str_len; i++) {
        if (str_eq_n((const char*)tok->str_data + i, needle, needle_len)) {
            return 1u;
        }
    }
    return 0u;
}

static asm_builtin_kind_t classify_inline_asm(token_t* asm_text) {
    if (!asm_text || asm_text->kind != TK_STR) {
        return ASM_BUILTIN_NONE;
    }
    if (token_string_contains(asm_text, "outb") && token_string_contains(asm_text, "$0xe9")) {
        return ASM_BUILTIN_OUTB_E9;
    }
    if (token_string_contains(asm_text, "outb") && token_string_contains(asm_text, "%1")) {
        return ASM_BUILTIN_OUTB_DX;
    }
    if (token_string_contains(asm_text, "outw") && token_string_contains(asm_text, "%1")) {
        return ASM_BUILTIN_OUTW_DX;
    }
    if (token_string_contains(asm_text, "outl") && token_string_contains(asm_text, "%1")) {
        return ASM_BUILTIN_OUTL_DX;
    }
    if (token_string_contains(asm_text, "inb") && token_string_contains(asm_text, "%1")) {
        return ASM_BUILTIN_INB_DX;
    }
    if (token_string_contains(asm_text, "inw") && token_string_contains(asm_text, "%1")) {
        return ASM_BUILTIN_INW_DX;
    }
    if (token_string_contains(asm_text, "inl") && token_string_contains(asm_text, "%1")) {
        return ASM_BUILTIN_INL_DX;
    }
    if (token_string_contains(asm_text, "mov %0, %%cr3")) {
        return ASM_BUILTIN_MOV_CR3;
    }
    if (token_string_contains(asm_text, "invlpg")) {
        return ASM_BUILTIN_INVLPG;
    }
    if (token_string_contains(asm_text, "pushfq") && token_string_contains(asm_text, "popq %0") &&
        token_string_contains(asm_text, "cli")) {
        return ASM_BUILTIN_READ_RFLAGS_CLI;
    }
    if (token_string_contains(asm_text, "pushfq") && token_string_contains(asm_text, "popq %0")) {
        return ASM_BUILTIN_READ_RFLAGS;
    }
    if (token_string_contains(asm_text, "wrmsr")) {
        return ASM_BUILTIN_WRMSR;
    }
    if (token_string_contains(asm_text, "rdmsr")) {
        return ASM_BUILTIN_RDMSR;
    }
    if (token_string_contains(asm_text, "cpuid")) {
        return ASM_BUILTIN_CPUID;
    }
    if (token_string_contains(asm_text, "mov %%cr2, %0")) {
        return ASM_BUILTIN_READ_CR2;
    }
    if (token_string_contains(asm_text, "mov %%cs, %0")) {
        return ASM_BUILTIN_READ_CS;
    }
    if (token_string_contains(asm_text, "lgdt")) {
        return ASM_BUILTIN_LGDT;
    }
    if (token_string_contains(asm_text, "lidt")) {
        return ASM_BUILTIN_LIDT;
    }
    if (token_string_contains(asm_text, "ltr")) {
        return ASM_BUILTIN_LTR;
    }
    if (token_string_contains(asm_text, "cli") && token_string_contains(asm_text, "hlt")) {
        return ASM_BUILTIN_CLI_HLT;
    }
    if (token_string_contains(asm_text, "cli")) {
        return ASM_BUILTIN_CLI;
    }
    if (token_string_contains(asm_text, "sti")) {
        return ASM_BUILTIN_STI;
    }
    if (token_string_contains(asm_text, "hlt")) {
        return ASM_BUILTIN_HLT;
    }
    if (token_string_contains(asm_text, "pause")) {
        return ASM_BUILTIN_PAUSE;
    }
    return ASM_BUILTIN_NONE;
}

static int inline_asm_operand_expected(asm_builtin_kind_t kind, uint32_t out_count, uint32_t in_count) {
    switch (kind) {
        case ASM_BUILTIN_OUTB_E9:
            return out_count == 0u && in_count == 1u;
        case ASM_BUILTIN_OUTB_DX:
        case ASM_BUILTIN_OUTW_DX:
        case ASM_BUILTIN_OUTL_DX:
            return out_count == 0u && in_count == 2u;
        case ASM_BUILTIN_INB_DX:
        case ASM_BUILTIN_INW_DX:
        case ASM_BUILTIN_INL_DX:
            return out_count == 1u && in_count == 1u;
        case ASM_BUILTIN_MOV_CR3:
        case ASM_BUILTIN_INVLPG:
        case ASM_BUILTIN_LGDT:
        case ASM_BUILTIN_LIDT:
        case ASM_BUILTIN_LTR:
            return out_count == 0u && in_count == 1u;
        case ASM_BUILTIN_READ_RFLAGS:
        case ASM_BUILTIN_READ_RFLAGS_CLI:
        case ASM_BUILTIN_READ_CR2:
        case ASM_BUILTIN_READ_CS:
            return out_count == 1u && in_count == 0u;
        case ASM_BUILTIN_WRMSR:
            return out_count == 0u && in_count == 3u;
        case ASM_BUILTIN_RDMSR:
            return out_count == 2u && in_count == 1u;
        case ASM_BUILTIN_CPUID:
            return out_count == 4u && in_count == 2u;
        case ASM_BUILTIN_CLI:
        case ASM_BUILTIN_STI:
        case ASM_BUILTIN_HLT:
        case ASM_BUILTIN_CLI_HLT:
        case ASM_BUILTIN_PAUSE:
            return out_count == 0u && in_count == 0u;
        default:
            return 0;
    }
}

static int parse_inline_asm_operand(parser_t* p, node_t** out_expr) {
    if (!p || !out_expr) {
        return -1;
    }
    if (parser_match_punc(p, "[")) {
        while (!parser_at_eof(p) && !parser_match_punc(p, "]")) {
            p->pos++;
        }
    }
    if (parser_peek(p)->kind != TK_STR) {
        return -1;
    }
    p->pos++;
    if (parser_expect_punc(p, "(") != 0) {
        return -1;
    }
    *out_expr = parse_expr(p);
    if (!*out_expr || parser_expect_punc(p, ")") != 0) {
        return -1;
    }
    return 0;
}

static int parse_inline_asm_operand_group(
    parser_t* p,
    node_t** head,
    node_t** tail,
    uint32_t* count
) {
    while (!parser_at_eof(p) &&
           !token_is_punc(parser_peek(p), ":") &&
           !token_is_punc(parser_peek(p), ")")) {
        node_t* arg = NULL;
        if (parse_inline_asm_operand(p, &arg) != 0 || !arg) {
            return -1;
        }
        if (!*head) {
            *head = arg;
        } else {
            (*tail)->next = arg;
        }
        *tail = arg;
        *count = *count + 1u;
        if (!parser_match_punc(p, ",")) {
            break;
        }
    }
    return 0;
}

static int skip_inline_asm_clobbers(parser_t* p) {
    while (!parser_at_eof(p) && !token_is_punc(parser_peek(p), ")")) {
        p->pos++;
    }
    return 0;
}

static node_t* parse_inline_asm_builtin(parser_t* p, token_t* asm_text) {
    asm_builtin_kind_t kind = classify_inline_asm(asm_text);
    node_t* head = NULL;
    node_t* tail = NULL;
    uint32_t out_count = 0u;
    uint32_t in_count = 0u;
    node_t* n;

    if (kind == ASM_BUILTIN_NONE) {
        return NULL;
    }

    if (!parser_match_punc(p, ")")) {
        if (parser_expect_punc(p, ":") != 0 ||
            parse_inline_asm_operand_group(p, &head, &tail, &out_count) != 0) {
            mya_putln("mcc: parser: bad inline asm outputs");
            return NULL;
        }
        if (parser_match_punc(p, ":")) {
            if (parse_inline_asm_operand_group(p, &head, &tail, &in_count) != 0) {
                mya_putln("mcc: parser: bad inline asm inputs");
                return NULL;
            }
        }
        if (parser_match_punc(p, ":")) {
            if (skip_inline_asm_clobbers(p) != 0) {
                return NULL;
            }
        }
        if (parser_expect_punc(p, ")") != 0) {
            return NULL;
        }
    }
    if (parser_expect_punc(p, ";") != 0) {
        return NULL;
    }
    if (!inline_asm_operand_expected(kind, out_count, in_count)) {
        mya_putln("mcc: parser: unsupported inline asm operand shape");
        return NULL;
    }
    n = new_node(kind == ASM_BUILTIN_OUTB_E9 ? ND_ASM_OUTB_E9 : ND_ASM_BUILTIN);
    if (!n) {
        return NULL;
    }
    n->val = (int64_t)kind;
    n->args = head;
    n->arg_count = out_count + in_count;
    n->field_offset = out_count;
    n->field_size = in_count;
    if (kind == ASM_BUILTIN_OUTB_E9) {
        n->lhs = head;
    }
    return n;
}

static node_t* parse_inline_asm_stmt(parser_t* p) {
    node_t* n;
    token_t* asm_text = NULL;
    uint32_t after_open_pos;
    uint32_t depth = 0u;

    if (!parser_match_ident_text(p, "__asm__") && !parser_match_ident_text(p, "asm")) {
        return NULL;
    }
    (void)parser_match_ident_text(p, "__volatile__");
    if (parser_expect_punc(p, "(") != 0) {
        return NULL;
    }
    after_open_pos = p->pos;
    if (parser_peek(p)->kind == TK_STR) {
        asm_text = parser_peek(p);
        p->pos++;
        n = parse_inline_asm_builtin(p, asm_text);
        if (n) {
            return n;
        }
        p->pos = after_open_pos;
    }
    depth = 1u;
    while (depth > 0u) {
        token_t* tok = parser_peek(p);
        if (tok->kind == TK_EOF) {
            mya_putln("mcc: parser: unterminated inline asm");
            return NULL;
        }
        if (token_is_punc(tok, "(")) {
            depth++;
        } else if (token_is_punc(tok, ")")) {
            depth--;
        }
        p->pos++;
    }
    if (parser_expect_punc(p, ";") != 0) {
        return NULL;
    }
    n = new_node(ND_BLOCK);
    return n;
}

static node_t* parse_stmt(parser_t* p) {
    if (token_is_ident_text(parser_peek(p), "__asm__") || token_is_ident_text(parser_peek(p), "asm")) {
        return parse_inline_asm_stmt(p);
    }

    if (token_is_kw(parser_peek(p), KW_SWITCH)) {
        return parse_switch_stmt(p);
    }

    if (parser_match_kw(p, KW_GOTO)) {
        node_t* n;
        token_t* ident;
        if (parser_expect_ident(p, &ident) != 0) {
            return NULL;
        }
        if (ident->len + 1u > MCC_MAX_FUNCTION_NAME) {
            mya_putln("mcc: parser: goto label name too long");
            return NULL;
        }
        n = new_node(ND_GOTO);
        if (!n) {
            return NULL;
        }
        copy_text(n->call_name, MCC_MAX_FUNCTION_NAME, ident->ptr, ident->len);
        if (parser_expect_punc(p, ";") != 0) {
            return NULL;
        }
        return n;
    }

    if (parser_peek(p)->kind == TK_IDENT &&
        p->pos + 1u < p->tok_count &&
        token_is_punc(&p->toks[p->pos + 1u], ":")) {
        node_t* n;
        token_t* ident = parser_peek(p);
        if (ident->len + 1u > MCC_MAX_FUNCTION_NAME) {
            mya_putln("mcc: parser: label name too long");
            return NULL;
        }
        p->pos += 2u;
        n = new_node(ND_LABEL);
        if (!n) {
            return NULL;
        }
        copy_text(n->call_name, MCC_MAX_FUNCTION_NAME, ident->ptr, ident->len);
        if (token_is_punc(parser_peek(p), "}")) {
            n->body = new_node(ND_BLOCK);
        } else {
            n->body = parse_stmt(p);
        }
        if (!n->body) {
            return NULL;
        }
        return n;
    }

    if (parser_match_punc(p, "{")) {
        return parse_block_stmt(p);
    }

    if (parser_match_punc(p, ";")) {
        return new_node(ND_BLOCK);
    }

    if (parser_match_kw(p, KW_RETURN)) {
        node_t* n = new_node(ND_RETURN);
        if (!n) {
            return NULL;
        }
        if (!parser_match_punc(p, ";")) {
            n->lhs = parse_expr(p);
            if (!n->lhs) {
                return NULL;
            }
            if (parser_expect_punc(p, ";") != 0) {
                return NULL;
            }
        }
        return n;
    }

    if (parser_match_kw(p, KW_BREAK)) {
        node_t* n = new_node(ND_BREAK);
        if (!n) {
            return NULL;
        }
        if (parser_expect_punc(p, ";") != 0) {
            return NULL;
        }
        return n;
    }

    if (parser_match_kw(p, KW_CONTINUE)) {
        node_t* n = new_node(ND_CONTINUE);
        if (!n) {
            return NULL;
        }
        if (parser_expect_punc(p, ";") != 0) {
            return NULL;
        }
        return n;
    }

    if (parser_match_kw(p, KW_IF)) {
        node_t* n = new_node(ND_IF);
        if (!n) {
            return NULL;
        }
        if (parser_expect_punc(p, "(") != 0) {
            return NULL;
        }
        n->cond = parse_expr(p);
        if (!n->cond) {
            return NULL;
        }
        if (parser_expect_punc(p, ")") != 0) {
            return NULL;
        }
        n->then_branch = parse_scoped_substmt(p);
        if (!n->then_branch) {
            return NULL;
        }
        if (parser_match_kw(p, KW_ELSE)) {
            n->else_branch = parse_scoped_substmt(p);
            if (!n->else_branch) {
                return NULL;
            }
        }
        return n;
    }

    if (parser_match_kw(p, KW_WHILE)) {
        node_t* n = new_node(ND_WHILE);
        if (!n) {
            return NULL;
        }
        if (parser_expect_punc(p, "(") != 0) {
            return NULL;
        }
        n->cond = parse_expr(p);
        if (!n->cond) {
            return NULL;
        }
        if (parser_expect_punc(p, ")") != 0) {
            return NULL;
        }
        n->body = parse_scoped_substmt(p);
        if (!n->body) {
            return NULL;
        }
        return n;
    }

    if (parser_match_kw(p, KW_DO)) {
        node_t* n = new_node(ND_DO_WHILE);
        if (!n) {
            return NULL;
        }
        n->body = parse_scoped_substmt(p);
        if (!n->body) {
            return NULL;
        }
        if (!parser_match_kw(p, KW_WHILE) ||
            parser_expect_punc(p, "(") != 0) {
            mya_putln("mcc: parser: expected while after do body");
            return NULL;
        }
        n->cond = parse_expr(p);
        if (!n->cond ||
            parser_expect_punc(p, ")") != 0 ||
            parser_expect_punc(p, ";") != 0) {
            return NULL;
        }
        return n;
    }

    if (parser_match_kw(p, KW_FOR)) {
        node_t* n = new_node(ND_FOR);
        node_t* init_stmt = NULL;
        node_t* cond_expr = NULL;
        node_t* post_expr = NULL;
        uint32_t local_mark;
        if (!n) {
            return NULL;
        }
        if (parser_expect_punc(p, "(") != 0) {
            return NULL;
        }
        local_mark = parser_visible_local_mark(p);

        if (!parser_match_punc(p, ";")) {
            if (parser_is_type_start(p)) {
                init_stmt = parse_decl_stmt_ex(p, 0u);
                if (!init_stmt) {
                    parser_hide_locals_since(p, local_mark);
                    return NULL;
                }
            } else {
                node_t* init_expr = parse_expr(p);
                if (!init_expr) {
                    parser_hide_locals_since(p, local_mark);
                    return NULL;
                }
                init_stmt = wrap_expr_stmt(init_expr);
                if (!init_stmt) {
                    parser_hide_locals_since(p, local_mark);
                    return NULL;
                }
            }
            if (parser_expect_punc(p, ";") != 0) {
                parser_hide_locals_since(p, local_mark);
                return NULL;
            }
        }

        if (!parser_match_punc(p, ";")) {
            cond_expr = parse_expr(p);
            if (!cond_expr) {
                parser_hide_locals_since(p, local_mark);
                return NULL;
            }
            if (parser_expect_punc(p, ";") != 0) {
                parser_hide_locals_since(p, local_mark);
                return NULL;
            }
        }

        if (!parser_match_punc(p, ")")) {
            post_expr = parse_expr(p);
            if (!post_expr) {
                parser_hide_locals_since(p, local_mark);
                return NULL;
            }
            if (parser_expect_punc(p, ")") != 0) {
                parser_hide_locals_since(p, local_mark);
                return NULL;
            }
        }

        n->init = init_stmt;
        n->cond = cond_expr;
        n->rhs = post_expr;
        n->body = parse_scoped_substmt(p);
        if (!n->body) {
            parser_hide_locals_since(p, local_mark);
            return NULL;
        }
        parser_hide_locals_since(p, local_mark);
        return n;
    }

    if (parser_is_type_start(p)) {
        return parse_decl_stmt(p);
    }

    {
        node_t* n = new_node(ND_EXPR_STMT);
        if (!n) {
            return NULL;
        }
        n->lhs = parse_expr(p);
        if (!n->lhs) {
            return NULL;
        }
        if (parser_expect_punc(p, ";") != 0) {
            return NULL;
        }
        return n;
    }
}

static int parser_skip_paren_group(parser_t* p) {
    uint32_t depth = 1u;
    if (parser_expect_punc(p, "(") != 0) {
        return -1;
    }
    while (depth > 0u) {
        token_t* tok = parser_peek(p);
        if (tok->kind == TK_EOF) {
            mya_putln("mcc: parser: unterminated parenthesized declarator");
            return -1;
        }
        if (token_is_punc(tok, "(")) {
            depth++;
        } else if (token_is_punc(tok, ")")) {
            depth--;
        }
        p->pos++;
    }
    return 0;
}

static int parse_function_signature(parser_t* p, mcc_function_t* fn) {
    if (parser_expect_punc(p, "(") != 0) {
        return -1;
    }

    if (parser_match_punc(p, ")")) {
        return 0;
    }

    for (;;) {
        type_spec_t ty;
        token_t* ident;
        uint32_t param_elem_size;
        uint32_t param_base_elem_size;
        uint8_t param_pointer_level;
        uint32_t param_struct_id;

        if (parser_match_punc(p, "...")) {
            if (parser_expect_punc(p, ")") != 0) {
                return -1;
            }
            break;
        }

        if (parser_parse_type_spec(p, &ty, 1u) != 0) {
            mya_putln("mcc: parser: bad parameter type");
            return -1;
        }

        param_elem_size = ty.elem_size == 0u ? 8u : ty.elem_size;
        param_base_elem_size = ty.base_elem_size == 0u ? param_elem_size : ty.base_elem_size;
        param_pointer_level = ty.pointer_level;
        param_struct_id = ty.struct_id;
        if (ty.is_array && ty.pointer_level == 0u) {
            param_elem_size = ty.base_elem_size == 0u ? param_elem_size : ty.base_elem_size;
            param_base_elem_size = param_elem_size;
            param_pointer_level = 1u;
        }

        if (parser_match_punc(p, "(")) {
            if (parser_expect_punc(p, "*") != 0 ||
                parser_expect_ident(p, &ident) != 0 ||
                parser_expect_punc(p, ")") != 0 ||
                parser_skip_paren_group(p) != 0) {
                mya_putln("mcc: parser: bad function pointer parameter");
                return -1;
            }
            param_elem_size = 8u;
            param_base_elem_size = 8u;
            param_pointer_level = 1u;
            param_struct_id = STRUCT_NONE;
            ty.is_signed = 0u;
        } else {
            if (ty.base_kw == KW_VOID && ty.pointer_level == 0u) {
                if (fn->param_count != 0u || parser_expect_punc(p, ")") != 0) {
                    mya_putln("mcc: parser: invalid void parameter usage");
                    return -1;
                }
                return 0;
            }

            if (parser_expect_ident(p, &ident) != 0) {
                return -1;
            }
            if (parser_match_punc(p, "[")) {
                uint32_t ignored_count;
                if (!parser_match_punc(p, "]")) {
                    if (parser_parse_const_u32(p, &ignored_count) != 0 ||
                        parser_expect_punc(p, "]") != 0) {
                        mya_putln("mcc: parser: bad parameter array size");
                        return -1;
                    }
                }
                param_pointer_level++;
                while (parser_match_punc(p, "[")) {
                    uint32_t dim_count;
                    if (parser_parse_const_u32(p, &dim_count) != 0 || dim_count == 0u ||
                        parser_expect_punc(p, "]") != 0 ||
                        param_elem_size > MCC_MAX_LOCAL_OBJECT_SIZE / dim_count) {
                        mya_putln("mcc: parser: bad parameter array size");
                        return -1;
                    }
                    param_elem_size *= dim_count;
                }
            }
        }
        if (parser_add_local_ex(
                p,
                ident,
                param_pointer_level > 0u ? 8u : (ty.size == 0u ? 8u : ty.size),
                0u,
                param_elem_size,
                param_base_elem_size,
                param_struct_id,
                param_pointer_level,
                ty.is_signed
            ) < 0) {
            return -1;
        }
        fn->param_count++;
        if (fn->param_count > MCC_MAX_CALL_ARGS) {
            mya_putln("mcc: parser: too many parameters");
            return -1;
        }
        if (parser_match_punc(p, ")")) {
            break;
        }
        if (parser_expect_punc(p, ",") != 0) {
            return -1;
        }
    }

    return 0;
}

static int parse_typedef_enum(parser_t* p) {
    uint32_t next_value = 0u;
    token_t* alias;

    if (!parser_match_ident_text(p, "typedef")) {
        return 0;
    }
    if (!parser_match_ident_text(p, "enum")) {
        mya_putln("mcc: parser: only typedef enum is supported");
        return -1;
    }
    if (parser_peek(p)->kind == TK_IDENT) {
        p->pos++;
    }
    if (parser_expect_punc(p, "{") != 0) {
        return -1;
    }

    while (!parser_match_punc(p, "}")) {
        token_t* name;
        uint32_t value = next_value;
        if (parser_expect_ident(p, &name) != 0) {
            return -1;
        }
        if (parser_match_punc(p, "=")) {
            if (parser_parse_const_u32(p, &value) != 0) {
                mya_putln("mcc: parser: bad enum value");
                {
                    token_t* tok = parser_peek(p);
                    mya_puts("mcc: parser: enum value pos=");
                    mya_put_u32(p->pos);
                    mya_puts(" kind=");
                    mya_put_u32((uint32_t)tok->kind);
                    mya_puts(" len=");
                    mya_put_u32(tok->len);
                    mya_puts(" unum32=");
                    mya_put_u32((uint32_t)tok->unum);
                    mya_puts(" kw=");
                    mya_put_u32((uint32_t)tok->kw);
                    mya_puts("\n");
                }
                return -1;
            }
        }
        if (parser_add_user_const(p, name, value) != 0) {
            return -1;
        }
        next_value = value + 1u;
        if (parser_match_punc(p, ",")) {
            if (parser_match_punc(p, "}")) {
                break;
            }
            continue;
        }
        if (!token_is_punc(parser_peek(p), "}")) {
            mya_putln("mcc: parser: expected ',' or '}' in enum");
            return -1;
        }
    }

    if (parser_expect_ident(p, &alias) != 0) {
        return -1;
    }
    if (parser_add_user_type(p, alias, 4u) != 0) {
        return -1;
    }
    return parser_expect_punc(p, ";");
}

static uint32_t type_align_for_size(uint32_t size) {
    if (size >= 8u) {
        return 8u;
    }
    if (size >= 4u) {
        return 4u;
    }
    if (size >= 2u) {
        return 2u;
    }
    return 1u;
}

static int parser_skip_paren_list(parser_t* p) {
    uint32_t depth;
    if (parser_expect_punc(p, "(") != 0) {
        return -1;
    }
    depth = 1u;
    while (depth > 0u) {
        token_t* tok = parser_peek(p);
        if (tok->kind == TK_EOF) {
            mya_putln("mcc: parser: unterminated parenthesized list");
            return -1;
        }
        if (token_is_punc(tok, "(")) {
            depth++;
        } else if (token_is_punc(tok, ")")) {
            depth--;
        }
        p->pos++;
    }
    return 0;
}

static int parse_union_fields_body(
    parser_t* p,
    user_field_t* fields,
    uint32_t* out_field_count,
    uint32_t* out_union_size,
    uint32_t* out_union_align
) {
    uint32_t field_count = 0u;
    uint32_t union_size = 0u;
    uint32_t max_align = 1u;
    if (parser_expect_punc(p, "{") != 0) {
        return -1;
    }

    while (!parser_match_punc(p, "}")) {
        type_spec_t field_ty;
        token_t* field_name;
        uint32_t field_size;
        uint32_t field_align;
        uint32_t field_elem_size;
        uint32_t field_base_elem_size;
        uint8_t field_is_array = 0u;
        if (field_count >= MCC_MAX_USER_FIELDS) {
            mya_putln("mcc: parser: too many union fields");
            return -1;
        }
        if (parser_parse_type_spec(p, &field_ty, 0u) != 0) {
            mya_putln("mcc: parser: bad union field");
            return -1;
        }
        if (parser_expect_ident(p, &field_name) != 0) {
            mya_putln("mcc: parser: bad union field");
            return -1;
        }
        field_size = field_ty.size;
        field_align = type_align_for_size(field_ty.size);
        field_elem_size = field_ty.elem_size == 0u ? field_ty.size : field_ty.elem_size;
        field_base_elem_size = field_elem_size;
        if (parser_match_punc(p, "[")) {
            uint32_t count;
            uint32_t elem_span = type_spec_declarator_array_elem_size(&field_ty);
            field_base_elem_size = type_spec_declarator_array_base_elem_size(&field_ty, elem_span);
            if (parser_parse_const_u32(p, &count) != 0 || count == 0u ||
                parser_expect_punc(p, "]") != 0) {
                mya_putln("mcc: parser: bad union array field");
                return -1;
            }
            while (parser_match_punc(p, "[")) {
                uint32_t dim_count;
                if (parser_parse_const_u32(p, &dim_count) != 0 || dim_count == 0u ||
                    parser_expect_punc(p, "]") != 0 ||
                    elem_span > MCC_MAX_GLOBAL_OBJECT_SIZE / dim_count) {
                    mya_putln("mcc: parser: bad union array field");
                    return -1;
                }
                elem_span *= dim_count;
            }
            if (elem_span == 0u || count > MCC_MAX_GLOBAL_OBJECT_SIZE / elem_span) {
                mya_putln("mcc: parser: union array field too large");
                return -1;
            }
            field_size = count * elem_span;
            field_elem_size = elem_span;
            field_align = type_align_for_size(type_spec_declarator_array_elem_size(&field_ty));
            field_is_array = 1u;
        }
        if (parser_expect_punc(p, ";") != 0) {
            return -1;
        }
        if (field_align > max_align) {
            max_align = field_align;
        }
        copy_text(fields[field_count].name, MCC_MAX_LOCAL_NAME, field_name->ptr, field_name->len);
        fields[field_count].name_len = field_name->len;
        fields[field_count].offset = 0u;
        fields[field_count].size = field_size;
        fields[field_count].elem_size = field_elem_size;
        fields[field_count].base_elem_size = field_base_elem_size;
        fields[field_count].struct_id = field_ty.struct_id;
        fields[field_count].pointer_level = field_ty.pointer_level;
        fields[field_count].is_signed = field_ty.is_signed;
        fields[field_count].is_array = field_is_array;
        field_count++;
        if (field_size > union_size) {
            union_size = field_size;
        }
        if (union_size > MCC_MAX_GLOBAL_OBJECT_SIZE) {
            mya_putln("mcc: parser: union too large");
            return -1;
        }
    }

    *out_union_size = align_up_u32(union_size, max_align);
    *out_union_align = max_align;
    *out_field_count = field_count;
    return 0;
}

static int parse_struct_fields_body(
    parser_t* p,
    user_field_t* fields,
    uint32_t* out_field_count,
    uint32_t* out_struct_size,
    uint8_t is_packed,
    uint32_t explicit_align
) {
    uint32_t field_count = 0u;
    uint32_t struct_size = 0u;
    uint32_t max_align = 1u;
    if (parser_expect_punc(p, "{") != 0) {
        return -1;
    }

    while (!parser_match_punc(p, "}")) {
        type_spec_t field_ty;
        token_t* field_name;
        uint32_t field_size;
        uint32_t field_align;
        uint32_t field_elem_size;
        uint32_t field_base_elem_size;
        uint8_t field_is_array = 0u;
        if (field_count >= MCC_MAX_USER_FIELDS) {
            mya_putln("mcc: parser: too many struct fields");
            return -1;
        }
        if (token_is_ident_text(parser_peek(p), "union")) {
            user_field_t union_fields[MCC_MAX_USER_FIELDS];
            uint32_t union_field_count = 0u;
            uint32_t union_size = 0u;
            uint32_t union_align = 1u;
            uint32_t union_struct_id = STRUCT_NONE;
            p->pos++;
            if (parser_peek(p)->kind == TK_IDENT &&
                p->pos + 1u < p->tok_count &&
                token_is_punc(&p->toks[p->pos + 1u], "{")) {
                p->pos++;
            }
            if (parse_union_fields_body(p, union_fields, &union_field_count, &union_size, &union_align) != 0 ||
                parser_expect_ident(p, &field_name) != 0 ||
                parser_expect_punc(p, ";") != 0 ||
                parser_add_anonymous_aggregate_type(p, union_size, union_fields, union_field_count, &union_struct_id) != 0) {
                mya_putln("mcc: parser: bad union field");
                return -1;
            }
            field_size = union_size;
            field_align = is_packed ? 1u : union_align;
            field_elem_size = union_size;
            field_base_elem_size = union_size;
            if (field_align > max_align) {
                max_align = field_align;
            }
            struct_size = align_up_u32(struct_size, field_align);
            copy_text(fields[field_count].name, MCC_MAX_LOCAL_NAME, field_name->ptr, field_name->len);
            fields[field_count].name_len = field_name->len;
            fields[field_count].offset = struct_size;
            fields[field_count].size = field_size;
            fields[field_count].elem_size = field_elem_size;
            fields[field_count].base_elem_size = field_base_elem_size;
            fields[field_count].struct_id = union_struct_id;
            fields[field_count].pointer_level = 0u;
            fields[field_count].is_signed = 0u;
            fields[field_count].is_array = 0u;
            field_count++;
            if (struct_size + field_size < struct_size || struct_size + field_size > MCC_MAX_GLOBAL_OBJECT_SIZE) {
                mya_putln("mcc: parser: struct too large");
                return -1;
            }
            struct_size += field_size;
            continue;
        }
        if (token_is_ident_text(parser_peek(p), "struct") &&
            p->pos + 1u < p->tok_count &&
            (token_is_punc(&p->toks[p->pos + 1u], "{") ||
             (p->toks[p->pos + 1u].kind == TK_IDENT &&
              p->pos + 2u < p->tok_count &&
              token_is_punc(&p->toks[p->pos + 2u], "{")))) {
            user_field_t struct_fields[MCC_MAX_USER_FIELDS];
            uint32_t nested_field_count = 0u;
            uint32_t nested_size = 0u;
            uint32_t nested_struct_id = STRUCT_NONE;
            token_t* tag_tok = NULL;
            p->pos++;
            if (parser_peek(p)->kind == TK_IDENT &&
                p->pos + 1u < p->tok_count &&
                token_is_punc(&p->toks[p->pos + 1u], "{")) {
                tag_tok = parser_peek(p);
                p->pos++;
            }
            if (parse_struct_fields_body(p, struct_fields, &nested_field_count, &nested_size, 0u, 0u) != 0 ||
                parser_expect_ident(p, &field_name) != 0) {
                mya_putln("mcc: parser: bad struct field");
                return -1;
            }
            if (tag_tok) {
                int tag_idx;
                if (parser_define_struct_tag(p, tag_tok, nested_size, struct_fields, nested_field_count) != 0) {
                    mya_putln("mcc: parser: bad struct field");
                    return -1;
                }
                tag_idx = parser_find_user_type_tag(p, tag_tok);
                if (tag_idx < 0 || (uint32_t)tag_idx >= p->user_type_count) {
                    mya_putln("mcc: parser: bad struct field");
                    return -1;
                }
                nested_struct_id = p->user_types[(uint32_t)tag_idx].struct_id;
            } else if (parser_add_anonymous_aggregate_type(
                           p,
                           nested_size,
                           struct_fields,
                           nested_field_count,
                           &nested_struct_id
                       ) != 0) {
                mya_putln("mcc: parser: bad struct field");
                return -1;
            }
            field_size = nested_size;
            field_align = is_packed ? 1u : type_align_for_size(nested_size);
            field_elem_size = nested_size;
            field_base_elem_size = nested_size;
            if (parser_match_punc(p, "[")) {
                uint32_t count;
                uint32_t elem_span = field_elem_size;
                if (parser_parse_const_u32(p, &count) != 0 || count == 0u ||
                    parser_expect_punc(p, "]") != 0) {
                    mya_putln("mcc: parser: bad struct array field");
                    return -1;
                }
                while (parser_match_punc(p, "[")) {
                    uint32_t dim_count;
                    if (parser_parse_const_u32(p, &dim_count) != 0 || dim_count == 0u ||
                        parser_expect_punc(p, "]") != 0 ||
                        elem_span > MCC_MAX_GLOBAL_OBJECT_SIZE / dim_count) {
                        mya_putln("mcc: parser: bad struct array field");
                        return -1;
                    }
                    elem_span *= dim_count;
                }
                if (elem_span == 0u || count > MCC_MAX_GLOBAL_OBJECT_SIZE / elem_span) {
                    mya_putln("mcc: parser: struct array field too large");
                    return -1;
                }
                field_size = count * elem_span;
                field_elem_size = elem_span;
                field_is_array = 1u;
            }
            if (parser_expect_punc(p, ";") != 0) {
                return -1;
            }
            if (field_align > max_align) {
                max_align = field_align;
            }
            struct_size = align_up_u32(struct_size, field_align);
            copy_text(fields[field_count].name, MCC_MAX_LOCAL_NAME, field_name->ptr, field_name->len);
            fields[field_count].name_len = field_name->len;
            fields[field_count].offset = struct_size;
            fields[field_count].size = field_size;
            fields[field_count].elem_size = field_elem_size;
            fields[field_count].base_elem_size = field_base_elem_size;
            fields[field_count].struct_id = nested_struct_id;
            fields[field_count].pointer_level = 0u;
            fields[field_count].is_signed = 0u;
            fields[field_count].is_array = field_is_array;
            field_count++;
            if (struct_size + field_size < struct_size || struct_size + field_size > MCC_MAX_GLOBAL_OBJECT_SIZE) {
                mya_putln("mcc: parser: struct too large");
                return -1;
            }
            struct_size += field_size;
            continue;
        }
        if (parser_parse_type_spec(p, &field_ty, 0u) != 0) {
            mya_putln("mcc: parser: bad struct field");
            return -1;
        }
        if (parser_match_punc(p, "(")) {
            if (parser_expect_punc(p, "*") != 0 ||
                parser_expect_ident(p, &field_name) != 0 ||
                parser_expect_punc(p, ")") != 0 ||
                parser_skip_paren_list(p) != 0 ||
                parser_expect_punc(p, ";") != 0) {
                mya_putln("mcc: parser: bad function pointer field");
                return -1;
            }
            field_size = 8u;
            field_align = is_packed ? 1u : 8u;
            struct_size = align_up_u32(struct_size, field_align);
            copy_text(fields[field_count].name, MCC_MAX_LOCAL_NAME, field_name->ptr, field_name->len);
            fields[field_count].name_len = field_name->len;
            fields[field_count].offset = struct_size;
            fields[field_count].size = field_size;
            fields[field_count].elem_size = 8u;
            fields[field_count].base_elem_size = 8u;
            fields[field_count].struct_id = STRUCT_NONE;
            fields[field_count].pointer_level = 1u;
            fields[field_count].is_signed = 0u;
            fields[field_count].is_array = 0u;
            field_count++;
            if (field_align > max_align) {
                max_align = field_align;
            }
            if (struct_size + field_size < struct_size || struct_size + field_size > MCC_MAX_GLOBAL_OBJECT_SIZE) {
                mya_putln("mcc: parser: struct too large");
                return -1;
            }
            struct_size += field_size;
            continue;
        }
        if (parser_expect_ident(p, &field_name) != 0) {
            mya_putln("mcc: parser: bad struct field");
            return -1;
        }
        field_size = field_ty.size;
        field_align = is_packed ? 1u : type_align_for_size(field_ty.size);
        field_elem_size = field_ty.elem_size == 0u ? field_ty.size : field_ty.elem_size;
        field_base_elem_size = field_elem_size;
        if (parser_match_punc(p, "[")) {
            uint32_t count;
            uint32_t elem_span = type_spec_declarator_array_elem_size(&field_ty);
            field_base_elem_size = type_spec_declarator_array_base_elem_size(&field_ty, elem_span);
            if (parser_parse_const_u32(p, &count) != 0 || count == 0u ||
                parser_expect_punc(p, "]") != 0) {
                mya_putln("mcc: parser: bad struct array field");
                return -1;
            }
            while (parser_match_punc(p, "[")) {
                uint32_t dim_count;
                if (parser_parse_const_u32(p, &dim_count) != 0 || dim_count == 0u ||
                    parser_expect_punc(p, "]") != 0 ||
                    elem_span > MCC_MAX_GLOBAL_OBJECT_SIZE / dim_count) {
                    mya_putln("mcc: parser: bad struct array field");
                    return -1;
                }
                elem_span *= dim_count;
            }
            if (elem_span == 0u || count > MCC_MAX_GLOBAL_OBJECT_SIZE / elem_span) {
                mya_putln("mcc: parser: struct array field too large");
                return -1;
            }
            field_size = count * elem_span;
            field_elem_size = elem_span;
            field_align = is_packed ? 1u : type_align_for_size(type_spec_declarator_array_elem_size(&field_ty));
            field_is_array = 1u;
        }
        if (parser_expect_punc(p, ";") != 0) {
            return -1;
        }
        if (field_align > max_align) {
            max_align = field_align;
        }
        struct_size = align_up_u32(struct_size, field_align);
        copy_text(fields[field_count].name, MCC_MAX_LOCAL_NAME, field_name->ptr, field_name->len);
        fields[field_count].name_len = field_name->len;
        fields[field_count].offset = struct_size;
        fields[field_count].size = field_size;
        fields[field_count].elem_size = field_elem_size;
        fields[field_count].base_elem_size = field_base_elem_size;
        fields[field_count].struct_id = field_ty.struct_id;
        fields[field_count].pointer_level = field_ty.pointer_level;
        fields[field_count].is_signed = field_ty.is_signed;
        fields[field_count].is_array = field_is_array;
        field_count++;
        if (struct_size + field_size < struct_size || struct_size + field_size > MCC_MAX_GLOBAL_OBJECT_SIZE) {
            mya_putln("mcc: parser: struct too large");
            return -1;
        }
        struct_size += field_size;
    }

    if (explicit_align != 0u && explicit_align > max_align) {
        max_align = explicit_align;
    }
    *out_struct_size = is_packed && explicit_align == 0u ? struct_size : align_up_u32(struct_size, max_align);
    *out_field_count = field_count;
    return 0;
}

static int parse_typedef_struct(parser_t* p) {
    user_field_t fields[MCC_MAX_USER_FIELDS];
    uint32_t field_count = 0u;
    uint32_t struct_size = 0u;
    uint32_t explicit_align = 0u;
    uint8_t is_packed = 0u;
    token_t* alias;
    token_t* tag_tok = NULL;

    if (!parser_match_ident_text(p, "typedef")) {
        return 0;
    }
    if (!parser_match_ident_text(p, "struct")) {
        mya_putln("mcc: parser: only typedef enum or typedef struct is supported");
        return -1;
    }
    if (parser_peek(p)->kind == TK_IDENT && !token_is_ident_text(parser_peek(p), "__attribute__")) {
        token_t* candidate = parser_peek(p);
        if (p->pos + 1u < p->tok_count &&
            token_is_punc(&p->toks[p->pos + 1u], "{") &&
            token_is_macro_style_ident(candidate)) {
            p->pos++;
        } else {
            tag_tok = candidate;
            p->pos++;
        }
    }
    for (;;) {
        int attr_rc = parser_skip_gnu_attribute_flags(p, &is_packed, &explicit_align);
        if (attr_rc < 0) {
            return -1;
        }
        if (attr_rc == 0) {
            break;
        }
    }
    if (parse_struct_fields_body(p, fields, &field_count, &struct_size, is_packed, explicit_align) != 0) {
        return -1;
    }
    if (parser_expect_ident(p, &alias) != 0) {
        return -1;
    }
    if (parser_add_user_struct_type(p, alias, tag_tok, struct_size, fields, field_count) != 0) {
        return -1;
    }
    if (tag_tok && parser_define_struct_tag(p, tag_tok, struct_size, fields, field_count) != 0) {
        return -1;
    }
    return parser_expect_punc(p, ";");
}

static int parse_typedef_struct_forward(parser_t* p) {
    token_t* tag_tok;
    token_t* alias;
    if (!parser_match_ident_text(p, "typedef") ||
        !parser_match_ident_text(p, "struct")) {
        return -1;
    }
    if (parser_expect_ident(p, &tag_tok) != 0 ||
        parser_expect_ident(p, &alias) != 0 ||
        parser_expect_punc(p, ";") != 0) {
        return -1;
    }
    return parser_add_incomplete_struct_alias(p, alias, tag_tok);
}

static int parse_struct_tag_definition(parser_t* p) {
    user_field_t fields[MCC_MAX_USER_FIELDS];
    uint32_t field_count = 0u;
    uint32_t struct_size = 0u;
    uint32_t explicit_align = 0u;
    uint8_t is_packed = 0u;
    token_t* tag_tok;

    if (!parser_match_ident_text(p, "struct")) {
        return -1;
    }
    if (parser_expect_ident(p, &tag_tok) != 0) {
        return -1;
    }
    for (;;) {
        int attr_rc = parser_skip_gnu_attribute_flags(p, &is_packed, &explicit_align);
        if (attr_rc < 0) {
            return -1;
        }
        if (attr_rc == 0) {
            break;
        }
    }
    if (parse_struct_fields_body(p, fields, &field_count, &struct_size, is_packed, explicit_align) != 0 ||
        parser_expect_punc(p, ";") != 0) {
        return -1;
    }
    return parser_define_struct_tag(p, tag_tok, struct_size, fields, field_count);
}

static int parse_typedef_function_pointer(parser_t* p) {
    type_spec_t ret_ty;
    token_t* alias;
    if (!parser_match_ident_text(p, "typedef")) {
        return -1;
    }
    if (parser_parse_type_spec(p, &ret_ty, 1u) != 0 ||
        parser_expect_punc(p, "(") != 0) {
        return -1;
    }
    for (;;) {
        int attr_rc = parser_skip_gnu_attribute(p);
        if (attr_rc < 0) {
            return -1;
        }
        if (attr_rc == 0) {
            break;
        }
    }
    if (parser_expect_punc(p, "*") != 0 ||
        parser_expect_ident(p, &alias) != 0 ||
        parser_expect_punc(p, ")") != 0 ||
        parser_skip_paren_list(p) != 0 ||
        parser_expect_punc(p, ";") != 0) {
        return -1;
    }
    return parser_add_user_type_ex(p, alias, 8u, 1u, 0u);
}

static int parse_typedef_alias(parser_t* p) {
    type_spec_t ty;
    token_t* alias;
    uint32_t alias_elem_size;
    uint32_t alias_base_elem_size;
    if (!parser_match_ident_text(p, "typedef")) {
        return -1;
    }
    if (parser_parse_type_spec(p, &ty, 0u) != 0 ||
        parser_expect_ident(p, &alias) != 0) {
        return -1;
    }
    alias_elem_size = type_spec_declarator_array_elem_size(&ty);
    alias_base_elem_size = type_spec_declarator_array_base_elem_size(&ty, alias_elem_size);
    if (parser_match_punc(p, "[")) {
        uint32_t count;
        uint32_t elem_span = alias_elem_size;
        if (parser_parse_const_u32(p, &count) != 0 || count == 0u ||
            parser_expect_punc(p, "]") != 0) {
            mya_putln("mcc: parser: bad typedef array size");
            return -1;
        }
        while (parser_match_punc(p, "[")) {
            uint32_t dim_count;
            if (parser_parse_const_u32(p, &dim_count) != 0 || dim_count == 0u ||
                parser_expect_punc(p, "]") != 0 ||
                elem_span > MCC_MAX_GLOBAL_OBJECT_SIZE / dim_count) {
                mya_putln("mcc: parser: bad typedef array size");
                return -1;
            }
            elem_span *= dim_count;
        }
        if (elem_span == 0u || count > MCC_MAX_GLOBAL_OBJECT_SIZE / elem_span ||
            parser_expect_punc(p, ";") != 0) {
            mya_putln("mcc: parser: bad typedef array size");
            return -1;
        }
        return parser_add_user_array_type(p, alias, count * elem_span, elem_span, alias_base_elem_size, ty.is_signed);
    }
    if (parser_expect_punc(p, ";") != 0) {
        return -1;
    }
    return parser_add_user_type_ex(p, alias, ty.size, ty.pointer_level, ty.is_signed);
}

static int parse_plain_enum(parser_t* p) {
    uint32_t next_value = 0u;
    if (!parser_match_ident_text(p, "enum")) {
        return -1;
    }
    if (parser_peek(p)->kind == TK_IDENT) {
        p->pos++;
    }
    if (parser_expect_punc(p, "{") != 0) {
        return -1;
    }
    while (!parser_match_punc(p, "}")) {
        token_t* name;
        uint32_t value = next_value;
        if (parser_expect_ident(p, &name) != 0) {
            return -1;
        }
        if (parser_match_punc(p, "=")) {
            if (parser_parse_const_u32(p, &value) != 0) {
                mya_putln("mcc: parser: bad enum value");
                {
                    token_t* tok = parser_peek(p);
                    mya_puts("mcc: parser: enum value pos=");
                    mya_put_u32(p->pos);
                    mya_puts(" kind=");
                    mya_put_u32((uint32_t)tok->kind);
                    mya_puts(" len=");
                    mya_put_u32(tok->len);
                    mya_puts(" unum32=");
                    mya_put_u32((uint32_t)tok->unum);
                    mya_puts(" kw=");
                    mya_put_u32((uint32_t)tok->kw);
                    mya_puts("\n");
                }
                return -1;
            }
        }
        if (parser_add_user_const(p, name, value) != 0) {
            return -1;
        }
        next_value = value + 1u;
        if (parser_match_punc(p, ",")) {
            if (parser_match_punc(p, "}")) {
                break;
            }
            continue;
        }
        if (!token_is_punc(parser_peek(p), "}")) {
            mya_putln("mcc: parser: expected ',' or '}' in enum");
            return -1;
        }
    }
    return parser_expect_punc(p, ";");
}

static int parse_function_after_head(parser_t* p, type_spec_t* ret_ty, token_t* ident) {
    mcc_function_t* fn;
    int idx;

    if (ident->len + 1u > MCC_MAX_FUNCTION_NAME) {
        mya_putln("mcc: function name too long");
        return -1;
    }
    if (parser_find_function(p, ident->ptr, ident->len) >= 0) {
        mya_putln("mcc: duplicate function name");
        return -1;
    }
    if (parser_add_function_proto(p, ident, ret_ty) != 0) {
        return -1;
    }
    if (p->func_count >= MCC_MAX_FUNCTIONS) {
        mya_putln("mcc: too many functions");
        return -1;
    }

    idx = (int)p->func_count;
    fn = &p->funcs[p->func_count++];
    copy_text(fn->name, sizeof(fn->name), ident->ptr, ident->len);
    fn->name_len = ident->len;
    fn->locals = NULL;
    fn->local_count = 0u;
    fn->local_cap = 0u;
    fn->param_count = 0u;
    fn->stack_size = 0u;
    fn->body = NULL;
    fn->code_off = 0u;
    fn->is_static = ret_ty->storage_static ? 1u : 0u;

    if (g_mcc_trace) {
        mya_puts("mcc: trace: parse function ");
        mya_putln(fn->name);
    }

    p->current_func_idx = idx;
    if (parse_function_signature(p, fn) != 0) {
        p->current_func_idx = -1;
        return -1;
    }
    if (parser_match_punc(p, ";")) {
        mcc_function_release_locals(fn);
        p->func_count--;
        p->current_func_idx = -1;
        if (parser_add_function_proto(p, ident, ret_ty) != 0) {
            return -1;
        }
        return 0;
    }
    if (!parser_match_punc(p, "{")) {
        mya_putln("mcc: parser: expected '{' after function signature");
        p->current_func_idx = -1;
        return -1;
    }

    fn->body = parse_block_stmt(p);
    p->current_func_idx = -1;
    if (!fn->body) {
        return -1;
    }
    if (fn->name_len == 4u && str_eq_n(fn->name, "main", 4u)) {
        p->main_func_idx = idx;
    } else if (p->main_func_idx < 0 &&
               fn->name_len == 12u &&
               str_eq_n(fn->name, "program_main", 12u)) {
        p->main_func_idx = idx;
    }
    if (g_mcc_trace) {
        mya_puts("mcc: trace: parsed function ");
        mya_puts(fn->name);
        mya_puts(" funcs=");
        mya_put_u32(p->func_count);
        mya_puts(" main=");
        mya_put_u32((uint32_t)p->main_func_idx);
        mya_puts(" pos=");
        mya_put_u32(p->pos);
        mya_puts("\n");
    }
    return 0;
}

static int parse_global_array_flat_initializer(
    parser_t* p,
    type_spec_t* ty,
    uint32_t array_elem_size,
    uint32_t total_size,
    uint32_t base_elem_index,
    uint32_t max_elem_count,
    uint64_t* init_values,
    uint32_t* init_value_offsets,
    uint32_t* init_value_sizes,
    uint32_t* init_value_count,
    uint32_t* init_max_elem_count,
    uint32_t* init_reloc_offsets,
    char init_reloc_names[MCC_MAX_GLOBAL_INIT_RELOCS][MCC_MAX_FUNCTION_NAME],
    uint32_t* init_reloc_name_lens,
    const uint8_t** init_reloc_str_data,
    uint32_t* init_reloc_str_lens,
    uint8_t* init_reloc_is_string,
    uint32_t* init_reloc_count
);

static int parse_global_struct_field_initializer(
    parser_t* p,
    uint32_t total_size,
    const user_field_t* field_info,
    uint64_t* init_values,
    uint32_t* init_value_offsets,
    uint32_t* init_value_sizes,
    uint32_t* init_value_count,
    uint32_t* init_reloc_offsets,
    char init_reloc_names[MCC_MAX_GLOBAL_INIT_RELOCS][MCC_MAX_FUNCTION_NAME],
    uint32_t* init_reloc_name_lens,
    const uint8_t** init_reloc_str_data,
    uint32_t* init_reloc_str_lens,
    uint8_t* init_reloc_is_string,
    uint32_t* init_reloc_count
) {
    uint32_t field_offset;
    uint32_t field_size;
    uint32_t field_elem_size;
    uint64_t value;
    uint32_t save_pos;

    if (!p || !field_info || !init_values || !init_value_offsets ||
        !init_value_sizes || !init_value_count || !init_reloc_offsets ||
        !init_reloc_names || !init_reloc_name_lens || !init_reloc_count) {
        return -1;
    }

    field_offset = field_info->offset;
    field_size = field_info->size;
    field_elem_size = field_info->elem_size == 0u ? field_info->size : field_info->elem_size;
    if (field_offset + field_size < field_offset ||
        field_offset + field_size > total_size) {
        mya_putln("mcc: parser: bad struct initializer field");
        return -1;
    }

    if (field_info->is_array && parser_match_punc(p, "{")) {
        type_spec_t elem_ty;
        uint32_t ignored_max_elem_count = 0u;
        uint32_t elem_count;
        if (field_elem_size == 0u ||
            field_size % field_elem_size != 0u ||
            field_offset % field_elem_size != 0u) {
            mya_putln("mcc: parser: bad struct array initializer");
            return -1;
        }
        elem_count = field_size / field_elem_size;
        elem_ty.base_kw = KW_INT;
        elem_ty.pointer_level = field_info->pointer_level;
        elem_ty.storage_static = 0u;
        elem_ty.storage_extern = 0u;
        elem_ty.size = field_elem_size;
        elem_ty.elem_size = field_elem_size;
        elem_ty.struct_id = field_info->struct_id;
        return parse_global_array_flat_initializer(
            p,
            &elem_ty,
            field_elem_size,
            total_size,
            field_offset / field_elem_size,
            elem_count,
            init_values,
            init_value_offsets,
            init_value_sizes,
            init_value_count,
            &ignored_max_elem_count,
            init_reloc_offsets,
            init_reloc_names,
            init_reloc_name_lens,
            NULL,
            NULL,
            NULL,
            init_reloc_count
        );
    }

    save_pos = p->pos;
    if (parser_parse_const_u64(p, &value) == 0) {
        if (field_size > 8u || *init_value_count >= MCC_MAX_GLOBAL_INIT_VALUES) {
            mya_putln("mcc: parser: bad struct initializer value");
            return -1;
        }
        init_value_offsets[*init_value_count] = field_offset;
        init_value_sizes[*init_value_count] = field_size;
        init_values[*init_value_count] = value;
        (*init_value_count)++;
    } else {
        token_t* sym;
        p->pos = save_pos;
        if (field_size == 8u && field_info->pointer_level > 0u &&
            parser_string_sequence_part(p, parser_peek(p), NULL, NULL)) {
            const uint8_t* init_str_data;
            uint32_t init_str_len;
            if (!init_reloc_str_data || !init_reloc_str_lens || !init_reloc_is_string ||
                *init_reloc_count >= MCC_MAX_GLOBAL_INIT_RELOCS) {
                mya_putln("mcc: parser: too many struct initializer relocations");
                return -1;
            }
            if (parser_parse_string_literal_sequence(p, &init_str_data, &init_str_len) != 0) {
                mya_putln("mcc: parser: bad struct string pointer initializer");
                return -1;
            }
            init_reloc_offsets[*init_reloc_count] = field_offset;
            init_reloc_names[*init_reloc_count][0] = '\0';
            init_reloc_name_lens[*init_reloc_count] = 0u;
            init_reloc_str_data[*init_reloc_count] = init_str_data;
            init_reloc_str_lens[*init_reloc_count] = init_str_len;
            init_reloc_is_string[*init_reloc_count] = 1u;
            (*init_reloc_count)++;
            return 0;
        }
        (void)parser_match_punc(p, "&");
        sym = parser_peek(p);
        if (field_size != 8u || field_info->pointer_level == 0u ||
            sym->kind != TK_IDENT || sym->len + 1u > MCC_MAX_FUNCTION_NAME ||
            *init_reloc_count >= MCC_MAX_GLOBAL_INIT_RELOCS) {
            mya_putln("mcc: parser: bad struct initializer symbol");
            return -1;
        }
        init_reloc_offsets[*init_reloc_count] = field_offset;
        copy_text(init_reloc_names[*init_reloc_count], MCC_MAX_FUNCTION_NAME, sym->ptr, sym->len);
        init_reloc_name_lens[*init_reloc_count] = sym->len;
        if (init_reloc_str_data) {
            init_reloc_str_data[*init_reloc_count] = NULL;
        }
        if (init_reloc_str_lens) {
            init_reloc_str_lens[*init_reloc_count] = 0u;
        }
        if (init_reloc_is_string) {
            init_reloc_is_string[*init_reloc_count] = 0u;
        }
        (*init_reloc_count)++;
        p->pos++;
    }

    return 0;
}

static int parse_global_struct_initializer(
    parser_t* p,
    uint32_t struct_id,
    uint32_t total_size,
    uint64_t* init_values,
    uint32_t* init_value_offsets,
    uint32_t* init_value_sizes,
    uint32_t* init_value_count,
    uint32_t* init_reloc_offsets,
    char init_reloc_names[MCC_MAX_GLOBAL_INIT_RELOCS][MCC_MAX_FUNCTION_NAME],
    uint32_t* init_reloc_name_lens,
    const uint8_t** init_reloc_str_data,
    uint32_t* init_reloc_str_lens,
    uint8_t* init_reloc_is_string,
    uint32_t* init_reloc_count
) {
    user_type_t* struct_ty;
    uint32_t positional_index = 0u;

    if (!p || struct_id == STRUCT_NONE || !init_values || !init_value_offsets ||
        !init_value_sizes || !init_value_count || !init_reloc_offsets ||
        !init_reloc_names || !init_reloc_name_lens || !init_reloc_count) {
        return -1;
    }
    if (parser_match_punc(p, "}")) {
        return 0;
    }
    struct_ty = parser_user_type_by_struct_id(p, struct_id);
    for (;;) {
        user_field_t field_info;

        if (parser_match_punc(p, ".")) {
            token_t* field;
            uint32_t field_offset;
            uint32_t field_size;
            if (parser_expect_ident(p, &field) != 0 ||
                parser_expect_punc(p, "=") != 0) {
                return -1;
            }
            if (struct_field_lookup(p, struct_id, field, &field_offset, &field_size) != 0) {
                mya_putln("mcc: parser: bad struct initializer field");
                return -1;
            }
            if (!parser_user_field_info(p, struct_id, field, &field_info)) {
                field_info.name[0] = '\0';
                field_info.name_len = 0u;
                field_info.offset = field_offset;
                field_info.size = field_size;
                field_info.elem_size = field_size;
                field_info.base_elem_size = field_size;
                field_info.struct_id = STRUCT_NONE;
                field_info.pointer_level = 0u;
                field_info.is_array = 0u;
            }
        } else {
            if (!struct_ty || positional_index >= struct_ty->field_count) {
                mya_putln("mcc: parser: too many struct initializer values");
                return -1;
            }
            field_info = struct_ty->fields[positional_index++];
        }

        if (parse_global_struct_field_initializer(
                p,
                total_size,
                &field_info,
                init_values,
                init_value_offsets,
                init_value_sizes,
                init_value_count,
                init_reloc_offsets,
                init_reloc_names,
                init_reloc_name_lens,
                init_reloc_str_data,
                init_reloc_str_lens,
                init_reloc_is_string,
                init_reloc_count
            ) != 0) {
            return -1;
        }

        if (parser_match_punc(p, "}")) {
            break;
        }
        if (parser_expect_punc(p, ",") != 0) {
            return -1;
        }
        if (parser_match_punc(p, "}")) {
            break;
        }
    }
    return 0;
}

static int parse_global_array_scalar_initializer(
    parser_t* p,
    type_spec_t* ty,
    uint32_t array_elem_size,
    uint32_t total_size,
    uint32_t elem_index,
    uint64_t* init_values,
    uint32_t* init_value_offsets,
    uint32_t* init_value_sizes,
    uint32_t* init_value_count,
    uint32_t* init_max_elem_count,
    uint32_t* init_reloc_offsets,
    char init_reloc_names[MCC_MAX_GLOBAL_INIT_RELOCS][MCC_MAX_FUNCTION_NAME],
    uint32_t* init_reloc_name_lens,
    const uint8_t** init_reloc_str_data,
    uint32_t* init_reloc_str_lens,
    uint8_t* init_reloc_is_string,
    uint32_t* init_reloc_count
) {
    uint64_t value = 0u;
    uint32_t byte_off;

    if (!p || !ty || array_elem_size == 0u || !init_values || !init_value_offsets ||
        !init_value_sizes || !init_value_count || !init_max_elem_count ||
        !init_reloc_offsets || !init_reloc_names || !init_reloc_name_lens ||
        !init_reloc_count) {
        return -1;
    }
    if (array_elem_size > 8u) {
        mya_putln("mcc: parser: global array initializer element too large");
        return -1;
    }
    if (mcc_u32_mul_overflow(elem_index, array_elem_size, &byte_off) != 0) {
        mya_putln("mcc: parser: global initializer too large");
        return -1;
    }
    if (total_size != 0u &&
        (byte_off > total_size || array_elem_size > total_size - byte_off)) {
        mya_putln("mcc: parser: global initializer too large");
        return -1;
    }
    if (*init_value_count >= MCC_MAX_GLOBAL_INIT_VALUES) {
        mya_putln("mcc: parser: too many global initializer values");
        return -1;
    }
    if (ty->pointer_level > 0u && array_elem_size == 8u &&
        parser_string_sequence_part(p, parser_peek(p), NULL, NULL)) {
        const uint8_t* init_str_data;
        uint32_t init_str_len;
        if (!init_reloc_str_data || !init_reloc_str_lens || !init_reloc_is_string ||
            *init_reloc_count >= MCC_MAX_GLOBAL_INIT_RELOCS) {
            mya_putln("mcc: parser: too many global initializer relocations");
            return -1;
        }
        if (parser_parse_string_literal_sequence(p, &init_str_data, &init_str_len) != 0) {
            mya_putln("mcc: parser: bad global string pointer initializer");
            return -1;
        }
        init_reloc_offsets[*init_reloc_count] = byte_off;
        init_reloc_names[*init_reloc_count][0] = '\0';
        init_reloc_name_lens[*init_reloc_count] = 0u;
        init_reloc_str_data[*init_reloc_count] = init_str_data;
        init_reloc_str_lens[*init_reloc_count] = init_str_len;
        init_reloc_is_string[*init_reloc_count] = 1u;
        (*init_reloc_count)++;
    } else if (parser_parse_const_u64(p, &value) != 0) {
        mya_putln("mcc: parser: bad global initializer value");
        return -1;
    }
    init_value_offsets[*init_value_count] = byte_off;
    init_value_sizes[*init_value_count] = array_elem_size;
    init_values[*init_value_count] = value;
    (*init_value_count)++;
    if (elem_index + 1u > *init_max_elem_count) {
        *init_max_elem_count = elem_index + 1u;
    }
    return 0;
}

static int parse_global_array_flat_initializer(
    parser_t* p,
    type_spec_t* ty,
    uint32_t array_elem_size,
    uint32_t total_size,
    uint32_t base_elem_index,
    uint32_t max_elem_count,
    uint64_t* init_values,
    uint32_t* init_value_offsets,
    uint32_t* init_value_sizes,
    uint32_t* init_value_count,
    uint32_t* init_max_elem_count,
    uint32_t* init_reloc_offsets,
    char init_reloc_names[MCC_MAX_GLOBAL_INIT_RELOCS][MCC_MAX_FUNCTION_NAME],
    uint32_t* init_reloc_name_lens,
    const uint8_t** init_reloc_str_data,
    uint32_t* init_reloc_str_lens,
    uint8_t* init_reloc_is_string,
    uint32_t* init_reloc_count
) {
    uint32_t cursor = 0u;

    if (parser_match_punc(p, "}")) {
        return 0;
    }
    for (;;) {
        uint32_t elem_index = cursor;
        uint32_t absolute_elem_index;

        if (parser_match_punc(p, "[")) {
            if (parser_parse_const_u32(p, &elem_index) != 0 ||
                parser_expect_punc(p, "]") != 0 ||
                parser_expect_punc(p, "=") != 0) {
                return -1;
            }
        }
        if (max_elem_count != 0u && elem_index >= max_elem_count) {
            mya_putln("mcc: parser: global initializer too large");
            return -1;
        }
        if (mcc_u32_add_overflow(base_elem_index, elem_index, &absolute_elem_index) != 0) {
            mya_putln("mcc: parser: global initializer too large");
            return -1;
        }
        if (parse_global_array_scalar_initializer(
                p,
                ty,
                array_elem_size,
                total_size,
                absolute_elem_index,
                init_values,
                init_value_offsets,
                init_value_sizes,
                init_value_count,
                init_max_elem_count,
                init_reloc_offsets,
                init_reloc_names,
                init_reloc_name_lens,
                init_reloc_str_data,
                init_reloc_str_lens,
                init_reloc_is_string,
                init_reloc_count
            ) != 0) {
            return -1;
        }
        cursor = elem_index + 1u;
        if (parser_match_punc(p, "}")) {
            break;
        }
        if (parser_expect_punc(p, ",") != 0) {
            return -1;
        }
        if (parser_match_punc(p, "}")) {
            break;
        }
    }
    return 0;
}

static int parse_global_array_initializer(
    parser_t* p,
    type_spec_t* ty,
    uint32_t array_elem_size,
    uint32_t total_size,
    uint32_t trailing_count,
    uint64_t* init_values,
    uint32_t* init_value_offsets,
    uint32_t* init_value_sizes,
    uint32_t* init_value_count,
    uint32_t* init_max_elem_count,
    uint32_t* init_reloc_offsets,
    char init_reloc_names[MCC_MAX_GLOBAL_INIT_RELOCS][MCC_MAX_FUNCTION_NAME],
    uint32_t* init_reloc_name_lens,
    const uint8_t** init_reloc_str_data,
    uint32_t* init_reloc_str_lens,
    uint8_t* init_reloc_is_string,
    uint32_t* init_reloc_count
) {
    uint32_t cursor = 0u;
    uint32_t group_elems = trailing_count == 0u ? 1u : trailing_count;

    if (parser_match_punc(p, "}")) {
        return 0;
    }
    for (;;) {
        uint32_t elem_index = cursor;

        if (parser_match_punc(p, "[")) {
            uint32_t designator;
            if (parser_parse_const_u32(p, &designator) != 0 ||
                parser_expect_punc(p, "]") != 0 ||
                parser_expect_punc(p, "=") != 0) {
                return -1;
            }
            if (mcc_u32_mul_overflow(designator, group_elems, &elem_index) != 0) {
                mya_putln("mcc: parser: global initializer too large");
                return -1;
            }
        }
        if (parser_match_punc(p, "{")) {
            if (array_elem_size > 8u && ty->struct_id != STRUCT_NONE && group_elems == 1u) {
                uint32_t value_start = *init_value_count;
                uint32_t reloc_start = *init_reloc_count;
                uint32_t byte_base;
                if (mcc_u32_mul_overflow(elem_index, array_elem_size, &byte_base) != 0) {
                    mya_putln("mcc: parser: global initializer too large");
                    return -1;
                }
                if (total_size != 0u &&
                    (byte_base > total_size || array_elem_size > total_size - byte_base)) {
                    mya_putln("mcc: parser: global initializer too large");
                    return -1;
                }
                if (parse_global_struct_initializer(
                        p,
                        ty->struct_id,
                        array_elem_size,
                        init_values,
                        init_value_offsets,
                        init_value_sizes,
                        init_value_count,
                        init_reloc_offsets,
                        init_reloc_names,
                        init_reloc_name_lens,
                        init_reloc_str_data,
                        init_reloc_str_lens,
                        init_reloc_is_string,
                        init_reloc_count
                    ) != 0) {
                    return -1;
                }
                for (uint32_t i = value_start; i < *init_value_count; i++) {
                    init_value_offsets[i] += byte_base;
                }
                for (uint32_t i = reloc_start; i < *init_reloc_count; i++) {
                    init_reloc_offsets[i] += byte_base;
                }
                if (elem_index == 0xFFFFFFFFu) {
                    mya_putln("mcc: parser: global initializer too large");
                    return -1;
                }
                cursor = elem_index + 1u;
            } else {
                if (parse_global_array_flat_initializer(
                        p,
                        ty,
                        array_elem_size,
                        total_size,
                        elem_index,
                        group_elems,
                        init_values,
                        init_value_offsets,
                        init_value_sizes,
                        init_value_count,
                        init_max_elem_count,
                        init_reloc_offsets,
                        init_reloc_names,
                        init_reloc_name_lens,
                        init_reloc_str_data,
                        init_reloc_str_lens,
                        init_reloc_is_string,
                        init_reloc_count
                    ) != 0) {
                    return -1;
                }
                if (mcc_u32_add_overflow(elem_index, group_elems, &cursor) != 0) {
                    mya_putln("mcc: parser: global initializer too large");
                    return -1;
                }
            }
        } else {
            if (parse_global_array_scalar_initializer(
                    p,
                    ty,
                    array_elem_size,
                    total_size,
                    elem_index,
                    init_values,
                    init_value_offsets,
                    init_value_sizes,
                    init_value_count,
                    init_max_elem_count,
                    init_reloc_offsets,
                    init_reloc_names,
                    init_reloc_name_lens,
                    init_reloc_str_data,
                    init_reloc_str_lens,
                    init_reloc_is_string,
                    init_reloc_count
                ) != 0) {
                return -1;
            }
            cursor = elem_index + 1u;
        }
        if (cursor > *init_max_elem_count) {
            *init_max_elem_count = cursor;
        }
        if (parser_match_punc(p, "}")) {
            break;
        }
        if (parser_expect_punc(p, ",") != 0) {
            return -1;
        }
        if (parser_match_punc(p, "}")) {
            break;
        }
    }
    return 0;
}

static int parse_global_after_head(parser_t* p, type_spec_t* ty, token_t* ident) {
    uint32_t total_count = 1u;
    uint32_t total_size = ty->size;
    uint32_t global_elem_size = ty->elem_size;
    uint32_t array_elem_size = ty->is_array
        ? (ty->base_elem_size == 0u ? (ty->elem_size == 0u ? 8u : ty->elem_size) : ty->base_elem_size)
        : (ty->size == 0u ? (ty->elem_size == 0u ? 8u : ty->elem_size) : ty->size);
    uint32_t trailing_count = 1u;
    uint32_t explicit_align = 0u;
    uint8_t is_array = ty->is_array;
    uint8_t unsized_array = 0u;
    uint8_t has_init = 0u;
    uint64_t init_value = 0u;
    uint64_t init_values[MCC_MAX_GLOBAL_INIT_VALUES];
    uint32_t init_value_offsets[MCC_MAX_GLOBAL_INIT_VALUES];
    uint32_t init_value_sizes[MCC_MAX_GLOBAL_INIT_VALUES];
    uint32_t init_value_count = 0u;
    uint32_t init_value_elem_size = 0u;
    uint32_t init_max_elem_count = 0u;
    uint32_t init_reloc_offsets[MCC_MAX_GLOBAL_INIT_RELOCS];
    char init_reloc_names[MCC_MAX_GLOBAL_INIT_RELOCS][MCC_MAX_FUNCTION_NAME];
    uint32_t init_reloc_name_lens[MCC_MAX_GLOBAL_INIT_RELOCS];
    const uint8_t* init_reloc_str_data[MCC_MAX_GLOBAL_INIT_RELOCS];
    uint32_t init_reloc_str_lens[MCC_MAX_GLOBAL_INIT_RELOCS];
    uint8_t init_reloc_is_string[MCC_MAX_GLOBAL_INIT_RELOCS];
    uint32_t init_reloc_count = 0u;

    if (ty->is_array && array_elem_size != 0u) {
        total_count = ty->size / array_elem_size;
        trailing_count = ty->elem_size == 0u ? 1u : (ty->elem_size / array_elem_size);
    }

    for (uint32_t i = 0u; i < MCC_MAX_GLOBAL_INIT_RELOCS; i++) {
        init_reloc_offsets[i] = 0u;
        init_reloc_names[i][0] = '\0';
        init_reloc_name_lens[i] = 0u;
        init_reloc_str_data[i] = NULL;
        init_reloc_str_lens[i] = 0u;
        init_reloc_is_string[i] = 0u;
    }

    while (parser_match_punc(p, "[")) {
        uint32_t elem_count;
        if (parser_match_punc(p, "]")) {
            if (is_array) {
                mya_putln("mcc: parser: only the first global array dimension may be unsized");
                return -1;
            }
            is_array = 1u;
            unsized_array = 1u;
            continue;
        }
        if (unsized_array) {
            mya_putln("mcc: parser: only one-dimensional unsized global arrays are supported");
            return -1;
        }
        if (parser_parse_const_u32(p, &elem_count) != 0 || elem_count == 0u) {
            mya_putln("mcc: parser: bad global array size");
            return -1;
        }
        if (parser_expect_punc(p, "]") != 0) {
            return -1;
        }
        if (total_count > MCC_MAX_GLOBAL_OBJECT_SIZE / elem_count) {
            mya_putln("mcc: parser: global array too large");
            return -1;
        }
        if (is_array) {
            trailing_count *= elem_count;
        }
        total_count *= elem_count;
        is_array = 1u;
    }
    if (is_array) {
        if (array_elem_size == 0u ||
            (!unsized_array && total_count > MCC_MAX_GLOBAL_OBJECT_SIZE / array_elem_size) ||
            trailing_count > MCC_MAX_GLOBAL_OBJECT_SIZE / array_elem_size) {
            mya_putln("mcc: parser: global array too large");
            return -1;
        }
        total_size = unsized_array ? 0u : total_count * array_elem_size;
        global_elem_size = trailing_count * array_elem_size;
    }
    for (;;) {
        int attr_rc = parser_skip_gnu_attribute_flags(p, NULL, &explicit_align);
        if (attr_rc < 0) {
            return -1;
        }
        if (attr_rc == 0) {
            break;
        }
    }

    if (ty->storage_extern) {
        if (parser_match_punc(p, "=")) {
            mya_putln("mcc: parser: extern global initializers are not supported");
            return -1;
        }
        if (parser_expect_punc(p, ";") != 0) {
            return -1;
        }
        if (parser_add_global_ex(
                p,
                ident,
                total_size,
                is_array,
                global_elem_size,
                array_elem_size,
                explicit_align,
                ty->struct_id,
                ty->pointer_level,
                ty->is_signed,
                ty->storage_static,
                1u,
                0u,
                0u,
                init_values,
                init_value_offsets,
                init_value_sizes,
                0u,
                0u,
                init_reloc_offsets,
                init_reloc_names,
                init_reloc_name_lens,
                init_reloc_str_data,
                init_reloc_str_lens,
                init_reloc_is_string,
                0u
            ) < 0) {
            return -1;
        }
        return 0;
    }

    if (parser_match_punc(p, "=")) {
        has_init = 1u;
        if (parser_match_punc(p, "{")) {
            if (is_array) {
                if (array_elem_size == 0u) {
                    mya_putln("mcc: parser: braced global initializers require an array");
                    return -1;
                }
                init_value_elem_size = array_elem_size;
                if (parse_global_array_initializer(
                        p,
                        ty,
                        array_elem_size,
                        total_size,
                        trailing_count,
                        init_values,
                        init_value_offsets,
                        init_value_sizes,
                        &init_value_count,
                        &init_max_elem_count,
                        init_reloc_offsets,
                        init_reloc_names,
                        init_reloc_name_lens,
                        init_reloc_str_data,
                        init_reloc_str_lens,
                        init_reloc_is_string,
                        &init_reloc_count
                    ) != 0) {
                    return -1;
                }
                if (unsized_array) {
                    if (init_max_elem_count == 0u ||
                        init_max_elem_count > MCC_MAX_GLOBAL_OBJECT_SIZE / array_elem_size) {
                        mya_putln("mcc: parser: global initializer too large");
                        return -1;
                    }
                    total_size = init_max_elem_count * array_elem_size;
                } else if (init_max_elem_count > total_size / array_elem_size) {
                    mya_putln("mcc: parser: global initializer too large");
                    return -1;
                }
            } else if (ty->struct_id != STRUCT_NONE) {
                if (parse_global_struct_initializer(
                        p,
                        ty->struct_id,
                        total_size,
                        init_values,
                        init_value_offsets,
                        init_value_sizes,
                        &init_value_count,
                        init_reloc_offsets,
                        init_reloc_names,
                        init_reloc_name_lens,
                        init_reloc_str_data,
                        init_reloc_str_lens,
                        init_reloc_is_string,
                        &init_reloc_count
                    ) != 0) {
                    return -1;
                }
            } else {
                mya_putln("mcc: parser: braced global initializers require an array or struct");
                return -1;
            }
        } else {
            if (is_array && array_elem_size == 1u &&
                parser_string_sequence_part(p, parser_peek(p), NULL, NULL)) {
                const uint8_t* init_str_data;
                uint32_t init_str_len;
                uint32_t stored_len;
                if (parser_parse_string_literal_sequence(p, &init_str_data, &init_str_len) != 0 ||
                    init_str_len + 1u < init_str_len) {
                    mya_putln("mcc: parser: bad global string initializer");
                    return -1;
                }
                stored_len = init_str_len + 1u;
                if ((total_size != 0u && stored_len > total_size) ||
                    stored_len > MCC_MAX_GLOBAL_INIT_VALUES) {
                    mya_putln("mcc: parser: global string initializer is too large");
                    return -1;
                }
                for (uint32_t i = 0u; i < init_str_len; i++) {
                    init_value_offsets[init_value_count] = i;
                    init_value_sizes[init_value_count] = 1u;
                    init_values[init_value_count] = init_str_data[i];
                    init_value_count++;
                }
                init_value_offsets[init_value_count] = init_str_len;
                init_value_sizes[init_value_count] = 1u;
                init_values[init_value_count] = 0u;
                init_value_count++;
                init_value_elem_size = 1u;
                init_max_elem_count = stored_len;
                if (unsized_array) {
                    total_size = stored_len;
                }
            } else if (!is_array && ty->pointer_level > 0u && ty->size == 8u &&
                       parser_string_sequence_part(p, parser_peek(p), NULL, NULL)) {
                const uint8_t* init_str_data;
                uint32_t init_str_len;
                if (parser_parse_string_literal_sequence(p, &init_str_data, &init_str_len) != 0 ||
                    init_reloc_count >= MCC_MAX_GLOBAL_INIT_RELOCS) {
                    mya_putln("mcc: parser: bad global string pointer initializer");
                    return -1;
                }
                init_reloc_offsets[init_reloc_count] = 0u;
                init_reloc_names[init_reloc_count][0] = '\0';
                init_reloc_name_lens[init_reloc_count] = 0u;
                init_reloc_str_data[init_reloc_count] = init_str_data;
                init_reloc_str_lens[init_reloc_count] = init_str_len;
                init_reloc_is_string[init_reloc_count] = 1u;
                init_reloc_count++;
            } else if (parser_parse_const_u64(p, &init_value) != 0) {
                mya_putln("mcc: parser: only numeric global initializers are supported in -c");
                return -1;
            }
            if (init_value_count == 0u && is_array && init_value != 0u) {
                mya_putln("mcc: parser: non-zero global array initializers are not supported in -c");
                return -1;
            }
            if (init_value_count == 0u && unsized_array) {
                mya_putln("mcc: parser: unsized global arrays require a braced initializer");
                return -1;
            }
        }
    } else if (unsized_array) {
        mya_putln("mcc: parser: unsized global arrays require an initializer");
        return -1;
    }

    if (parser_expect_punc(p, ";") != 0) {
        return -1;
    }
    if (parser_add_global_ex(
            p,
            ident,
            total_size,
            is_array,
            global_elem_size,
            array_elem_size,
            explicit_align,
            ty->struct_id,
            ty->pointer_level,
            ty->is_signed,
            ty->storage_static,
            0u,
            has_init,
            init_value,
            init_values,
            init_value_offsets,
            init_value_sizes,
            init_value_count,
            init_value_elem_size,
            init_reloc_offsets,
            init_reloc_names,
            init_reloc_name_lens,
            init_reloc_str_data,
            init_reloc_str_lens,
            init_reloc_is_string,
            init_reloc_count
        ) < 0) {
        return -1;
    }
    return 0;
}

static int parse_external_decl(parser_t* p) {
    type_spec_t ty;
    token_t* ident;

    if (parser_parse_type_spec(p, &ty, 1u) != 0) {
        token_t* tok = parser_peek(p);
        mya_putln("mcc: parser: expected external declaration type");
        mya_puts("mcc: parser: external declaration pos=");
        mya_put_u32(p->pos);
        mya_puts(" count=");
        mya_put_u32(p->tok_count);
        mya_puts(" kind=");
        mya_put_u32((uint32_t)tok->kind);
        mya_puts(" len=");
        mya_put_u32(tok->len);
        mya_puts("\n");
        return -1;
    }
    if (parser_expect_ident(p, &ident) != 0) {
        return -1;
    }
    if (token_is_punc(parser_peek(p), "(")) {
        return parse_function_after_head(p, &ty, ident);
    }
    return parse_global_after_head(p, &ty, ident);
}

static int parse_kmod_declare(parser_t* p) {
    token_t* symbol;
    type_spec_t desc_ty;
    uint64_t init_values[MCC_MAX_GLOBAL_INIT_VALUES];
    uint32_t init_value_offsets[MCC_MAX_GLOBAL_INIT_VALUES];
    uint32_t init_value_sizes[MCC_MAX_GLOBAL_INIT_VALUES];
    uint32_t init_value_count = 0u;
    uint32_t init_reloc_offsets[MCC_MAX_GLOBAL_INIT_RELOCS];
    char init_reloc_names[MCC_MAX_GLOBAL_INIT_RELOCS][MCC_MAX_FUNCTION_NAME];
    uint32_t init_reloc_name_lens[MCC_MAX_GLOBAL_INIT_RELOCS];
    const uint8_t* init_reloc_str_data[MCC_MAX_GLOBAL_INIT_RELOCS];
    uint32_t init_reloc_str_lens[MCC_MAX_GLOBAL_INIT_RELOCS];
    uint8_t init_reloc_is_string[MCC_MAX_GLOBAL_INIT_RELOCS];
    uint32_t init_reloc_count = 0u;

    if (!parser_match_ident_text(p, "MYAOS_KMOD_DECLARE")) {
        return -1;
    }
    for (uint32_t i = 0u; i < MCC_MAX_GLOBAL_INIT_VALUES; i++) {
        init_values[i] = 0u;
        init_value_offsets[i] = 0u;
        init_value_sizes[i] = 0u;
    }
    for (uint32_t i = 0u; i < MCC_MAX_GLOBAL_INIT_RELOCS; i++) {
        init_reloc_offsets[i] = 0u;
        init_reloc_names[i][0] = '\0';
        init_reloc_name_lens[i] = 0u;
        init_reloc_str_data[i] = NULL;
        init_reloc_str_lens[i] = 0u;
        init_reloc_is_string[i] = 0u;
    }
    if (parser_expect_punc(p, "(") != 0 ||
        parser_expect_ident(p, &symbol) != 0 ||
        parser_expect_punc(p, ",") != 0 ||
        parser_expect_punc(p, "(") != 0 ||
        parser_expect_punc(p, "(") != 0 ||
        parser_parse_type_spec(p, &desc_ty, 0u) != 0 ||
        parser_expect_punc(p, ")") != 0 ||
        parser_expect_punc(p, "{") != 0) {
        return -1;
    }
    if (desc_ty.struct_id == STRUCT_NONE ||
        parse_global_struct_initializer(
            p,
            desc_ty.struct_id,
            desc_ty.size,
            init_values,
            init_value_offsets,
            init_value_sizes,
            &init_value_count,
            init_reloc_offsets,
            init_reloc_names,
            init_reloc_name_lens,
            init_reloc_str_data,
            init_reloc_str_lens,
            init_reloc_is_string,
            &init_reloc_count
        ) != 0) {
        return -1;
    }
    if (parser_expect_punc(p, ")") != 0 ||
        parser_expect_punc(p, ")") != 0 ||
        parser_expect_punc(p, ";") != 0) {
        return -1;
    }
    return parser_add_global_ex(
        p,
        symbol,
        desc_ty.size,
        0u,
        desc_ty.size,
        desc_ty.size,
        0u,
        desc_ty.struct_id,
        0u,
        0u,
        0u,
        0u,
        1u,
        0u,
        init_values,
        init_value_offsets,
        init_value_sizes,
        init_value_count,
        0u,
        init_reloc_offsets,
        init_reloc_names,
        init_reloc_name_lens,
        init_reloc_str_data,
        init_reloc_str_lens,
        init_reloc_is_string,
        init_reloc_count
    ) < 0 ? -1 : 0;
}

static int parser_parse_const_text_u64(parser_t* p, const char* text, uint32_t len, uint64_t* out) {
    token_t* toks;
    token_vec_t tv;
    token_t* old_toks;
    uint32_t old_tok_count;
    uint32_t old_pos;
    uint32_t tok_cap;
    int rc = -1;

    if (!p || !text || !out) {
        return -1;
    }
    for (uint32_t i = 0u; i < len; i++) {
        if (text[i] == '\\' || text[i] == '"' || text[i] == '\'') {
            return -1;
        }
    }
    tok_cap = token_capacity_for_source_len(len);
    toks = (token_t*)mya_calloc(tok_cap, sizeof(token_t));
    if (!toks) {
        return -1;
    }
    tv.items = toks;
    tv.cap = tok_cap;
    tv.count = 0u;
    tv.str_arena = NULL;
    tv.str_arena_len = 0u;
    tv.str_arena_cap = 0u;
    if (tokenize_source(text, len, &tv) != 0) {
        mya_free(tv.str_arena);
        mya_free(toks);
        return -1;
    }

    old_toks = p->toks;
    old_tok_count = p->tok_count;
    old_pos = p->pos;
    p->toks = toks;
    p->tok_count = tv.count;
    p->pos = 0u;
    if (parser_parse_const_u64(p, out) == 0 && parser_at_eof(p)) {
        rc = 0;
    }
    p->toks = old_toks;
    p->tok_count = old_tok_count;
    p->pos = old_pos;

    mya_free(tv.str_arena);
    mya_free(toks);
    return rc;
}

static int parser_parse_const_text_str(const char* text, uint32_t len, uint8_t** out_data, uint32_t* out_len) {
    token_t* toks;
    token_vec_t tv;
    uint32_t pos = 0u;
    uint32_t first = 0u;
    uint32_t total = 0u;
    uint32_t alloc_size;
    uint8_t* data;
    uint32_t cursor = 0u;
    uint32_t tok_cap;

    if (!text || !out_data || !out_len) {
        return -1;
    }
    skip_text_space(text, len, &first);
    if (first >= len || text[first] != '"') {
        return -1;
    }
    tok_cap = token_capacity_for_source_len(len);
    toks = (token_t*)mya_calloc(tok_cap, sizeof(token_t));
    if (!toks) {
        return -1;
    }
    tv.items = toks;
    tv.cap = tok_cap;
    tv.count = 0u;
    tv.str_arena = NULL;
    tv.str_arena_len = 0u;
    tv.str_arena_cap = 0u;
    if (tokenize_source(text, len, &tv) != 0) {
        mya_free(tv.str_arena);
        mya_free(toks);
        return -1;
    }
    if (tv.count < 2u || tv.items[0].kind != TK_STR) {
        mya_free(tv.str_arena);
        mya_free(toks);
        return -1;
    }
    while (pos < tv.count && tv.items[pos].kind == TK_STR) {
        uint32_t next_total;
        if (mcc_u32_add_overflow(total, tv.items[pos].str_len, &next_total) != 0) {
            mya_free(tv.str_arena);
            mya_free(toks);
            mya_putln("mcc: string constant too large");
            return -1;
        }
        total = next_total;
        pos++;
    }
    if (pos >= tv.count || tv.items[pos].kind != TK_EOF) {
        mya_free(tv.str_arena);
        mya_free(toks);
        return -1;
    }
    alloc_size = total;
    if (alloc_size == 0u) {
        alloc_size = 1u;
    }
    data = (uint8_t*)mya_malloc(alloc_size);
    if (!data) {
        mya_free(tv.str_arena);
        mya_free(toks);
        mya_putln("mcc: out of memory (string constant)");
        return -1;
    }
    for (uint32_t i = 0u; i < pos; i++) {
        for (uint32_t j = 0u; j < tv.items[i].str_len; j++) {
            data[cursor++] = tv.items[i].str_data[j];
        }
    }
    *out_data = data;
    *out_len = total;
    mya_free(tv.str_arena);
    mya_free(toks);
    return 0;
}

static int parser_load_source_defines(parser_t* p, const char* src, uint32_t len) {
    uint32_t i = 0u;
    text_macro_set_t* macros;
    uint8_t cond_parent_active[16];
    uint8_t cond_value[16];
    uint32_t cond_depth = 0u;
    uint8_t cond_active = 1u;

    macros = (text_macro_set_t*)mya_calloc(1u, sizeof(text_macro_set_t));
    if (!macros) {
        mya_putln("mcc: preprocess: out of memory (define macros)");
        return -1;
    }

    while (i < len) {
        char logical[MCC_MAX_DEFINE_LINE];
        uint32_t logical_len = 0u;
        uint32_t line_end;
        uint32_t pos = 0u;
        token_t name_tok;
        uint64_t value = 0u;
        uint8_t* str_value = NULL;
        uint32_t str_len = 0u;

        for (;;) {
            uint32_t line_start = i;
            uint32_t copy_end;
            uint8_t continued = 0u;
            while (i < len && src[i] != '\n') {
                i++;
            }
            line_end = i;
            if (i < len && src[i] == '\n') {
                i++;
            }

            copy_end = line_end;
            while (copy_end > line_start &&
                   (src[copy_end - 1u] == ' ' || src[copy_end - 1u] == '\t' || src[copy_end - 1u] == '\r')) {
                copy_end--;
            }
            if (copy_end > line_start && src[copy_end - 1u] == '\\') {
                continued = 1u;
                copy_end--;
            }
            for (uint32_t j = line_start; j < copy_end; j++) {
                if (logical_len + 1u >= MCC_MAX_DEFINE_LINE) {
                    mya_putln("mcc: define line too long");
                    mya_free(macros);
                    return -1;
                }
                logical[logical_len++] = src[j];
            }
            if (!continued) {
                break;
            }
            if (logical_len + 1u >= MCC_MAX_DEFINE_LINE) {
                mya_putln("mcc: define line too long");
                mya_free(macros);
                return -1;
            }
            logical[logical_len++] = ' ';
        }
        logical[logical_len] = '\0';
        line_end = logical_len;

        while (pos < line_end && (logical[pos] == ' ' || logical[pos] == '\t' || logical[pos] == '\r')) {
            pos++;
        }
        if (pos >= line_end || logical[pos] != '#') {
            continue;
        }
        pos++;
        skip_text_space(logical, line_end, &pos);
        {
            uint32_t dir_start = pos;
            uint32_t dir_len;
            while (pos < line_end && is_ident_char(logical[pos])) {
                pos++;
            }
            dir_len = pos - dir_start;

            if (dir_len == 2u && str_eq_n(logical + dir_start, "if", 2u)) {
                uint8_t value;
                skip_text_space(logical, line_end, &pos);
                value = text_eval_if_expr(macros, logical, pos, line_end);
                if (cond_depth >= 16u) {
                    mya_free(macros);
                    return -1;
                }
                cond_parent_active[cond_depth] = cond_active;
                cond_value[cond_depth] = value;
                cond_active = (uint8_t)(cond_active && value);
                cond_depth++;
                continue;
            }
            if (dir_len == 5u && str_eq_n(logical + dir_start, "ifdef", 5u)) {
                uint8_t value = 0u;
                skip_text_space(logical, line_end, &pos);
                if (pos < line_end && is_ident_start(logical[pos])) {
                    uint32_t name_start = pos;
                    pos++;
                    while (pos < line_end && is_ident_char(logical[pos])) {
                        pos++;
                    }
                    value = text_macro_active(macros, logical + name_start, pos - name_start);
                }
                if (cond_depth >= 16u) {
                    mya_free(macros);
                    return -1;
                }
                cond_parent_active[cond_depth] = cond_active;
                cond_value[cond_depth] = value;
                cond_active = (uint8_t)(cond_active && value);
                cond_depth++;
                continue;
            }
            if (dir_len == 6u && str_eq_n(logical + dir_start, "ifndef", 6u)) {
                uint8_t value = 1u;
                skip_text_space(logical, line_end, &pos);
                if (pos < line_end && is_ident_start(logical[pos])) {
                    uint32_t name_start = pos;
                    pos++;
                    while (pos < line_end && is_ident_char(logical[pos])) {
                        pos++;
                    }
                    value = (uint8_t)!text_macro_active(macros, logical + name_start, pos - name_start);
                }
                if (cond_depth >= 16u) {
                    mya_free(macros);
                    return -1;
                }
                cond_parent_active[cond_depth] = cond_active;
                cond_value[cond_depth] = value;
                cond_active = (uint8_t)(cond_active && value);
                cond_depth++;
                continue;
            }
            if (dir_len == 4u && str_eq_n(logical + dir_start, "else", 4u)) {
                if (cond_depth == 0u) {
                    mya_free(macros);
                    return -1;
                }
                cond_active = (uint8_t)(cond_parent_active[cond_depth - 1u] && !cond_value[cond_depth - 1u]);
                continue;
            }
            if (dir_len == 5u && str_eq_n(logical + dir_start, "endif", 5u)) {
                if (cond_depth == 0u) {
                    mya_free(macros);
                    return -1;
                }
                cond_depth--;
                cond_active = cond_parent_active[cond_depth];
                continue;
            }
            if (!cond_active) {
                continue;
            }
            if (dir_len == 5u && str_eq_n(logical + dir_start, "undef", 5u)) {
                skip_text_space(logical, line_end, &pos);
                if (pos < line_end && is_ident_start(logical[pos])) {
                    uint32_t name_start = pos;
                    int idx;
                    pos++;
                    while (pos < line_end && is_ident_char(logical[pos])) {
                        pos++;
                    }
                    idx = text_macro_find(macros, logical + name_start, pos - name_start);
                    if (idx >= 0) {
                        macros->items[(uint32_t)idx].active = 0u;
                    }
                }
                continue;
            }
            if (dir_len != 6u || !str_eq_n(logical + dir_start, "define", 6u)) {
                continue;
            }
        }
        {
            text_macro_t macro;
            int macro_rc = text_parse_define_function_macro(logical, line_end, 0u, &macro);
            if (macro_rc == -2) {
                mya_free(macros);
                return -1;
            }
            if (macro_rc != 0) {
                macro_rc = text_parse_define_object_macro(logical, line_end, 0u, &macro);
                if (macro_rc == -2) {
                    mya_free(macros);
                    return -1;
                }
            }
            if (macro_rc == 0) {
                macro.active = 1u;
                if (text_macro_add_or_update(macros, &macro) != 0) {
                    mya_free(macros);
                    return -1;
                }
            }
        }
        pos = 1u;
        skip_text_space(logical, line_end, &pos);
        if (pos + 6u >= line_end || !str_eq_n(logical + pos, "define", 6u) ||
            (pos + 6u < line_end && is_ident_char(logical[pos + 6u]))) {
            continue;
        }
        pos += 6u;
        skip_text_space(logical, line_end, &pos);
        if (pos >= line_end || !is_ident_start(logical[pos])) {
            continue;
        }
        name_tok.ptr = logical + pos;
        name_tok.len = 1u;
        name_tok.kind = TK_IDENT;
        name_tok.num = 0;
        name_tok.unum = 0u;
        name_tok.str_data = NULL;
        name_tok.str_len = 0u;
        name_tok.kw = 0u;
        pos++;
        while (pos < line_end && is_ident_char(logical[pos])) {
            pos++;
            name_tok.len++;
        }
        if (pos < line_end && logical[pos] == '(') {
            continue;
        }
        if (parser_parse_const_text_u64(p, logical + pos, line_end - pos, &value) == 0) {
            if (parser_add_user_const(p, &name_tok, value) != 0) {
                mya_free(macros);
                return -1;
            }
            continue;
        }
        if (parser_parse_const_text_str(logical + pos, line_end - pos, &str_value, &str_len) == 0) {
            if (parser_add_user_const_str(p, &name_tok, str_value, str_len) != 0) {
                mya_free(macros);
                return -1;
            }
        }
    }
    mya_free(macros);
    return 0;
}

static void build_sibling_include_path(
    const char* source_path,
    const char* include_name,
    uint32_t include_name_len,
    char* out,
    uint32_t out_cap
) {
    uint32_t slash_pos = 0u;
    uint32_t out_pos = 0u;
    if (!out || out_cap == 0u) {
        return;
    }
    out[0] = '\0';
    if (!source_path || !include_name) {
        return;
    }
    for (uint32_t i = 0u; source_path[i]; i++) {
        if (source_path[i] == '/') {
            slash_pos = i + 1u;
        }
    }
    for (uint32_t i = 0u; i < slash_pos && out_pos + 1u < out_cap; i++) {
        out[out_pos++] = source_path[i];
    }
    for (uint32_t i = 0u; i < include_name_len && out_pos + 1u < out_cap; i++) {
        out[out_pos++] = include_name[i];
    }
    out[out_pos] = '\0';
}

static void build_prefixed_include_path(
    const char* prefix,
    const char* include_name,
    uint32_t include_name_len,
    char* out,
    uint32_t out_cap
) {
    uint32_t out_pos = 0u;
    if (!prefix || !include_name || !out || out_cap == 0u) {
        return;
    }
    while (prefix[out_pos] && out_pos + 1u < out_cap) {
        out[out_pos] = prefix[out_pos];
        out_pos++;
    }
    for (uint32_t i = 0u; i < include_name_len && out_pos + 1u < out_cap; i++) {
        out[out_pos++] = include_name[i];
    }
    out[out_pos] = '\0';
}

static void build_asset_basename_include_path(
    const char* include_name,
    uint32_t include_name_len,
    char* out,
    uint32_t out_cap
) {
    uint32_t base_start = 0u;
    if (!include_name || !out || out_cap == 0u) {
        return;
    }
    for (uint32_t i = 0u; i < include_name_len; i++) {
        if (include_name[i] == '/') {
            base_start = i + 1u;
        }
    }
    build_prefixed_include_path("/assets/", include_name + base_start, include_name_len - base_start, out, out_cap);
}

static int parser_load_typedef_enums(parser_t* p, const char* src, uint32_t len);

static uint8_t parser_include_seen(parser_t* p, const char* path) {
    if (!p || !path || !path[0]) {
        return 0u;
    }
    for (uint32_t i = 0u; i < p->include_seen_count; i++) {
        if (mya_streq(p->include_seen[i], path)) {
            return 1u;
        }
    }
    return 0u;
}

static int parser_remember_include(parser_t* p, const char* path) {
    uint32_t len = 0u;
    if (!p || !path || !path[0]) {
        return -1;
    }
    if (parser_include_seen(p, path)) {
        return 0;
    }
    if (p->include_seen_count >= MCC_MAX_INCLUDE_SEEN) {
        mya_putln("mcc: too many included headers");
        return -1;
    }
    while (path[len] && len + 1u < MCC_MAX_INCLUDE_PATH) {
        len++;
    }
    if (path[len] != '\0') {
        mya_putln("mcc: include path too long");
        return -1;
    }
    copy_text(p->include_seen[p->include_seen_count], MCC_MAX_INCLUDE_PATH, path, len);
    p->include_seen_count++;
    return 0;
}

static int parser_load_quoted_include_defines_depth(
    parser_t* p,
    const char* source_path,
    const char* src,
    uint32_t len,
    uint32_t depth
) {
    uint32_t i = 0u;
    if (depth > 8u) {
        return 0;
    }
    while (i < len) {
        uint32_t line_end;
        uint32_t pos = i;
        while (i < len && src[i] != '\n') {
            i++;
        }
        line_end = i;
        if (i < len && src[i] == '\n') {
            i++;
        }
        while (pos < line_end && (src[pos] == ' ' || src[pos] == '\t' || src[pos] == '\r')) {
            pos++;
        }
        if (pos >= line_end || src[pos] != '#') {
            continue;
        }
        pos++;
        skip_text_space(src, line_end, &pos);
        if (pos + 7u >= line_end || !str_eq_n(src + pos, "include", 7u) ||
            (pos + 7u < line_end && is_ident_char(src[pos + 7u]))) {
            continue;
        }
        pos += 7u;
        skip_text_space(src, line_end, &pos);
        if (pos >= line_end || (src[pos] != '"' && src[pos] != '<')) {
            continue;
        }
        {
            char opener = src[pos];
            char closer = opener == '"' ? '"' : '>';
            uint32_t name_start = pos;
            uint32_t name_len;
            char path[160];
            uint8_t* header = NULL;
            uint8_t* header_parse = NULL;
            uint32_t header_len = 0u;
            uint32_t header_parse_len = 0u;
            pos++;
            name_start = pos;
            while (pos < line_end && src[pos] != closer) {
                pos++;
            }
            if (pos >= line_end) {
                continue;
            }
            name_len = pos - name_start;
            if (name_len == 0u || name_len + 1u > sizeof(path)) {
                continue;
            }
            if (opener == '"') {
                build_sibling_include_path(source_path, src + name_start, name_len, path, sizeof(path));
                if (read_file_all_quiet(path, &header, &header_len) != 0) {
                    build_asset_basename_include_path(src + name_start, name_len, path, sizeof(path));
                    if (read_file_all_quiet(path, &header, &header_len) != 0) {
                        continue;
                    }
                }
            } else {
                build_prefixed_include_path("/assets/", src + name_start, name_len, path, sizeof(path));
                if (read_file_all_quiet(path, &header, &header_len) != 0) {
                    build_prefixed_include_path("/boot/", src + name_start, name_len, path, sizeof(path));
                    if (read_file_all_quiet(path, &header, &header_len) != 0) {
                        continue;
                    }
                }
            }
            if (parser_include_seen(p, path)) {
                mya_free(header);
                continue;
            }
            if (parser_remember_include(p, path) != 0) {
                mya_free(header);
                return -1;
            }
            if (parser_load_source_defines(p, (const char*)header, header_len) != 0) {
                mya_free(header);
                return -1;
            }
            if (preprocess_source_for_mcc((const char*)header, header_len, &header_parse, &header_parse_len) != 0) {
                mya_free(header);
                return -1;
            }
            if (parser_load_quoted_include_defines_depth(p, path, (const char*)header_parse, header_parse_len, depth + 1u) != 0 ||
                parser_load_typedef_enums(p, (const char*)header_parse, header_parse_len) != 0) {
                mya_free(header_parse);
                mya_free(header);
                return -1;
            }
            if (parser_load_source_defines(p, (const char*)header, header_len) != 0) {
                mya_free(header_parse);
                mya_free(header);
                return -1;
            }
            mya_free(header_parse);
            mya_free(header);
        }
    }
    return 0;
}

static int parser_load_quoted_include_defines(parser_t* p, const char* source_path, const char* src, uint32_t len) {
    return parser_load_quoted_include_defines_depth(p, source_path, src, len, 0u);
}

static int parser_load_typedef_enums(parser_t* p, const char* src, uint32_t len) {
    token_t* toks;
    token_vec_t tv;
    token_t* old_toks;
    uint32_t old_tok_count;
    uint32_t old_pos;
    uint32_t tok_cap;
    int rc = 0;

    tok_cap = token_capacity_for_source_len(len);
    toks = (token_t*)mya_calloc(tok_cap, sizeof(token_t));
    if (!toks) {
        mya_putln("mcc: out of memory (header tokens)");
        return -1;
    }
    tv.items = toks;
    tv.cap = tok_cap;
    tv.count = 0u;
    tv.str_arena = NULL;
    tv.str_arena_len = 0u;
    tv.str_arena_cap = 0u;
    if (tokenize_source(src, len, &tv) != 0) {
        mya_free(tv.str_arena);
        mya_free(toks);
        return -1;
    }

    old_toks = p->toks;
    old_tok_count = p->tok_count;
    old_pos = p->pos;
    p->toks = toks;
    p->tok_count = tv.count;
    p->pos = 0u;

    while (!parser_at_eof(p)) {
        if (token_is_ident_text(parser_peek(p), "typedef")) {
            if (p->pos + 1u < p->tok_count && token_is_ident_text(&p->toks[p->pos + 1u], "enum")) {
                if (parse_typedef_enum(p) != 0) {
                    rc = -1;
                    break;
                }
                continue;
            }
            if (p->pos + 1u < p->tok_count && token_is_ident_text(&p->toks[p->pos + 1u], "struct")) {
                if (p->pos + 4u < p->tok_count &&
                    p->toks[p->pos + 2u].kind == TK_IDENT &&
                    p->toks[p->pos + 3u].kind == TK_IDENT &&
                    token_is_punc(&p->toks[p->pos + 4u], ";")) {
                    if (parse_typedef_struct_forward(p) != 0) {
                        rc = -1;
                        break;
                    }
                } else if (parse_typedef_struct(p) != 0) {
                    rc = -1;
                    break;
                }
                continue;
            }
            {
                uint8_t looks_funcptr = 0u;
                for (uint32_t j = p->pos + 1u; j + 1u < p->tok_count && !token_is_punc(&p->toks[j], ";"); j++) {
                    if (token_is_punc(&p->toks[j], "(")) {
                        for (uint32_t k = j + 1u; k < p->tok_count && !token_is_punc(&p->toks[k], ";"); k++) {
                            if (token_is_punc(&p->toks[k], "*")) {
                                looks_funcptr = 1u;
                                break;
                            }
                        }
                        if (looks_funcptr) {
                            break;
                        }
                    }
                }
                if (looks_funcptr) {
                    if (parse_typedef_function_pointer(p) != 0) {
                        rc = -1;
                        break;
                    }
                    continue;
                }
            }
            {
                uint32_t save_pos = p->pos;
                if (parse_typedef_alias(p) == 0) {
                    continue;
                }
                p->pos = save_pos;
            }
        } else if (parser_peek(p)->kind == TK_KW && parser_peek(p)->kw == KW_EXTERN) {
            uint32_t save_pos = p->pos;
            if (parse_external_decl(p) == 0) {
                continue;
            }
            p->pos = save_pos + 1u;
        } else if (token_is_ident_text(parser_peek(p), "struct") &&
                   p->pos + 2u < p->tok_count &&
                   p->toks[p->pos + 1u].kind == TK_IDENT &&
                   token_is_punc(&p->toks[p->pos + 2u], "{")) {
            if (parse_struct_tag_definition(p) != 0) {
                rc = -1;
                break;
            }
            continue;
        } else if (parser_is_type_start(p)) {
            uint32_t save_pos = p->pos;
            uint32_t brace_pos = 0u;
            uint8_t looks_decl = 0u;
            uint8_t saw_initializer = 0u;
            uint8_t saw_brace = 0u;
            for (uint32_t j = p->pos; j < p->tok_count && p->toks[j].kind != TK_EOF; j++) {
                if (token_is_punc(&p->toks[j], "{")) {
                    brace_pos = j;
                    saw_brace = 1u;
                    break;
                }
                if (token_is_punc(&p->toks[j], "=")) {
                    saw_initializer = 1u;
                    break;
                }
                if (token_is_punc(&p->toks[j], ";")) {
                    looks_decl = 1u;
                    break;
                }
            }
            if (looks_decl && !saw_initializer && parse_external_decl(p) == 0) {
                continue;
            }
            if (saw_brace && parser_skip_brace_block_at(p, brace_pos) == 0) {
                continue;
            }
            p->pos = save_pos + 1u;
        } else if (token_is_ident_text(parser_peek(p), "struct") &&
                   p->pos + 2u < p->tok_count &&
                   p->toks[p->pos + 1u].kind == TK_IDENT &&
                   token_is_punc(&p->toks[p->pos + 2u], "{")) {
            if (parse_struct_tag_definition(p) != 0) {
                rc = -1;
                break;
            }
            continue;
        } else if (token_is_ident_text(parser_peek(p), "enum") &&
                   p->pos + 1u < p->tok_count &&
                   (token_is_punc(&p->toks[p->pos + 1u], "{") ||
                    (p->pos + 2u < p->tok_count && p->toks[p->pos + 1u].kind == TK_IDENT &&
                     token_is_punc(&p->toks[p->pos + 2u], "{")))) {
            if (parse_plain_enum(p) != 0) {
                rc = -1;
                break;
            }
            continue;
        }
        p->pos++;
    }

    p->toks = old_toks;
    p->tok_count = old_tok_count;
    p->pos = old_pos;
    mya_free(tv.str_arena);
    mya_free(toks);
    return rc;
}

static int parser_load_myaos_header_consts(parser_t* p) {
    uint8_t* syscall = NULL;
    uint32_t syscall_len = 0u;
    int rc = 0;

    if (read_file_all(MCC_MYAOS_SYSCALL_HEADER_PATH, &syscall, &syscall_len) != 0) {
        mya_putln("mcc: failed to load myaos syscall constants");
        return -1;
    }
    if (parser_load_source_defines(p, (const char*)syscall, syscall_len) != 0 ||
        parser_load_typedef_enums(p, (const char*)syscall, syscall_len) != 0) {
        rc = -1;
    }
    mya_free(syscall);
    return rc;
}

static int parse_program(
    parser_t* p,
    const char* source_path,
    const char* src,
    uint32_t src_len,
    const char* define_src,
    uint32_t define_src_len
) {
    const char* define_text = define_src ? define_src : src;
    uint32_t define_len = define_src ? define_src_len : src_len;
    uint32_t trace_top_bucket = 0xFFFFFFFFu;
    p->func_count = 0u;
    p->func_proto_count = 0u;
    p->global_count = 0u;
    p->bss_size = 0u;
    p->data_size = 0u;
    p->user_type_count = 0u;
    p->user_const_count = 0u;
    p->main_func_idx = -1;
    p->current_func_idx = -1;
    p->source_text = define_text;
    p->source_len = define_len;

    if (g_mcc_trace) {
        mya_putln("mcc: trace: parse header consts");
    }
    if (parser_load_myaos_header_consts(p) != 0) {
        return -1;
    }
    if (g_mcc_trace) {
        mya_putln("mcc: trace: parse includes");
    }
    if (parser_load_quoted_include_defines(p, source_path, define_text, define_len) != 0) {
        return -1;
    }
    if (g_mcc_trace) {
        mya_putln("mcc: trace: parse source defines");
    }
    if (parser_load_source_defines(p, define_text, define_len) != 0) {
        return -1;
    }

    if (g_mcc_trace) {
        mya_putln("mcc: trace: parse top-level");
        mya_puts("mcc: trace: tokens=");
        mya_put_u32(p->tok_count);
        mya_puts("\n");
    }
    while (!parser_at_eof(p)) {
        if (g_mcc_trace) {
            uint32_t bucket = p->pos / 8192u;
            if (bucket != trace_top_bucket) {
                trace_top_bucket = bucket;
                mya_puts("mcc: trace: top progress pos=");
                mya_put_u32(p->pos);
                mya_puts("\n");
            }
        }
        if (g_mcc_trace_verbose) {
            token_t* trace_tok = parser_peek(p);
            mya_puts("mcc: trace: top pos=");
            mya_put_u32(p->pos);
            mya_puts(" kind=");
            mya_put_u32((uint32_t)trace_tok->kind);
            mya_puts(" len=");
            mya_put_u32(trace_tok->len);
            mya_puts(" kw=");
            mya_put_u32((uint32_t)trace_tok->kw);
            mya_puts("\n");
        }
        if (token_is_ident_text(parser_peek(p), "typedef")) {
            if (p->pos + 1u < p->tok_count && token_is_ident_text(&p->toks[p->pos + 1u], "enum")) {
                if (parse_typedef_enum(p) != 0) {
                    return -1;
                }
                continue;
            }
            if (p->pos + 1u < p->tok_count && token_is_ident_text(&p->toks[p->pos + 1u], "struct")) {
                if (p->pos + 4u < p->tok_count &&
                    p->toks[p->pos + 2u].kind == TK_IDENT &&
                    p->toks[p->pos + 3u].kind == TK_IDENT &&
                    token_is_punc(&p->toks[p->pos + 4u], ";")) {
                    if (parse_typedef_struct_forward(p) != 0) {
                        return -1;
                    }
                } else if (parse_typedef_struct(p) != 0) {
                    return -1;
                }
                continue;
            }
            {
                uint8_t looks_funcptr = 0u;
                for (uint32_t j = p->pos + 1u; j + 1u < p->tok_count && !token_is_punc(&p->toks[j], ";"); j++) {
                    if (token_is_punc(&p->toks[j], "(")) {
                        for (uint32_t k = j + 1u; k < p->tok_count && !token_is_punc(&p->toks[k], ";"); k++) {
                            if (token_is_punc(&p->toks[k], "*")) {
                                looks_funcptr = 1u;
                                break;
                            }
                        }
                        if (looks_funcptr) {
                            break;
                        }
                    }
                }
                if (looks_funcptr) {
                    if (parse_typedef_function_pointer(p) != 0) {
                        return -1;
                    }
                    continue;
                }
            }
            if (parse_typedef_alias(p) != 0) {
                mya_putln("mcc: parser: unsupported typedef");
                return -1;
            }
            continue;
        }
        if (token_is_ident_text(parser_peek(p), "struct") &&
            p->pos + 2u < p->tok_count &&
            p->toks[p->pos + 1u].kind == TK_IDENT &&
            token_is_punc(&p->toks[p->pos + 2u], "{")) {
            if (parse_struct_tag_definition(p) != 0) {
                return -1;
            }
            continue;
        }
        if (token_is_ident_text(parser_peek(p), "enum") &&
            p->pos + 1u < p->tok_count &&
            (token_is_punc(&p->toks[p->pos + 1u], "{") ||
             (p->pos + 2u < p->tok_count && p->toks[p->pos + 1u].kind == TK_IDENT &&
              token_is_punc(&p->toks[p->pos + 2u], "{")))) {
            if (parse_plain_enum(p) != 0) {
                return -1;
            }
            continue;
        }
        if (token_is_ident_text(parser_peek(p), "MYAOS_KMOD_DECLARE")) {
            if (parse_kmod_declare(p) != 0) {
                return -1;
            }
            continue;
        }
        if (parse_external_decl(p) != 0) {
            return -1;
        }
    }
    return 0;
}

static int codegen_reserve(codegen_t* g, uint32_t extra) {
    uint32_t needed;
    uint32_t new_cap;
    uint8_t* new_code;

    if (!g || extra > MCC_MAX_CODE_SIZE || g->len > MCC_MAX_CODE_SIZE - extra) {
        return -1;
    }
    needed = g->len + extra;
    if (needed <= g->cap) {
        return 0;
    }

    new_cap = g->cap == 0u ? MCC_INITIAL_CODE_SIZE : g->cap;
    while (new_cap < needed) {
        if (new_cap > MCC_MAX_CODE_SIZE / 2u) {
            new_cap = MCC_MAX_CODE_SIZE;
        } else {
            new_cap *= 2u;
        }
        if (new_cap == 0u) {
            return -1;
        }
    }
    if (new_cap > MCC_MAX_CODE_SIZE || new_cap < needed) {
        return -1;
    }
    new_code = (uint8_t*)mya_malloc(new_cap);
    if (!new_code) {
        mya_putln("mcc: out of memory (code grow)");
        return -1;
    }
    for (uint32_t i = 0u; i < g->len; i++) {
        new_code[i] = g->code[i];
    }
    mya_free(g->code);
    g->code = new_code;
    g->cap = new_cap;
    return 0;
}

static int emit_u8(codegen_t* g, uint8_t b) {
    if (codegen_reserve(g, 1u) != 0) {
        return -1;
    }
    g->code[g->len++] = b;
    return 0;
}

static int emit_u32(codegen_t* g, uint32_t v) {
    if (codegen_reserve(g, 4u) != 0) {
        return -1;
    }
    g->code[g->len++] = (uint8_t)(v & 0xFFu);
    g->code[g->len++] = (uint8_t)((v >> 8) & 0xFFu);
    g->code[g->len++] = (uint8_t)((v >> 16) & 0xFFu);
    g->code[g->len++] = (uint8_t)((v >> 24) & 0xFFu);
    return 0;
}

static int emit_u64(codegen_t* g, uint64_t v) {
    if (codegen_reserve(g, 8u) != 0) {
        return -1;
    }
    for (uint32_t i = 0u; i < 8u; i++) {
        g->code[g->len++] = (uint8_t)((v >> (i * 8u)) & 0xFFu);
    }
    return 0;
}

static int write_i32_at(uint8_t* buf, uint32_t off, int32_t v) {
    buf[off + 0u] = (uint8_t)(v & 0xFF);
    buf[off + 1u] = (uint8_t)((v >> 8) & 0xFF);
    buf[off + 2u] = (uint8_t)((v >> 16) & 0xFF);
    buf[off + 3u] = (uint8_t)((v >> 24) & 0xFF);
    return 0;
}

static int add_string_lit(codegen_t* g, const uint8_t* data, uint32_t len) {
    if (g->string_count >= MCC_MAX_STRINGS) {
        return -1;
    }
    g->strings[g->string_count].data = data;
    g->strings[g->string_count].len = len;
    g->strings[g->string_count].owned = 0u;
    g->string_count++;
    return (int)(g->string_count - 1u);
}

static void free_owned_strings(codegen_t* g) {
    if (!g) {
        return;
    }
    for (uint32_t i = 0u; i < g->string_count; i++) {
        if (g->strings[i].owned) {
            mya_free((void*)g->strings[i].data);
            g->strings[i].data = NULL;
            g->strings[i].len = 0u;
            g->strings[i].owned = 0u;
        }
    }
}

static void free_codegen_state(codegen_t* g) {
    if (!g) {
        return;
    }
    free_owned_strings(g);
    mya_free(g->code);
    mya_free(g);
}

static int codegen_add_text_reloc(codegen_t* g, uint32_t offset, uint32_t type, int64_t addend, const char* symbol_name);

static int emit_mov_eax_imm(codegen_t* g, uint32_t imm) {
    return emit_u8(g, 0xB8) || emit_u32(g, imm);
}

static int emit_mov_rax_imm64(codegen_t* g, uint64_t imm) {
    return emit_u8(g, 0x48) || emit_u8(g, 0xB8) || emit_u64(g, imm);
}

static int emit_mov_ecx_imm(codegen_t* g, uint32_t imm) {
    return emit_u8(g, 0xB9) || emit_u32(g, imm);
}

static int emit_push_rax(codegen_t* g) { return emit_u8(g, 0x50); }
static int emit_push_rbx(codegen_t* g) { return emit_u8(g, 0x53); }
static int emit_push_rcx(codegen_t* g) { return emit_u8(g, 0x51); }
static int emit_push_rdx(codegen_t* g) { return emit_u8(g, 0x52); }
static int emit_push_imm0(codegen_t* g) { return emit_u8(g, 0x6A) || emit_u8(g, 0x00); }
static int emit_pop_rax(codegen_t* g) { return emit_u8(g, 0x58); }
static int emit_pop_rbx(codegen_t* g) { return emit_u8(g, 0x5B); }
static int emit_pop_rcx(codegen_t* g) { return emit_u8(g, 0x59); }
static int emit_pop_rdx(codegen_t* g) { return emit_u8(g, 0x5A); }
static int emit_pop_rsi(codegen_t* g) { return emit_u8(g, 0x5E); }
static int emit_pop_rdi(codegen_t* g) { return emit_u8(g, 0x5F); }

static int emit_add_rsp_imm(codegen_t* g, uint32_t imm) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x81) || emit_u8(g, 0xC4) || emit_u32(g, imm);
}

static int emit_sub_rsp_imm(codegen_t* g, uint32_t imm) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x81) || emit_u8(g, 0xEC) || emit_u32(g, imm);
}

static int emit_mov_ecx_eax(codegen_t* g) { return emit_u8(g, 0x89) || emit_u8(g, 0xC1); }
static int emit_mov_rcx_rax(codegen_t* g) { return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xC1); }
static int emit_mov_rax_rbx(codegen_t* g) { return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xD8); }
static int emit_mov_rax_rcx(codegen_t* g) { return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xC8); }
static int emit_mov_rax_rdx(codegen_t* g) { return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xD0); }
static int emit_mov_rax_rdi(codegen_t* g) { return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xF8); }
static int emit_mov_rdx_rax(codegen_t* g) { return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xC2); }
static int emit_mov_rbx_rax(codegen_t* g) { return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xC3); }
static int emit_mov_rsi_rax(codegen_t* g) { return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xC6); }
static int emit_xor_ebx_ebx(codegen_t* g) { return emit_u8(g, 0x31) || emit_u8(g, 0xDB); }
static int emit_xor_ecx_ecx(codegen_t* g) { return emit_u8(g, 0x31) || emit_u8(g, 0xC9); }
static int emit_xor_edx_edx(codegen_t* g) { return emit_u8(g, 0x31) || emit_u8(g, 0xD2); }
static int emit_xor_esi_esi(codegen_t* g) { return emit_u8(g, 0x31) || emit_u8(g, 0xF6); }
static int emit_xor_edi_edi(codegen_t* g) { return emit_u8(g, 0x31) || emit_u8(g, 0xFF); }
static int emit_test_eax_eax(codegen_t* g) { return emit_u8(g, 0x85) || emit_u8(g, 0xC0); }
static int emit_test_rax_rax(codegen_t* g) { return emit_u8(g, 0x48) || emit_u8(g, 0x85) || emit_u8(g, 0xC0); }
static int emit_cmp_rax_rcx(codegen_t* g) { return emit_u8(g, 0x48) || emit_u8(g, 0x39) || emit_u8(g, 0xC8); }
static int emit_cmp_eax_imm(codegen_t* g, uint32_t imm) { return emit_u8(g, 0x3D) || emit_u32(g, imm); }
static int emit_int80(codegen_t* g) { return emit_u8(g, 0xCD) || emit_u8(g, 0x80); }

static int emit_mov_eax_local(codegen_t* g, int32_t offset) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x8B) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)(-offset));
}

static int emit_mov_eax_rbp_disp(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x8B) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_movzx_eax_rbp_disp(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x0F) || emit_u8(g, 0xB6) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_movzx_eax_word_rbp_disp(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x0F) || emit_u8(g, 0xB7) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_movsx_rax_byte_rbp_disp(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x0F) || emit_u8(g, 0xBE) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_movsx_rax_word_rbp_disp(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x0F) || emit_u8(g, 0xBF) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_movsxd_rax_rbp_disp(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x63) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_mov_rax_rbp_disp(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x8B) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_mov_rbp_disp_imm8(codegen_t* g, int32_t disp, uint8_t imm) {
    return emit_u8(g, 0xC6) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp) || emit_u8(g, imm);
}

static int emit_mov_rbp_disp_imm16(codegen_t* g, int32_t disp, uint16_t imm) {
    return emit_u8(g, 0x66) || emit_u8(g, 0xC7) || emit_u8(g, 0x85) ||
           emit_u32(g, (uint32_t)disp) || emit_u8(g, (uint8_t)(imm & 0xFFu)) ||
           emit_u8(g, (uint8_t)((imm >> 8) & 0xFFu));
}

static int emit_mov_rbp_disp_imm32(codegen_t* g, int32_t disp, uint32_t imm) {
    return emit_u8(g, 0xC7) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp) || emit_u32(g, imm);
}

static int emit_mov_rbp_disp_rax(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_mov_rbp_disp_al(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x88) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_mov_rbp_disp_ax(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x66) || emit_u8(g, 0x89) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_mov_rbp_disp_eax(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x89) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_lea_rax_local(codegen_t* g, int32_t offset) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x8D) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)(-offset));
}

static int emit_lea_rax_rbp_disp(codegen_t* g, int32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x8D) || emit_u8(g, 0x85) || emit_u32(g, (uint32_t)disp);
}

static int emit_lea_rax_rax_disp(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x8D) || emit_u8(g, 0x80) || emit_u32(g, disp);
}

static int emit_mov_rax_mem_rax_rcx8(codegen_t* g) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x8B) || emit_u8(g, 0x04) || emit_u8(g, 0xC8);
}

static int emit_mov_rax_mem_rax_disp(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x8B) || emit_u8(g, 0x80) || emit_u32(g, disp);
}

static int emit_mov_eax_mem_rax_disp(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x8B) || emit_u8(g, 0x80) || emit_u32(g, disp);
}

static int emit_movzx_eax_mem_rax_disp(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x0F) || emit_u8(g, 0xB6) || emit_u8(g, 0x80) || emit_u32(g, disp);
}

static int emit_movzx_eax_word_mem_rax_disp(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x0F) || emit_u8(g, 0xB7) || emit_u8(g, 0x80) || emit_u32(g, disp);
}

static int emit_movsx_rax_byte_mem_rax_disp(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x0F) || emit_u8(g, 0xBE) || emit_u8(g, 0x80) || emit_u32(g, disp);
}

static int emit_movsx_rax_word_mem_rax_disp(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x0F) || emit_u8(g, 0xBF) || emit_u8(g, 0x80) || emit_u32(g, disp);
}

static int emit_movsxd_rax_mem_rax_disp(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x63) || emit_u8(g, 0x80) || emit_u32(g, disp);
}

static int emit_mov_mem_rax_rcx1_dl(codegen_t* g) {
    return emit_u8(g, 0x88) || emit_u8(g, 0x14) || emit_u8(g, 0x08);
}

static int emit_mov_mem_rax_rcx2_dx(codegen_t* g) {
    return emit_u8(g, 0x66) || emit_u8(g, 0x89) || emit_u8(g, 0x14) || emit_u8(g, 0x48);
}

static int emit_mov_mem_rax_rcx4_edx(codegen_t* g) {
    return emit_u8(g, 0x89) || emit_u8(g, 0x14) || emit_u8(g, 0x88);
}

static int emit_mov_mem_rax_rcx8_rdx(codegen_t* g) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0x14) || emit_u8(g, 0xC8);
}

static int emit_mov_mem_rax_disp_dl(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x88) || emit_u8(g, 0x90) || emit_u32(g, disp);
}

static int emit_mov_mem_rax_disp_dx(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x66) || emit_u8(g, 0x89) || emit_u8(g, 0x90) || emit_u32(g, disp);
}

static int emit_mov_mem_rax_disp_edx(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x89) || emit_u8(g, 0x90) || emit_u32(g, disp);
}

static int emit_mov_mem_rax_disp_rdx(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0x90) || emit_u32(g, disp);
}

static int emit_mov_mem_rcx_dl(codegen_t* g) {
    return emit_u8(g, 0x88) || emit_u8(g, 0x11);
}

static int emit_mov_mem_rcx_dx(codegen_t* g) {
    return emit_u8(g, 0x66) || emit_u8(g, 0x89) || emit_u8(g, 0x11);
}

static int emit_mov_mem_rcx_edx(codegen_t* g) {
    return emit_u8(g, 0x89) || emit_u8(g, 0x11);
}

static int emit_mov_mem_rcx_rdx(codegen_t* g) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0x11);
}

static int emit_store_rdx_to_mem_rax_sized(codegen_t* g, uint32_t size) {
    if (size == 1u) {
        return emit_mov_mem_rax_disp_dl(g, 0u);
    }
    if (size == 2u) {
        return emit_mov_mem_rax_disp_dx(g, 0u);
    }
    if (size == 4u) {
        return emit_mov_mem_rax_disp_edx(g, 0u);
    }
    if (size == 8u) {
        return emit_mov_mem_rax_disp_rdx(g, 0u);
    }
    return -1;
}

static int emit_store_rdx_to_mem_rcx_sized(codegen_t* g, uint32_t size) {
    if (size == 1u) {
        return emit_mov_mem_rcx_dl(g);
    }
    if (size == 2u) {
        return emit_mov_mem_rcx_dx(g);
    }
    if (size == 4u) {
        return emit_mov_mem_rcx_edx(g);
    }
    if (size == 8u) {
        return emit_mov_mem_rcx_rdx(g);
    }
    return -1;
}

static int emit_mov_dl_mem_rsi_disp(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x8A) || emit_u8(g, 0x96) || emit_u32(g, disp);
}

static int emit_mov_mem_rdi_disp_dl(codegen_t* g, uint32_t disp) {
    return emit_u8(g, 0x88) || emit_u8(g, 0x97) || emit_u32(g, disp);
}

static int emit_reloc_disp32(codegen_t* g, const char* symbol_name, uint32_t type, int64_t addend) {
    uint32_t disp_off = g->len;
    if (emit_u32(g, 0u) != 0) {
        return -1;
    }
    return codegen_add_text_reloc(g, disp_off, type, addend, symbol_name);
}

static int emit_lea_rax_global(codegen_t* g, uint32_t global_idx) {
    if (global_idx >= g->global_count) {
        return -1;
    }
    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x8D) != 0 || emit_u8(g, 0x05) != 0) {
        return -1;
    }
    return emit_reloc_disp32(g, g->globals[global_idx].name, ELF_RELOC_X86_64_PC32, -4);
}

static int emit_lea_rax_symbol(codegen_t* g, const char* symbol_name) {
    if (!symbol_name ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x8D) != 0 || emit_u8(g, 0x05) != 0) {
        return -1;
    }
    return emit_reloc_disp32(g, symbol_name, ELF_RELOC_X86_64_PC32, -4);
}

static int emit_lea_rax_function_placeholder(codegen_t* g, uint32_t func_index) {
    uint32_t patch_idx;
    uint32_t disp_off;
    uint32_t rip_next;

    if (func_index >= g->func_count || g->func_addr_patch_count >= MCC_MAX_FUNC_ADDR_PATCHES) {
        return -1;
    }
    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x8D) != 0 || emit_u8(g, 0x05) != 0) {
        return -1;
    }
    disp_off = g->len;
    if (emit_u32(g, 0u) != 0) {
        return -1;
    }
    rip_next = g->len;

    patch_idx = g->func_addr_patch_count++;
    g->func_addr_patches[patch_idx].disp_off = disp_off;
    g->func_addr_patches[patch_idx].rip_next = rip_next;
    g->func_addr_patches[patch_idx].func_index = func_index;
    return 0;
}

static int emit_mov_rax_global(codegen_t* g, uint32_t global_idx) {
    uint32_t size;
    if (global_idx >= g->global_count) {
        return -1;
    }
    size = g->globals[global_idx].size;
    if (size == 1u) {
        if (emit_u8(g, 0x0F) != 0 || emit_u8(g, 0xB6) != 0 || emit_u8(g, 0x05) != 0) {
            return -1;
        }
    } else if (size == 2u) {
        if (emit_u8(g, 0x0F) != 0 || emit_u8(g, 0xB7) != 0 || emit_u8(g, 0x05) != 0) {
            return -1;
        }
    } else if (size == 4u) {
        if (emit_u8(g, 0x8B) != 0 || emit_u8(g, 0x05) != 0) {
            return -1;
        }
    } else {
        if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x8B) != 0 || emit_u8(g, 0x05) != 0) {
            return -1;
        }
    }
    return emit_reloc_disp32(g, g->globals[global_idx].name, ELF_RELOC_X86_64_PC32, -4);
}

static int emit_mov_rax_global_signed(codegen_t* g, uint32_t global_idx) {
    uint32_t size;
    if (global_idx >= g->global_count) {
        return -1;
    }
    size = g->globals[global_idx].size;
    if (size == 1u) {
        if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x0F) != 0 || emit_u8(g, 0xBE) != 0 || emit_u8(g, 0x05) != 0) {
            return -1;
        }
    } else if (size == 2u) {
        if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x0F) != 0 || emit_u8(g, 0xBF) != 0 || emit_u8(g, 0x05) != 0) {
            return -1;
        }
    } else if (size == 4u) {
        if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x63) != 0 || emit_u8(g, 0x05) != 0) {
            return -1;
        }
    } else {
        return emit_mov_rax_global(g, global_idx);
    }
    return emit_reloc_disp32(g, g->globals[global_idx].name, ELF_RELOC_X86_64_PC32, -4);
}

static int emit_mov_global_rdx(codegen_t* g, uint32_t global_idx) {
    uint32_t size;
    if (global_idx >= g->global_count) {
        return -1;
    }
    size = g->globals[global_idx].size;
    if (size == 1u) {
        if (emit_u8(g, 0x88) != 0 || emit_u8(g, 0x15) != 0) {
            return -1;
        }
    } else if (size == 2u) {
        if (emit_u8(g, 0x66) != 0 || emit_u8(g, 0x89) != 0 || emit_u8(g, 0x15) != 0) {
            return -1;
        }
    } else if (size == 4u) {
        if (emit_u8(g, 0x89) != 0 || emit_u8(g, 0x15) != 0) {
            return -1;
        }
    } else {
        if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x89) != 0 || emit_u8(g, 0x15) != 0) {
            return -1;
        }
    }
    return emit_reloc_disp32(g, g->globals[global_idx].name, ELF_RELOC_X86_64_PC32, -4);
}

static int emit_imul_ecx_eax_imm(codegen_t* g, uint32_t imm) {
    return emit_u8(g, 0x69) || emit_u8(g, 0xC8) || emit_u32(g, imm);
}

static int emit_imul_rax_rax_imm(codegen_t* g, uint32_t imm) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x69) || emit_u8(g, 0xC0) || emit_u32(g, imm);
}

static int emit_add_rax_rcx(codegen_t* g) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x01) || emit_u8(g, 0xC8);
}

static int emit_sub_rax_rcx(codegen_t* g) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x29) || emit_u8(g, 0xC8);
}

static int emit_and_rax_rcx(codegen_t* g) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x21) || emit_u8(g, 0xC8);
}

static int emit_or_rax_rcx(codegen_t* g) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x09) || emit_u8(g, 0xC8);
}

static int emit_xor_rax_rcx(codegen_t* g) {
    return emit_u8(g, 0x48) || emit_u8(g, 0x31) || emit_u8(g, 0xC8);
}

static int emit_store_rax_to_local_sized(codegen_t* g, const local_t* local) {
    int32_t disp;
    uint32_t size;
    if (!local) {
        return -1;
    }
    disp = -local->offset;
    size = local->size;
    if (size == 1u) {
        return emit_mov_rbp_disp_al(g, disp);
    }
    if (size == 2u) {
        return emit_mov_rbp_disp_ax(g, disp);
    }
    if (size == 4u) {
        return emit_mov_rbp_disp_eax(g, disp);
    }
    if (size == 8u) {
        return emit_mov_rbp_disp_rax(g, disp);
    }
    return -1;
}

static int emit_mov_rax_from_argreg(codegen_t* g, uint32_t arg_index) {
    switch (arg_index) {
        case 0u:
            return emit_mov_rax_rdi(g);
        case 1u:
            return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xF0);
        case 2u:
            return emit_mov_rax_rdx(g);
        case 3u:
            return emit_mov_rax_rcx(g);
        case 4u:
            return emit_u8(g, 0x4C) || emit_u8(g, 0x89) || emit_u8(g, 0xC0);
        case 5u:
            return emit_u8(g, 0x4C) || emit_u8(g, 0x89) || emit_u8(g, 0xC8);
        default:
            return -1;
    }
}

static int emit_store_argreg_to_local_sized(codegen_t* g, const local_t* local, uint32_t arg_index) {
    if (emit_mov_rax_from_argreg(g, arg_index) != 0) {
        return -1;
    }
    return emit_store_rax_to_local_sized(g, local);
}

static int emit_mov_argreg_from_eax(codegen_t* g, uint32_t arg_index) {
    switch (arg_index) {
        case 0u: /* edi = eax */
            return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xC7);
        case 1u: /* esi = eax */
            return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xC6);
        case 2u: /* edx = eax */
            return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xC2);
        case 3u: /* ecx = eax */
            return emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xC1);
        case 4u: /* r8d = eax */
            return emit_u8(g, 0x49) || emit_u8(g, 0x89) || emit_u8(g, 0xC0);
        case 5u: /* r9d = eax */
            return emit_u8(g, 0x49) || emit_u8(g, 0x89) || emit_u8(g, 0xC1);
        default:
            return -1;
    }
}

static int emit_jmp_placeholder(codegen_t* g, uint32_t* out_disp_off, uint32_t* out_rip_next) {
    if (emit_u8(g, 0xE9) != 0) {
        return -1;
    }
    *out_disp_off = g->len;
    if (emit_u32(g, 0u) != 0) {
        return -1;
    }
    *out_rip_next = g->len;
    return 0;
}

static int emit_je_placeholder(codegen_t* g, uint32_t* out_disp_off, uint32_t* out_rip_next) {
    if (emit_u8(g, 0x0F) != 0 || emit_u8(g, 0x84) != 0) {
        return -1;
    }
    *out_disp_off = g->len;
    if (emit_u32(g, 0u) != 0) {
        return -1;
    }
    *out_rip_next = g->len;
    return 0;
}

static int emit_jne_placeholder(codegen_t* g, uint32_t* out_disp_off, uint32_t* out_rip_next) {
    if (emit_u8(g, 0x0F) != 0 || emit_u8(g, 0x85) != 0) {
        return -1;
    }
    *out_disp_off = g->len;
    if (emit_u32(g, 0u) != 0) {
        return -1;
    }
    *out_rip_next = g->len;
    return 0;
}

static int emit_jb_placeholder(codegen_t* g, uint32_t* out_disp_off, uint32_t* out_rip_next) {
    if (emit_u8(g, 0x0F) != 0 || emit_u8(g, 0x82) != 0) {
        return -1;
    }
    *out_disp_off = g->len;
    if (emit_u32(g, 0u) != 0) {
        return -1;
    }
    *out_rip_next = g->len;
    return 0;
}

static int emit_ja_placeholder(codegen_t* g, uint32_t* out_disp_off, uint32_t* out_rip_next) {
    if (emit_u8(g, 0x0F) != 0 || emit_u8(g, 0x87) != 0) {
        return -1;
    }
    *out_disp_off = g->len;
    if (emit_u32(g, 0u) != 0) {
        return -1;
    }
    *out_rip_next = g->len;
    return 0;
}

static int emit_jg_placeholder(codegen_t* g, uint32_t* out_disp_off, uint32_t* out_rip_next) {
    if (emit_u8(g, 0x0F) != 0 || emit_u8(g, 0x8F) != 0) {
        return -1;
    }
    *out_disp_off = g->len;
    if (emit_u32(g, 0u) != 0) {
        return -1;
    }
    *out_rip_next = g->len;
    return 0;
}

static int emit_call_placeholder(codegen_t* g, uint32_t* out_disp_off, uint32_t* out_rip_next) {
    if (emit_u8(g, 0xE8) != 0) {
        return -1;
    }
    *out_disp_off = g->len;
    if (emit_u32(g, 0u) != 0) {
        return -1;
    }
    *out_rip_next = g->len;
    return 0;
}

static int emit_mov_r11_rax(codegen_t* g) {
    return emit_u8(g, 0x49) || emit_u8(g, 0x89) || emit_u8(g, 0xC3);
}

static int emit_call_r11(codegen_t* g) {
    return emit_u8(g, 0x41) || emit_u8(g, 0xFF) || emit_u8(g, 0xD3);
}

static int patch_rel32(codegen_t* g, uint32_t disp_off, uint32_t rip_next, uint32_t target) {
    int64_t disp = (int64_t)target - (int64_t)rip_next;
    if (disp < -2147483648LL || disp > 2147483647LL) {
        return -1;
    }
    return write_i32_at(g->code, disp_off, (int32_t)disp);
}

static int emit_setcc(codegen_t* g, uint8_t cc_opcode) {
    return emit_u8(g, 0x0F) || emit_u8(g, cc_opcode) || emit_u8(g, 0xC0) || emit_u8(g, 0x0F) || emit_u8(g, 0xB6) || emit_u8(g, 0xC0);
}

static int emit_lea_rbx_rip_string(codegen_t* g, uint32_t str_idx) {
    if (g->str_patch_count >= MCC_MAX_PATCHES) {
        return -1;
    }
    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x8D) != 0 || emit_u8(g, 0x1D) != 0) {
        return -1;
    }
    g->str_patches[g->str_patch_count].disp_off = g->len;
    if (emit_u32(g, 0u) != 0) {
        return -1;
    }
    g->str_patches[g->str_patch_count].rip_next = g->len;
    g->str_patches[g->str_patch_count].string_index = str_idx;
    g->str_patch_count++;
    return 0;
}

static int emit_console_write_string(codegen_t* g, uint32_t str_idx, uint32_t len) {
    if (emit_mov_eax_imm(g, SYSCALL_CONSOLE_WRITE) != 0) {
        return -1;
    }
    if (emit_lea_rbx_rip_string(g, str_idx) != 0) {
        return -1;
    }
    if (emit_mov_ecx_imm(g, len) != 0) {
        return -1;
    }
    if (emit_xor_edx_edx(g) != 0 || emit_xor_esi_esi(g) != 0 || emit_xor_edi_edi(g) != 0) {
        return -1;
    }
    return emit_int80(g);
}

static int emit_string_ptr_to_rax(codegen_t* g, uint32_t str_idx) {
    return emit_lea_rbx_rip_string(g, str_idx) || emit_mov_rax_rbx(g);
}

static int emit_console_write_newline(codegen_t* g) {
    int idx = add_string_lit(g, (const uint8_t*)"\n", 1u);
    if (idx < 0) {
        return -1;
    }
    return emit_console_write_string(g, (uint32_t)idx, 1u);
}

static int emit_console_write_cstr_from_rax(codegen_t* g) {
    uint32_t loop_off;
    uint32_t done_off;
    uint32_t done_next;
    uint32_t jmp_back_off;
    uint32_t jmp_back_next;
    uint32_t after_off;

    if (emit_mov_rbx_rax(g) != 0 || emit_xor_ecx_ecx(g) != 0) {
        return -1;
    }

    loop_off = g->len;
    if (emit_u8(g, 0x80) != 0 || emit_u8(g, 0x3C) != 0 || emit_u8(g, 0x0B) != 0 ||
        emit_u8(g, 0x00) != 0 ||
        emit_je_placeholder(g, &done_off, &done_next) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xC1) != 0 ||
        emit_jmp_placeholder(g, &jmp_back_off, &jmp_back_next) != 0) {
        return -1;
    }
    if (patch_rel32(g, jmp_back_off, jmp_back_next, loop_off) != 0) {
        return -1;
    }

    after_off = g->len;
    if (patch_rel32(g, done_off, done_next, after_off) != 0) {
        return -1;
    }
    if (emit_mov_eax_imm(g, SYSCALL_CONSOLE_WRITE) != 0 ||
        emit_xor_edx_edx(g) != 0 || emit_xor_esi_esi(g) != 0 || emit_xor_edi_edi(g) != 0) {
        return -1;
    }
    return emit_int80(g);
}

static int emit_strlen_from_rax(codegen_t* g) {
    uint32_t loop_off;
    uint32_t done_off;
    uint32_t done_next;
    uint32_t jmp_back_off;
    uint32_t jmp_back_next;
    uint32_t after_off;

    if (emit_mov_rbx_rax(g) != 0 || emit_xor_ecx_ecx(g) != 0) {
        return -1;
    }

    loop_off = g->len;
    if (emit_u8(g, 0x80) != 0 || emit_u8(g, 0x3C) != 0 || emit_u8(g, 0x0B) != 0 ||
        emit_u8(g, 0x00) != 0 ||
        emit_je_placeholder(g, &done_off, &done_next) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xC1) != 0 ||
        emit_jmp_placeholder(g, &jmp_back_off, &jmp_back_next) != 0) {
        return -1;
    }
    if (patch_rel32(g, jmp_back_off, jmp_back_next, loop_off) != 0) {
        return -1;
    }

    after_off = g->len;
    if (patch_rel32(g, done_off, done_next, after_off) != 0) {
        return -1;
    }
    return emit_mov_rax_rcx(g);
}

static int emit_console_write_u32_from_eax(codegen_t* g) {
    uint32_t zero_jne_off;
    uint32_t zero_jne_next;
    uint32_t after_zero_off;
    uint32_t after_zero_next;
    uint32_t loop_off;
    uint32_t loop_jne_off;
    uint32_t loop_jne_next;
    uint32_t after_off;

    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xEC) != 0 || emit_u8(g, 0x20) != 0) {
        return -1;
    }
    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x8D) != 0 || emit_u8(g, 0x74) != 0 ||
        emit_u8(g, 0x24) != 0 || emit_u8(g, 0x20) != 0) {
        return -1;
    }
    if (emit_mov_ecx_imm(g, 10u) != 0 || emit_test_eax_eax(g) != 0 ||
        emit_jne_placeholder(g, &zero_jne_off, &zero_jne_next) != 0) {
        return -1;
    }
    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xCE) != 0 ||
        emit_u8(g, 0xC6) != 0 || emit_u8(g, 0x06) != 0 || emit_u8(g, '0') != 0 ||
        emit_jmp_placeholder(g, &after_zero_off, &after_zero_next) != 0) {
        return -1;
    }

    loop_off = g->len;
    if (patch_rel32(g, zero_jne_off, zero_jne_next, loop_off) != 0) {
        return -1;
    }
    if (emit_xor_edx_edx(g) != 0 ||
        emit_u8(g, 0xF7) != 0 || emit_u8(g, 0xF1) != 0 ||
        emit_u8(g, 0x80) != 0 || emit_u8(g, 0xC2) != 0 || emit_u8(g, '0') != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xCE) != 0 ||
        emit_u8(g, 0x88) != 0 || emit_u8(g, 0x16) != 0 ||
        emit_test_eax_eax(g) != 0 ||
        emit_jne_placeholder(g, &loop_jne_off, &loop_jne_next) != 0) {
        return -1;
    }
    if (patch_rel32(g, loop_jne_off, loop_jne_next, loop_off) != 0) {
        return -1;
    }

    after_off = g->len;
    if (patch_rel32(g, after_zero_off, after_zero_next, after_off) != 0) {
        return -1;
    }
    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x89) != 0 || emit_u8(g, 0xF3) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x8D) != 0 || emit_u8(g, 0x4C) != 0 ||
        emit_u8(g, 0x24) != 0 || emit_u8(g, 0x20) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x29) != 0 || emit_u8(g, 0xF1) != 0 ||
        emit_mov_eax_imm(g, SYSCALL_CONSOLE_WRITE) != 0 ||
        emit_xor_edx_edx(g) != 0 || emit_xor_esi_esi(g) != 0 || emit_xor_edi_edi(g) != 0 ||
        emit_int80(g) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC4) != 0 || emit_u8(g, 0x20) != 0) {
        return -1;
    }
    return 0;
}

static int emit_console_write_u64_from_rax(codegen_t* g) {
    uint32_t zero_jne_off;
    uint32_t zero_jne_next;
    uint32_t after_zero_off;
    uint32_t after_zero_next;
    uint32_t loop_off;
    uint32_t loop_jne_off;
    uint32_t loop_jne_next;
    uint32_t after_off;

    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xEC) != 0 || emit_u8(g, 0x20) != 0) {
        return -1;
    }
    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x8D) != 0 || emit_u8(g, 0x74) != 0 ||
        emit_u8(g, 0x24) != 0 || emit_u8(g, 0x20) != 0) {
        return -1;
    }
    if (emit_mov_ecx_imm(g, 10u) != 0 || emit_test_rax_rax(g) != 0 ||
        emit_jne_placeholder(g, &zero_jne_off, &zero_jne_next) != 0) {
        return -1;
    }
    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xCE) != 0 ||
        emit_u8(g, 0xC6) != 0 || emit_u8(g, 0x06) != 0 || emit_u8(g, '0') != 0 ||
        emit_jmp_placeholder(g, &after_zero_off, &after_zero_next) != 0) {
        return -1;
    }

    loop_off = g->len;
    if (patch_rel32(g, zero_jne_off, zero_jne_next, loop_off) != 0) {
        return -1;
    }
    if (emit_xor_edx_edx(g) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0xF7) != 0 || emit_u8(g, 0xF1) != 0 ||
        emit_u8(g, 0x80) != 0 || emit_u8(g, 0xC2) != 0 || emit_u8(g, '0') != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xCE) != 0 ||
        emit_u8(g, 0x88) != 0 || emit_u8(g, 0x16) != 0 ||
        emit_test_rax_rax(g) != 0 ||
        emit_jne_placeholder(g, &loop_jne_off, &loop_jne_next) != 0) {
        return -1;
    }
    if (patch_rel32(g, loop_jne_off, loop_jne_next, loop_off) != 0) {
        return -1;
    }

    after_off = g->len;
    if (patch_rel32(g, after_zero_off, after_zero_next, after_off) != 0) {
        return -1;
    }
    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x89) != 0 || emit_u8(g, 0xF3) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x8D) != 0 || emit_u8(g, 0x4C) != 0 ||
        emit_u8(g, 0x24) != 0 || emit_u8(g, 0x20) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x29) != 0 || emit_u8(g, 0xF1) != 0 ||
        emit_mov_eax_imm(g, SYSCALL_CONSOLE_WRITE) != 0 ||
        emit_xor_edx_edx(g) != 0 || emit_xor_esi_esi(g) != 0 || emit_xor_edi_edi(g) != 0 ||
        emit_int80(g) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC4) != 0 || emit_u8(g, 0x20) != 0) {
        return -1;
    }
    return 0;
}

static int emit_u32_to_dec_from_eax_rbx_rcx(codegen_t* g) {
    uint32_t nonzero_size_off;
    uint32_t nonzero_size_next;
    uint32_t zero_done_off;
    uint32_t zero_done_next;
    uint32_t digit_loop_off;
    uint32_t digit_loop_jb_off;
    uint32_t digit_loop_jb_next;
    uint32_t digits_done_off;
    uint32_t digits_done_next;
    uint32_t copy_loop_off;
    uint32_t copy_empty_off;
    uint32_t copy_empty_next;
    uint32_t copy_full_off;
    uint32_t copy_full_next;
    uint32_t copy_allowed_off;
    uint32_t copy_allowed_next;
    uint32_t copy_loop_back_off;
    uint32_t copy_loop_back_next;
    uint32_t done_label;

    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x85) != 0 || emit_u8(g, 0xC9) != 0 ||
        emit_jne_placeholder(g, &nonzero_size_off, &nonzero_size_next) != 0 ||
        emit_u8(g, 0x31) != 0 || emit_u8(g, 0xC0) != 0 ||
        emit_jmp_placeholder(g, &zero_done_off, &zero_done_next) != 0) {
        return -1;
    }
    done_label = g->len;
    if (patch_rel32(g, nonzero_size_off, nonzero_size_next, done_label) != 0) {
        return -1;
    }

    if (emit_sub_rsp_imm(g, 16u) != 0 ||
        emit_u8(g, 0x49) != 0 || emit_u8(g, 0x89) != 0 || emit_u8(g, 0xC9) != 0 ||
        emit_u8(g, 0x45) != 0 || emit_u8(g, 0x31) != 0 || emit_u8(g, 0xC0) != 0 ||
        emit_mov_ecx_imm(g, 10u)) {
        return -1;
    }

    digit_loop_off = g->len;
    if (emit_xor_edx_edx(g) != 0 ||
        emit_u8(g, 0xF7) != 0 || emit_u8(g, 0xF1) != 0 ||
        emit_u8(g, 0x80) != 0 || emit_u8(g, 0xC2) != 0 || emit_u8(g, '0') != 0 ||
        emit_u8(g, 0x42) != 0 || emit_u8(g, 0x88) != 0 || emit_u8(g, 0x14) != 0 || emit_u8(g, 0x04) != 0 ||
        emit_u8(g, 0x49) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xC0) != 0 ||
        emit_test_eax_eax(g) != 0 ||
        emit_je_placeholder(g, &digits_done_off, &digits_done_next) != 0 ||
        emit_u8(g, 0x49) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xF8) != 0 || emit_u8(g, 16u) != 0 ||
        emit_jb_placeholder(g, &digit_loop_jb_off, &digit_loop_jb_next) != 0) {
        return -1;
    }
    if (patch_rel32(g, digit_loop_jb_off, digit_loop_jb_next, digit_loop_off) != 0) {
        return -1;
    }

    {
        uint32_t copy_start = g->len;
        if (patch_rel32(g, digits_done_off, digits_done_next, copy_start) != 0 ||
            emit_u8(g, 0x45) != 0 || emit_u8(g, 0x31) != 0 || emit_u8(g, 0xD2) != 0) {
            return -1;
        }
    }

    copy_loop_off = g->len;
    if (emit_u8(g, 0x4D) != 0 || emit_u8(g, 0x85) != 0 || emit_u8(g, 0xC0) != 0 ||
        emit_je_placeholder(g, &copy_empty_off, &copy_empty_next) != 0 ||
        emit_u8(g, 0x4D) != 0 || emit_u8(g, 0x8D) != 0 || emit_u8(g, 0x5A) != 0 || emit_u8(g, 0x01) != 0 ||
        emit_u8(g, 0x4D) != 0 || emit_u8(g, 0x39) != 0 || emit_u8(g, 0xD9) != 0 ||
        emit_ja_placeholder(g, &copy_allowed_off, &copy_allowed_next) != 0 ||
        emit_jmp_placeholder(g, &copy_full_off, &copy_full_next) != 0) {
        return -1;
    }

    {
        uint32_t copy_allowed_label = g->len;
        if (patch_rel32(g, copy_allowed_off, copy_allowed_next, copy_allowed_label) != 0 ||
            emit_u8(g, 0x49) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xC8) != 0 ||
            emit_u8(g, 0x42) != 0 || emit_u8(g, 0x8A) != 0 || emit_u8(g, 0x14) != 0 || emit_u8(g, 0x04) != 0 ||
            emit_u8(g, 0x42) != 0 || emit_u8(g, 0x88) != 0 || emit_u8(g, 0x14) != 0 || emit_u8(g, 0x13) != 0 ||
            emit_u8(g, 0x49) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xC2) != 0 ||
            emit_jmp_placeholder(g, &copy_loop_back_off, &copy_loop_back_next) != 0) {
            return -1;
        }
    }
    if (patch_rel32(g, copy_loop_back_off, copy_loop_back_next, copy_loop_off) != 0) {
        return -1;
    }

    done_label = g->len;
    if (patch_rel32(g, copy_empty_off, copy_empty_next, done_label) != 0 ||
        patch_rel32(g, copy_full_off, copy_full_next, done_label) != 0 ||
        emit_u8(g, 0x42) != 0 || emit_u8(g, 0xC6) != 0 || emit_u8(g, 0x04) != 0 || emit_u8(g, 0x13) != 0 ||
        emit_u8(g, 0x00) != 0 ||
        emit_add_rsp_imm(g, 16u) != 0 ||
        emit_u8(g, 0x31) != 0 || emit_u8(g, 0xC0) != 0) {
        return -1;
    }
    done_label = g->len;
    return patch_rel32(g, zero_done_off, zero_done_next, done_label);
}

static int emit_strto_u64_from_rbx_to_rsi(codegen_t* g) {
    uint32_t fail1_off;
    uint32_t fail1_next;
    uint32_t fail2_off;
    uint32_t fail2_next;
    uint32_t fail3_off;
    uint32_t fail3_next;
    uint32_t fail4_off;
    uint32_t fail4_next;
    uint32_t fail5_off;
    uint32_t fail5_next;
    uint32_t success_off;
    uint32_t success_next;
    uint32_t back_off;
    uint32_t back_next;
    uint32_t success_done_off;
    uint32_t success_done_next;
    uint32_t loop_off;
    uint32_t fail_label;
    uint32_t done_label;

    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x85) != 0 || emit_u8(g, 0xDB) != 0 ||
        emit_je_placeholder(g, &fail1_off, &fail1_next) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x85) != 0 || emit_u8(g, 0xF6) != 0 ||
        emit_je_placeholder(g, &fail2_off, &fail2_next) != 0 ||
        emit_u8(g, 0x80) != 0 || emit_u8(g, 0x3B) != 0 || emit_u8(g, 0x00) != 0 ||
        emit_je_placeholder(g, &fail3_off, &fail3_next) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x31) != 0 || emit_u8(g, 0xC0) != 0) {
        return -1;
    }

    loop_off = g->len;
    if (emit_u8(g, 0x0F) != 0 || emit_u8(g, 0xB6) != 0 || emit_u8(g, 0x0B) != 0 ||
        emit_u8(g, 0x80) != 0 || emit_u8(g, 0xF9) != 0 || emit_u8(g, 0x00) != 0 ||
        emit_je_placeholder(g, &success_off, &success_next) != 0 ||
        emit_u8(g, 0x80) != 0 || emit_u8(g, 0xF9) != 0 || emit_u8(g, '0') != 0 ||
        emit_jb_placeholder(g, &fail4_off, &fail4_next) != 0 ||
        emit_u8(g, 0x80) != 0 || emit_u8(g, 0xF9) != 0 || emit_u8(g, '9') != 0 ||
        emit_ja_placeholder(g, &fail5_off, &fail5_next) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x6B) != 0 || emit_u8(g, 0xC0) != 0 || emit_u8(g, 10u) != 0 ||
        emit_u8(g, 0x83) != 0 || emit_u8(g, 0xE9) != 0 || emit_u8(g, '0') != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x01) != 0 || emit_u8(g, 0xC8) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xC3) != 0 ||
        emit_jmp_placeholder(g, &back_off, &back_next) != 0) {
        return -1;
    }
    if (patch_rel32(g, back_off, back_next, loop_off) != 0) {
        return -1;
    }

    {
        uint32_t success_label = g->len;
        if (patch_rel32(g, success_off, success_next, success_label) != 0 ||
            emit_u8(g, 0x48) != 0 || emit_u8(g, 0x89) != 0 || emit_u8(g, 0x06) != 0 ||
            emit_u8(g, 0x31) != 0 || emit_u8(g, 0xC0) != 0 ||
            emit_jmp_placeholder(g, &success_done_off, &success_done_next) != 0) {
            return -1;
        }
    }

    fail_label = g->len;
    if (patch_rel32(g, fail1_off, fail1_next, fail_label) != 0 ||
        patch_rel32(g, fail2_off, fail2_next, fail_label) != 0 ||
        patch_rel32(g, fail3_off, fail3_next, fail_label) != 0 ||
        patch_rel32(g, fail4_off, fail4_next, fail_label) != 0 ||
        patch_rel32(g, fail5_off, fail5_next, fail_label) != 0 ||
        emit_mov_eax_imm(g, 0xFFFFFFFFu) != 0) {
        return -1;
    }
    done_label = g->len;
    return patch_rel32(g, success_done_off, success_done_next, done_label);
}

static int emit_streq_from_rsi_rbx(codegen_t* g) {
    uint32_t null_a_off;
    uint32_t null_a_next;
    uint32_t null_b_off;
    uint32_t null_b_next;
    uint32_t diff_off;
    uint32_t diff_next;
    uint32_t same_end_off;
    uint32_t same_end_next;
    uint32_t back_off;
    uint32_t back_next;
    uint32_t done_off;
    uint32_t done_next;
    uint32_t loop_off;
    uint32_t true_label;
    uint32_t false_label;
    uint32_t done_label;

    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x85) != 0 || emit_u8(g, 0xF6) != 0 ||
        emit_je_placeholder(g, &null_a_off, &null_a_next) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x85) != 0 || emit_u8(g, 0xDB) != 0 ||
        emit_je_placeholder(g, &null_b_off, &null_b_next) != 0) {
        return -1;
    }

    loop_off = g->len;
    if (emit_u8(g, 0x0F) != 0 || emit_u8(g, 0xB6) != 0 || emit_u8(g, 0x0E) != 0 ||
        emit_u8(g, 0x0F) != 0 || emit_u8(g, 0xB6) != 0 || emit_u8(g, 0x13) != 0 ||
        emit_u8(g, 0x38) != 0 || emit_u8(g, 0xD1) != 0 ||
        emit_jne_placeholder(g, &diff_off, &diff_next) != 0 ||
        emit_u8(g, 0x84) != 0 || emit_u8(g, 0xC9) != 0 ||
        emit_je_placeholder(g, &same_end_off, &same_end_next) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xC6) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xC3) != 0 ||
        emit_jmp_placeholder(g, &back_off, &back_next) != 0) {
        return -1;
    }
    if (patch_rel32(g, back_off, back_next, loop_off) != 0) {
        return -1;
    }

    true_label = g->len;
    if (patch_rel32(g, same_end_off, same_end_next, true_label) != 0 ||
        emit_mov_eax_imm(g, 1u) != 0 ||
        emit_jmp_placeholder(g, &done_off, &done_next) != 0) {
        return -1;
    }

    false_label = g->len;
    if (patch_rel32(g, null_a_off, null_a_next, false_label) != 0 ||
        patch_rel32(g, null_b_off, null_b_next, false_label) != 0 ||
        patch_rel32(g, diff_off, diff_next, false_label) != 0 ||
        emit_u8(g, 0x31) != 0 || emit_u8(g, 0xC0) != 0) {
        return -1;
    }

    done_label = g->len;
    return patch_rel32(g, done_off, done_next, done_label);
}

static int emit_starts_with_from_rsi_rbx(codegen_t* g) {
    uint32_t null_text_off;
    uint32_t null_text_next;
    uint32_t null_prefix_off;
    uint32_t null_prefix_next;
    uint32_t prefix_done_off;
    uint32_t prefix_done_next;
    uint32_t diff_off;
    uint32_t diff_next;
    uint32_t back_off;
    uint32_t back_next;
    uint32_t done_off;
    uint32_t done_next;
    uint32_t loop_off;
    uint32_t true_label;
    uint32_t false_label;
    uint32_t done_label;

    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x85) != 0 || emit_u8(g, 0xF6) != 0 ||
        emit_je_placeholder(g, &null_text_off, &null_text_next) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x85) != 0 || emit_u8(g, 0xDB) != 0 ||
        emit_je_placeholder(g, &null_prefix_off, &null_prefix_next) != 0) {
        return -1;
    }

    loop_off = g->len;
    if (emit_u8(g, 0x0F) != 0 || emit_u8(g, 0xB6) != 0 || emit_u8(g, 0x0B) != 0 ||
        emit_u8(g, 0x84) != 0 || emit_u8(g, 0xC9) != 0 ||
        emit_je_placeholder(g, &prefix_done_off, &prefix_done_next) != 0 ||
        emit_u8(g, 0x0F) != 0 || emit_u8(g, 0xB6) != 0 || emit_u8(g, 0x16) != 0 ||
        emit_u8(g, 0x38) != 0 || emit_u8(g, 0xCA) != 0 ||
        emit_jne_placeholder(g, &diff_off, &diff_next) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xC6) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0xFF) != 0 || emit_u8(g, 0xC3) != 0 ||
        emit_jmp_placeholder(g, &back_off, &back_next) != 0) {
        return -1;
    }
    if (patch_rel32(g, back_off, back_next, loop_off) != 0) {
        return -1;
    }

    true_label = g->len;
    if (patch_rel32(g, prefix_done_off, prefix_done_next, true_label) != 0 ||
        emit_mov_eax_imm(g, 1u) != 0 ||
        emit_jmp_placeholder(g, &done_off, &done_next) != 0) {
        return -1;
    }

    false_label = g->len;
    if (patch_rel32(g, null_text_off, null_text_next, false_label) != 0 ||
        patch_rel32(g, null_prefix_off, null_prefix_next, false_label) != 0 ||
        patch_rel32(g, diff_off, diff_next, false_label) != 0 ||
        emit_u8(g, 0x31) != 0 || emit_u8(g, 0xC0) != 0) {
        return -1;
    }

    done_label = g->len;
    return patch_rel32(g, done_off, done_next, done_label);
}

static int gen_expr(codegen_t* g, node_t* n);
static int gen_stmt(codegen_t* g, node_t* n);

static int codegen_push_loop(codegen_t* g, uint32_t continue_target, uint32_t* out_depth) {
    if (g->loop_depth >= MCC_MAX_LOOPS) {
        mya_putln("mcc: too many nested loops");
        return -1;
    }
    *out_depth = g->loop_depth;
    g->loop_stack[g->loop_depth].continue_target = continue_target;
    g->loop_depth++;
    return 0;
}

static int codegen_update_loop_continue_target(codegen_t* g, uint32_t depth, uint32_t continue_target) {
    if (depth >= g->loop_depth) {
        return -1;
    }
    g->loop_stack[depth].continue_target = continue_target;
    return 0;
}

static int codegen_pop_loop(codegen_t* g, uint32_t depth) {
    if (g->loop_depth == 0u || depth + 1u != g->loop_depth) {
        return -1;
    }
    g->loop_depth--;
    return 0;
}

static int codegen_push_break_scope(codegen_t* g, uint32_t* out_depth) {
    if (g->break_depth >= MCC_MAX_LOOPS) {
        mya_putln("mcc: too many nested break scopes");
        return -1;
    }
    *out_depth = g->break_depth;
    g->break_depth++;
    return 0;
}

static int codegen_pop_break_scope(codegen_t* g, uint32_t depth) {
    if (g->break_depth == 0u || depth + 1u != g->break_depth) {
        return -1;
    }
    g->break_depth--;
    return 0;
}

static int codegen_add_break_patch(codegen_t* g, uint32_t depth, uint32_t disp_off, uint32_t rip_next) {
    if (g->break_patch_count >= MCC_MAX_LOOP_PATCHES) {
        return -1;
    }
    g->break_patches[g->break_patch_count].disp_off = disp_off;
    g->break_patches[g->break_patch_count].rip_next = rip_next;
    g->break_patches[g->break_patch_count].break_depth = depth;
    g->break_patches[g->break_patch_count].resolved = 0u;
    g->break_patch_count++;
    return 0;
}

static int codegen_patch_break_scope(codegen_t* g, uint32_t depth, uint32_t break_target) {
    for (uint32_t i = 0u; i < g->break_patch_count; i++) {
        if (g->break_patches[i].resolved || g->break_patches[i].break_depth != depth) {
            continue;
        }
        if (patch_rel32(g, g->break_patches[i].disp_off, g->break_patches[i].rip_next, break_target) != 0) {
            return -1;
        }
        g->break_patches[i].resolved = 1u;
    }
    return 0;
}

static int codegen_add_loop_patch(codegen_t* g, uint32_t depth, uint8_t is_continue, uint32_t disp_off, uint32_t rip_next) {
    if (g->loop_patch_count >= MCC_MAX_LOOP_PATCHES) {
        return -1;
    }
    g->loop_patches[g->loop_patch_count].disp_off = disp_off;
    g->loop_patches[g->loop_patch_count].rip_next = rip_next;
    g->loop_patches[g->loop_patch_count].loop_depth = depth;
    g->loop_patches[g->loop_patch_count].is_continue = is_continue;
    g->loop_patches[g->loop_patch_count].resolved = 0u;
    g->loop_patch_count++;
    return 0;
}

static int codegen_patch_loop_depth(codegen_t* g, uint32_t depth, uint32_t break_target, uint32_t continue_target) {
    for (uint32_t i = 0u; i < g->loop_patch_count; i++) {
        uint32_t target;
        if (g->loop_patches[i].resolved || g->loop_patches[i].loop_depth != depth) {
            continue;
        }
        target = g->loop_patches[i].is_continue ? continue_target : break_target;
        if (patch_rel32(g, g->loop_patches[i].disp_off, g->loop_patches[i].rip_next, target) != 0) {
            return -1;
        }
        g->loop_patches[i].resolved = 1u;
    }
    return 0;
}

static int codegen_find_label(codegen_t* g, const char* name) {
    for (uint32_t i = 0u; i < g->label_count; i++) {
        if (mya_streq(g->labels[i].name, name)) {
            return (int)i;
        }
    }
    return -1;
}

static int codegen_add_goto_patch(codegen_t* g, const char* name, uint32_t disp_off, uint32_t rip_next) {
    uint32_t len = 0u;
    int label_idx = codegen_find_label(g, name);
    if (label_idx >= 0) {
        return patch_rel32(g, disp_off, rip_next, g->labels[(uint32_t)label_idx].target_off);
    }
    if (g->goto_patch_count >= MCC_MAX_GOTO_PATCHES) {
        mya_putln("mcc: too many goto patches");
        return -1;
    }
    while (name[len]) {
        len++;
    }
    if (len + 1u > MCC_MAX_FUNCTION_NAME) {
        mya_putln("mcc: goto label name too long");
        return -1;
    }
    copy_text(g->goto_patches[g->goto_patch_count].name, MCC_MAX_FUNCTION_NAME, name, len);
    g->goto_patches[g->goto_patch_count].disp_off = disp_off;
    g->goto_patches[g->goto_patch_count].rip_next = rip_next;
    g->goto_patches[g->goto_patch_count].resolved = 0u;
    g->goto_patch_count++;
    return 0;
}

static int codegen_define_label(codegen_t* g, const char* name, uint32_t target_off) {
    uint32_t len = 0u;
    if (codegen_find_label(g, name) >= 0) {
        mya_puts("mcc: duplicate label: ");
        mya_putln(name);
        return -1;
    }
    if (g->label_count >= MCC_MAX_LABELS) {
        mya_putln("mcc: too many labels");
        return -1;
    }
    while (name[len]) {
        len++;
    }
    if (len + 1u > MCC_MAX_FUNCTION_NAME) {
        mya_putln("mcc: label name too long");
        return -1;
    }
    copy_text(g->labels[g->label_count].name, MCC_MAX_FUNCTION_NAME, name, len);
    g->labels[g->label_count].target_off = target_off;
    g->label_count++;
    for (uint32_t i = 0u; i < g->goto_patch_count; i++) {
        if (g->goto_patches[i].resolved || !mya_streq(g->goto_patches[i].name, name)) {
            continue;
        }
        if (patch_rel32(g, g->goto_patches[i].disp_off, g->goto_patches[i].rip_next, target_off) != 0) {
            return -1;
        }
        g->goto_patches[i].resolved = 1u;
    }
    return 0;
}

static int codegen_find_function(codegen_t* g, const char* name) {
    for (uint32_t i = 0u; i < g->func_count; i++) {
        if (mya_streq(g->funcs[i].name, name)) {
            return (int)i;
        }
    }
    return -1;
}

static int codegen_find_external_symbol(codegen_t* g, const char* name) {
    for (uint32_t i = 0u; i < g->external_symbol_count; i++) {
        if (mya_streq(g->external_symbols[i].name, name)) {
            return (int)i;
        }
    }
    return -1;
}

static int codegen_add_external_symbol(codegen_t* g, const char* name) {
    external_symbol_t* sym;
    uint32_t len = 0u;
    int existing = codegen_find_external_symbol(g, name);
    if (existing >= 0) {
        return existing;
    }
    while (name[len]) {
        len++;
    }
    if (len == 0u || len + 1u > MCC_MAX_FUNCTION_NAME || g->external_symbol_count >= MCC_MAX_EXTERNALS) {
        return -1;
    }
    sym = &g->external_symbols[g->external_symbol_count++];
    copy_text(sym->name, sizeof(sym->name), name, len);
    sym->name_len = len;
    return (int)(g->external_symbol_count - 1u);
}

static int codegen_add_text_reloc(codegen_t* g, uint32_t offset, uint32_t type, int64_t addend, const char* symbol_name) {
    obj_reloc_t* reloc;
    uint32_t len = 0u;
    if (!g || !symbol_name) {
        return -1;
    }
    while (symbol_name[len]) {
        len++;
    }
    if (len == 0u || len + 1u > MCC_MAX_FUNCTION_NAME || g->text_reloc_count >= MCC_MAX_RELOCS) {
        return -1;
    }
    reloc = &g->text_relocs[g->text_reloc_count++];
    copy_text(reloc->symbol_name, sizeof(reloc->symbol_name), symbol_name, len);
    reloc->symbol_name_len = len;
    reloc->offset = offset;
    reloc->type = type;
    reloc->addend = addend;
    return 0;
}

static int codegen_find_abi_syscall(codegen_t* g, const char* name) {
    for (uint32_t i = 0u; i < g->abi_syscall_count; i++) {
        if (mya_streq(g->abi_syscalls[i].func_name, name)) {
            return (int)i;
        }
    }
    return -1;
}

static int emit_pop_mya_syscall_argreg(codegen_t* g, uint32_t arg_index) {
    switch (arg_index) {
        case 1u:
            return emit_pop_rcx(g);
        case 2u:
            return emit_pop_rdx(g);
        case 3u:
            return emit_pop_rsi(g);
        case 4u:
            return emit_pop_rdi(g);
        default:
            return -1;
    }
}

static int emit_zero_unused_mya_syscall_args(codegen_t* g, uint32_t arg_count) {
    if (arg_count <= 0u && emit_xor_ebx_ebx(g) != 0) {
        return -1;
    }
    if (arg_count <= 1u && emit_xor_ecx_ecx(g) != 0) {
        return -1;
    }
    if (arg_count <= 2u && emit_xor_edx_edx(g) != 0) {
        return -1;
    }
    if (arg_count <= 3u && emit_xor_esi_esi(g) != 0) {
        return -1;
    }
    if (arg_count <= 4u && emit_xor_edi_edi(g) != 0) {
        return -1;
    }
    return 0;
}

static int gen_abi_syscall_expr(codegen_t* g, node_t* n, abi_syscall_t* spec) {
    node_t* args[MCC_MAX_CALL_ARGS];
    node_t* cur = n->args;
    uint32_t count = 0u;

    while (cur) {
        if (count >= MCC_MAX_CALL_ARGS) {
            return -1;
        }
        args[count++] = cur;
        cur = cur->next;
    }
    if (count != (uint32_t)spec->arg_count || count > 5u) {
        mya_puts("mcc: myaos.h ABI signature mismatch: ");
        mya_putln(spec->func_name);
        return -1;
    }

    if (count > 0u) {
        for (uint32_t i = count - 1u; i > 0u; i--) {
            if (gen_expr(g, args[i]) != 0 || emit_push_rax(g) != 0) {
                return -1;
            }
        }
        if (gen_expr(g, args[0]) != 0 || emit_mov_rbx_rax(g) != 0) {
            return -1;
        }
        for (uint32_t i = 1u; i < count; i++) {
            if (emit_pop_mya_syscall_argreg(g, i) != 0) {
                return -1;
            }
        }
    }

    if (emit_mov_eax_imm(g, spec->syscall_no) != 0 ||
        emit_zero_unused_mya_syscall_args(g, count) != 0) {
        return -1;
    }
    return emit_int80(g);
}

static int gen_pipe_shm_abi_syscall_expr(codegen_t* g, node_t* n, abi_syscall_t* spec) {
    if (mya_streq(n->call_name, "mya_pipe_create")) {
        node_t* read_arg;
        node_t* write_arg;
        if (n->arg_count != 2u || !n->args || !n->args->next) {
            mya_putln("mcc: mya_pipe_create expects two arguments");
            return -1;
        }
        read_arg = n->args;
        write_arg = read_arg->next;
        if (gen_expr(g, write_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, read_arg) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_pop_rcx(g) != 0 ||
            emit_mov_eax_imm(g, spec->syscall_no) != 0 ||
            emit_xor_edx_edx(g) != 0 ||
            emit_xor_esi_esi(g) != 0 ||
            emit_xor_edi_edi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "mya_pipe_close")) {
        node_t* fd_arg = n->args;
        if (n->arg_count != 1u || !fd_arg) {
            mya_putln("mcc: mya_pipe_close expects one argument");
            return -1;
        }
        if (gen_expr(g, fd_arg) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_mov_eax_imm(g, spec->syscall_no) != 0 ||
            emit_xor_ecx_ecx(g) != 0 ||
            emit_xor_edx_edx(g) != 0 ||
            emit_xor_esi_esi(g) != 0 ||
            emit_xor_edi_edi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "mya_pipe_read") || mya_streq(n->call_name, "mya_pipe_write")) {
        node_t* fd_arg;
        node_t* data_arg;
        node_t* len_arg;
        node_t* out_arg;
        if (n->arg_count != 4u || !n->args || !n->args->next || !n->args->next->next ||
            !n->args->next->next->next) {
            mya_putln("mcc: pipe read/write expects four arguments");
            return -1;
        }
        fd_arg = n->args;
        data_arg = fd_arg->next;
        len_arg = data_arg->next;
        out_arg = len_arg->next;
        if (gen_expr(g, out_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, len_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, data_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, fd_arg) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_pop_rcx(g) != 0 ||
            emit_pop_rdx(g) != 0 ||
            emit_pop_rsi(g) != 0 ||
            emit_mov_eax_imm(g, spec->syscall_no) != 0 ||
            emit_xor_edi_edi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "mya_shm_create")) {
        node_t* name_arg;
        node_t* size_arg;
        node_t* id_arg;
        if (n->arg_count != 3u || !n->args || !n->args->next || !n->args->next->next) {
            mya_putln("mcc: mya_shm_create expects three arguments");
            return -1;
        }
        name_arg = n->args;
        size_arg = name_arg->next;
        id_arg = size_arg->next;
        if (gen_expr(g, id_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, size_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, name_arg) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_pop_rcx(g) != 0 ||
            emit_pop_rdx(g) != 0 ||
            emit_mov_eax_imm(g, spec->syscall_no) != 0 ||
            emit_xor_esi_esi(g) != 0 ||
            emit_xor_edi_edi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "mya_shm_open")) {
        node_t* name_arg;
        node_t* id_arg;
        if (n->arg_count != 2u || !n->args || !n->args->next) {
            mya_putln("mcc: mya_shm_open expects two arguments");
            return -1;
        }
        name_arg = n->args;
        id_arg = name_arg->next;
        if (gen_expr(g, id_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, name_arg) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_pop_rcx(g) != 0 ||
            emit_mov_eax_imm(g, spec->syscall_no) != 0 ||
            emit_xor_edx_edx(g) != 0 ||
            emit_xor_esi_esi(g) != 0 ||
            emit_xor_edi_edi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "mya_shm_read") || mya_streq(n->call_name, "mya_shm_write")) {
        node_t* id_arg;
        node_t* off_arg;
        node_t* data_arg;
        node_t* len_arg;
        node_t* out_arg;
        if (n->arg_count != 5u || !n->args || !n->args->next || !n->args->next->next ||
            !n->args->next->next->next || !n->args->next->next->next->next) {
            mya_putln("mcc: shm read/write expects five arguments");
            return -1;
        }
        id_arg = n->args;
        off_arg = id_arg->next;
        data_arg = off_arg->next;
        len_arg = data_arg->next;
        out_arg = len_arg->next;
        if (gen_expr(g, out_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, len_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, data_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, off_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, id_arg) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_pop_rcx(g) != 0 ||
            emit_pop_rdx(g) != 0 ||
            emit_pop_rsi(g) != 0 ||
            emit_pop_rdi(g) != 0 ||
            emit_mov_eax_imm(g, spec->syscall_no) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "mya_shm_close")) {
        node_t* id_arg = n->args;
        if (n->arg_count != 1u || !id_arg) {
            mya_putln("mcc: mya_shm_close expects one argument");
            return -1;
        }
        if (gen_expr(g, id_arg) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_mov_eax_imm(g, spec->syscall_no) != 0 ||
            emit_xor_ecx_ecx(g) != 0 ||
            emit_xor_edx_edx(g) != 0 ||
            emit_xor_esi_esi(g) != 0 ||
            emit_xor_edi_edi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    return gen_abi_syscall_expr(g, n, spec);
}

static abi_syscall_t* codegen_get_abi_syscall_checked(codegen_t* g, const char* func_name, uint8_t arg_count) {
    int idx = codegen_find_abi_syscall(g, func_name);
    if (idx < 0 || g->abi_syscalls[(uint32_t)idx].arg_count != arg_count) {
        mya_puts("mcc: missing myaos.h ABI wrapper: ");
        mya_putln(func_name);
        return NULL;
    }
    return &g->abi_syscalls[(uint32_t)idx];
}

static int gen_zero_arg_abi_alias_expr(codegen_t* g, node_t* n, const char* alias_name, const char* abi_func_name) {
    abi_syscall_t* spec;
    if (n->arg_count != 0u) {
        mya_puts("mcc: ");
        mya_puts(alias_name);
        mya_putln(" expects no arguments");
        return -1;
    }
    spec = codegen_get_abi_syscall_checked(g, abi_func_name, 0u);
    if (!spec) {
        return -1;
    }
    if (emit_mov_eax_imm(g, spec->syscall_no) != 0 ||
        emit_zero_unused_mya_syscall_args(g, 0u) != 0) {
        return -1;
    }
    return emit_int80(g);
}

static int gen_posix_getcwd_expr(codegen_t* g, node_t* n) {
    node_t* out_arg;
    node_t* size_arg;
    abi_syscall_t* spec;
    uint32_t success_off;
    uint32_t success_next;
    uint32_t done_off;
    uint32_t done_next;
    uint32_t success_label;
    uint32_t done_label;

    if (n->arg_count != 2u || !n->args || !n->args->next) {
        mya_putln("mcc: getcwd expects two arguments");
        return -1;
    }
    spec = codegen_get_abi_syscall_checked(g, "mya_fs_getcwd", 2u);
    if (!spec) {
        return -1;
    }

    out_arg = n->args;
    size_arg = out_arg->next;
    if (gen_expr(g, size_arg) != 0 ||
        emit_push_rax(g) != 0 ||
        gen_expr(g, out_arg) != 0 ||
        emit_push_rax(g) != 0 ||
        emit_mov_rbx_rax(g) != 0 ||
        emit_u8(g, 0x48) != 0 || emit_u8(g, 0x8B) != 0 || emit_u8(g, 0x4C) != 0 ||
        emit_u8(g, 0x24) != 0 || emit_u8(g, 0x08) != 0 ||
        emit_mov_eax_imm(g, spec->syscall_no) != 0 ||
        emit_xor_edx_edx(g) != 0 ||
        emit_xor_esi_esi(g) != 0 ||
        emit_xor_edi_edi(g) != 0 ||
        emit_int80(g) != 0 ||
        emit_pop_rbx(g) != 0 ||
        emit_add_rsp_imm(g, 8u) != 0 ||
        emit_test_eax_eax(g) != 0 ||
        emit_je_placeholder(g, &success_off, &success_next) != 0 ||
        emit_mov_eax_imm(g, 0u) != 0 ||
        emit_jmp_placeholder(g, &done_off, &done_next) != 0) {
        return -1;
    }

    success_label = g->len;
    if (patch_rel32(g, success_off, success_next, success_label) != 0 ||
        emit_mov_rax_rbx(g) != 0) {
        return -1;
    }

    done_label = g->len;
    return patch_rel32(g, done_off, done_next, done_label);
}

static int gen_proc_exit_expr(codegen_t* g, node_t* n) {
    node_t* code_arg;
    abi_syscall_t* exit_spec;
    abi_syscall_t* yield_spec;
    uint32_t loop_label;
    uint32_t back_off;
    uint32_t back_next;
    if (n->arg_count != 1u || !n->args) {
        mya_putln("mcc: mya_proc_exit expects one argument");
        return -1;
    }
    exit_spec = codegen_get_abi_syscall_checked(g, "mya_proc_exit", 1u);
    yield_spec = codegen_get_abi_syscall_checked(g, "mya_proc_yield", 0u);
    if (!exit_spec || !yield_spec) {
        return -1;
    }
    code_arg = n->args;
    if (gen_expr(g, code_arg) != 0 ||
        emit_mov_rbx_rax(g) != 0 ||
        emit_mov_eax_imm(g, exit_spec->syscall_no) != 0 ||
        emit_zero_unused_mya_syscall_args(g, 1u) != 0 ||
        emit_int80(g) != 0) {
        return -1;
    }

    loop_label = g->len;
    if (emit_mov_eax_imm(g, yield_spec->syscall_no) != 0 ||
        emit_zero_unused_mya_syscall_args(g, 0u) != 0 ||
        emit_int80(g) != 0 ||
        emit_u8(g, 0xF3) != 0 || emit_u8(g, 0x90) != 0 ||
        emit_jmp_placeholder(g, &back_off, &back_next) != 0) {
        return -1;
    }
    return patch_rel32(g, back_off, back_next, loop_label);
}

static int gen_call_expr(codegen_t* g, node_t* n) {
    if (mya_streq(n->call_name, "mya_proc_exit")) {
        return gen_proc_exit_expr(g, n);
    }

    if (!mya_streq(n->call_name, "mya_mem_map")) {
        int abi_idx = codegen_find_abi_syscall(g, n->call_name);
        if (abi_idx >= 0) {
            return gen_pipe_shm_abi_syscall_expr(g, n, &g->abi_syscalls[abi_idx]);
        }
    }

    if (mya_streq(n->call_name, "mya_mem_unmap")) {
        node_t* addr_arg = n->args;
        if (n->arg_count != 1u || !addr_arg) {
            mya_putln("mcc: mya_mem_unmap expects one argument");
            return -1;
        }
        if (gen_expr(g, addr_arg) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_mov_eax_imm(g, SYSCALL_MEM_UNMAP) != 0 ||
            emit_xor_ecx_ecx(g) != 0 ||
            emit_xor_edx_edx(g) != 0 ||
            emit_xor_esi_esi(g) != 0 ||
            emit_xor_edi_edi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "getpid")) {
        return gen_zero_arg_abi_alias_expr(g, n, "getpid", "mya_proc_getpid");
    }

    if (mya_streq(n->call_name, "getuid")) {
        return gen_zero_arg_abi_alias_expr(g, n, "getuid", "mya_sec_whoami");
    }

    if (mya_streq(n->call_name, "getcwd")) {
        return gen_posix_getcwd_expr(g, n);
    }

    if (mya_streq(n->call_name, "printf")) {
        node_t* a = n->args;
        int idx;
        if (n->arg_count != 1u || !a || a->kind != ND_STR) {
            mya_putln("mcc: printf currently supports only one string-literal argument");
            return -1;
        }
        idx = add_string_lit(g, a->str_data, a->str_len);
        if (idx < 0) {
            return -1;
        }
        return emit_console_write_string(g, (uint32_t)idx, a->str_len);
    }

    if (mya_streq(n->call_name, "puts")) {
        node_t* a = n->args;
        int idx;
        if (n->arg_count != 1u || !a || a->kind != ND_STR) {
            mya_putln("mcc: puts currently supports only one string-literal argument");
            return -1;
        }
        idx = add_string_lit(g, a->str_data, a->str_len);
        if (idx < 0) {
            return -1;
        }
        if (emit_console_write_string(g, (uint32_t)idx, a->str_len) != 0) {
            return -1;
        }
        return emit_console_write_newline(g);
    }

    if (mya_streq(n->call_name, "mya_puts")) {
        node_t* a = n->args;
        int idx;
        if (n->arg_count != 1u || !a) {
            mya_putln("mcc: mya_puts expects one argument");
            return -1;
        }
        if (a->kind != ND_STR) {
            if (gen_expr(g, a) != 0) {
                return -1;
            }
            return emit_console_write_cstr_from_rax(g);
        }
        idx = add_string_lit(g, a->str_data, a->str_len);
        if (idx < 0) {
            return -1;
        }
        return emit_console_write_string(g, (uint32_t)idx, a->str_len);
    }

    if (mya_streq(n->call_name, "mya_putln")) {
        node_t* a = n->args;
        int idx;
        if (n->arg_count != 1u || !a) {
            mya_putln("mcc: mya_putln expects one argument");
            return -1;
        }
        if (a->kind != ND_STR) {
            if (gen_expr(g, a) != 0 || emit_console_write_cstr_from_rax(g) != 0) {
                mya_putln("mcc: codegen: mya_putln cstr failed");
                return -1;
            }
            if (emit_console_write_newline(g) != 0) {
                mya_putln("mcc: codegen: mya_putln newline string failed");
                return -1;
            }
            return 0;
        }
        idx = add_string_lit(g, a->str_data, a->str_len);
        if (idx < 0) {
            mya_putln("mcc: codegen: mya_putln string failed");
            return -1;
        }
        if (emit_console_write_string(g, (uint32_t)idx, a->str_len) != 0) {
            mya_putln("mcc: codegen: mya_putln string emit failed");
            return -1;
        }
        return emit_console_write_newline(g);
    }

    if (mya_streq(n->call_name, "mya_put_u32")) {
        node_t* a = n->args;
        if (n->arg_count != 1u || !a) {
            mya_putln("mcc: mya_put_u32 expects one argument");
            return -1;
        }
        if (gen_expr(g, a) != 0) {
            mya_putln("mcc: codegen: mya_put_u32 argument failed");
            return -1;
        }
        return emit_console_write_u32_from_eax(g);
    }

    if (mya_streq(n->call_name, "mya_put_u64")) {
        node_t* a = n->args;
        if (n->arg_count != 1u || !a) {
            mya_putln("mcc: mya_put_u64 expects one argument");
            return -1;
        }
        if (gen_expr(g, a) != 0) {
            mya_putln("mcc: codegen: mya_put_u64 argument failed");
            return -1;
        }
        return emit_console_write_u64_from_rax(g);
    }

    if (mya_streq(n->call_name, "mya_u32_to_dec")) {
        node_t* value_arg;
        node_t* out_arg;
        node_t* size_arg;
        if (n->arg_count != 3u || !n->args || !n->args->next || !n->args->next->next) {
            mya_putln("mcc: mya_u32_to_dec expects three arguments");
            return -1;
        }
        value_arg = n->args;
        out_arg = value_arg->next;
        size_arg = out_arg->next;
        if (gen_expr(g, size_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, out_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, value_arg) != 0 ||
            emit_pop_rbx(g) != 0 ||
            emit_pop_rcx(g) != 0) {
            return -1;
        }
        return emit_u32_to_dec_from_eax_rbx_rcx(g);
    }

    if (mya_streq(n->call_name, "mya_strlen")) {
        node_t* a = n->args;
        if (n->arg_count != 1u || !a) {
            mya_putln("mcc: mya_strlen expects one argument");
            return -1;
        }
        if (gen_expr(g, a) != 0) {
            return -1;
        }
        return emit_strlen_from_rax(g);
    }

    if (mya_streq(n->call_name, "mya_starts_with")) {
        node_t* text_arg;
        node_t* prefix_arg;
        if (n->arg_count != 2u || !n->args || !n->args->next) {
            mya_putln("mcc: mya_starts_with expects two arguments");
            return -1;
        }
        text_arg = n->args;
        prefix_arg = text_arg->next;
        if (gen_expr(g, prefix_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, text_arg) != 0 ||
            emit_mov_rsi_rax(g) != 0 ||
            emit_pop_rax(g) != 0 ||
            emit_mov_rbx_rax(g) != 0) {
            return -1;
        }
        return emit_starts_with_from_rsi_rbx(g);
    }

    if (mya_streq(n->call_name, "mya_print_kv_u32") || mya_streq(n->call_name, "mya_print_kv_u64")) {
        node_t* key_arg;
        node_t* value_arg;
        int eq_idx;
        if (n->arg_count != 2u || !n->args || !n->args->next) {
            mya_putln("mcc: mya_print_kv expects two arguments");
            return -1;
        }
        key_arg = n->args;
        value_arg = key_arg->next;
        eq_idx = add_string_lit(g, (const uint8_t*)"=", 1u);
        if (eq_idx < 0 ||
            gen_expr(g, key_arg) != 0 ||
            emit_console_write_cstr_from_rax(g) != 0 ||
            emit_console_write_string(g, (uint32_t)eq_idx, 1u) != 0 ||
            gen_expr(g, value_arg) != 0) {
            return -1;
        }
        if (mya_streq(n->call_name, "mya_print_kv_u32")) {
            if (emit_console_write_u32_from_eax(g) != 0) {
                return -1;
            }
        } else if (emit_console_write_u64_from_rax(g) != 0) {
            return -1;
        }
        return emit_console_write_newline(g);
    }

    if (mya_streq(n->call_name, "mya_syscall")) {
        node_t* num_arg;
        node_t* arg0;
        node_t* arg1;
        node_t* arg2;
        node_t* arg3;
        node_t* arg4;
        if (n->arg_count != 6u || !n->args || !n->args->next || !n->args->next->next ||
            !n->args->next->next->next || !n->args->next->next->next->next ||
            !n->args->next->next->next->next->next) {
            mya_putln("mcc: mya_syscall expects six arguments");
            return -1;
        }
        num_arg = n->args;
        arg0 = num_arg->next;
        arg1 = arg0->next;
        arg2 = arg1->next;
        arg3 = arg2->next;
        arg4 = arg3->next;
        if (gen_expr(g, arg4) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, arg3) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, arg2) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, arg1) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, arg0) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, num_arg) != 0 ||
            emit_pop_rbx(g) != 0 ||
            emit_pop_rcx(g) != 0 ||
            emit_pop_rdx(g) != 0 ||
            emit_pop_rsi(g) != 0 ||
            emit_pop_rdi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "mya_sec_login")) {
        if (n->arg_count != 1u || !n->args) {
            mya_putln("mcc: mya_sec_login expects one argument");
            return -1;
        }
        if (gen_expr(g, n->args) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_mov_eax_imm(g, SYSCALL_SEC_LOGIN) != 0 ||
            emit_xor_ecx_ecx(g) != 0 ||
            emit_xor_edx_edx(g) != 0 ||
            emit_xor_esi_esi(g) != 0 ||
            emit_xor_edi_edi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "mya_reboot") || mya_streq(n->call_name, "mya_shutdown")) {
        uint32_t syscall_no = mya_streq(n->call_name, "mya_reboot") ? SYSCALL_SYS_REBOOT : SYSCALL_SYS_SHUTDOWN;
        if (n->arg_count != 0u) {
            mya_putln("mcc: power syscall expects no arguments");
            return -1;
        }
        if (emit_mov_eax_imm(g, syscall_no) != 0 ||
            emit_xor_ebx_ebx(g) != 0 ||
            emit_xor_ecx_ecx(g) != 0 ||
            emit_xor_edx_edx(g) != 0 ||
            emit_xor_esi_esi(g) != 0 ||
            emit_xor_edi_edi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "mya_mem_map")) {
        node_t* size_arg;
        node_t* flags_arg;
        uint32_t ok_off;
        uint32_t ok_next;
        uint32_t done_label;
        if (n->arg_count != 2u || !n->args || !n->args->next) {
            mya_putln("mcc: mya_mem_map expects two arguments");
            return -1;
        }
        size_arg = n->args;
        flags_arg = size_arg->next;
        if (gen_expr(g, flags_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, size_arg) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_pop_rcx(g) != 0 ||
            emit_mov_eax_imm(g, SYSCALL_MEM_MAP) != 0 ||
            emit_xor_edx_edx(g) != 0 ||
            emit_xor_esi_esi(g) != 0 ||
            emit_xor_edi_edi(g) != 0 ||
            emit_int80(g) != 0 ||
            emit_test_rax_rax(g) != 0 ||
            emit_jg_placeholder(g, &ok_off, &ok_next) != 0 ||
            emit_mov_eax_imm(g, 0u) != 0) {
            return -1;
        }
        done_label = g->len;
        return patch_rel32(g, ok_off, ok_next, done_label);
    }

    if (mya_streq(n->call_name, "mya_proc_state_name")) {
        int name_idx[5];
        int none_idx;
        uint32_t je_off[5];
        uint32_t je_next[5];
        uint32_t done_off[6];
        uint32_t done_next[6];
        uint32_t done_count = 0u;
        uint32_t done_label;
        if (n->arg_count != 1u || !n->args) {
            mya_putln("mcc: mya_proc_state_name expects one argument");
            return -1;
        }
        name_idx[0] = add_string_lit(g, (const uint8_t*)"running", 7u);
        name_idx[1] = add_string_lit(g, (const uint8_t*)"ready", 5u);
        name_idx[2] = add_string_lit(g, (const uint8_t*)"blocked", 7u);
        name_idx[3] = add_string_lit(g, (const uint8_t*)"sleeping", 8u);
        name_idx[4] = add_string_lit(g, (const uint8_t*)"zombie", 6u);
        for (uint32_t i = 0u; i < 5u; i++) {
            if (name_idx[i] < 0) {
                return -1;
            }
        }
        none_idx = add_string_lit(g, (const uint8_t*)"none", 4u);
        if (none_idx < 0 || gen_expr(g, n->args) != 0) {
            return -1;
        }
        for (uint32_t i = 0u; i < 5u; i++) {
            if (emit_cmp_eax_imm(g, i + 1u) != 0 ||
                emit_je_placeholder(g, &je_off[i], &je_next[i]) != 0) {
                return -1;
            }
        }
        if (emit_string_ptr_to_rax(g, (uint32_t)none_idx) != 0 ||
            emit_jmp_placeholder(g, &done_off[done_count], &done_next[done_count]) != 0) {
            return -1;
        }
        done_count++;
        for (uint32_t i = 0u; i < 5u; i++) {
            uint32_t label = g->len;
            if (patch_rel32(g, je_off[i], je_next[i], label) != 0 ||
                emit_string_ptr_to_rax(g, (uint32_t)name_idx[i]) != 0 ||
                emit_jmp_placeholder(g, &done_off[done_count], &done_next[done_count]) != 0) {
                return -1;
            }
            done_count++;
        }
        done_label = g->len;
        for (uint32_t i = 0u; i < done_count; i++) {
            if (patch_rel32(g, done_off[i], done_next[i], done_label) != 0) {
                return -1;
            }
        }
        return 0;
    }

    if (mya_streq(n->call_name, "mya_node_type_suffix")) {
        int dir_idx;
        int mount_idx;
        int none_idx;
        uint32_t dir_off;
        uint32_t dir_next;
        uint32_t mount_off;
        uint32_t mount_next;
        uint32_t done_off[3];
        uint32_t done_next[3];
        uint32_t done_count = 0u;
        uint32_t done_label;
        if (n->arg_count != 1u || !n->args) {
            mya_putln("mcc: mya_node_type_suffix expects one argument");
            return -1;
        }
        dir_idx = add_string_lit(g, (const uint8_t*)"/", 1u);
        mount_idx = add_string_lit(g, (const uint8_t*)"@", 1u);
        none_idx = add_string_lit(g, (const uint8_t*)"", 0u);
        if (dir_idx < 0 || mount_idx < 0 || none_idx < 0 || gen_expr(g, n->args) != 0) {
            return -1;
        }
        if (emit_cmp_eax_imm(g, 2u) != 0 ||
            emit_je_placeholder(g, &dir_off, &dir_next) != 0 ||
            emit_cmp_eax_imm(g, 3u) != 0 ||
            emit_je_placeholder(g, &mount_off, &mount_next) != 0 ||
            emit_string_ptr_to_rax(g, (uint32_t)none_idx) != 0 ||
            emit_jmp_placeholder(g, &done_off[done_count], &done_next[done_count]) != 0) {
            return -1;
        }
        done_count++;
        {
            uint32_t label = g->len;
            if (patch_rel32(g, dir_off, dir_next, label) != 0 ||
                emit_string_ptr_to_rax(g, (uint32_t)dir_idx) != 0 ||
                emit_jmp_placeholder(g, &done_off[done_count], &done_next[done_count]) != 0) {
                return -1;
            }
            done_count++;
        }
        {
            uint32_t label = g->len;
            if (patch_rel32(g, mount_off, mount_next, label) != 0 ||
                emit_string_ptr_to_rax(g, (uint32_t)mount_idx) != 0 ||
                emit_jmp_placeholder(g, &done_off[done_count], &done_next[done_count]) != 0) {
                return -1;
            }
            done_count++;
        }
        done_label = g->len;
        for (uint32_t i = 0u; i < done_count; i++) {
            if (patch_rel32(g, done_off[i], done_next[i], done_label) != 0) {
                return -1;
            }
        }
        return 0;
    }

    if (mya_streq(n->call_name, "mya_proc_msg_send")) {
        node_t* pid_arg;
        node_t* msg_arg;
        if (n->arg_count != 2u || !n->args || !n->args->next) {
            mya_putln("mcc: mya_proc_msg_send expects two arguments");
            return -1;
        }
        pid_arg = n->args;
        msg_arg = pid_arg->next;
        if (gen_expr(g, msg_arg) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, pid_arg) != 0 ||
            emit_mov_rbx_rax(g) != 0 ||
            emit_pop_rcx(g) != 0 ||
            emit_mov_eax_imm(g, SYSCALL_PROC_MSG_SEND) != 0 ||
            emit_xor_edx_edx(g) != 0 ||
            emit_xor_esi_esi(g) != 0 ||
            emit_xor_edi_edi(g) != 0) {
            return -1;
        }
        return emit_int80(g);
    }

    if (mya_streq(n->call_name, "mya_strto_u64")) {
        node_t* text;
        node_t* out;
        if (n->arg_count != 2u || !n->args || !n->args->next) {
            mya_putln("mcc: mya_strto_u64 expects two arguments");
            return -1;
        }
        text = n->args;
        out = text->next;
        if (gen_expr(g, text) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, out) != 0 ||
            emit_mov_rsi_rax(g) != 0 ||
            emit_pop_rax(g) != 0 ||
            emit_mov_rbx_rax(g) != 0) {
            return -1;
        }
        return emit_strto_u64_from_rbx_to_rsi(g);
    }

    if (mya_streq(n->call_name, "mya_streq")) {
        node_t* lhs;
        node_t* rhs;
        if (n->arg_count != 2u || !n->args || !n->args->next) {
            mya_putln("mcc: mya_streq expects two arguments");
            return -1;
        }
        lhs = n->args;
        rhs = lhs->next;
        if (gen_expr(g, rhs) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, lhs) != 0 ||
            emit_mov_rsi_rax(g) != 0 ||
            emit_pop_rax(g) != 0 ||
            emit_mov_rbx_rax(g) != 0) {
            return -1;
        }
        return emit_streq_from_rsi_rbx(g);
    }

    {
        node_t* args[MCC_MAX_CALL_ARGS];
        node_t* cur = n->args;
        uint32_t count = 0u;
        int callee_idx;
        uint32_t disp_off;
        uint32_t rip_next;
        uint32_t reg_count;
        uint32_t stack_count;
        uint32_t stack_cleanup;
        uint8_t stack_pad;

        if (n->arg_count > MCC_MAX_CALL_ARGS) {
            mya_putln("mcc: too many call arguments");
            return -1;
        }
        while (cur) {
            if (count >= MCC_MAX_CALL_ARGS) {
                return -1;
            }
            args[count++] = cur;
            cur = cur->next;
        }
        if (count != n->arg_count) {
            return -1;
        }
        reg_count = count < MCC_REGISTER_CALL_ARGS ? count : MCC_REGISTER_CALL_ARGS;
        stack_count = count > MCC_REGISTER_CALL_ARGS ? count - MCC_REGISTER_CALL_ARGS : 0u;
        stack_pad = (uint8_t)(stack_count & 1u);
        stack_cleanup = (stack_count + (uint32_t)stack_pad) * 8u;

        callee_idx = codegen_find_function(g, n->call_name);
        if (callee_idx < 0) {
            if (!g->compile_only || codegen_add_external_symbol(g, n->call_name) < 0) {
                mya_puts("mcc: unknown call target: ");
                mya_putln(n->call_name);
                return -1;
            }
        }

        if (stack_pad && emit_push_imm0(g) != 0) {
            return -1;
        }
        for (int i = (int)count - 1; i >= 0; i--) {
            if (gen_expr(g, args[i]) != 0 || emit_push_rax(g) != 0) {
                return -1;
            }
        }
        for (uint32_t i = 0u; i < reg_count; i++) {
            if (emit_pop_rax(g) != 0 || emit_mov_argreg_from_eax(g, i) != 0) {
                return -1;
            }
        }

        if (g->call_patch_count >= MCC_MAX_CALL_PATCHES) {
            return -1;
        }
        if (emit_call_placeholder(g, &disp_off, &rip_next) != 0) {
            return -1;
        }
        if (callee_idx < 0) {
            (void)rip_next;
            if (codegen_add_text_reloc(g, disp_off, ELF_RELOC_X86_64_PLT32, -4, n->call_name) != 0) {
                return -1;
            }
        } else {
            g->call_patches[g->call_patch_count].disp_off = disp_off;
            g->call_patches[g->call_patch_count].rip_next = rip_next;
            g->call_patches[g->call_patch_count].func_index = (uint32_t)callee_idx;
            g->call_patch_count++;
        }
        if (stack_cleanup != 0u && emit_add_rsp_imm(g, stack_cleanup) != 0) {
            return -1;
        }
        return 0;
    }
}

static int gen_call_ptr_expr(codegen_t* g, node_t* n) {
    node_t* args[MCC_MAX_CALL_ARGS];
    node_t* cur;
    uint32_t count = 0u;
    uint32_t reg_count;
    uint32_t stack_count;
    uint32_t stack_cleanup;
    uint8_t stack_pad;

    if (!n || !n->lhs || n->arg_count > MCC_MAX_CALL_ARGS) {
        mya_putln("mcc: indirect call expects a callable expression");
        return -1;
    }
    cur = n->args;
    while (cur) {
        if (count >= MCC_MAX_CALL_ARGS) {
            return -1;
        }
        args[count++] = cur;
        cur = cur->next;
    }
    if (count != n->arg_count) {
        return -1;
    }
    reg_count = count < MCC_REGISTER_CALL_ARGS ? count : MCC_REGISTER_CALL_ARGS;
    stack_count = count > MCC_REGISTER_CALL_ARGS ? count - MCC_REGISTER_CALL_ARGS : 0u;
    stack_pad = (uint8_t)(stack_count & 1u);
    stack_cleanup = (stack_count + (uint32_t)stack_pad) * 8u;

    if (stack_pad && emit_push_imm0(g) != 0) {
        return -1;
    }
    for (int i = (int)count - 1; i >= 0; i--) {
        if (gen_expr(g, args[i]) != 0 || emit_push_rax(g) != 0) {
            return -1;
        }
    }
    if (gen_expr(g, n->lhs) != 0 || emit_mov_r11_rax(g) != 0) {
        return -1;
    }
    for (uint32_t i = 0u; i < reg_count; i++) {
        if (emit_pop_rax(g) != 0 || emit_mov_argreg_from_eax(g, i) != 0) {
            return -1;
        }
    }
    if (emit_call_r11(g) != 0) {
        return -1;
    }
    if (stack_cleanup != 0u && emit_add_rsp_imm(g, stack_cleanup) != 0) {
        return -1;
    }
    return 0;
}

static uint32_t codegen_lvalue_object_size(codegen_t* g, node_t* n);

static int emit_load_rax_rbp_disp_sized(codegen_t* g, uint32_t size, uint8_t is_signed, int32_t disp) {
    if (size == 1u) {
        return is_signed ? emit_movsx_rax_byte_rbp_disp(g, disp) : emit_movzx_eax_rbp_disp(g, disp);
    }
    if (size == 2u) {
        return is_signed ? emit_movsx_rax_word_rbp_disp(g, disp) : emit_movzx_eax_word_rbp_disp(g, disp);
    }
    if (size == 4u) {
        return is_signed ? emit_movsxd_rax_rbp_disp(g, disp) : emit_mov_eax_rbp_disp(g, disp);
    }
    if (size == 8u) {
        return emit_mov_rax_rbp_disp(g, disp);
    }
    return -1;
}

static int emit_load_rax_mem_rax_disp_sized(codegen_t* g, uint32_t size, uint8_t is_signed, uint32_t disp) {
    if (size == 1u) {
        return is_signed ? emit_movsx_rax_byte_mem_rax_disp(g, disp) : emit_movzx_eax_mem_rax_disp(g, disp);
    }
    if (size == 2u) {
        return is_signed ? emit_movsx_rax_word_mem_rax_disp(g, disp) : emit_movzx_eax_word_mem_rax_disp(g, disp);
    }
    if (size == 4u) {
        return is_signed ? emit_movsxd_rax_mem_rax_disp(g, disp) : emit_mov_eax_mem_rax_disp(g, disp);
    }
    if (size == 8u) {
        return emit_mov_rax_mem_rax_disp(g, disp);
    }
    return -1;
}

static int emit_load_field_mem_rax(codegen_t* g, node_t* n) {
    if (!n || n->field_size == 0u) {
        return -1;
    }
    if (n->field_size > 8u) {
        return emit_lea_rax_rax_disp(g, n->field_offset);
    }
    return emit_load_rax_mem_rax_disp_sized(g, n->field_size, n->field_is_signed, n->field_offset);
}

static int emit_load_field_rbp(codegen_t* g, node_t* n, int32_t disp) {
    if (!n || n->field_size == 0u) {
        return -1;
    }
    if (n->field_size > 8u) {
        return emit_lea_rax_rbp_disp(g, disp);
    }
    return emit_load_rax_rbp_disp_sized(g, n->field_size, n->field_is_signed, disp);
}

static int gen_index_address(codegen_t* g, node_t* n) {
    if (!n || n->kind != ND_INDEX || !n->lhs || !n->rhs) {
        return -1;
    }
    if (n->lhs->field_pointer_level > 0u && n->lhs->field_elem_size != 0u) {
        uint32_t elem_size = n->lhs->field_elem_size;
        if (gen_expr(g, n->lhs) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, n->rhs) != 0) {
            return -1;
        }
        if (elem_size == 1u) {
            if (emit_mov_ecx_eax(g) != 0) {
                return -1;
            }
        } else if (emit_imul_ecx_eax_imm(g, elem_size) != 0) {
            return -1;
        }
        if (emit_pop_rax(g) != 0) {
            return -1;
        }
        return emit_add_rax_rcx(g);
    }
    if (n->lhs->kind == ND_VAR && n->lhs->local_idx >= 0 &&
        (uint32_t)n->lhs->local_idx < g->local_count) {
        local_t* local = &g->locals[n->lhs->local_idx];
        uint32_t elem_size = (n->lhs->field_pointer_level > 0u && n->lhs->field_elem_size != 0u)
            ? n->lhs->field_elem_size
            : local->elem_size;
        if ((!local->is_array && local->pointer_level == 0u) || local->elem_size == 0u) {
            mya_putln("mcc: codegen: local index address requires an array or pointer");
            return -1;
        }
        if (gen_expr(g, n->rhs) != 0) {
            return -1;
        }
        if (elem_size == 1u) {
            if (emit_mov_ecx_eax(g) != 0) {
                return -1;
            }
        } else if (emit_imul_ecx_eax_imm(g, elem_size) != 0) {
            return -1;
        }
        if (local->is_array) {
            if (emit_lea_rax_local(g, local->offset) != 0) {
                return -1;
            }
        } else if (emit_mov_eax_local(g, local->offset) != 0) {
            return -1;
        }
        return emit_add_rax_rcx(g);
    }
    if (n->lhs->kind == ND_VAR && n->lhs->global_idx >= 0 &&
        (uint32_t)n->lhs->global_idx < g->global_count) {
        mcc_global_t* glob = &g->globals[n->lhs->global_idx];
        uint32_t elem_size = (n->lhs->field_pointer_level > 0u && n->lhs->field_elem_size != 0u)
            ? n->lhs->field_elem_size
            : glob->elem_size;
        if ((!glob->is_array && glob->pointer_level == 0u) || glob->elem_size == 0u) {
            mya_putln("mcc: codegen: global index address requires an array or pointer");
            return -1;
        }
        if (gen_expr(g, n->rhs) != 0) {
            return -1;
        }
        if (elem_size == 1u) {
            if (emit_mov_ecx_eax(g) != 0) {
                return -1;
            }
        } else if (emit_imul_ecx_eax_imm(g, elem_size) != 0) {
            return -1;
        }
        if (glob->is_array) {
            if (emit_lea_rax_global(g, (uint32_t)n->lhs->global_idx) != 0) {
                return -1;
            }
        } else if (emit_mov_rax_global(g, (uint32_t)n->lhs->global_idx) != 0) {
            return -1;
        }
        return emit_add_rax_rcx(g);
    }
    if (n->lhs->kind == ND_FIELD) {
        uint32_t elem_size = n->lhs->field_elem_size == 0u ? 1u : n->lhs->field_elem_size;
        if (!n->lhs->field_is_array && n->lhs->field_pointer_level == 0u &&
            n->lhs->field_size <= 8u) {
            mya_putln("mcc: codegen: field index address requires an array or pointer field");
            return -1;
        }
        if (gen_expr(g, n->lhs) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, n->rhs) != 0) {
            return -1;
        }
        if (elem_size == 1u) {
            if (emit_mov_ecx_eax(g) != 0) {
                return -1;
            }
        } else if (emit_imul_ecx_eax_imm(g, elem_size) != 0) {
            return -1;
        }
        if (emit_pop_rax(g) != 0) {
            return -1;
        }
        return emit_add_rax_rcx(g);
    }
    if (n->lhs->kind == ND_INDEX && n->lhs->field_is_array) {
        uint32_t elem_size = n->field_size == 0u ? n->lhs->field_elem_size : n->field_size;
        if (elem_size == 0u) {
            mya_putln("mcc: codegen: nested index address missing element size");
            return -1;
        }
        if (gen_index_address(g, n->lhs) != 0 ||
            emit_push_rax(g) != 0 ||
            gen_expr(g, n->rhs) != 0) {
            return -1;
        }
        if (elem_size == 1u) {
            if (emit_mov_ecx_eax(g) != 0) {
                return -1;
            }
        } else if (emit_imul_ecx_eax_imm(g, elem_size) != 0) {
            return -1;
        }
        if (emit_pop_rax(g) != 0) {
            return -1;
        }
        return emit_add_rax_rcx(g);
    }
    return -1;
}

static int codegen_field_range_ok(uint32_t offset, uint32_t size, uint32_t limit) {
    if (size == 0u || limit == 0u) {
        return 0;
    }
    if (offset + size < offset) {
        return 0;
    }
    if (offset + size > limit) {
        return 0;
    }
    return 1;
}

static int gen_field_address(codegen_t* g, node_t* n) {
    local_t* local;
    if (!n || n->kind != ND_FIELD || !n->lhs) {
        return -1;
    }
    if (g_mcc_trace_verbose) {
        mya_puts("mcc: trace: field address base=");
        mya_put_u32((uint32_t)n->lhs->kind);
        mya_puts(" off=");
        mya_put_u32(n->field_offset);
        mya_puts(" size=");
        mya_put_u32(n->field_size);
        mya_puts("\n");
    }
    if (n->lhs->kind == ND_VAR) {
        if (n->lhs->local_idx >= 0) {
            uint32_t idx = (uint32_t)n->lhs->local_idx;
            if (idx < g->local_count) {
                local = &g->locals[idx];
                if (local->pointer_level > 0u) {
                    if (!codegen_field_range_ok(n->field_offset, n->field_size, local->elem_size)) {
                        return -1;
                    }
                    if (emit_mov_eax_local(g, local->offset) != 0) {
                        return -1;
                    }
                    return emit_lea_rax_rax_disp(g, n->field_offset);
                }
                if (!codegen_field_range_ok(n->field_offset, n->field_size, local->size)) {
                    return -1;
                }
                return emit_lea_rax_rbp_disp(g, -(local->offset - (int32_t)n->field_offset));
            }
        }
        if (n->lhs->global_idx >= 0) {
            uint32_t idx = (uint32_t)n->lhs->global_idx;
            if (idx < g->global_count) {
                mcc_global_t* glob = &g->globals[idx];
                if (glob->pointer_level > 0u) {
                    if (!codegen_field_range_ok(n->field_offset, n->field_size, glob->elem_size)) {
                        return -1;
                    }
                    if (emit_mov_rax_global(g, idx) != 0) {
                        return -1;
                    }
                    return emit_lea_rax_rax_disp(g, n->field_offset);
                }
                if (glob->is_array ||
                    !codegen_field_range_ok(n->field_offset, n->field_size, glob->size)) {
                    return -1;
                }
                if (emit_lea_rax_global(g, idx) != 0) {
                    return -1;
                }
                return emit_lea_rax_rax_disp(g, n->field_offset);
            }
        }
        return -1;
    }
    if (n->lhs->kind == ND_INDEX) {
        uint32_t object_size = codegen_lvalue_object_size(g, n->lhs);
        if (g_mcc_trace_verbose) {
            mya_puts("mcc: trace: field index object=");
            mya_put_u32(object_size);
            mya_puts("\n");
        }
        if (!codegen_field_range_ok(n->field_offset, n->field_size, object_size)) {
            return -1;
        }
        if (gen_index_address(g, n->lhs) != 0) {
            return -1;
        }
        if (g_mcc_trace_verbose) {
            mya_putln("mcc: trace: field index address ok");
        }
        return emit_lea_rax_rax_disp(g, n->field_offset);
    }
    if (n->lhs->kind == ND_FIELD) {
        if (gen_expr(g, n->lhs) != 0) {
            return -1;
        }
        return emit_lea_rax_rax_disp(g, n->field_offset);
    }
    if (n->lhs->kind == ND_DEREF) {
        if (gen_expr(g, n->lhs) != 0) {
            return -1;
        }
        return emit_lea_rax_rax_disp(g, n->field_offset);
    }
    return -1;
}

static uint32_t codegen_lvalue_object_size(codegen_t* g, node_t* n) {
    if (!g || !n) {
        return 0u;
    }
    if (n->kind == ND_FIELD) {
        return n->field_size;
    }
    if (n->kind == ND_DEREF && n->field_size != 0u) {
        return n->field_size;
    }
    if (n->kind == ND_INDEX && n->lhs) {
        if (n->lhs->field_pointer_level > 0u && n->lhs->field_elem_size != 0u) {
            return n->lhs->field_elem_size;
        }
        if (n->field_size != 0u) {
            return n->field_size;
        }
        if (n->lhs->kind == ND_FIELD) {
            return n->lhs->field_elem_size;
        }
        if (n->lhs->kind == ND_VAR && n->lhs->local_idx >= 0 &&
            (uint32_t)n->lhs->local_idx < g->local_count) {
            return g->locals[n->lhs->local_idx].elem_size;
        }
        if (n->lhs->kind == ND_VAR && n->lhs->global_idx >= 0 &&
            (uint32_t)n->lhs->global_idx < g->global_count) {
            return g->globals[n->lhs->global_idx].elem_size;
        }
    }
    if (n->kind == ND_DEREF && n->lhs) {
        if (n->lhs->kind == ND_VAR && n->lhs->local_idx >= 0 &&
            (uint32_t)n->lhs->local_idx < g->local_count &&
            g->locals[n->lhs->local_idx].pointer_level > 0u) {
            return g->locals[n->lhs->local_idx].elem_size;
        }
        if (n->lhs->kind == ND_VAR && n->lhs->global_idx >= 0 &&
            (uint32_t)n->lhs->global_idx < g->global_count &&
            g->globals[n->lhs->global_idx].pointer_level > 0u) {
            return g->globals[n->lhs->global_idx].elem_size;
        }
        if (n->lhs->kind == ND_FIELD && n->lhs->field_pointer_level > 0u) {
            return n->lhs->field_elem_size;
        }
    }
    if (n->kind == ND_VAR) {
        if (n->local_idx >= 0 && (uint32_t)n->local_idx < g->local_count) {
            return g->locals[n->local_idx].size;
        }
        if (n->global_idx >= 0 && (uint32_t)n->global_idx < g->global_count) {
            return g->globals[n->global_idx].size;
        }
    }
    return 0u;
}

static uint32_t codegen_pointer_arith_elem_size(codegen_t* g, node_t* n) {
    if (!g || !n) {
        return 0u;
    }
    if ((n->field_pointer_level > 0u || n->field_is_array) && n->field_elem_size != 0u) {
        return n->field_elem_size > 1u ? n->field_elem_size : 0u;
    }
    if (n->kind == ND_VAR) {
        if (n->local_idx >= 0 && (uint32_t)n->local_idx < g->local_count) {
            local_t* local = &g->locals[n->local_idx];
            if ((local->pointer_level > 0u || local->is_array) && local->elem_size > 1u) {
                return local->elem_size;
            }
        }
        if (n->global_idx >= 0 && (uint32_t)n->global_idx < g->global_count) {
            mcc_global_t* glob = &g->globals[n->global_idx];
            if ((glob->pointer_level > 0u || glob->is_array) && glob->elem_size > 1u) {
                return glob->elem_size;
            }
        }
    }
    if (n->kind == ND_FIELD &&
        (n->field_pointer_level > 0u || n->field_is_array) &&
        n->field_elem_size > 1u) {
        return n->field_elem_size;
    }
    return 0u;
}

static int gen_lvalue_address(codegen_t* g, node_t* n) {
    if (!n) {
        return -1;
    }
    if (n->kind == ND_FIELD) {
        return gen_field_address(g, n);
    }
    if (n->kind == ND_INDEX) {
        return gen_index_address(g, n);
    }
    if (n->kind == ND_DEREF && n->lhs) {
        return gen_expr(g, n->lhs);
    }
    if (n->kind == ND_VAR) {
        if (n->local_idx >= 0 && (uint32_t)n->local_idx < g->local_count) {
            return emit_lea_rax_local(g, g->locals[n->local_idx].offset);
        }
        if (n->global_idx >= 0 && (uint32_t)n->global_idx < g->global_count) {
            return emit_lea_rax_global(g, (uint32_t)n->global_idx);
        }
    }
    return -1;
}

static int emit_copy_bytes_rdi_from_rsi(codegen_t* g, uint32_t size) {
    for (uint32_t i = 0u; i < size; i++) {
        if (emit_mov_dl_mem_rsi_disp(g, i) != 0 ||
            emit_mov_mem_rdi_disp_dl(g, i) != 0) {
            return -1;
        }
    }
    return 0;
}

static int gen_aggregate_assign(codegen_t* g, node_t* lhs, node_t* rhs, uint32_t size) {
    if (size == 0u || size > MCC_MAX_GLOBAL_OBJECT_SIZE) {
        mya_putln("mcc: codegen: bad aggregate assignment size");
        return -1;
    }
    if (gen_lvalue_address(g, lhs) != 0 ||
        emit_push_rax(g) != 0 ||
        gen_lvalue_address(g, rhs) != 0 ||
        emit_mov_rsi_rax(g) != 0 ||
        emit_pop_rdi(g) != 0 ||
        emit_copy_bytes_rdi_from_rsi(g, size) != 0) {
        mya_puts("mcc: codegen: aggregate assignment failed size=");
        mya_put_u32(size);
        mya_puts(" lhs=");
        mya_put_u32(lhs ? (uint32_t)lhs->kind : 0u);
        mya_puts(" rhs=");
        mya_put_u32(rhs ? (uint32_t)rhs->kind : 0u);
        mya_puts("\n");
        return -1;
    }
    return emit_mov_rax_rdi(g);
}

static int gen_aggregate_local_init(codegen_t* g, const local_t* local, node_t* rhs) {
    uint32_t rhs_size;
    if (!g || !local || !rhs || local->size == 0u || local->size > MCC_MAX_LOCAL_OBJECT_SIZE) {
        mya_putln("mcc: codegen: bad aggregate local initializer");
        return -1;
    }
    rhs_size = codegen_lvalue_object_size(g, rhs);
    if (rhs_size != 0u && rhs_size < local->size) {
        mya_putln("mcc: codegen: aggregate local initializer size mismatch");
        return -1;
    }
    if (emit_lea_rax_local(g, local->offset) != 0 ||
        emit_push_rax(g) != 0 ||
        gen_lvalue_address(g, rhs) != 0 ||
        emit_mov_rsi_rax(g) != 0 ||
        emit_pop_rdi(g) != 0 ||
        emit_copy_bytes_rdi_from_rsi(g, local->size) != 0) {
        mya_putln("mcc: codegen: aggregate local initializer failed");
        return -1;
    }
    return emit_mov_rax_rdi(g);
}

static int gen_store_rax_to_lvalue(codegen_t* g, node_t* lhs) {
    uint32_t size = codegen_lvalue_object_size(g, lhs);

    if (size != 1u && size != 2u && size != 4u && size != 8u) {
        size = 8u;
    }
    if (emit_push_rax(g) != 0 ||
        gen_lvalue_address(g, lhs) != 0 ||
        emit_pop_rdx(g) != 0) {
        return -1;
    }
    return emit_store_rdx_to_mem_rax_sized(g, size);
}

static int collect_inline_asm_args(node_t* n, node_t** outs, uint32_t max_out, node_t** ins, uint32_t max_in) {
    node_t* arg = n ? n->args : NULL;
    uint32_t out_count = n ? n->field_offset : 0u;
    uint32_t in_count = n ? n->field_size : 0u;

    if (!n || out_count > max_out || in_count > max_in) {
        return -1;
    }
    for (uint32_t i = 0u; i < out_count; i++) {
        if (!arg) {
            return -1;
        }
        outs[i] = arg;
        arg = arg->next;
    }
    for (uint32_t i = 0u; i < in_count; i++) {
        if (!arg) {
            return -1;
        }
        ins[i] = arg;
        arg = arg->next;
    }
    return 0;
}

static int gen_inline_asm_builtin(codegen_t* g, node_t* n) {
    asm_builtin_kind_t kind = (asm_builtin_kind_t)n->val;
    node_t* outs[4];
    node_t* ins[4];

    for (uint32_t i = 0u; i < 4u; i++) {
        outs[i] = NULL;
        ins[i] = NULL;
    }

    if (collect_inline_asm_args(n, outs, 4u, ins, 4u) != 0) {
        return -1;
    }

    switch (kind) {
        case ASM_BUILTIN_OUTB_DX:
        case ASM_BUILTIN_OUTW_DX:
        case ASM_BUILTIN_OUTL_DX:
            if (gen_expr(g, ins[0]) != 0 ||
                emit_push_rax(g) != 0 ||
                gen_expr(g, ins[1]) != 0 ||
                emit_mov_rdx_rax(g) != 0 ||
                emit_pop_rax(g) != 0) {
                return -1;
            }
            if (kind == ASM_BUILTIN_OUTB_DX) {
                return emit_u8(g, 0xEE);
            }
            if (kind == ASM_BUILTIN_OUTW_DX) {
                return emit_u8(g, 0x66) || emit_u8(g, 0xEF);
            }
            return emit_u8(g, 0xEF);

        case ASM_BUILTIN_INB_DX:
        case ASM_BUILTIN_INW_DX:
        case ASM_BUILTIN_INL_DX:
            if (gen_expr(g, ins[0]) != 0 ||
                emit_mov_rdx_rax(g) != 0) {
                return -1;
            }
            if (kind == ASM_BUILTIN_INB_DX) {
                if (emit_u8(g, 0xEC) != 0) {
                    return -1;
                }
            } else if (kind == ASM_BUILTIN_INW_DX) {
                if (emit_u8(g, 0x66) != 0 || emit_u8(g, 0xED) != 0) {
                    return -1;
                }
            } else if (emit_u8(g, 0xED) != 0) {
                return -1;
            }
            return gen_store_rax_to_lvalue(g, outs[0]);

        case ASM_BUILTIN_MOV_CR3:
            if (gen_expr(g, ins[0]) != 0) {
                return -1;
            }
            return emit_u8(g, 0x48) || emit_u8(g, 0x0F) || emit_u8(g, 0x22) || emit_u8(g, 0xD8);

        case ASM_BUILTIN_INVLPG:
            if (gen_expr(g, ins[0]) != 0) {
                return -1;
            }
            return emit_u8(g, 0x0F) || emit_u8(g, 0x01) || emit_u8(g, 0x38);

        case ASM_BUILTIN_READ_RFLAGS:
        case ASM_BUILTIN_READ_RFLAGS_CLI:
            if (emit_u8(g, 0x9C) != 0 ||
                emit_pop_rax(g) != 0 ||
                gen_store_rax_to_lvalue(g, outs[0]) != 0) {
                return -1;
            }
            if (kind == ASM_BUILTIN_READ_RFLAGS_CLI) {
                return emit_u8(g, 0xFA);
            }
            return 0;

        case ASM_BUILTIN_WRMSR:
            if (gen_expr(g, ins[2]) != 0 ||
                emit_push_rax(g) != 0 ||
                gen_expr(g, ins[1]) != 0 ||
                emit_push_rax(g) != 0 ||
                gen_expr(g, ins[0]) != 0 ||
                emit_mov_rcx_rax(g) != 0 ||
                emit_pop_rax(g) != 0 ||
                emit_pop_rdx(g) != 0) {
                return -1;
            }
            return emit_u8(g, 0x0F) || emit_u8(g, 0x30);

        case ASM_BUILTIN_RDMSR:
            if (gen_expr(g, ins[0]) != 0 ||
                emit_mov_rcx_rax(g) != 0 ||
                emit_u8(g, 0x0F) != 0 ||
                emit_u8(g, 0x32) != 0 ||
                emit_push_rdx(g) != 0 ||
                gen_store_rax_to_lvalue(g, outs[0]) != 0 ||
                emit_pop_rax(g) != 0 ||
                gen_store_rax_to_lvalue(g, outs[1]) != 0) {
                return -1;
            }
            return 0;

        case ASM_BUILTIN_CPUID:
            if (gen_expr(g, ins[1]) != 0 ||
                emit_push_rax(g) != 0 ||
                gen_expr(g, ins[0]) != 0 ||
                emit_pop_rcx(g) != 0 ||
                emit_u8(g, 0x0F) != 0 ||
                emit_u8(g, 0xA2) != 0 ||
                emit_push_rdx(g) != 0 ||
                emit_push_rcx(g) != 0 ||
                emit_push_rbx(g) != 0 ||
                emit_push_rax(g) != 0 ||
                emit_pop_rax(g) != 0 ||
                gen_store_rax_to_lvalue(g, outs[0]) != 0 ||
                emit_pop_rax(g) != 0 ||
                gen_store_rax_to_lvalue(g, outs[1]) != 0 ||
                emit_pop_rax(g) != 0 ||
                gen_store_rax_to_lvalue(g, outs[2]) != 0 ||
                emit_pop_rax(g) != 0 ||
                gen_store_rax_to_lvalue(g, outs[3]) != 0) {
                return -1;
            }
            return 0;

        case ASM_BUILTIN_READ_CR2:
            if (emit_u8(g, 0x48) != 0 ||
                emit_u8(g, 0x0F) != 0 ||
                emit_u8(g, 0x20) != 0 ||
                emit_u8(g, 0xD0) != 0) {
                return -1;
            }
            return gen_store_rax_to_lvalue(g, outs[0]);

        case ASM_BUILTIN_READ_CS:
            if (emit_xor_ecx_ecx(g) != 0 ||
                emit_mov_rax_rcx(g) != 0 ||
                emit_u8(g, 0x8C) != 0 ||
                emit_u8(g, 0xC8) != 0) {
                return -1;
            }
            return gen_store_rax_to_lvalue(g, outs[0]);

        case ASM_BUILTIN_LGDT:
            if (gen_lvalue_address(g, ins[0]) != 0) {
                return -1;
            }
            return emit_u8(g, 0x0F) || emit_u8(g, 0x01) || emit_u8(g, 0x10);

        case ASM_BUILTIN_LIDT:
            if (gen_expr(g, ins[0]) != 0) {
                return -1;
            }
            return emit_u8(g, 0x0F) || emit_u8(g, 0x01) || emit_u8(g, 0x18);

        case ASM_BUILTIN_LTR:
            if (gen_expr(g, ins[0]) != 0) {
                return -1;
            }
            return emit_u8(g, 0x0F) || emit_u8(g, 0x00) || emit_u8(g, 0xD8);

        case ASM_BUILTIN_CLI:
            return emit_u8(g, 0xFA);
        case ASM_BUILTIN_STI:
            return emit_u8(g, 0xFB);
        case ASM_BUILTIN_HLT:
            return emit_u8(g, 0xF4);
        case ASM_BUILTIN_CLI_HLT:
            return emit_u8(g, 0xFA) || emit_u8(g, 0xF4);
        case ASM_BUILTIN_PAUSE:
            return emit_u8(g, 0xF3) || emit_u8(g, 0x90);
        default:
            return 0;
    }
}

static int gen_expr(codegen_t* g, node_t* n) {
    if (!n) {
        return -1;
    }

    switch (n->kind) {
        case ND_NUM:
            if ((n->uval >> 32u) != 0u) {
                return emit_mov_rax_imm64(g, n->uval);
            }
            return emit_mov_eax_imm(g, (uint32_t)n->uval);

        case ND_VAR:
            if (n->local_idx >= 0) {
                local_t* local;
                if ((uint32_t)n->local_idx >= g->local_count) {
                    return -1;
                }
                local = &g->locals[n->local_idx];
                if (local->is_array) {
                    return emit_lea_rax_local(g, local->offset);
                }
                return emit_load_rax_rbp_disp_sized(g, local->size, local->is_signed, -(int32_t)local->offset);
            }
            if (n->global_idx >= 0) {
                mcc_global_t* glob;
                if ((uint32_t)n->global_idx >= g->global_count) {
                    return -1;
                }
                glob = &g->globals[n->global_idx];
                if (glob->is_array) {
                    return emit_lea_rax_global(g, (uint32_t)n->global_idx);
                }
                return glob->is_signed
                    ? emit_mov_rax_global_signed(g, (uint32_t)n->global_idx)
                    : emit_mov_rax_global(g, (uint32_t)n->global_idx);
            }
            return -1;

        case ND_STR: {
            int idx = add_string_lit(g, n->str_data, n->str_len);
            if (idx < 0) {
                return -1;
            }
            if (emit_lea_rbx_rip_string(g, (uint32_t)idx) != 0) {
                return -1;
            }
            return emit_mov_rax_rbx(g);
        }

        case ND_FUNC_ADDR: {
            int func_idx = codegen_find_function(g, n->call_name);
            if (g->compile_only) {
                if (func_idx < 0 && codegen_add_external_symbol(g, n->call_name) < 0) {
                    return -1;
                }
                return emit_lea_rax_symbol(g, n->call_name);
            }
            if (func_idx < 0) {
                mya_puts("mcc: unknown function address target: ");
                mya_putln(n->call_name);
                return -1;
            }
            return emit_lea_rax_function_placeholder(g, (uint32_t)func_idx);
        }

        case ND_COMPOUND_LITERAL: {
            local_t* local;
            uint32_t elem_size = n->init_value_elem_size;
            uint32_t elem_count;
            uint32_t i = 0u;
            node_t* item = n->args;
            if (n->local_idx < 0 || (uint32_t)n->local_idx >= g->local_count) {
                return -1;
            }
            local = &g->locals[n->local_idx];
            if (elem_size != 1u && elem_size != 2u && elem_size != 4u && elem_size != 8u) {
                mya_putln("mcc: codegen: unsupported compound literal element size");
                return -1;
            }
            elem_count = local->size / elem_size;
            while (i < elem_count) {
                uint32_t byte_off = i * elem_size;
                if (item) {
                    if (gen_expr(g, item) != 0 ||
                        emit_push_rax(g) != 0) {
                        return -1;
                    }
                    item = item->next;
                } else if (emit_mov_eax_imm(g, 0u) != 0 ||
                           emit_push_rax(g) != 0) {
                    return -1;
                }
                if (emit_lea_rax_local(g, local->offset) != 0 ||
                    emit_pop_rdx(g) != 0) {
                    return -1;
                }
                if (elem_size == 1u) {
                    if (emit_mov_mem_rax_disp_dl(g, byte_off) != 0) {
                        return -1;
                    }
                } else if (elem_size == 2u) {
                    if (emit_mov_mem_rax_disp_dx(g, byte_off) != 0) {
                        return -1;
                    }
                } else if (elem_size == 4u) {
                    if (emit_mov_mem_rax_disp_edx(g, byte_off) != 0) {
                        return -1;
                    }
                } else if (emit_mov_mem_rax_disp_rdx(g, byte_off) != 0) {
                    return -1;
                }
                i++;
            }
            return emit_lea_rax_local(g, local->offset);
        }

        case ND_ASSIGN:
            if (!n->lhs) {
                return -1;
            }
            {
                uint32_t object_size = codegen_lvalue_object_size(g, n->lhs);
                if (object_size > 8u) {
                    return gen_aggregate_assign(g, n->lhs, n->rhs, object_size);
                }
            }
            if (n->lhs->kind == ND_VAR) {
                if (gen_expr(g, n->rhs) != 0) {
                    return -1;
                }
                if (n->lhs->local_idx >= 0 &&
                    (uint32_t)n->lhs->local_idx < g->local_count) {
                    return emit_store_rax_to_local_sized(g, &g->locals[n->lhs->local_idx]);
                }
                if (n->lhs->global_idx >= 0 &&
                    (uint32_t)n->lhs->global_idx < g->global_count) {
                    if (emit_mov_rdx_rax(g) != 0) {
                        return -1;
                    }
                    return emit_mov_global_rdx(g, (uint32_t)n->lhs->global_idx);
                }
                return -1;
            }
            if (n->lhs->kind == ND_INDEX) {
                uint32_t elem_size = codegen_lvalue_object_size(g, n->lhs);
                if (elem_size != 1u && elem_size != 2u && elem_size != 4u && elem_size != 8u) {
                    mya_putln("mcc: codegen: indexed assignment element size unsupported");
                    return -1;
                }
                if (gen_expr(g, n->rhs) != 0 ||
                    emit_push_rax(g) != 0 ||
                    gen_index_address(g, n->lhs) != 0 ||
                    emit_pop_rdx(g) != 0) {
                    return -1;
                }
                if (elem_size == 1u) {
                    if (emit_mov_mem_rax_disp_dl(g, 0u) != 0) {
                        return -1;
                    }
                } else if (elem_size == 2u) {
                    if (emit_mov_mem_rax_disp_dx(g, 0u) != 0) {
                        return -1;
                    }
                } else if (elem_size == 4u) {
                    if (emit_mov_mem_rax_disp_edx(g, 0u) != 0) {
                        return -1;
                    }
                } else if (emit_mov_mem_rax_disp_rdx(g, 0u) != 0) {
                    return -1;
                }
                return emit_mov_rax_rdx(g);
            }
            if (n->lhs->kind == ND_FIELD && n->lhs->lhs) {
                local_t* local;
                uint32_t field_disp = n->lhs->field_offset;
                if (n->lhs->field_size != 1u && n->lhs->field_size != 2u &&
                    n->lhs->field_size != 4u && n->lhs->field_size != 8u) {
                    mya_putln("mcc: codegen: field assignment requires a scalar field");
                    return -1;
                }
                if (gen_expr(g, n->rhs) != 0 ||
                    emit_push_rax(g) != 0 ||
                    gen_field_address(g, n->lhs) != 0) {
                    return -1;
                }
                if (g_mcc_trace_verbose) {
                    mya_putln("mcc: trace: assign field address ok");
                }
                if (emit_pop_rdx(g) != 0) {
                    return -1;
                }
                if (g_mcc_trace_verbose) {
                    mya_putln("mcc: trace: assign field value pop ok");
                }
                if (n->lhs->field_size == 1u) {
                    if (emit_mov_mem_rax_disp_dl(g, 0u) != 0) {
                        return -1;
                    }
                } else if (n->lhs->field_size == 2u) {
                    if (emit_mov_mem_rax_disp_dx(g, 0u) != 0) {
                        return -1;
                    }
                } else if (n->lhs->field_size == 4u) {
                    if (emit_mov_mem_rax_disp_edx(g, 0u) != 0) {
                        return -1;
                    }
                } else if (emit_mov_mem_rax_disp_rdx(g, 0u) != 0) {
                    return -1;
                }
                return emit_mov_rax_rdx(g);
                if (gen_expr(g, n->rhs) != 0 || emit_push_rax(g) != 0) {
                    return -1;
                }
                if (n->lhs->lhs->kind == ND_VAR &&
                    n->lhs->lhs->local_idx >= 0 &&
                    (uint32_t)n->lhs->lhs->local_idx < g->local_count) {
                    local = &g->locals[n->lhs->lhs->local_idx];
                    if (local->pointer_level > 0u) {
                        if (local->elem_size == 0u ||
                            field_disp + n->lhs->field_size < field_disp ||
                            field_disp + n->lhs->field_size > local->elem_size ||
                            emit_mov_eax_local(g, local->offset) != 0) {
                            mya_putln("mcc: codegen: pointer field assignment bounds failed");
                            return -1;
                        }
                    } else {
                        if (field_disp + n->lhs->field_size < field_disp ||
                            field_disp + n->lhs->field_size > local->size ||
                            emit_lea_rax_local(g, local->offset) != 0) {
                            mya_putln("mcc: codegen: field assignment bounds failed");
                            return -1;
                        }
                    }
                } else if (n->lhs->lhs->kind == ND_INDEX && n->lhs->lhs->lhs &&
                           n->lhs->lhs->lhs->kind == ND_VAR &&
                           n->lhs->lhs->lhs->local_idx >= 0 &&
                           (uint32_t)n->lhs->lhs->lhs->local_idx < g->local_count) {
                    local = &g->locals[n->lhs->lhs->lhs->local_idx];
                    if ((!local->is_array && local->pointer_level == 0u) || local->elem_size == 0u ||
                        field_disp + n->lhs->field_size < field_disp ||
                        field_disp + n->lhs->field_size > local->elem_size) {
                        mya_putln("mcc: codegen: field array assignment bounds failed");
                        return -1;
                    }
                    if (gen_expr(g, n->lhs->lhs->rhs) != 0 ||
                        emit_imul_ecx_eax_imm(g, local->elem_size) != 0) {
                        return -1;
                    }
                    if (local->is_array) {
                        if (emit_lea_rax_local(g, local->offset) != 0) {
                            return -1;
                        }
                    } else if (emit_mov_eax_local(g, local->offset) != 0) {
                        return -1;
                    }
                    if (emit_add_rax_rcx(g) != 0) {
                        return -1;
                    }
                } else if (n->lhs->lhs->kind == ND_VAR &&
                           n->lhs->lhs->global_idx >= 0 &&
                           (uint32_t)n->lhs->lhs->global_idx < g->global_count) {
                    mcc_global_t* glob = &g->globals[n->lhs->lhs->global_idx];
                    if (glob->is_array ||
                        field_disp + n->lhs->field_size < field_disp ||
                        field_disp + n->lhs->field_size > glob->size ||
                        emit_lea_rax_global(g, (uint32_t)n->lhs->lhs->global_idx) != 0) {
                        mya_putln("mcc: codegen: global field assignment bounds failed");
                        return -1;
                    }
                } else if (n->lhs->lhs->kind == ND_INDEX && n->lhs->lhs->lhs &&
                           n->lhs->lhs->lhs->kind == ND_VAR &&
                           n->lhs->lhs->lhs->global_idx >= 0 &&
                           (uint32_t)n->lhs->lhs->lhs->global_idx < g->global_count) {
                    mcc_global_t* glob = &g->globals[n->lhs->lhs->lhs->global_idx];
                    if (!glob->is_array || glob->elem_size == 0u ||
                        field_disp + n->lhs->field_size < field_disp ||
                        field_disp + n->lhs->field_size > glob->elem_size) {
                        mya_putln("mcc: codegen: global field array assignment bounds failed");
                        return -1;
                    }
                    if (gen_expr(g, n->lhs->lhs->rhs) != 0 ||
                        emit_imul_ecx_eax_imm(g, glob->elem_size) != 0 ||
                        emit_lea_rax_global(g, (uint32_t)n->lhs->lhs->lhs->global_idx) != 0 ||
                        emit_add_rax_rcx(g) != 0) {
                        return -1;
                    }
                } else {
                    mya_putln("mcc: codegen: field assignment base unsupported");
                    return -1;
                }
                if (emit_pop_rdx(g) != 0) {
                    return -1;
                }
                if (n->lhs->field_size == 1u) {
                    if (emit_mov_mem_rax_disp_dl(g, field_disp) != 0) {
                        return -1;
                    }
                } else if (n->lhs->field_size == 2u) {
                    if (emit_mov_mem_rax_disp_dx(g, field_disp) != 0) {
                        return -1;
                    }
                } else if (n->lhs->field_size == 4u) {
                    if (emit_mov_mem_rax_disp_edx(g, field_disp) != 0) {
                        return -1;
                    }
                } else if (emit_mov_mem_rax_disp_rdx(g, field_disp) != 0) {
                    return -1;
                }
                return emit_mov_rax_rdx(g);
            }
            if (n->lhs->kind == ND_INDEX && n->lhs->lhs &&
                n->lhs->lhs->kind == ND_FIELD) {
                node_t* field = n->lhs->lhs;
                uint32_t elem_size = field->field_elem_size == 0u ? 1u : field->field_elem_size;
                if (!field->field_is_array && field->field_pointer_level == 0u) {
                    mya_putln("mcc: codegen: indexed field assignment requires an array or pointer field");
                    return -1;
                }
                if (elem_size != 1u && elem_size != 2u && elem_size != 4u && elem_size != 8u) {
                    mya_putln("mcc: codegen: indexed field assignment element size unsupported");
                    return -1;
                }
                if (gen_expr(g, n->rhs) != 0 ||
                    emit_push_rax(g) != 0 ||
                    gen_expr(g, field) != 0 ||
                    emit_push_rax(g) != 0 ||
                    gen_expr(g, n->lhs->rhs) != 0 ||
                    emit_mov_ecx_eax(g) != 0 ||
                    emit_pop_rax(g) != 0 ||
                    emit_pop_rdx(g) != 0) {
                    return -1;
                }
                if (elem_size == 1u) {
                    if (emit_mov_mem_rax_rcx1_dl(g) != 0) {
                        return -1;
                    }
                } else if (elem_size == 2u) {
                    if (emit_mov_mem_rax_rcx2_dx(g) != 0) {
                        return -1;
                    }
                } else if (elem_size == 4u) {
                    if (emit_mov_mem_rax_rcx4_edx(g) != 0) {
                        return -1;
                    }
                } else if (emit_mov_mem_rax_rcx8_rdx(g) != 0) {
                    return -1;
                }
                return emit_mov_rax_rdx(g);
            }
            if (n->lhs->kind == ND_INDEX && n->lhs->lhs && n->lhs->lhs->kind == ND_VAR &&
                n->lhs->lhs->local_idx >= 0 &&
                (uint32_t)n->lhs->lhs->local_idx < g->local_count &&
                (g->locals[n->lhs->lhs->local_idx].is_array ||
                 g->locals[n->lhs->lhs->local_idx].pointer_level > 0u)) {
                local_t* local = &g->locals[n->lhs->lhs->local_idx];
                uint32_t elem_size = (n->lhs->lhs->field_pointer_level > 0u && n->lhs->lhs->field_elem_size != 0u)
                    ? n->lhs->lhs->field_elem_size
                    : local->elem_size;
                if (gen_expr(g, n->rhs) != 0 ||
                    emit_push_rax(g) != 0 ||
                    gen_expr(g, n->lhs->rhs) != 0 ||
                    emit_mov_ecx_eax(g) != 0) {
                    return -1;
                }
                if (local->is_array) {
                    if (emit_lea_rax_local(g, local->offset) != 0) {
                        return -1;
                    }
                } else if (emit_mov_eax_local(g, local->offset) != 0) {
                    return -1;
                }
                if (emit_pop_rdx(g) != 0) {
                    return -1;
                }
                if (elem_size == 1u) {
                    if (emit_mov_mem_rax_rcx1_dl(g) != 0) {
                        return -1;
                    }
                } else if (elem_size == 2u) {
                    if (emit_mov_mem_rax_rcx2_dx(g) != 0) {
                        return -1;
                    }
                } else if (elem_size == 4u) {
                    if (emit_mov_mem_rax_rcx4_edx(g) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_mov_mem_rax_rcx8_rdx(g) != 0) {
                        return -1;
                    }
                }
                return emit_mov_rax_rdx(g);
            }
            if (n->lhs->kind == ND_INDEX && n->lhs->lhs && n->lhs->lhs->kind == ND_VAR &&
                n->lhs->lhs->global_idx >= 0 &&
                (uint32_t)n->lhs->lhs->global_idx < g->global_count &&
                g->globals[n->lhs->lhs->global_idx].is_array) {
                mcc_global_t* glob = &g->globals[n->lhs->lhs->global_idx];
                uint32_t elem_size = (n->lhs->lhs->field_pointer_level > 0u && n->lhs->lhs->field_elem_size != 0u)
                    ? n->lhs->lhs->field_elem_size
                    : glob->elem_size;
                if (gen_expr(g, n->rhs) != 0 ||
                    emit_push_rax(g) != 0 ||
                    gen_expr(g, n->lhs->rhs) != 0 ||
                    emit_mov_ecx_eax(g) != 0 ||
                    emit_lea_rax_global(g, (uint32_t)n->lhs->lhs->global_idx) != 0 ||
                    emit_pop_rdx(g) != 0) {
                    return -1;
                }
                if (elem_size == 1u) {
                    if (emit_mov_mem_rax_rcx1_dl(g) != 0) {
                        return -1;
                    }
                } else if (elem_size == 2u) {
                    if (emit_mov_mem_rax_rcx2_dx(g) != 0) {
                        return -1;
                    }
                } else if (elem_size == 4u) {
                    if (emit_mov_mem_rax_rcx4_edx(g) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_mov_mem_rax_rcx8_rdx(g) != 0) {
                        return -1;
                    }
                }
                return emit_mov_rax_rdx(g);
            }
            if (n->lhs->kind == ND_DEREF && n->lhs->lhs) {
                uint32_t size = codegen_lvalue_object_size(g, n->lhs);
                if (size != 1u && size != 2u && size != 4u && size != 8u) {
                    mya_putln("mcc: codegen: dereference assignment size unsupported");
                    return -1;
                }
                if (gen_expr(g, n->rhs) != 0 ||
                    emit_push_rax(g) != 0 ||
                    gen_expr(g, n->lhs->lhs) != 0 ||
                    emit_pop_rdx(g) != 0 ||
                    emit_store_rdx_to_mem_rax_sized(g, size) != 0) {
                    return -1;
                }
                return emit_mov_rax_rdx(g);
            }
            return -1;

        case ND_NEG:
            if (gen_expr(g, n->lhs) != 0) {
                return -1;
            }
            return emit_u8(g, 0x48) || emit_u8(g, 0xF7) || emit_u8(g, 0xD8);

        case ND_NOT:
            if (gen_expr(g, n->lhs) != 0) {
                return -1;
            }
            if (emit_test_rax_rax(g) != 0) {
                return -1;
            }
            return emit_setcc(g, 0x94);

        case ND_BITNOT:
            if (gen_expr(g, n->lhs) != 0) {
                return -1;
            }
            return emit_u8(g, 0x48) || emit_u8(g, 0xF7) || emit_u8(g, 0xD0);

        case ND_DEREF:
            if (gen_expr(g, n->lhs) != 0) {
                return -1;
            }
            {
                uint32_t size = codegen_lvalue_object_size(g, n);
                if (size == 0u) {
                    size = 8u;
                }
                if (size > 8u) {
                    return 0;
                }
                return emit_load_rax_mem_rax_disp_sized(g, size, n->field_is_signed, 0u);
            }

        case ND_FIELD: {
            local_t* local;
            int32_t disp;
            if (!n->lhs) {
                mya_putln("mcc: codegen: field base failed");
                return -1;
            }
            if (n->field_is_array) {
                return gen_field_address(g, n);
            }
            if (n->lhs->kind == ND_VAR) {
                if (n->lhs->local_idx >= 0 && (uint32_t)n->lhs->local_idx < g->local_count) {
                    local = &g->locals[n->lhs->local_idx];
                    if (local->pointer_level > 0u) {
                        if (local->elem_size == 0u ||
                            n->field_offset + n->field_size < n->field_offset ||
                            n->field_offset + n->field_size > local->elem_size ||
                            emit_mov_eax_local(g, local->offset) != 0) {
                            mya_putln("mcc: codegen: pointer field bounds failed");
                            return -1;
                        }
                        return emit_load_field_mem_rax(g, n);
                    }
                    if (n->field_offset + n->field_size < n->field_offset ||
                        n->field_offset + n->field_size > local->size) {
                        mya_putln("mcc: codegen: field bounds failed");
                        return -1;
                    }
                    disp = -(local->offset - (int32_t)n->field_offset);
                    return emit_load_field_rbp(g, n, disp);
                }
                if (n->lhs->global_idx >= 0 && (uint32_t)n->lhs->global_idx < g->global_count) {
                    mcc_global_t* glob = &g->globals[n->lhs->global_idx];
                    if (glob->pointer_level > 0u) {
                        if (glob->elem_size == 0u ||
                            n->field_offset + n->field_size < n->field_offset ||
                            n->field_offset + n->field_size > glob->elem_size ||
                            emit_mov_rax_global(g, (uint32_t)n->lhs->global_idx) != 0) {
                            mya_putln("mcc: codegen: global pointer field bounds failed");
                            return -1;
                        }
                        return emit_load_field_mem_rax(g, n);
                    }
                    if (glob->is_array ||
                        n->field_offset + n->field_size < n->field_offset ||
                        n->field_offset + n->field_size > glob->size ||
                        emit_lea_rax_global(g, (uint32_t)n->lhs->global_idx) != 0) {
                        mya_putln("mcc: codegen: global field bounds failed");
                        return -1;
                    }
                    return emit_load_field_mem_rax(g, n);
                }
                mya_putln("mcc: codegen: field variable failed");
                return -1;
            }
            if (n->lhs->kind == ND_INDEX && n->lhs->lhs && n->lhs->lhs->kind == ND_VAR &&
                n->lhs->lhs->global_idx >= 0 &&
                (uint32_t)n->lhs->lhs->global_idx < g->global_count) {
                mcc_global_t* glob = &g->globals[n->lhs->lhs->global_idx];
                if (n->lhs->field_pointer_level > 0u && n->lhs->field_elem_size != 0u) {
                    if (n->field_offset + n->field_size < n->field_offset ||
                        n->field_offset + n->field_size > n->lhs->field_elem_size ||
                        gen_expr(g, n->lhs) != 0) {
                        mya_putln("mcc: codegen: indexed pointer field bounds failed");
                        return -1;
                    }
                    return emit_load_field_mem_rax(g, n);
                }
                if (!glob->is_array || glob->elem_size == 0u ||
                    n->field_offset + n->field_size < n->field_offset ||
                    n->field_offset + n->field_size > glob->elem_size) {
                    mya_putln("mcc: codegen: global field array bounds failed");
                    return -1;
                }
                if (gen_expr(g, n->lhs->rhs) != 0 ||
                    emit_imul_ecx_eax_imm(g, glob->elem_size) != 0 ||
                    emit_lea_rax_global(g, (uint32_t)n->lhs->lhs->global_idx) != 0 ||
                    emit_add_rax_rcx(g) != 0) {
                    return -1;
                }
                return emit_load_field_mem_rax(g, n);
            }
            if (n->lhs->kind == ND_INDEX && n->lhs->lhs && n->lhs->lhs->kind == ND_VAR &&
                n->lhs->lhs->local_idx >= 0 &&
                (uint32_t)n->lhs->lhs->local_idx < g->local_count) {
                local = &g->locals[n->lhs->lhs->local_idx];
                if (n->lhs->field_pointer_level > 0u && n->lhs->field_elem_size != 0u) {
                    if (n->field_offset + n->field_size < n->field_offset ||
                        n->field_offset + n->field_size > n->lhs->field_elem_size ||
                        gen_expr(g, n->lhs) != 0) {
                        mya_putln("mcc: codegen: indexed pointer field bounds failed");
                        return -1;
                    }
                    return emit_load_field_mem_rax(g, n);
                }
                if ((!local->is_array && local->pointer_level == 0u) || local->elem_size == 0u ||
                    n->field_offset + n->field_size < n->field_offset ||
                    n->field_offset + n->field_size > local->elem_size) {
                    mya_putln("mcc: codegen: field array bounds failed");
                    return -1;
                }
                if (gen_expr(g, n->lhs->rhs) != 0 ||
                    emit_imul_ecx_eax_imm(g, local->elem_size) != 0) {
                    return -1;
                }
                if (local->is_array) {
                    if (emit_lea_rax_local(g, local->offset) != 0) {
                        return -1;
                    }
                } else if (emit_mov_eax_local(g, local->offset) != 0) {
                    return -1;
                }
                if (emit_add_rax_rcx(g) != 0) {
                    return -1;
                }
                return emit_load_field_mem_rax(g, n);
            }
            if (n->lhs->kind == ND_INDEX && n->lhs->lhs && n->lhs->lhs->kind == ND_FIELD) {
                if (gen_index_address(g, n->lhs) != 0) {
                    return -1;
                }
                return emit_load_field_mem_rax(g, n);
            }
            if (n->lhs->kind == ND_FIELD) {
                if (gen_expr(g, n->lhs) != 0) {
                    return -1;
                }
                return emit_load_field_mem_rax(g, n);
            }
            if (n->lhs->field_pointer_level > 0u && n->lhs->field_elem_size != 0u) {
                if (n->field_offset + n->field_size < n->field_offset ||
                    n->field_offset + n->field_size > n->lhs->field_elem_size ||
                    gen_expr(g, n->lhs) != 0) {
                    mya_putln("mcc: codegen: expression pointer field bounds failed");
                    return -1;
                }
                return emit_load_field_mem_rax(g, n);
            }
            mya_putln("mcc: codegen: field base unsupported");
            return -1;
        }

        case ND_CALL:
            return gen_call_expr(g, n);

        case ND_CALL_PTR:
            return gen_call_ptr_expr(g, n);

        case ND_INDEX:
            {
                uint32_t elem_size = codegen_lvalue_object_size(g, n);
                if (elem_size != 0u) {
                    if (gen_index_address(g, n) != 0) {
                        return -1;
                    }
                    if (elem_size > 8u) {
                        return 0;
                    }
                    return emit_load_rax_mem_rax_disp_sized(g, elem_size, n->field_is_signed, 0u);
                }
            }
            if (n->lhs && n->lhs->kind == ND_VAR && n->lhs->local_idx >= 0 &&
                (uint32_t)n->lhs->local_idx < g->local_count) {
                local_t* local = &g->locals[n->lhs->local_idx];
                uint32_t elem_size = (n->lhs->field_pointer_level > 0u && n->lhs->field_elem_size != 0u)
                    ? n->lhs->field_elem_size
                    : local->elem_size;
                if ((!local->is_array && local->pointer_level == 0u) || local->elem_size == 0u) {
                    mya_putln("mcc: local index requires an array or pointer");
                    return -1;
                }
                if (gen_index_address(g, n) != 0) {
                    return -1;
                }
                if (elem_size > 8u) {
                    return 0;
                }
                if (elem_size == 1u) {
                    return emit_movzx_eax_mem_rax_disp(g, 0u);
                }
                if (elem_size == 2u) {
                    return emit_movzx_eax_word_mem_rax_disp(g, 0u);
                }
                if (elem_size == 4u) {
                    return emit_mov_eax_mem_rax_disp(g, 0u);
                }
                return emit_mov_rax_mem_rax_disp(g, 0u);
            }
            if (n->lhs && n->lhs->kind == ND_VAR && n->lhs->global_idx >= 0 &&
                (uint32_t)n->lhs->global_idx < g->global_count) {
                mcc_global_t* glob = &g->globals[n->lhs->global_idx];
                uint32_t elem_size = (n->lhs->field_pointer_level > 0u && n->lhs->field_elem_size != 0u)
                    ? n->lhs->field_elem_size
                    : glob->elem_size;
                if (!glob->is_array && glob->pointer_level == 0u) {
                    mya_putln("mcc: global index requires an array or pointer");
                    return -1;
                }
                if (gen_index_address(g, n) != 0) {
                    return -1;
                }
                if (elem_size > 8u) {
                    return 0;
                }
                if (elem_size == 1u) {
                    return emit_movzx_eax_mem_rax_disp(g, 0u);
                }
                if (elem_size == 2u) {
                    return emit_movzx_eax_word_mem_rax_disp(g, 0u);
                }
                if (elem_size == 4u) {
                    return emit_mov_eax_mem_rax_disp(g, 0u);
                }
                return emit_mov_rax_mem_rax_disp(g, 0u);
            }
            if (n->lhs && n->lhs->kind == ND_FIELD &&
                (n->lhs->field_is_array || n->lhs->field_pointer_level > 0u ||
                 n->lhs->field_size > 8u)) {
                uint32_t elem_size = n->lhs->field_elem_size == 0u ? 1u : n->lhs->field_elem_size;
                if (gen_index_address(g, n) != 0) {
                    return -1;
                }
                if (elem_size > 8u) {
                    return 0;
                }
                if (elem_size == 1u) {
                    return emit_movzx_eax_mem_rax_disp(g, 0u);
                }
                if (elem_size == 2u) {
                    return emit_movzx_eax_word_mem_rax_disp(g, 0u);
                }
                if (elem_size == 4u) {
                    return emit_mov_eax_mem_rax_disp(g, 0u);
                }
                return emit_mov_rax_mem_rax_disp(g, 0u);
            }
            if (gen_expr(g, n->lhs) != 0 || emit_push_rax(g) != 0 ||
                gen_expr(g, n->rhs) != 0 || emit_mov_ecx_eax(g) != 0 ||
                emit_pop_rax(g) != 0) {
                return -1;
            }
            return emit_mov_rax_mem_rax_rcx8(g);

        case ND_POST_INC:
        case ND_POST_DEC:
            if (!n->lhs) {
                mya_putln("mcc: postfix ++/-- missing operand");
                return -1;
            }
            if (g_mcc_trace_verbose) {
                mya_puts("mcc: trace: post ");
                mya_put_u32((uint32_t)n->kind);
                mya_puts(" lhs=");
                mya_put_u32((uint32_t)n->lhs->kind);
                mya_puts(" local=");
                mya_put_u32((uint32_t)n->lhs->local_idx);
                mya_puts(" global=");
                mya_put_u32((uint32_t)n->lhs->global_idx);
                mya_puts("\n");
            }
            if (n->lhs->kind == ND_VAR && n->lhs->local_idx >= 0 &&
                (uint32_t)n->lhs->local_idx < g->local_count) {
                local_t* local = &g->locals[n->lhs->local_idx];
                if (emit_load_rax_rbp_disp_sized(g, local->size, local->is_signed, -(int32_t)local->offset) != 0) {
                    return -1;
                }
                if (emit_push_rax(g) != 0) {
                    return -1;
                }
                if (n->kind == ND_POST_INC) {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC0) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xE8) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                }
                if (emit_store_rax_to_local_sized(g, local) != 0) {
                    return -1;
                }
                return emit_pop_rax(g);
            }
            if (n->lhs->kind == ND_VAR && n->lhs->global_idx >= 0 &&
                (uint32_t)n->lhs->global_idx < g->global_count &&
                !g->globals[n->lhs->global_idx].is_array) {
                if (emit_mov_rax_global(g, (uint32_t)n->lhs->global_idx) != 0 ||
                    emit_push_rax(g) != 0) {
                    return -1;
                }
                if (n->kind == ND_POST_INC) {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC0) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xE8) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                }
                if (emit_mov_rdx_rax(g) != 0 ||
                    emit_mov_global_rdx(g, (uint32_t)n->lhs->global_idx) != 0) {
                    return -1;
                }
                return emit_pop_rax(g);
            }
            if (n->lhs->kind == ND_INDEX) {
                uint32_t size = codegen_lvalue_object_size(g, n->lhs);
                if (size != 1u && size != 2u && size != 4u && size != 8u) {
                    mya_putln("mcc: postfix ++/-- indexed value size unsupported");
                    return -1;
                }
                if (gen_lvalue_address(g, n->lhs) != 0 ||
                    emit_push_rax(g) != 0 ||
                    emit_load_rax_mem_rax_disp_sized(g, size, n->lhs->field_is_signed, 0u) != 0 ||
                    emit_push_rax(g) != 0) {
                    return -1;
                }
                if (n->kind == ND_POST_INC) {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC0) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xE8) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                }
                if (emit_mov_rdx_rax(g) != 0 ||
                    emit_pop_rax(g) != 0 ||
                    emit_pop_rcx(g) != 0 ||
                    emit_store_rdx_to_mem_rcx_sized(g, size) != 0) {
                    return -1;
                }
                return 0;
            }
            if (n->lhs->kind == ND_DEREF && n->lhs->lhs) {
                uint32_t size = codegen_lvalue_object_size(g, n->lhs);
                if (size != 1u && size != 2u && size != 4u && size != 8u) {
                    mya_putln("mcc: postfix ++/-- dereference size unsupported");
                    return -1;
                }
                if (gen_lvalue_address(g, n->lhs) != 0 ||
                    emit_push_rax(g) != 0 ||
                    emit_load_rax_mem_rax_disp_sized(g, size, n->lhs->field_is_signed, 0u) != 0 ||
                    emit_push_rax(g) != 0) {
                    return -1;
                }
                if (n->kind == ND_POST_INC) {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC0) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xE8) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                }
                if (emit_mov_rdx_rax(g) != 0 ||
                    emit_pop_rax(g) != 0 ||
                    emit_pop_rcx(g) != 0 ||
                    emit_store_rdx_to_mem_rcx_sized(g, size) != 0) {
                    return -1;
                }
                return 0;
            }
            if (n->lhs->kind == ND_FIELD) {
                if (n->lhs->field_size != 1u && n->lhs->field_size != 2u &&
                    n->lhs->field_size != 4u && n->lhs->field_size != 8u) {
                    mya_putln("mcc: postfix ++/-- field requires a scalar field");
                    return -1;
                }
                if (gen_field_address(g, n->lhs) != 0 ||
                    emit_push_rax(g) != 0) {
                    return -1;
                }
                if (n->lhs->field_size == 1u) {
                    if (emit_movzx_eax_mem_rax_disp(g, 0u) != 0) {
                        return -1;
                    }
                } else if (n->lhs->field_size == 2u) {
                    if (emit_movzx_eax_word_mem_rax_disp(g, 0u) != 0) {
                        return -1;
                    }
                } else if (n->lhs->field_size == 4u) {
                    if (emit_mov_eax_mem_rax_disp(g, 0u) != 0) {
                        return -1;
                    }
                } else if (emit_mov_rax_mem_rax_disp(g, 0u) != 0) {
                    return -1;
                }
                if (emit_push_rax(g) != 0) {
                    return -1;
                }
                if (n->kind == ND_POST_INC) {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC0) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xE8) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                }
                if (emit_mov_rdx_rax(g) != 0 ||
                    emit_pop_rax(g) != 0 ||
                    emit_pop_rcx(g) != 0) {
                    return -1;
                }
                if (n->lhs->field_size == 1u) {
                    if (emit_mov_mem_rcx_dl(g) != 0) {
                        return -1;
                    }
                } else if (n->lhs->field_size == 2u) {
                    if (emit_mov_mem_rcx_dx(g) != 0) {
                        return -1;
                    }
                } else if (n->lhs->field_size == 4u) {
                    if (emit_mov_mem_rcx_edx(g) != 0) {
                        return -1;
                    }
                } else if (emit_mov_mem_rcx_rdx(g) != 0) {
                    return -1;
                }
                return 0;
            }
            mya_putln("mcc: postfix ++/-- currently requires a local variable or pointer dereference");
            return -1;

        case ND_PRE_INC:
        case ND_PRE_DEC:
            if (!n->lhs) {
                mya_putln("mcc: prefix ++/-- missing operand");
                return -1;
            }
            if (n->lhs->kind == ND_VAR && n->lhs->local_idx >= 0 &&
                (uint32_t)n->lhs->local_idx < g->local_count) {
                local_t* local = &g->locals[n->lhs->local_idx];
                if (emit_load_rax_rbp_disp_sized(g, local->size, local->is_signed, -(int32_t)local->offset) != 0) {
                    return -1;
                }
                if (n->kind == ND_PRE_INC) {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC0) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xE8) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                }
                return emit_store_rax_to_local_sized(g, local);
            }
            if (n->lhs->kind == ND_VAR && n->lhs->global_idx >= 0 &&
                (uint32_t)n->lhs->global_idx < g->global_count &&
                !g->globals[n->lhs->global_idx].is_array) {
                if (emit_mov_rax_global(g, (uint32_t)n->lhs->global_idx) != 0) {
                    return -1;
                }
                if (n->kind == ND_PRE_INC) {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC0) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xE8) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                }
                if (emit_mov_rdx_rax(g) != 0 ||
                    emit_mov_global_rdx(g, (uint32_t)n->lhs->global_idx) != 0) {
                    return -1;
                }
                return 0;
            }
            if (n->lhs->kind == ND_INDEX) {
                uint32_t size = codegen_lvalue_object_size(g, n->lhs);
                if (size != 1u && size != 2u && size != 4u && size != 8u) {
                    mya_putln("mcc: prefix ++/-- indexed value size unsupported");
                    return -1;
                }
                if (gen_lvalue_address(g, n->lhs) != 0 ||
                    emit_push_rax(g) != 0 ||
                    emit_load_rax_mem_rax_disp_sized(g, size, n->lhs->field_is_signed, 0u) != 0) {
                    return -1;
                }
                if (n->kind == ND_PRE_INC) {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC0) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xE8) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                }
                if (emit_mov_rdx_rax(g) != 0 ||
                    emit_pop_rcx(g) != 0 ||
                    emit_store_rdx_to_mem_rcx_sized(g, size) != 0) {
                    return -1;
                }
                return emit_mov_rax_rdx(g);
            }
            if (n->lhs->kind == ND_DEREF && n->lhs->lhs) {
                uint32_t size = codegen_lvalue_object_size(g, n->lhs);
                if (size != 1u && size != 2u && size != 4u && size != 8u) {
                    mya_putln("mcc: prefix ++/-- dereference size unsupported");
                    return -1;
                }
                if (gen_lvalue_address(g, n->lhs) != 0 ||
                    emit_push_rax(g) != 0 ||
                    emit_load_rax_mem_rax_disp_sized(g, size, n->lhs->field_is_signed, 0u) != 0) {
                    return -1;
                }
                if (n->kind == ND_PRE_INC) {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xC0) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                } else {
                    if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x83) != 0 || emit_u8(g, 0xE8) != 0 || emit_u8(g, 0x01) != 0) {
                        return -1;
                    }
                }
                if (emit_mov_rdx_rax(g) != 0 ||
                    emit_pop_rcx(g) != 0 ||
                    emit_store_rdx_to_mem_rcx_sized(g, size) != 0) {
                    return -1;
                }
                return emit_mov_rax_rdx(g);
            }
            mya_putln("mcc: prefix ++/-- currently requires a scalar local or global variable");
            return -1;

        case ND_ADDR:
            if (!n->lhs) {
                mya_putln("mcc: address-of missing operand");
                return -1;
            }
            if (n->lhs->kind == ND_VAR && n->lhs->local_idx >= 0 &&
                (uint32_t)n->lhs->local_idx < g->local_count) {
                return emit_lea_rax_local(g, g->locals[n->lhs->local_idx].offset);
            }
            if (n->lhs->kind == ND_VAR && n->lhs->global_idx >= 0 &&
                (uint32_t)n->lhs->global_idx < g->global_count) {
                return emit_lea_rax_global(g, (uint32_t)n->lhs->global_idx);
            }
            if (n->lhs->kind == ND_FUNC_ADDR) {
                return gen_expr(g, n->lhs);
            }
            if (n->lhs->kind == ND_INDEX) {
                return gen_index_address(g, n->lhs);
            }
            if (n->lhs->kind == ND_INDEX && n->lhs->lhs && n->lhs->lhs->kind == ND_VAR &&
                n->lhs->lhs->local_idx >= 0 &&
                (uint32_t)n->lhs->lhs->local_idx < g->local_count) {
                local_t* local = &g->locals[n->lhs->lhs->local_idx];
                if (!local->is_array && local->pointer_level == 0u) {
                    mya_putln("mcc: address-of indexed value requires an array or pointer");
                    return -1;
                }
                if (gen_expr(g, n->lhs->rhs) != 0) {
                    return -1;
                }
                if (local->elem_size == 1u) {
                    if (emit_mov_ecx_eax(g) != 0) {
                        return -1;
                    }
                } else if (emit_imul_ecx_eax_imm(g, local->elem_size) != 0) {
                    return -1;
                }
                if (local->is_array) {
                    if (emit_lea_rax_local(g, local->offset) != 0) {
                        return -1;
                    }
                } else if (emit_mov_eax_local(g, local->offset) != 0) {
                    return -1;
                }
                return emit_add_rax_rcx(g);
            }
            if (n->lhs->kind == ND_INDEX && n->lhs->lhs && n->lhs->lhs->kind == ND_VAR &&
                n->lhs->lhs->global_idx >= 0 &&
                (uint32_t)n->lhs->lhs->global_idx < g->global_count) {
                mcc_global_t* glob = &g->globals[n->lhs->lhs->global_idx];
                if (!glob->is_array || glob->elem_size == 0u) {
                    mya_putln("mcc: address-of global index requires an array");
                    return -1;
                }
                if (gen_expr(g, n->lhs->rhs) != 0) {
                    return -1;
                }
                if (glob->elem_size == 1u) {
                    if (emit_mov_ecx_eax(g) != 0) {
                        return -1;
                    }
                } else if (emit_imul_ecx_eax_imm(g, glob->elem_size) != 0) {
                    return -1;
                }
                if (emit_lea_rax_global(g, (uint32_t)n->lhs->lhs->global_idx) != 0) {
                    return -1;
                }
                return emit_add_rax_rcx(g);
            }
            if (n->lhs->kind == ND_INDEX && n->lhs->lhs && n->lhs->lhs->kind == ND_FIELD) {
                return gen_index_address(g, n->lhs);
            }
            if (n->lhs->kind == ND_FIELD) {
                return gen_field_address(g, n->lhs);
            }
            mya_putln("mcc: address-of currently requires a variable, field, or indexed array");
            return -1;

        case ND_LOGAND: {
            uint32_t lhs_false_off;
            uint32_t lhs_false_next;
            uint32_t rhs_false_off;
            uint32_t rhs_false_next;
            uint32_t done_off;
            uint32_t done_next;
            uint32_t false_label;
            uint32_t end_label;

            if (gen_expr(g, n->lhs) != 0 || emit_test_rax_rax(g) != 0 ||
                emit_je_placeholder(g, &lhs_false_off, &lhs_false_next) != 0) {
                return -1;
            }
            if (gen_expr(g, n->rhs) != 0 || emit_test_rax_rax(g) != 0 ||
                emit_je_placeholder(g, &rhs_false_off, &rhs_false_next) != 0) {
                return -1;
            }
            if (emit_mov_eax_imm(g, 1u) != 0 ||
                emit_jmp_placeholder(g, &done_off, &done_next) != 0) {
                return -1;
            }
            false_label = g->len;
            if (emit_mov_eax_imm(g, 0u) != 0) {
                return -1;
            }
            end_label = g->len;
            if (patch_rel32(g, lhs_false_off, lhs_false_next, false_label) != 0 ||
                patch_rel32(g, rhs_false_off, rhs_false_next, false_label) != 0 ||
                patch_rel32(g, done_off, done_next, end_label) != 0) {
                return -1;
            }
            return 0;
        }

        case ND_LOGOR: {
            uint32_t lhs_true_off;
            uint32_t lhs_true_next;
            uint32_t rhs_true_off;
            uint32_t rhs_true_next;
            uint32_t done_off;
            uint32_t done_next;
            uint32_t true_label;
            uint32_t end_label;

            if (gen_expr(g, n->lhs) != 0 || emit_test_rax_rax(g) != 0 ||
                emit_jne_placeholder(g, &lhs_true_off, &lhs_true_next) != 0) {
                return -1;
            }
            if (gen_expr(g, n->rhs) != 0 || emit_test_rax_rax(g) != 0 ||
                emit_jne_placeholder(g, &rhs_true_off, &rhs_true_next) != 0) {
                return -1;
            }
            if (emit_mov_eax_imm(g, 0u) != 0 ||
                emit_jmp_placeholder(g, &done_off, &done_next) != 0) {
                return -1;
            }
            true_label = g->len;
            if (emit_mov_eax_imm(g, 1u) != 0) {
                return -1;
            }
            end_label = g->len;
            if (patch_rel32(g, lhs_true_off, lhs_true_next, true_label) != 0 ||
                patch_rel32(g, rhs_true_off, rhs_true_next, true_label) != 0 ||
                patch_rel32(g, done_off, done_next, end_label) != 0) {
                return -1;
            }
            return 0;
        }

        case ND_COND: {
            uint32_t else_off;
            uint32_t else_next;
            uint32_t done_off;
            uint32_t done_next;
            uint32_t else_label;
            uint32_t done_label;

            if (gen_expr(g, n->cond) != 0 ||
                emit_test_rax_rax(g) != 0 ||
                emit_je_placeholder(g, &else_off, &else_next) != 0 ||
                gen_expr(g, n->then_branch) != 0 ||
                emit_jmp_placeholder(g, &done_off, &done_next) != 0) {
                return -1;
            }
            else_label = g->len;
            if (patch_rel32(g, else_off, else_next, else_label) != 0 ||
                gen_expr(g, n->else_branch) != 0) {
                return -1;
            }
            done_label = g->len;
            if (patch_rel32(g, done_off, done_next, done_label) != 0) {
                return -1;
            }
            return 0;
        }

        case ND_ADD:
        case ND_SUB:
        case ND_MUL:
        case ND_DIV:
        case ND_MOD:
        case ND_BITAND:
        case ND_BITXOR:
        case ND_BITOR:
        case ND_SHL:
        case ND_SHR:
        case ND_EQ:
        case ND_NE:
        case ND_LT:
        case ND_LE:
        case ND_GT:
        case ND_GE:
            if (gen_expr(g, n->lhs) != 0 || emit_push_rax(g) != 0 || gen_expr(g, n->rhs) != 0) {
                return -1;
            }
            if ((n->kind == ND_ADD || n->kind == ND_SUB) &&
                codegen_pointer_arith_elem_size(g, n->lhs) > 1u &&
                codegen_pointer_arith_elem_size(g, n->rhs) == 0u) {
                if (emit_imul_ecx_eax_imm(g, codegen_pointer_arith_elem_size(g, n->lhs)) != 0) {
                    return -1;
                }
            } else if (emit_mov_rcx_rax(g) != 0) {
                return -1;
            }
            if (emit_pop_rax(g) != 0) {
                return -1;
            }
            if (n->kind == ND_ADD &&
                codegen_pointer_arith_elem_size(g, n->lhs) == 0u &&
                codegen_pointer_arith_elem_size(g, n->rhs) > 1u) {
                if (emit_imul_rax_rax_imm(g, codegen_pointer_arith_elem_size(g, n->rhs)) != 0) {
                    return -1;
                }
            }
            switch (n->kind) {
                case ND_ADD:
                    return emit_add_rax_rcx(g);
                case ND_SUB:
                    return emit_sub_rax_rcx(g);
                case ND_MUL:
                    return emit_u8(g, 0x48) || emit_u8(g, 0x0F) || emit_u8(g, 0xAF) || emit_u8(g, 0xC1);
                case ND_DIV:
                    return emit_u8(g, 0x48) || emit_u8(g, 0x99) || emit_u8(g, 0x48) || emit_u8(g, 0xF7) || emit_u8(g, 0xF9);
                case ND_MOD:
                    return emit_u8(g, 0x48) || emit_u8(g, 0x99) || emit_u8(g, 0x48) || emit_u8(g, 0xF7) || emit_u8(g, 0xF9) ||
                           emit_u8(g, 0x48) || emit_u8(g, 0x89) || emit_u8(g, 0xD0);
                case ND_BITAND:
                    return emit_and_rax_rcx(g);
                case ND_BITXOR:
                    return emit_xor_rax_rcx(g);
                case ND_BITOR:
                    return emit_or_rax_rcx(g);
                case ND_SHL:
                    return emit_u8(g, 0x48) || emit_u8(g, 0xD3) || emit_u8(g, 0xE0);
                case ND_SHR:
                    return emit_u8(g, 0x48) || emit_u8(g, 0xD3) || emit_u8(g, 0xE8);
                case ND_EQ:
                    return emit_cmp_rax_rcx(g) || emit_setcc(g, 0x94);
                case ND_NE:
                    return emit_cmp_rax_rcx(g) || emit_setcc(g, 0x95);
                case ND_LT:
                    return emit_cmp_rax_rcx(g) || emit_setcc(g, n->compare_unsigned ? 0x92 : 0x9C);
                case ND_LE:
                    return emit_cmp_rax_rcx(g) || emit_setcc(g, n->compare_unsigned ? 0x96 : 0x9E);
                case ND_GT:
                    return emit_cmp_rax_rcx(g) || emit_setcc(g, n->compare_unsigned ? 0x97 : 0x9F);
                case ND_GE:
                    return emit_cmp_rax_rcx(g) || emit_setcc(g, n->compare_unsigned ? 0x93 : 0x9D);
                default:
                    return -1;
            }

        default:
            mya_putln("mcc: unsupported expression node");
            return -1;
    }
}

static int gen_stmt(codegen_t* g, node_t* n) {
    if (!n) {
        return -1;
    }

    switch (n->kind) {
        case ND_BLOCK: {
            node_t* cur = n->body;
            while (cur) {
                if (gen_stmt(g, cur) != 0) {
                    mya_putln("mcc: codegen: block statement failed");
                    return -1;
                }
                cur = cur->next;
            }
            return 0;
        }

        case ND_DECL:
            if (n->init_zero && n->local_idx >= 0 &&
                (uint32_t)n->local_idx < g->local_count) {
                local_t* local = &g->locals[n->local_idx];
                uint32_t byte_off = 0u;
                while (byte_off < local->size) {
                    uint32_t left = local->size - byte_off;
                    int32_t disp = -((int32_t)local->offset - (int32_t)byte_off);
                    if (left >= 8u) {
                        if (emit_mov_rax_imm64(g, 0u) != 0 || emit_mov_rbp_disp_rax(g, disp) != 0) {
                            return -1;
                        }
                        byte_off += 8u;
                    } else if (left >= 4u) {
                        if (emit_mov_rbp_disp_imm32(g, disp, 0u) != 0) {
                            return -1;
                        }
                        byte_off += 4u;
                    } else if (left >= 2u) {
                        if (emit_mov_rbp_disp_imm16(g, disp, 0u) != 0) {
                            return -1;
                        }
                        byte_off += 2u;
                    } else {
                        if (emit_mov_rbp_disp_imm8(g, disp, 0u) != 0) {
                            return -1;
                        }
                        byte_off++;
                    }
                }
                return 0;
            }
            if (n->init_value_count > 0u && n->local_idx >= 0 &&
                (uint32_t)n->local_idx < g->local_count &&
                g->locals[n->local_idx].is_array) {
                local_t* local = &g->locals[n->local_idx];
                uint32_t init_elem_size = n->init_value_elem_size;
                uint32_t elem_count;
                if (init_elem_size != 1u && init_elem_size != 2u &&
                    init_elem_size != 4u && init_elem_size != 8u) {
                    mya_putln("mcc: codegen: unsupported local array initializer element size");
                    return -1;
                }
                elem_count = local->size / init_elem_size;
                if (elem_count > MCC_MAX_GLOBAL_INIT_VALUES || n->init_value_count > elem_count) {
                    mya_putln("mcc: codegen: local array initializer out of bounds");
                    return -1;
                }
                if (!n->init_values) {
                    mya_putln("mcc: codegen: missing local array initializer data");
                    return -1;
                }
                for (uint32_t i = 0u; i < elem_count; i++) {
                    uint64_t value = i < n->init_value_count ? n->init_values[i] : 0u;
                    uint32_t byte_off = i * init_elem_size;
                    int32_t disp = -((int32_t)local->offset - (int32_t)byte_off);
                    if (i < n->init_value_count && n->init_exprs && n->init_exprs[i]) {
                        if (gen_expr(g, n->init_exprs[i]) != 0 ||
                            emit_push_rax(g) != 0 ||
                            emit_lea_rax_local(g, local->offset) != 0 ||
                            emit_pop_rdx(g) != 0) {
                            return -1;
                        }
                        if (init_elem_size == 1u) {
                            if (emit_mov_mem_rax_disp_dl(g, byte_off) != 0) {
                                return -1;
                            }
                        } else if (init_elem_size == 2u) {
                            if (emit_mov_mem_rax_disp_dx(g, byte_off) != 0) {
                                return -1;
                            }
                        } else if (init_elem_size == 4u) {
                            if (emit_mov_mem_rax_disp_edx(g, byte_off) != 0) {
                                return -1;
                            }
                        } else if (emit_mov_mem_rax_disp_rdx(g, byte_off) != 0) {
                            return -1;
                        }
                        continue;
                    }
                    if (i < n->init_value_count && local->pointer_level > 0u &&
                        init_elem_size == 8u && n->init_is_string && n->init_is_string[i]) {
                        int str_idx;
                        const uint8_t* str_data = n->init_str_datas ? n->init_str_datas[i] : NULL;
                        uint32_t str_len = n->init_str_lens ? n->init_str_lens[i] : 0u;
                        if (!str_data) {
                            mya_putln("mcc: codegen: bad local string pointer initializer");
                            return -1;
                        }
                        str_idx = add_string_lit(g, str_data, str_len);
                        if (str_idx < 0 ||
                            emit_lea_rbx_rip_string(g, (uint32_t)str_idx) != 0 ||
                            emit_mov_rax_rbx(g) != 0 ||
                            emit_mov_rbp_disp_rax(g, disp) != 0) {
                            return -1;
                        }
                        continue;
                    }
                    if (i < n->init_value_count && local->pointer_level > 0u &&
                        init_elem_size == 8u && (value & 1u) != 0u) {
                        token_t* str_tok = (token_t*)(uintptr_t)(value & ~1ULL);
                        int str_idx;
                        if (!str_tok || str_tok->kind != TK_STR) {
                            mya_putln("mcc: codegen: bad local string pointer initializer");
                            return -1;
                        }
                        str_idx = add_string_lit(g, str_tok->str_data, str_tok->str_len);
                        if (str_idx < 0 ||
                            emit_lea_rbx_rip_string(g, (uint32_t)str_idx) != 0 ||
                            emit_mov_rax_rbx(g) != 0 ||
                            emit_mov_rbp_disp_rax(g, disp) != 0) {
                            return -1;
                        }
                        continue;
                    }
                    if (init_elem_size == 1u) {
                        if (emit_mov_rbp_disp_imm8(g, disp, (uint8_t)value) != 0) {
                            return -1;
                        }
                    } else if (init_elem_size == 2u) {
                        if (emit_mov_rbp_disp_imm16(g, disp, (uint16_t)value) != 0) {
                            return -1;
                        }
                    } else if (init_elem_size == 4u) {
                        if (emit_mov_rbp_disp_imm32(g, disp, (uint32_t)value) != 0) {
                            return -1;
                        }
                    } else if (emit_mov_rax_imm64(g, value) != 0 || emit_mov_rbp_disp_rax(g, disp) != 0) {
                        return -1;
                    }
                }
                return 0;
            }
            if (n->str_data && n->local_idx >= 0 &&
                (uint32_t)n->local_idx < g->local_count &&
                g->locals[n->local_idx].is_array && g->locals[n->local_idx].elem_size == 1u) {
                local_t* local = &g->locals[n->local_idx];
                uint32_t stored_len = n->str_len + 1u;
                if (stored_len < n->str_len || stored_len > local->size) {
                    mya_putln("mcc: codegen: string array initializer out of bounds");
                    return -1;
                }
                for (uint32_t i = 0u; i < n->str_len; i++) {
                    int32_t disp = -(local->offset - (int32_t)i);
                    if (emit_mov_rbp_disp_imm8(g, disp, n->str_data[i]) != 0) {
                        return -1;
                    }
                }
                return emit_mov_rbp_disp_imm8(g, -(local->offset - (int32_t)n->str_len), 0u);
            }
            if (n->init) {
                if (n->local_idx >= 0 && (uint32_t)n->local_idx < g->local_count &&
                    g->locals[n->local_idx].size > 8u) {
                    return gen_aggregate_local_init(g, &g->locals[n->local_idx], n->init);
                }
                if (gen_expr(g, n->init) != 0) {
                    mya_putln("mcc: codegen: declaration initializer failed");
                    return -1;
                }
                if (n->local_idx < 0 || (uint32_t)n->local_idx >= g->local_count) {
                    mya_putln("mcc: codegen: declaration initializer target missing");
                    return -1;
                }
                return emit_store_rax_to_local_sized(g, &g->locals[n->local_idx]);
            }
            return 0;

        case ND_EXPR_STMT:
            if (gen_expr(g, n->lhs) != 0) {
                if (n->lhs && n->lhs->kind == ND_CALL && n->lhs->call_name[0]) {
                    mya_puts("mcc: codegen: expression call failed: ");
                    mya_putln(n->lhs->call_name);
                }
                mya_putln("mcc: codegen: expression statement failed");
                return -1;
            }
            return 0;

        case ND_ASM_OUTB_E9:
            if (n->lhs && gen_expr(g, n->lhs) != 0) {
                mya_putln("mcc: codegen: inline asm operand failed");
                return -1;
            }
            return emit_u8(g, 0xE6) || emit_u8(g, 0xE9);

        case ND_ASM_BUILTIN:
            return gen_inline_asm_builtin(g, n);

        case ND_GOTO: {
            uint32_t disp_off;
            uint32_t rip_next;
            if (emit_jmp_placeholder(g, &disp_off, &rip_next) != 0) {
                return -1;
            }
            return codegen_add_goto_patch(g, n->call_name, disp_off, rip_next);
        }

        case ND_LABEL:
            if (codegen_define_label(g, n->call_name, g->len) != 0) {
                return -1;
            }
            if (n->body && gen_stmt(g, n->body) != 0) {
                return -1;
            }
            return 0;

        case ND_RETURN: {
            uint32_t disp_off;
            uint32_t rip_next;
            if (n->lhs) {
                if (gen_expr(g, n->lhs) != 0) {
                    return -1;
                }
            } else if (emit_mov_eax_imm(g, 0u) != 0) {
                return -1;
            }
            if (g->ret_patch_count >= MCC_MAX_RET_PATCHES) {
                return -1;
            }
            if (emit_jmp_placeholder(g, &disp_off, &rip_next) != 0) {
                return -1;
            }
            g->ret_patches[g->ret_patch_count].disp_off = disp_off;
            g->ret_patches[g->ret_patch_count].rip_next = rip_next;
            g->ret_patch_count++;
            return 0;
        }

        case ND_BREAK: {
            uint32_t disp_off;
            uint32_t rip_next;
            uint32_t depth;
            if (g->break_depth == 0u) {
                mya_putln("mcc: 'break' used outside of loop or switch");
                return -1;
            }
            depth = g->break_depth - 1u;
            if (emit_jmp_placeholder(g, &disp_off, &rip_next) != 0) {
                return -1;
            }
            return codegen_add_break_patch(g, depth, disp_off, rip_next);
        }

        case ND_CONTINUE: {
            uint32_t disp_off;
            uint32_t rip_next;
            uint32_t depth;
            if (g->loop_depth == 0u) {
                mya_putln("mcc: 'continue' used outside of loop");
                return -1;
            }
            depth = g->loop_depth - 1u;
            if (emit_jmp_placeholder(g, &disp_off, &rip_next) != 0) {
                return -1;
            }
            return codegen_add_loop_patch(g, depth, 1u, disp_off, rip_next);
        }

        case ND_IF: {
            uint32_t je_off;
            uint32_t je_next;
            uint32_t jmp_off = 0u;
            uint32_t jmp_next = 0u;
            uint32_t else_start;
            uint32_t end_off;

            if (gen_expr(g, n->cond) != 0 || emit_test_rax_rax(g) != 0 || emit_je_placeholder(g, &je_off, &je_next) != 0) {
                mya_putln("mcc: codegen: if condition failed");
                return -1;
            }
            if (gen_stmt(g, n->then_branch) != 0) {
                mya_putln("mcc: codegen: if then branch failed");
                return -1;
            }
            if (n->else_branch) {
                if (emit_jmp_placeholder(g, &jmp_off, &jmp_next) != 0) {
                    return -1;
                }
                else_start = g->len;
                if (patch_rel32(g, je_off, je_next, else_start) != 0) {
                    return -1;
                }
                if (gen_stmt(g, n->else_branch) != 0) {
                    mya_putln("mcc: codegen: if else branch failed");
                    return -1;
                }
                end_off = g->len;
                if (patch_rel32(g, jmp_off, jmp_next, end_off) != 0) {
                    return -1;
                }
            } else {
                end_off = g->len;
                if (patch_rel32(g, je_off, je_next, end_off) != 0) {
                    return -1;
                }
            }
            return 0;
        }

        case ND_SWITCH: {
            node_t* case_nodes[MCC_MAX_SWITCH_CASES];
            uint32_t case_je_off[MCC_MAX_SWITCH_CASES];
            uint32_t case_je_next[MCC_MAX_SWITCH_CASES];
            uint8_t case_has_jump[MCC_MAX_SWITCH_CASES];
            uint32_t case_count = 0u;
            uint32_t default_index = 0xFFFFFFFFu;
            uint32_t miss_off;
            uint32_t miss_next;
            uint8_t miss_patched = 0u;
            uint32_t break_depth;

            if (gen_expr(g, n->cond) != 0) {
                return -1;
            }
            for (node_t* c = n->body; c; c = c->next) {
                if (case_count >= MCC_MAX_SWITCH_CASES) {
                    mya_putln("mcc: codegen: too many switch cases");
                    return -1;
                }
                case_nodes[case_count] = c;
                case_je_off[case_count] = 0u;
                case_je_next[case_count] = 0u;
                case_has_jump[case_count] = 0u;
                if (c->kind == ND_CASE) {
                    if ((c->uval >> 32u) != 0u ||
                        emit_cmp_eax_imm(g, (uint32_t)c->uval) != 0 ||
                        emit_je_placeholder(g, &case_je_off[case_count], &case_je_next[case_count]) != 0) {
                        return -1;
                    }
                    case_has_jump[case_count] = 1u;
                } else if (c->kind == ND_DEFAULT) {
                    default_index = case_count;
                } else {
                    mya_putln("mcc: codegen: bad switch case node");
                    return -1;
                }
                case_count++;
            }

            if (emit_jmp_placeholder(g, &miss_off, &miss_next) != 0 ||
                codegen_push_break_scope(g, &break_depth) != 0) {
                return -1;
            }
            for (uint32_t i = 0u; i < case_count; i++) {
                uint32_t label = g->len;
                if (case_has_jump[i] &&
                    patch_rel32(g, case_je_off[i], case_je_next[i], label) != 0) {
                    return -1;
                }
                if (i == default_index) {
                    if (patch_rel32(g, miss_off, miss_next, label) != 0) {
                        return -1;
                    }
                    miss_patched = 1u;
                }
                if (case_nodes[i]->body && gen_stmt(g, case_nodes[i]->body) != 0) {
                    return -1;
                }
            }
            {
                uint32_t end_off = g->len;
                if (!miss_patched && patch_rel32(g, miss_off, miss_next, end_off) != 0) {
                    return -1;
                }
                if (codegen_patch_break_scope(g, break_depth, end_off) != 0 ||
                    codegen_pop_break_scope(g, break_depth) != 0) {
                    return -1;
                }
            }
            return 0;
        }

        case ND_WHILE: {
            uint32_t loop_start = g->len;
            uint32_t je_off;
            uint32_t je_next;
            uint32_t jmp_back_off;
            uint32_t jmp_back_next;
            uint32_t end_off;
            uint32_t loop_depth;
            uint32_t break_depth;

            if (gen_expr(g, n->cond) != 0 || emit_test_rax_rax(g) != 0 || emit_je_placeholder(g, &je_off, &je_next) != 0) {
                return -1;
            }
            if (codegen_push_loop(g, loop_start, &loop_depth) != 0 ||
                codegen_push_break_scope(g, &break_depth) != 0) {
                return -1;
            }
            if (gen_stmt(g, n->body) != 0) {
                return -1;
            }
            if (emit_jmp_placeholder(g, &jmp_back_off, &jmp_back_next) != 0) {
                return -1;
            }
            if (patch_rel32(g, jmp_back_off, jmp_back_next, loop_start) != 0) {
                return -1;
            }
            end_off = g->len;
            if (patch_rel32(g, je_off, je_next, end_off) != 0) {
                return -1;
            }
            if (codegen_patch_loop_depth(g, loop_depth, end_off, loop_start) != 0) {
                return -1;
            }
            if (codegen_patch_break_scope(g, break_depth, end_off) != 0 ||
                codegen_pop_break_scope(g, break_depth) != 0) {
                return -1;
            }
            if (codegen_pop_loop(g, loop_depth) != 0) {
                return -1;
            }
            return 0;
        }

        case ND_DO_WHILE: {
            uint32_t loop_start = g->len;
            uint32_t cond_start;
            uint32_t jne_off;
            uint32_t jne_next;
            uint32_t end_off;
            uint32_t loop_depth;
            uint32_t break_depth;

            if (codegen_push_loop(g, 0u, &loop_depth) != 0 ||
                codegen_push_break_scope(g, &break_depth) != 0) {
                return -1;
            }
            if (gen_stmt(g, n->body) != 0) {
                return -1;
            }
            cond_start = g->len;
            if (gen_expr(g, n->cond) != 0 ||
                emit_test_rax_rax(g) != 0 ||
                emit_jne_placeholder(g, &jne_off, &jne_next) != 0) {
                return -1;
            }
            if (patch_rel32(g, jne_off, jne_next, loop_start) != 0) {
                return -1;
            }
            end_off = g->len;
            if (codegen_patch_loop_depth(g, loop_depth, end_off, cond_start) != 0) {
                return -1;
            }
            if (codegen_patch_break_scope(g, break_depth, end_off) != 0 ||
                codegen_pop_break_scope(g, break_depth) != 0) {
                return -1;
            }
            if (codegen_pop_loop(g, loop_depth) != 0) {
                return -1;
            }
            return 0;
        }

        case ND_FOR: {
            uint32_t cond_start;
            uint32_t cond_je_off = 0u;
            uint32_t cond_je_next = 0u;
            uint8_t has_cond_je = 0u;
            uint32_t loop_depth;
            uint32_t break_depth;
            uint32_t post_start;
            uint32_t jmp_back_off;
            uint32_t jmp_back_next;
            uint32_t end_off;

            if (n->init && gen_stmt(g, n->init) != 0) {
                return -1;
            }

            cond_start = g->len;
            if (n->cond) {
                if (gen_expr(g, n->cond) != 0 ||
                    emit_test_rax_rax(g) != 0 ||
                    emit_je_placeholder(g, &cond_je_off, &cond_je_next) != 0) {
                    return -1;
                }
                has_cond_je = 1u;
            }

            if (codegen_push_loop(g, cond_start, &loop_depth) != 0 ||
                codegen_push_break_scope(g, &break_depth) != 0) {
                return -1;
            }
            if (gen_stmt(g, n->body) != 0) {
                return -1;
            }

            post_start = g->len;
            if (codegen_update_loop_continue_target(g, loop_depth, post_start) != 0) {
                return -1;
            }
            if (n->rhs && gen_expr(g, n->rhs) != 0) {
                return -1;
            }
            if (emit_jmp_placeholder(g, &jmp_back_off, &jmp_back_next) != 0) {
                return -1;
            }
            if (patch_rel32(g, jmp_back_off, jmp_back_next, cond_start) != 0) {
                return -1;
            }

            end_off = g->len;
            if (has_cond_je && patch_rel32(g, cond_je_off, cond_je_next, end_off) != 0) {
                return -1;
            }
            if (codegen_patch_loop_depth(g, loop_depth, end_off, post_start) != 0) {
                return -1;
            }
            if (codegen_patch_break_scope(g, break_depth, end_off) != 0 ||
                codegen_pop_break_scope(g, break_depth) != 0) {
                return -1;
            }
            if (codegen_pop_loop(g, loop_depth) != 0) {
                return -1;
            }
            return 0;
        }

        default:
            mya_putln("mcc: unsupported statement node");
            return -1;
    }
}

static int gen_function(codegen_t* g, uint32_t func_index) {
    mcc_function_t* fn;
    uint32_t stack_size;
    uint32_t epilogue_off;

    if (func_index >= g->func_count) {
        return -1;
    }
    fn = &g->funcs[func_index];
    if (!fn->body) {
        return -1;
    }

    g->locals = fn->locals;
    g->local_count = fn->local_count;
    g->param_count = fn->param_count;
    g->current_func_idx = (int32_t)func_index;
    g->ret_patch_count = 0u;
    g->loop_depth = 0u;
    g->loop_patch_count = 0u;
    g->break_depth = 0u;
    g->break_patch_count = 0u;
    g->label_count = 0u;
    g->goto_patch_count = 0u;

    if (g->param_count > MCC_MAX_CALL_ARGS || g->local_count < g->param_count) {
        return -1;
    }

    fn->code_off = g->len;
    if ((int32_t)func_index == g->main_func_idx) {
        g->entry_off = g->len;
    }

    stack_size = align_up_u32(fn->stack_size, 16u);

    /* prologue */
    if (emit_u8(g, 0x55) != 0 || emit_u8(g, 0x48) != 0 || emit_u8(g, 0x89) != 0 || emit_u8(g, 0xE5) != 0) {
        return -1;
    }
    if (stack_size > 0u) {
        if (emit_u8(g, 0x48) != 0 || emit_u8(g, 0x81) != 0 || emit_u8(g, 0xEC) != 0 || emit_u32(g, stack_size) != 0) {
            return -1;
        }
    }
    for (uint32_t i = 0u; i < g->param_count; i++) {
        if (i < MCC_REGISTER_CALL_ARGS) {
            if (emit_store_argreg_to_local_sized(g, &g->locals[i], i) != 0) {
                return -1;
            }
        } else {
            int32_t stack_arg_disp = (int32_t)(16u + (i - MCC_REGISTER_CALL_ARGS) * 8u);
            if (emit_mov_rax_rbp_disp(g, stack_arg_disp) != 0 ||
                emit_store_rax_to_local_sized(g, &g->locals[i]) != 0) {
                return -1;
            }
        }
    }

    if (gen_stmt(g, fn->body) != 0) {
        mya_puts("mcc: codegen: function failed: ");
        mya_putln(fn->name);
        return -1;
    }

    if (emit_mov_eax_imm(g, 0u) != 0) {
        return -1;
    }

    epilogue_off = g->len;
    if (emit_u8(g, 0xC9) != 0 || emit_u8(g, 0xC3) != 0) {
        return -1;
    }

    for (uint32_t i = 0u; i < g->ret_patch_count; i++) {
        if (patch_rel32(g, g->ret_patches[i].disp_off, g->ret_patches[i].rip_next, epilogue_off) != 0) {
            return -1;
        }
    }
    for (uint32_t i = 0u; i < g->loop_patch_count; i++) {
        if (!g->loop_patches[i].resolved) {
            mya_putln("mcc: unresolved loop control patch");
            return -1;
        }
    }
    for (uint32_t i = 0u; i < g->break_patch_count; i++) {
        if (!g->break_patches[i].resolved) {
            mya_putln("mcc: unresolved break patch");
            return -1;
        }
    }
    for (uint32_t i = 0u; i < g->goto_patch_count; i++) {
        if (!g->goto_patches[i].resolved) {
            mya_puts("mcc: unresolved goto label: ");
            mya_putln(g->goto_patches[i].name);
            return -1;
        }
    }
    if (g->loop_depth != 0u) {
        mya_putln("mcc: loop depth imbalance");
        return -1;
    }

    return 0;
}

static int gen_program(codegen_t* g, uint8_t require_main) {
    if (require_main && (g->main_func_idx < 0 || (uint32_t)g->main_func_idx >= g->func_count)) {
        mya_putln("mcc: parser: function int main(...) or program_main(...) was not found");
        return -1;
    }
    if (g->func_count == 0u) {
        if (!require_main && g->global_count > 0u) {
            return 0;
        }
        return -1;
    }

    g->entry_off = 0u;
    g->call_patch_count = 0u;
    g->func_addr_patch_count = 0u;
    for (uint32_t i = 0u; i < g->func_count; i++) {
        if (g_mcc_trace) {
            mya_puts("mcc: trace: gen function ");
            mya_put_u32(i);
            mya_puts(" ");
            mya_puts(g->funcs[i].name);
            mya_puts(" code_off=");
            mya_put_u32(g->len);
            mya_putln("");
        }
        if (gen_function(g, i) != 0) {
            return -1;
        }
    }

    for (uint32_t i = 0u; i < g->call_patch_count; i++) {
        uint32_t target_idx = g->call_patches[i].func_index;
        if (target_idx >= g->func_count) {
            return -1;
        }
        if (patch_rel32(g, g->call_patches[i].disp_off, g->call_patches[i].rip_next, g->funcs[target_idx].code_off) != 0) {
            return -1;
        }
    }

    for (uint32_t i = 0u; i < g->func_addr_patch_count; i++) {
        uint32_t target_idx = g->func_addr_patches[i].func_index;
        if (target_idx >= g->func_count) {
            return -1;
        }
        if (patch_rel32(g, g->func_addr_patches[i].disp_off, g->func_addr_patches[i].rip_next, g->funcs[target_idx].code_off) != 0) {
            return -1;
        }
    }

    return 0;
}

static int write_output_file(const char* path, const void* data, uint32_t size) {
    if (mya_fs_write(path, data, size) != 0) {
        mya_puts("mcc: write failed: ");
        mya_put_u32(size);
        mya_puts(" bytes\n");
        return -1;
    }
    return 0;
}

static void mcc_zero_bytes(uint8_t* buf, uint32_t size) {
    if (!buf) {
        return;
    }
    for (uint32_t i = 0u; i < size; i++) {
        buf[i] = 0u;
    }
}

static int mcc_open_output_fd(const char* path, int32_t* out_fd) {
    int32_t fd = -1;
    uint32_t flags = MYAOS_POSIX_O_WRONLY + MYAOS_POSIX_O_CREAT + MYAOS_POSIX_O_TRUNC;
    if (!path || !out_fd) {
        return -1;
    }
    if (mya_posix_open(path, flags, &fd) != 0 || fd < 0) {
        mya_puts("mcc: open output failed: ");
        mya_putln(path);
        return -1;
    }
    *out_fd = fd;
    return 0;
}

static int mcc_write_all_fd(int32_t fd, const void* data, uint32_t size) {
    const uint8_t* p = (const uint8_t*)data;
    uint32_t total = 0u;
    if (!p && size != 0u) {
        return -1;
    }
    while (total < size) {
        int rc;
        uint32_t wrote = 0u;
        uint32_t want = size - total;
        rc = mya_posix_write(fd, p + total, want, &wrote);
        if (rc != 0 || wrote == 0u || wrote > want) {
            mya_puts("mcc: stream write failed: ");
            mya_put_u32(size);
            mya_puts(" bytes rc=");
            mya_put_u32((uint32_t)rc);
            mya_puts(" fd=");
            mya_put_u32((uint32_t)fd);
            mya_puts(" want=");
            mya_put_u32(want);
            mya_puts(" wrote=");
            mya_put_u32(wrote);
            mya_puts(" ptr=");
            mya_put_u64((uint64_t)(uintptr_t)(p + total));
            mya_puts("\n");
            return -1;
        }
        total += wrote;
    }
    return 0;
}

static void mcc_overlay_init_value(
    uint8_t* dst,
    uint32_t chunk_start,
    uint32_t chunk_len,
    uint32_t value_start,
    uint32_t value_size,
    uint64_t value
) {
    uint32_t max_size = value_size;
    uint32_t chunk_end;
    if (!dst || chunk_len == 0u) {
        return;
    }
    if (max_size > 8u) {
        max_size = 8u;
    }
    chunk_end = chunk_start + chunk_len;
    for (uint32_t i = 0u; i < max_size; i++) {
        uint32_t abs_off = value_start + i;
        if (abs_off >= chunk_start && abs_off < chunk_end) {
            dst[abs_off - chunk_start] = (uint8_t)((value >> (i * 8u)) & 0xFFu);
        }
    }
}

static void write_global_init_data(uint8_t* dst, mcc_global_t* glob);

static int codegen_executable_global_offset(
    const codegen_t* g,
    uint32_t global_idx,
    uint32_t globals_off,
    uint32_t* out
) {
    const mcc_global_t* glob;
    uint32_t rel_off;

    if (!g || !out || global_idx >= g->global_count) {
        return -1;
    }
    glob = &g->globals[global_idx];
    if (glob->is_extern) {
        return -1;
    }
    if (glob->is_data) {
        if (glob->bss_off > g->data_size || glob->size > g->data_size - glob->bss_off ||
            mcc_u32_add_overflow(globals_off, glob->bss_off, out) != 0) {
            return -1;
        }
        return 0;
    }

    if (glob->bss_off > g->bss_size || glob->size > g->bss_size - glob->bss_off ||
        mcc_u32_add_overflow(g->data_size, glob->bss_off, &rel_off) != 0) {
        return -1;
    }
    if (mcc_u32_add_overflow(globals_off, rel_off, out) != 0) {
        return -1;
    }
    return 0;
}

static int mcc_executable_data_reloc_value(
    codegen_t* g,
    mcc_global_t* glob,
    uint32_t reloc_idx,
    uint32_t code_len,
    uint32_t globals_off,
    const uint32_t* str_offsets,
    uint64_t* out
) {
    uint32_t target;
    if (!g || !glob || !str_offsets || !out || reloc_idx >= glob->init_reloc_count) {
        return -1;
    }
    if (glob->init_reloc_is_string[reloc_idx]) {
        uint32_t si = glob->init_reloc_string_indexes[reloc_idx];
        if (si >= g->string_count || mcc_u32_add_overflow(code_len, str_offsets[si], &target) != 0) {
            return -1;
        }
        *out = (uint64_t)target;
        return 0;
    }
    for (uint32_t j = 0u; j < g->func_count; j++) {
        if (glob->init_reloc_name_lens[reloc_idx] == g->funcs[j].name_len &&
            str_eq_n(glob->init_reloc_names[reloc_idx], g->funcs[j].name, glob->init_reloc_name_lens[reloc_idx])) {
            *out = (uint64_t)g->funcs[j].code_off;
            return 0;
        }
    }
    for (uint32_t j = 0u; j < g->global_count; j++) {
        if (glob->init_reloc_name_lens[reloc_idx] == g->globals[j].name_len &&
            str_eq_n(glob->init_reloc_names[reloc_idx], g->globals[j].name, glob->init_reloc_name_lens[reloc_idx]) &&
            codegen_executable_global_offset(g, j, globals_off, &target) == 0) {
            *out = (uint64_t)target;
            return 0;
        }
    }
    mya_puts("mcc: missing executable data relocation symbol: ");
    mya_putln(glob->init_reloc_names[reloc_idx]);
    return -1;
}

static int mcc_write_executable_globals_fd(
    codegen_t* g,
    int32_t fd,
    uint32_t globals_len,
    uint32_t code_len,
    uint32_t globals_off,
    const uint32_t* str_offsets
) {
    uint8_t buf[512];
    uint32_t pos = 0u;

    while (pos < globals_len) {
        uint32_t chunk = globals_len - pos;
        if (chunk > (uint32_t)sizeof(buf)) {
            chunk = (uint32_t)sizeof(buf);
        }
        mcc_zero_bytes(buf, chunk);

        for (uint32_t i = 0u; i < g->global_count; i++) {
            mcc_global_t* glob = &g->globals[i];
            if (!glob->is_data || glob->is_extern) {
                continue;
            }
            if (glob->bss_off > g->data_size || glob->size > g->data_size - glob->bss_off) {
                mya_putln("mcc: emit: global init bounds");
                return -1;
            }
            if (glob->init_value_count == 0u) {
                mcc_overlay_init_value(buf, pos, chunk, glob->bss_off, glob->size, glob->init_value);
            } else {
                for (uint32_t j = 0u; j < glob->init_value_count; j++) {
                    uint32_t value_off;
                    if (mcc_u32_add_overflow(glob->bss_off, glob->init_value_offsets[j], &value_off) != 0 ||
                        glob->init_value_offsets[j] > glob->size ||
                        glob->init_value_sizes[j] > glob->size - glob->init_value_offsets[j]) {
                        mya_putln("mcc: emit: global init value bounds");
                        return -1;
                    }
                    mcc_overlay_init_value(buf, pos, chunk, value_off, glob->init_value_sizes[j], glob->init_values[j]);
                }
            }
            for (uint32_t r = 0u; r < glob->init_reloc_count; r++) {
                uint32_t reloc_off;
                uint64_t reloc_value;
                if (mcc_u32_add_overflow(glob->bss_off, glob->init_reloc_offsets[r], &reloc_off) != 0 ||
                    glob->init_reloc_offsets[r] > glob->size ||
                    8u > glob->size - glob->init_reloc_offsets[r]) {
                    mya_putln("mcc: emit: global init reloc bounds");
                    return -1;
                }
                if (mcc_executable_data_reloc_value(g, glob, r, code_len, globals_off, str_offsets, &reloc_value) != 0) {
                    return -1;
                }
                mcc_overlay_init_value(buf, pos, chunk, reloc_off, 8u, reloc_value);
            }
        }

        if (mcc_write_all_fd(fd, buf, chunk) != 0) {
            return -1;
        }
        pos += chunk;
    }
    return 0;
}

static int patch_executable_text_relocs(codegen_t* g, uint32_t globals_off) {
    if (!g) {
        return -1;
    }
    for (uint32_t i = 0u; i < g->text_reloc_count; i++) {
        uint32_t target = 0u;
        uint8_t found = 0u;

        if ((g->text_relocs[i].type != ELF_RELOC_X86_64_PC32 &&
             g->text_relocs[i].type != ELF_RELOC_X86_64_PLT32) ||
            g->text_relocs[i].addend != -4) {
            return -1;
        }

        for (uint32_t j = 0u; j < g->func_count; j++) {
            if (g->text_relocs[i].symbol_name_len == g->funcs[j].name_len &&
                str_eq_n(g->text_relocs[i].symbol_name, g->funcs[j].name, g->text_relocs[i].symbol_name_len)) {
                target = g->funcs[j].code_off;
                found = 1u;
                break;
            }
        }
        for (uint32_t j = 0u; !found && j < g->global_count; j++) {
            if (g->text_relocs[i].symbol_name_len == g->globals[j].name_len &&
                str_eq_n(g->text_relocs[i].symbol_name, g->globals[j].name, g->text_relocs[i].symbol_name_len)) {
                if (codegen_executable_global_offset(g, j, globals_off, &target) != 0) {
                    return -1;
                }
                found = 1u;
                break;
            }
        }
        if (!found) {
            mya_puts("mcc: missing executable relocation symbol: ");
            mya_putln(g->text_relocs[i].symbol_name);
            return -1;
        }
        if (patch_rel32(g, g->text_relocs[i].offset, g->text_relocs[i].offset + 4u, target) != 0) {
            return -1;
        }
    }
    return 0;
}

static int emit_elf(codegen_t* g, const char* out_path) {
    uint32_t code_len = g->len;
    uint32_t rodata_len = 0u;
    uint32_t globals_off;
    uint32_t globals_mem_len;
    uint32_t seg_offset;
    uint32_t seg_filesz;
    uint32_t seg_memsz;
    uint32_t file_size;
    uint32_t str_offsets[MCC_MAX_STRINGS];
    uint8_t header[256];
    elf64_ehdr_t* eh;
    elf64_phdr_t* ph;
    int32_t fd = -1;
    const uint8_t zero = 0u;

    for (uint32_t i = 0u; i < g->string_count; i++) {
        uint32_t stored_len = g->strings[i].len + 1u;
        if (stored_len == 0u || rodata_len + stored_len < rodata_len) {
            mya_putln("mcc: emit: rodata overflow");
            return -1;
        }
        str_offsets[i] = rodata_len;
        rodata_len += stored_len;
    }

    for (uint32_t i = 0u; i < g->str_patch_count; i++) {
        uint32_t si = g->str_patches[i].string_index;
        uint32_t target;
        if (si >= g->string_count || mcc_u32_add_overflow(code_len, str_offsets[si], &target) != 0) {
            mya_putln("mcc: emit: bad string patch index");
            return -1;
        }
        if (patch_rel32(g, g->str_patches[i].disp_off, g->str_patches[i].rip_next, target) != 0) {
            mya_putln("mcc: emit: string patch failed");
            return -1;
        }
    }

    if (mcc_u32_add_overflow(g->data_size, g->bss_size, &globals_mem_len) != 0) {
        mya_putln("mcc: emit: data+bss overflow");
        return -1;
    }
    if (mcc_u32_add_overflow(code_len, rodata_len, &globals_off) != 0) {
        mya_putln("mcc: emit: code+rodata overflow");
        return -1;
    }
    if (patch_executable_text_relocs(g, globals_off) != 0) {
        mya_putln("mcc: emit: text reloc failed");
        return -1;
    }
    if (mcc_u32_add_overflow(globals_off, g->data_size, &seg_filesz) != 0 ||
        mcc_u32_add_overflow(globals_off, globals_mem_len, &seg_memsz) != 0) {
        mya_putln("mcc: emit: segment size overflow");
        return -1;
    }

    seg_offset = align_up_u32((uint32_t)(sizeof(elf64_ehdr_t) + sizeof(elf64_phdr_t)), 16u);
    if (mcc_u32_add_overflow(seg_offset, seg_filesz, &file_size) != 0) {
        mya_putln("mcc: emit: file size overflow");
        return -1;
    }
    (void)file_size;
    if (g_mcc_trace) {
        mya_puts("mcc: trace: emit sizes code=");
        mya_put_u32(code_len);
        mya_puts(" rodata=");
        mya_put_u32(rodata_len);
        mya_puts(" data=");
        mya_put_u32(g->data_size);
        mya_puts(" bss=");
        mya_put_u32(g->bss_size);
        mya_puts(" file=");
        mya_put_u32(file_size);
        mya_puts("\n");
    }

    if (seg_offset > (uint32_t)sizeof(header)) {
        mya_putln("mcc: emit: header too large");
        return -1;
    }
    mcc_zero_bytes(header, seg_offset);

    eh = (elf64_ehdr_t*)header;
    eh->e_ident[0] = 0x7F;
    eh->e_ident[1] = 'E';
    eh->e_ident[2] = 'L';
    eh->e_ident[3] = 'F';
    eh->e_ident[4] = ELF_CLASS64;
    eh->e_ident[5] = ELF_DATA_LE;
    eh->e_ident[6] = ELF_VERSION_CURRENT;
    eh->e_ident[7] = 0u;
    eh->e_type = ELF_TYPE_DYN;
    eh->e_machine = ELF_MACHINE_X86_64;
    eh->e_version = ELF_VERSION_CURRENT;
    eh->e_entry = g->entry_off;
    eh->e_phoff = sizeof(elf64_ehdr_t);
    eh->e_shoff = 0u;
    eh->e_flags = 0u;
    eh->e_ehsize = sizeof(elf64_ehdr_t);
    eh->e_phentsize = sizeof(elf64_phdr_t);
    eh->e_phnum = 1u;
    eh->e_shentsize = 0u;
    eh->e_shnum = 0u;
    eh->e_shstrndx = 0u;

    ph = (elf64_phdr_t*)(header + eh->e_phoff);
    ph->p_type = ELF_PHDR_TYPE_LOAD;
    ph->p_flags = ELF_PHDR_FLAGS_RWX;
    ph->p_offset = seg_offset;
    ph->p_vaddr = 0u;
    ph->p_paddr = 0u;
    ph->p_filesz = seg_filesz;
    ph->p_memsz = seg_memsz;
    ph->p_align = 16u;

    if (g_mcc_trace) {
        mya_putln("mcc: trace: emit open");
    }
    if (mcc_open_output_fd(out_path, &fd) != 0) {
        return -1;
    }
    if (g_mcc_trace) {
        mya_putln("mcc: trace: emit write text");
    }
    if (mcc_write_all_fd(fd, header, seg_offset) != 0 ||
        mcc_write_all_fd(fd, g->code, code_len) != 0) {
        (void)mya_posix_close(fd);
        return -1;
    }

    if (g_mcc_trace) {
        mya_putln("mcc: trace: emit write rodata");
    }
    for (uint32_t i = 0u; i < g->string_count; i++) {
        if (g->strings[i].len != 0u &&
            mcc_write_all_fd(fd, g->strings[i].data, g->strings[i].len) != 0) {
            (void)mya_posix_close(fd);
            return -1;
        }
        if (mcc_write_all_fd(fd, &zero, 1u) != 0) {
            (void)mya_posix_close(fd);
            return -1;
        }
    }

    if (g_mcc_trace) {
        mya_putln("mcc: trace: emit write globals");
    }
    if (g->data_size != 0u &&
        mcc_write_executable_globals_fd(g, fd, g->data_size, code_len, globals_off, str_offsets) != 0) {
        (void)mya_posix_close(fd);
        return -1;
    }

    if (g_mcc_trace) {
        mya_putln("mcc: trace: emit close");
    }
    if (mya_posix_close(fd) != 0) {
        mya_putln("mcc: close output failed");
        return -1;
    }
    if (g_mcc_trace) {
        mya_putln("mcc: trace: emit done");
    }
    return 0;
}

static void make_string_symbol_name(char* out, uint32_t out_cap, uint32_t index) {
    const char prefix[] = ".L.str.";
    char digits[11];
    uint32_t pos = 0u;
    uint32_t n = 0u;
    uint32_t value = index;

    if (!out || out_cap == 0u) {
        return;
    }
    while (prefix[pos] && pos + 1u < out_cap) {
        out[pos] = prefix[pos];
        pos++;
    }
    do {
        digits[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0u && n < (uint32_t)sizeof(digits));
    while (n > 0u && pos + 1u < out_cap) {
        out[pos++] = digits[--n];
    }
    out[pos] = '\0';
}

static void write_global_init_value(uint8_t* dst, uint32_t size, uint64_t value) {
    if (!dst || size == 0u) {
        return;
    }
    for (uint32_t i = 0u; i < size && i < 8u; i++) {
        dst[i] = (uint8_t)((value >> (i * 8u)) & 0xFFu);
    }
}

static void write_global_init_data(uint8_t* dst, mcc_global_t* glob) {
    if (!dst || !glob) {
        return;
    }
    if (glob->init_value_count == 0u) {
        write_global_init_value(dst, glob->size, glob->init_value);
        return;
    }
    for (uint32_t i = 0u; i < glob->init_value_count; i++) {
        uint32_t off = glob->init_value_offsets[i];
        uint32_t size = glob->init_value_sizes[i];
        if (size == 0u ||
            off > glob->size ||
            size > glob->size - off) {
            return;
        }
        write_global_init_value(dst + off, size, glob->init_values[i]);
    }
}

static int codegen_register_global_init_strings(codegen_t* g) {
    if (!g) {
        return -1;
    }
    for (uint32_t i = 0u; i < g->global_count; i++) {
        mcc_global_t* glob = &g->globals[i];
        if (!glob->is_data) {
            continue;
        }
        for (uint32_t r = 0u; r < glob->init_reloc_count; r++) {
            int str_idx;
            if (!glob->init_reloc_is_string[r]) {
                continue;
            }
            if (!glob->init_reloc_str_data[r]) {
                return -1;
            }
            str_idx = add_string_lit(g, glob->init_reloc_str_data[r], glob->init_reloc_str_lens[r]);
            if (str_idx < 0) {
                return -1;
            }
            glob->init_reloc_string_indexes[r] = (uint32_t)str_idx;
        }
    }
    return 0;
}

static int emit_elf_object(codegen_t* g, const char* out_path) {
    const char shstr[] = "\0.text\0.rela.text\0.rela.data\0.rodata\0.data\0.bss\0.symtab\0.strtab\0.shstrtab";
    const uint32_t sec_text = 1u;
    const uint32_t sec_rela_text = 2u;
    const uint32_t sec_rela_data = 3u;
    const uint32_t sec_rodata = 4u;
    const uint32_t sec_data = 5u;
    const uint32_t sec_bss = 6u;
    const uint32_t sec_symtab = 7u;
    const uint32_t sec_strtab = 8u;
    const uint32_t sec_shstrtab = 9u;
    const uint32_t sh_text_name = 1u;
    const uint32_t sh_rela_text_name = 7u;
    const uint32_t sh_rela_data_name = 18u;
    const uint32_t sh_rodata_name = 29u;
    const uint32_t sh_data_name = 37u;
    const uint32_t sh_bss_name = 43u;
    const uint32_t sh_symtab_name = 48u;
    const uint32_t sh_strtab_name = 56u;
    const uint32_t sh_shstrtab_name = 64u;
    const uint32_t sh_count = 10u;
    uint32_t code_len = g->len;
    uint32_t rodata_len = 0u;
    uint32_t sym_count;
    uint32_t strtab_len = 1u;
    uint32_t func_name_offsets[MCC_MAX_FUNCTIONS];
    uint32_t global_name_offsets[MCC_MAX_GLOBALS];
    uint32_t external_name_offsets[MCC_MAX_EXTERNALS];
    uint32_t func_sym_index[MCC_MAX_FUNCTIONS];
    uint32_t global_sym_index[MCC_MAX_GLOBALS];
    uint32_t external_sym_index[MCC_MAX_EXTERNALS];
    uint32_t text_off;
    uint32_t rela_text_off;
    uint32_t rela_text_size;
    uint32_t rela_data_off;
    uint32_t rela_data_size;
    uint32_t rodata_off;
    uint32_t data_off;
    uint32_t bss_file_off;
    uint32_t symtab_off;
    uint32_t strtab_off;
    uint32_t shstrtab_off;
    uint32_t shoff;
    uint32_t file_size;
    uint32_t first_global_sym;
    uint32_t sym_cursor;
    uint32_t data_reloc_count = 0u;
    uint8_t* file_buf;
    elf64_ehdr_t* eh;
    elf64_shdr_t* sh;
    elf64_sym_t* sym;
    elf64_rela_t* rela;
    uint8_t* strtab;

    if ((g->func_count == 0u && g->global_count == 0u) ||
        g->func_count >= MCC_MAX_FUNCTIONS ||
        g->global_count >= MCC_MAX_GLOBALS ||
        g->external_symbol_count >= MCC_MAX_EXTERNALS) {
        return -1;
    }

    if (codegen_register_global_init_strings(g) != 0) {
        return -1;
    }
    sym_count = 1u + g->func_count + g->global_count + g->external_symbol_count + g->string_count;

    for (uint32_t i = 0u; i < g->string_count; i++) {
        uint32_t stored_len = g->strings[i].len + 1u;
        if (stored_len == 0u || rodata_len + stored_len < rodata_len) {
            return -1;
        }
        g->obj_string_offsets[i] = rodata_len;
        rodata_len += stored_len;
    }
    for (uint32_t i = 0u; i < g->global_count; i++) {
        if (!g->globals[i].is_data) {
            continue;
        }
        if (data_reloc_count + g->globals[i].init_reloc_count < data_reloc_count ||
            data_reloc_count + g->globals[i].init_reloc_count > MCC_MAX_RELOCS) {
            return -1;
        }
        data_reloc_count += g->globals[i].init_reloc_count;
    }

    for (uint32_t i = 0u; i < g->func_count; i++) {
        func_name_offsets[i] = strtab_len;
        if (strtab_len + g->funcs[i].name_len + 1u < strtab_len) {
            return -1;
        }
        strtab_len += g->funcs[i].name_len + 1u;
    }
    for (uint32_t i = 0u; i < g->global_count; i++) {
        global_name_offsets[i] = strtab_len;
        if (strtab_len + g->globals[i].name_len + 1u < strtab_len) {
            return -1;
        }
        strtab_len += g->globals[i].name_len + 1u;
    }
    for (uint32_t i = 0u; i < g->external_symbol_count; i++) {
        external_name_offsets[i] = strtab_len;
        if (strtab_len + g->external_symbols[i].name_len + 1u < strtab_len) {
            return -1;
        }
        strtab_len += g->external_symbols[i].name_len + 1u;
    }
    for (uint32_t i = 0u; i < g->string_count; i++) {
        char name[MCC_MAX_FUNCTION_NAME];
        uint32_t name_len = 0u;
        make_string_symbol_name(name, sizeof(name), i);
        while (name[name_len]) {
            name_len++;
        }
        g->obj_string_name_offsets[i] = strtab_len;
        if (strtab_len + name_len + 1u < strtab_len) {
            return -1;
        }
        strtab_len += name_len + 1u;
    }

    text_off = align_up_u32((uint32_t)sizeof(elf64_ehdr_t), 16u);
    rela_text_size = (g->text_reloc_count + g->str_patch_count) * (uint32_t)sizeof(elf64_rela_t);
    rela_text_off = align_up_u32(text_off + code_len, 8u);
    rela_data_size = data_reloc_count * (uint32_t)sizeof(elf64_rela_t);
    rela_data_off = align_up_u32(rela_text_off + rela_text_size, 8u);
    rodata_off = align_up_u32(rela_data_off + rela_data_size, 8u);
    data_off = align_up_u32(rodata_off + rodata_len, 8u);
    bss_file_off = align_up_u32(data_off + g->data_size, 8u);
    symtab_off = bss_file_off;
    strtab_off = symtab_off + sym_count * (uint32_t)sizeof(elf64_sym_t);
    shstrtab_off = strtab_off + strtab_len;
    shoff = align_up_u32(shstrtab_off + (uint32_t)sizeof(shstr), 8u);
    file_size = shoff + sh_count * (uint32_t)sizeof(elf64_shdr_t);

    file_buf = (uint8_t*)mya_calloc(file_size, 1u);
    if (!file_buf) {
        return -1;
    }

    eh = (elf64_ehdr_t*)file_buf;
    eh->e_ident[0] = 0x7F;
    eh->e_ident[1] = 'E';
    eh->e_ident[2] = 'L';
    eh->e_ident[3] = 'F';
    eh->e_ident[4] = ELF_CLASS64;
    eh->e_ident[5] = ELF_DATA_LE;
    eh->e_ident[6] = ELF_VERSION_CURRENT;
    eh->e_ident[7] = 0u;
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
    eh->e_shnum = sh_count;
    eh->e_shstrndx = sec_shstrtab;

    for (uint32_t i = 0u; i < code_len; i++) {
        file_buf[text_off + i] = g->code[i];
    }
    {
        uint32_t off = rodata_off;
        for (uint32_t i = 0u; i < g->string_count; i++) {
            for (uint32_t j = 0u; j < g->strings[i].len; j++) {
                file_buf[off++] = g->strings[i].data[j];
            }
            file_buf[off++] = 0u;
        }
    }
    for (uint32_t i = 0u; i < g->global_count; i++) {
        if (!g->globals[i].is_data) {
            continue;
        }
        if (g->globals[i].bss_off > g->data_size ||
            g->globals[i].size > g->data_size - g->globals[i].bss_off) {
            mya_free(file_buf);
            return -1;
        }
        write_global_init_data(file_buf + data_off + g->globals[i].bss_off, &g->globals[i]);
    }

    strtab = file_buf + strtab_off;
    strtab[0] = 0u;
    for (uint32_t i = 0u; i < g->func_count; i++) {
        uint32_t off = func_name_offsets[i];
        for (uint32_t j = 0u; j < g->funcs[i].name_len; j++) {
            strtab[off + j] = (uint8_t)g->funcs[i].name[j];
        }
        strtab[off + g->funcs[i].name_len] = 0u;
    }
    for (uint32_t i = 0u; i < g->global_count; i++) {
        uint32_t off = global_name_offsets[i];
        for (uint32_t j = 0u; j < g->globals[i].name_len; j++) {
            strtab[off + j] = (uint8_t)g->globals[i].name[j];
        }
        strtab[off + g->globals[i].name_len] = 0u;
    }
    for (uint32_t i = 0u; i < g->external_symbol_count; i++) {
        uint32_t off = external_name_offsets[i];
        for (uint32_t j = 0u; j < g->external_symbols[i].name_len; j++) {
            strtab[off + j] = (uint8_t)g->external_symbols[i].name[j];
        }
        strtab[off + g->external_symbols[i].name_len] = 0u;
    }
    for (uint32_t i = 0u; i < g->string_count; i++) {
        char name[MCC_MAX_FUNCTION_NAME];
        uint32_t off = g->obj_string_name_offsets[i];
        uint32_t j = 0u;
        make_string_symbol_name(name, sizeof(name), i);
        while (name[j]) {
            strtab[off + j] = (uint8_t)name[j];
            j++;
        }
        strtab[off + j] = 0u;
    }
    for (uint32_t i = 0u; i < (uint32_t)sizeof(shstr); i++) {
        file_buf[shstrtab_off + i] = (uint8_t)shstr[i];
    }

    sym = (elf64_sym_t*)(file_buf + symtab_off);
    sym_cursor = 1u;
    for (uint32_t i = 0u; i < g->func_count; i++) {
        if (g->funcs[i].is_static) {
            uint32_t next_off = (i + 1u < g->func_count) ? g->funcs[i + 1u].code_off : code_len;
            func_sym_index[i] = sym_cursor;
            sym[sym_cursor].st_name = func_name_offsets[i];
            sym[sym_cursor].st_info = (uint8_t)((ELF_ST_BIND_LOCAL << 4u) | ELF_ST_TYPE_FUNC);
            sym[sym_cursor].st_other = 0u;
            sym[sym_cursor].st_shndx = (uint16_t)sec_text;
            sym[sym_cursor].st_value = g->funcs[i].code_off;
            sym[sym_cursor].st_size = next_off >= g->funcs[i].code_off ? next_off - g->funcs[i].code_off : 0u;
            sym_cursor++;
        }
    }
    for (uint32_t i = 0u; i < g->global_count; i++) {
        if (g->globals[i].is_static && !g->globals[i].is_extern) {
            global_sym_index[i] = sym_cursor;
            sym[sym_cursor].st_name = global_name_offsets[i];
            sym[sym_cursor].st_info = (uint8_t)((ELF_ST_BIND_LOCAL << 4u) | ELF_ST_TYPE_OBJECT);
            sym[sym_cursor].st_other = 0u;
            sym[sym_cursor].st_shndx = (uint16_t)(g->globals[i].is_data ? sec_data : sec_bss);
            sym[sym_cursor].st_value = g->globals[i].bss_off;
            sym[sym_cursor].st_size = g->globals[i].size;
            sym_cursor++;
        }
    }
    for (uint32_t i = 0u; i < g->string_count; i++) {
        g->obj_string_sym_index[i] = sym_cursor;
        sym[sym_cursor].st_name = g->obj_string_name_offsets[i];
        sym[sym_cursor].st_info = (uint8_t)((ELF_ST_BIND_LOCAL << 4u) | ELF_ST_TYPE_OBJECT);
        sym[sym_cursor].st_other = 0u;
        sym[sym_cursor].st_shndx = (uint16_t)sec_rodata;
        sym[sym_cursor].st_value = g->obj_string_offsets[i];
        sym[sym_cursor].st_size = g->strings[i].len + 1u;
        sym_cursor++;
    }
    first_global_sym = sym_cursor;
    for (uint32_t i = 0u; i < g->func_count; i++) {
        if (!g->funcs[i].is_static) {
            uint32_t next_off = (i + 1u < g->func_count) ? g->funcs[i + 1u].code_off : code_len;
            func_sym_index[i] = sym_cursor;
            sym[sym_cursor].st_name = func_name_offsets[i];
            sym[sym_cursor].st_info = (uint8_t)((ELF_ST_BIND_GLOBAL << 4u) | ELF_ST_TYPE_FUNC);
            sym[sym_cursor].st_other = 0u;
            sym[sym_cursor].st_shndx = (uint16_t)sec_text;
            sym[sym_cursor].st_value = g->funcs[i].code_off;
            sym[sym_cursor].st_size = next_off >= g->funcs[i].code_off ? next_off - g->funcs[i].code_off : 0u;
            sym_cursor++;
        }
    }
    for (uint32_t i = 0u; i < g->global_count; i++) {
        if (!g->globals[i].is_static) {
            global_sym_index[i] = sym_cursor;
            sym[sym_cursor].st_name = global_name_offsets[i];
            sym[sym_cursor].st_info = (uint8_t)((ELF_ST_BIND_GLOBAL << 4u) | ELF_ST_TYPE_OBJECT);
            sym[sym_cursor].st_other = 0u;
            sym[sym_cursor].st_shndx = g->globals[i].is_extern
                ? ELF_SHN_UNDEF
                : (uint16_t)(g->globals[i].is_data ? sec_data : sec_bss);
            sym[sym_cursor].st_value = g->globals[i].is_extern ? 0u : g->globals[i].bss_off;
            sym[sym_cursor].st_size = g->globals[i].is_extern ? 0u : g->globals[i].size;
            sym_cursor++;
        }
    }
    for (uint32_t i = 0u; i < g->external_symbol_count; i++) {
        external_sym_index[i] = sym_cursor;
        sym[sym_cursor].st_name = external_name_offsets[i];
        sym[sym_cursor].st_info = (uint8_t)((ELF_ST_BIND_GLOBAL << 4u) | ELF_ST_TYPE_FUNC);
        sym[sym_cursor].st_other = 0u;
        sym[sym_cursor].st_shndx = ELF_SHN_UNDEF;
        sym[sym_cursor].st_value = 0u;
        sym[sym_cursor].st_size = 0u;
        sym_cursor++;
    }
    if (sym_cursor != sym_count) {
        mya_free(file_buf);
        return -1;
    }

    rela = (elf64_rela_t*)(file_buf + rela_text_off);
    for (uint32_t i = 0u; i < g->text_reloc_count; i++) {
        uint32_t symbol_index = 0u;
        for (uint32_t j = 0u; j < g->func_count; j++) {
            if (g->text_relocs[i].symbol_name_len == g->funcs[j].name_len &&
                str_eq_n(g->text_relocs[i].symbol_name, g->funcs[j].name, g->text_relocs[i].symbol_name_len)) {
                symbol_index = func_sym_index[j];
                break;
            }
        }
        for (uint32_t j = 0u; symbol_index == 0u && j < g->global_count; j++) {
            if (g->text_relocs[i].symbol_name_len == g->globals[j].name_len &&
                str_eq_n(g->text_relocs[i].symbol_name, g->globals[j].name, g->text_relocs[i].symbol_name_len)) {
                symbol_index = global_sym_index[j];
                break;
            }
        }
        for (uint32_t j = 0u; symbol_index == 0u && j < g->external_symbol_count; j++) {
            if (g->text_relocs[i].symbol_name_len == g->external_symbols[j].name_len &&
                str_eq_n(g->text_relocs[i].symbol_name, g->external_symbols[j].name, g->text_relocs[i].symbol_name_len)) {
                symbol_index = external_sym_index[j];
                break;
            }
        }
        if (symbol_index == 0u) {
            mya_puts("mcc: missing relocation symbol: ");
            mya_putln(g->text_relocs[i].symbol_name);
            mya_free(file_buf);
            return -1;
        }
        rela[i].r_offset = g->text_relocs[i].offset;
        rela[i].r_info = ((uint64_t)symbol_index << 32u) | (uint64_t)g->text_relocs[i].type;
        rela[i].r_addend = g->text_relocs[i].addend;
    }
    for (uint32_t i = 0u; i < g->str_patch_count; i++) {
        uint32_t ri = g->text_reloc_count + i;
        uint32_t si = g->str_patches[i].string_index;
        if (si >= g->string_count) {
            mya_free(file_buf);
            return -1;
        }
        rela[ri].r_offset = g->str_patches[i].disp_off;
        rela[ri].r_info = ((uint64_t)g->obj_string_sym_index[si] << 32u) | (uint64_t)ELF_RELOC_X86_64_PC32;
        rela[ri].r_addend = -4;
    }
    rela = (elf64_rela_t*)(file_buf + rela_data_off);
    {
        uint32_t ri = 0u;
        for (uint32_t i = 0u; i < g->global_count; i++) {
            mcc_global_t* glob = &g->globals[i];
            if (!glob->is_data) {
                continue;
            }
            for (uint32_t r = 0u; r < glob->init_reloc_count; r++) {
                uint32_t symbol_index = 0u;
                uint32_t reloc_off;
                if (ri >= data_reloc_count ||
                    glob->init_reloc_offsets[r] > glob->size ||
                    8u > glob->size - glob->init_reloc_offsets[r]) {
                    mya_free(file_buf);
                    return -1;
                }
                reloc_off = glob->bss_off + glob->init_reloc_offsets[r];
                if (reloc_off > g->data_size || 8u > g->data_size - reloc_off) {
                    mya_free(file_buf);
                    return -1;
                }
                if (glob->init_reloc_is_string[r]) {
                    uint32_t si = glob->init_reloc_string_indexes[r];
                    if (si >= g->string_count) {
                        mya_free(file_buf);
                        return -1;
                    }
                    symbol_index = g->obj_string_sym_index[si];
                }
                for (uint32_t j = 0u; symbol_index == 0u && j < g->func_count; j++) {
                    if (glob->init_reloc_name_lens[r] == g->funcs[j].name_len &&
                        str_eq_n(glob->init_reloc_names[r], g->funcs[j].name, glob->init_reloc_name_lens[r])) {
                        symbol_index = func_sym_index[j];
                        break;
                    }
                }
                for (uint32_t j = 0u; symbol_index == 0u && j < g->global_count; j++) {
                    if (glob->init_reloc_name_lens[r] == g->globals[j].name_len &&
                        str_eq_n(glob->init_reloc_names[r], g->globals[j].name, glob->init_reloc_name_lens[r])) {
                        symbol_index = global_sym_index[j];
                        break;
                    }
                }
                for (uint32_t j = 0u; symbol_index == 0u && j < g->external_symbol_count; j++) {
                    if (glob->init_reloc_name_lens[r] == g->external_symbols[j].name_len &&
                        str_eq_n(glob->init_reloc_names[r], g->external_symbols[j].name, glob->init_reloc_name_lens[r])) {
                        symbol_index = external_sym_index[j];
                        break;
                    }
                }
                if (symbol_index == 0u) {
                    mya_puts("mcc: missing data relocation symbol: ");
                    mya_putln(glob->init_reloc_names[r]);
                    mya_free(file_buf);
                    return -1;
                }
                rela[ri].r_offset = reloc_off;
                rela[ri].r_info = ((uint64_t)symbol_index << 32u) | (uint64_t)ELF_RELOC_X86_64_64;
                rela[ri].r_addend = 0;
                ri++;
            }
        }
        if (ri != data_reloc_count) {
            mya_free(file_buf);
            return -1;
        }
    }

    sh = (elf64_shdr_t*)(file_buf + shoff);
    sh[sec_text].sh_name = sh_text_name;
    sh[sec_text].sh_type = ELF_SH_TYPE_PROGBITS;
    sh[sec_text].sh_flags = ELF_SH_FLAGS_ALLOC | ELF_SH_FLAGS_EXECINSTR;
    sh[sec_text].sh_addr = 0u;
    sh[sec_text].sh_offset = text_off;
    sh[sec_text].sh_size = code_len;
    sh[sec_text].sh_link = 0u;
    sh[sec_text].sh_info = 0u;
    sh[sec_text].sh_addralign = 16u;
    sh[sec_text].sh_entsize = 0u;

    sh[sec_rela_text].sh_name = sh_rela_text_name;
    sh[sec_rela_text].sh_type = ELF_SH_TYPE_RELA;
    sh[sec_rela_text].sh_flags = 0u;
    sh[sec_rela_text].sh_addr = 0u;
    sh[sec_rela_text].sh_offset = rela_text_off;
    sh[sec_rela_text].sh_size = rela_text_size;
    sh[sec_rela_text].sh_link = sec_symtab;
    sh[sec_rela_text].sh_info = sec_text;
    sh[sec_rela_text].sh_addralign = 8u;
    sh[sec_rela_text].sh_entsize = sizeof(elf64_rela_t);

    sh[sec_rela_data].sh_name = sh_rela_data_name;
    sh[sec_rela_data].sh_type = ELF_SH_TYPE_RELA;
    sh[sec_rela_data].sh_flags = 0u;
    sh[sec_rela_data].sh_addr = 0u;
    sh[sec_rela_data].sh_offset = rela_data_off;
    sh[sec_rela_data].sh_size = rela_data_size;
    sh[sec_rela_data].sh_link = sec_symtab;
    sh[sec_rela_data].sh_info = sec_data;
    sh[sec_rela_data].sh_addralign = 8u;
    sh[sec_rela_data].sh_entsize = sizeof(elf64_rela_t);

    sh[sec_rodata].sh_name = sh_rodata_name;
    sh[sec_rodata].sh_type = ELF_SH_TYPE_PROGBITS;
    sh[sec_rodata].sh_flags = ELF_SH_FLAGS_ALLOC;
    sh[sec_rodata].sh_addr = 0u;
    sh[sec_rodata].sh_offset = rodata_off;
    sh[sec_rodata].sh_size = rodata_len;
    sh[sec_rodata].sh_link = 0u;
    sh[sec_rodata].sh_info = 0u;
    sh[sec_rodata].sh_addralign = 1u;
    sh[sec_rodata].sh_entsize = 0u;

    sh[sec_data].sh_name = sh_data_name;
    sh[sec_data].sh_type = ELF_SH_TYPE_PROGBITS;
    sh[sec_data].sh_flags = ELF_SH_FLAGS_ALLOC | ELF_SH_FLAGS_WRITE;
    sh[sec_data].sh_addr = 0u;
    sh[sec_data].sh_offset = data_off;
    sh[sec_data].sh_size = g->data_size;
    sh[sec_data].sh_link = 0u;
    sh[sec_data].sh_info = 0u;
    sh[sec_data].sh_addralign = 8u;
    sh[sec_data].sh_entsize = 0u;

    sh[sec_bss].sh_name = sh_bss_name;
    sh[sec_bss].sh_type = ELF_SH_TYPE_NOBITS;
    sh[sec_bss].sh_flags = ELF_SH_FLAGS_ALLOC | ELF_SH_FLAGS_WRITE;
    sh[sec_bss].sh_addr = 0u;
    sh[sec_bss].sh_offset = bss_file_off;
    sh[sec_bss].sh_size = g->bss_size;
    sh[sec_bss].sh_link = 0u;
    sh[sec_bss].sh_info = 0u;
    sh[sec_bss].sh_addralign = 8u;
    sh[sec_bss].sh_entsize = 0u;

    sh[sec_symtab].sh_name = sh_symtab_name;
    sh[sec_symtab].sh_type = ELF_SH_TYPE_SYMTAB;
    sh[sec_symtab].sh_flags = 0u;
    sh[sec_symtab].sh_addr = 0u;
    sh[sec_symtab].sh_offset = symtab_off;
    sh[sec_symtab].sh_size = sym_count * (uint32_t)sizeof(elf64_sym_t);
    sh[sec_symtab].sh_link = sec_strtab;
    sh[sec_symtab].sh_info = first_global_sym;
    sh[sec_symtab].sh_addralign = 8u;
    sh[sec_symtab].sh_entsize = sizeof(elf64_sym_t);

    sh[sec_strtab].sh_name = sh_strtab_name;
    sh[sec_strtab].sh_type = ELF_SH_TYPE_STRTAB;
    sh[sec_strtab].sh_flags = 0u;
    sh[sec_strtab].sh_addr = 0u;
    sh[sec_strtab].sh_offset = strtab_off;
    sh[sec_strtab].sh_size = strtab_len;
    sh[sec_strtab].sh_link = 0u;
    sh[sec_strtab].sh_info = 0u;
    sh[sec_strtab].sh_addralign = 1u;
    sh[sec_strtab].sh_entsize = 0u;

    sh[sec_shstrtab].sh_name = sh_shstrtab_name;
    sh[sec_shstrtab].sh_type = ELF_SH_TYPE_STRTAB;
    sh[sec_shstrtab].sh_flags = 0u;
    sh[sec_shstrtab].sh_addr = 0u;
    sh[sec_shstrtab].sh_offset = shstrtab_off;
    sh[sec_shstrtab].sh_size = sizeof(shstr);
    sh[sec_shstrtab].sh_link = 0u;
    sh[sec_shstrtab].sh_info = 0u;
    sh[sec_shstrtab].sh_addralign = 1u;
    sh[sec_shstrtab].sh_entsize = 0u;

    if (write_output_file(out_path, file_buf, file_size) != 0) {
        mya_free(file_buf);
        return -1;
    }

    mya_free(file_buf);
    return 0;
}

static uint8_t mcc_path_is_src(const char* path) {
    return (uint8_t)(path &&
        path[0] == '/' &&
        path[1] == 's' &&
        path[2] == 'r' &&
        path[3] == 'c' &&
        path[4] == '/');
}

static void mcc_read_debug(const char* what, const char* path) {
    if (!mcc_path_is_src(path)) {
        return;
    }
    mya_puts("mcc: read_file ");
    mya_puts(what ? what : "failed");
    mya_puts(": ");
    mya_putln(path ? path : "(null)");
}

static int read_file_all_ex(const char* path, uint8_t** out_buf, uint32_t* out_size, uint8_t quiet) {
    int32_t fd = -1;
    int open_rc;
    myaos_posix_stat_t st;
    uint8_t* buf;
    uint32_t total = 0u;

    if (g_mcc_trace) {
        mya_puts("mcc: trace: open ");
        mya_putln(path ? path : "(null)");
    }
    open_rc = mya_posix_open(path, MYAOS_POSIX_O_RDONLY, &fd);
    if (g_mcc_trace) {
        mya_puts("mcc: trace: open rc=");
        mya_put_u32((uint32_t)open_rc);
        mya_puts(" fd=");
        mya_put_u32((uint32_t)fd);
        mya_puts("\n");
    }
    if (open_rc != 0 || fd < 0) {
        if (!quiet) {
            mcc_read_debug("open failed", path);
        }
        return -1;
    }
    if (mya_posix_fstat(fd, &st) != 0 || st.size == 0u || st.size > MCC_MAX_SOURCE_SIZE) {
        if (!quiet) {
            mcc_read_debug("fstat failed", path);
        }
        (void)mya_posix_close(fd);
        return -1;
    }

    buf = (uint8_t*)mya_malloc((size_t)st.size + 1u);
    if (!buf) {
        if (!quiet) {
            mcc_read_debug("malloc failed", path);
        }
        (void)mya_posix_close(fd);
        return -1;
    }

    while (total < (uint32_t)st.size) {
        uint32_t got = 0u;
        uint32_t want = (uint32_t)st.size - total;
        int read_rc;
        read_rc = mya_posix_read(fd, buf + total, want, &got);
        if (read_rc != 0) {
            if (!quiet) {
                mcc_read_debug("read failed", path);
            }
            (void)mya_posix_close(fd);
            mya_free(buf);
            return -1;
        }
        if (got == 0u) {
            break;
        }
        total += got;
    }
    (void)mya_posix_close(fd);

    buf[total] = 0u;
    *out_buf = buf;
    *out_size = total;
    return 0;
}

static int read_file_all(const char* path, uint8_t** out_buf, uint32_t* out_size) {
    return read_file_all_ex(path, out_buf, out_size, 0u);
}

static int read_file_all_quiet(const char* path, uint8_t** out_buf, uint32_t* out_size) {
    return read_file_all_ex(path, out_buf, out_size, 1u);
}

static uint32_t skip_c_quoted_text(const char* text, uint32_t len, uint32_t pos, char quote) {
    pos++;
    while (pos < len) {
        if (text[pos] == '\\' && pos + 1u < len) {
            pos += 2u;
            continue;
        }
        if (text[pos] == quote) {
            pos++;
            break;
        }
        pos++;
    }
    return pos;
}

static uint32_t skip_c_comment_text(const char* text, uint32_t len, uint32_t pos) {
    if (pos + 1u >= len || text[pos] != '/') {
        return pos;
    }
    if (text[pos + 1u] == '/') {
        pos += 2u;
        while (pos < len && text[pos] != '\n') {
            pos++;
        }
        return pos;
    }
    if (text[pos + 1u] == '*') {
        pos += 2u;
        while (pos + 1u < len && !(text[pos] == '*' && text[pos + 1u] == '/')) {
            pos++;
        }
        return (pos + 1u < len) ? pos + 2u : len;
    }
    return pos;
}

static int find_c_function_span_end(const char* text, uint32_t len, uint32_t start, uint32_t* out_end) {
    uint32_t pos = start;
    uint32_t depth = 0u;

    while (pos < len) {
        uint32_t skipped = skip_c_comment_text(text, len, pos);
        if (skipped != pos) {
            pos = skipped;
            continue;
        }
        if (text[pos] == '"' || text[pos] == '\'') {
            pos = skip_c_quoted_text(text, len, pos, text[pos]);
            continue;
        }
        if (text[pos] == '{') {
            depth = 1u;
            pos++;
            break;
        }
        pos++;
    }
    if (depth == 0u) {
        return -1;
    }

    while (pos < len) {
        uint32_t skipped = skip_c_comment_text(text, len, pos);
        if (skipped != pos) {
            pos = skipped;
            continue;
        }
        if (text[pos] == '"' || text[pos] == '\'') {
            pos = skip_c_quoted_text(text, len, pos, text[pos]);
            continue;
        }
        if (text[pos] == '{') {
            depth++;
        } else if (text[pos] == '}') {
            depth--;
            if (depth == 0u) {
                *out_end = pos + 1u;
                return 0;
            }
        }
        pos++;
    }
    return -1;
}

static uint8_t source_contains_ident_text(
    const char* text,
    uint32_t len,
    const char* name,
    uint32_t name_len
) {
    uint32_t max_start;
    char first_char;
    if (!text || !name || name_len == 0u) {
        return 0u;
    }
    if (name_len > len) {
        return 0u;
    }
    first_char = name[0];
    max_start = len - name_len;
    for (uint32_t i = 0u; i <= max_start; i++) {
        if (text[i] != first_char) {
            continue;
        }
        if ((i == 0u || !is_ident_char(text[i - 1u])) &&
            str_eq_n(text + i, name, name_len) &&
            (i + name_len == len || !is_ident_char(text[i + name_len]))) {
            return 1u;
        }
    }
    return 0u;
}

static uint8_t inline_helper_seen(
    const char* names,
    const uint32_t* lens,
    uint32_t count,
    const char* name,
    uint32_t name_len
) {
    if (!names || !lens || !name || name_len == 0u) {
        return 0u;
    }
    for (uint32_t i = 0u; i < count; i++) {
        if (lens[i] == name_len &&
            str_eq_n(names + i * MCC_MAX_FUNCTION_NAME, name, name_len)) {
            return 1u;
        }
    }
    return 0u;
}

static int inline_helper_remember(
    char* names,
    uint32_t* lens,
    uint32_t* count,
    const char* name,
    uint32_t name_len
) {
    char* slot;
    if (!names || !lens || !count || !name || name_len == 0u ||
        name_len + 1u > MCC_MAX_FUNCTION_NAME ||
        *count >= MCC_MAX_INLINE_HELPERS) {
        return -1;
    }
    slot = names + *count * MCC_MAX_FUNCTION_NAME;
    copy_text(slot, MCC_MAX_FUNCTION_NAME, name, name_len);
    lens[*count] = name_len;
    *count = *count + 1u;
    return 0;
}

static int append_marked_inline_source_from_header(
    const uint8_t* header,
    uint32_t header_len,
    uint8_t include_all,
    const char* source,
    uint32_t source_len,
    uint8_t* out,
    uint32_t out_cap,
    uint32_t* out_pos,
    char* included_names,
    uint32_t* included_lens,
    uint32_t* included_count,
    uint8_t* out_appended
) {
    const char marker[] = "MCC_INLINE";
    const uint32_t marker_len = 10u;

    if (!header || !out || !out_pos || !included_names || !included_lens ||
        !included_count || !out_appended) {
        return -1;
    }
    for (uint32_t i = 0u; i + marker_len <= header_len; i++) {
        uint32_t fn_start;
        uint32_t fn_end;
        uint32_t span_len;
        uint32_t name_start;
        uint32_t name_len;
        if ((i > 0u && is_ident_char((char)header[i - 1u])) ||
            !str_eq_n((const char*)header + i, marker, marker_len) ||
            (i + marker_len < header_len && is_ident_char((char)header[i + marker_len]))) {
            continue;
        }
        name_start = i + marker_len;
        while (name_start < header_len && is_space((char)header[name_start])) {
            name_start++;
        }
        if (name_start >= header_len || !is_ident_start((char)header[name_start])) {
            continue;
        }
        name_len = 1u;
        while (name_start + name_len < header_len &&
               is_ident_char((char)header[name_start + name_len])) {
            name_len++;
        }
        if (inline_helper_seen(included_names, included_lens, *included_count,
                               (const char*)header + name_start, name_len)) {
            continue;
        }
        if (!include_all) {
            uint8_t source_has;
            uint8_t out_has;
            source_has = source_contains_ident_text(source, source_len, (const char*)header + name_start, name_len);
            out_has = source_contains_ident_text((const char*)out, *out_pos, (const char*)header + name_start, name_len);
            if (!source_has && !out_has) {
                continue;
            }
        }
        fn_start = text_line_end((const char*)header, header_len, i);
        if (fn_start < header_len && header[fn_start] == '\n') {
            fn_start++;
        }
        while (fn_start < header_len && is_space((char)header[fn_start])) {
            fn_start++;
        }
        if (find_c_function_span_end((const char*)header, header_len, fn_start, &fn_end) != 0 ||
            fn_end <= fn_start) {
            mya_putln("mcc: inline helper span failed");
            return -1;
        }
        span_len = fn_end - fn_start;
        if (span_len >= out_cap || *out_pos > out_cap - span_len - 1u) {
            mya_putln("mcc: inline helper buffer too small");
            return -1;
        }
        for (uint32_t j = 0u; j < span_len; j++) {
            out[*out_pos + j] = header[fn_start + j];
        }
        *out_pos += span_len;
        out[(*out_pos)++] = '\n';
        if (inline_helper_remember(included_names, included_lens, included_count,
                                   (const char*)header + name_start, name_len) != 0) {
            mya_putln("mcc: too many inline helpers");
            return -1;
        }
        *out_appended = 1u;
        i = fn_end;
    }
    return 0;
}

static uint8_t source_includes_basename(
    const char* text,
    uint32_t len,
    const char* basename,
    uint32_t basename_len
) {
    uint32_t pos = 0u;
    uint32_t scan_len = len;
    if (!text || !basename || basename_len == 0u) {
        return 0u;
    }
    if (scan_len > 16384u) {
        scan_len = 16384u;
    }
    while (pos < scan_len) {
        uint32_t line_start = pos;
        uint32_t line_end = text_line_end(text, scan_len, line_start);
        uint32_t p = line_start;
        uint32_t name_start;
        uint32_t name_end;
        uint32_t base_start;
        char closer;

        skip_text_space(text, line_end, &p);
        if (p < line_end && text[p] == '#') {
            p++;
            skip_text_space(text, line_end, &p);
            if (p + 7u <= line_end &&
                str_eq_n(text + p, "include", 7u) &&
                (p + 7u == line_end || !is_ident_char(text[p + 7u]))) {
                p += 7u;
                skip_text_space(text, line_end, &p);
                if (p < line_end && (text[p] == '"' || text[p] == '<')) {
                    closer = text[p] == '"' ? '"' : '>';
                    p++;
                    name_start = p;
                    while (p < line_end && text[p] != closer) {
                        p++;
                    }
                    if (p < line_end) {
                        name_end = p;
                        base_start = name_start;
                        for (uint32_t i = name_start; i < name_end; i++) {
                            if (text[i] == '/' || text[i] == '\\') {
                                base_start = i + 1u;
                            }
                        }
                        if (name_end - base_start == basename_len &&
                            str_eq_n(text + base_start, basename, basename_len)) {
                            return 1u;
                        }
                    }
                }
            }
        }

        pos = line_end;
        if (pos < scan_len && text[pos] == '\n') {
            pos++;
        }
    }
    return 0u;
}

static const char* inline_loader_header_path(uint32_t idx) {
    if (idx == 0u) {
        return MCC_MYAOS_HEADER_PATH;
    }
    if (idx == 1u) {
        return MCC_LIBC_HEADER_PATH;
    }
    if (idx == 2u) {
        return MCC_NETUTIL_HEADER_PATH;
    }
    if (idx == 3u) {
        return MCC_DYNLOAD_HEADER_PATH;
    }
    return NULL;
}

static int load_myaos_marked_inline_source(const char* src, uint32_t src_len, uint8_t** out_buf, uint32_t* out_len) {
    uint32_t included_count = 0u;
    uint32_t out_cap = 1u;
    uint8_t* out = NULL;
    uint32_t out_pos = 0u;
    uint8_t header_included[4];

    *out_buf = NULL;
    *out_len = 0u;
    for (uint32_t i = 0u; i < 4u; i++) {
        g_inline_headers[i] = NULL;
        g_inline_header_lens[i] = 0u;
        header_included[i] = 0u;
    }
    for (uint32_t i = 0u; i < 4u; i++) {
        const char* path = inline_loader_header_path(i);
        if (!path) {
            continue;
        }
        if (i == 0u) {
            header_included[i] = source_includes_basename(src, src_len, "myaos.h", 7u);
        } else {
            const char* basename = NULL;
            uint32_t basename_len = 0u;

            if (i == 1u) {
                basename = "libc.h";
                basename_len = 6u;
            } else if (i == 2u) {
                basename = "netutil.h";
                basename_len = 9u;
            } else if (i == 3u) {
                basename = "dynload.h";
                basename_len = 9u;
            }
            if (!basename || !source_includes_basename(src, src_len, basename, basename_len)) {
                continue;
            }
            header_included[i] = 1u;
        }
        if (read_file_all(path, &g_inline_headers[i], &g_inline_header_lens[i]) == 0) {
            if (g_inline_header_lens[i] > MCC_MAX_INLINE_SOURCE_SIZE ||
                out_cap > MCC_MAX_INLINE_SOURCE_SIZE - g_inline_header_lens[i] - 1u) {
                for (uint32_t j = 0u; j <= i; j++) {
                    mya_free(g_inline_headers[j]);
                    g_inline_headers[j] = NULL;
                    g_inline_header_lens[j] = 0u;
                }
                mya_putln("mcc: inline helper source too large");
                return -1;
            }
            out_cap += g_inline_header_lens[i] + 1u;
        }
    }
    if (out_cap == 1u) {
        return 0;
    }
    out = (uint8_t*)mya_malloc(out_cap);
    if (!out) {
        for (uint32_t i = 0u; i < 4u; i++) {
            mya_free(g_inline_headers[i]);
            g_inline_headers[i] = NULL;
            g_inline_header_lens[i] = 0u;
        }
        mya_putln("mcc: inline helper allocation failed");
        return -1;
    }

    for (;;) {
        uint8_t appended = 0u;
        for (uint32_t i = 0u; i < 4u; i++) {
            if (g_inline_headers[i] &&
                append_marked_inline_source_from_header(
                    g_inline_headers[i],
                    g_inline_header_lens[i],
                    header_included[i],
                    src,
                    src_len,
                    out,
                    out_cap,
                    &out_pos,
                    g_inline_included_names,
                    g_inline_included_lens,
                    &included_count,
                    &appended
                ) != 0) {
                mya_puts("mcc: inline helper append failed index=");
                mya_put_u32(i);
                mya_puts("\n");
                mya_free(out);
                for (uint32_t j = 0u; j < 4u; j++) {
                    mya_free(g_inline_headers[j]);
                    g_inline_headers[j] = NULL;
                    g_inline_header_lens[j] = 0u;
                }
                return -1;
            }
        }
        if (!appended) {
            break;
        }
    }

    for (uint32_t i = 0u; i < 4u; i++) {
        mya_free(g_inline_headers[i]);
        g_inline_headers[i] = NULL;
        g_inline_header_lens[i] = 0u;
    }
    if (out_pos == 0u) {
        mya_free(out);
        return 0;
    }
    out[out_pos] = 0u;
    *out_buf = out;
    *out_len = out_pos;
    return 0;
}

static void skip_text_space(const char* text, uint32_t len, uint32_t* pos) {
    while (*pos < len && is_space(text[*pos])) {
        (*pos)++;
    }
}

static int parse_text_ident(const char* text, uint32_t len, uint32_t* pos, char* out, uint32_t out_cap, uint32_t* out_len) {
    uint32_t start;
    uint32_t n;
    skip_text_space(text, len, pos);
    if (*pos >= len || !is_ident_start(text[*pos])) {
        return -1;
    }
    start = *pos;
    (*pos)++;
    while (*pos < len && is_ident_char(text[*pos])) {
        (*pos)++;
    }
    n = *pos - start;
    if (n + 1u > out_cap) {
        return -1;
    }
    copy_text(out, out_cap, text + start, n);
    if (out_len) {
        *out_len = n;
    }
    return 0;
}

static int parse_text_u32(const char* text, uint32_t len, uint32_t* pos, uint32_t* out) {
    uint32_t value = 0u;
    uint8_t digit;
    skip_text_space(text, len, pos);
    if (*pos >= len || !is_digit(text[*pos])) {
        return -1;
    }
    if (text[*pos] == '0' && *pos + 1u < len && (text[*pos + 1u] == 'x' || text[*pos + 1u] == 'X')) {
        *pos += 2u;
        if (*pos >= len || parse_hex_digit(text[*pos], &digit) != 0) {
            return -1;
        }
        while (*pos < len && parse_hex_digit(text[*pos], &digit) == 0) {
            if (value > 0x0FFFFFFFu) {
                return -1;
            }
            value = value * 16u + digit;
            (*pos)++;
        }
    } else {
        while (*pos < len && is_digit(text[*pos])) {
            digit = (uint8_t)(text[*pos] - '0');
            if (value > 429496729u || (value == 429496729u && digit > 5u)) {
                return -1;
            }
            value = value * 10u + digit;
            (*pos)++;
        }
    }
    while (*pos < len && (text[*pos] == 'u' || text[*pos] == 'U' || text[*pos] == 'l' || text[*pos] == 'L')) {
        (*pos)++;
    }
    *out = value;
    return 0;
}

static int text_symbol_value_u32(const char* text, uint32_t len, const char* name, uint32_t name_len, uint32_t* out) {
    if (!text || !name || !out || name_len == 0u) {
        return -1;
    }
    for (uint32_t i = 0u; i + name_len < len; i++) {
        uint32_t pos;
        if ((i > 0u && is_ident_char(text[i - 1u])) || !str_eq_n(text + i, name, name_len) ||
            (i + name_len < len && is_ident_char(text[i + name_len]))) {
            continue;
        }
        pos = i + name_len;
        skip_text_space(text, len, &pos);
        if (pos >= len || text[pos] != '=') {
            continue;
        }
        pos++;
        if (parse_text_u32(text, len, &pos, out) == 0) {
            return 0;
        }
    }
    return -1;
}

static int codegen_add_abi_syscall(
    codegen_t* g,
    const char* func_name,
    uint32_t func_len,
    const char* syscall_name,
    uint32_t syscall_len,
    uint32_t syscall_no,
    uint32_t arg_count
) {
    abi_syscall_t* spec;
    if (!g || func_len == 0u || syscall_len == 0u || func_len + 1u > MCC_MAX_ABI_NAME ||
        syscall_len + 1u > MCC_MAX_ABI_NAME || arg_count > 5u) {
        return -1;
    }
    if (g->abi_syscall_count >= MCC_MAX_ABI_SYSCALLS) {
        return -1;
    }
    spec = &g->abi_syscalls[g->abi_syscall_count++];
    copy_text(spec->func_name, MCC_MAX_ABI_NAME, func_name, func_len);
    spec->func_name_len = func_len;
    copy_text(spec->syscall_name, MCC_MAX_ABI_NAME, syscall_name, syscall_len);
    spec->syscall_name_len = syscall_len;
    spec->syscall_no = syscall_no;
    spec->arg_count = (uint8_t)arg_count;
    return 0;
}

static int load_myaos_abi_from_headers(codegen_t* g) {
    uint8_t* myaos = NULL;
    uint8_t* syscall = NULL;
    uint32_t myaos_len = 0u;
    uint32_t syscall_len = 0u;
    const char marker[] = "MCC_SYSCALL";
    uint32_t marker_len = 11u;
    int rc = 0;

    if (read_file_all(MCC_MYAOS_HEADER_PATH, &myaos, &myaos_len) != 0 ||
        read_file_all(MCC_MYAOS_SYSCALL_HEADER_PATH, &syscall, &syscall_len) != 0) {
        mya_free(myaos);
        mya_free(syscall);
        return 0;
    }

    for (uint32_t i = 0u; i + marker_len < myaos_len; i++) {
        char func_name[MCC_MAX_ABI_NAME];
        char syscall_name[MCC_MAX_ABI_NAME];
        uint32_t func_len = 0u;
        uint32_t syscall_name_len = 0u;
        uint32_t syscall_no = 0u;
        uint32_t arg_count = 0u;
        uint32_t pos;

        if ((i > 0u && is_ident_char((char)myaos[i - 1u])) ||
            !str_eq_n((const char*)myaos + i, marker, marker_len) ||
            (i + marker_len < myaos_len && is_ident_char((char)myaos[i + marker_len]))) {
            continue;
        }

        pos = i + marker_len;
        if (parse_text_ident((const char*)myaos, myaos_len, &pos, func_name, sizeof(func_name), &func_len) != 0 ||
            parse_text_ident((const char*)myaos, myaos_len, &pos, syscall_name, sizeof(syscall_name), &syscall_name_len) != 0 ||
            parse_text_u32((const char*)myaos, myaos_len, &pos, &arg_count) != 0 ||
            text_symbol_value_u32((const char*)syscall, syscall_len, syscall_name, syscall_name_len, &syscall_no) != 0) {
            continue;
        }
        if (codegen_add_abi_syscall(g, func_name, func_len, syscall_name, syscall_name_len, syscall_no, arg_count) != 0) {
            rc = -1;
            break;
        }
    }

    mya_free(myaos);
    mya_free(syscall);
    return rc;
}

static uint32_t mcc_cstr_len_limit(const char* s, uint32_t limit) {
    uint32_t len = 0u;
    while (len < limit && s[len]) {
        len++;
    }
    return len;
}

static int mcc_validate_cli_define(const char* def) {
    uint32_t len;
    uint32_t pos = 0u;

    if (!def || !def[0]) {
        return -1;
    }
    len = mcc_cstr_len_limit(def, MCC_MAX_DEFINE_LINE);
    if (len == MCC_MAX_DEFINE_LINE && def[len]) {
        return -1;
    }
    if (!is_ident_start(def[pos])) {
        return -1;
    }
    pos++;
    while (pos < len && is_ident_char(def[pos])) {
        pos++;
    }
    if (pos == len) {
        return 0;
    }
    if (def[pos] != '=') {
        return -1;
    }
    pos++;
    while (pos < len) {
        if (def[pos] == '\n' || def[pos] == '\r') {
            return -1;
        }
        pos++;
    }
    return 0;
}

static int mcc_add_cli_define(mcc_opts_t* out, const char* def) {
    if (!out || mcc_validate_cli_define(def) != 0 || out->define_count >= MCC_MAX_CLI_DEFINES) {
        return -1;
    }
    out->defines[out->define_count++] = def;
    return 0;
}

static int mcc_apply_cli_defines(mcc_opts_t* opts, uint8_t** src, uint32_t* src_len) {
    uint32_t prefix_len = 0u;
    uint32_t total_len;
    uint32_t pos = 0u;
    uint8_t* combined;

    if (!opts || !src || !*src || !src_len || opts->define_count == 0u) {
        return 0;
    }

    for (uint32_t i = 0u; i < opts->define_count; i++) {
        const char* def = opts->defines[i];
        uint32_t def_len = mcc_cstr_len_limit(def, MCC_MAX_DEFINE_LINE);
        uint32_t name_len = 0u;
        while (name_len < def_len && def[name_len] != '=') {
            name_len++;
        }
        if (prefix_len > MCC_MAX_INLINE_SOURCE_SIZE - 10u - def_len) {
            return -1;
        }
        prefix_len += 8u + name_len + 1u;
        if (name_len < def_len) {
            prefix_len += def_len - name_len - 1u;
        } else {
            prefix_len += 1u;
        }
        prefix_len++;
    }
    if (*src_len > MCC_MAX_INLINE_SOURCE_SIZE - prefix_len) {
        return -1;
    }
    total_len = prefix_len + *src_len;
    combined = (uint8_t*)mya_malloc(total_len + 1u);
    if (!combined) {
        return -1;
    }
    for (uint32_t i = 0u; i < opts->define_count; i++) {
        const char* def = opts->defines[i];
        uint32_t def_len = mcc_cstr_len_limit(def, MCC_MAX_DEFINE_LINE);
        uint32_t name_len = 0u;
        while (name_len < def_len && def[name_len] != '=') {
            name_len++;
        }
        if (text_append_span(combined, total_len + 1u, &pos, "#define ", 8u) != 0 ||
            text_append_span(combined, total_len + 1u, &pos, def, name_len) != 0 ||
            text_append_char(combined, total_len + 1u, &pos, ' ') != 0) {
            mya_free(combined);
            return -1;
        }
        if (name_len < def_len) {
            if (text_append_span(combined, total_len + 1u, &pos, def + name_len + 1u, def_len - name_len - 1u) != 0) {
                mya_free(combined);
                return -1;
            }
        } else if (text_append_char(combined, total_len + 1u, &pos, '1') != 0) {
            mya_free(combined);
            return -1;
        }
        if (text_append_char(combined, total_len + 1u, &pos, '\n') != 0) {
            mya_free(combined);
            return -1;
        }
    }
    for (uint32_t i = 0u; i < *src_len; i++) {
        combined[pos++] = (*src)[i];
    }
    combined[pos] = 0u;
    mya_free(*src);
    *src = combined;
    *src_len = pos;
    return 0;
}

static int parse_cli(int argc, char** argv, mcc_opts_t* out) {
    out->path_in = NULL;
    out->path_out = "a.out";
    out->define_count = 0u;
    out->compile_only = 0u;
    out->output_set = 0u;
    out->trace = 0u;
    out->trace_verbose = 0u;

    for (int i = 1; i < argc; i++) {
        const char* arg = argv[i];
        if (mya_streq(arg, "--version")) {
            mya_putln("mcc 0.6.0 (native MCC1 only; no tcc passthrough)");
            return 1;
        }
        if (mya_streq(arg, "--features")) {
            mya_putln("mcc features:");
            mya_putln("- multiple functions with int/char/void type forms");
            mya_putln("- params/locals: int, char*, const char*, void* (up to 32 call args)");
            mya_putln("- statements: block, int decl, assign, if/else, while, for, break/continue, return");
            mya_putln("- expressions: + - * / % == != < <= > >= && || unary - !");
            mya_putln("- calls: user functions, printf(\"...\"), puts(\"...\")");
            mya_putln("- object mode: -c emits a simple ET_REL object for self-contained translation units");
            mya_putln("- preprocessor: object/function #define, #if/#ifdef/#ifndef, and -DNAME[=VALUE]");
            mya_putln("- myaos direct syscall wrappers: loaded from /assets/myaos.h metadata");
            return 1;
        }
        if (mya_streq(arg, "--trace")) {
            out->trace = 1u;
            continue;
        }
        if (mya_streq(arg, "--trace-verbose")) {
            out->trace = 1u;
            out->trace_verbose = 1u;
            continue;
        }
        if (mya_streq(arg, "--tcc")) {
            mya_putln("mcc: --tcc mode was removed; use native mcc options");
            return -1;
        }
        if (mya_streq(arg, "-o")) {
            if (i + 1 >= argc) {
                return -1;
            }
            out->path_out = argv[++i];
            out->output_set = 1u;
            continue;
        }
        if (mya_streq(arg, "-c")) {
            out->compile_only = 1u;
            continue;
        }
        if (arg[0] == '-' && arg[1] == 'D') {
            const char* def = arg + 2;
            if (!def[0]) {
                if (i + 1 >= argc) {
                    return -1;
                }
                def = argv[++i];
            }
            if (mcc_add_cli_define(out, def) != 0) {
                return -1;
            }
            continue;
        }
        if (arg[0] == '-') {
            mya_puts("mcc: unsupported option: ");
            mya_putln(arg);
            return -1;
        }
        if (out->path_in) {
            mya_putln("mcc: only one input source is supported");
            return -1;
        }
        out->path_in = arg;
    }

    if (!out->path_in) {
        return -1;
    }
    if (out->compile_only && !out->output_set) {
        out->path_out = "a.o";
    }

    return 0;
}

int program_main(int argc, char** argv) {
    mcc_opts_t opts;
    int cli_rc;
    uint8_t* src = NULL;
    uint32_t src_len = 0u;
    uint8_t* inline_src = NULL;
    uint32_t inline_len = 0u;
    uint8_t* parse_src = NULL;
    uint32_t parse_len = 0u;
    token_t* toks = NULL;
    token_vec_t tv;
    parser_t* p = NULL;
    codegen_t* g = NULL;
    uint32_t tok_cap = 0u;

    if (argc < 2) {
        mya_putln("usage: mcc [-c] [-DNAME[=VALUE]] <input.c> [-o output]");
        mya_putln("       mcc --features");
        return 1;
    }

    cli_rc = parse_cli(argc, argv, &opts);
    if (cli_rc == 1) {
        return 0;
    }
    if (cli_rc != 0) {
        mya_putln("mcc: invalid arguments");
        return 2;
    }
    g_mcc_trace = opts.trace;
    g_mcc_trace_verbose = opts.trace_verbose;

    if (opts.trace) {
        mya_putln("mcc: trace: allocate codegen struct");
        mya_puts("mcc: trace: sizes token=");
        mya_put_u32((uint32_t)sizeof(token_t));
        mya_puts(" parser=");
        mya_put_u32((uint32_t)sizeof(parser_t));
        mya_puts(" codegen=");
        mya_put_u32((uint32_t)sizeof(codegen_t));
        mya_puts("\n");
    }
    g = (codegen_t*)mya_calloc(1u, sizeof(codegen_t));
    if (!g) {
        mya_putln("mcc: out of memory (codegen)");
        return 9;
    }
    g->code = (uint8_t*)mya_malloc(MCC_INITIAL_CODE_SIZE);
    if (!g->code) {
        free_codegen_state(g);
        mya_putln("mcc: out of memory (code)");
        return 10;
    }
    g->cap = MCC_INITIAL_CODE_SIZE;
    if (opts.trace) {
        mya_putln("mcc: trace: load abi");
    }
    if (load_myaos_abi_from_headers(g) != 0) {
        free_codegen_state(g);
        mya_putln("mcc: failed to load myaos.h ABI metadata");
        return 11;
    }
    if (opts.trace) {
        mya_puts("mcc: trace: abi count=");
        mya_put_u32(g->abi_syscall_count);
        mya_puts("\n");
    }

    if (opts.trace) {
        mya_putln("mcc: trace: read source");
    }
    if (read_file_all(opts.path_in, &src, &src_len) != 0) {
        mya_puts("mcc: failed to read source: ");
        mya_putln(opts.path_in);
        free_codegen_state(g);
        return 3;
    }
    if (opts.trace) {
        mya_putln("mcc: trace: load inline");
    }
    if (load_myaos_marked_inline_source((const char*)src, src_len, &inline_src, &inline_len) != 0) {
        mya_free(src);
        free_codegen_state(g);
        mya_putln("mcc: failed to load myaos.h inline helpers");
        return 5;
    }
    if (inline_len > 0u) {
        uint32_t combined_len = inline_len + 1u + src_len;
        uint8_t* combined = (uint8_t*)mya_malloc(combined_len + 1u);
        if (!combined) {
            mya_free(inline_src);
            mya_free(src);
            free_codegen_state(g);
            mya_putln("mcc: out of memory (inline source)");
            return 5;
        }
        for (uint32_t i = 0u; i < inline_len; i++) {
            combined[i] = inline_src[i];
        }
        combined[inline_len] = '\n';
        for (uint32_t i = 0u; i < src_len; i++) {
            combined[inline_len + 1u + i] = src[i];
        }
        combined[combined_len] = 0u;
        mya_free(inline_src);
        inline_src = NULL;
        mya_free(src);
        src = combined;
        src_len = combined_len;
    }
    if (mcc_apply_cli_defines(&opts, &src, &src_len) != 0) {
        mya_free(inline_src);
        mya_free(src);
        free_codegen_state(g);
        mya_putln("mcc: failed to apply command-line defines");
        return 5;
    }
    if (opts.trace) {
        mya_putln("mcc: trace: preprocess");
    }
    if (preprocess_source_for_mcc((const char*)src, src_len, &parse_src, &parse_len) != 0) {
        mya_free(inline_src);
        mya_free(src);
        free_codegen_state(g);
        mya_putln("mcc: preprocess failed");
        return 5;
    }
    {
        uint32_t nul_off = 0u;
        if (mcc_find_nul_byte(parse_src, parse_len, &nul_off)) {
            mcc_report_nul_byte("preprocess", nul_off, src_len, parse_len);
            mya_free(inline_src);
            mya_free(src);
            mya_free(parse_src);
            free_codegen_state(g);
            return 5;
        }
    }
    if (opts.trace) {
        mya_putln("mcc: trace: allocate tokens");
    }
    tok_cap = token_capacity_for_source_len(parse_len);
    toks = (token_t*)mya_calloc(tok_cap, sizeof(token_t));
    if (!toks) {
        mya_free(src);
        mya_free(parse_src);
        free_codegen_state(g);
        mya_putln("mcc: out of memory (tokens)");
        return 4;
    }
    {
        uint32_t nul_off = 0u;
        if (mcc_find_nul_byte(parse_src, parse_len, &nul_off)) {
            mcc_report_nul_byte("token allocation", nul_off, src_len, parse_len);
            mya_free(toks);
            mya_free(src);
            mya_free(parse_src);
            free_codegen_state(g);
            return 5;
        }
    }

    tv.items = toks;
    tv.cap = tok_cap;
    tv.count = 0u;
    tv.str_arena = NULL;
    tv.str_arena_len = 0u;
    tv.str_arena_cap = 0u;
    if (opts.trace) {
        mya_puts("mcc: trace: buffers src=");
        mcc_trace_put_ptr(src);
        mya_puts(" src_len=");
        mya_put_u32(src_len);
        mya_puts(" parse=");
        mcc_trace_put_ptr(parse_src);
        mya_puts(" parse_len=");
        mya_put_u32(parse_len);
        mya_puts(" toks=");
        mcc_trace_put_ptr(toks);
        mya_puts(" tok_cap=");
        mya_put_u32(tok_cap);
        mya_puts("\n");
        mya_putln("mcc: trace: tokenize");
    }
    if (tokenize_source((const char*)parse_src, parse_len, &tv) != 0) {
        mya_free(tv.str_arena);
        mya_free(toks);
        mya_free(src);
        mya_free(parse_src);
        free_codegen_state(g);
        mya_putln("mcc: tokenization failed");
        return 5;
    }

    if (opts.trace) {
        mya_putln("mcc: trace: allocate nodes");
    }
    reset_node_chunks();
    reset_local_arena();

    p = (parser_t*)mya_malloc(sizeof(parser_t));
    if (!p) {
        free_node_chunks();
        mya_free(tv.str_arena);
        mya_free(toks);
        mya_free(src);
        mya_free(parse_src);
        free_codegen_state(g);
        mya_putln("mcc: out of memory (parser)");
        return 7;
    }

    parser_init(p, tv.items, tv.count);

    {
        uint8_t missing_main;
        int parse_rc;
        if (opts.trace) {
            mya_putln("mcc: trace: parse");
        }
        parse_rc = parse_program(
            p,
            opts.path_in,
            (const char*)parse_src,
            parse_len,
            (const char*)src,
            src_len
        );
        missing_main = (uint8_t)(!opts.compile_only && p->main_func_idx < 0);
        if (parse_rc != 0 || missing_main) {
            if (parse_rc == 0 && missing_main) {
                mya_putln("mcc: parser: function int main(...) or program_main(...) was not found");
            } else {
                mya_putln("mcc: parser stopped before complete parse");
            }
            parser_release_function_locals(p);
            parser_release_globals(p);
            reset_local_arena();
            mya_free(p);
            free_node_chunks();
            mya_free(tv.str_arena);
            mya_free(toks);
            mya_free(src);
            mya_free(parse_src);
            free_codegen_state(g);
            mya_putln("mcc: parse failed");
            return 8;
        }
    }
    if (opts.trace) {
        mya_putln("mcc: trace: parse ok");
    }
    mya_free(src);
    src = NULL;
    mya_free(toks);
    toks = NULL;
    mya_free(parse_src);
    parse_src = NULL;

    if (opts.trace) {
        mya_putln("mcc: trace: reset code");
    }
    g->len = 0u;
    g->string_count = 0u;
    g->str_patch_count = 0u;
    g->ret_patch_count = 0u;
    g->call_patch_count = 0u;
    g->func_addr_patch_count = 0u;
    g->loop_depth = 0u;
    g->loop_patch_count = 0u;
    g->locals = NULL;
    g->local_count = 0u;
    g->param_count = 0u;
    g->globals = p->globals;
    g->global_count = p->global_count;
    g->bss_size = p->bss_size;
    g->data_size = p->data_size;
    g->funcs = p->funcs;
    g->func_count = p->func_count;
    g->current_func_idx = -1;
    g->main_func_idx = p->main_func_idx;
    g->entry_off = 0u;
    g->external_symbol_count = 0u;
    g->text_reloc_count = 0u;
    g->compile_only = opts.compile_only;

    if (opts.trace) {
        mya_puts("mcc: trace: ready funcs=");
        mya_put_u32(g->func_count);
        mya_puts(" main=");
        mya_put_u32((uint32_t)g->main_func_idx);
        mya_puts(" globals=");
        mya_put_u32(g->global_count);
        mya_puts("\n");
        mya_putln("mcc: trace: generate");
    }
    if (gen_program(g, opts.compile_only ? 0u : 1u) != 0) {
        free_owned_strings(g);
        mya_free(g->code);
        mya_free(g);
        parser_release_function_locals(p);
        parser_release_globals(p);
        reset_local_arena();
        mya_free(p);
        free_node_chunks();
        mya_free(tv.str_arena);
        mya_free(toks);
        mya_free(parse_src);
        mya_putln("mcc: code generation failed");
        return 11;
    }
    parser_release_function_locals(p);
    g->locals = NULL;
    g->local_count = 0u;
    reset_local_arena();
    free_node_chunks();

    if (opts.trace) {
        mya_putln("mcc: trace: emit");
    }
    if ((opts.compile_only ? emit_elf_object(g, opts.path_out) : emit_elf(g, opts.path_out)) != 0) {
        free_owned_strings(g);
        mya_free(g->code);
        mya_free(g);
        parser_release_function_locals(p);
        parser_release_globals(p);
        reset_local_arena();
        mya_free(p);
        free_node_chunks();
        mya_free(tv.str_arena);
        mya_free(toks);
        mya_free(parse_src);
        mya_puts("mcc: failed to write output: ");
        mya_putln(opts.path_out);
        return 12;
    }

    mya_puts("mcc: wrote ");
    mya_putln(opts.path_out);
    mya_proc_exit(0);
    mya_free(tv.str_arena);
    free_codegen_state(g);
    parser_release_function_locals(p);
    parser_release_globals(p);
    reset_local_arena();
    mya_free(p);
    return 0;
}
