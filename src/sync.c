/*
 * sync.c - Keeps Part 1 and Part 2 consistent.
 *
 * Changes made through the index-sequential file are propagated into the
 * sequential file. After each change the derived field purchase_share
 * (units_sold / total units sold) is recalculated in two passes: the first
 * pass sums the totals and the second rewrites every block.
 */
#include <stdio.h>
#include <string.h>

#include "app_state.h"
#include "file_utils.h"
#include "sequential_file.h"
#include "str_utils.h"
#include "sync.h"

/* ---------------------------------------------------------------------- */
/* Share recalculation                                                      */
/* ---------------------------------------------------------------------- */

static int is_counted(const IsRecord *r)
{
    return r->device_id != EMPTY_KEY && r->status == STATUS_ACTIVE;
}

void sync_recalculate_is_shares(void)
{
    FILE *primary  = file_open(g_state.primary_path,  "rb+");
    FILE *overflow = file_open(g_state.overflow_path, "rb+");
    if (!primary || !overflow) {
        if (primary)  fclose(primary);
        if (overflow) fclose(overflow);
        return;
    }

    long primary_blocks  = file_record_count(primary,  sizeof(PrimaryBlock));
    long overflow_blocks = file_record_count(overflow, sizeof(OverflowBlock));
    PrimaryBlock  block;
    OverflowBlock node;

    /* Pass 1: total units sold over all active records. */
    int total_units = 0;
    for (long b = 0; b < primary_blocks; b++) {
        if (!file_read_record(primary, b, &block, sizeof block)) break;
        for (int s = 0; s < PRIMARY_BLOCKING_FACTOR; s++) {
            if (is_counted(&block.records[s])) {
                total_units += block.records[s].units_sold;
            }
        }
    }
    for (long p = 0; p < overflow_blocks; p++) {
        if (!file_read_record(overflow, p, &node, sizeof node)) break;
        if (is_counted(&node.record)) {
            total_units += node.record.units_sold;
        }
    }

    if (total_units <= 0) {
        fclose(primary);
        fclose(overflow);
        return;
    }

    /* Pass 2: rewrite the share of each active record. */
    for (long b = 0; b < primary_blocks; b++) {
        if (!file_read_record(primary, b, &block, sizeof block)) break;
        int changed = 0;
        for (int s = 0; s < PRIMARY_BLOCKING_FACTOR; s++) {
            IsRecord *r = &block.records[s];
            if (is_counted(r)) {
                r->purchase_share = (float)r->units_sold / (float)total_units;
                changed = 1;
            }
        }
        if (changed) {
            (void)file_write_record(primary, b, &block, sizeof block);
        }
    }
    for (long p = 0; p < overflow_blocks; p++) {
        if (!file_read_record(overflow, p, &node, sizeof node)) break;
        if (is_counted(&node.record)) {
            node.record.purchase_share =
                (float)node.record.units_sold / (float)total_units;
            (void)file_write_record(overflow, p, &node, sizeof node);
        }
    }

    fclose(primary);
    fclose(overflow);
    printf("[SHARES] Part 2 shares recalculated (total units sold: %d).\n", total_units);
}

void sync_recalculate_seq_shares(void)
{
    if (!state_has_sequential()) {
        return;
    }
    FILE *f = file_open(g_state.sequential_path, "rb+");
    if (!f) {
        return;
    }

    long block_count = file_record_count(f, sizeof(SeqBlock));
    SeqBlock block;

    /* Pass 1: total units sold over records that are not deleted. */
    int total_units = 0;
    for (long b = 0; b < block_count; b++) {
        if (!file_read_record(f, b, &block, sizeof block)) break;
        for (int s = 0; s < SEQ_BLOCKING_FACTOR; s++) {
            const AggregatedRecord *r = &block.records[s];
            if (r->device_id != EMPTY_KEY && !r->is_deleted) {
                total_units += r->units_sold;
            }
        }
    }

    if (total_units <= 0) {
        fclose(f);
        return;
    }

    /* Pass 2: deleted records get share 0, the others their new share. */
    for (long b = 0; b < block_count; b++) {
        if (!file_read_record(f, b, &block, sizeof block)) break;
        int changed = 0;
        for (int s = 0; s < SEQ_BLOCKING_FACTOR; s++) {
            AggregatedRecord *r = &block.records[s];
            if (r->device_id == EMPTY_KEY) {
                continue;
            }
            r->purchase_share = r->is_deleted
                ? 0.0f
                : (float)r->units_sold / (float)total_units;
            changed = 1;
        }
        if (changed) {
            (void)file_write_record(f, b, &block, sizeof block);
        }
    }

    fclose(f);
    printf("[SHARES] Part 1 shares recalculated (total units sold: %d).\n", total_units);
}

