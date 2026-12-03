/*
 * overflow_zone.c - Sorted overflow chains (indirect chaining).
 *
 * Records are always appended physically at the end of the overflow file.
 * Only the `next_overflow` pointers change, so each chain stays sorted by
 * key and no existing record is ever moved:
 *
 *     before:  head -> [P0: 9] -> [P1: 11] -> NO_LINK
 *     insert 10 (written at P2)
 *     after:   head -> [P0: 9] -> [P2: 10] -> [P1: 11] -> NO_LINK
 */
#include <stdio.h>
#include <string.h>

#include "file_utils.h"
#include "overflow_zone.h"

int overflow_insert_sorted(FILE *primary, FILE *overflow, int block_index,
                           PrimaryBlock *block, IsRecord record)
{
    long new_pos = file_record_count(overflow, sizeof(OverflowBlock));
    if (new_pos < 0) {
        return 0;
    }

    /* Find the neighbours: prev < record <= current. */
    int prev    = NO_LINK;
    int current = block->overflow_head;
    while (current != NO_LINK) {
        OverflowBlock node;
        if (!file_read_record(overflow, current, &node, sizeof node)) {
            return 0;
        }
        if (record.device_id <= node.record.device_id) {
            break;
        }
        prev    = current;
        current = node.record.next_overflow;
    }

    /* Write the new record at the physical end, pointing at `current`. */
    OverflowBlock new_node;
    memset(&new_node, 0, sizeof new_node);
    new_node.record = record;
    new_node.record.next_overflow = current;
    if (!file_write_record(overflow, new_pos, &new_node, sizeof new_node)) {
        return 0;
    }

    /* Re-link: either the chain head (in the primary block) or `prev`. */
    if (prev == NO_LINK) {
        block->overflow_head = (int)new_pos;
        if (!file_write_record(primary, block_index, block, sizeof *block)) {
            return 0;
        }
    } else {
        OverflowBlock prev_node;
        if (!file_read_record(overflow, prev, &prev_node, sizeof prev_node)) {
            return 0;
        }
        prev_node.record.next_overflow = (int)new_pos;
        if (!file_write_record(overflow, prev, &prev_node, sizeof prev_node)) {
            return 0;
        }
    }

    printf("  Record (ID=%d) linked into overflow chain of block %d "
           "(physical position P%ld).\n", record.device_id, block_index, new_pos);
    return 1;
}
