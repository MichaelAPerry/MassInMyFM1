import json
import unittest
from datetime import date, timedelta
from pathlib import Path

from missa.calendar import advent_start, easter, observance


NAMES = {
    "ash_wednesday": "Ash Wednesday",
    "easter": "Easter Sunday",
    "ascension_thursday": "Ascension of the Lord",
    "ascension_sunday": "Ascension of the Lord",
    "pentecost": "Pentecost Sunday",
    "trinity": "Most Holy Trinity",
    "corpus_christi": "Corpus Christi",
    "christ_the_king": "Christ the King",
    "first_sunday_of_advent": "First Sunday of Advent",
    "epiphany": "Epiphany of the Lord",
    "baptism_of_the_lord": "Baptism of the Lord",
    "annunciation": "Annunciation of the Lord",
    "st_joseph": "Saint Joseph, Spouse of the Blessed Virgin Mary",
    "immaculate_conception": "Immaculate Conception",
}


class USCCBDatesTests(unittest.TestCase):
    def test_published_dates(self):
        path = Path(__file__).with_name("fixtures") / "usccb_dates.json"
        fixture = json.loads(path.read_text(encoding="utf-8"))
        self.assertEqual(set(fixture), {"2026", "2027", "2028"})
        for year, entries in fixture.items():
            self.assertEqual(set(entries), set(NAMES))
            for key, entry in entries.items():
                with self.subTest(year=year, observance=key, source=entry["source"]):
                    day = date.fromisoformat(entry["date"])
                    self.assertEqual(day.year, int(year))
                    thursday = key == "ascension_thursday"
                    self.assertEqual(
                        observance(day, ascension_thursday=thursday).name, NAMES[key]
                    )
                    if key.startswith("ascension_"):
                        self.assertNotEqual(
                            observance(day, ascension_thursday=not thursday).name,
                            NAMES[key],
                        )
                    if key == "easter":
                        self.assertEqual(easter(day.year), day)
                    if key == "first_sunday_of_advent":
                        self.assertEqual(advent_start(day.year), day)

    def test_transfers_and_christmas_boundary(self):
        # USCCB 2024 calendar, notes 6b, 6c and 6e.
        # https://www.usccb.org/resources/2024cal.pdf#page=8
        baptism = date(2024, 1, 8)
        self.assertEqual(observance(baptism).name, NAMES["baptism_of_the_lord"])
        self.assertEqual(observance(baptism).season, "Christmas")
        self.assertEqual(observance(baptism + timedelta(days=1)).season, "Ordinary Time")
        self.assertEqual(observance(date(2024, 4, 8)).name, NAMES["annunciation"])
        self.assertEqual(
            observance(date(2024, 12, 9)).name, NAMES["immaculate_conception"]
        )
        self.assertNotEqual(
            observance(date(2024, 12, 8)).name, NAMES["immaculate_conception"]
        )
        # https://www.usccb.org/upload/divine-worship-newsletter-january2008.pdf#page=4
        self.assertEqual(observance(date(2008, 3, 15)).name, NAMES["st_joseph"])
        self.assertEqual(observance(date(2008, 3, 31)).name, NAMES["annunciation"])

    def test_transferred_solemnities_leave_original_date(self):
        self.assertEqual(observance(date(2027, 3, 25)).name, "Holy Thursday")
        self.assertNotEqual(observance(date(2028, 3, 19)).name, NAMES["st_joseph"])
