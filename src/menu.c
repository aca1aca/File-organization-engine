/*
 * menu.c - Console user interface.
 */
#include <stdio.h>

#include "app_state.h"
#include "index_sequential.h"
#include "input.h"
#include "log.h"
#include "menu.h"
#include "operations.h"
#include "reports.h"
#include "sequential_file.h"

static void print_main_menu(void)
{
    printf("\n========================================\n");
    printf("              MAIN MENU\n");
    printf("========================================\n");
    printf("Sequential file      : %s\n",
           state_has_sequential() ? g_state.sequential_path : "(none)");
    printf("Index-sequential file: %s\n",
           g_state.is_active ? g_state.primary_path : "(none)");
    printf("Propagation          : %s\n", g_state.is_active ? "ENABLED" : "DISABLED");
    printf("----------------------------------------\n");
    printf("1. Sequential file (Part 1)\n");
    printf("2. Index-sequential file (Part 2)\n");
    printf("0. Exit\n");
    printf("========================================\n");
}

static void print_part1_menu(void)
{
    printf("\n--- PART 1: SEQUENTIAL FILE ---\n");
    printf("1. Select active file\n");
    printf("2. Build binary file from text input\n");
    printf("3. In-stock devices above average\n");
    printf("4. Report by device type\n");
    printf("5. Show file contents\n");
    printf("0. Back\n");
}

static void print_part2_menu(void)
{
    printf("\n--- PART 2: INDEX-SEQUENTIAL FILE ---\n");
    printf("1. Select active file\n");
    printf("2. Build index-sequential file\n");
    printf("3. Insert record\n");
    printf("4. Modify record\n");
    printf("5. Logical delete\n");
    printf("6. Ordered processing by type\n");
    printf("7. Show file contents\n");
    printf("8. Log report\n");
    printf("0. Back\n");
}

/* Each submenu returns 0 when stdin is closed, 1 otherwise. */
static int run_part1(void)
{
    for (;;) {
        int choice;
        print_part1_menu();
        if (!read_int("Choice: ", &choice)) {
            return 0;
        }
        switch (choice) {
            case 1: seq_select_active();     break;
            case 2: seq_build_from_text();   break;
            case 3: report_above_average();  break;
            case 4: report_by_type();        break;
            case 5: seq_print_contents();    break;
            case 0: return 1;
            default: printf("Unknown option.\n");
        }
    }
}

static int run_part2(void)
{
    for (;;) {
        int choice;
        print_part2_menu();
        if (!read_int("Choice: ", &choice)) {
            return 0;
        }
        switch (choice) {
            case 1: is_select_active();         break;
            case 2: is_build_from_sequential(); break;
            case 3: op_insert_record();         break;
            case 4: op_modify_record();         break;
            case 5: op_delete_record();         break;
            case 6: report_is_by_type();        break;
            case 7: is_print_contents();        break;
            case 8: log_print_report();         break;
            case 0: return 1;
            default: printf("Unknown option.\n");
        }
    }
}

void menu_run(void)
{
    for (;;) {
        int choice;
        print_main_menu();
        if (!read_int("Choice: ", &choice)) {
            break;
        }
        int keep_going = 1;
        switch (choice) {
            case 1: keep_going = run_part1(); break;
            case 2: keep_going = run_part2(); break;
            case 0: printf("Goodbye.\n"); return;
            default: printf("Unknown option.\n");
        }
        if (!keep_going) {
            break;
        }
    }
    printf("Input closed - exiting.\n");
}
