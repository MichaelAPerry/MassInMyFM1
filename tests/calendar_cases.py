"""Stream the published USCCB dates and independently named expectations to C."""
import json
from datetime import date
from pathlib import Path

from test_usccb_dates import NAMES

if __name__ == "__main__":
    path = Path(__file__).with_name("fixtures") / "usccb_dates.json"
    for year, entries in json.loads(path.read_text(encoding="utf-8")).items():
        for key, entry in entries.items():
            day = date.fromisoformat(entry["date"])
            if day.year != int(year):
                raise ValueError(f"{key} belongs to {year}, got {day}")
            print(day.year, day.month, day.day, int(key == "ascension_thursday"), NAMES[key])
