/*
 * log.c - Blocked binary operation log (f = 6).
 *
 * Entry IDs are sequential (1, 2, 3, ...). The position of an entry follows
 * directly from its ID:
 *     block = (id - 1) / 6
 *     slot  = (id - 1) % 6
 * The next ID is recovered from the last block, so numbering continues
 * across program runs.
 */
#include <stdio.h>
#include <string.h>

#include "config.h"
#include "file_utils.h"
#include "log.h"
#include "models.h"
#include "str_utils.h"

void log_append(int device_id, const char *operation)
{
    FILE *f = fopen(LOG_PATH, "rb+");
    if (!f) {
        f = fopen(LOG_PATH, "wb+");
    }
    if (!f) {
        printf("Error: cannot open '%s'.\n", LOG_PATH);
        return;
    }

    long block_count = file_record_count(f, sizeof(LogBlock));
    LogBlock block;
    int next_id = 1;

    if (block_count > 0 && file_read_record(f, block_count - 1, &block, sizeof block)) {
        for (int i = LOG_BLOCKING_FACTOR - 1; i >= 0; i--) {
            if (block.entries[i].id > 0) {
                next_id = block.entries[i].id + 1;
                break;
            }
        }
    }

    LogEntry entry;
    memset(&entry, 0, sizeof entry);
    entry.id = next_id;
    entry.device_id = device_id;
    copy_string(entry.operation, LOG_OP_LEN, operation);

    long block_no = (entry.id - 1) / LOG_BLOCKING_FACTOR;
    int  slot     = (entry.id - 1) % LOG_BLOCKING_FACTOR;

    if (block_no < block_count) {
        if (!file_read_record(f, block_no, &block, sizeof block)) {
            memset(&block, 0, sizeof block);
        }
    } else {
        memset(&block, 0, sizeof block);
    }
    block.entries[slot] = entry;

    if (file_write_record(f, block_no, &block, sizeof block)) {
        printf("  [LOG] '%s' recorded (log ID: %d, device: %d, block %ld, slot %d)\n",
               operation, entry.id, device_id, block_no, slot);
    } else {
        printf("Error: cannot write '%s'.\n", LOG_PATH);
    }
    fclose(f);
}

void log_print_report(void)
{
    FILE *f = fopen(LOG_PATH, "rb");
    if (!f) {
        printf("The log file does not exist yet.\n");
        return;
    }

    typedef struct {
        int device_id;
        int inserts;
        int updates;
    } DeviceStats;

    DeviceStats stats[MAX_RECORDS];
    int count = 0;

    printf("\n=== LOG CONTENTS ===\n");
    printf("%-5s %-8s %-10s\n", "ID", "Device", "Operation");
    printf("---------------------------\n");

    LogBlock block;
    while (fread(&block, sizeof block, 1, f) == 1) {
        for (int i = 0; i < LOG_BLOCKING_FACTOR; i++) {
            const LogEntry *e = &block.entries[i];
            if (e->id <= 0) {
                continue;
            }
            printf("%-5d %-8d %-10s\n", e->id, e->device_id, e->operation);

            int idx = -1;
            for (int j = 0; j < count; j++) {
                if (stats[j].device_id == e->device_id) {
                    idx = j;
                    break;
                }
            }
            if (idx == -1) {
                if (count >= MAX_RECORDS) {
                    continue;
                }
                idx = count++;
                stats[idx].device_id = e->device_id;
                stats[idx].inserts = 0;
                stats[idx].updates = 0;
            }
            if (strcmp(e->operation, LOG_OP_INSERT) == 0) {
                stats[idx].inserts++;
            } else if (strcmp(e->operation, LOG_OP_UPDATE) == 0) {
                stats[idx].updates++;
            }
        }
    }
    fclose(f);

    printf("\n=== STATISTICS PER DEVICE ===\n");
    printf("%-10s | %-8s | %-8s\n", "Device ID", "Inserts", "Updates");
    printf("------------------------------\n");
    for (int i = 0; i < count; i++) {
        printf("%-10d | %-8d | %-8d\n", stats[i].device_id, stats[i].inserts, stats[i].updates);
    }
}
