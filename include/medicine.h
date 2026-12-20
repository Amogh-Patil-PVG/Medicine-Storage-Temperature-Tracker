/* medicine.h - medicine record and the temperature-check logic */
#ifndef MEDICINE_H
#define MEDICINE_H

#ifdef __cplusplus
extern "C" {          /* lets the C++ gTest files include this header later */
#endif

#define MAX_MEDICINES 10
#define NAME_LEN      20          /* name has no spaces, e.g. Vaccine_A */

typedef enum {
    STATUS_SAFE,
    STATUS_WARNING,               /* out of range, but within allowed time */
    STATUS_UNSAFE,                /* out of range too long = compromised   */
    STATUS_EXPIRED
} Status;

typedef struct {
    char   name[NAME_LEN];
    float  min_temp;              /* safe range, deg C                      */
    float  max_temp;
    int    max_excursion_min;     /* longest time allowed out of range      */
    long   expiry_date;           /* YYYYMMDD, e.g. 20270630                */
    Status status;
    long   excursion_start;       /* time the excursion began, -1 if none   */
} Medicine;

/* Returns 1 if d looks like a valid YYYYMMDD date, else 0. */
int date_is_valid(long d);

/* Adds a medicine to the list.
 * Returns 0 = ok, -1 = list full, -2 = bad data, -3 = name already exists. */
int med_add(Medicine list[], int *count, const char *name,
            float min_temp, float max_temp, int max_excursion_min, long expiry_date);

/* Finds a medicine by exact name. Returns its index, or -1 if not found. */
int med_find(const Medicine list[], int count, const char *name);

/* Removes a medicine. Returns 0 = ok, -1 = not found. */
int med_delete(Medicine list[], int *count, const char *name);

/* Changes limits and expiry of an existing medicine. The status is kept
 * (a compromised medicine stays compromised). Returns 0 = ok,
 * -1 = not found, -2 = bad data. */
int med_edit(Medicine list[], int count, const char *name,
             float min_temp, float max_temp, int max_excursion_min, long expiry_date);

/* Sorts the list by expiry date, soonest first. */
void med_sort_by_expiry(Medicine list[], int count);

/* Stores the indexes of medicines having status s in idx[] (size MAX_MEDICINES).
 * Returns how many matched. */
int med_filter_by_status(const Medicine list[], int count, Status s, int idx[]);

/* Runs med_check_expiry() on every medicine. */
void med_check_all_expiry(Medicine list[], int count, long today);

/* Sets status to EXPIRED if today is after the expiry date. Returns 1 if expired. */
int med_check_expiry(Medicine *m, long today);

/* Checks one reading (temp at time 'now' in minutes) and updates m->status. */
void med_update(Medicine *m, float temp, long now, long today);

/* "SAFE", "WARNING", "UNSAFE" or "EXPIRED". */
const char *status_name(Status s);

#ifdef __cplusplus
}
#endif
#endif
