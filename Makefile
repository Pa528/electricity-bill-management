CC      ?= gcc
CFLAGS  ?= -std=c11 -Wall -Wextra -Wpedantic -O2
SRC      = src/billing.c src/storage.c

all: bill

bill: $(SRC) src/main.c
	$(CC) $(CFLAGS) -o $@ $^

test: tests/test_billing.c $(SRC)
	$(CC) $(CFLAGS) -o test_billing $^
	./test_billing

clean:
	rm -f bill test_billing

.PHONY: all test clean
