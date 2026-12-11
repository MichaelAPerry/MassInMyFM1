# Rosary prayers

Rosarium uses traditional English wording for the Sign of the Cross,
Apostles’ Creed, Our Father, Hail Mary, Glory Be and Hail Holy Queen. The
historical source is Thomas L. Kinkead’s 1891 *Explanation of the Baltimore
Catechism*, with punctuation and capitalization adapted to the screen.
[Public-domain edition at Project Gutenberg](https://www.gutenberg.org/ebooks/14554)

The closing prayer uses traditional devotional wording of the Latin Rosary
collect, with the old English “hath” and “beseech Thee.” The Fátima prayer
is an English rendering of the traditional 1917 Portuguese invocation.
[Traditional Rosary prayers](https://rosaryconfraternity.org/the-rosary/prayers-of-the-rosary/)

The text is in [words.tsv](../app/words.tsv). Rows are numbered phrases for
the reader vocabulary format. Build the paged on-device text from those
entries with `python3 tools/prayers_to_header.py > app/prayer_texts.h`.
