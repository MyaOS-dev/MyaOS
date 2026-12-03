#include <stdio.h>

#include <fcntl.h>
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include "myaos.h"

typedef int (*emit_fn)(void* ctx, const char* data, size_t len);

typedef struct {
    FILE* stream;
    int failed;
} stream_ctx_t;

typedef struct {
    char* out;
    size_t cap;
    size_t used;
    int failed;
} buffer_ctx_t;

static FILE g_stdin = { 0, 0, 0, 0 };
static FILE g_stdout = { 1, 0, 0, 0 };
static FILE g_stderr = { 2, 0, 0, 0 };

FILE* stdin = &g_stdin;
FILE* stdout = &g_stdout;
FILE* stderr = &g_stderr;

static size_t cstr_len(const char* s) {
    size_t n = 0;
    if (!s) {
        return 0;
    }
    while (s[n]) {
        n++;
    }
    return n;
}

static int write_fd_bytes(int fd, const char* data, size_t len) {
    size_t off = 0;

    while (off < len) {
        uint32_t chunk = (uint32_t)((len - off) > 0x7FFFFFFFu ? 0x7FFFFFFFu : (len - off));
        uint32_t written = 0;

        if (mya_posix_write(fd, data + off, chunk, &written) != 0) {
            if (fd == 1 || fd == 2) {
                if (mya_syscall(
                        MYAOS_SYS_CONSOLE_WRITE,
                        (uint64_t)(uintptr_t)(data + off),
                        (uint64_t)chunk,
                        0,
                        0,
                        0
                    ) == 0) {
                    off += chunk;
                    continue;
                }
            }
            return -1;
        }
        if (written == 0u) {
            return -1;
        }
        off += (size_t)written;
    }

    return 0;
}

static int stream_emit(void* ctx, const char* data, size_t len) {
    stream_ctx_t* out = (stream_ctx_t*)ctx;
    if (!out || !out->stream || out->failed) {
        return -1;
    }
    if (len == 0u) {
        return 0;
    }
    if (write_fd_bytes(out->stream->fd, data, len) != 0) {
        out->failed = 1;
        out->stream->error = 1;
        return -1;
    }
    return 0;
}

static int buffer_emit(void* ctx, const char* data, size_t len) {
    buffer_ctx_t* out = (buffer_ctx_t*)ctx;
    if (!out || out->failed) {
        return -1;
    }

    for (size_t i = 0; i < len; i++) {
        if (out->cap != 0u && out->used + 1u < out->cap) {
            out->out[out->used] = data[i];
        }
        out->used++;
    }
    return 0;
}

static size_t utoa_base(unsigned long long value, unsigned base, int upper, char* out, size_t out_size) {
    char tmp[32];
    size_t n = 0;
    size_t pos = 0;
    const char* alphabet = upper ? "0123456789ABCDEF" : "0123456789abcdef";

    if (!out || out_size == 0u || base < 2u || base > 16u) {
        return 0u;
    }

    if (value == 0u) {
        out[0] = '0';
        if (out_size > 1u) {
            out[1] = '\0';
        }
        return 1u;
    }

    while (value != 0u && n < sizeof(tmp)) {
        tmp[n++] = alphabet[value % base];
        value /= base;
    }

    while (n > 0u && pos + 1u < out_size) {
        out[pos++] = tmp[--n];
    }
    out[pos] = '\0';
    return pos;
}

static int emit_pad(emit_fn emit, void* ctx, int count) {
    for (int i = 0; i < count; i++) {
        if (emit(ctx, " ", 1u) != 0) {
            return -1;
        }
    }
    return 0;
}

static int emit_text(emit_fn emit, void* ctx, const char* text, size_t len, int width) {
    int pad = 0;

    if (width > 0 && (size_t)width > len) {
        pad = width - (int)len;
    }

    if (pad > 0 && emit_pad(emit, ctx, pad) != 0) {
        return -1;
    }
    if (len > 0u && emit(ctx, text, len) != 0) {
        return -1;
    }
    return (int)len + pad;
}

