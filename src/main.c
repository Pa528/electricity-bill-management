#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include "billing.h"
#include "storage.h"

#ifndef DATA_DIR
#define DATA_DIR "data"
#endif
#define CUSTOMERS_FILE DATA_DIR "/customers.txt"
#define READINGS_FILE  DATA_DIR "/readings.txt"

static int read_line(const char *prompt, char *buf, size_t size)
{
    printf("%s", prompt);
    fflush(stdout);
    if (!fgets(buf, (int)size, stdin)) return 0;
    buf[strcspn(buf, "\r\n")] = '\0';
    return 1;
}

static void print_money(const char *label, long paise)
{
    printf("  %-22s Rs. %ld.%02ld\n", label, paise / 100, paise % 100);
}

static void add_customer(void)
{
    Customer c;
    char account[64], name[256];

    if (!read_line("Account number (letters/digits, max 15): ", account, sizeof account)) return;
    if (!valid_account(account)) { puts("Invalid account number."); return; }
    if (!read_line("Customer name: ", name, sizeof name)) return;
    if (!valid_name(name)) { puts("Invalid name (1-63 chars, no '|')."); return; }

    copy_str(c.account, sizeof c.account, account);
    copy_str(c.name, sizeof c.name, name);

    switch (storage_add_customer(CUSTOMERS_FILE, &c)) {
        case ST_OK:        puts("Customer added."); break;
        case ST_DUPLICATE: puts("That account already exists."); break;
        default:           puts("Could not write to the data file (does the data/ folder exist?).");
    }
}

static void record_reading(void)
{
    char account[64], month[64], units_s[64];
    Customer c;

    if (!read_line("Account number: ", account, sizeof account)) return;
    if (!valid_account(account) || storage_find_customer(CUSTOMERS_FILE, account, &c) != ST_OK) {
        puts("Customer not found.");
        return;
    }
    if (!read_line("Billing month (YYYY-MM): ", month, sizeof month)) return;
    if (!valid_month(month)) { puts("Invalid month. Use YYYY-MM, e.g. 2026-03."); return; }

    if (!read_line("Units consumed: ", units_s, sizeof units_s)) return;
    char *end;
    long units = strtol(units_s, &end, 10);
    if (end == units_s || *end != '\0' || units < 0 || units > 100000) {
        puts("Invalid units.");
        return;
    }

    long sum = 0;
    int months = 0;
    storage_recent_usage(READINGS_FILE, account, month, &sum, &months);
    int limit = compute_free_limit(sum, months);
    Bill b = compute_bill((int)units, limit);

    Reading r;
    copy_str(r.account, sizeof r.account, account);
    copy_str(r.month, sizeof r.month, month);
    r.units = (int)units;
    r.free_limit = limit;
    r.total_paise = b.total_paise;

    int rc = storage_add_reading(READINGS_FILE, &r);
    if (rc == ST_DUPLICATE) { puts("A reading for that month already exists."); return; }
    if (rc != ST_OK)        { puts("Could not write to the data file."); return; }

    puts("\n========== ELECTRICITY BILL ==========");
    printf("  Customer : %s (%s)\n", c.name, c.account);
    printf("  Month    : %s\n", month);
    printf("  Units    : %d\n", b.units);
    printf("  History  : %d month(s) considered, free limit %d units\n", months, limit);
    if (b.free_applied) {
        puts("  Gruha Jyothi: consumption within the free limit.");
        print_money("Amount payable", 0);
    } else {
        puts("  Consumption exceeds the free limit; the full usage is billed.");
        print_money("Energy charges", b.energy_paise);
        print_money("Fixed charges", b.fixed_paise);
        print_money("Electricity tax", b.tax_paise);
        print_money("TOTAL PAYABLE", b.total_paise);
    }
    puts("======================================\n");
}

static void show_history(void)
{
    char account[64];
    static Reading rows[MAX_READINGS];
    Customer c;

    if (!read_line("Account number: ", account, sizeof account)) return;
    if (!valid_account(account) || storage_find_customer(CUSTOMERS_FILE, account, &c) != ST_OK) {
        puts("Customer not found.");
        return;
    }
    int n = storage_history(READINGS_FILE, account, rows, MAX_READINGS);
    printf("\nHistory for %s (%s)\n", c.name, c.account);
    if (n == 0) { puts("  No readings yet.\n"); return; }
    printf("  %-8s %7s %11s %14s\n", "Month", "Units", "Free limit", "Billed (Rs.)");
    for (int i = 0; i < n; i++)
        printf("  %-8s %7d %11d %10ld.%02ld\n", rows[i].month, rows[i].units,
               rows[i].free_limit, rows[i].total_paise / 100, rows[i].total_paise % 100);
    puts("");
}

int main(void)
{
    char choice[16];
    puts("Electricity Bill Management (Karnataka Gruha Jyothi rules)");
    for (;;) {
        puts("\n1) Add customer\n2) Record reading & generate bill\n3) View customer history\n4) Exit");
        if (!read_line("Choose: ", choice, sizeof choice)) break;
        switch (choice[0]) {
            case '1': add_customer();  break;
            case '2': record_reading(); break;
            case '3': show_history();  break;
            case '4': puts("Goodbye."); return 0;
            default:  puts("Please enter 1-4.");
        }
    }
    return 0;
}
