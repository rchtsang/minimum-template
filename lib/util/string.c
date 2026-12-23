/* Memory and string helpers [supplied]. */
#include <stdint.h>

#include <util/string.h>

void *memcpy(void *destination, const void *source, size_t length) {
    unsigned char *out = destination;
    const unsigned char *in = source;
    if ((((uintptr_t)out | (uintptr_t)in) & 3u) == 0u) {
        uint32_t *out32 = (uint32_t *)out;
        const uint32_t *in32 = (const uint32_t *)in;
        while (length >= 4u) {
            *out32++ = *in32++;
            length -= 4u;
        }
        out = (unsigned char *)out32;
        in = (const unsigned char *)in32;
    }
    while (length-- > 0u) {
        *out++ = *in++;
    }
    return destination;
}

void *memset(void *destination, int value, size_t length) {
    unsigned char *out = destination;
    unsigned char byte = (unsigned char)value;
    if (((uintptr_t)out & 3u) == 0u && length >= 4u) {
        uint32_t word = (uint32_t)byte;
        word |= word << 8;
        word |= word << 16;
        uint32_t *out32 = (uint32_t *)out;
        while (length >= 4u) {
            *out32++ = word;
            length -= 4u;
        }
        out = (unsigned char *)out32;
    }
    while (length-- > 0u) {
        *out++ = byte;
    }
    return destination;
}

void *memmove(void *destination, const void *source, size_t length) {
    unsigned char *out = destination;
    const unsigned char *in = source;
    if (out < in) {
        for (size_t index = 0; index < length; ++index) {
            out[index] = in[index];
        }
    } else {
        for (size_t index = length; index != 0; --index) {
            out[index - 1] = in[index - 1];
        }
    }
    return destination;
}

int memcmp(const void *left, const void *right, size_t length) {
    const unsigned char *a = left;
    const unsigned char *b = right;
    for (size_t index = 0; index < length; ++index) {
        if (a[index] != b[index]) {
            return a[index] < b[index] ? -1 : 1;
        }
    }
    return 0;
}

size_t strlen(const char *s) {
    size_t length = 0;
    while (s[length] != '\0') {
        ++length;
    }
    return length;
}

int strcmp(const char *a, const char *b) {
    while (*a != '\0' && *a == *b) {
        ++a;
        ++b;
    }
    return (unsigned char)*a - (unsigned char)*b;
}

int strncmp(const char *a, const char *b, size_t len) {
    for (size_t index = 0; index < len; ++index) {
        if (a[index] != b[index] || a[index] == '\0') {
            return (unsigned char)a[index] - (unsigned char)b[index];
        }
    }
    return 0;
}
