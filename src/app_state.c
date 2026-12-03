/*
 * app_state.c - Runtime state: which files are currently active.
 */
#include <stdio.h>

#include "app_state.h"

AppState g_state = { "", 0, "", "", "" };

int state_has_sequential(void)
{
    return g_state.sequential_path[0] != '\0';
}

void state_set_is_paths(const char *base_name)
{
    snprintf(g_state.primary_path,  PATH_LEN, "%s_primary.bin",  base_name);
    snprintf(g_state.index_path,    PATH_LEN, "%s_index.bin",    base_name);
    snprintf(g_state.overflow_path, PATH_LEN, "%s_overflow.bin", base_name);
}
