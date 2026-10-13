#ifndef MYAOS_LIBC_STDLIB_H
#define MYAOS_LIBC_STDLIB_H

#include <stddef.h>

_Noreturn void exit(int status);
_Noreturn void abort(void);

int atoi(const char* text);
long strtol(const char* nptr, char** endptr, int base);

void* malloc(size_t size);
void* calloc(size_t count, size_t size);
void free(void* ptr);

#endif
