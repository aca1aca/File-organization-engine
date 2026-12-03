/*
 * str_utils.h - Safe string helpers and number parsing.
 */
#ifndef STR_UTILS_H
#define STR_UTILS_H

#include <stddef.h>

/* Copies src into dst (size bytes), always '\0'-terminated, truncating. */
void  copy_string(char *dst, size_t size, const char *src);

/* Removes leading/trailing whitespace in place. */
void  trim_in_place(char *s);

void  to_upper(char *s);
int   is_valid_stock_flag(const char *s);

/* Return 1 when the whole string is a valid number, 0 otherwise. */
int   parse_int(const char *s, int *out);
int   parse_float(const char *s, float *out);

#endif /* STR_UTILS_H */
