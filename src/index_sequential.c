/*
 * index_sequential.c - Part 2: index-sequential file.
 *
 *   index zone     <base>_index.bin     IndexNode (tree of order n = 2)
 *   primary zone   <base>_primary.bin   PrimaryBlock x 2 (f = 4)
 *   overflow zone  <base>_overflow.bin  OverflowBlock (f = 1), sorted chains
 *
 * The first 8 records of the sequential file fill the primary zone. Every
 * other record is larger than the minimum key of the last block, so it is
 * linked into that block's sorted overflow chain.
 */
#include <limits.h>
#include <stdio.h>
#include <string.h>

#include "app_state.h"
#include "file_utils.h"
#include "index_sequential.h"
#include "input.h"
#include "overflow_zone.h"
#include "sequential_file.h"
#include "str_utils.h"

#define PRIMARY_CAPACITY (PRIMARY_BLOCK_COUNT * PRIMARY_BLOCKING_FACTOR)

/* ---------------------------------------------------------------------- */
/* Helpers                                                                  */
/* ---------------------------------------------------------------------- */

static void close_all(FILE *a, FILE *b, FILE *c)
{
    if (a) fclose(a);
    if (b) fclose(b);
    if (c) fclose(c);
}

static int require_active(void)
{
    if (!g_state.is_active) {
        printf("Error: no active index-sequential file. Build or select one first.\n");
        return 0;
    }
    return 1;
}

static const char *zone_name(Zone zone)
{
    return zone == ZONE_PRIMARY ? "primary" : "overflow";
}

/* ---------------------------------------------------------------------- */
/* Build / select                                                           */
/* ---------------------------------------------------------------------- */

void is_build_from_sequential(void)
{
    if (!state_has_sequential()) {
        printf("Error: no active sequential file. Build one in Part 1 first.\n");
        return;
    }

    static AggregatedRecord records[MAX_RECORDS];
    int count = seq_read_all(g_state.sequential_path, records, MAX_RECORDS);
    if (count < 0) {
        printf("Error: cannot read '%s'.\n", g_state.sequential_path);
        return;
    }
    if (count < PRIMARY_CAPACITY) {
        printf("Error: at least %d records are needed to fill the primary zone "
               "(found %d).\n", PRIMARY_CAPACITY, count);
        return;
    }

    printf("\n=== BUILDING INDEX-SEQUENTIAL FILE ===\n");
    printf("Source sequential file: %s (%d records)\n\n", g_state.sequential_path, count);

    char base[BASE_NAME_LEN];
    if (!read_nonempty("Base name for the index-sequential file (e.g. store): ",
                       base, sizeof base)) {
        return;
    }
    state_set_is_paths(base);
    printf("Files: %s, %s, %s\n\n",
           g_state.index_path, g_state.primary_path, g_state.overflow_path);

    FILE *primary  = fopen(g_state.primary_path,  "wb+");
    FILE *index    = fopen(g_state.index_path,    "wb");
    FILE *overflow = fopen(g_state.overflow_path, "wb+");
    if (!primary || !index || !overflow) {
        printf("Error: cannot create the index-sequential files.\n");
        close_all(primary, index, overflow);
        return;
    }

    /* Step 1: primary zone - records 0..7 into 2 blocks of 4. */
    printf("Primary zone (%d blocks):\n", PRIMARY_BLOCK_COUNT);
    PrimaryBlock blocks[PRIMARY_BLOCK_COUNT];
    for (int b = 0; b < PRIMARY_BLOCK_COUNT; b++) {
        memset(&blocks[b], 0, sizeof blocks[b]);
        blocks[b].overflow_head = NO_LINK;
        for (int s = 0; s < PRIMARY_BLOCKING_FACTOR; s++) {
            const AggregatedRecord *src = &records[b * PRIMARY_BLOCKING_FACTOR + s];
            aggregated_to_is(src, &blocks[b].records[s]);
            printf("  Block %d, S%d: ID=%d (%s)\n", b, s, src->device_id, src->name);
        }
        if (!file_write_record(primary, b, &blocks[b], sizeof blocks[b])) {
            printf("Error: cannot write the primary zone.\n");
            close_all(primary, index, overflow);
            return;
        }
    }

    /* Step 2: index zone - one node describing both primary blocks. */
    IndexNode node = {
        .key0        = INT_MIN,
        .address0    = 0,
        .key1        = blocks[1].records[0].device_id,
        .address1    = 1,
        .left_child  = NO_LINK,
        .right_child = NO_LINK,
    };
    if (!file_write_record(index, 0, &node, sizeof node)) {
        printf("Error: cannot write the index zone.\n");
        close_all(primary, index, overflow);
        return;
    }
    fclose(index);
    printf("\nIndex zone (1 node): [B0: key=INT_MIN, addr=0] | [B1: key=%d, addr=1]\n",
           node.key1);

    /* Step 3: overflow zone - remaining records into the last block's chain. */
    int last_block = PRIMARY_BLOCK_COUNT - 1;
    int overflow_count = 0;
    printf("\nOverflow zone (chain of block %d):\n", last_block);
    for (int i = PRIMARY_CAPACITY; i < count; i++) {
        IsRecord rec;
        aggregated_to_is(&records[i], &rec);
        if (!overflow_insert_sorted(primary, overflow, last_block, &blocks[last_block], rec)) {
            printf("Error: cannot write the overflow zone.\n");
            close_all(primary, NULL, overflow);
            return;
        }
        overflow_count++;
    }
    close_all(primary, NULL, overflow);

    printf("\nIndex-sequential file built successfully:\n");
    printf("  - Primary zone : %d blocks (%d records)\n", PRIMARY_BLOCK_COUNT, PRIMARY_CAPACITY);
    printf("  - Index zone   : 1 node\n");
    printf("  - Overflow zone: %d records\n", overflow_count);

    g_state.is_active = 1;
    printf("\nThe index-sequential file is now active.\n");
}

