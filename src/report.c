#include "report.h"

void report_print(FILE *out, const Medicine list[], int count, long today)
{
    int counts[4] = {0, 0, 0, 0};
    int i;

    for (i = 0; i < count; i++) {
        counts[list[i].status]++;
    }

    fprintf(out, "=== MEDICINE STORAGE REPORT (date %ld) ===\n", today);
    fprintf(out, "Total medicines: %d\n", count);
    fprintf(out, "  SAFE    : %d\n", counts[STATUS_SAFE]);
    fprintf(out, "  WARNING : %d\n", counts[STATUS_WARNING]);
    fprintf(out, "  UNSAFE  : %d\n", counts[STATUS_UNSAFE]);
    fprintf(out, "  EXPIRED : %d\n", counts[STATUS_EXPIRED]);

    fprintf(out, "\nNeeds attention:\n");
    for (i = 0; i < count; i++) {
        if (list[i].status != STATUS_SAFE) {
            fprintf(out, "  %-20s %-8s expiry %ld\n",
                    list[i].name, status_name(list[i].status), list[i].expiry_date);
        }
    }
}

int report_save(const char *path, const Medicine list[], int count, long today)
{
    FILE *f = fopen(path, "w");

    if (f == NULL) {
        return -1;
    }
    report_print(f, list, count, today);
    fclose(f);
    return 0;
}
