//
// Created by cocon on 18.12.2026.
//

#ifndef ICARUS_DATA_TABLE_H
#define ICARUS_DATA_TABLE_H
#include <stdatomic.h>
#include "kernel/Datapoints/Datapoint.h"
#include "stdint.h"

#define DEFAULT_DATA_TABLE_CAPACITY 20
#define DTABLE_STDOUT 1
#define DTABLE_STDIN 2
#define DTABLE_STDERR 3
#define DTABLE_STDLOG 4
#define DTABLE_START_LEN 5
#define DTABLE_FAILED_DESCRIPTOR UINT32_MAX

typedef struct DATAPOINT_DESCRIPTOR {
    atomic_uint_fast64_t offset;
    atomic_uint_fast64_t datapoint_id;
} datapoint_desc_t;


typedef struct DATA_TABLE {
    atomic_uint_fast32_t ref_count;
    atomic_uint_fast32_t datapoint_count;
    atomic_uint_fast32_t datapoint_top;
    atomic_int_fast32_t datapoint_capacity;
    _Atomic(struct DATAPOINT_DESCRIPTOR *) datapoint_ids;
} data_table_t;

data_table_t * create_data_table(int capacity);
exit_code_t data_table_write_descriptor(data_table_t * data_table, uint32_t table_ind, uint8_t * buf, uint64_t size, uint64_t offset);

#endif //ICARUS_DATA_TABLE_H