/*
 * sequential_file.c - Part 1: blocked sequential file (f = 4).
 *
 * Builds the file from two text inputs (devices and purchases). It joins
 * them on device_id, aggregates units sold, revenue and purchase share,
 * sorts the result by key and writes it block by block.
 */
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "app_state.h"
#include "file_utils.h"
#include "input.h"
#include "sequential_file.h"
#include "str_utils.h"

/* ---------------------------------------------------------------------- */
/* Loading the text inputs                                                 */
/* ---------------------------------------------------------------------- */

static int load_devices(const char *path, Device *devices, int max)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        return -1;
    }

    int count = 0;
    while (count < max) {
        Device *d = &devices[count];
        memset(d, 0, sizeof *d);
        if (fscanf(f, "%d %30s %20s %15s %d %15s %f %3s",
                   &d->id, d->name, d->brand, d->type, &d->weight,
                   d->country, &d->price, d->in_stock) != 8) {
            break;
        }
        if (d->id <= EMPTY_KEY) {
            printf("  Warning: skipping device with invalid ID %d.\n", d->id);
            continue;
        }
        to_upper(d->in_stock);
        if (!is_valid_stock_flag(d->in_stock)) {
            printf("  Warning: device %d has stock flag '%s', treated as %s.\n",
                   d->id, d->in_stock, IN_STOCK_NO);
            copy_string(d->in_stock, STOCK_LEN, IN_STOCK_NO);
        }
        count++;
    }
    fclose(f);
    return count;
}

static int load_purchases(const char *path, Purchase *purchases, int max)
{
    FILE *f = fopen(path, "r");
    if (!f) {
        return -1;
    }

    int count = 0;
    while (count < max) {
        Purchase *p = &purchases[count];
        memset(p, 0, sizeof *p);
        if (fscanf(f, "%d %d %16s %25s %d",
                   &p->id, &p->device_id, p->datetime,
                   p->customer, &p->quantity) != 5) {
            break;
        }
        count++;
    }
    fclose(f);
    return count;
}

/* ---------------------------------------------------------------------- */
/* Aggregation                                                              */
/* ---------------------------------------------------------------------- */

static void aggregate(const Device *devices, int device_count,
                      const Purchase *purchases, int purchase_count,
                      AggregatedRecord *out)
{
    int total_units = 0;

    for (int i = 0; i < device_count; i++) {
        AggregatedRecord *r = &out[i];
        memset(r, 0, sizeof *r);
        r->device_id = devices[i].id;
        copy_string(r->name,     NAME_LEN,  devices[i].name);
        copy_string(r->brand,    BRAND_LEN, devices[i].brand);
        copy_string(r->type,     TYPE_LEN,  devices[i].type);
        copy_string(r->in_stock, STOCK_LEN, devices[i].in_stock);
        r->is_deleted = 0;

        int   units   = 0;
        float revenue = 0.0f;
        for (int j = 0; j < purchase_count; j++) {
            if (purchases[j].device_id == devices[i].id) {
                units   += purchases[j].quantity;
                revenue += purchases[j].quantity * devices[i].price;
            }
        }
        r->units_sold    = units;
        r->total_revenue = revenue;
        total_units     += units;
    }

    for (int i = 0; i < device_count; i++) {
        out[i].purchase_share = (total_units > 0)
            ? (float)out[i].units_sold / (float)total_units
            : 0.0f;
    }
}

static int compare_by_key(const void *a, const void *b)
{
    const AggregatedRecord *x = a;
    const AggregatedRecord *y = b;
    return (x->device_id > y->device_id) - (x->device_id < y->device_id);
}

/* ---------------------------------------------------------------------- */
/* Public API                                                               */
/* ---------------------------------------------------------------------- */

FILE *seq_open_active(const char *mode)
{
    if (!state_has_sequential()) {
        printf("Error: no active sequential file. Build or select one first.\n");
        return NULL;
    }
    return file_open(g_state.sequential_path, mode);
}

void seq_select_active(void)
{
    char path[PATH_LEN];
    if (!read_nonempty("Existing binary file name: ", path, sizeof path)) {
        return;
    }
    FILE *f = fopen(path, "rb");
    if (!f) {
        printf("Error: file '%s' does not exist.\n", path);
        return;
    }
    fclose(f);
    copy_string(g_state.sequential_path, PATH_LEN, path);
    printf("File '%s' is now the active sequential file.\n", path);
}

