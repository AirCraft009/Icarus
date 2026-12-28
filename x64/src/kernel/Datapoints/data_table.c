//
// Created by cocon on 23.12.2026.
//

#include "kernel/Datapoints/data_table.h"

#include "assert.h"
#include "stdlib.h"
#include "kernel/Datapoints/datapoint_registry.h"
#include "kernel/Memory/alloc.h"
#include "kernel/util/shellio.h"


data_table_t * create_data_table(int capacity) {
    if (capacity < 4)
        capacity = 10;
    data_table_t * data_table = Imalloc(sizeof(data_table_t));
    if (data_table == NULL)
        return NULL;

    data_table->datapoint_capacity = capacity;
    struct DATAPOINT_DESCRIPTOR * ids = Imalloc(sizeof(struct DATAPOINT_DESCRIPTOR) * capacity);
    if (ids == NULL) {
        free(data_table);
        return NULL;
    }
    data_table->datapoint_ids = ids;
    data_table->datapoint_count = DTABLE_START_LEN;
    data_table->datapoint_top = DTABLE_START_LEN;
    data_table->ref_count = 1;      // REMINDME: data_table start ref count
    //TODO: place the real std points
    data_table->datapoint_ids[DTABLE_STDOUT].datapoint_id = 1;        // placeholder
    data_table->datapoint_ids[DTABLE_STDOUT].offset = 0;
    return data_table;
}


bool data_table_destroy(data_table_t * data_table) {
    if (!data_table || !data_table->datapoint_ids)
        return false;

    free(data_table->datapoint_ids);
    free(data_table);
    return true;
}

uint32_t data_table_register_entry(data_table_t * data_table, uint64_t datapoint, uint64_t start_offset) {
    if (!data_table || !datapoint_get(datapoint))
        return DTABLE_FAILED_DESCRIPTOR;

    data_table->datapoint_ids[data_table->datapoint_top] = (struct DATAPOINT_DESCRIPTOR) {datapoint, start_offset};
    ++data_table->datapoint_count;
    ++data_table->datapoint_top;
    return data_table->datapoint_top - 1;
    //TODO: MUTEX: (increasing capacity)
}

bool data_table_drop_descriptor(data_table_t * data_table, uint32_t table_ind) {
    if (!data_table || data_table->datapoint_top <= table_ind || table_ind < DTABLE_START_LEN)
        return false;

    data_table->datapoint_ids[table_ind].datapoint_id = 0;
    --data_table->datapoint_count;
    //TODO: think about implementing ref count to reuse freed slots
    return true;
}

datapoint_desc_t * data_table_get_datapoint_id(data_table_t * data_table, uint32_t table_ind) {
    if (!data_table || data_table->datapoint_top <= table_ind)
        return NULL;

    return &data_table->datapoint_ids[table_ind];
}

exit_code_t data_table_write_descriptor(data_table_t * data_table, uint32_t table_ind, uint8_t * buf, uint64_t size, uint64_t offset) {
    if (!data_table || data_table->datapoint_top <= table_ind)
        return DATAPOINT_EXIT_FAILED;
   // Iprintf("off: %x", table_ind);
    datapoint_desc_t *desc = data_table_get_datapoint_id(data_table, table_ind);
    if (desc->datapoint_id == 0)
        return DATAPOINT_EXIT_FAILED;

    // on write exit_code doubles as actual bytes written
    exit_code_t exit_len = datapoint_write(desc->datapoint_id, buf, size, desc->offset + offset);
    if (exit_len == DATAPOINT_EXIT_FAILED)
        return DATAPOINT_EXIT_FAILED;

    desc->offset += (exit_len + offset);
    return exit_len;
}