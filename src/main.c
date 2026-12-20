/* main.c - Medicine Storage Temperature Monitor (menu program) */
#include <stdio.h>
#include "medicine.h"
#include "storage.h"
#include "report.h"

#define DB_FILE     "medicines.txt"
#define REPORT_FILE "report.txt"
#define INPUT_HELP  "name(no spaces) min_temp max_temp max_excursion_min expiry(YYYYMMDD)"

static void clear_input(void)
{
    int c;
    while ((c = getchar()) != '\n' && c != EOF) {
    }
}

static void print_row(const Medicine *m)
{
    printf("%-20s %6.1f %6.1f %6d m %9ld  %s\n",
           m->name, m->min_temp, m->max_temp, m->max_excursion_min,
           m->expiry_date, status_name(m->status));
}

static void print_header(void)
{
    printf("%-20s %6s %6s %8s %9s  %s\n", "Name", "Min", "Max", "MaxExc", "Expiry", "Status");
}

static void show_result(int rc, const char *ok_text)
{
    if (rc == 0)       printf("%s\n", ok_text);
    else if (rc == -1) printf("Not found / list full.\n");
    else if (rc == -2) printf("Invalid values (check range, time and date).\n");
    else               printf("That name already exists.\n");
}

static void add_or_edit(Medicine meds[], int *count, int is_edit)
{
    char  name[NAME_LEN];
    float min_t, max_t;
    int   max_exc;
    long  expiry;

    printf("Enter: %s\n> ", INPUT_HELP);
    if (scanf("%19s %f %f %d %ld", name, &min_t, &max_t, &max_exc, &expiry) != 5) {
        printf("Invalid input.\n");
        clear_input();
        return;
    }
    if (is_edit) {
        show_result(med_edit(meds, *count, name, min_t, max_t, max_exc, expiry), "Medicine updated.");
    } else {
        show_result(med_add(meds, count, name, min_t, max_t, max_exc, expiry), "Medicine added.");
    }
}

static void list_all(const Medicine meds[], int count)
{
    int i;

    if (count == 0) {
        printf("No medicines stored.\n");
        return;
    }
    print_header();
    for (i = 0; i < count; i++) {
        print_row(&meds[i]);
    }
}

static void enter_reading(Medicine meds[], int count, long today, long *last_time)
{
    float temp;
    long  now;
    int   i;

    if (count == 0) {
        printf("Add a medicine first.\n");
        return;
    }
    printf("Enter: temperature time(minutes since start)\n> ");
    if (scanf("%f %ld", &temp, &now) != 2 || now < *last_time) {
        printf("Invalid input (time must not go backwards).\n");
        clear_input();
        return;
    }
    *last_time = now;
    for (i = 0; i < count; i++) {
        med_update(&meds[i], temp, now, today);
        printf("  %-20s -> %s\n", meds[i].name, status_name(meds[i].status));
    }
}

static void delete_medicine(Medicine meds[], int *count)
{
    char name[NAME_LEN];

    printf("Name to delete: ");
    if (scanf("%19s", name) != 1) {
        clear_input();
        return;
    }
    show_result(med_delete(meds, count, name), "Medicine deleted.");
}

static void find_medicine(const Medicine meds[], int count)
{
    char name[NAME_LEN];
    int  i;

    printf("Name to find: ");
    if (scanf("%19s", name) != 1) {
        clear_input();
        return;
    }
    i = med_find(meds, count, name);
    if (i < 0) {
        printf("Not found.\n");
        return;
    }
    print_header();
    print_row(&meds[i]);
}

static void list_by_status(const Medicine meds[], int count)
{
    int idx[MAX_MEDICINES];
    int choice, n, i;

    printf("Status: 0=SAFE 1=WARNING 2=UNSAFE 3=EXPIRED\n> ");
    if (scanf("%d", &choice) != 1 || choice < 0 || choice > 3) {
        printf("Invalid input.\n");
        clear_input();
        return;
    }
    n = med_filter_by_status(meds, count, (Status)choice, idx);
    print_header();
    for (i = 0; i < n; i++) {
        print_row(&meds[idx[i]]);
    }
    printf("(%d found)\n", n);
}

int main(void)
{
    Medicine meds[MAX_MEDICINES];
    int  count, choice;
    long today, last_time = 0;

    count = storage_load(DB_FILE, meds, MAX_MEDICINES);
    printf("Loaded %d medicine(s).\n", count);

    do {
        printf("Today's date (YYYYMMDD): ");
        if (scanf("%ld", &today) != 1) {
            clear_input();
            today = 0;
        }
    } while (!date_is_valid(today));

    do {
        med_check_all_expiry(meds, count, today);
        printf("\n1 Add  2 List  3 Reading  4 Edit  5 Delete  6 Find"
               "  7 Sort by expiry  8 List by status  9 Report  0 Save & exit\n> ");
        if (scanf("%d", &choice) != 1) {
            clear_input();
            choice = -1;
        }
        switch (choice) {
        case 1: add_or_edit(meds, &count, 0);                        break;
        case 2: list_all(meds, count);                               break;
        case 3: enter_reading(meds, count, today, &last_time);       break;
        case 4: add_or_edit(meds, &count, 1);                        break;
        case 5: delete_medicine(meds, &count);                       break;
        case 6: find_medicine(meds, count);                          break;
        case 7: med_sort_by_expiry(meds, count); list_all(meds, count); break;
        case 8: list_by_status(meds, count);                         break;
        case 9:
            report_print(stdout, meds, count, today);
            if (report_save(REPORT_FILE, meds, count, today) == 0) {
                printf("(also saved to %s)\n", REPORT_FILE);
            }
            break;
        case 0:                                                      break;
        default: printf("Unknown option.\n");                        break;
        }
    } while (choice != 0);

    if (storage_save(DB_FILE, meds, count) != 0) {
        printf("Could not save data.\n");
        return 1;
    }
    printf("Saved. Goodbye.\n");
    return 0;
}
