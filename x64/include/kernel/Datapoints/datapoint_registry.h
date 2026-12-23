//
// Created by Mxsxll on 23.11.2026.
//

#ifndef ICARUS_DATAPOINT_REGISTRY_H
#define ICARUS_DATAPOINT_REGISTRY_H
#include <stdint.h>

#define DATAPOINT_STDIN 0
#define DATAPOINT_STDOUT 1
#define DATAPOINT_STDERR 2
#define DATAPOINT_STDLOG 3

uint64_t create_mem_point(void * mem);
uint64_t create_vga_point();

#endif //ICARUS_DATAPOINT_REGISTRY_H