void is_select_active(void)
{
    char base[BASE_NAME_LEN];
    if (!read_nonempty("Base name of the index-sequential file (e.g. store): ",
                       base, sizeof base)) {
        return;
    }

    AppState previous = g_state;
    state_set_is_paths(base);

    FILE *p = fopen(g_state.primary_path,  "rb");
    FILE *i = fopen(g_state.index_path,    "rb");
    FILE *o = fopen(g_state.overflow_path, "rb");
    int ok = p && i && o;
    close_all(p, i, o);

    if (!ok) {
        g_state = previous;
        printf("Error: files for '%s' do not exist.\n", base);
        return;
    }
    g_state.is_active = 1;
    printf("Active files: %s, %s, %s\n",
           g_state.index_path, g_state.primary_path, g_state.overflow_path);
}

/* ---------------------------------------------------------------------- */
/* Search                                                                   */
/* ---------------------------------------------------------------------- */

int is_find_block(int key, FILE *index_file)
{
    IndexNode node;
    if (!file_read_record(index_file, 0, &node, sizeof node)) {
        return 0;
    }
    /* Largest index key <= searched key. key0 = INT_MIN catches the rest. */
    return (key >= node.key1) ? node.address1 : node.address0;
}

RecordAddress is_find_record(int key)
{
    RecordAddress addr = { ZONE_NONE, NO_LINK, NO_LINK };
    if (!require_active()) {
        return addr;
    }

    FILE *index    = fopen(g_state.index_path,    "rb");
    FILE *primary  = fopen(g_state.primary_path,  "rb");
    FILE *overflow = fopen(g_state.overflow_path, "rb");
    if (!index || !primary || !overflow) {
        close_all(index, primary, overflow);
        return addr;
    }

    int block_index = is_find_block(key, index);
    PrimaryBlock block;
    if (file_read_record(primary, block_index, &block, sizeof block)) {
        /* 1) primary block */
        for (int s = 0; s < PRIMARY_BLOCKING_FACTOR; s++) {
            const IsRecord *r = &block.records[s];
            if (r->device_id == key && r->status == STATUS_ACTIVE) {
                addr.zone = ZONE_PRIMARY;
                addr.block = block_index;
                addr.slot = s;
                close_all(index, primary, overflow);
                return addr;
            }
        }
        /* 2) this block's overflow chain */
        int pos = block.overflow_head;
        while (pos != NO_LINK) {
            OverflowBlock node;
            if (!file_read_record(overflow, pos, &node, sizeof node)) {
                break;
            }
            if (node.record.device_id == key && node.record.status == STATUS_ACTIVE) {
                addr.zone = ZONE_OVERFLOW;
                addr.block = pos;
                addr.slot = 0;
                break;
            }
            pos = node.record.next_overflow;
        }
    }

    close_all(index, primary, overflow);
    return addr;
}

/* ---------------------------------------------------------------------- */
/* Record access by address                                                 */
/* ---------------------------------------------------------------------- */

int is_read_record(RecordAddress addr, IsRecord *out)
{
    int ok = 0;
    if (addr.zone == ZONE_PRIMARY) {
        FILE *f = file_open(g_state.primary_path, "rb");
        PrimaryBlock block;
        if (f && file_read_record(f, addr.block, &block, sizeof block)) {
            *out = block.records[addr.slot];
            ok = 1;
        }
        if (f) fclose(f);
    } else if (addr.zone == ZONE_OVERFLOW) {
        FILE *f = file_open(g_state.overflow_path, "rb");
        OverflowBlock node;
        if (f && file_read_record(f, addr.block, &node, sizeof node)) {
            *out = node.record;
            ok = 1;
        }
        if (f) fclose(f);
    }
    return ok;
}

