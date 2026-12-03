/*
 * file_utils.c - Random-access helpers for fixed-size binary records.
 */
#include <stdio.h>

#include "file_utils.h"

int file_read_record(FILE *f, long index, void *buf, size_t size)
{
    if (fseek(f, index * (long)size, SEEK_SET) != 0) {
        return 0;
    }
    return fread(buf, size, 1, f) == 1;
}

int file_write_record(FILE *f, long index, const void *buf, size_t size)
{
    if (fseek(f, index * (long)size, SEEK_SET) != 0) {
        return 0;
    }
    if (fwrite(buf, size, 1, f) != 1) {
        return 0;
    }
    return fflush(f) == 0;
}

long file_record_count(FILE *f, size_t size)
{
    if (fseek(f, 0, SEEK_END) != 0) {
        return -1;
    }
    long bytes = ftell(f);
    if (bytes < 0) {
        return -1;
    }
    return bytes / (long)size;
}

FILE *file_open(const char *path, const char *mode)
{
    FILE *f = fopen(path, mode);
    if (!f) {
        printf("Error: cannot open file '%s'.\n", path);
    }
    return f;
}
