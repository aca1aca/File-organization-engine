/*
 * models.h - On-disk record and block layouts.
 *
 * Every structure here is written to disk as-is with fwrite(), so each file
 * is an array of fixed-size records or blocks that can be reached directly
 * with fseek().
 */
#ifndef MODELS_H
#define MODELS_H

#include "config.h"

/* ========================================================================
 * Input data (text files)
 * ===================================================================== */

typedef struct {
    int   id;                        /* primary key                         */
    char  name[NAME_LEN];
    char  brand[BRAND_LEN];
    char  type[TYPE_LEN];
    int   weight;                    /* grams                               */
    char  country[COUNTRY_LEN];      /* country of origin                   */
    float price;
    char  in_stock[STOCK_LEN];       /* "YES" / "NO"                        */
} Device;

typedef struct {
    int  id;                         /* primary key                         */
    int  device_id;                  /* foreign key -> Device.id            */
    char datetime[DATETIME_LEN];     /* DD-MM-YYYY_HH:mm                    */
    char customer[CUSTOMER_LEN];
    int  quantity;
} Purchase;

/* ========================================================================
 * Part 1 - sequential file (blocking factor 4)
 * ===================================================================== */

typedef struct {
    int   device_id;                 /* primary key, EMPTY_KEY = free slot  */
    char  name[NAME_LEN];
    char  brand[BRAND_LEN];
    char  type[TYPE_LEN];
    char  in_stock[STOCK_LEN];
    float purchase_share;            /* units_sold / all units sold (0..1)  */
    float total_revenue;             /* sum of quantity * price             */
    int   units_sold;                /* sum of purchased quantities         */
    int   is_deleted;                /* logical delete flag                 */
} AggregatedRecord;

typedef struct {
    AggregatedRecord records[SEQ_BLOCKING_FACTOR];
} SeqBlock;

/* ========================================================================
 * Part 2 - index-sequential file
 * ===================================================================== */

typedef struct {
    int   device_id;
    char  name[NAME_LEN];
    char  brand[BRAND_LEN];
    char  type[TYPE_LEN];
    char  in_stock[STOCK_LEN];
    float purchase_share;
    float total_revenue;
    int   units_sold;
    char  status;                    /* STATUS_ACTIVE / STATUS_DELETED      */
    int   next_overflow;             /* next record in chain or NO_LINK     */
} IsRecord;

/* Primary zone block: 4 records + head of this block's overflow chain. */
typedef struct {
    IsRecord records[PRIMARY_BLOCKING_FACTOR];
    int      overflow_head;
} PrimaryBlock;

/* Overflow zone block: blocking factor 1. */
typedef struct {
    IsRecord record;
} OverflowBlock;

/*
 * Index zone node (tree of order n = 2).
 * One node describes both primary blocks: key0/address0 for block 0
 * (key0 = INT_MIN so every key has a block) and key1/address1 for block 1.
 */
typedef struct {
    int key0;
    int address0;
    int key1;
    int address1;
    int left_child;
    int right_child;
} IndexNode;

typedef enum {
    ZONE_NONE     = 0,
    ZONE_PRIMARY  = 1,
    ZONE_OVERFLOW = 2
} Zone;

/* Physical location of a record inside the index-sequential file. */
typedef struct {
    Zone zone;
    int  block;
    int  slot;
} RecordAddress;

/* ========================================================================
 * Log file (blocking factor 6) and reports
 * ===================================================================== */

typedef struct {
    int  id;                         /* 1, 2, 3, ...  (0 = empty slot)      */
    int  device_id;
    char operation[LOG_OP_LEN];      /* LOG_OP_INSERT / LOG_OP_UPDATE       */
} LogEntry;

typedef struct {
    LogEntry entries[LOG_BLOCKING_FACTOR];
} LogBlock;

typedef struct {
    char  type[TYPE_LEN];
    float avg_revenue;               /* revenue per unit sold               */
    int   total_quantity;
} TypeReport;

/* ---- Conversions between the two file organizations ------------------- */
void aggregated_to_is(const AggregatedRecord *src, IsRecord *dst);
void is_to_aggregated(const IsRecord *src, AggregatedRecord *dst);

#endif /* MODELS_H */
