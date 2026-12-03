#include "../lib/myaos.h"

#include <stdint.h>

#ifndef MYAOS_DEBUG
#define MYAOS_DEBUG 0
#endif

#define MYAMAKE_BUILD_MAX (64u * 1024u)
#define MYAMAKE_LINE_MAX 4096u
#define MYAMAKE_DEP_LINE_MAX 8192u
#define MYAMAKE_CMD_MAX 2048u
#define MYAMAKE_VAR_VALUE_MAX 8192u
#define MYAMAKE_MAX_RULES 384u
#define MYAMAKE_MAX_DEPS 128u
#define MYAMAKE_MAX_CMDS 32u
#define MYAMAKE_MAX_VARS 192u
#define MYAMAKE_MAX_ARGS 192u
#define MYAMAKE_MAX_SRCS 8u
#define MYAMAKE_MANIFEST_MAX 256u
#define MYAMAKE_LIST_MAX 256u
#define MYAMAKE_COND_MAX 16u
#define MYAMAKE_EXPAND_DEPTH_MAX 16u

typedef struct {
    char name[MYAOS_NAME_MAX];
    char value[MYAMAKE_VAR_VALUE_MAX];
} make_var_t;

typedef struct {
    char target[MYAOS_PATH_MAX];
    char deps[MYAMAKE_MAX_DEPS][MYAOS_PATH_MAX];
    uint32_t dep_count;
    char cmds[MYAMAKE_MAX_CMDS][MYAMAKE_CMD_MAX];
    uint32_t cmd_count;
    uint8_t building;
    uint8_t built;
} make_rule_t;

typedef struct {
    make_var_t vars[MYAMAKE_MAX_VARS];
    uint32_t var_count;
    make_rule_t rules[MYAMAKE_MAX_RULES];
    uint32_t rule_count;
    int32_t first_rule;
} make_state_t;

static uint8_t g_build_buf[MYAMAKE_BUILD_MAX + 1u];
static make_state_t g_make;
static myaos_dirent_t g_file_readable_entries[MYAMAKE_LIST_MAX];
static myaos_dirent_t g_dir_entries[MYAMAKE_LIST_MAX];
static myaos_dirent_t g_rm_entries[MYAMAKE_LIST_MAX];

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

static int str_ends_with(const char* text, const char* suffix) {
    uint32_t text_len = str_len(text);
    uint32_t suffix_len = str_len(suffix);
    if (suffix_len > text_len) {
        return 0;
    }
    return str_eq(text + (text_len - suffix_len), suffix);
}

static int str_contains_char(const char* text, char c) {
    uint32_t i = 0u;
    while (text && text[i]) {
        if (text[i] == c) {
            return 1;
        }
        i++;
    }
    return 0;
}

