/*
 * index_sequential.h - Part 2: index-sequential file
 * (index zone + primary zone + overflow zone).
 */
#ifndef INDEX_SEQUENTIAL_H
#define INDEX_SEQUENTIAL_H

#include <stdio.h>
#include "models.h"

void          is_build_from_sequential(void);
void          is_select_active(void);
void          is_print_contents(void);

/* Index lookup: number of the primary block that may contain `key`. */
int           is_find_block(int key, FILE *index_file);

/* Full search: index -> primary block -> overflow chain. */
RecordAddress is_find_record(int key);

int           is_read_record(RecordAddress addr, IsRecord *out);
int           is_write_record(RecordAddress addr, const IsRecord *record);

/* Ordered insert. Returns 1 on success, 0 on duplicate key or I/O error. */
int           is_insert_record(IsRecord record);

#endif /* INDEX_SEQUENTIAL_H */
