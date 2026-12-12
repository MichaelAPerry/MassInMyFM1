# U.S. Roman Rite calendar research

The USCCB annual calendar combines the General Roman Calendar and the Proper Calendar for the Dioceses of the United States. Its annual notes identify provincial differences, transfers and other exceptions. [USCCB calendar and annual PDFs](https://www.usccb.org/committees/divine-worship/liturgical-calendar)

| Observance | U.S. rule and source |
| --- | --- |
| Epiphany | Sunday from January 2 through January 8 inclusive. [Universal Norms 7 and 37](https://www.evangelizeboston.com/wp-content/uploads/2022/04/2013UniversalNormsontheLiturgicalYearandtheCalendar.pdf), [2026 U.S. Proper Calendar](https://www.usccb.org/resources/2026cal.pdf#page=11) |
| Baptism of the Lord | Sunday following January 6. When U.S. Epiphany is January 7 or 8, celebrate Baptism the following Monday. Christmas Time includes Baptism. [Universal Norms 33 and 38](https://www.evangelizeboston.com/wp-content/uploads/2022/04/2013UniversalNormsontheLiturgicalYearandtheCalendar.pdf), [USCCB advisory citing the Roman Missal](https://www.usccb.org/resources/newsletter-2023-11.pdf#page=4) |
| Ascension | Boston, Hartford, New York, Omaha and Philadelphia keep Thursday of the Sixth Week of Easter, 39 days after Easter Sunday. All other U.S. provinces celebrate on the Seventh Sunday of Easter, 42 days after Easter Sunday. The annual notes confirm the same five provinces in all three fixture years. [2026](https://www.usccb.org/resources/2026cal.pdf#page=9), [2027](https://www.usccb.org/resources/2027cal.pdf#page=9), [2028](https://www.usccb.org/resources/2028cal.pdf#page=9) |
| Trinity, Corpus Christi and Christ the King | Trinity is the Sunday after Pentecost. In the U.S., Corpus Christi is the following Sunday. Christ the King is the last Sunday of Ordinary Time, one week before Advent starts. [Universal Norms 6 and 7](https://www.evangelizeboston.com/wp-content/uploads/2022/04/2013UniversalNormsontheLiturgicalYearandtheCalendar.pdf), [2026 U.S. Proper Calendar](https://www.usccb.org/resources/2026cal.pdf#page=11) |
| St. Joseph | March 19. A regular Sunday of Lent moves the solemnity to Monday, as in 2028. Holy Week takes precedence. In 2008 the Holy See directed the U.S. observance to the Saturday before Palm Sunday. Norm 56 specifically directs anticipation to March 18 for a Palm Sunday collision where St. Joseph is a day of obligation, and provides for conference action where it is a non-obligatory solemnity. March 19 precedes even the earliest Gregorian Easter, so an Easter Octave collision does not arise. [Universal Norms 5, 56 and 59–60](https://www.evangelizeboston.com/wp-content/uploads/2022/04/2013UniversalNormsontheLiturgicalYearandtheCalendar.pdf), [2028 annual note](https://www.usccb.org/resources/2028cal.pdf#page=9), [USCCB January 2008 newsletter](https://www.usccb.org/upload/divine-worship-newsletter-january2008.pdf#page=4) |
| Annunciation | March 25. A regular Sunday of Lent moves it to Monday. During Holy Week or the Easter Octave it moves to Monday after the Second Sunday of Easter. USCCB shows a Holy Thursday collision in 2027 and Easter Tuesday in 2008. [Universal Norms 5 and 59–60](https://www.evangelizeboston.com/wp-content/uploads/2022/04/2013UniversalNormsontheLiturgicalYearandtheCalendar.pdf), [2027 annual note](https://www.usccb.org/resources/2027cal.pdf#page=9), [USCCB January 2008 newsletter](https://www.usccb.org/upload/divine-worship-newsletter-january2008.pdf#page=4) |
| Immaculate Conception | December 8. When it falls on an Advent Sunday, Advent Sunday takes precedence and the solemnity moves to Monday, December 9. The January 2025 Holy See clarification says the Mass obligation does not follow an occasional transfer due to a collision. The Sunday obligation still applies. [USCCB 2024 advisory for the celebration date](https://www.usccb.org/resources/newsletter-2023-11.pdf#page=4), [USCCB February 2025 newsletter for the obligation](https://www.usccb.org/resources/newsletter-2025-02.pdf#page=2) |

## Mass obligation

The U.S. complementary norm lists Sundays plus January 1 (Mary, Mother of God), Ascension, August 15 (Assumption), November 1 (All Saints), December 8 (Immaculate Conception) and December 25 (Christmas). Only January 1, August 15 and November 1 have the national Saturday/Monday abrogation. The solemnity still appears on the calendar. In the provinces that regularly observe Ascension on Sunday, the Sunday obligation applies. Hawaii observes Christmas and Immaculate Conception as its two additional days under the exception noted in the annual calendar. [USCCB complementary norm to canon 1246 §2](https://www.usccb.org/beliefs-and-teachings/what-we-believe/canon-law/complementary-norms/canon-1246), [2026 calendar note 4](https://www.usccb.org/resources/2026cal.pdf#page=8)

## Table of liturgical days

Lower numbers take precedence. Norm 5 governs ordinary Sunday transfers. Under norm 60, an impeded solemnity generally moves to the closest eligible day outside entries 1–8, subject to the specified exceptions. An impeded feast or memorial is ordinarily omitted for that year. Norm 61 governs competing Vespers. [Universal Norms 5 and 59–61](https://www.evangelizeboston.com/wp-content/uploads/2022/04/2013UniversalNormsontheLiturgicalYearandtheCalendar.pdf)

| Order | Days |
| --- | --- |
| 1 | Paschal Triduum |
| 2 | Christmas, Epiphany, Ascension, Pentecost, Sundays of Advent, Lent and Easter, Ash Wednesday, Holy Week Monday through Thursday, and Easter Octave days |
| 3 | General Calendar solemnities and All Souls |
| 4 | Proper solemnities, such as principal local patron, church dedication or title, and principal patron or founder of an order |
| 5 | General Calendar feasts of the Lord |
| 6 | Christmas and Ordinary Time Sundays |
| 7 | General Calendar feasts of Mary and the saints |
| 8 | Proper feasts, such as diocesan patron, cathedral dedication anniversary and national patron |
| 9 | Advent weekdays December 17–24, Christmas Octave days and Lenten weekdays |
| 10 | General Calendar obligatory memorials |
| 11 | Proper obligatory memorials |
| 12 | Optional memorials, with restricted commemoration on days in entry 9 |
| 13 | Other weekdays of Advent, Christmas, Easter and Ordinary Time as specified in the norms |

## Reference and device scope

The fixture uses civil years and cites the PDF page for each date. The 2028 edition includes December 2027 because that liturgical year starts in Advent. The Python API takes an explicit `ascension_thursday` flag and defaults to Sunday. The St. Joseph Holy Week calculation follows the verified 2008 U.S. precedent. A future year-specific decree would need to be checked against that year's Ordo.

The fallback C engine ports the core Python rules. The device uses Sunday
Ascension with rose on Gaudete and Laetare and optional black for All Souls.
Automatically selecting a province, local proper, or obligation status
is outside the national calendar's scope.

## On-device U.S. table

`app/us_calendar.h` compiles the 2026–2030 civil-year U.S. national
response from Liturgical Calendar API 5.7. The reduced snapshots in
[`data/calendar`](../data/calendar/) retain the event data needed for
reproducible builds. Regenerate with
`python3 tools/calendar_to_header.py data/calendar > app/us_calendar.h`.
The table retains observances, ranks and colours. It omits readings,
and shortens some titles to fit the display. Sunday Ascension applies.
[Liturgical Calendar API](https://github.com/Liturgical-Calendar/LiturgicalCalendarAPI)

The USCCB publishes 2026, 2027 and 2028 at its calendar index. Comparison
with those editions identified corrections to the API for U.S. optional
memorials, the Immaculate Heart collisions in 2026 and 2027, and the
Independence Day and Thanksgiving entries. November 3, 2026 defaults to
Saint Martin de Porres, with the green weekday available via KNOB 2.
The reference tests compare 42 published dates and 11 supplementary fixtures, including
corrected entries, ranks and precedence. The preview tests every date
and available option for layout. 2029 and 2030 are computed projections
using the national data and recurring corrections. Those years still
need comparison with their annual USCCB editions when published.
[USCCB calendar index](https://www.usccb.org/committees/divine-worship/liturgical-calendar)

Saint Mary Magdalene is a Feast on July 22, with white vestments. The
firmware corrects the imported grade and retains Sunday precedence where
July 22 falls on a Sunday. [Congregation for Divine Worship decree, 3 June 2016](https://www.vatican.va/roman_curia/congregations/ccdds/documents/sanctae-m-magdalenae-decretum_en.pdf)
