/* SPDX-License-Identifier: MIT */
#pragma once
#include "lectionary_data.h"

static const uint16_t *missa_lectionary_day(int year, int month, int day, unsigned choice)
{
    if (year < 2026 || year > 2030) return NULL;
    unsigned index = (year - 2026) * 372 + (month - 1) * 31 + day - 1;
    return missa_reading_choices[missa_reading_days[index] + choice];
}

static void missa_gospel_decode(unsigned id, char text[MISSA_GOSPEL_BUFFER])
{
    const missa_gospel *gospel = &missa_gospels[id];
    const uint8_t *source = missa_gospel_bytes + gospel->offset;
    unsigned written = 0;
    while (written < gospel->length) {
        unsigned flags = *source++;
        for (unsigned bit = 1; bit < 256 && written < gospel->length; bit <<= 1) {
            if (flags & bit) {
                unsigned token = source[0] | ((unsigned)source[1] << 8);
                source += 2;
                unsigned distance = (token >> 4) + 1;
                unsigned length = (token & 15) + 3;
                for (unsigned i = 0; i < length; ++i) {
                    text[written] = text[written - distance];
                    ++written;
                }
            } else text[written++] = (char)*source++;
        }
    }
    text[written] = 0;
}
