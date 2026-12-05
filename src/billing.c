#include "billing.h"

int compute_free_limit(long sum_units, int months)
{
    long limit;

    if (months <= 0) {
        /* No history: use the default average. */
        limit = (long)DEFAULT_AVG_UNITS * (100 + FREE_UNIT_BUFFER_PCT) / 100;
    } else {
        /* avg * 1.10 in exact integer arithmetic (rounds down). */
        limit = sum_units * (100 + FREE_UNIT_BUFFER_PCT) / ((long)months * 100);
    }
    if (limit > FREE_UNIT_CAP) limit = FREE_UNIT_CAP;
    if (limit < 0) limit = 0;
    return (int)limit;
}

Bill compute_bill(int units, int free_limit)
{
    Bill b = {0};
    b.units = units;
    b.free_limit = free_limit;

    if (units <= free_limit) {
        b.free_applied = 1;
        return b;
    }

    long u1 = units < SLAB1_LIMIT ? units : SLAB1_LIMIT;
    long u2 = 0, u3 = 0;
    if (units > SLAB1_LIMIT)
        u2 = (units < SLAB2_LIMIT ? units : SLAB2_LIMIT) - SLAB1_LIMIT;
    if (units > SLAB2_LIMIT)
        u3 = units - SLAB2_LIMIT;

    b.energy_paise = u1 * SLAB1_RATE_PAISE + u2 * SLAB2_RATE_PAISE + u3 * SLAB3_RATE_PAISE;
    b.fixed_paise  = FIXED_CHARGE_PAISE;
    b.tax_paise    = (b.energy_paise + b.fixed_paise) * ELECTRICITY_TAX_PCT / 100;
    b.total_paise  = b.energy_paise + b.fixed_paise + b.tax_paise;
    return b;
}
