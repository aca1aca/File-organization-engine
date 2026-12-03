/*
 * app_state.h - Runtime state: which files are currently active.
 */
#ifndef APP_STATE_H
#define APP_STATE_H

#include "config.h"

typedef struct {
    char sequential_path[PATH_LEN];  /* active Part 1 file ("" = none)       */
    int  is_active;                  /* Part 2 files built / selected        */
    char primary_path[PATH_LEN];
    char index_path[PATH_LEN];
    char overflow_path[PATH_LEN];
} AppState;

extern AppState g_state;

int  state_has_sequential(void);
void state_set_is_paths(const char *base_name);

#endif /* APP_STATE_H */
