/*
 * str_utils.c - Safe string helpers and number parsing.
 */
#include <ctype.h>
#include <errno.h>
#include <limits.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#include "config.h"
#include "str_utils.h"

void copy_string(char *dst, size_t size, const char *src)
{
    if (size == 0) {
        return;
    }
    size_t len = strlen(src);
    if (len >= size) {
        len = size - 1;
    }
    memcpy(dst, src, len);
    dst[len] = '\0';
}

void trim_in_place(char *s)
{
    char *start = s;
    while (isspace((unsigned char)*start)) {
        start++;
    }
    size_t len = strlen(start);
    while (len > 0 && isspace((unsigned char)start[len - 1])) {
        len--;
    }
    memmove(s, start, len);
    s[len] = '\0';
}

void to_upper(char *s)
{
    for (; *s; s++) {
        *s = (char)toupper((unsigned char)*s);
    }
}

int is_valid_stock_flag(const char *s)
{
    return strcmp(s, IN_STOCK_YES) == 0 || strcmp(s, IN_STOCK_NO) == 0;
}

int parse_int(const char *s, int *out)
{
    char *end;
    errno = 0;
    long value = strtol(s, &end, 10);
    if (end == s || errno != 0 || value < INT_MIN || value > INT_MAX) {
        return 0;
    }
    while (isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0') {
        return 0;
    }
    *out = (int)value;
    return 1;
}

int parse_float(const char *s, float *out)
{
    char *end;
    errno = 0;
    float value = strtof(s, &end);
    if (end == s || errno != 0 || !isfinite(value)) {
        return 0;
    }
    while (isspace((unsigned char)*end)) {
        end++;
    }
    if (*end != '\0') {
        return 0;
    }
    *out = value;
    return 1;
}