/* ---------------------------------------------------------------------- */
/* Propagation: Part 2 -> Part 1                                            */
/* ---------------------------------------------------------------------- */

void sync_insert_into_sequential(const AggregatedRecord *record)
{
    if (!state_has_sequential()) {
        return;
    }

    static AggregatedRecord all[MAX_RECORDS];
    int count = seq_read_all(g_state.sequential_path, all, MAX_RECORDS);
    if (count < 0) {
        printf("  [SYNC] Error: cannot read '%s'.\n", g_state.sequential_path);
        return;
    }

    int deleted_match = -1;
    for (int i = 0; i < count; i++) {
        if (all[i].device_id != record->device_id) {
            continue;
        }
        if (!all[i].is_deleted) {
            printf("  [SYNC] Error: ID %d already exists in Part 1.\n", record->device_id);
            return;
        }
        deleted_match = i;
        break;
    }

    if (deleted_match >= 0) {
        /* Reuse the logically deleted record with the same key. */
        all[deleted_match] = *record;
        all[deleted_match].is_deleted = 0;
    } else {
        if (count >= MAX_RECORDS) {
            printf("  [SYNC] Error: sequential file is full.\n");
            return;
        }
        /* Keep the file sorted: find the position and shift the tail. */
        int pos = count;
        for (int i = 0; i < count; i++) {
            if (record->device_id < all[i].device_id) {
                pos = i;
                break;
            }
        }
        memmove(&all[pos + 1], &all[pos], (size_t)(count - pos) * sizeof all[0]);
        all[pos] = *record;
        all[pos].is_deleted = 0;
        count++;
    }

    if (seq_write_all(g_state.sequential_path, all, count) < 0) {
        printf("  [SYNC] Error: cannot rewrite '%s'.\n", g_state.sequential_path);
        return;
    }
    printf("  [SYNC] Record (ID=%d) inserted into the sequential file.\n", record->device_id);
}

/* Finds `device_id` in the sequential file. Returns the block or -1. */
static long find_in_sequential(FILE *f, int device_id, SeqBlock *block, int *slot)
{
    long block_count = file_record_count(f, sizeof(SeqBlock));
    for (long b = 0; b < block_count; b++) {
        if (!file_read_record(f, b, block, sizeof *block)) {
            break;
        }
        for (int s = 0; s < SEQ_BLOCKING_FACTOR; s++) {
            if (block->records[s].device_id == device_id) {
                *slot = s;
                return b;
            }
        }
    }
    return -1;
}

void sync_update_sequential(const AggregatedRecord *record)
{
    if (!state_has_sequential()) {
        return;
    }
    FILE *f = file_open(g_state.sequential_path, "rb+");
    if (!f) {
        return;
    }

    SeqBlock block;
    int slot = 0;
    long b = find_in_sequential(f, record->device_id, &block, &slot);
    if (b < 0) {
        printf("  [SYNC] Record (ID=%d) not found in Part 1.\n", record->device_id);
        fclose(f);
        return;
    }

    AggregatedRecord *r = &block.records[slot];
    copy_string(r->name,     NAME_LEN,  record->name);
    copy_string(r->brand,    BRAND_LEN, record->brand);
    copy_string(r->type,     TYPE_LEN,  record->type);
    copy_string(r->in_stock, STOCK_LEN, record->in_stock);
    r->purchase_share = record->purchase_share;
    r->total_revenue  = record->total_revenue;
    r->units_sold     = record->units_sold;

    if (file_write_record(f, b, &block, sizeof block)) {
        printf("  [SYNC] Record (ID=%d) updated in the sequential file (block %ld).\n",
               record->device_id, b);
    }
    fclose(f);
}

void sync_delete_from_sequential(int device_id)
{
    if (!state_has_sequential()) {
        return;
    }
    FILE *f = file_open(g_state.sequential_path, "rb+");
    if (!f) {
        return;
    }

    SeqBlock block;
    int slot = 0;
    long b = find_in_sequential(f, device_id, &block, &slot);
    int found = 0;
    if (b >= 0) {
        block.records[slot].is_deleted = 1;
        found = file_write_record(f, b, &block, sizeof block);
    }
    fclose(f);

    if (found) {
        printf("  [SYNC] Record (ID=%d) logically deleted in the sequential file.\n", device_id);
        sync_recalculate_seq_shares();
    } else {
        printf("  [SYNC] Record (ID=%d) not found in Part 1.\n", device_id);
    }
}
