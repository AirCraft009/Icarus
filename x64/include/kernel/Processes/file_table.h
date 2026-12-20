//
// Created by cocon on 18.12.2026.
//

#ifndef ICARUS_FILE_TABLE_H
#define ICARUS_FILE_TABLE_H

typedef struct FILE_TABLE {
    uint32_t datapoint_count;
    uint32_t datapoint_top;
    uint32_t datapoint_capacity;
    uint64_t datapoint_ids[];
} file_table_t;

#endif //ICARUS_FILE_TABLE_H