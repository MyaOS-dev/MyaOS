#include "dynload.h"
#include "myaos.h"
#include <stdarg.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static mya_dl_handle_t g_libc_handle;
static uint8_t g_libc_state = 0u; /* 0=uninitialized, 1=ready, 2=failed */

FILE* stdin = NULL;
FILE* stdout = NULL;
FILE* stderr = NULL;

static _Noreturn void libc_import_fatal(const char* msg) {
    if (msg && msg[0] != '\0') {
        mya_putln(msg);
    }
    mya_proc_exit(127);
    for (;;) {
    }
}

static int libc_import_init_once(void) {
    FILE** in_ptr;
    FILE** out_ptr;
    FILE** err_ptr;

    if (g_libc_state == 1u) {
        return 0;
    }
    if (g_libc_state == 2u) {
        return -1;
    }

    if (mya_dl_open("/lib/libc.so", &g_libc_handle) != 0) {
        if (mya_dl_open("/boot/lib/libc.so", &g_libc_handle) != 0) {
            g_libc_state = 2u;
            return -1;
        }
    }

    in_ptr = (FILE**)mya_dl_sym(&g_libc_handle, "stdin");
    out_ptr = (FILE**)mya_dl_sym(&g_libc_handle, "stdout");
    err_ptr = (FILE**)mya_dl_sym(&g_libc_handle, "stderr");
    if (!in_ptr || !out_ptr || !err_ptr) {
        (void)mya_dl_close(&g_libc_handle);
        g_libc_state = 2u;
        return -1;
    }

    stdin = *in_ptr;
    stdout = *out_ptr;
    stderr = *err_ptr;
    g_libc_state = 1u;
    return 0;
}

static void* libc_import_sym(const char* name) {
    void* sym;

    if (libc_import_init_once() != 0) {
        libc_import_fatal("mcc runtime: failed to load /lib/libc.so");
    }

    sym = mya_dl_sym(&g_libc_handle, name);
    if (!sym) {
        libc_import_fatal("mcc runtime: missing libc symbol");
    }
    return sym;
}

int __mya_libc_import_init(void) {
    return libc_import_init_once();
}

void* memcpy(void* dst, const void* src, size_t n) {
    typedef void* (*fn_t)(void*, const void*, size_t);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("memcpy");
    }
    return fn(dst, src, n);
}

void* memmove(void* dst, const void* src, size_t n) {
    typedef void* (*fn_t)(void*, const void*, size_t);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("memmove");
    }
    return fn(dst, src, n);
}

void* memset(void* dst, int value, size_t n) {
    typedef void* (*fn_t)(void*, int, size_t);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("memset");
    }
    return fn(dst, value, n);
}

int memcmp(const void* a, const void* b, size_t n) {
    typedef int (*fn_t)(const void*, const void*, size_t);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("memcmp");
    }
    return fn(a, b, n);
}

size_t strlen(const char* s) {
    typedef size_t (*fn_t)(const char*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("strlen");
    }
    return fn(s);
}

int strcmp(const char* a, const char* b) {
    typedef int (*fn_t)(const char*, const char*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("strcmp");
    }
    return fn(a, b);
}

int strncmp(const char* a, const char* b, size_t n) {
    typedef int (*fn_t)(const char*, const char*, size_t);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("strncmp");
    }
    return fn(a, b, n);
}

char* strcpy(char* dst, const char* src) {
    typedef char* (*fn_t)(char*, const char*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("strcpy");
    }
    return fn(dst, src);
}

char* strncpy(char* dst, const char* src, size_t n) {
    typedef char* (*fn_t)(char*, const char*, size_t);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("strncpy");
    }
    return fn(dst, src, n);
}

char* strchr(const char* s, int c) {
    typedef char* (*fn_t)(const char*, int);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("strchr");
    }
    return fn(s, c);
}

void* malloc(size_t size) {
    typedef void* (*fn_t)(size_t);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("malloc");
    }
    return fn(size);
}

void* calloc(size_t count, size_t size) {
    typedef void* (*fn_t)(size_t, size_t);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("calloc");
    }
    return fn(count, size);
}