int is_write_record(RecordAddress addr, const IsRecord *record)
{
    int ok = 0;
    if (addr.zone == ZONE_PRIMARY) {
        FILE *f = file_open(g_state.primary_path, "rb+");
        PrimaryBlock block;
        if (f && file_read_record(f, addr.block, &block, sizeof block)) {
            block.records[addr.slot] = *record;
            ok = file_write_record(f, addr.block, &block, sizeof block);
        }
        if (f) fclose(f);
    } else if (addr.zone == ZONE_OVERFLOW) {
        FILE *f = file_open(g_state.overflow_path, "rb+");
        OverflowBlock node;
        if (f && file_read_record(f, addr.block, &node, sizeof node)) {
            node.record = *record;
            ok = file_write_record(f, addr.block, &node, sizeof node);
        }
        if (f) fclose(f);
    }
    if (ok) {
        printf("  Record (ID=%d) written to the %s zone.\n",
               record->device_id, zone_name(addr.zone));
    }
    return ok;
}

/* ---------------------------------------------------------------------- */
/* Ordered insert                                                           */
/* ---------------------------------------------------------------------- */

/*
 * 1. Pick the primary block through the index.
 * 2. Same key already present? Overwrite it if it is logically deleted,
 *    otherwise reject the duplicate.
 * 3. Find the first slot whose key is larger than the new key:
 *    - none: the record goes into the block's sorted overflow chain;
 *    - slot i: shift slots i.. right, put the record at slot i and push the
 *      last record of the block into the overflow chain.
 * 4. A new minimum key of block 1 is written back into the index.
 */
int is_insert_record(IsRecord record)
{
    if (!require_active()) {
        return 0;
    }

    FILE *index = file_open(g_state.index_path, "rb");
    if (!index) {
        return 0;
    }
    IndexNode node;
    int have_node = file_read_record(index, 0, &node, sizeof node);
    fclose(index);
    if (!have_node) {
        printf("Error: index zone is empty.\n");
        return 0;
    }

    FILE *primary  = file_open(g_state.primary_path,  "rb+");
    FILE *overflow = file_open(g_state.overflow_path, "rb+");
    if (!primary || !overflow) {
        close_all(primary, overflow, NULL);
        return 0;
    }

    int block_index = (record.device_id >= node.key1) ? node.address1 : node.address0;
    PrimaryBlock block;
    if (!file_read_record(primary, block_index, &block, sizeof block)) {
        printf("Error: cannot read primary block %d.\n", block_index);
        close_all(primary, overflow, NULL);
        return 0;
    }

    /* --- duplicates in the primary block --------------------------------- */
    for (int s = 0; s < PRIMARY_BLOCKING_FACTOR; s++) {
        if (block.records[s].device_id != record.device_id) {
            continue;
        }
        int ok = 0;
        if (block.records[s].status == STATUS_DELETED) {
            block.records[s] = record;
            ok = file_write_record(primary, block_index, &block, sizeof block);
            if (ok) {
                printf("  Record (ID=%d) overwrote a deleted record in the primary zone.\n",
                       record.device_id);
            }
        } else {
            printf("  Error: a record with ID %d already exists.\n", record.device_id);
        }
        close_all(primary, overflow, NULL);
        return ok;
    }

    /* --- duplicates in the overflow chain -------------------------------- */
    for (int pos = block.overflow_head; pos != NO_LINK; ) {
        OverflowBlock ov;
        if (!file_read_record(overflow, pos, &ov, sizeof ov)) {
            break;
        }
        if (ov.record.device_id == record.device_id) {
            int ok = 0;
            if (ov.record.status == STATUS_DELETED) {
                int next = ov.record.next_overflow;
                ov.record = record;
                ov.record.next_overflow = next;
                ok = file_write_record(overflow, pos, &ov, sizeof ov);
                if (ok) {
                    printf("  Record (ID=%d) overwrote a deleted record in the overflow zone.\n",
                           record.device_id);
                }
            } else {
                printf("  Error: a record with ID %d already exists.\n", record.device_id);
            }
            close_all(primary, overflow, NULL);
            return ok;
        }
        pos = ov.record.next_overflow;
    }

    /* --- ordered insert --------------------------------------------------- */
    int insert_at = -1;
    for (int s = 0; s < PRIMARY_BLOCKING_FACTOR; s++) {
        if (record.device_id < block.records[s].device_id) {
            insert_at = s;
            break;
        }
    }

    int ok;
    if (insert_at == -1) {
        printf("  Record (ID=%d) is larger than every key in block %d -> overflow.\n",
               record.device_id, block_index);
        ok = overflow_insert_sorted(primary, overflow, block_index, &block, record);
    } else {
        IsRecord displaced = block.records[PRIMARY_BLOCKING_FACTOR - 1];
        for (int s = PRIMARY_BLOCKING_FACTOR - 1; s > insert_at; s--) {
            block.records[s] = block.records[s - 1];
        }
        block.records[insert_at] = record;

        ok = file_write_record(primary, block_index, &block, sizeof block);
        if (ok) {
            printf("  Record (ID=%d) inserted into primary block %d, slot %d.\n",
                   record.device_id, block_index, insert_at);
            printf("  Record (ID=%d) displaced -> moved into the overflow chain of block %d.\n",
                   displaced.device_id, block_index);
            ok = overflow_insert_sorted(primary, overflow, block_index, &block, displaced);
        }

        if (ok && block_index == node.address1 && insert_at == 0) {
            FILE *index_rw = file_open(g_state.index_path, "rb+");
            if (index_rw) {
                node.key1 = record.device_id;
                if (file_write_record(index_rw, 0, &node, sizeof node)) {
                    printf("  [INDEX] Minimum key of block 1 updated to %d.\n", node.key1);
                }
                fclose(index_rw);
            }
        }
    }

    close_all(primary, overflow, NULL);
    return ok;
}

