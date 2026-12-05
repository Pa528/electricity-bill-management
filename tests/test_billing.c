#include <assert.h>
#include <stdio.h>
#include <string.h>

#include "../src/billing.h"
#include "../src/storage.h"

static int checks = 0;
#define CHECK(c) do { checks++; if (!(c)) { printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

static int test_free_limit(void)
{
    CHECK(compute_free_limit(0, 0) == 58);            /* default 53 +10% */
    CHECK(compute_free_limit(1200, 12) == 110);       /* avg 100 +10% */
    CHECK(compute_free_limit(600, 12) == 55);         /* avg 50 +10%  */
    CHECK(compute_free_limit(12 * 190, 12) == 200);   /* capped       */
    CHECK(compute_free_limit(12 * 500, 12) == 200);
    CHECK(compute_free_limit(300, 3) == 110);         /* fewer months */
    return 0;
}

static int test_bill(void)
{
    Bill b = compute_bill(100, 110);
    CHECK(b.free_applied == 1 && b.total_paise == 0);

    b = compute_bill(110, 110);                       /* boundary: still free */
    CHECK(b.free_applied == 1 && b.total_paise == 0);

    b = compute_bill(111, 110);                       /* over by 1: full bill */
    CHECK(b.free_applied == 0);
    /* 100*415 + 11*555 = 41500 + 6105 = 47605 ; +5000 = 52605 ; tax 9% = 4734 */
    CHECK(b.energy_paise == 47605);
    CHECK(b.tax_paise == 4734);
    CHECK(b.total_paise == 52605 + 4734);

    b = compute_bill(250, 200);                       /* three slabs */
    /* 100*415 + 100*555 + 50*710 = 41500 + 55500 + 35500 = 132500 */
    CHECK(b.energy_paise == 132500);
    CHECK(b.total_paise == (132500 + 5000) + (132500 + 5000) * 9 / 100);
    return 0;
}

static int test_validation(void)
{
    CHECK(valid_account("ACC123") && !valid_account("") && !valid_account("bad id")
          && !valid_account("1234567890123456"));
    CHECK(valid_name("Pavan M") && !valid_name("a|b") && !valid_name(""));
    CHECK(valid_month("2026-03") && !valid_month("2026-13") && !valid_month("2026-00")
          && !valid_month("26-03") && !valid_month("2026/03"));
    return 0;
}

static int test_storage(void)
{
    const char *cf = "/tmp/test_customers.txt", *rf = "/tmp/test_readings.txt";
    remove(cf); remove(rf);

    Customer c = {"A1", "Test User"};
    CHECK(storage_add_customer(cf, &c) == ST_OK);
    CHECK(storage_add_customer(cf, &c) == ST_DUPLICATE);
    Customer got;
    CHECK(storage_find_customer(cf, "A1", &got) == ST_OK && strcmp(got.name, "Test User") == 0);
    CHECK(storage_find_customer(cf, "ZZ", NULL) == ST_NOT_FOUND);

    /* 14 months: Jan-2025 .. Feb-2026; the first month is a 900-unit outlier */
    for (int i = 1; i <= 14; i++) {
        int y = 2025 + (i > 12), m = i > 12 ? i - 12 : i;
        Reading r = {0};
        copy_str(r.account, sizeof r.account, "A1");
        snprintf(r.month, sizeof r.month, "%04d-%02d", y, m);
        r.units = (i == 1) ? 900 : 100;
        CHECK(storage_add_reading(rf, &r) == ST_OK);
    }
    Reading dup = {"A1", "2025-05", 1, 0, 0};
    CHECK(storage_add_reading(rf, &dup) == ST_DUPLICATE);

    long sum; int cnt;
    storage_recent_usage(rf, "A1", "2026-03", &sum, &cnt);  /* last 12 before Mar-2026 */
    CHECK(cnt == 12 && sum == 1200);                         /* outlier month dropped   */
    storage_recent_usage(rf, "A1", "2025-03", &sum, &cnt);   /* only Jan, Feb available */
    CHECK(cnt == 2 && sum == 1000);
    storage_recent_usage(rf, "NONE", "2026-03", &sum, &cnt);
    CHECK(cnt == 0 && sum == 0);

    remove(cf); remove(rf);
    return 0;
}

int main(void)
{
    int fails = test_free_limit() + test_bill() + test_validation() + test_storage();
    if (fails) { puts("TESTS FAILED"); return 1; }
    printf("All tests passed (%d checks).\n", checks);
    return 0;
}
