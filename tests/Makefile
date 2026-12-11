CC ?= cc
PYTHON ?= python3
CFLAGS ?= -O2
WARNINGS := -std=c99 -Wall -Wextra -Werror

.PHONY: all calendar clean
all: calendar .build/rosary .build/music
	cd .. && $(PYTHON) -B -m unittest discover -s tests -v
	.build/rosary
	.build/music
	cd .. && $(PYTHON) -B tools/gabc_to_events.py data/chants/salve-regina-simple-18969.gabc app/salve_regina_score.h --check
	cd .. && $(PYTHON) -B tools/parts_to_events.py data/hymns/holy-god-grosser-gott-1869.json app/holy_god_score.h --check

calendar: .build/calendar .build/calendar-cases.txt
	.build/calendar < .build/calendar-cases.txt

.build:
	mkdir -p $@

.build/calendar: calendar_c.c ../app/calendar.c ../app/calendar.h | .build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) calendar_c.c ../app/calendar.c -o $@

.build/calendar-cases.txt: calendar_cases.py test_usccb_dates.py fixtures/usccb_dates.json | .build
	cd .. && PYTHONPATH=. $(PYTHON) -B tests/calendar_cases.py > tests/.build/calendar-cases.tmp
	mv .build/calendar-cases.tmp $@

.build/rosary: rosary_c.c ../app/rosary_steps.h | .build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $< -o $@

.build/music: music_c.c $(wildcard ../app/*score.h) ../app/music_engine.h | .build
	$(CC) $(CPPFLAGS) $(CFLAGS) $(WARNINGS) $< -o $@

clean:
	rm -rf .build
