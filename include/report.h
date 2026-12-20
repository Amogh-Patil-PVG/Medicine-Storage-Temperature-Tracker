/* report.h - text report of medicine statuses */
#ifndef REPORT_H
#define REPORT_H

#include <stdio.h>
#include "medicine.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Prints the report to any stream (stdout or a file): number of medicines
 * per status, then every medicine that is not SAFE.
 * Call med_check_all_expiry() first so EXPIRED is up to date. */
void report_print(FILE *out, const Medicine list[], int count, long today);

/* Writes the same report to a file. Returns 0 = ok, -1 = file error. */
int report_save(const char *path, const Medicine list[], int count, long today);

#ifdef __cplusplus
}
#endif
#endif
