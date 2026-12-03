/*
 * sync.h - Keeps Part 1 and Part 2 consistent: propagation of changes and
 * recalculation of the derived purchase_share field.
 */
#ifndef SYNC_H
#define SYNC_H

#include "models.h"

void sync_recalculate_is_shares(void);
void sync_recalculate_seq_shares(void);

void sync_insert_into_sequential(const AggregatedRecord *record);
void sync_update_sequential(const AggregatedRecord *record);
void sync_delete_from_sequential(int device_id);

#endif /* SYNC_H */
