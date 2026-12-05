# Electricity Bill Management (C)

A command-line billing system written in C that applies Karnataka's **Gruha Jyothi** free-unit rules and keeps customer records and monthly readings in flat files (a small file-based "database").

## Features
- Add customers (unique account numbers) and record monthly readings
- Computes each customer's free-unit limit from their previous 12 months
- Generates an itemised bill: energy slabs, fixed charge, electricity tax
- Per-customer history view
- Input validation, duplicate protection (account, and account + month)
- All money handled in integer **paise**, so there is no floating-point rounding
- Unit tests for billing logic and storage

## Billing rules
| Rule | Value |
|---|---|
| Free limit | average of the last 12 months **+ 10%**, capped at **200 units** |
| No history | assumes an average of 53 units (limit 58) |
| Units ≤ limit | bill is ₹0 |
| Units > limit | **all** units are billed (not just the excess) |

> **Check before relying on this:** the tariff slabs, fixed charge, tax % and default average in `src/billing.h` are *illustrative*. Update them from the current BESCOM/KERC tariff order and the official scheme guidelines. Everything is a `#define` at the top of that file.

## Build and run
```bash
make          # builds ./bill
./bill
make test     # runs the unit tests
make clean
```
Data is stored in `data/customers.txt` and `data/readings.txt` (created on first use, ignored by git).

## Layout
```
src/billing.c|h   pure billing logic (no I/O)
src/storage.c|h   flat-file storage + validation
src/main.c        menu-driven CLI
tests/            unit tests
```

## Ideas to extend
- Support multiple tariff categories, or load tariffs from a config file
- Replace flat files with SQLite
- Export bills to PDF/CSV
