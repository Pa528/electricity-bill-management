#ifndef STORAGE_H
#define STORAGE_H

#include <stddef.h>
#include "billing.h"

#define ACCOUNT_MAX 16
#define NAME_MAX_LEN 64
#define MONTH_LEN 8          /* "YYYY-MM" + NUL */
#define MAX_READINGS 2048

typedef struct {
    char account[ACCOUNT_MAX];
    char name[NAME_MAX_LEN];
} Customer;

typedef struct {
    char account[ACCOUNT_MAX];
    char month[MONTH_LEN];
    int  units;
    int  free_limit;
    long total_paise;
} Reading;

/* Return codes */
#define ST_OK         0
#define ST_DUPLICATE -1
#define ST_IO_ERROR  -2
#define ST_NOT_FOUND -3

/* Bounded string copy (always NUL-terminates). */
void copy_str(char *dst, size_t n, const char *src);

/* Input validation (return 1 if valid). */
int valid_account(const char *s);
int valid_name(const char *s);
int valid_month(const char *s);   /* YYYY-MM, month 01..12 */

/* Flat-file "tables": customers (account|name) and readings. */
int storage_add_customer(const char *path, const Customer *c);
int storage_find_customer(const char *path, const char *account, Customer *out);

int storage_add_reading(const char *path, const Reading *r);

/* Sum/count of units over up to HISTORY_MONTHS readings strictly before `month`. */
int storage_recent_usage(const char *path, const char *account, const char *month,
                         long *sum_units, int *count);

/* All readings of an account in file order; returns count (or negative error). */
int storage_history(const char *path, const char *account, Reading *out, int max);

#endif
