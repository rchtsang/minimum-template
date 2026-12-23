/*
 * Memory and string helpers (freestanding C11 replacement for <string.h>).
 * Since HW1. All [supplied] in lib/util/string.c.
 *
 * Safe to call from both kernel code and user programs (user/prog/).
 */
#ifndef UTIL_STRING_H
#define UTIL_STRING_H

#include <stddef.h>

void *memcpy(void *dst, const void *src, size_t len);
void *memmove(void *dst, const void *src, size_t len);
void *memset(void *dst, int value, size_t len);
int memcmp(const void *a, const void *b, size_t len);
size_t strlen(const char *s);
int strcmp(const char *a, const char *b);
int strncmp(const char *a, const char *b, size_t len);

#endif
