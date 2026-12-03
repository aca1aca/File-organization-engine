/*
 * input.h - Validated console input.
 *
 * All functions return 1 on success and 0 when stdin reaches end-of-file,
 * so callers can cancel cleanly instead of looping forever.
 * Invalid input is reported and asked for again.
 */
#ifndef INPUT_H
#define INPUT_H

#include <stddef.h>

int read_line(const char *prompt, char *buf, size_t size);
int read_nonempty(const char *prompt, char *buf, size_t size);
int read_int(const char *prompt, int *out);
int read_int_min(const char *prompt, int *out, int min);
int read_float_min(const char *prompt, float *out, float min);
int read_stock_flag(const char *prompt, char *out, size_t size);

/* "label [current]: " - an empty line keeps the current value. */
int edit_string(const char *label, char *field, size_t size);
int edit_stock_flag(const char *label, char *field, size_t size);
int edit_int_min(const char *label, int *field, int min);
int edit_float_min(const char *label, float *field, float min);

#endif /* INPUT_H */
