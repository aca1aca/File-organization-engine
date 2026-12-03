/*
 * overflow_zone.h - Sorted overflow chains (indirect chaining).
 */
#ifndef OVERFLOW_ZONE_H
#define OVERFLOW_ZONE_H

#include <stdio.h>
#include "models.h"

/*
 * Appends `record` physically at the end of the overflow file and links it
 * into the chain of primary block `block_index`, keeping the chain sorted by
 * key. Updates `block` (and writes it) when the chain head changes.
 * Returns 1 on success, 0 on I/O error.
 */
int overflow_insert_sorted(FILE *primary, FILE *overflow, int block_index,
                           PrimaryBlock *block, IsRecord record);

#endif /* OVERFLOW_ZONE_H */
