#ifndef BILLING_H
#define BILLING_H

/*
 * Billing rules for the Karnataka "Gruha Jyothi" free-unit scheme.
 *
 * Scheme logic implemented here:
 *   free_limit = (average monthly units of the previous 12 months) + 10%,
 *                capped at 200 units.
 *   units <= free_limit  -> bill is zero.
 *   units  > free_limit  -> the ENTIRE consumption is billed (no partial waiver).
 *
 * !! The tariff numbers below are ILLUSTRATIVE. Check the current BESCOM /
 * !! KERC tariff order and the scheme guidelines, then edit these constants.
 * All money is stored in paise (integer) to avoid floating-point rounding.
 */

#define FREE_UNIT_CAP            200   /* max free units per month            */
#define FREE_UNIT_BUFFER_PCT      10   /* +10% over the 12-month average      */
#define DEFAULT_AVG_UNITS         53   /* assumed average when no history     */
#define HISTORY_MONTHS            12

#define SLAB1_LIMIT              100   /* units 1..100                        */
#define SLAB2_LIMIT              200   /* units 101..200                      */
#define SLAB1_RATE_PAISE         415   /* per unit                            */
#define SLAB2_RATE_PAISE         555
#define SLAB3_RATE_PAISE         710   /* units above 200                     */
#define FIXED_CHARGE_PAISE      5000
#define ELECTRICITY_TAX_PCT        9   /* on (energy + fixed)                 */

typedef struct {
    int  units;
    int  free_limit;
    int  free_applied;      /* 1 if the bill was waived by the scheme */
    long energy_paise;
    long fixed_paise;
    long tax_paise;
    long total_paise;
} Bill;

/* Free-unit limit from the sum of units over `months` past months. */
int  compute_free_limit(long sum_units, int months);

/* Compute the bill for `units` given a free-unit limit. */
Bill compute_bill(int units, int free_limit);

#endif
