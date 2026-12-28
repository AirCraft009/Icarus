//
// Created by cocon on 28.12.2026.
//

#ifndef ICARUS_KERNEL_MEM_H
#define ICARUS_KERNEL_MEM_H

#include <stddef.h>
void *memcpy(void *destination, const void *source, size_t length);
void *memmove(void *destination, const void *source, size_t length);
void *memset(void *destination, int value, size_t length);
int memcmp(const void *left, const void *right, size_t length);
int strncmp(const char *left, const char *right, size_t length);

#endif //ICARUS_KERNEL_MEM_H
