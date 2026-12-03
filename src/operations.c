/*
 * operations.c - Interactive Part 2 operations (insert / modify / delete).
 *
 * Every operation follows the same pipeline:
 *   index-sequential file -> recalculate shares -> log -> propagate to Part 1
 */
#include <stdio.h>
#include <string.h>

#include "app_state.h"
#include "index_sequential.h"
#include "input.h"
#include "log.h"
#include "operations.h"
#include "sync.h"

static int require_active(void)
{
    if (!g_state.is_active) {
        printf("Error: no active index-sequential file. Build or select one first.\n");
        return 0;
    }
    return 1;
}

static void print_record(const IsRecord *r)
{
    printf("  Name: %s | Brand: %s | Type: %s | In stock: %s\n",
           r->name, r->brand, r->type, r->in_stock);
    printf("  Units sold: %d | Revenue: %.2f | Share: %.4f\n",
           r->units_sold, r->total_revenue, r->purchase_share);
}

void op_insert_record(void)
{
    if (!require_active()) {
        return;
    }

    IsRecord r;
    memset(&r, 0, sizeof r);
    printf("\n=== INSERT NEW RECORD ===\n");

    if (!read_int_min("Device ID: ", &r.device_id, EMPTY_KEY + 1) ||
        !read_nonempty("Name: ", r.name, sizeof r.name) ||
        !read_nonempty("Brand: ", r.brand, sizeof r.brand) ||
        !read_nonempty("Type: ", r.type, sizeof r.type) ||
        !read_stock_flag("In stock (YES/NO): ", r.in_stock, sizeof r.in_stock) ||
        !read_float_min("Total revenue: ", &r.total_revenue, 0.0f) ||
        !read_int_min("Units sold: ", &r.units_sold, 0)) {
        printf("Insert cancelled.\n");
        return;
    }
    r.purchase_share = 0.0f;
    r.status = STATUS_ACTIVE;
    r.next_overflow = NO_LINK;

    if (!is_insert_record(r)) {
        return;
    }
    sync_recalculate_is_shares();
    log_append(r.device_id, LOG_OP_INSERT);
    printf("Record (ID=%d) inserted.\n", r.device_id);

    if (state_has_sequential()) {
        AggregatedRecord a;
        is_to_aggregated(&r, &a);
        sync_insert_into_sequential(&a);
        sync_recalculate_seq_shares();
    }
}

void op_modify_record(void)
{
    if (!require_active()) {
        return;
    }

    int key;
    printf("\n=== MODIFY RECORD ===\n");
    if (!read_int("Device ID to modify: ", &key)) {
        return;
    }

    RecordAddress addr = is_find_record(key);
    IsRecord r;
    if (addr.zone == ZONE_NONE || !is_read_record(addr, &r)) {
        printf("Record with ID %d not found.\n", key);
        return;
    }

    printf("\nCurrent values:\n");
    print_record(&r);
    printf("\nNew values (press Enter to keep the current value):\n");

    if (!edit_string("Name", r.name, sizeof r.name) ||
        !edit_string("Brand", r.brand, sizeof r.brand) ||
        !edit_string("Type", r.type, sizeof r.type) ||
        !edit_stock_flag("In stock", r.in_stock, sizeof r.in_stock) ||
        !edit_int_min("Units sold", &r.units_sold, 0) ||
        !edit_float_min("Total revenue", &r.total_revenue, 0.0f)) {
        printf("Modification cancelled.\n");
        return;
    }

    if (!is_write_record(addr, &r)) {
        printf("Error: cannot write the record.\n");
        return;
    }
    printf("Record (ID=%d) modified.\n", key);

    sync_recalculate_is_shares();
    log_append(key, LOG_OP_UPDATE);

    if (state_has_sequential()) {
        IsRecord updated;
        if (is_read_record(addr, &updated)) {
            r = updated;    /* includes the recalculated share */
        }
        AggregatedRecord a;
        is_to_aggregated(&r, &a);
        sync_update_sequential(&a);
        sync_recalculate_seq_shares();
    }
}

void op_delete_record(void)
{
    if (!require_active()) {
        return;
    }

    int key;
    printf("\n=== LOGICAL DELETE ===\n");
    if (!read_int("Device ID to delete: ", &key)) {
        return;
    }

    RecordAddress addr = is_find_record(key);
    IsRecord r;
    if (addr.zone == ZONE_NONE || !is_read_record(addr, &r)) {
        printf("Record with ID %d not found.\n", key);
        return;
    }

    r.status = STATUS_DELETED;
    if (!is_write_record(addr, &r)) {
        printf("Error: cannot write the record.\n");
        return;
    }
    printf("Record (ID=%d) logically deleted.\n", key);

    sync_recalculate_is_shares();
    sync_delete_from_sequential(key);
}