static int format_emit(emit_fn emit, void* ctx, const char* fmt, va_list ap) {
    int written = 0;

    while (*fmt) {
        if (*fmt != '%') {
            if (emit(ctx, fmt, 1u) != 0) {
                return -1;
            }
            fmt++;
            written++;
            continue;
        }

        fmt++;
        if (*fmt == '%') {
            if (emit(ctx, "%", 1u) != 0) {
                return -1;
            }
            fmt++;
            written++;
            continue;
        }

        int width = 0;
        int long_count = 0;
        int size_t_mode = 0;

        while (*fmt >= '0' && *fmt <= '9') {
            width = width * 10 + (*fmt - '0');
            fmt++;
        }

        if (*fmt == 'l') {
            long_count = 1;
            fmt++;
            if (*fmt == 'l') {
                long_count = 2;
                fmt++;
            }
        } else if (*fmt == 'z') {
            size_t_mode = 1;
            fmt++;
        }

        if (*fmt == 's') {
            const char* s = va_arg(ap, const char*);
            int out_count;
            if (!s) {
                s = "(null)";
            }
            out_count = emit_text(emit, ctx, s, cstr_len(s), width);
            if (out_count < 0) {
                return -1;
            }
            written += out_count;
            fmt++;
            continue;
        }

        if (*fmt == 'c') {
            char ch = (char)va_arg(ap, int);
            int out_count = emit_text(emit, ctx, &ch, 1u, width);
            if (out_count < 0) {
                return -1;
            }
            written += out_count;
            fmt++;
            continue;
        }

        if (*fmt == 'p') {
            char buf[40];
            void* ptr = va_arg(ap, void*);
            uintptr_t v = (uintptr_t)ptr;
            size_t n;

            buf[0] = '0';
            buf[1] = 'x';
            n = utoa_base((unsigned long long)v, 16u, 0, &buf[2], sizeof(buf) - 2u) + 2u;
            int out_count = emit_text(emit, ctx, buf, n, width);
            if (out_count < 0) {
                return -1;
            }
            written += out_count;
            fmt++;
            continue;
        }

        if (*fmt == 'd' || *fmt == 'i') {
            long long sv;
            unsigned long long uv;
            char buf[40];
            size_t n;

            if (size_t_mode) {
                sv = (long long)va_arg(ap, size_t);
            } else if (long_count == 2) {
                sv = va_arg(ap, long long);
            } else if (long_count == 1) {
                sv = (long long)va_arg(ap, long);
            } else {
                sv = (long long)va_arg(ap, int);
            }

            if (sv < 0) {
                uv = (unsigned long long)(-(sv + 1)) + 1u;
                buf[0] = '-';
                n = utoa_base(uv, 10u, 0, &buf[1], sizeof(buf) - 1u) + 1u;
            } else {
                uv = (unsigned long long)sv;
                n = utoa_base(uv, 10u, 0, buf, sizeof(buf));
            }

            int out_count = emit_text(emit, ctx, buf, n, width);
            if (out_count < 0) {
                return -1;
            }
            written += out_count;
            fmt++;
            continue;
        }

        if (*fmt == 'u' || *fmt == 'x' || *fmt == 'X') {
            unsigned long long uv;
            unsigned base = (*fmt == 'u') ? 10u : 16u;
            int upper = (*fmt == 'X') ? 1 : 0;
            char buf[40];
            size_t n;

            if (size_t_mode) {
                uv = (unsigned long long)va_arg(ap, size_t);
            } else if (long_count == 2) {
                uv = va_arg(ap, unsigned long long);
            } else if (long_count == 1) {
                uv = (unsigned long long)va_arg(ap, unsigned long);
            } else {
                uv = (unsigned long long)va_arg(ap, unsigned int);
            }

            n = utoa_base(uv, base, upper, buf, sizeof(buf));
            int out_count = emit_text(emit, ctx, buf, n, width);
            if (out_count < 0) {
                return -1;
            }
            written += out_count;
            fmt++;
            continue;
        }

        if (emit(ctx, "%", 1u) != 0) {
            return -1;
        }
        written += 1;
        if (*fmt) {
            if (emit(ctx, fmt, 1u) != 0) {
                return -1;
            }
            written += 1;
            fmt++;
        } else {
            break;
        }
    }

    return written;
}

int vfprintf(FILE* stream, const char* fmt, va_list ap) {
    stream_ctx_t ctx;

    if (!stream || !fmt) {
        return -1;
    }

    ctx.stream = stream;
    ctx.failed = 0;

    return format_emit(stream_emit, &ctx, fmt, ap);
}

int fprintf(FILE* stream, const char* fmt, ...) {
    va_list ap;
    int rc;
    va_start(ap, fmt);
    rc = vfprintf(stream, fmt, ap);
    va_end(ap);
    return rc;
}

int vprintf(const char* fmt, va_list ap) {
    return vfprintf(stdout, fmt, ap);
}

int printf(const char* fmt, ...) {
    va_list ap;
    int rc;
    va_start(ap, fmt);
    rc = vfprintf(stdout, fmt, ap);
    va_end(ap);
    return rc;
}

