#include <stdio.h>
#include "storage.h"

/* One line per medicine:
 * name min max max_excursion expiry status excursion_start */

int storage_save(const char *path, const Medicine list[], int count)
{
    int i;
    FILE *f = fopen(path, "w");

    if (f == NULL) {
        return -1;
    }
    for (i = 0; i < count; i++) {
        fprintf(f, "%s %.1f %.1f %d %ld %d %ld\n",
                list[i].name, list[i].min_temp, list[i].max_temp,
                list[i].max_excursion_min, list[i].expiry_date,
                (int)list[i].status, list[i].excursion_start);
    }
    fclose(f);
    return 0;
}

int storage_load(const char *path, Medicine list[], int max)
{
    int n = 0, status;
    FILE *f = fopen(path, "r");

    if (f == NULL) {
        return 0;
    }
    while (n < max &&
           fscanf(f, "%19s %f %f %d %ld %d %ld",
                  list[n].name, &list[n].min_temp, &list[n].max_temp,
                  &list[n].max_excursion_min, &list[n].expiry_date,
                  &status, &list[n].excursion_start) == 7) {
        list[n].status = (Status)status;
        n++;
    }
    fclose(f);
    return n;
}