static char to_lower_char(char c) {
    if (c >= 'A' && c <= 'Z') {
        return (char)(c - 'A' + 'a');
    }
    return c;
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

static int is_hspace(char c) {
    return c == ' ' || c == '\t';
}

static int is_space(char c) {
    return c == ' ' || c == '\t' || c == '\r' || c == '\n';
}

static char* skip_hspace(char* p) {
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
    while (text[begin] && is_hspace(text[begin])) {
        begin++;
    }
    while (end > begin && is_hspace(text[end - 1u])) {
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
        if (text[i] == '#') {
            text[i] = '\0';
            return;
        }
        i++;
    }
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

static int append_u32(char* out, uint32_t out_size, uint32_t* pos, uint32_t value) {
    char rev[16];
    uint32_t n = 0u;
    do {
        rev[n++] = (char)('0' + (value % 10u));
        value /= 10u;
    } while (value != 0u && n < (uint32_t)sizeof(rev));
    while (n > 0u) {
        if (append_char(out, out_size, pos, rev[--n]) != 0) {
            return -1;
        }
    }
    return 0;
}

static int find_char_index(const char* text, char c) {
    uint32_t i = 0u;
    while (text && text[i]) {
        if (text[i] == c) {
            return (int)i;
        }
        i++;
    }
    return -1;
}

static int find_text_index(const char* text, const char* needle) {
    uint32_t i = 0u;
    uint32_t n = str_len(needle);
    if (!text || !needle || n == 0u) {
        return -1;
    }
    while (text[i]) {
        uint32_t j = 0u;
        while (needle[j] && text[i + j] == needle[j]) {
            j++;
        }
        if (j == n) {
            return (int)i;
        }
        i++;
    }
    return -1;
}

static int read_token(char** inout, char* out, uint32_t out_size) {
    char* p;
    uint32_t n = 0u;
    if (!inout || !*inout || !out || out_size == 0u) {
        return -1;
    }
    p = skip_hspace(*inout);
    if (!p || !*p || *p == '#') {
        return -1;
    }
    while (*p && !is_space(*p) && *p != '#') {
        if (n + 1u >= out_size) {
            return -1;
        }
        out[n++] = *p;
        p++;
    }
    out[n] = '\0';
    *inout = p;
    return n == 0u ? -1 : 0;
}

static int split_parent_leaf(const char* path, char* parent, uint32_t parent_size, char* leaf, uint32_t leaf_size) {
    uint32_t len;
    int slash = -1;

    if (!path || !path[0] || !parent || parent_size == 0u || !leaf || leaf_size == 0u) {
        return -1;
    }

    len = str_len(path);
    while (len > 1u && path[len - 1u] == '/') {
        len--;
    }
    if (len == 0u) {
        return -1;
    }

    for (uint32_t i = len; i > 0u; i--) {
        if (path[i - 1u] == '/') {
            slash = (int)(i - 1u);
            break;
        }
    }

    if (slash < 0) {
        str_copy(parent, ".", parent_size);
        str_copy_n(leaf, path, len, leaf_size);
    } else if (slash == 0) {
        str_copy(parent, "/", parent_size);
        str_copy_n(leaf, path + 1u, len - 1u, leaf_size);
    } else {
        str_copy_n(parent, path, (uint32_t)slash, parent_size);
        str_copy_n(leaf, path + (uint32_t)slash + 1u, len - (uint32_t)slash - 1u, leaf_size);
    }

    return leaf[0] ? 0 : -1;
}

static int file_readable(const char* path) {
    char parent[MYAOS_PATH_MAX];
    char leaf[MYAOS_NAME_MAX];
    uint32_t count = 0u;

    if (!path || !path[0]) {
        return 0;
    }
    if (split_parent_leaf(path, parent, sizeof(parent), leaf, sizeof(leaf)) != 0) {
        return 0;
    }
    if (mya_fs_list(parent, g_file_readable_entries, MYAMAKE_LIST_MAX, &count) != 0) {
        return 0;
    }
    if (count > MYAMAKE_LIST_MAX) {
        count = MYAMAKE_LIST_MAX;
    }
    for (uint32_t i = 0u; i < count; i++) {
        g_file_readable_entries[i].name[MYAOS_NAME_MAX - 1u] = '\0';
        if (g_file_readable_entries[i].type == MYAOS_NODE_FILE && str_eq(g_file_readable_entries[i].name, leaf)) {
            return 1;
        }
    }
    return 0;
}

static int dir_readable(const char* path) {
    uint32_t count = 0u;
    if (!path || !path[0]) {
        return 0;
    }
    return mya_fs_list(path, g_dir_entries, MYAMAKE_LIST_MAX, &count) == 0;
}

static int append_path_child(char* out, uint32_t out_size, const char* parent, const char* leaf) {
    uint32_t pos = 0u;
    uint32_t parent_len;
    if (!out || out_size == 0u || !parent || !parent[0] || !leaf || !leaf[0]) {
        return -1;
    }
    out[0] = '\0';
    if (str_eq(parent, ".")) {
        return append_text(out, out_size, &pos, leaf);
    }
    if (append_text(out, out_size, &pos, parent) != 0) {
        return -1;
    }
    parent_len = str_len(parent);
    if (parent_len > 0u && parent[parent_len - 1u] != '/') {
        if (append_char(out, out_size, &pos, '/') != 0) {
            return -1;
        }
    }
    return append_text(out, out_size, &pos, leaf);
}

static int ensure_dir_path(const char* path) {
    char partial[MYAOS_PATH_MAX];
    char component[MYAOS_NAME_MAX];
    uint32_t out = 0u;
    uint32_t i = 0u;

    if (!path || !path[0] || str_eq(path, ".")) {
        return 0;
    }
    partial[0] = '\0';
    if (path[0] == '/') {
        partial[out++] = '/';
        partial[out] = '\0';
        i = 1u;
    }
    while (path[i]) {
        uint32_t comp_len = 0u;
        while (path[i] == '/') {
            i++;
        }
        while (path[i] && path[i] != '/') {
            if (comp_len + 1u >= sizeof(component)) {
                return -1;
            }
            component[comp_len++] = path[i++];
        }
        component[comp_len] = '\0';
        if (!component[0]) {
            break;
        }
        if (out > 0u && partial[out - 1u] != '/') {
            if (append_char(partial, sizeof(partial), &out, '/') != 0) {
                return -1;
            }
        }
        if (append_text(partial, sizeof(partial), &out, component) != 0) {
            return -1;
        }
        if (!dir_readable(partial) && mya_fs_mkdir(partial) != 0 && !dir_readable(partial)) {
            mya_puts("myamake: mkdir failed: ");
            mya_putln(partial);
            return -1;
        }
    }
    return 0;
}

static int remove_path_tree(const char* path) {
    uint32_t count = 0u;
    if (!path || !path[0] || str_eq(path, "/") || str_eq(path, ".")) {
        return -1;
    }
    for (;;) {
        uint8_t removed_child = 0u;
        if (mya_fs_list(path, g_rm_entries, MYAMAKE_LIST_MAX, &count) != 0) {
            break;
        }
        if (count > MYAMAKE_LIST_MAX) {
            count = MYAMAKE_LIST_MAX;
        }
        for (uint32_t i = 0u; i < count; i++) {
            char child[MYAOS_PATH_MAX];
            g_rm_entries[i].name[MYAOS_NAME_MAX - 1u] = '\0';
            if (str_eq(g_rm_entries[i].name, ".") || str_eq(g_rm_entries[i].name, "..")) {
                continue;
            }
            if (append_path_child(child, sizeof(child), path, g_rm_entries[i].name) != 0) {
                return -1;
            }
            if (g_rm_entries[i].type == MYAOS_NODE_DIR) {
                if (remove_path_tree(child) != 0) {
                    return -1;
                }
            } else if (mya_fs_remove(child) != 0) {
                return -1;
            }
            removed_child = 1u;
            break;
        }
        if (!removed_child) {
            break;
        }
    }
    return mya_fs_remove(path);
}

static int copy_file_one(const char* src, const char* dst_arg) {
    char dst[MYAOS_PATH_MAX];
    char parent[MYAOS_PATH_MAX];
    char leaf[MYAOS_NAME_MAX];
    uint8_t buf[4096];
    int32_t in_fd = -1;
    int32_t out_fd = -1;
    int failed = 0;
    int done = 0;

    if (!src || !src[0] || !dst_arg || !dst_arg[0]) {
        return 1;
    }
    if (dir_readable(dst_arg)) {
        if (split_parent_leaf(src, parent, sizeof(parent), leaf, sizeof(leaf)) != 0 ||
            append_path_child(dst, sizeof(dst), dst_arg, leaf) != 0) {
            return 1;
        }
    } else {
        str_copy(dst, dst_arg, sizeof(dst));
    }
    if (split_parent_leaf(dst, parent, sizeof(parent), leaf, sizeof(leaf)) == 0) {
        (void)ensure_dir_path(parent);
    }
    if (mya_posix_open(src, MYAOS_POSIX_O_RDONLY, &in_fd) != 0 || in_fd < 0) {
        mya_puts("myamake: cp read failed: ");
        mya_putln(src);
        return 1;
    }
    if (mya_posix_open(dst, MYAOS_POSIX_O_CREAT | MYAOS_POSIX_O_TRUNC | MYAOS_POSIX_O_WRONLY, &out_fd) != 0 ||
        out_fd < 0) {
        mya_puts("myamake: cp write failed: ");
        mya_putln(dst);
        (void)mya_posix_close(in_fd);
        return 1;
    }
    for (;;) {
        uint32_t got = 0u;
        if (mya_posix_read(in_fd, buf, sizeof(buf), &got) != 0) {
            failed = 1;
            break;
        }
        if (got == 0u) {
            done = 1;
            break;
        }
        {
            uint32_t off = 0u;
            while (off < got) {
                uint32_t wrote = 0u;
                if (mya_posix_write(out_fd, buf + off, got - off, &wrote) != 0 || wrote == 0u) {
                    failed = 1;
                    break;
                }
                off += wrote;
            }
            if (failed || off < got) {
                failed = 1;
                break;
            }
        }
    }
    (void)mya_posix_close(in_fd);
    (void)mya_posix_close(out_fd);
    return failed || !done ? 1 : 0;
}

static void make_reset(make_state_t* st) {
    if (!st) {
        return;
    }
    st->var_count = 0u;
    st->rule_count = 0u;
    st->first_rule = -1;
    for (uint32_t i = 0u; i < MYAMAKE_MAX_RULES; i++) {
        st->rules[i].target[0] = '\0';
        st->rules[i].dep_count = 0u;
        st->rules[i].cmd_count = 0u;
        st->rules[i].building = 0u;
        st->rules[i].built = 0u;
    }
}

static int make_find_var(make_state_t* st, const char* name) {
    if (!st || !name) {
        return -1;
    }
    for (uint32_t i = 0u; i < st->var_count; i++) {
        if (str_eq(st->vars[i].name, name)) {
            return (int)i;
        }
    }
    return -1;
}

static const char* make_var_value(make_state_t* st, const char* name) {
    int idx = make_find_var(st, name);
    if (idx < 0) {
        return "";
    }
    return st->vars[(uint32_t)idx].value;
}

static int make_set_var(make_state_t* st, const char* name, const char* value, uint8_t append) {
    int idx;
    uint32_t pos;
    if (!st || !name || !name[0]) {
        return -1;
    }
    idx = make_find_var(st, name);
    if (idx < 0) {
        if (st->var_count >= MYAMAKE_MAX_VARS) {
            mya_putln("myamake: too many variables");
            return -1;
        }
        idx = (int)st->var_count++;
        str_copy(st->vars[(uint32_t)idx].name, name, sizeof(st->vars[(uint32_t)idx].name));
        st->vars[(uint32_t)idx].value[0] = '\0';
    }
    if (!append) {
        str_copy(st->vars[(uint32_t)idx].value, value, sizeof(st->vars[(uint32_t)idx].value));
        return 0;
    }
    pos = str_len(st->vars[(uint32_t)idx].value);
    if (pos > 0u && value && value[0]) {
        if (append_char(st->vars[(uint32_t)idx].value, sizeof(st->vars[(uint32_t)idx].value), &pos, ' ') != 0) {
            return -1;
        }
    }
    return append_text(st->vars[(uint32_t)idx].value, sizeof(st->vars[(uint32_t)idx].value), &pos, value);
}

static void make_set_default_vars(make_state_t* st) {
    (void)make_set_var(st, "CC", "mcc", 0u);
    (void)make_set_var(st, "LD", "myald", 0u);
    (void)make_set_var(st, "CFLAGS", "", 0u);
    (void)make_set_var(st, "LDFLAGS", "", 0u);
    (void)make_set_var(st, "RM", "del", 0u);
    (void)make_set_var(st, "MAKE", "myamake", 0u);
    (void)make_set_var(st, "MYAOS", "1", 0u);
    (void)make_set_var(st, "MYAOS_NATIVE", "1", 0u);
    (void)make_set_var(st, "HOST_OS", "MyaOS", 0u);
}

static int make_find_rule(make_state_t* st, const char* target) {
    if (!st || !target) {
        return -1;
    }
    for (uint32_t i = 0u; i < st->rule_count; i++) {
        if (str_eq(st->rules[i].target, target)) {
            return (int)i;
        }
    }
    return -1;
}

static int make_get_or_add_rule(make_state_t* st, const char* target) {
    int idx;
    if (!st || !target || !target[0]) {
        return -1;
    }
    idx = make_find_rule(st, target);
    if (idx >= 0) {
        return idx;
    }
    if (st->rule_count >= MYAMAKE_MAX_RULES) {
        mya_putln("myamake: too many rules");
        return -1;
    }
    idx = (int)st->rule_count++;
    str_copy(st->rules[(uint32_t)idx].target, target, sizeof(st->rules[(uint32_t)idx].target));
    st->rules[(uint32_t)idx].dep_count = 0u;
    st->rules[(uint32_t)idx].cmd_count = 0u;
    st->rules[(uint32_t)idx].building = 0u;
    st->rules[(uint32_t)idx].built = 0u;
    if (st->first_rule < 0) {
        st->first_rule = idx;
    }
    return idx;
}

static int make_add_dep(make_rule_t* rule, const char* dep) {
    if (!rule || !dep || !dep[0]) {
        return 0;
    }
    if (rule->dep_count >= MYAMAKE_MAX_DEPS) {
        mya_putln("myamake: too many dependencies");
        return -1;
    }
    str_copy(rule->deps[rule->dep_count], dep, MYAOS_PATH_MAX);
    rule->dep_count++;
    return 0;
}

static int make_add_cmd(make_rule_t* rule, const char* cmd) {
    if (!rule || !cmd || !cmd[0]) {
        return 0;
    }
    if (rule->cmd_count >= MYAMAKE_MAX_CMDS) {
        mya_putln("myamake: too many commands");
        return -1;
    }
    str_copy(rule->cmds[rule->cmd_count], cmd, MYAMAKE_CMD_MAX);
    rule->cmd_count++;
    return 0;
}

static int append_rule_deps(char* out, uint32_t out_size, uint32_t* pos, make_rule_t* rule) {
    if (!rule) {
        return 0;
    }
    for (uint32_t i = 0u; i < rule->dep_count; i++) {
        if (i > 0u && append_char(out, out_size, pos, ' ') != 0) {
            return -1;
        }
        if (append_text(out, out_size, pos, rule->deps[i]) != 0) {
            return -1;
        }
    }
    return 0;
}

static int expand_text_ex(
    make_state_t* st,
    const char* text,
    make_rule_t* rule,
    char* out,
    uint32_t out_size,
    uint32_t depth
);

static int append_word_sep(char* out, uint32_t out_size, uint32_t* pos) {
    if (*pos > 0u && out[*pos - 1u] != ' ') {
        return append_char(out, out_size, pos, ' ');
    }
    return 0;
}

static int append_word(char* out, uint32_t out_size, uint32_t* pos, const char* word) {
    if (!word || !word[0]) {
        return 0;
    }
    if (append_word_sep(out, out_size, pos) != 0) {
        return -1;
    }
    return append_text(out, out_size, pos, word);
}

static int split_make_args3(
    const char* text,
    char* a,
    uint32_t a_size,
    char* b,
    uint32_t b_size,
    char* c,
    uint32_t c_size
) {
    uint32_t i = 0u;
    uint32_t start = 0u;
    uint32_t comma1 = 0u;
    uint32_t comma2 = 0u;
    uint32_t depth = 0u;
    if (!text || !a || !b || !c) {
        return -1;
    }
    while (text[i]) {
        if (text[i] == '(' || text[i] == '{') {
            depth++;
        } else if ((text[i] == ')' || text[i] == '}') && depth > 0u) {
            depth--;
        } else if (text[i] == ',' && depth == 0u) {
            if (comma1 == 0u && i != 0u) {
                comma1 = i;
            } else {
                comma2 = i;
                break;
            }
        }
        i++;
    }
    if (comma1 == 0u || comma2 == 0u) {
        return -1;
    }
    str_copy_n(a, text + start, comma1 - start, a_size);
    str_copy_n(b, text + comma1 + 1u, comma2 - comma1 - 1u, b_size);
    str_copy(c, text + comma2 + 1u, c_size);
    trim_in_place(a);
    trim_in_place(b);
    trim_in_place(c);
    return 0;
}

static int split_make_args2(
    const char* text,
    char* a,
    uint32_t a_size,
    char* b,
    uint32_t b_size
) {
    uint32_t i = 0u;
    uint32_t depth = 0u;
    if (!text || !a || !b) {
        return -1;
    }
    while (text[i]) {
        if (text[i] == '(' || text[i] == '{') {
            depth++;
        } else if ((text[i] == ')' || text[i] == '}') && depth > 0u) {
            depth--;
        } else if (text[i] == ',' && depth == 0u) {
            str_copy_n(a, text, i, a_size);
            str_copy(b, text + i + 1u, b_size);
            trim_in_place(a);
            trim_in_place(b);
            return 0;
        }
        i++;
    }
    return -1;
}

static void strip_matching_quotes(char* text) {
    uint32_t len;
    if (!text) {
        return;
    }
    len = str_len(text);
    if (len >= 2u &&
        ((text[0] == '"' && text[len - 1u] == '"') ||
         (text[0] == '\'' && text[len - 1u] == '\''))) {
        for (uint32_t i = 1u; i + 1u < len; i++) {
            text[i - 1u] = text[i];
        }
        text[len - 2u] = '\0';
    }
}

static int match_percent_pattern(const char* pattern, const char* word, char* stem, uint32_t stem_size) {
    int percent_idx;
    uint32_t prefix_len;
    uint32_t suffix_len;
    uint32_t word_len;
    const char* suffix;

    if (!pattern || !word) {
        return 0;
    }
    percent_idx = find_char_index(pattern, '%');
    if (percent_idx < 0) {
        if (stem && stem_size > 0u) {
            stem[0] = '\0';
        }
        return str_eq(pattern, word);
    }
    prefix_len = (uint32_t)percent_idx;
    suffix = pattern + prefix_len + 1u;
    suffix_len = str_len(suffix);
    word_len = str_len(word);
    if (word_len < prefix_len + suffix_len) {
        return 0;
    }
    for (uint32_t i = 0u; i < prefix_len; i++) {
        if (pattern[i] != word[i]) {
            return 0;
        }
    }
    if (suffix_len > 0u && !str_ends_with(word, suffix)) {
        return 0;
    }
    if (stem && stem_size > 0u) {
        str_copy_n(stem, word + prefix_len, word_len - prefix_len - suffix_len, stem_size);
    }
    return 1;
}

static int apply_percent_replacement(const char* replacement, const char* stem, char* out, uint32_t out_size) {
    uint32_t pos = 0u;
    uint32_t i = 0u;
    if (!replacement || !out || out_size == 0u) {
        return -1;
    }
    out[0] = '\0';
    while (replacement[i]) {
        if (replacement[i] == '%') {
            if (append_text(out, out_size, &pos, stem ? stem : "") != 0) {
                return -1;
            }
        } else if (append_char(out, out_size, &pos, replacement[i]) != 0) {
            return -1;
        }
        i++;
    }
    return 0;
}

static int append_dirs_for_words(char* out, uint32_t out_size, uint32_t* pos, const char* words) {
    char work[MYAMAKE_VAR_VALUE_MAX];
    char* p;
    char word[MYAOS_PATH_MAX];
    if (!words) {
        return 0;
    }
    str_copy(work, words, sizeof(work));
    p = work;
    while (read_token(&p, word, sizeof(word)) == 0) {
        uint32_t len = str_len(word);
        int slash = -1;
        char dir[MYAOS_PATH_MAX];
        for (uint32_t i = len; i > 0u; i--) {
            if (word[i - 1u] == '/') {
                slash = (int)(i - 1u);
                break;
            }
        }
        if (slash < 0) {
            str_copy(dir, "./", sizeof(dir));
        } else {
            str_copy_n(dir, word, (uint32_t)slash + 1u, sizeof(dir));
        }
        if (append_word(out, out_size, pos, dir) != 0) {
            return -1;
        }
    }
    return 0;
}

static int append_wildcard_matches(char* out, uint32_t out_size, uint32_t* pos, const char* patterns) {
    char work[MYAMAKE_VAR_VALUE_MAX];
    char* p;
    char pattern[MYAOS_PATH_MAX];

    if (!patterns) {
        return 0;
    }
    str_copy(work, patterns, sizeof(work));
    p = work;
    while (read_token(&p, pattern, sizeof(pattern)) == 0) {
        char parent[MYAOS_PATH_MAX];
        char leaf_pattern[MYAOS_NAME_MAX];
        char prefix[MYAOS_NAME_MAX];
        char suffix[MYAOS_NAME_MAX];
        uint32_t count = 0u;
        int star_idx;
        if (!str_contains_char(pattern, '*')) {
            if ((file_readable(pattern) || dir_readable(pattern)) && append_word(out, out_size, pos, pattern) != 0) {
                return -1;
            }
            continue;
        }
        if (split_parent_leaf(pattern, parent, sizeof(parent), leaf_pattern, sizeof(leaf_pattern)) != 0) {
            continue;
        }
        star_idx = find_char_index(leaf_pattern, '*');
        if (star_idx < 0) {
            continue;
        }
        str_copy_n(prefix, leaf_pattern, (uint32_t)star_idx, sizeof(prefix));
        str_copy(suffix, leaf_pattern + (uint32_t)star_idx + 1u, sizeof(suffix));
        if (mya_fs_list(parent, g_dir_entries, MYAMAKE_LIST_MAX, &count) != 0) {
            continue;
        }
        if (count > MYAMAKE_LIST_MAX) {
            count = MYAMAKE_LIST_MAX;
        }
        for (uint32_t i = 0u; i < count; i++) {
            char path[MYAOS_PATH_MAX];
            g_dir_entries[i].name[MYAOS_NAME_MAX - 1u] = '\0';
            if (!str_starts_with(g_dir_entries[i].name, prefix) || !str_ends_with(g_dir_entries[i].name, suffix)) {
                continue;
            }
            if (append_path_child(path, sizeof(path), parent, g_dir_entries[i].name) != 0 ||
                append_word(out, out_size, pos, path) != 0) {
                return -1;
            }
        }
    }
    return 0;
}

static int append_sorted_words(char* out, uint32_t out_size, uint32_t* pos, const char* words) {
    char work[MYAMAKE_VAR_VALUE_MAX];
    char* p;
    char word[MYAOS_PATH_MAX];
    if (!words) {
        return 0;
    }
    str_copy(work, words, sizeof(work));
    p = work;
    while (read_token(&p, word, sizeof(word)) == 0) {
        if (append_word(out, out_size, pos, word) != 0) {
            return -1;
        }
    }
    return 0;
}

static int append_patsubst_words(
    char* out,
    uint32_t out_size,
    uint32_t* pos,
    const char* pattern,
    const char* replacement,
    const char* words
) {
    char work[MYAMAKE_VAR_VALUE_MAX];
    char* p;
    char word[MYAOS_PATH_MAX];
    if (!words) {
        return 0;
    }
    str_copy(work, words, sizeof(work));
    p = work;
    while (read_token(&p, word, sizeof(word)) == 0) {
        char stem[MYAOS_PATH_MAX];
        char replaced[MYAOS_PATH_MAX];
        if (match_percent_pattern(pattern, word, stem, sizeof(stem))) {
            if (apply_percent_replacement(replacement, stem, replaced, sizeof(replaced)) != 0 ||
                append_word(out, out_size, pos, replaced) != 0) {
                return -1;
            }
        } else if (append_word(out, out_size, pos, word) != 0) {
            return -1;
        }
    }
    return 0;
}

static int word_matches_any_pattern(const char* patterns, const char* word) {
    char work[MYAMAKE_VAR_VALUE_MAX];
    char* p;
    char pattern[MYAOS_PATH_MAX];
    if (!patterns || !word) {
        return 0;
    }
    str_copy(work, patterns, sizeof(work));
    p = work;
    while (read_token(&p, pattern, sizeof(pattern)) == 0) {
        if (match_percent_pattern(pattern, word, NULL, 0u)) {
            return 1;
        }
    }
    return 0;
}

static int append_filter_out_words(
    char* out,
    uint32_t out_size,
    uint32_t* pos,
    const char* patterns,
    const char* words
) {
    char work[MYAMAKE_VAR_VALUE_MAX];
    char* p;
    char word[MYAOS_PATH_MAX];
    if (!words) {
        return 0;
    }
    str_copy(work, words, sizeof(work));
    p = work;
    while (read_token(&p, word, sizeof(word)) == 0) {
        if (!word_matches_any_pattern(patterns, word) && append_word(out, out_size, pos, word) != 0) {
            return -1;
        }
    }
    return 0;
}

static int make_expr_rest(const char* expr, const char* name, const char** out_rest) {
    uint32_t n = str_len(name);
    if (!expr || !name || !out_rest || !str_starts_with(expr, name)) {
        return 0;
    }
    if (expr[n] && !is_hspace(expr[n])) {
        return 0;
    }
    *out_rest = skip_hspace((char*)(expr + n));
    return 1;
}

static int expand_make_expr(
    make_state_t* st,
    const char* expr,
    make_rule_t* rule,
    char* out,
    uint32_t out_size,
    uint32_t* pos,
    uint32_t depth
) {
    char work[MYAMAKE_VAR_VALUE_MAX];
    char tmp[MYAMAKE_VAR_VALUE_MAX];
    const char* rest = NULL;

    str_copy(work, expr, sizeof(work));
    trim_in_place(work);
    if (make_expr_rest(work, "dir", &rest)) {
        if (expand_text_ex(st, rest, rule, tmp, sizeof(tmp), depth + 1u) != 0) {
            return -1;
        }
        return append_dirs_for_words(out, out_size, pos, tmp);
    }
    if (make_expr_rest(work, "sort", &rest)) {
        if (expand_text_ex(st, rest, rule, tmp, sizeof(tmp), depth + 1u) != 0) {
            return -1;
        }
        return append_sorted_words(out, out_size, pos, tmp);
    }
    if (make_expr_rest(work, "wildcard", &rest)) {
        if (expand_text_ex(st, rest, rule, tmp, sizeof(tmp), depth + 1u) != 0) {
            return -1;
        }
        return append_wildcard_matches(out, out_size, pos, tmp);
    }
    if (make_expr_rest(work, "patsubst", &rest)) {
        char pattern[MYAMAKE_VAR_VALUE_MAX];
        char replacement[MYAMAKE_VAR_VALUE_MAX];
        char words[MYAMAKE_VAR_VALUE_MAX];
        char expanded_pattern[MYAMAKE_VAR_VALUE_MAX];
        char expanded_replacement[MYAMAKE_VAR_VALUE_MAX];
        char expanded_words[MYAMAKE_VAR_VALUE_MAX];
        if (split_make_args3(rest, pattern, sizeof(pattern), replacement, sizeof(replacement), words, sizeof(words)) != 0 ||
            expand_text_ex(st, pattern, rule, expanded_pattern, sizeof(expanded_pattern), depth + 1u) != 0 ||
            expand_text_ex(st, replacement, rule, expanded_replacement, sizeof(expanded_replacement), depth + 1u) != 0 ||
            expand_text_ex(st, words, rule, expanded_words, sizeof(expanded_words), depth + 1u) != 0) {
            return -1;
        }
        return append_patsubst_words(out, out_size, pos, expanded_pattern, expanded_replacement, expanded_words);
    }
    if (make_expr_rest(work, "filter-out", &rest)) {
        char patterns[MYAMAKE_VAR_VALUE_MAX];
        char words[MYAMAKE_VAR_VALUE_MAX];
        char expanded_patterns[MYAMAKE_VAR_VALUE_MAX];
        char expanded_words[MYAMAKE_VAR_VALUE_MAX];
        if (split_make_args2(rest, patterns, sizeof(patterns), words, sizeof(words)) != 0 ||
            expand_text_ex(st, patterns, rule, expanded_patterns, sizeof(expanded_patterns), depth + 1u) != 0 ||
            expand_text_ex(st, words, rule, expanded_words, sizeof(expanded_words), depth + 1u) != 0) {
            return -1;
        }
        return append_filter_out_words(out, out_size, pos, expanded_patterns, expanded_words);
    }

    if (expand_text_ex(st, make_var_value(st, work), rule, tmp, sizeof(tmp), depth + 1u) != 0) {
        return -1;
    }
    return append_text(out, out_size, pos, tmp);
}

static int expand_text_ex(
    make_state_t* st,
    const char* text,
    make_rule_t* rule,
    char* out,
    uint32_t out_size,
    uint32_t depth
) {
    uint32_t pos = 0u;
    uint32_t i = 0u;
    if (!out || out_size == 0u) {
        return -1;
    }
    if (depth > MYAMAKE_EXPAND_DEPTH_MAX) {
        mya_putln("myamake: variable expansion too deep");
        return -1;
    }
    out[0] = '\0';
    while (text && text[i]) {
        if (text[i] != '$') {
            if (append_char(out, out_size, &pos, text[i]) != 0) {
                return -1;
            }
            i++;
            continue;
        }
        i++;
        if (!text[i]) {
            if (append_char(out, out_size, &pos, '$') != 0) {
                return -1;
            }
            break;
        }
        if (text[i] == '$') {
            if (append_char(out, out_size, &pos, '$') != 0) {
                return -1;
            }
            i++;
            continue;
        }
        if (text[i] == '@') {
            if (rule && append_text(out, out_size, &pos, rule->target) != 0) {
                return -1;
            }
            i++;
            continue;
        }
        if (text[i] == '<') {
            if (rule && rule->dep_count > 0u &&
                append_text(out, out_size, &pos, rule->deps[0]) != 0) {
                return -1;
            }
            i++;
            continue;
        }
        if (text[i] == '^') {
            if (append_rule_deps(out, out_size, &pos, rule) != 0) {
                return -1;
            }
            i++;
            continue;
        }
        if (text[i] == '(' || text[i] == '{') {
            char close_ch = text[i] == '(' ? ')' : '}';
            char name[MYAMAKE_VAR_VALUE_MAX];
            uint32_t name_len = 0u;
            uint32_t nested = 1u;
            i++;
            while (text[i] && nested > 0u) {
                if (text[i] == '(' || text[i] == '{') {
                    nested++;
                } else if (text[i] == close_ch) {
                    nested--;
                    if (nested == 0u) {
                        i++;
                        break;
                    }
                }
                if (name_len + 1u < sizeof(name)) {
                    name[name_len++] = text[i];
                }
                i++;
            }
            name[name_len] = '\0';
            if (expand_make_expr(st, name, rule, out, out_size, &pos, depth + 1u) != 0) {
                return -1;
            }
            continue;
        }
        if (append_char(out, out_size, &pos, '$') != 0 ||
            append_char(out, out_size, &pos, text[i]) != 0) {
            return -1;
        }
        i++;
    }
    return 0;
}

static int expand_text(
    make_state_t* st,
    const char* text,
    make_rule_t* rule,
    char* out,
    uint32_t out_size
) {
    return expand_text_ex(st, text, rule, out, out_size, 0u);
}

static int temp_obj_path(uint32_t target_index, uint32_t src_index, char* out, uint32_t out_size) {
    uint32_t pos = 0u;
    if (!out || out_size == 0u) {
        return -1;
    }
    out[0] = '\0';
    if (append_text(out, out_size, &pos, "/tmp/myamake") != 0 ||
        append_u32(out, out_size, &pos, target_index) != 0 ||
        append_char(out, out_size, &pos, '_') != 0 ||
        append_u32(out, out_size, &pos, src_index) != 0 ||
        append_text(out, out_size, &pos, ".o") != 0) {
        return -1;
    }
    return 0;
}

static int build_manifest_path(const char* dir, const char* cmd, char* out, uint32_t out_size) {
    uint32_t pos = 0u;
    if (!dir || !cmd || !out || out_size == 0u) {
        return -1;
    }
    if (append_text(out, out_size, &pos, dir) != 0 ||
        append_char(out, out_size, &pos, '/') != 0 ||
        append_text(out, out_size, &pos, cmd) != 0 ||
        append_text(out, out_size, &pos, ".cmd") != 0) {
        return -1;
    }
    return 0;
}

static int read_manifest_exec(const char* cmd, char* out_exec, uint32_t out_size) {
    const char* dirs[2];
    char key[MYAOS_NAME_MAX];
    char path[MYAOS_PATH_MAX];
    uint8_t buf[MYAMAKE_MANIFEST_MAX];
    uint32_t read_size = 0u;
    uint32_t pos;

    if (!cmd || !out_exec || out_size == 0u) {
        return -1;
    }
    out_exec[0] = '\0';
    str_copy(key, cmd, sizeof(key));
    for (uint32_t i = 0u; key[i]; i++) {
        key[i] = to_lower_char(key[i]);
    }
    dirs[0] = "/cmd";
    dirs[1] = "/boot/cmd";
    for (uint32_t d = 0u; d < 2u; d++) {
        if (build_manifest_path(dirs[d], key, path, sizeof(path)) != 0) {
            continue;
        }
        if (mya_fs_read(path, buf, sizeof(buf) - 1u, &read_size) != 0) {
            continue;
        }
        buf[read_size] = 0u;
        pos = 0u;
        while (pos < read_size && buf[pos] != '\n' && pos + 1u < out_size) {
            out_exec[pos] = (char)buf[pos];
            pos++;
        }
        out_exec[pos] = '\0';
        if (str_starts_with(out_exec, "exec=")) {
            str_copy(out_exec, out_exec + 5u, out_size);
        }
        return out_exec[0] ? 0 : -1;
    }
    return -1;
}

static int resolve_exec_path(const char* cmd, char* out_exec, uint32_t out_size) {
    uint32_t pos = 0u;
    if (!cmd || !cmd[0] || !out_exec || out_size == 0u) {
        return -1;
    }
    if (str_contains_char(cmd, '/') || str_ends_with(cmd, ".elf")) {
        str_copy(out_exec, cmd, out_size);
        return 0;
    }
    if (read_manifest_exec(cmd, out_exec, out_size) == 0) {
        return 0;
    }
    out_exec[0] = '\0';
    if (append_text(out_exec, out_size, &pos, "/bin/") != 0 ||
        append_text(out_exec, out_size, &pos, cmd) != 0) {
        return -1;
    }
    if (!str_ends_with(cmd, ".elf") && append_text(out_exec, out_size, &pos, ".elf") != 0) {
        return -1;
    }
    return 0;
}

static int wait_child(int32_t pid, int32_t* out_code) {
    int32_t code = 0;
    uint32_t polls = 0u;
    if (pid <= 0) {
        return -1;
    }
#if MYAOS_DEBUG
    mya_puts("myamake: wait pid ");
    mya_put_u32((uint32_t)pid);
    mya_puts("\n");
#endif
    for (;;) {
        int rc = mya_proc_wait_poll(pid, &code);
        if (rc < 0) {
#if MYAOS_DEBUG
            mya_puts("myamake: wait missing pid ");
            mya_put_u32((uint32_t)pid);
            mya_puts("\n");
#endif
            return -1;
        }
        if (rc > 0) {
#if MYAOS_DEBUG
            mya_puts("myamake: wait done pid ");
            mya_put_u32((uint32_t)pid);
            mya_puts(" code=");
            mya_put_u32((uint32_t)code);
            mya_puts("\n");
#endif
            if (out_code) {
                *out_code = code;
            }
            return 0;
        }
        polls++;
#if MYAOS_DEBUG
        if ((polls % 256u) == 0u) {
            mya_puts("myamake: wait poll pid ");
            mya_put_u32((uint32_t)pid);
            mya_puts(" count=");
            mya_put_u32(polls);
            mya_puts("\n");
        }
#endif
        if ((polls % 2048u) == 0u) {
            myaos_proc_info_t procs[64];
            uint32_t count = 0u;
            if (mya_proc_list(procs, 64u, &count) == 0) {
                for (uint32_t i = 0u; i < count; i++) {
                    if ((int32_t)procs[i].pid == pid) {
                        mya_puts("myamake: waiting pid ");
                        mya_put_u32((uint32_t)pid);
                        mya_puts(" state=");
                        mya_putln(mya_proc_state_name(procs[i].state));
                        break;
                    }
                }
            }
        }
        mya_proc_sleep(1u);
    }
}

static int run_program(const char* exec_path, int argc, char* argv[]) {
    int32_t pid = -1;
    int32_t code = 0;
    if (mya_proc_spawn(exec_path, argc, (const char* const*)argv, 0u, &pid) != 0 || pid <= 0) {
        mya_puts("myamake: spawn failed: ");
        mya_putln(exec_path);
        return 126;
    }
    if (wait_child(pid, &code) != 0) {
        mya_puts("myamake: wait failed: ");
        mya_putln(exec_path);
        return 125;
    }
    return code;
}

static int tokenize_command(char* line, char* arg_storage, char* argv[], int* out_argc) {
    char* p = line;
    int argc = 0;
    if (!line || !argv || !out_argc) {
        return -1;
    }
    while (*p) {
        uint32_t n = 0u;
        char quote = '\0';
        while (*p && is_hspace(*p)) {
            p++;
        }
        if (!*p) {
            break;
        }
        if (argc >= (int)MYAMAKE_MAX_ARGS) {
            mya_putln("myamake: too many command args");
            return -1;
        }
        {
            char* slot = arg_storage + (uint32_t)argc * MYAOS_PATH_MAX;
            while (*p && (quote || !is_hspace(*p))) {
                if (quote) {
                    if (*p == quote) {
                        quote = '\0';
                        p++;
                        continue;
                    }
                } else if (*p == '\'' || *p == '"') {
                    quote = *p;
                    p++;
                    continue;
                }
                if (n + 1u >= MYAOS_PATH_MAX) {
                    mya_putln("myamake: command arg too long");
                    return -1;
                }
                slot[n++] = *p;
                p++;
            }
            slot[n] = '\0';
            argv[argc] = slot;
        }
        argc++;
    }
    argv[argc] = NULL;
    *out_argc = argc;
    return 0;
}

static int is_builtin_command_name(const char* name) {
    return str_eq(name, "echo") ||
           str_eq(name, "true") ||
           str_eq(name, "false") ||
           str_eq(name, "cd") ||
           str_eq(name, "go") ||
           str_eq(name, "del") ||
           str_eq(name, "rm") ||
           str_eq(name, "mkdir") ||
           str_eq(name, "touch") ||
           str_eq(name, "cp") ||
           str_eq(name, "command");
}

static int command_available(const char* name) {
    char exec_path[MYAOS_PATH_MAX];
    if (!name || !name[0]) {
        return 0;
    }
    if (is_builtin_command_name(name)) {
        return 1;
    }
    if (resolve_exec_path(name, exec_path, sizeof(exec_path)) != 0) {
        return 0;
    }
    if (file_readable(exec_path)) {
        return 1;
    }
    if (str_starts_with(exec_path, "/bin/")) {
        char boot_exec[MYAOS_PATH_MAX];
        uint32_t pos = 0u;
        boot_exec[0] = '\0';
        if (append_text(boot_exec, sizeof(boot_exec), &pos, "/boot/bin/") == 0 &&
            append_text(boot_exec, sizeof(boot_exec), &pos, exec_path + 5u) == 0 &&
            file_readable(boot_exec)) {
            return 1;
        }
    }
    return 0;
}

static int run_builtin_or_spawn(char* command) {
    char arg_storage[MYAMAKE_MAX_ARGS][MYAOS_PATH_MAX];
    char* argv[MYAMAKE_MAX_ARGS + 1u];
    char exec_path[MYAOS_PATH_MAX];
    int argc = 0;
    int rc;

    if (tokenize_command(command, (char*)arg_storage, argv, &argc) != 0) {
        return 2;
    }
    if (argc == 0) {
        return 0;
    }
    if (str_eq(argv[0], "echo")) {
        for (int i = 1; i < argc; i++) {
            if (i > 1) {
                mya_puts(" ");
            }
            mya_puts(argv[i]);
        }
        mya_puts("\n");
        return 0;
    }
    if (str_eq(argv[0], "true")) {
        return 0;
    }
    if (str_eq(argv[0], "false")) {
        return 1;
    }
    if (str_eq(argv[0], "command")) {
        if (argc >= 3 && str_eq(argv[1], "-v")) {
            return command_available(argv[2]) ? 0 : 1;
        }
        mya_putln("myamake: unsupported command builtin");
        return 2;
    }
    if (str_eq(argv[0], "cd") || str_eq(argv[0], "go")) {
        if (argc < 2) {
            return 1;
        }
        return mya_fs_chdir(argv[1]) == 0 ? 0 : 1;
    }
    if (str_eq(argv[0], "mkdir")) {
        int made = 0;
        if (argc < 2) {
            return 1;
        }
        for (int i = 1; i < argc; i++) {
            if (argv[i][0] == '-') {
                continue;
            }
            if (ensure_dir_path(argv[i]) != 0) {
                return 1;
            }
            made = 1;
        }
        return made ? 0 : 1;
    }
    if (str_eq(argv[0], "touch")) {
        int touched = 0;
        if (argc < 2) {
            return 1;
        }
        for (int i = 1; i < argc; i++) {
            char parent[MYAOS_PATH_MAX];
            char leaf[MYAOS_NAME_MAX];
            if (argv[i][0] == '-') {
                continue;
            }
            if (split_parent_leaf(argv[i], parent, sizeof(parent), leaf, sizeof(leaf)) == 0) {
                (void)ensure_dir_path(parent);
            }
            if (mya_fs_touch(argv[i]) != 0) {
                return 1;
            }
            touched = 1;
        }
        return touched ? 0 : 1;
    }
    if (str_eq(argv[0], "cp")) {
        char* dst;
        int first_src = 1;
        int src_count;
        int copy_rc = 0;
        while (first_src < argc && argv[first_src][0] == '-') {
            first_src++;
        }
        if (argc - first_src < 2) {
            return 1;
        }
        dst = argv[argc - 1];
        src_count = argc - first_src - 1;
        if (src_count > 1 && !dir_readable(dst)) {
            mya_puts("myamake: cp destination is not a directory: ");
            mya_putln(dst);
            return 1;
        }
        for (int i = first_src; i < argc - 1; i++) {
            if (copy_file_one(argv[i], dst) != 0) {
                copy_rc = 1;
            }
        }
        return copy_rc;
    }
    if (str_eq(argv[0], "del") || str_eq(argv[0], "rm")) {
        int remove_rc = 0;
        int force = 0;
        int recursive = 0;
        if (argc < 2) {
            return 1;
        }
        for (int i = 1; i < argc; i++) {
            if (argv[i][0] == '-') {
                for (uint32_t j = 1u; argv[i][j]; j++) {
                    if (argv[i][j] == 'f') {
                        force = 1;
                    } else if (argv[i][j] == 'r' || argv[i][j] == 'R') {
                        recursive = 1;
                    }
                }
                continue;
            }
            if ((recursive ? remove_path_tree(argv[i]) : mya_fs_remove(argv[i])) != 0 && !force) {
                remove_rc = 1;
            }
        }
        return remove_rc;
    }
    if (resolve_exec_path(argv[0], exec_path, sizeof(exec_path)) != 0) {
        mya_puts("myamake: unknown command: ");
        mya_putln(argv[0]);
        return 127;
    }
    rc = run_program(exec_path, argc, argv);
    if (rc != 0 && str_starts_with(exec_path, "/bin/")) {
        char boot_exec[MYAOS_PATH_MAX];
        uint32_t pos = 0u;
        boot_exec[0] = '\0';
        if (append_text(boot_exec, sizeof(boot_exec), &pos, "/boot/bin/") == 0 &&
            append_text(boot_exec, sizeof(boot_exec), &pos, exec_path + 5u) == 0) {
            rc = run_program(boot_exec, argc, argv);
        }
    }
    return rc;
}

static int execute_rule_command(make_state_t* st, make_rule_t* rule, const char* raw_cmd) {
    char expanded[MYAMAKE_CMD_MAX];
    char work[MYAMAKE_CMD_MAX];
    const char* p = raw_cmd;
    uint8_t silent = 0u;
    uint8_t ignore_error = 0u;
    int rc;

    while (p && (*p == '@' || *p == '-' || *p == '+')) {
        if (*p == '@') {
            silent = 1u;
        } else if (*p == '-') {
            ignore_error = 1u;
        }
        p++;
    }
    if (expand_text(st, p, rule, expanded, sizeof(expanded)) != 0) {
        mya_putln("myamake: expanded command is too long");
        return 2;
    }
    trim_in_place(expanded);
    if (!expanded[0]) {
        return 0;
    }
    {
        int or_idx = find_text_index(expanded, "||");
        if (or_idx >= 0) {
            char left[MYAMAKE_CMD_MAX];
            char right[MYAMAKE_CMD_MAX];
            str_copy_n(left, expanded, (uint32_t)or_idx, sizeof(left));
            str_copy(right, expanded + (uint32_t)or_idx + 2u, sizeof(right));
            trim_in_place(left);
            trim_in_place(right);
            if (!silent) {
                mya_puts("myamake: ");
                mya_putln(expanded);
            }
            str_copy(work, left, sizeof(work));
            rc = run_builtin_or_spawn(work);
            if (rc != 0 && right[0]) {
                str_copy(work, right, sizeof(work));
                rc = run_builtin_or_spawn(work);
            }
            if (rc != 0 && ignore_error) {
                return 0;
            }
            if (rc != 0) {
                mya_puts("myamake: command exit=");
                mya_put_u32((uint32_t)rc);
                mya_puts("\n");
            }
            return rc;
        }
    }
    if (!silent) {
        mya_puts("myamake: ");
        mya_putln(expanded);
    }
    str_copy(work, expanded, sizeof(work));
    rc = run_builtin_or_spawn(work);
    if (rc != 0 && ignore_error) {
        return 0;
    }
    if (rc != 0) {
        mya_puts("myamake: command exit=");
        mya_put_u32((uint32_t)rc);
        mya_puts("\n");
    }
    return rc;
}

static int make_instantiate_pattern_rule(make_state_t* st, const char* target) {
    uint32_t original_count;
    if (!st || !target) {
        return -1;
    }
    original_count = st->rule_count;
    for (uint32_t i = 0u; i < original_count; i++) {
        make_rule_t* src = &st->rules[i];
        char stem[MYAOS_PATH_MAX];
        int new_idx;
        make_rule_t* dst;
        if (!str_contains_char(src->target, '%')) {
            continue;
        }
        if (!match_percent_pattern(src->target, target, stem, sizeof(stem))) {
            continue;
        }
        new_idx = make_get_or_add_rule(st, target);
        if (new_idx < 0) {
            return -1;
        }
        dst = &st->rules[(uint32_t)new_idx];
        dst->dep_count = 0u;
        dst->cmd_count = 0u;
        dst->building = 0u;
        dst->built = 0u;
        for (uint32_t d = 0u; d < src->dep_count; d++) {
            char dep[MYAOS_PATH_MAX];
            if (str_contains_char(src->deps[d], '%')) {
                if (apply_percent_replacement(src->deps[d], stem, dep, sizeof(dep)) != 0) {
                    return -1;
                }
            } else {
                str_copy(dep, src->deps[d], sizeof(dep));
            }
            if (make_add_dep(dst, dep) != 0) {
                return -1;
            }
        }
        for (uint32_t c = 0u; c < src->cmd_count; c++) {
            if (make_add_cmd(dst, src->cmds[c]) != 0) {
                return -1;
            }
        }
        return new_idx;
    }
    return -1;
}

static int make_find_rule_or_pattern(make_state_t* st, const char* target) {
    int idx = make_find_rule(st, target);
    if (idx >= 0) {
        return idx;
    }
    return make_instantiate_pattern_rule(st, target);
}

static int build_target(make_state_t* st, const char* target) {
    int idx = make_find_rule_or_pattern(st, target);
    make_rule_t* rule;
    if (idx < 0) {
        if (file_readable(target)) {
            return 0;
        }
        mya_puts("myamake: no rule to make target ");
        mya_putln(target);
        return 2;
    }
    rule = &st->rules[(uint32_t)idx];
    if (rule->built) {
        return 0;
    }
    if (rule->building) {
        mya_puts("myamake: dependency cycle at ");
        mya_putln(target);
        return 2;
    }
    rule->building = 1u;
    for (uint32_t i = 0u; i < rule->dep_count; i++) {
        int dep_idx = make_find_rule_or_pattern(st, rule->deps[i]);
        if (dep_idx >= 0) {
            int dep_rc = build_target(st, rule->deps[i]);
            if (dep_rc != 0) {
                rule->building = 0u;
                return dep_rc;
            }
        } else if (!file_readable(rule->deps[i])) {
            mya_puts("myamake: missing dependency ");
            mya_putln(rule->deps[i]);
            rule->building = 0u;
            return 2;
        }
    }
    for (uint32_t i = 0u; i < rule->cmd_count; i++) {
        int rc = execute_rule_command(st, rule, rule->cmds[i]);
        if (rc != 0) {
            rule->building = 0u;
            return rc;
        }
#if MYAOS_DEBUG
        mya_puts("myamake: command done target ");
        mya_putln(target);
#endif
    }
    rule->building = 0u;
    rule->built = 1u;
#if MYAOS_DEBUG
    mya_puts("myamake: target done ");
    mya_putln(target);
#endif
    return 0;
}

static int parse_variable_line(make_state_t* st, char* line, int eq_idx, int colon_idx) {
    char name[MYAOS_NAME_MAX];
    char value[MYAMAKE_VAR_VALUE_MAX];
    char expanded[MYAMAKE_VAR_VALUE_MAX];
    uint32_t name_len;
    uint8_t append = 0u;
    uint8_t conditional = 0u;
    uint8_t immediate = 0u;
    if (eq_idx <= 0 ||
        (colon_idx >= 0 && colon_idx < eq_idx && (uint32_t)colon_idx + 1u != (uint32_t)eq_idx)) {
        return 0;
    }
    name_len = (uint32_t)eq_idx;
    while (name_len > 0u && is_hspace(line[name_len - 1u])) {
        name_len--;
    }
    if (name_len > 0u && line[name_len - 1u] == '+') {
        append = 1u;
        name_len--;
    } else if (name_len > 0u && line[name_len - 1u] == '?') {
        conditional = 1u;
        name_len--;
    } else if (name_len > 0u && line[name_len - 1u] == ':') {
        immediate = 1u;
        name_len--;
    }
    if (name_len > 0u && line[name_len - 1u] == ':') {
        immediate = 1u;
        name_len--;
    }
    str_copy_n(name, line, name_len, sizeof(name));
    trim_in_place(name);
    if (!name[0]) {
        return 0;
    }
    if (conditional && make_find_var(st, name) >= 0) {
        return 1;
    }
    str_copy(value, line + (uint32_t)eq_idx + 1u, sizeof(value));
    strip_comment(value);
    trim_in_place(value);
    if (immediate) {
        if (expand_text(st, value, NULL, expanded, sizeof(expanded)) != 0) {
            return -1;
        }
        str_copy(value, expanded, sizeof(value));
    }
    return make_set_var(st, name, value, append) == 0 ? 1 : -1;
}

static int parse_deps_into_rule(make_state_t* st, make_rule_t* rule, char* deps_text) {
    char expanded[MYAMAKE_DEP_LINE_MAX];
    char* p;
    char dep[MYAOS_PATH_MAX];
    if (!deps_text || !rule) {
        return -1;
    }
    if (expand_text(st, deps_text, rule, expanded, sizeof(expanded)) != 0) {
        mya_putln("myamake: dependency line is too long");
        return -1;
    }
    p = expanded;
    while (read_token(&p, dep, sizeof(dep)) == 0) {
        if (str_eq(dep, "|")) {
            continue;
        }
        if (make_add_dep(rule, dep) != 0) {
            return -1;
        }
    }
    return 0;
}

static int parse_rule_line(make_state_t* st, char* line, int colon_idx, int* current_rule) {
    char target_text[MYAMAKE_DEP_LINE_MAX];
    char deps_text[MYAMAKE_DEP_LINE_MAX];
    char command_text[MYAMAKE_CMD_MAX];
    char* semi;
    char* p;
    char target[MYAOS_PATH_MAX];
    int idx;
    make_rule_t* rule;

    if (colon_idx <= 0 || !current_rule) {
        return -1;
    }
    str_copy_n(target_text, line, (uint32_t)colon_idx, sizeof(target_text));
    trim_in_place(target_text);
    if (expand_text(st, target_text, NULL, deps_text, sizeof(deps_text)) != 0) {
        return -1;
    }
    p = deps_text;
    if (read_token(&p, target, sizeof(target)) != 0) {
        mya_putln("myamake: bad target");
        return -1;
    }
    idx = make_get_or_add_rule(st, target);
    if (idx < 0) {
        return -1;
    }
    rule = &st->rules[(uint32_t)idx];
    p = line + (uint32_t)colon_idx + 1u;
    semi = p;
    while (*semi && *semi != ';') {
        semi++;
    }
    if (*semi == ';') {
        str_copy(command_text, semi + 1u, sizeof(command_text));
        *semi = '\0';
    } else {
        command_text[0] = '\0';
    }
    str_copy(deps_text, p, sizeof(deps_text));
    strip_comment(deps_text);
    trim_in_place(deps_text);
    if (parse_deps_into_rule(st, rule, deps_text) != 0) {
        return -1;
    }
    trim_in_place(command_text);
    if (command_text[0] && make_add_cmd(rule, command_text) != 0) {
        return -1;
    }
    *current_rule = idx;
    return 0;
}

static int add_legacy_program_rule(make_state_t* st, char* line, uint32_t target_index) {
    char* p = line;
    char kind[32];
    char out[MYAOS_PATH_MAX];
    char srcs[MYAMAKE_MAX_SRCS][MYAOS_PATH_MAX];
    char obj_paths[MYAMAKE_MAX_SRCS][MYAOS_PATH_MAX];
    uint32_t src_count = 0u;
    int idx;
    make_rule_t* rule;
    char cmd[MYAMAKE_CMD_MAX];
    uint32_t pos;

    if (read_token(&p, kind, sizeof(kind)) != 0 || !str_eq(kind, "program")) {
        return 0;
    }
    if (read_token(&p, out, sizeof(out)) != 0) {
        mya_putln("myamake: bad program rule");
        return -1;
    }
    while (read_token(&p, srcs[src_count], sizeof(srcs[src_count])) == 0) {
        src_count++;
        if (src_count >= MYAMAKE_MAX_SRCS) {
            break;
        }
    }
    if (src_count == 0u) {
        mya_putln("myamake: bad program rule");
        return -1;
    }
    idx = make_get_or_add_rule(st, out);
    if (idx < 0) {
        return -1;
    }
    rule = &st->rules[(uint32_t)idx];
    for (uint32_t i = 0u; i < src_count; i++) {
        if (make_add_dep(rule, srcs[i]) != 0 || temp_obj_path(target_index, i, obj_paths[i], sizeof(obj_paths[i])) != 0) {
            return -1;
        }
        pos = 0u;
        cmd[0] = '\0';
        if (append_text(cmd, sizeof(cmd), &pos, "$(CC) -c ") != 0 ||
            append_text(cmd, sizeof(cmd), &pos, srcs[i]) != 0 ||
            append_text(cmd, sizeof(cmd), &pos, " -o ") != 0 ||
            append_text(cmd, sizeof(cmd), &pos, obj_paths[i]) != 0 ||
            make_add_cmd(rule, cmd) != 0) {
            return -1;
        }
    }
    pos = 0u;
    cmd[0] = '\0';
    if (append_text(cmd, sizeof(cmd), &pos, "$(LD)") != 0) {
        return -1;
    }
    for (uint32_t i = 0u; i < src_count; i++) {
        if (append_char(cmd, sizeof(cmd), &pos, ' ') != 0 ||
            append_text(cmd, sizeof(cmd), &pos, obj_paths[i]) != 0) {
            return -1;
        }
    }
    if (append_text(cmd, sizeof(cmd), &pos, " -o ") != 0 ||
        append_text(cmd, sizeof(cmd), &pos, out) != 0 ||
        make_add_cmd(rule, cmd) != 0) {
        return -1;
    }
    return 1;
}

static int read_logical_line(uint8_t* data, uint32_t size, uint32_t* inout_pos, char* line, uint32_t line_size) {
    uint32_t line_len = 0u;
    uint8_t overflow = 0u;
    if (!data || !inout_pos || !line || line_size == 0u || *inout_pos >= size) {
        return 0;
    }
    line[0] = '\0';
    while (*inout_pos < size) {
        while (*inout_pos < size && data[*inout_pos] != '\n') {
            if (line_len + 1u < line_size) {
                line[line_len++] = (char)data[*inout_pos];
            } else {
                overflow = 1u;
            }
            *inout_pos = *inout_pos + 1u;
        }
        if (*inout_pos < size && data[*inout_pos] == '\n') {
            *inout_pos = *inout_pos + 1u;
        }
        if (line_len > 0u && line[line_len - 1u] == '\r') {
            line_len--;
        }
        {
            uint32_t end = line_len;
            while (end > 0u && is_hspace(line[end - 1u])) {
                end--;
            }
            if (end > 0u && line[end - 1u] == '\\') {
                line_len = end - 1u;
                if (line_len + 1u < line_size) {
                    line[line_len++] = ' ';
                } else {
                    overflow = 1u;
                }
                line[line_len] = '\0';
                continue;
            }
        }
        line[line_len] = '\0';
        if (overflow) {
            mya_putln("myamake: line too long");
            return -1;
        }
        return 1;
    }
    line[line_len] = '\0';
    if (overflow) {
        mya_putln("myamake: line too long");
        return -1;
    }
    return line_len > 0u ? 1 : 0;
}

static int extract_parenthesized_tail(const char* line, const char* keyword, char* out, uint32_t out_size) {
    uint32_t i = str_len(keyword);
    uint32_t out_len = 0u;
    uint32_t depth;
    if (!line || !keyword || !out || out_size == 0u || !str_starts_with(line, keyword)) {
        return -1;
    }
    while (line[i] && is_hspace(line[i])) {
        i++;
    }
    if (line[i] != '(') {
        return -1;
    }
    i++;
    depth = 1u;
    while (line[i] && depth > 0u) {
        if (line[i] == '(') {
            depth++;
        } else if (line[i] == ')') {
            depth--;
            if (depth == 0u) {
                out[out_len] = '\0';
                return 0;
            }
        }
        if (out_len + 1u >= out_size) {
            return -1;
        }
        out[out_len++] = line[i++];
    }
    return -1;
}

static int eval_make_condition(make_state_t* st, const char* line, uint8_t* out_true) {
    char args[MYAMAKE_VAR_VALUE_MAX];
    char left[MYAMAKE_VAR_VALUE_MAX];
    char right[MYAMAKE_VAR_VALUE_MAX];
    char expanded_left[MYAMAKE_VAR_VALUE_MAX];
    char expanded_right[MYAMAKE_VAR_VALUE_MAX];
    uint8_t negate = 0u;

    if (!line || !out_true) {
        return -1;
    }
    if (str_starts_with(line, "ifeq")) {
        if (extract_parenthesized_tail(line, "ifeq", args, sizeof(args)) != 0) {
            return -1;
        }
    } else if (str_starts_with(line, "ifneq")) {
        negate = 1u;
        if (extract_parenthesized_tail(line, "ifneq", args, sizeof(args)) != 0) {
            return -1;
        }
    } else {
        return -1;
    }
    if (split_make_args2(args, left, sizeof(left), right, sizeof(right)) != 0) {
        return -1;
    }
    strip_matching_quotes(left);
    strip_matching_quotes(right);
    if (expand_text(st, left, NULL, expanded_left, sizeof(expanded_left)) != 0 ||
        expand_text(st, right, NULL, expanded_right, sizeof(expanded_right)) != 0) {
        return -1;
    }
    trim_in_place(expanded_left);
    trim_in_place(expanded_right);
    strip_matching_quotes(expanded_left);
    strip_matching_quotes(expanded_right);
    *out_true = (uint8_t)(str_eq(expanded_left, expanded_right) ? 1u : 0u);
    if (negate) {
        *out_true = (uint8_t)(*out_true ? 0u : 1u);
    }
    return 0;
}

static int parse_makefile(make_state_t* st, uint8_t* data, uint32_t size) {
    uint32_t pos = 0u;
    uint32_t target_index = 0u;
    uint32_t cond_depth = 0u;
    uint8_t cond_parent[MYAMAKE_COND_MAX];
    uint8_t cond_taken[MYAMAKE_COND_MAX];
    uint8_t current_active = 1u;
    int current_rule = -1;
    make_reset(st);
    make_set_default_vars(st);

    while (pos < size) {
        char line[MYAMAKE_LINE_MAX];
        char control[MYAMAKE_LINE_MAX];
        uint8_t starts_with_space;
        int eq_idx;
        int colon_idx;
        int var_rc;
        int legacy_rc;
        int read_rc;

        read_rc = read_logical_line(data, size, &pos, line, sizeof(line));
        if (read_rc < 0) {
            return -1;
        }
        if (read_rc == 0) {
            break;
        }
        starts_with_space = (uint8_t)(line[0] == '\t' || line[0] == ' ');
        str_copy(control, line, sizeof(control));
        strip_comment(control);
        trim_in_place(control);
        if (!starts_with_space &&
            (str_starts_with(control, "ifeq") || str_starts_with(control, "ifneq"))) {
            uint8_t cond_true = 0u;
            if (cond_depth >= MYAMAKE_COND_MAX || eval_make_condition(st, control, &cond_true) != 0) {
                mya_puts("myamake: bad conditional: ");
                mya_putln(control);
                return -1;
            }
            cond_parent[cond_depth] = current_active;
            cond_taken[cond_depth] = (uint8_t)(current_active && cond_true);
            current_active = (uint8_t)(current_active && cond_true);
            cond_depth++;
            current_rule = -1;
            continue;
        }
        if (!starts_with_space && str_eq(control, "else")) {
            if (cond_depth == 0u) {
                mya_putln("myamake: else without if");
                return -1;
            }
            current_active = (uint8_t)(cond_parent[cond_depth - 1u] && !cond_taken[cond_depth - 1u]);
            cond_taken[cond_depth - 1u] = (uint8_t)(cond_parent[cond_depth - 1u] ? 1u : cond_taken[cond_depth - 1u]);
            current_rule = -1;
            continue;
        }
        if (!starts_with_space && str_eq(control, "endif")) {
            if (cond_depth == 0u) {
                mya_putln("myamake: endif without if");
                return -1;
            }
            cond_depth--;
            current_active = cond_parent[cond_depth];
            current_rule = -1;
            continue;
        }
        if (!current_active) {
            continue;
        }
        if (starts_with_space && current_rule >= 0) {
            char* cmd = skip_hspace(line);
            trim_in_place(cmd);
            if (cmd[0] && make_add_cmd(&st->rules[(uint32_t)current_rule], cmd) != 0) {
                return -1;
            }
            continue;
        }
        strip_comment(line);
        trim_in_place(line);
        if (!line[0]) {
            continue;
        }
        legacy_rc = add_legacy_program_rule(st, line, target_index);
        if (legacy_rc < 0) {
            return -1;
        }
        if (legacy_rc > 0) {
            current_rule = make_find_rule(st, st->rules[st->rule_count - 1u].target);
            target_index++;
            continue;
        }
        eq_idx = find_char_index(line, '=');
        colon_idx = find_char_index(line, ':');
        var_rc = parse_variable_line(st, line, eq_idx, colon_idx);
        if (var_rc < 0) {
            return -1;
        }
        if (var_rc > 0) {
            continue;
        }
        if (colon_idx < 0) {
            mya_puts("myamake: expected rule: ");
            mya_putln(line);
            return -1;
        }
        if (parse_rule_line(st, line, colon_idx, &current_rule) != 0) {
            return -1;
        }
        target_index++;
    }
    if (cond_depth != 0u) {
        mya_putln("myamake: unterminated conditional");
        return -1;
    }
    return 0;
}

static int read_makefile_path(const char* path, uint32_t* out_size) {
    uint32_t size = 0u;
    if (!path || !out_size) {
        return -1;
    }
    if (mya_fs_read(path, g_build_buf, MYAMAKE_BUILD_MAX, &size) != 0) {
        return -1;
    }
    if (size > MYAMAKE_BUILD_MAX) {
        return -1;
    }
    g_build_buf[size] = 0u;
    *out_size = size;
    return 0;
}

static int read_default_makefile(char* out_path, uint32_t out_path_size, uint32_t* out_size) {
    const char* paths[4];
    paths[0] = "Makefile";
    paths[1] = "MyaMakefile";
    paths[2] = "/boot/Makefile";
    paths[3] = "/boot/MyaMakefile";
    for (uint32_t i = 0u; i < 4u; i++) {
        if (read_makefile_path(paths[i], out_size) == 0) {
            str_copy(out_path, paths[i], out_path_size);
            return 0;
        }
    }
    return -1;
}

static int run_makefile(const char* path, const char* target) {
    char used_path[MYAOS_PATH_MAX];
    uint32_t size = 0u;
    uint32_t first_rule;
    const char* selected_target;
    int rc;

    if (path) {
        if (read_makefile_path(path, &size) != 0) {
            mya_puts("myamake: cannot read ");
            mya_putln(path);
            return 1;
        }
        str_copy(used_path, path, sizeof(used_path));
    } else if (read_default_makefile(used_path, sizeof(used_path), &size) != 0) {
        mya_putln("myamake: no Makefile found");
        return 1;
    }
    {
        char make_parent[MYAOS_PATH_MAX];
        char make_leaf[MYAOS_NAME_MAX];
        if (split_parent_leaf(used_path, make_parent, sizeof(make_parent), make_leaf, sizeof(make_leaf)) == 0 &&
            !str_eq(make_parent, ".")) {
            (void)mya_fs_chdir(make_parent);
        }
    }
    rc = parse_makefile(&g_make, g_build_buf, size);
    if (rc != 0) {
        mya_puts("myamake: parse failed in ");
        mya_putln(used_path);
        return 2;
    }
    if (g_make.rule_count == 0u || g_make.first_rule < 0) {
        mya_putln("myamake: no targets");
        return 1;
    }
    if (target) {
        selected_target = target;
    } else {
        first_rule = (uint32_t)g_make.first_rule;
        selected_target = g_make.rules[first_rule].target;
    }
    mya_puts("myamake: target ");
    mya_putln(selected_target);
    return build_target(&g_make, selected_target);
}

static int run_direct_sources(const char* srcs[], uint32_t src_count, const char* out) {
    char line[MYAMAKE_CMD_MAX];
    uint32_t pos = 0u;
    if (!srcs || src_count == 0u || src_count > MYAMAKE_MAX_SRCS || !out || !out[0]) {
        return 1;
    }
    make_reset(&g_make);
    make_set_default_vars(&g_make);
    line[0] = '\0';
    if (append_text(line, sizeof(line), &pos, "program ") != 0 ||
        append_text(line, sizeof(line), &pos, out) != 0) {
        return 1;
    }
    for (uint32_t i = 0u; i < src_count; i++) {
        if (append_char(line, sizeof(line), &pos, ' ') != 0 ||
            append_text(line, sizeof(line), &pos, srcs[i]) != 0) {
            return 1;
        }
    }
    if (add_legacy_program_rule(&g_make, line, 0u) <= 0) {
        return 1;
    }
    return build_target(&g_make, out);
}

static void usage(void) {
    mya_putln("usage: myamake [-C DIR] [-f Makefile] [target]");
    mya_putln("       myamake SOURCE.c... -o OUT.elf");
    mya_putln("Makefile: target: deps...");
    mya_putln("          <tab>command");
}

int program_main(int argc, char** argv) {
    const char* makefile = NULL;
    const char* chdir_path = NULL;
    const char* target = NULL;
    const char* out = "a.elf";
    const char* direct_srcs[MYAMAKE_MAX_SRCS];
    uint32_t direct_src_count = 0u;

    for (int i = 1; i < argc; i++) {
        if (str_eq(argv[i], "-h") || str_eq(argv[i], "--help")) {
            usage();
            return 0;
        }
        if (str_eq(argv[i], "-f")) {
            if (i + 1 >= argc) {
                usage();
                return 1;
            }
            i++;
            makefile = argv[i];
            continue;
        }
        if (str_eq(argv[i], "-C")) {
            if (i + 1 >= argc) {
                usage();
                return 1;
            }
            i++;
            chdir_path = argv[i];
            continue;
        }
        if (str_eq(argv[i], "-o")) {
            if (i + 1 >= argc) {
                usage();
                return 1;
            }
            i++;
            out = argv[i];
            continue;
        }
        if (str_ends_with(argv[i], ".c")) {
            if (direct_src_count >= MYAMAKE_MAX_SRCS) {
                mya_putln("myamake: too many sources");
                return 1;
            }
            direct_srcs[direct_src_count++] = argv[i];
            continue;
        }
        if (target) {
            usage();
            return 1;
        }
        target = argv[i];
    }

    if (chdir_path && mya_fs_chdir(chdir_path) != 0) {
        mya_puts("myamake: cannot enter ");
        mya_putln(chdir_path);
        return 1;
    }
    if (direct_src_count > 0u) {
        int rc;
        if (makefile || target) {
            usage();
            return 1;
        }
        rc = run_direct_sources(direct_srcs, direct_src_count, out);
        mya_proc_exit(rc);
        return rc;
    }
    {
        int rc = run_makefile(makefile, target);
#if MYAOS_DEBUG
        mya_puts("myamake: exiting code=");
        mya_put_u32((uint32_t)rc);
        mya_puts("\n");
#endif
        mya_proc_exit(rc);
        return rc;
    }
}
