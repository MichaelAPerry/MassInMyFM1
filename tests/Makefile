CC ?= cc
PYTHON ?= python3
CFLAGS ?= -O2
WARNINGS := -std=c99 -Wall -Wextra -Werror

.PHONY: all calendar clean
all: calendar .build/rosary .build/music
	cd .. && $(PYTHON) -B -m unittest discover -s tests -v
	.build/rosary
	.build/music
	$(MAKE) -C ../tools/preview test-date
	cd .. && $(PYTHON) -B tools/gabc_to_events.py data/chants/salve-regina-simple-18969.gabc app/salve_regina_score.h --check
	cd .. && $(PYTHON) -B tools/parts_to_events.py data/hymns/holy-god-grosser-gott-1869.json app/holy_god_score.h --check

	cd .. && $(PYTHON) -B tools/gabc_to_events.py data/chants/alma-redemptoris-1851.gabc app/alma_score.h --symbol alma --check
	cd .. && $(PYTHON) -B tools/gabc_to_events.py data/chants/ave-regina-2153.gabc app/ave_regina_score.h --symbol ave_regina --check
	cd .. && $(PYTHON) -B tools/gabc_to_events.py data/chants/regina-caeli-2290.gabc app/regina_caeli_score.h --symbol regina_caeli --check
	cd .. && $(PYTHON) -B tools/calendar_to_header.py data/calendar | cmp - app/us_calendar.h
	cd .. && $(PYTHON) -B tools/prayers_to_header.py | cmp - app/prayer_texts.h
	cd .. && $(PYTHON) -B tools/lectionary/pack.py --output tests/.build/lectionary_data.h
	cmp .build/lectionary_data.h ../app/lectionary_data.h

calendar: .build/calendar .build/calendar-cases.txt
	.build/calendar fixtures/us_observances.tsv < .build/calendar-cases.txt

.build:
	mkdir -p $@

.build/calendar: calendar_c.c ../app/calendar.c ../app/calendar.h ../app/us_calendar.h | .build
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
