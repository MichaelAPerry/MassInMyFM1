CC ?= cc
PYTHON ?= python3
CFLAGS ?= -O2

.PHONY: all test-date clean
all: .build/preview
	mkdir -p ../../docs/screens
	./.build/preview .build
	$(PYTHON) png.py .build ../../docs/screens

test-date: .build/preview
	./.build/preview --test-date

.build/preview: preview.c barlow.h fastmath.h $(wildcard ../../app/*.[ch])
	mkdir -p .build
	$(CC) $(CPPFLAGS) $(CFLAGS) -std=c99 -Wall -Wextra -Werror -I. preview.c ../../app/calendar.c -lm -o $@

clean:
	rm -rf .build
