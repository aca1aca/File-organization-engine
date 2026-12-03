/*
 * input.c - Validated console input.
 */
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "input.h"
#include "str_utils.h"

#define LINE_LEN 128

int read_line(const char *prompt, char *buf, size_t size)
{
    if (prompt) {
        printf("%s", prompt);
        fflush(stdout);
    }
    if (!fgets(buf, (int)size, stdin)) {
        buf[0] = '\0';
        printf("\n");
        return 0;
    }
    if (!strchr(buf, '\n')) {
        /* Line longer than the buffer: discard the rest of it. */
        int c;
        while ((c = getchar()) != '\n' && c != EOF) {
        }
    }
    trim_in_place(buf);
    return 1;
}

int read_nonempty(const char *prompt, char *buf, size_t size)
{
    for (;;) {
        if (!read_line(prompt, buf, size)) {
            return 0;
        }
        if (buf[0] != '\0') {
            return 1;
        }
        printf("  Value cannot be empty.\n");
    }
}

int read_int(const char *prompt, int *out)
{
    char buf[LINE_LEN];
    for (;;) {
        if (!read_line(prompt, buf, sizeof buf)) {
            return 0;
        }
        if (parse_int(buf, out)) {
            return 1;
        }
        printf("  Please enter a whole number.\n");
    }
}

int read_int_min(const char *prompt, int *out, int min)
{
    char buf[LINE_LEN];
    for (;;) {
        if (!read_line(prompt, buf, sizeof buf)) {
            return 0;
        }
        if (parse_int(buf, out) && *out >= min) {
            return 1;
        }
        printf("  Please enter a whole number >= %d.\n", min);
    }
}

int read_float_min(const char *prompt, float *out, float min)
{
    char buf[LINE_LEN];
    for (;;) {
        if (!read_line(prompt, buf, sizeof buf)) {
            return 0;
        }
        if (parse_float(buf, out) && *out >= min) {
            return 1;
        }
        printf("  Please enter a number >= %.2f.\n", min);
    }
}

int read_stock_flag(const char *prompt, char *out, size_t size)
{
    char buf[LINE_LEN];
    for (;;) {
        if (!read_line(prompt, buf, sizeof buf)) {
            return 0;
        }
        to_upper(buf);
        if (is_valid_stock_flag(buf)) {
            copy_string(out, size, buf);
            return 1;
        }
        printf("  Please enter %s or %s.\n", IN_STOCK_YES, IN_STOCK_NO);
    }
}

int edit_string(const char *label, char *field, size_t size)
{
    char prompt[LINE_LEN];
    char buf[LINE_LEN];
    snprintf(prompt, sizeof prompt, "%s [%s]: ", label, field);
    if (!read_line(prompt, buf, sizeof buf)) {
        return 0;
    }
    if (buf[0] != '\0') {
        copy_string(field, size, buf);
    }
    return 1;
}

int edit_stock_flag(const char *label, char *field, size_t size)
{
    char prompt[LINE_LEN];
    char buf[LINE_LEN];
    snprintf(prompt, sizeof prompt, "%s (%s/%s) [%s]: ",
             label, IN_STOCK_YES, IN_STOCK_NO, field);
    for (;;) {
        if (!read_line(prompt, buf, sizeof buf)) {
            return 0;
        }
        if (buf[0] == '\0') {
            return 1;
        }
        to_upper(buf);
        if (is_valid_stock_flag(buf)) {
            copy_string(field, size, buf);
            return 1;
        }
        printf("  Please enter %s or %s.\n", IN_STOCK_YES, IN_STOCK_NO);
    }
}

int edit_int_min(const char *label, int *field, int min)
{
    char prompt[LINE_LEN];
    char buf[LINE_LEN];
    snprintf(prompt, sizeof prompt, "%s [%d]: ", label, *field);
    for (;;) {
        int value;
        if (!read_line(prompt, buf, sizeof buf)) {
            return 0;
        }
        if (buf[0] == '\0') {
            return 1;
        }
        if (parse_int(buf, &value) && value >= min) {
            *field = value;
            return 1;
        }
        printf("  Please enter a whole number >= %d.\n", min);
    }
}

int edit_float_min(const char *label, float *field, float min)
{
    char prompt[LINE_LEN];
    char buf[LINE_LEN];
    snprintf(prompt, sizeof prompt, "%s [%.2f]: ", label, *field);
    for (;;) {
        float value;
        if (!read_line(prompt, buf, sizeof buf)) {
            return 0;
        }
        if (buf[0] == '\0') {
            return 1;
        }
        if (parse_float(buf, &value) && value >= min) {
            *field = value;
            return 1;
        }
        printf("  Please enter a number >= %.2f.\n", min);
    }
}
