//
// Created by cocon on 18.12.2026.
//

#ifndef ICARUS_DATA_TABLE_H
#define ICARUS_DATA_TABLE_H
#include "stdint.h"
#define DEFAULT_DATA_TABLE_CAPACITY 20

struct DATAPOINT_DESCRIPTOR {
    uint64_t datapoint_id;
    uint64_t offset;
};


typedef struct DATA_TABLE {
    uint32_t datapoint_count;
    uint32_t datapoint_top;
    uint32_t datapoint_capacity;
    struct DATAPOINT_DESCRIPTOR *datapoint_ids;
} data_table_t;

data_table_t * create_data_table(int capacity);

#endif //ICARUS_DATA_TABLE_H