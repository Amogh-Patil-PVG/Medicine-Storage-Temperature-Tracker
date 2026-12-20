#include <string.h>
#include "medicine.h"

int date_is_valid(long d)
{
    int year  = (int)(d / 10000);
    int month = (int)((d / 100) % 100);
    int day   = (int)(d % 100);

    return year >= 2000 && year <= 2100 &&
           month >= 1 && month <= 12 &&
           day >= 1 && day <= 31;
}

/* 1 if the values are acceptable, else 0 */
static int data_is_valid(const char *name, float min_temp, float max_temp,
                         int max_excursion_min, long expiry_date)
{
    return strlen(name) > 0 && strlen(name) < NAME_LEN &&
           min_temp < max_temp && max_excursion_min >= 0 &&
           date_is_valid(expiry_date);
}

int med_find(const Medicine list[], int count, const char *name)
{
    int i;

    for (i = 0; i < count; i++) {
        if (strcmp(list[i].name, name) == 0) {
            return i;
        }
    }
    return -1;
}

int med_add(Medicine list[], int *count, const char *name,
            float min_temp, float max_temp, int max_excursion_min, long expiry_date)
{
    Medicine *m;

    if (*count >= MAX_MEDICINES) {
        return -1;
    }
    if (!data_is_valid(name, min_temp, max_temp, max_excursion_min, expiry_date)) {
        return -2;
    }
    if (med_find(list, *count, name) >= 0) {
        return -3;
    }

    m = &list[*count];
    strcpy(m->name, name);
    m->min_temp = min_temp;
    m->max_temp = max_temp;
    m->max_excursion_min = max_excursion_min;
    m->expiry_date = expiry_date;
    m->status = STATUS_SAFE;
    m->excursion_start = -1;
    (*count)++;
    return 0;
}

int med_delete(Medicine list[], int *count, const char *name)
{
    int i = med_find(list, *count, name);

    if (i < 0) {
        return -1;
    }
    for (; i < *count - 1; i++) {
        list[i] = list[i + 1];
    }
    (*count)--;
    return 0;
}

int med_edit(Medicine list[], int count, const char *name,
             float min_temp, float max_temp, int max_excursion_min, long expiry_date)
{
    int i = med_find(list, count, name);

    if (i < 0) {
        return -1;
    }
    if (!data_is_valid(name, min_temp, max_temp, max_excursion_min, expiry_date)) {
        return -2;
    }
    list[i].min_temp = min_temp;
    list[i].max_temp = max_temp;
    list[i].max_excursion_min = max_excursion_min;
    list[i].expiry_date = expiry_date;
    if (list[i].status == STATUS_EXPIRED) {
        list[i].status = STATUS_SAFE;        /* re-checked against the new expiry */
    }
    return 0;
}

void med_sort_by_expiry(Medicine list[], int count)
{
    int i, j;
    Medicine key;

    for (i = 1; i < count; i++) {            /* insertion sort */
        key = list[i];
        j = i - 1;
        while (j >= 0 && list[j].expiry_date > key.expiry_date) {
            list[j + 1] = list[j];
            j--;
        }
        list[j + 1] = key;
    }
}

int med_filter_by_status(const Medicine list[], int count, Status s, int idx[])
{
    int i, n = 0;

    for (i = 0; i < count; i++) {
        if (list[i].status == s) {
            idx[n++] = i;
        }
    }
    return n;
}

int med_check_expiry(Medicine *m, long today)
{
    if (today > m->expiry_date) {
        m->status = STATUS_EXPIRED;
        return 1;
    }
    return 0;
}

void med_check_all_expiry(Medicine list[], int count, long today)
{
    int i;

    for (i = 0; i < count; i++) {
        med_check_expiry(&list[i], today);
    }
}

void med_update(Medicine *m, float temp, long now, long today)
{
    int in_range;

    if (med_check_expiry(m, today)) {
        return;                              /* expired beats everything */
    }
    if (m->status == STATUS_UNSAFE) {
        return;                              /* once compromised, always compromised */
    }

    in_range = (temp >= m->min_temp && temp <= m->max_temp);

    if (in_range) {
        /* back in range: was the excursion longer than allowed? */
        if (m->excursion_start >= 0 &&
            now - m->excursion_start > m->max_excursion_min) {
            m->status = STATUS_UNSAFE;
        } else {
            m->status = STATUS_SAFE;
        }
        m->excursion_start = -1;
    } else {
        if (m->excursion_start < 0) {
            m->excursion_start = now;        /* excursion begins */
        }
        if (now - m->excursion_start > m->max_excursion_min) {
            m->status = STATUS_UNSAFE;
        } else {
            m->status = STATUS_WARNING;
        }
    }
}

const char *status_name(Status s)
{
    switch (s) {
    case STATUS_SAFE:    return "SAFE";
    case STATUS_WARNING: return "WARNING";
    case STATUS_UNSAFE:  return "UNSAFE";
    case STATUS_EXPIRED: return "EXPIRED";
    }
    return "UNKNOWN";
}
