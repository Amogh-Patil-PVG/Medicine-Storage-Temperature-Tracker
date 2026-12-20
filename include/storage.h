/* storage.h - save and load the medicine list from a text file */
#ifndef STORAGE_H
#define STORAGE_H

#include "medicine.h"

#ifdef __cplusplus
extern "C" {
#endif

/* Writes all medicines to the file. Returns 0 = ok, -1 = file error. */
int storage_save(const char *path, const Medicine list[], int count);

/* Reads medicines from the file. Returns how many were loaded
 * (0 if the file does not exist yet). */
int storage_load(const char *path, Medicine list[], int max);

#ifdef __cplusplus
}
#endif
#endif
