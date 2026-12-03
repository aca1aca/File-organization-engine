/*
 * reports.c - Analytical reports over Part 1 and Part 2.
 */
#include <stdio.h>
#include <string.h>

#include "app_state.h"
#include "file_utils.h"
#include "reports.h"
#include "sequential_file.h"
#include "str_utils.h"

static int is_live(const AggregatedRecord *r)
{
    return r->device_id != EMPTY_KEY && !r->is_deleted;
}

/* ---------------------------------------------------------------------- */
/* Part 1: in-stock devices above the average revenue per unit            */
/* ---------------------------------------------------------------------- */

void report_above_average(void)
{
    FILE *f = seq_open_active("rb");
    if (!f) {
        return;
    }

    printf("\n=== IN-STOCK DEVICES ABOVE AVERAGE REVENUE PER UNIT ===\n");

    /* Pass 1: global average revenue per unit sold. */
    SeqBlock block;
    float total_revenue = 0.0f;
    int   total_units   = 0;
    while (fread(&block, sizeof block, 1, f) == 1) {
        for (int s = 0; s < SEQ_BLOCKING_FACTOR; s++) {
            const AggregatedRecord *r = &block.records[s];
            if (is_live(r)) {
                total_revenue += r->total_revenue;
                total_units   += r->units_sold;
            }
        }
    }
    float global_avg = (total_units > 0) ? total_revenue / total_units : 0.0f;
    printf("Global average revenue per unit sold: %.2f\n\n", global_avg);

    /* Pass 2: in-stock devices with a higher average. */
    rewind(f);
    int matches = 0;
    for (int b = 0; fread(&block, sizeof block, 1, f) == 1; b++) {
        for (int s = 0; s < SEQ_BLOCKING_FACTOR; s++) {
            const AggregatedRecord *r = &block.records[s];
            if (!is_live(r) || strcmp(r->in_stock, IN_STOCK_YES) != 0) {
                continue;
            }
            float avg = (r->units_sold > 0) ? r->total_revenue / r->units_sold : 0.0f;
            if (avg > global_avg) {
                printf("Block B%d, Slot S%d: %s (ID: %d)\n", b, s, r->name, r->device_id);
                printf("  Units sold          : %d\n", r->units_sold);
                printf("  Total revenue       : %.2f\n", r->total_revenue);
                printf("  Avg revenue per unit: %.2f\n\n", avg);
                matches++;
            }
        }
    }
    if (matches == 0) {
        printf("No device is above the average.\n");
    }
    fclose(f);
}

/* ---------------------------------------------------------------------- */
/* Part 1: report by device type -> unblocked file (f = 1)                */
/* ---------------------------------------------------------------------- */

static int find_or_add_type(TypeReport *types, int *count, const char *type)
{
    for (int i = 0; i < *count; i++) {
        if (strcmp(types[i].type, type) == 0) {
            return i;
        }
    }
    if (*count >= MAX_TYPES) {
        return -1;
    }
    TypeReport *t = &types[(*count)++];
    memset(t, 0, sizeof *t);
    copy_string(t->type, TYPE_LEN, type);
    return *count - 1;
}

