#include "storage.h"

#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void copy_str(char *dst, size_t n, const char *src)
{
    size_t len = strlen(src);
    if (len >= n) len = n - 1;
    memcpy(dst, src, len);
    dst[len] = '\0';
}

int valid_account(const char *s)
{
    size_t n = strlen(s);
    if (n == 0 || n >= ACCOUNT_MAX) return 0;
    for (size_t i = 0; i < n; i++)
        if (!isalnum((unsigned char)s[i])) return 0;
    return 1;
}

int valid_name(const char *s)
{
    size_t n = strlen(s);
    if (n == 0 || n >= NAME_MAX_LEN) return 0;
    for (size_t i = 0; i < n; i++)
        if (s[i] == '|' || s[i] == '\n' || s[i] == '\r') return 0;
    return 1;
}

int valid_month(const char *s)
{
    if (strlen(s) != 7 || s[4] != '-') return 0;
    for (int i = 0; i < 7; i++)
        if (i != 4 && !isdigit((unsigned char)s[i])) return 0;
    int m = (s[5] - '0') * 10 + (s[6] - '0');
    return m >= 1 && m <= 12;
}

/* ---- customers ---------------------------------------------------- */

int storage_find_customer(const char *path, const char *account, Customer *out)
{
    FILE *f = fopen(path, "r");
    if (!f) return ST_NOT_FOUND;           /* no file yet == no customers */

    char line[256];
    int rc = ST_NOT_FOUND;
    while (fgets(line, sizeof line, f)) {
        line[strcspn(line, "\r\n")] = '\0';
        char *sep = strchr(line, '|');
        if (!sep) continue;
        *sep = '\0';
        if (strcmp(line, account) == 0) {
            if (out) {
                copy_str(out->account, sizeof out->account, line);
                copy_str(out->name, sizeof out->name, sep + 1);
            }
            rc = ST_OK;
            break;
        }
    }
    fclose(f);
    return rc;
}

int storage_add_customer(const char *path, const Customer *c)
{
    if (storage_find_customer(path, c->account, NULL) == ST_OK) return ST_DUPLICATE;
    FILE *f = fopen(path, "a");
    if (!f) return ST_IO_ERROR;
    int ok = fprintf(f, "%s|%s\n", c->account, c->name) > 0;
    if (fclose(f) != 0) ok = 0;
    return ok ? ST_OK : ST_IO_ERROR;
}

/* ---- readings ----------------------------------------------------- */

static int parse_reading(char *line, Reading *r)
{
    /* account|month|units|free_limit|total_paise */
    line[strcspn(line, "\r\n")] = '\0';
    char *tok[5];
    int n = 0;
    for (char *p = strtok(line, "|"); p && n < 5; p = strtok(NULL, "|")) tok[n++] = p;
    if (n != 5) return 0;
    copy_str(r->account, sizeof r->account, tok[0]);
    copy_str(r->month, sizeof r->month, tok[1]);
    r->units = atoi(tok[2]);
    r->free_limit = atoi(tok[3]);
    r->total_paise = atol(tok[4]);
    return 1;
}

int storage_history(const char *path, const char *account, Reading *out, int max)
{
    FILE *f = fopen(path, "r");
    if (!f) return 0;
    char line[256];
    int n = 0;
    while (n < max && fgets(line, sizeof line, f)) {
        Reading r;
        if (parse_reading(line, &r) && strcmp(r.account, account) == 0)
            out[n++] = r;
    }
    fclose(f);
    return n;
}

int storage_add_reading(const char *path, const Reading *r)
{
    static Reading all[MAX_READINGS];
    int n = storage_history(path, r->account, all, MAX_READINGS);
    for (int i = 0; i < n; i++)
        if (strcmp(all[i].month, r->month) == 0) return ST_DUPLICATE;

    FILE *f = fopen(path, "a");
    if (!f) return ST_IO_ERROR;
    int ok = fprintf(f, "%s|%s|%d|%d|%ld\n",
                     r->account, r->month, r->units, r->free_limit, r->total_paise) > 0;
    if (fclose(f) != 0) ok = 0;
    return ok ? ST_OK : ST_IO_ERROR;
}

int storage_recent_usage(const char *path, const char *account, const char *month,
                         long *sum_units, int *count)
{
    static Reading all[MAX_READINGS];
    int n = storage_history(path, account, all, MAX_READINGS);

    /* Keep readings before `month`, ordered by month, then take the last 12. */
    static int idx[MAX_READINGS];
    int m = 0;
    for (int i = 0; i < n; i++)
        if (strcmp(all[i].month, month) < 0) idx[m++] = i;

    /* insertion sort by month (YYYY-MM sorts lexicographically) */
    for (int i = 1; i < m; i++) {
        int k = idx[i], j = i - 1;
        while (j >= 0 && strcmp(all[idx[j]].month, all[k].month) > 0) {
            idx[j + 1] = idx[j];
            j--;
        }
        idx[j + 1] = k;
    }

    int start = m > HISTORY_MONTHS ? m - HISTORY_MONTHS : 0;
    long sum = 0;
    for (int i = start; i < m; i++) sum += all[idx[i]].units;
    *sum_units = sum;
    *count = m - start;
    return ST_OK;
}
