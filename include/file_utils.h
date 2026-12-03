/*
 * file_utils.h - Random-access helpers for fixed-size binary records.
 */
#ifndef FILE_UTILS_H
#define FILE_UTILS_H

#include <stdio.h>

/* Read / write one record of `size` bytes at record index `index`. */
int  file_read_record(FILE *f, long index, void *buf, size_t size);
int  file_write_record(FILE *f, long index, const void *buf, size_t size);

/* Number of whole records of `size` bytes in the file, -1 on error. */
long file_record_count(FILE *f, size_t size);

/* Opens a file; prints an error and returns NULL on failure. */
FILE *file_open(const char *path, const char *mode);

#endif /* FILE_UTILS_H */