void report_by_type(void)
{
    FILE *f = seq_open_active("rb");
    if (!f) {
        return;
    }

    TypeReport types[MAX_TYPES];
    int type_count = 0;
    SeqBlock block;

    while (fread(&block, sizeof block, 1, f) == 1) {
        for (int s = 0; s < SEQ_BLOCKING_FACTOR; s++) {
            const AggregatedRecord *r = &block.records[s];
            if (!is_live(r)) {
                continue;
            }
            int i = find_or_add_type(types, &type_count, r->type);
            if (i < 0) {
                continue;
            }
            types[i].avg_revenue    += r->total_revenue;   /* sum for now */
            types[i].total_quantity += r->units_sold;
        }
    }
    fclose(f);

    for (int i = 0; i < type_count; i++) {
        if (types[i].total_quantity > 0) {
            types[i].avg_revenue /= (float)types[i].total_quantity;
        }
    }

    FILE *out = file_open(TYPE_REPORT_PATH, "wb");
    if (!out) {
        return;
    }
    if (type_count > 0 &&
        fwrite(types, sizeof types[0], (size_t)type_count, out) != (size_t)type_count) {
        printf("Error: cannot write '%s'.\n", TYPE_REPORT_PATH);
    }
    fclose(out);

    printf("\n=== REPORT BY DEVICE TYPE ===\n");
    printf("%-15s | %-22s | %-14s\n", "Type", "Avg revenue per unit", "Total quantity");
    printf("-------------------------------------------------------------\n");
    for (int i = 0; i < type_count; i++) {
        printf("%-15s | %-22.2f | %-14d\n",
               types[i].type, types[i].avg_revenue, types[i].total_quantity);
    }
    printf("\nReport saved to: %s (unblocked, f = 1)\n", TYPE_REPORT_PATH);
}

/* ---------------------------------------------------------------------- */
/* Part 2: ordered processing by device type                               */
/* ---------------------------------------------------------------------- */

typedef struct {
    char  type[TYPE_LEN];
    int   in_stock;
    int   out_of_stock;
    float revenue;
    int   units;
} TypeStats;

static void accumulate(TypeStats *stats, int *count, const IsRecord *r)
{
    if (r->device_id == EMPTY_KEY || r->status != STATUS_ACTIVE) {
        return;
    }
    int idx = -1;
    for (int i = 0; i < *count; i++) {
        if (strcmp(stats[i].type, r->type) == 0) {
            idx = i;
            break;
        }
    }
    if (idx == -1) {
        if (*count >= MAX_TYPES) {
            return;
        }
        idx = (*count)++;
        memset(&stats[idx], 0, sizeof stats[idx]);
        copy_string(stats[idx].type, TYPE_LEN, r->type);
    }
    if (strcmp(r->in_stock, IN_STOCK_YES) == 0) {
        stats[idx].in_stock++;
    } else {
        stats[idx].out_of_stock++;
    }
    stats[idx].revenue += r->total_revenue;
    stats[idx].units   += r->units_sold;
}

void report_is_by_type(void)
{
    if (!g_state.is_active) {
        printf("Error: no active index-sequential file. Build or select one first.\n");
        return;
    }
    FILE *primary  = file_open(g_state.primary_path,  "rb");
    FILE *overflow = file_open(g_state.overflow_path, "rb");
    if (!primary || !overflow) {
        if (primary)  fclose(primary);
        if (overflow) fclose(overflow);
        return;
    }

    TypeStats stats[MAX_TYPES];
    int count = 0;

    /* Key order: each primary block, then that block's sorted chain. */
    PrimaryBlock block;
    while (fread(&block, sizeof block, 1, primary) == 1) {
        for (int s = 0; s < PRIMARY_BLOCKING_FACTOR; s++) {
            accumulate(stats, &count, &block.records[s]);
        }
        for (int pos = block.overflow_head; pos != NO_LINK; ) {
            OverflowBlock node;
            if (!file_read_record(overflow, pos, &node, sizeof node)) {
                break;
            }
            accumulate(stats, &count, &node.record);
            pos = node.record.next_overflow;
        }
    }
    fclose(primary);
    fclose(overflow);

    printf("\n=== ORDERED PROCESSING BY TYPE ===\n");
    printf("%-15s | %-8s | %-12s | %-13s | %-10s\n",
           "Type", "In stock", "Out of stock", "Total revenue", "Units sold");
    printf("-----------------------------------------------------------------------\n");
    for (int i = 0; i < count; i++) {
        printf("%-15s | %-8d | %-12d | %-13.2f | %-10d\n",
               stats[i].type, stats[i].in_stock, stats[i].out_of_stock,
               stats[i].revenue, stats[i].units);
    }
}
