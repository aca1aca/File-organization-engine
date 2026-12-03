/*
 * config.h - Compile-time constants shared by all modules.
 */
#ifndef CONFIG_H
#define CONFIG_H

/* ---- Blocking factors and structure sizes ------------------------------ */
#define SEQ_BLOCKING_FACTOR      4   /* records per block, sequential file     */
#define PRIMARY_BLOCKING_FACTOR  4   /* records per block, primary zone        */
#define PRIMARY_BLOCK_COUNT      2   /* blocks in the primary zone             */
#define LOG_BLOCKING_FACTOR      6   /* entries per block, log file            */

/* ---- Capacity limits ----------------------------------------------------- */
#define MAX_RECORDS     200
#define MAX_PURCHASES   1000
#define MAX_TYPES       50
#define PATH_LEN        128
#define BASE_NAME_LEN   64

/* ---- Field lengths (including the terminating '\0') ----------------------- */
#define NAME_LEN        31
#define BRAND_LEN       21
#define TYPE_LEN        16
#define COUNTRY_LEN     16
#define STOCK_LEN       4
#define DATETIME_LEN    17
#define CUSTOMER_LEN    26
#define LOG_OP_LEN      13

/* ---- Special values ------------------------------------------------------ */
#define EMPTY_KEY       0     /* key of an unused slot                       */
#define NO_LINK         (-1)  /* end of an overflow chain / missing child    */

#define STATUS_ACTIVE   'A'
#define STATUS_DELETED  'D'

#define IN_STOCK_YES    "YES"
#define IN_STOCK_NO     "NO"

/* ---- File names and log operations ------------------------------------- */
#define TYPE_REPORT_PATH  "type_report.bin"
#define LOG_PATH          "log.bin"

#define LOG_OP_INSERT     "INSERT"
#define LOG_OP_UPDATE     "UPDATE"

#endif /* CONFIG_H */