void free(void* ptr) {
    typedef void (*fn_t)(void*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("free");
    }
    fn(ptr);
}

long strtol(const char* nptr, char** endptr, int base) {
    typedef long (*fn_t)(const char*, char**, int);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("strtol");
    }
    return fn(nptr, endptr, base);
}

int atoi(const char* text) {
    typedef int (*fn_t)(const char*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("atoi");
    }
    return fn(text);
}

_Noreturn void exit(int status) {
    typedef void (*fn_t)(int);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("exit");
    }
    fn(status);
    mya_proc_exit(status);
    for (;;) {
    }
}

_Noreturn void abort(void) {
    typedef void (*fn_t)(void);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("abort");
    }
    fn();
    mya_proc_exit(134);
    for (;;) {
    }
}

int vprintf(const char* fmt, va_list ap) {
    typedef int (*fn_t)(const char*, va_list);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("vprintf");
    }
    return fn(fmt, ap);
}

int vfprintf(FILE* stream, const char* fmt, va_list ap) {
    typedef int (*fn_t)(FILE*, const char*, va_list);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("vfprintf");
    }
    if (!stream) {
        (void)libc_import_init_once();
        stream = stdout;
    }
    return fn(stream, fmt, ap);
}

int vsnprintf(char* out, size_t out_size, const char* fmt, va_list ap) {
    typedef int (*fn_t)(char*, size_t, const char*, va_list);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("vsnprintf");
    }
    return fn(out, out_size, fmt, ap);
}

int printf(const char* fmt, ...) {
    va_list ap;
    int rc;
    va_start(ap, fmt);
    rc = vprintf(fmt, ap);
    va_end(ap);
    return rc;
}

int fprintf(FILE* stream, const char* fmt, ...) {
    va_list ap;
    int rc;
    va_start(ap, fmt);
    rc = vfprintf(stream, fmt, ap);
    va_end(ap);
    return rc;
}

int snprintf(char* out, size_t out_size, const char* fmt, ...) {
    va_list ap;
    int rc;
    va_start(ap, fmt);
    rc = vsnprintf(out, out_size, fmt, ap);
    va_end(ap);
    return rc;
}

int putchar(int c) {
    typedef int (*fn_t)(int);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("putchar");
    }
    return fn(c);
}

int puts(const char* s) {
    typedef int (*fn_t)(const char*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("puts");
    }
    return fn(s);
}

int fputc(int c, FILE* stream) {
    typedef int (*fn_t)(int, FILE*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("fputc");
    }
    if (!stream) {
        (void)libc_import_init_once();
        stream = stdout;
    }
    return fn(c, stream);
}

int fputs(const char* s, FILE* stream) {
    typedef int (*fn_t)(const char*, FILE*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("fputs");
    }
    if (!stream) {
        (void)libc_import_init_once();
        stream = stdout;
    }
    return fn(s, stream);
}

size_t fread(void* ptr, size_t size, size_t nmemb, FILE* stream) {
    typedef size_t (*fn_t)(void*, size_t, size_t, FILE*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("fread");
    }
    if (!stream) {
        (void)libc_import_init_once();
        stream = stdin;
    }
    return fn(ptr, size, nmemb, stream);
}

size_t fwrite(const void* ptr, size_t size, size_t nmemb, FILE* stream) {
    typedef size_t (*fn_t)(const void*, size_t, size_t, FILE*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("fwrite");
    }
    if (!stream) {
        (void)libc_import_init_once();
        stream = stdout;
    }
    return fn(ptr, size, nmemb, stream);
}

FILE* fopen(const char* path, const char* mode) {
    typedef FILE* (*fn_t)(const char*, const char*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("fopen");
    }
    return fn(path, mode);
}

int fclose(FILE* stream) {
    typedef int (*fn_t)(FILE*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("fclose");
    }
    return fn(stream);
}

int fflush(FILE* stream) {
    typedef int (*fn_t)(FILE*);
    static fn_t fn = NULL;
    if (!fn) {
        fn = (fn_t)libc_import_sym("fflush");
    }
    if (!stream) {
        (void)libc_import_init_once();
        stream = stdout;
    }
    return fn(stream);
}
