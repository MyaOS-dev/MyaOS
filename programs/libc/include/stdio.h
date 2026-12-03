#ifndef MYAOS_LIBC_STDIO_H
#define MYAOS_LIBC_STDIO_H

#include <stdarg.h>
#include <stddef.h>

typedef struct MYA_FILE {
    int fd;
    int error;
    int eof;
    int owned;
} FILE;

extern FILE* stdin;
extern FILE* stdout;
extern FILE* stderr;

int printf(const char* fmt, ...);
int fprintf(FILE* stream, const char* fmt, ...);
int vprintf(const char* fmt, va_list ap);
int vfprintf(FILE* stream, const char* fmt, va_list ap);
int snprintf(char* out, size_t out_size, const char* fmt, ...);
int vsnprintf(char* out, size_t out_size, const char* fmt, va_list ap);

int putchar(int c);
int puts(const char* s);
int fputc(int c, FILE* stream);
int fputs(const char* s, FILE* stream);

size_t fread(void* ptr, size_t size, size_t nmemb, FILE* stream);
size_t fwrite(const void* ptr, size_t size, size_t nmemb, FILE* stream);

FILE* fopen(const char* path, const char* mode);
int fclose(FILE* stream);
int fflush(FILE* stream);

#endif