/* ---------------------------------------------------------------------- */
/* Display                                                                  */
/* ---------------------------------------------------------------------- */

void is_print_contents(void)
{
    if (!require_active()) {
        return;
    }
    FILE *primary  = fopen(g_state.primary_path,  "rb");
    FILE *index    = fopen(g_state.index_path,    "rb");
    FILE *overflow = fopen(g_state.overflow_path, "rb");
    if (!primary || !index || !overflow) {
        printf("Error: not all index-sequential files are available.\n");
        close_all(primary, index, overflow);
        return;
    }

    printf("\n=== INDEX ZONE ===\n");
    printf("%-5s %-12s %-6s %-12s %-6s %-6s %-6s\n",
           "Node", "Key0", "Addr0", "Key1", "Addr1", "Left", "Right");
    printf("-------------------------------------------------------------\n");
    IndexNode node;
    for (int n = 0; fread(&node, sizeof node, 1, index) == 1; n++) {
        printf("I%-4d %-12d %-6d %-12d %-6d %-6d %-6d\n", n,
               node.key0, node.address0, node.key1, node.address1,
               node.left_child, node.right_child);
    }

    printf("\n=== PRIMARY ZONE ===\n");
    printf("%-5s %-5s %-6s %-20s %-12s %-12s %-6s %-8s %-10s %-6s %-6s %-8s\n",
           "Block", "Slot", "ID", "Name", "Brand", "Type", "Stock",
           "Share", "Revenue", "Units", "Status", "OvfHead");
    printf("------------------------------------------------------------------"
           "------------------------------------------------\n");
    PrimaryBlock block;
    for (int b = 0; fread(&block, sizeof block, 1, primary) == 1; b++) {
        for (int s = 0; s < PRIMARY_BLOCKING_FACTOR; s++) {
            const IsRecord *r = &block.records[s];
            char head[16] = "";
            if (s == 0) {
                if (block.overflow_head == NO_LINK) {
                    copy_string(head, sizeof head, "-");
                } else {
                    snprintf(head, sizeof head, "P%d", block.overflow_head);
                }
            }
            if (r->device_id == EMPTY_KEY) {
                printf("B%-4d S%-4d *\n", b, s);
            } else {
                printf("B%-4d S%-4d %-6d %-20s %-12s %-12s %-6s %-8.4f %-10.2f %-6d %-6c %-8s\n",
                       b, s, r->device_id, r->name, r->brand, r->type, r->in_stock,
                       r->purchase_share, r->total_revenue, r->units_sold,
                       r->status, head);
            }
        }
    }

    printf("\n=== OVERFLOW ZONE ===\n");
    printf("%-5s %-6s %-20s %-12s %-6s %-8s %-10s %-6s %-6s %-6s\n",
           "Pos", "ID", "Name", "Type", "Stock", "Share", "Revenue",
           "Units", "Status", "Next");
    printf("---------------------------------------------------------------"
           "------------------------\n");
    OverflowBlock ov;
    for (int p = 0; fread(&ov, sizeof ov, 1, overflow) == 1; p++) {
        const IsRecord *r = &ov.record;
        char next[16];
        if (r->next_overflow == NO_LINK) {
            copy_string(next, sizeof next, "-");
        } else {
            snprintf(next, sizeof next, "P%d", r->next_overflow);
        }
        printf("P%-4d %-6d %-20s %-12s %-6s %-8.4f %-10.2f %-6d %-6c %-6s\n",
               p, r->device_id, r->name, r->type, r->in_stock,
               r->purchase_share, r->total_revenue, r->units_sold,
               r->status, next);
    }

    close_all(primary, index, overflow);
}
