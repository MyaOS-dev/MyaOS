#include <stdlib.h>

#include "libc.h"
#include "string.h"

_Noreturn void exit(int status) {
    mya_proc_exit(status);
    for (;;) {
    }
}

_Noreturn void abort(void) {
    mya_proc_exit(134);
    for (;;) {
    }
}

int atoi(const char* text) {
    long value = strtol(text, NULL, 10);
    return (int)value;
}

static int is_space(char c) {
    return c == ' ' || c == '\t' || c == '\n' || c == '\r' || c == '\v' || c == '\f';
}

static int digit_value(char c) {
    if (c >= '0' && c <= '9') {
        return (int)(c - '0');
    }
    if (c >= 'a' && c <= 'z') {
        return (int)(c - 'a' + 10);
    }
    if (c >= 'A' && c <= 'Z') {
        return (int)(c - 'A' + 10);
    }
    return -1;
}

long strtol(const char* nptr, char** endptr, int base) {
    const char* p = nptr;
    unsigned long value = 0;
    int sign = 1;
    int any = 0;

    if (!p) {
        if (endptr) {
            *endptr = (char*)nptr;
        }
        return 0;
    }

    while (is_space(*p)) {
        p++;
    }

    if (*p == '+' || *p == '-') {
        if (*p == '-') {
            sign = -1;
        }
        p++;
    }

    if (base == 0) {
        if (p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
            base = 16;
            p += 2;
        } else if (p[0] == '0') {
            base = 8;
            p++;
        } else {
            base = 10;
        }
    } else if (base == 16 && p[0] == '0' && (p[1] == 'x' || p[1] == 'X')) {
        p += 2;
    }

    while (*p) {
        int d = digit_value(*p);
        if (d < 0 || d >= base) {
            break;
        }
        value = (value * (unsigned long)base) + (unsigned long)d;
        p++;
        any = 1;
    }

    if (endptr) {
        *endptr = (char*)(any ? p : nptr);
    }

    if (sign < 0) {
        return -(long)value;
    }
    return (long)value;
}

void* malloc(size_t size) {
    return mya_malloc(size);
}

void* calloc(size_t count, size_t size) {
    return mya_calloc(count, size);
}

void free(void* ptr) {
    mya_free(ptr);
}
