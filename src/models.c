/*
 * models.c - Conversions between the two file organizations.
 */
#include <string.h>

#include "models.h"
#include "str_utils.h"

void aggregated_to_is(const AggregatedRecord *src, IsRecord *dst)
{
    memset(dst, 0, sizeof *dst);
    dst->device_id = src->device_id;
    copy_string(dst->name,     NAME_LEN,  src->name);
    copy_string(dst->brand,    BRAND_LEN, src->brand);
    copy_string(dst->type,     TYPE_LEN,  src->type);
    copy_string(dst->in_stock, STOCK_LEN, src->in_stock);
    dst->purchase_share = src->purchase_share;
    dst->total_revenue  = src->total_revenue;
    dst->units_sold     = src->units_sold;
    dst->status         = src->is_deleted ? STATUS_DELETED : STATUS_ACTIVE;
    dst->next_overflow  = NO_LINK;
}

void is_to_aggregated(const IsRecord *src, AggregatedRecord *dst)
{
    memset(dst, 0, sizeof *dst);
    dst->device_id = src->device_id;
    copy_string(dst->name,     NAME_LEN,  src->name);
    copy_string(dst->brand,    BRAND_LEN, src->brand);
    copy_string(dst->type,     TYPE_LEN,  src->type);
    copy_string(dst->in_stock, STOCK_LEN, src->in_stock);
    dst->purchase_share = src->purchase_share;
    dst->total_revenue  = src->total_revenue;
    dst->units_sold     = src->units_sold;
    dst->is_deleted     = (src->status == STATUS_DELETED);
}
