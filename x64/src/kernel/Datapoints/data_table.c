//
// Created by cocon on 23.12.2026.
//

#include "kernel/Datapoints/data_table.h"
#include "stdlib.h"
#include "kernel/Datapoints/datapoint_registry.h"
#include "kernel/Memory/alloc.h"



data_table_t * create_data_table(int capacity) {
    if (capacity < 4)
        capacity = 10;
    data_table_t * data_table = Imalloc(sizeof(data_table_t));
    if (data_table == NULL)
        return NULL;

    data_table->datapoint_capacity = capacity;
    uint64_t * ids = Imalloc(sizeof(uint64_t) * capacity);
    if (ids == NULL) {
        free(data_table);
        return NULL;
    }
    data_table->datapoint_ids = ids;
    data_table->datapoint_count = DATAPOINT_STDLOG + 1;
    data_table->datapoint_top = DATAPOINT_STDLOG + 1;
    //TODO: place the real std points
    data_table->datapoint_ids[0] = 1;
    return data_table;
}
