//
// Created by cocon on 18.12.2026.
//

#ifndef ICARUS_DATA_TABLE_H
#define ICARUS_DATA_TABLE_H
#include "stdint.h"
#define DEFAULT_DATA_TABLE_CAPACITY 20

typedef struct DATA_TABLE {
    uint32_t datapoint_count;
    uint32_t datapoint_top;
    uint32_t datapoint_capacity;
    uint64_t *datapoint_ids;
} data_table_t;

data_table_t * create_data_table(int capacity);

#endif //ICARUS_DATA_TABLE_H