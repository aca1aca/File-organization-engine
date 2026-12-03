/*
 * operations.h - Interactive Part 2 operations. Each one updates the
 * index-sequential file, recalculates shares, writes the log and propagates
 * the change to the sequential file.
 */
#ifndef OPERATIONS_H
#define OPERATIONS_H

void op_insert_record(void);
void op_modify_record(void);
void op_delete_record(void);

#endif /* OPERATIONS_H */
