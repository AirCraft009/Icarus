//
// Created by cocon on 28.12.2026.
//

#include "kernel/util/kernel_mem.h"

void *memcpy(void *destination, const void *source, size_t length)
{
    unsigned char *destination_bytes = destination;
    const unsigned char *source_bytes = source;

    for (size_t index = 0; index < length; index++) {
        destination_bytes[index] = source_bytes[index];
    }
    return destination;
}

void *memmove(void *destination, const void *source, size_t length)
{
    unsigned char *destination_bytes = destination;
    const unsigned char *source_bytes = source;

    if (destination_bytes < source_bytes) {
        return memcpy(destination, source, length);
    }
    for (size_t index = length; index > 0; index--) {
        destination_bytes[index - 1] = source_bytes[index - 1];
    }
    return destination;
}

void *memset(void *destination, int value, size_t length)
{
    unsigned char *destination_bytes = destination;

    for (size_t index = 0; index < length; index++) {
        destination_bytes[index] = (unsigned char)value;
    }
    return destination;
}

int memcmp(const void *left, const void *right, size_t length)
{
    const unsigned char *left_bytes = left;
    const unsigned char *right_bytes = right;

    for (size_t index = 0; index < length; index++) {
        if (left_bytes[index] != right_bytes[index]) {
            return left_bytes[index] - right_bytes[index];
        }
    }
    return 0;
}

int strncmp(const char *left, const char *right, size_t length)
{
    for (size_t index = 0; index < length; index++) {
        unsigned char left_character = (unsigned char)left[index];
        unsigned char right_character = (unsigned char)right[index];

        if (left_character != right_character) {
            return left_character - right_character;
        }
        if (left_character == '\0') {
            break;
        }
    }
    return 0;
}