int vsnprintf(char* out, size_t out_size, const char* fmt, va_list ap) {
    buffer_ctx_t ctx;
    int rc;

    if (!out && out_size != 0u) {
        return -1;
    }

    ctx.out = out;
    ctx.cap = out_size;
    ctx.used = 0u;
    ctx.failed = 0;

    rc = format_emit(buffer_emit, &ctx, fmt, ap);
    if (rc < 0) {
        if (out && out_size > 0u) {
            out[0] = '\0';
        }
        return -1;
    }

    if (out && out_size > 0u) {
        size_t term = (ctx.used < out_size) ? ctx.used : (out_size - 1u);
        out[term] = '\0';
    }

    return (int)ctx.used;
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
    char ch = (char)c;
    if (write_fd_bytes(1, &ch, 1u) != 0) {
        return -1;
    }
    return (unsigned char)ch;
}

int puts(const char* s) {
    size_t n = cstr_len(s);
    if (n > 0u && write_fd_bytes(1, s, n) != 0) {
        return -1;
    }
    if (write_fd_bytes(1, "\n", 1u) != 0) {
        return -1;
    }
    return (int)(n + 1u);
}

int fputc(int c, FILE* stream) {
    char ch = (char)c;
    if (!stream || write_fd_bytes(stream->fd, &ch, 1u) != 0) {
        if (stream) {
            stream->error = 1;
        }
        return -1;
    }
    return (unsigned char)ch;
}

int fputs(const char* s, FILE* stream) {
    size_t n;
    if (!stream || !s) {
        return -1;
    }
    n = cstr_len(s);
    if (n > 0u && write_fd_bytes(stream->fd, s, n) != 0) {
        stream->error = 1;
        return -1;
    }
    return (int)n;
}

size_t fwrite(const void* ptr, size_t size, size_t nmemb, FILE* stream) {
    size_t total;
    ssize_t rc;

    if (!stream || (!ptr && size != 0u && nmemb != 0u)) {
        return 0u;
    }
    if (size == 0u || nmemb == 0u) {
        return 0u;
    }
    if (nmemb > ((size_t)-1) / size) {
        stream->error = 1;
        return 0u;
    }

    total = size * nmemb;
    rc = write(stream->fd, ptr, total);
    if (rc < 0) {
        stream->error = 1;
        return 0u;
    }
    return (size_t)rc / size;
}

size_t fread(void* ptr, size_t size, size_t nmemb, FILE* stream) {
    size_t total;
    ssize_t rc;

    if (!stream || (!ptr && size != 0u && nmemb != 0u)) {
        return 0u;
    }
    if (size == 0u || nmemb == 0u) {
        return 0u;
    }
    if (nmemb > ((size_t)-1) / size) {
        stream->error = 1;
        return 0u;
    }

    total = size * nmemb;
    rc = read(stream->fd, ptr, total);
    if (rc < 0) {
        stream->error = 1;
        return 0u;
    }
    if (rc == 0) {
        stream->eof = 1;
        return 0u;
    }
    return (size_t)rc / size;
}

static int parse_mode(const char* mode, int* out_flags) {
    int flags;
    int plus = 0;

    if (!mode || !out_flags) {
        return -1;
    }

    if (mode[1] == '+' || mode[2] == '+') {
        plus = 1;
    }

    if (mode[0] == 'r') {
        flags = plus ? O_RDWR : O_RDONLY;
    } else if (mode[0] == 'w') {
        flags = plus ? O_RDWR : O_WRONLY;
        flags |= O_CREAT | O_TRUNC;
    } else if (mode[0] == 'a') {
        flags = plus ? O_RDWR : O_WRONLY;
        flags |= O_CREAT | O_APPEND;
    } else {
        return -1;
    }

    *out_flags = flags;
    return 0;
}

FILE* fopen(const char* path, const char* mode) {
    int flags;
    int fd;
    FILE* stream;

    if (parse_mode(mode, &flags) != 0) {
        return NULL;
    }

    fd = open(path, flags);
    if (fd < 0) {
        return NULL;
    }

    stream = (FILE*)malloc(sizeof(FILE));
    if (!stream) {
        (void)close(fd);
        return NULL;
    }

    stream->fd = fd;
    stream->error = 0;
    stream->eof = 0;
    stream->owned = 1;
    return stream;
}

int fflush(FILE* stream) {
    (void)stream;
    return 0;
}

int fclose(FILE* stream) {
    int rc = 0;

    if (!stream) {
        return -1;
    }

    if (!stream->owned) {
        stream->error = 0;
        stream->eof = 0;
        return 0;
    }

    rc = close(stream->fd);
    free(stream);
    return rc;
}