void seq_build_from_text(void)
{
    char devices_path[PATH_LEN];
    char purchases_path[PATH_LEN];
    char output_path[PATH_LEN];

    if (!read_nonempty("Devices input file (e.g. data/devices.txt): ",
                       devices_path, sizeof devices_path) ||
        !read_nonempty("Purchases input file (e.g. data/purchases.txt): ",
                       purchases_path, sizeof purchases_path) ||
        !read_nonempty("Output binary file (e.g. aggregated.bin): ",
                       output_path, sizeof output_path)) {
        return;
    }

    static Device           devices[MAX_RECORDS];
    static Purchase         purchases[MAX_PURCHASES];
    static AggregatedRecord records[MAX_RECORDS];

    int device_count = load_devices(devices_path, devices, MAX_RECORDS);
    if (device_count < 0) {
        printf("Error: cannot open '%s'.\n", devices_path);
        return;
    }
    int purchase_count = load_purchases(purchases_path, purchases, MAX_PURCHASES);
    if (purchase_count < 0) {
        printf("Error: cannot open '%s'.\n", purchases_path);
        return;
    }
    printf("Loaded %d devices.\n", device_count);
    printf("Loaded %d purchases.\n", purchase_count);

    if (device_count == 0) {
        printf("Error: no devices to store.\n");
        return;
    }

    aggregate(devices, device_count, purchases, purchase_count, records);
    qsort(records, (size_t)device_count, sizeof records[0], compare_by_key);

    for (int i = 1; i < device_count; i++) {
        if (records[i].device_id == records[i - 1].device_id) {
            printf("Error: duplicate device ID %d in input.\n", records[i].device_id);
            return;
        }
    }

    int blocks = seq_write_all(output_path, records, device_count);
    if (blocks < 0) {
        printf("Error: cannot create '%s'.\n", output_path);
        return;
    }

    copy_string(g_state.sequential_path, PATH_LEN, output_path);
    printf("Sequential file '%s' created and set as active.\n", output_path);
    printf("Blocks written: %d (blocking factor f = %d)\n", blocks, SEQ_BLOCKING_FACTOR);
}

int seq_read_all(const char *path, AggregatedRecord *out, int max)
{
    FILE *f = fopen(path, "rb");
    if (!f) {
        return -1;
    }

    SeqBlock block;
    int count = 0;
    while (fread(&block, sizeof block, 1, f) == 1) {
        for (int s = 0; s < SEQ_BLOCKING_FACTOR; s++) {
            if (block.records[s].device_id != EMPTY_KEY && count < max) {
                out[count++] = block.records[s];
            }
        }
    }
    fclose(f);
    return count;
}

int seq_write_all(const char *path, const AggregatedRecord *records, int count)
{
    FILE *f = fopen(path, "wb");
    if (!f) {
        return -1;
    }

    int block_count = (count + SEQ_BLOCKING_FACTOR - 1) / SEQ_BLOCKING_FACTOR;
    for (int b = 0; b < block_count; b++) {
        SeqBlock block;
        memset(&block, 0, sizeof block);
        for (int s = 0; s < SEQ_BLOCKING_FACTOR; s++) {
            int i = b * SEQ_BLOCKING_FACTOR + s;
            if (i < count) {
                block.records[s] = records[i];
            }
        }
        if (fwrite(&block, sizeof block, 1, f) != 1) {
            fclose(f);
            return -1;
        }
    }
    fclose(f);
    return block_count;
}

void seq_print_contents(void)
{
    FILE *f = seq_open_active("rb");
    if (!f) {
        return;
    }

    printf("\n=== SEQUENTIAL FILE: %s ===\n", g_state.sequential_path);
    printf("%-5s %-5s %-6s %-20s %-12s %-12s %-6s %-8s %-10s %-6s %-7s\n",
           "Block", "Slot", "ID", "Name", "Brand", "Type",
           "Stock", "Share", "Revenue", "Units", "Deleted");
    printf("------------------------------------------------------------------"
           "--------------------------------------\n");

    SeqBlock block;
    int b = 0;
    while (fread(&block, sizeof block, 1, f) == 1) {
        for (int s = 0; s < SEQ_BLOCKING_FACTOR; s++) {
            const AggregatedRecord *r = &block.records[s];
            if (r->device_id == EMPTY_KEY) {
                printf("B%-4d S%-4d *\n", b, s);
            } else {
                printf("B%-4d S%-4d %-6d %-20s %-12s %-12s %-6s %-8.4f %-10.2f %-6d %-7s\n",
                       b, s, r->device_id, r->name, r->brand, r->type,
                       r->in_stock, r->purchase_share, r->total_revenue,
                       r->units_sold, r->is_deleted ? "YES" : "NO");
            }
        }
        b++;
    }
    fclose(f);
}
