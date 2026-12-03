/*
 * sequential_file.h - Part 1: blocked sequential file (f = 4).
 */
#ifndef SEQUENTIAL_FILE_H
#define SEQUENTIAL_FILE_H

#include <stdio.h>
#include "models.h"

void  seq_select_active(void);
void  seq_build_from_text(void);
void  seq_print_contents(void);

/* Opens the active sequential file, or prints an error and returns NULL. */
FILE *seq_open_active(const char *mode);

/* Reads every non-empty record (in key order). Returns count or -1. */
int   seq_read_all(const char *path, AggregatedRecord *out, int max);

/* Rewrites the whole file from a key-sorted array. Returns blocks or -1. */
int   seq_write_all(const char *path, const AggregatedRecord *records, int count);

#endif /* SEQUENTIAL_FILE_H */
