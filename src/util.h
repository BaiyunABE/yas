#ifndef UTIL_H
#define UTIL_H

#include <stddef.h>

void* Malloc(size_t size);

void Free(void* ptr);

void Abort(const char* msg);

void Exit();

unsigned long long Strtoull(const char* str, int base);

long long Atoll(const char* str);

#endif /* UTIL_H */
